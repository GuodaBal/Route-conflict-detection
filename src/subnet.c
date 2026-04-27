#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <syslog.h>

#include "subnet.h"

static int subnet_size_from_pref(int prefix);
static int subnets_overlap(struct subnet* net1, struct subnet* net2);

extern struct subnet* create_subnet(const char* ip, int prefix, char *ifname)
{
    struct subnet *net = malloc(sizeof(struct subnet));
    if (net == NULL){
        syslog(LOG_ERR, "Failed to assign memory");
        return NULL;
    }
        
    int size = subnet_size_from_pref(prefix);
    if (size == 0){
        syslog(LOG_ERR, "Found invalid prefix");
        free(net);
        return NULL;
    }

    char tmp[20] = "";
    strncpy(tmp, ip, 20);
    char *substr = strtok(tmp, ".");
    int octets[4];
    for (int i = 0; i < 4; i++){
        if (substr == NULL)
            return NULL;
        char *pEnd;
        octets[i] = strtol(substr, &pEnd, 10);
        substr = strtok(NULL, ".");
    }
    net->start_ip = (octets[0] << 24) | (octets[1] << 16) | (octets[2] << 8) | octets[3];
    net->end_ip = net->start_ip + size - 1;
    snprintf(net->name, sizeof(net->name), "%s %s/%u", ifname, ip, prefix);
    return net;
}

extern struct overlap** find_subnet_overlaps(struct subnet** networks, int max_overlaps)
{
    struct overlap **overlaps_list = malloc(sizeof(struct overlap*) * (max_overlaps + 1));
    if(!overlaps_list){
        syslog(LOG_ERR, "Malloc failed");
        return NULL;
    }
    int i = 0, overlaps_count = 0;
    while(networks[i]){
		int j = i + 1;
		while(networks[j]){
            if(subnets_overlap(networks[i], networks[j]) && overlaps_count < max_overlaps){
                overlaps_list[overlaps_count] = malloc(sizeof(struct overlap));
                    if(!overlaps_list[overlaps_count]){
                        syslog(LOG_ERR, "Malloc failed");
                        return NULL;
                    }
                strncpy(overlaps_list[overlaps_count]->net1, networks[i]->name, sizeof(overlaps_list[overlaps_count]->net1));
                strncpy(overlaps_list[overlaps_count]->net2, networks[j]->name, sizeof(overlaps_list[overlaps_count]->net2));
                overlaps_count++;
			}
			j++;
		}
		i++;
	}
    overlaps_list[overlaps_count] = NULL;
    return overlaps_list;
}

static int subnet_size_from_pref(int prefix)
{
    int size = 0;
    if(prefix >= 0 && prefix <= 32)
        size = 1U << (32 - prefix);
    return size;
}

static int subnets_overlap(struct subnet* net1, struct subnet* net2)
{
    if(net1->start_ip <= net2->start_ip && net1->end_ip >= net2->start_ip)
    {
        return 1;
    }
    if(net2->start_ip <= net1->start_ip && net2->end_ip >= net1->start_ip)
    {
        return 1;
    }
    return 0;
}

