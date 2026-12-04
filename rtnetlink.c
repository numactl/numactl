/* Simple LPGLed rtnetlink library */
#include <sys/socket.h>
#include <linux/rtnetlink.h>
#include <linux/netlink.h>
#include <netinet/in.h>
#include <errno.h>
#include <unistd.h>
#define hidden __attribute__((visibility("hidden")))
#include "rtnetlink.h"

hidden void *rta_put(struct nlmsghdr *m, int type, int len)
{
	struct rtattr *rta = (void *)m + NLMSG_ALIGN(m->nlmsg_len);
	int rtalen = RTA_LENGTH(len);

	rta->rta_type = type;
	rta->rta_len = rtalen;
	m->nlmsg_len = NLMSG_ALIGN(m->nlmsg_len) + RTA_ALIGN(rtalen);
	return RTA_DATA(rta);
}

/*
 * Return the attributes of m one per call. nlmsg_len is kept as the space
 * left from the returned attribute to the end of the message, so the first
 * call has to drop the header that offset covers; bounding the walk with
 * the whole nlmsg_len lets it run NLMSG_ALIGN(offset) bytes further than
 * the reply, and past the caller's buffer once a reply fills it.
 */
hidden struct rtattr *rta_get(struct nlmsghdr *m, struct rtattr *p, int offset)
{
	struct rtattr *rta;
	unsigned int skip, len;
	void *base;

	if (p) {
		skip = RTA_ALIGN(p->rta_len);
		base = (void *)p;
	} else {
		skip = NLMSG_ALIGN(offset);
		base = (void *)m;
	}
	if (skip > m->nlmsg_len)
		return NULL;
	len = m->nlmsg_len - skip;
	rta = base + skip;
	if (!RTA_OK(rta, len))
		return NULL;
	m->nlmsg_len = len;
	return rta;
}

hidden int
rta_put_address(struct nlmsghdr *msg, int type, struct sockaddr *adr)
{
	switch (adr->sa_family) {
	case AF_INET: {
		struct in_addr *i = rta_put(msg, type, 4);
		*i = ((struct sockaddr_in *)adr)->sin_addr;
		break;
	}
	case AF_INET6: {
		struct in6_addr *i6 = rta_put(msg, type, 16);
		*i6 = ((struct sockaddr_in6 *)adr)->sin6_addr;
		break;
	}
	default:
		return -1;
	}
	return 0;
}

/* A reply that did not fit into buflen is rejected. */
hidden int
rtnetlink_request(struct nlmsghdr *msg, int buflen, struct sockaddr_nl *adr)
{
	int rsk;
	int n;
	int e;

	/* Use a private socket to avoid having to keep state
	   for a sequence number. */
	rsk = socket(PF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
	if (rsk < 0)
		return -1;
	n = sendto(rsk, msg, msg->nlmsg_len, 0, (struct sockaddr *)adr,
		   sizeof(struct sockaddr_nl));
	if (n >= 0) {
		socklen_t adrlen = sizeof(struct sockaddr_nl);
		n = recvfrom(rsk, msg, buflen, 0, (struct sockaddr *)adr,
			     &adrlen);
	}
	e = errno;
	close(rsk);
	errno = e;
	if (n < 0)
		return -1;
	/*
	 * recvfrom() drops whatever did not fit into buflen, but nlmsg_len
	 * still describes the whole message the kernel sent, and the
	 * attribute walk is bounded by it.
	 */
	if (n < (int)sizeof(*msg) || msg->nlmsg_len > (unsigned int)n) {
		errno = EMSGSIZE;
		return -1;
	}
	/* Assume we only get a single reply back. This is (hopefully?)
	   safe because it's a single use socket. */
	if (msg->nlmsg_type == NLMSG_ERROR) {
		struct nlmsgerr *err = NLMSG_DATA(msg);
		errno = -err->error;
		return -1;
	}
	return 0;
}
