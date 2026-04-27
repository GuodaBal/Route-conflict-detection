#include <errno.h>
#include <stdio.h>
#include <memory.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <linux/rtnetlink.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include <time.h>
#include <syslog.h>
#include <libubus.h>

#include "route_monitor.h"
#include "ubus_actions.h"
#include "subnet.h"
#include "route_info.h"

int nl_socket;
struct socket_info *s_inf;
int exit_flag = 0;

static void sig_handler(int signum);
static void map_signal_handling();
void scan_timeout_cb ( struct uloop_timeout* t );
int found_overlap_cb(struct overlap **overlaps);

struct uloop_timeout scan_timeout = {
    .cb = scan_timeout_cb,
    .time = 3000
};

int (*cb)(struct subnet*[], int);

int main(int argc, char** argv)
{
    int rc = 0;

    map_signal_handling();

    s_inf = malloc(sizeof(struct socket_info));
    if(!s_inf){
		syslog(LOG_ERR, "Failed to assign memory\n");
        rc = 1;
        goto cleanup;
    }

    rc = register_ubus();
    if (rc != 0){
		syslog(LOG_ERR, "Failed to register to ubus\n");
        goto cleanup;
    }

    nl_socket = create_socket(s_inf);
    if (nl_socket <= 0){
        syslog(LOG_ERR, "Failed to create socket, exiting\n");
        rc = 1;
        goto cleanup;
    }
    uloop_timeout_set(&scan_timeout, 3000);
    uloop_timeout_add(&scan_timeout);
    uloop_run();

cleanup:
    ubus_cleanup();
    cleanup_info(s_inf);
    if(nl_socket > 0)
        close(nl_socket);
    return 0;
}

void scan_timeout_cb ( struct uloop_timeout* t )
{
    scan_for_changes(nl_socket, s_inf, found_overlap_cb); 
    uloop_timeout_set(t, 250);
}

int found_overlap_cb(struct overlap **overlaps)
{
    send_data_to_subscribers(overlaps);
}

static void sig_handler(int signum)
{
    uloop_end();
    exit_flag = 1;
}

static void map_signal_handling()
{
    for (int i = 1; i < NSIG; i++) {
        if (i != SIGINT && i != SIGTERM && i != SIGKILL && i != SIGSTOP) {
            signal(i, SIG_IGN);
        }
    }

    signal(SIGINT, sig_handler);
    signal(SIGTERM, sig_handler);
    signal(SIGQUIT, sig_handler);
    signal(SIGABRT, SIG_DFL);
}