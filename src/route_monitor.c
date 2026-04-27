#include <errno.h>
#include <stdio.h>
#include <memory.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <linux/rtnetlink.h>
#include <unistd.h>
#include <stdlib.h>
#include <syslog.h>

#include "route_info.h"
#include "route_monitor.h"

static int assign_space_for_info(struct socket_info *si);

static int assign_space_for_info(struct socket_info *si)
{
    memset(&(si->client), 0, sizeof(si->client));
    memset(&(si->msg), 0, sizeof(si->msg));
    si->buf_size = 8192 * sizeof(char);
    si->buf = malloc(si->buf_size);
    if(!si->buf){
        syslog(LOG_ERR, "Failed to allocate memory");
        return 1;
    }
    return 0;
}

extern int cleanup_info(struct socket_info *si)
{
    if(!si)
        return 0;
    if(si->buf)
        free(si->buf);
    free(si);
    return 0;
}

extern int create_socket(struct socket_info *si)
{
    int rc = assign_space_for_info(si);
    if(rc != 0){
        cleanup_info(si);
        return rc;
    }
    int nl_socket = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);

    if (nl_socket < 0) {
        syslog(LOG_ERR, "Failed to create netlink socket: %s\n", (char*)strerror(errno));
        return -1;
    }
    
    si->iov.iov_base = si->buf;
    si->iov.iov_len = si->buf_size;

    si->client.nl_family = AF_NETLINK;
    si->client.nl_groups = RTMGRP_IPV4_ROUTE;
    si->client.nl_pid = 0;

    si->msg.msg_name = &(si->client);
    si->msg.msg_namelen = sizeof(si->client);
    si->msg.msg_iov = &(si->iov);
    si->msg.msg_iovlen = 1;

    si->message_len = sizeof(si->client);

    if (bind(nl_socket, (struct sockaddr*)&si->client, sizeof(si->client)) < 0) {
        syslog(LOG_ERR, "Failed to bind netlink socket: %s\n", (char*)strerror(errno));
        close(nl_socket);
        return -1;
    }   
    return nl_socket;
}

extern void scan_for_changes(int socket, struct socket_info *si, int (*cb)(struct overlap**))
{
    ssize_t status = recvmsg(socket, &(si->msg), MSG_DONTWAIT);
    
    if (status < 0) {
        if (errno == EINTR || errno == EAGAIN)
        {
            return;
        }
        syslog(LOG_ERR, "Failed to read netlink: %s", (char*)strerror(errno));
        return;
    }

    if (si->msg.msg_namelen != si->message_len) {
        syslog(LOG_ERR, "Invalid length of the sender address struct");
        return;
    }

    struct nlmsghdr *h;
    for (h = (struct nlmsghdr*)si->buf; status >= (ssize_t)sizeof(*h); ) {
        int len = h->nlmsg_len;
        int l = len - sizeof(*h);
        char *ifName;

        if ((l < 0) || (len > status)) {
            syslog(LOG_ERR, "Invalid message length");
            return;
        }

        if (h->nlmsg_type == RTM_NEWROUTE) {
            struct rtmsg *r = (struct rtmsg*)NLMSG_DATA(h);
            if (r->rtm_type != RTN_UNICAST && r->rtm_type != RTN_UNSPEC){
                status -= NLMSG_ALIGN(len);
                continue;
            }
            syslog(LOG_INFO, "New route added - checking for overlap");
            proccess_routes(cb);
            syslog(LOG_INFO, "Finished checking for overlap");
            return;
        }
        status -= NLMSG_ALIGN(len);

        h = (struct nlmsghdr*)((char*)h + NLMSG_ALIGN(len));
    }
}