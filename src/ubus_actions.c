#include <libubox/blobmsg_json.h>
#include <libubus.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>

#include "subnet.h"
#include "ubus_actions.h"

static struct ubus_context *ctx;

static const struct ubus_method subnet_conflict_methods[] = {};

static struct ubus_object_type subnet_conflict_object_type =
	UBUS_OBJECT_TYPE("subnet_conflict", subnet_conflict_methods);

static struct ubus_object subnet_conflict_object = {
	.name = "subnet_conflict",
	.type = &subnet_conflict_object_type,
	.methods = subnet_conflict_methods,
	.n_methods = ARRAY_SIZE(subnet_conflict_methods)
};

extern void send_data_to_subscribers(struct overlap **overlaps)
{   
	syslog(LOG_INFO, "Sending information to subscribers");
	struct blob_buf b = {};
	
	blob_buf_init(&b, 0);

	int i = 0;
	while(overlaps[i]){
		void *entry = blobmsg_open_table(&b, NULL);
		blobmsg_add_string(&b, "network 1", overlaps[i]->net1);
		blobmsg_add_string(&b, "network 2", overlaps[i]->net2);
		blobmsg_close_table(&b, entry);
		i++;
	}
	if(i > 0)
		ubus_notify(ctx, &subnet_conflict_object, "overlapping_subnets", b.head, 1000);
	blob_buf_free(&b);
	syslog(LOG_INFO, "Found %d overlaps", i);
}

extern void ubus_cleanup()
{
	if(ctx)
		ubus_free(ctx);
	uloop_done();
}

extern int register_ubus()
{
	uloop_init();
	ctx = ubus_connect(NULL);
	if (!ctx) {
		syslog(LOG_ERR, "Failed to connect to ubus\n");
		return 1;
	}
	ubus_add_uloop(ctx);
	int rc = ubus_add_object(ctx, &subnet_conflict_object);
	return rc;
}