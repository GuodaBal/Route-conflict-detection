#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>
#include <time.h>
#include <stdio.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <linux/rtnetlink.h>
#include <string.h>
#include <arpa/inet.h>
#include <syslog.h>

#include "subnet.h"
#include "nl_route_utils.h"
#include "ubus_actions.h"

static struct subnet** create_routes_list(int sock, int max_networks);
static struct subnet* parse_subnet_info(struct nlmsghdr *h);
static void free_array(void **array);

extern int proccess_routes(int (*cb)(struct overlap**))
{
    int max_networks = 15, max_overlaps = 10;
    int nl_sock = open_netlink();

    if (route_dump_request(nl_sock) < 0) {
        syslog(LOG_ERR, "Failed to perfom request");
        close(nl_sock);
        return 1;
    }
    
    struct subnet **networks = create_routes_list(nl_sock, max_networks);
    if (!networks){
        return 1;
    }
    struct overlap **overlaps = find_subnet_overlaps(networks, max_overlaps);
    int i = 0;
    if(!overlaps){
        free_array((void **)networks);
        return 1;
    }

    cb(overlaps);
    
    free_array((void **)networks);
    free_array((void **)overlaps);

    close(nl_sock);

    return 0;
}

static void free_array(void **array)
{
    if(!array)
        return;
    int i = 0;
    while (array[i]){
        free(array[i]);
        i++;
    }
    free(array);
}

static struct subnet** create_routes_list(int sock, int max_networks)
{
    struct sockaddr_nl nladdr;
    struct iovec iov;
    struct msghdr msg = {
        .msg_name = &nladdr,
        .msg_namelen = sizeof(nladdr),
        .msg_iov = &iov,
        .msg_iovlen = 1,
    };

    char *buf;
    int dump_intr = 0;

    int status = rtnl_recvmsg(sock, &msg, &buf);

    struct nlmsghdr *h = (struct nlmsghdr *)buf;
    int msglen = status;
    int i = 0;
    struct subnet **networks = malloc(sizeof(struct subnet*) * (max_networks + 1));
    if (h->nlmsg_flags & NLM_F_DUMP_INTR) {
        syslog(LOG_ERR, "Malloc failed");
        return NULL;
    }
    while (NLMSG_OK(h, msglen)) {
        if (h->nlmsg_flags & NLM_F_DUMP_INTR) {
            syslog(LOG_ERR, "Dump was interrupted");
            free(buf);
            return NULL;
        }

        if (nladdr.nl_pid != 0) {
            h = NLMSG_NEXT(h, msglen);
            continue;
        }

        if (h->nlmsg_type == NLMSG_ERROR) {
            syslog(LOG_ERR, "netlink reported error");
            free(buf);
            return NULL;
        }
        struct subnet *net = parse_subnet_info(h);
        if (net != NULL && i < max_networks){
            networks[i++] = net;
        }
        h = NLMSG_NEXT(h, msglen);
    }
    networks[i] = NULL;
    if(buf)
        free(buf);
    return networks;
}

static struct subnet* parse_subnet_info(struct nlmsghdr *h)
{
    struct rtmsg* r = NLMSG_DATA(h);
    int len = h->nlmsg_len;
    struct rtattr* tb[RTA_MAX+1];
    char buf[256];

    struct subnet *net = NULL;

    len -= NLMSG_LENGTH(sizeof(*r));

    if (len < 0) {
        syslog(LOG_ERR, "Wrong message length");
        return NULL;
    }
    
    parse_rtattr(tb, RTA_MAX, RTM_RTA(r), len);

    if (r->rtm_family != AF_INET){
        return NULL;
    }

    if (tb[RTA_DST]) {
        if(r->rtm_type != RTN_UNICAST){
            return NULL;
        }

        struct rtattr *rta_oif = tb[RTA_OIF];
        char ifname[IF_NAMESIZE] = "";
        if (rta_oif) {
            int ifindex = *(int *)RTA_DATA(rta_oif);
            if_indextoname(ifindex, ifname);
        }
        char *ip = inet_ntop(r->rtm_family, RTA_DATA(tb[RTA_DST]), buf, sizeof(buf));
        if(!ip){
            syslog(LOG_ERR, "Got null ip");
            return NULL;
        }
        uint pref = r->rtm_dst_len;
        net = create_subnet(ip, pref, ifname);
    }
    return net;
}