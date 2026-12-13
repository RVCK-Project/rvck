// SPDX-License-Identifier: GPL-2.0-only
/*
 * TCP support for KVM software distributed memory
 *
 * This feature allows us to run multiple KVM instances on different machines
 * sharing the same address space.
 *
 * Copyright (C) 2019, Trusted Cloud Group, Shanghai Jiao Tong University.
 *
 * Authors:
 *   Yubin Chen <binsschen@sjtu.edu.cn>
 *   Zhuocheng Ding <tcbbd@sjtu.edu.cn>
 *   Jin Zhang <jzhang3002@sjtu.edu.cn>
 *   Boshi Yu <201608ybs@sjtu.edu.cn>
 *   Tianlei Xiong <qmyyxtl@sjtu.edu.cn>
 *   Su Yingze <suyingze@sjtu.edu.cn>
 *
 * This work is licensed under the terms of the GNU GPL, version 2.  See
 * the COPYING file in the top-level directory.
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>

#include <linux/kthread.h>
#include <linux/net.h>
#include <linux/inet.h>
#include <net/sock.h>
#include <linux/tcp.h>
#include <linux/in.h>
#include <asm/uaccess.h>
#include <linux/socket.h>
#include <linux/slab.h>
#include <linux/list.h>
#include <linux/delay.h>
#include <linux/kvm_host.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>

#include "ktcp.h"

/*
 * Responses may arrive out of order for all vCPUs and DSM workers.
 * Bound the backlog, but never wait for a free entry while reading it.
 */
#define KTCP_RECV_QUEUE_LIMIT (2 * KVM_MAX_VCPUS)

struct ktcp_hdr {
	size_t length;
	tx_add_t tx_add;
} __attribute__((packed));

struct ktcp_msg {
	struct list_head list;
	struct ktcp_hdr hdr;
	char data[PAGE_SIZE];
};

struct ktcp_cb {
	struct mutex slock;
	struct mutex rlock;
	struct list_head recv_queue;
	unsigned int recv_queued;
	int error;
	struct socket *socket;
};

#define KTCP_BUFFER_SIZE (sizeof(struct ktcp_hdr) + PAGE_SIZE)

static inline bool ktcp_current_should_stop(void)
{
	return (current->flags & PF_KTHREAD) && kthread_should_stop();
}

/*
 * TCP is a byte stream. After a failed partial frame neither endpoint
 * may continue parsing it as a sequence of complete DSM messages.
 */
static void ktcp_abort(struct ktcp_cb *cb)
{
	if (cmpxchg(&cb->error, 0, -ECONNRESET) == 0)
		kernel_sock_shutdown(cb->socket, SHUT_RDWR);
}

static int __ktcp_send(struct socket *sock, const char *buffer, size_t length,
		unsigned long flags, bool *started)
{
	struct kvec vec;
	size_t written = 0;
	int len;
	struct msghdr msg = {
		.msg_flags = flags,
	};

	while (written < length) {
		if (fatal_signal_pending(current) || ktcp_current_should_stop())
			return -ERESTARTSYS;

		vec.iov_len = length - written;
		vec.iov_base = (char *)buffer + written;
		len = kernel_sendmsg(sock, &msg, &vec, 1, vec.iov_len);
		if (len == -EAGAIN || len == -ERESTARTSYS) {
			cond_resched();
			usleep_range(1, 10);
			continue;
		}
		if (len <= 0)
			return len ? len : -EPIPE;

		*started = true;
		written += len;
	}

	return written;
}

int ktcp_send(struct ktcp_cb *cb, const char *buffer, size_t length,
		unsigned long flags, const tx_add_t *tx_add)
{
	struct ktcp_hdr hdr;
	char *local_buffer;
	bool started = false;
	int ret;

	if (length > PAGE_SIZE)
		return -EMSGSIZE;

	hdr.tx_add = *tx_add;
	hdr.length = sizeof(hdr) + length;

	mutex_lock(&cb->slock);
	ret = READ_ONCE(cb->error);
	if (ret)
		goto out_unlock;

	local_buffer = kmalloc(hdr.length, GFP_KERNEL);
	if (!local_buffer) {
		ret = -ENOMEM;
		goto out_unlock;
	}

	memcpy(local_buffer, &hdr, sizeof(hdr));
	memcpy(local_buffer + sizeof(hdr), buffer, length);
	ret = __ktcp_send(cb->socket, local_buffer, hdr.length, flags,
			  &started);
	if (ret != hdr.length) {
		if (started || ret != -ERESTARTSYS)
			ktcp_abort(cb);
		if (ret >= 0)
			ret = -EIO;
	}

	kfree(local_buffer);
out_unlock:
	mutex_unlock(&cb->slock);
	return ret;
}

