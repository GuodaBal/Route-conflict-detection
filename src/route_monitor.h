struct subnet;

struct socket_info{
    struct iovec iov;
    struct sockaddr_nl client;
    int buf_size;
    char *buf;
    struct msghdr msg;
    int nl_socket;
    int message_len;
};

extern int create_socket(struct socket_info *si);
extern void scan_for_changes(int socket, struct socket_info *si, int (*cb)(struct overlap**));
extern int cleanup_info(struct socket_info *si);
