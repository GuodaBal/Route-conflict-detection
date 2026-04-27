extern int rtnl_receive(int fd, struct msghdr *msg, int flags);
extern int rtnl_recvmsg(int fd, struct msghdr *msg, char **answer);
extern void parse_rtattr(struct rtattr *tb[], int max, struct rtattr *rta, int len);
extern int open_netlink();
extern int route_dump_request(int sock);