static struct ktcp_msg *search_recv_buf(struct ktcp_cb *cb, u32 txid)
{
	struct ktcp_msg *msg;

	list_for_each_entry(msg, &cb->recv_queue, list) {
		if (txid == DSM_TXID_ANY || msg->hdr.tx_add.txid == txid) {
			list_del(&msg->list);
			cb->recv_queued--;
			return msg;
		}
	}

	return NULL;
}

static int build_ktcp_recv_output(struct ktcp_msg *msg, char *buffer,
				  size_t buffer_len, tx_add_t *tx_add)
{
	size_t length = msg->hdr.length - sizeof(msg->hdr);
	int ret;

	if (length > buffer_len) {
		printk(KERN_ERR
		       "%s: ktcp payload length %zu exceeds caller buffer %zu txid=0x%x\n",
		       __func__, length, buffer_len, msg->hdr.tx_add.txid);
		ret = -EMSGSIZE;
	} else {
		memcpy(buffer, msg->data, length);
		*tx_add = msg->hdr.tx_add;
		ret = length;
	}

	kfree(msg);
	return ret;
}

static int __ktcp_receive(struct socket *sock, char *buffer, size_t expected_size,
			  bool nonblock, bool *started)
{
	struct msghdr msg = { .msg_flags = MSG_DONTWAIT };
	struct kvec vec;
	size_t received = 0;
	int ret;

	while (received < expected_size) {
		if (fatal_signal_pending(current) || ktcp_current_should_stop())
			return -ERESTARTSYS;

		vec.iov_len = expected_size - received;
		vec.iov_base = buffer + received;
		ret = kernel_recvmsg(sock, &msg, &vec, 1, vec.iov_len,
				     MSG_DONTWAIT);
		if (!ret)
			return -ECONNRESET;
		if (ret == -EAGAIN || ret == -ERESTARTSYS) {
			if (!received && nonblock && ret == -EAGAIN)
				return ret;
			cond_resched();
			usleep_range(1, 10);
			continue;
		}
		if (ret < 0)
			return ret;

		*started = true;
		received += ret;
	}

	return received;
}

int ktcp_receive(struct ktcp_cb *cb, char *buffer, size_t buffer_len,
		 unsigned long flags, tx_add_t *tx_add)
{
	struct ktcp_msg *msg;
	unsigned int usec_sleep = 0;
	bool started;
	int ret;

	BUG_ON(cb == NULL || buffer == NULL || tx_add == NULL);

repoll:
	if (mutex_lock_interruptible(&cb->rlock))
		return -ERESTARTSYS;

	ret = READ_ONCE(cb->error);
	if (ret)
		goto out_unlock;
	if (fatal_signal_pending(current) || ktcp_current_should_stop()) {
		ret = -ERESTARTSYS;
		goto out_unlock;
	}

	msg = search_recv_buf(cb, tx_add->txid);
	if (msg)
		goto out_deliver;

	msg = kmalloc(sizeof(*msg), GFP_KERNEL_ACCOUNT);
	if (!msg) {
		/*
		 * A response may already be pending for this transaction.
		 * Terminate the stream instead of leaving an orphan response.
		 */
		ktcp_abort(cb);
		ret = -ECONNRESET;
		goto out_unlock;
	}

	/*
	 * Poll only the start of a frame. Once any bytes are read, finish
	 * the frame under rlock. While there is no new frame, other
	 * transaction waiters must be able to consume their queued replies.
	 */
	started = false;
	ret = __ktcp_receive(cb->socket, (char *)&msg->hdr,
			     sizeof(msg->hdr), true, &started);
	if (ret == -EAGAIN && !started) {
		kfree(msg);
		mutex_unlock(&cb->rlock);
		if (flags & SOCK_NONBLOCK)
			return -EAGAIN;

		usec_sleep = min(usec_sleep + 1, 1000U);
		usleep_range(usec_sleep, usec_sleep + 10);
		cond_resched();
		goto repoll;
	}
	if (ret < 0) {
		if (started || ret != -ERESTARTSYS)
			ktcp_abort(cb);
		goto out_free;
	}
	if (msg->hdr.length < sizeof(msg->hdr) ||
	    msg->hdr.length > KTCP_BUFFER_SIZE) {
		printk(KERN_ERR "%s: invalid ktcp header length %zu\n",
		       __func__, msg->hdr.length);
		ktcp_abort(cb);
		ret = -ECONNRESET;
		goto out_free;
	}

	usec_sleep = 0;
	ret = __ktcp_receive(cb->socket, msg->data,
			     msg->hdr.length - sizeof(msg->hdr), false,
			     &started);
	if (ret < 0) {
		ktcp_abort(cb);
		goto out_free;
	}

	if (tx_add->txid == DSM_TXID_ANY ||
	    msg->hdr.tx_add.txid == tx_add->txid)
		goto out_deliver;

	if (cb->recv_queued >= KTCP_RECV_QUEUE_LIMIT) {
		pr_err_ratelimited("ktcp: receive backlog exhausted\n");
		ktcp_abort(cb);
		ret = -ECONNRESET;
		goto out_free;
	}

	list_add_tail(&msg->list, &cb->recv_queue);
	cb->recv_queued++;
	mutex_unlock(&cb->rlock);
	cond_resched();
	goto repoll;

out_deliver:
	mutex_unlock(&cb->rlock);
	return build_ktcp_recv_output(msg, buffer, buffer_len, tx_add);
out_free:
	kfree(msg);
out_unlock:
	mutex_unlock(&cb->rlock);
	return ret;
}

