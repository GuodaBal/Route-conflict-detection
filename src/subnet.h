struct subnet{
    unsigned long start_ip;
    unsigned long end_ip;
    char name[30];
};

struct overlap{
    char net1[30];
    char net2[30];
};

extern struct subnet* create_subnet(const char* ip, int prefix, char *ifname);
extern struct overlap** find_subnet_overlaps(struct subnet** networks, int max_overlaps);