static int ktcp_create_cb(struct ktcp_cb **cbp)
{
	struct ktcp_cb *cb;

	cb = kzalloc(sizeof(*cb), GFP_KERNEL);
	if (!cb)
		return -ENOMEM;

	mutex_init(&cb->slock);
	mutex_init(&cb->rlock);
	INIT_LIST_HEAD(&cb->recv_queue);

	*cbp = cb;
	return 0;
}

static void ktcp_free_cb(struct ktcp_cb *cb)
{
	struct ktcp_msg *msg, *next;

	if (!cb)
		return;

	list_for_each_entry_safe(msg, next, &cb->recv_queue, list) {
		list_del(&msg->list);
		kfree(msg);
	}

	kfree(cb);
}

int ktcp_connect(const char *host, const char *port, struct ktcp_cb **conn_cb)
{
	int ret;
	struct sockaddr_in saddr;
	long portdec;
	struct ktcp_cb *cb;
	struct socket *conn_socket;

	if (host == NULL || port == NULL || conn_cb == NULL) {
		return -EINVAL;
	}

	ret = ktcp_create_cb(&cb);
	if (ret < 0) {
		printk(KERN_ERR "%s: ktcp_create_cb fail, return %d\n",
				__func__, ret);
		return ret;
	}

	ret = sock_create(PF_INET, SOCK_STREAM, IPPROTO_TCP, &conn_socket);
	if (ret < 0) {
		printk(KERN_ERR "%s: sock_create failed, return %d\n", __func__, ret);
		ktcp_free_cb(cb);
		return ret;
	}

	memset(&saddr, 0, sizeof(saddr));
	saddr.sin_family = AF_INET;
	BUG_ON(kstrtol(port, 10, &portdec) != 0);
	saddr.sin_port = htons(portdec);
	saddr.sin_addr.s_addr = in_aton(host);

re_connect:
	ret = conn_socket->ops->connect(conn_socket, (struct sockaddr *)&saddr,
			sizeof(saddr), O_RDWR);
	if (ret == -EAGAIN || ret == -ERESTARTSYS) {
		goto re_connect;
	}

	if (ret && (ret != -EINPROGRESS)) {
		printk(KERN_ERR "%s: connct failed, return %d\n", __func__, ret);
		sock_release(conn_socket);
		ktcp_free_cb(cb);
		return ret;
	}

	cb->socket = conn_socket;
	mutex_init(&cb->slock);
	mutex_init(&cb->rlock);
	*conn_cb = cb;
	return SUCCESS;
}

int ktcp_listen(const char *host, const char *port, struct ktcp_cb **listen_cb)
{
	int ret;
	struct sockaddr_in saddr;
	long portdec;
	struct ktcp_cb *cb;
	struct socket *listen_socket;

	ret = ktcp_create_cb(&cb);
	if (ret < 0) {
		printk(KERN_ERR "%s: ktcp_create_cb failed, return %d\n",
				__func__, ret);
		return ret;
	}

	ret = sock_create(PF_INET, SOCK_STREAM, IPPROTO_TCP, &listen_socket);
	if (ret != 0) {
		printk(KERN_ERR "%s: sock_create failed, return %d\n", __func__, ret);
		ktcp_free_cb(cb);
		return ret;
	}

	/*
	 * DSM VMs are often restarted back-to-back during bring-up. Reusing
	 * the listener address avoids bind failures while the previous TCP
	 * connection is still in TIME_WAIT on localhost.
	 */
	sock_set_reuseaddr(listen_socket->sk);

	memset(&saddr, 0, sizeof(saddr));
	saddr.sin_family = AF_INET;
	BUG_ON(kstrtol(port, 10, &portdec) != 0);
	saddr.sin_port = htons(portdec);
	saddr.sin_addr.s_addr = in_aton(host);

	ret = listen_socket->ops->bind(listen_socket, (struct sockaddr *)&saddr, sizeof(saddr));
	if (ret != 0) {
		printk(KERN_ERR "%s: bind failed, return %d\n", __func__, ret);
		sock_release(listen_socket);
		ktcp_free_cb(cb);
		return ret;
	}

	ret = listen_socket->ops->listen(listen_socket, DEFAULT_BACKLOG);
	if (ret != 0) {
		printk(KERN_ERR "%s: listen failed, return %d\n", __func__, ret);
		sock_release(listen_socket);
		ktcp_free_cb(cb);
		return ret;
	}

	cb->socket = listen_socket;
	*listen_cb = cb;
	return SUCCESS;
}

int ktcp_accept(struct ktcp_cb *listen_cb, struct ktcp_cb **accept_cb, unsigned long flag)
{
	int ret;
	struct ktcp_cb *cb;
	struct socket *listen_socket, *accept_socket;

	listen_socket = listen_cb ? listen_cb->socket : NULL;
	if (!listen_socket) {
		printk(KERN_ERR "%s: null listen_cb\n", __func__);
		return -EINVAL;
	}

	ret = ktcp_create_cb(&cb);
	if (ret < 0) {
		printk(KERN_ERR "%s: ktcp_create_cb failed, return %d\n",
				__func__, ret);
		return ret;
	}

	ret = sock_create_lite(listen_socket->sk->sk_family, listen_socket->sk->sk_type,
			listen_socket->sk->sk_protocol, &accept_socket);
	if (ret != 0) {
		printk(KERN_ERR "%s: sock_create failed, return %d\n", __func__, ret);
		ktcp_free_cb(cb);
		return ret;
	}

re_accept:
	ret = listen_socket->ops->accept(listen_socket, accept_socket, flag, 0);
	if (ret == -ERESTARTSYS) {
		if (ktcp_current_should_stop()) {
			sock_release(accept_socket);
			ktcp_free_cb(cb);
			return ret;
		}
		goto re_accept;
	}
	// When setting SOCK_NONBLOCK flag, accept return this when there's nothing in waiting queue.
	if (ret == -EWOULDBLOCK || ret == -EAGAIN) {
		sock_release(accept_socket);
		accept_socket = NULL;
		ktcp_free_cb(cb);
		return ret;
	}
	if (ret < 0) {
		printk(KERN_ERR "%s: accept failed, return %d\n", __func__, ret);
		sock_release(accept_socket);
		accept_socket = NULL;
		ktcp_free_cb(cb);
		return ret;
	}

	accept_socket->ops = listen_socket->ops;
	cb->socket = accept_socket;
	mutex_init(&cb->slock);
	mutex_init(&cb->rlock);
	*accept_cb = cb;
	return SUCCESS;
}

int ktcp_shutdown(struct ktcp_cb *conn_cb)
{
	if (conn_cb == NULL || conn_cb->socket == NULL)
		return -EINVAL;

	ktcp_abort(conn_cb);
	return SUCCESS;
}

int ktcp_release(struct ktcp_cb *conn_cb)
{
	if (conn_cb == NULL) {
		return -EINVAL;
	}

	if (conn_cb->socket) {
		kernel_sock_shutdown(conn_cb->socket, SHUT_RDWR);
		sock_release(conn_cb->socket);
		conn_cb->socket = NULL;
	}

	ktcp_free_cb(conn_cb);
	return SUCCESS;
}
