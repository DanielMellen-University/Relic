#include "udp.h"
#include <limits.h>
#include <stdlib.h>

#define BANK_SIZE 64

typedef struct {
    long long id;
    relic_udp *udp;
} slot;

struct relic_udp_bank {
    long long last_id;
    slot sockets[BANK_SIZE];
};

relic_udp_bank *relic_udp_bank_new(void) {
    return (relic_udp_bank *)calloc(1, sizeof(relic_udp_bank));
}

void relic_udp_bank_free(relic_udp_bank *bank) {
    size_t i;
    if (!bank) return;
    for (i = 0; i < BANK_SIZE; ++i) relic_udp_close(bank->sockets[i].udp);
    free(bank);
}

long long relic_udp_bank_bind(relic_udp_bank *bank, const char *address, uint16_t port) {
    size_t i;
    relic_udp *udp;
    if (!bank || bank->last_id == LLONG_MAX) return 0;
    for (i = 0; i < BANK_SIZE && bank->sockets[i].udp; ++i) {}
    if (i == BANK_SIZE) return 0;
    udp = relic_udp_bind(address, port);
    if (!udp) return 0;
    bank->sockets[i].udp = udp;
    return bank->sockets[i].id = ++bank->last_id;
}

static slot *find_slot(relic_udp_bank *bank, long long id) {
    size_t i;
    if (!bank || id <= 0) return NULL;
    for (i = 0; i < BANK_SIZE; ++i)
        if (bank->sockets[i].udp && bank->sockets[i].id == id) return &bank->sockets[i];
    return NULL;
}

relic_udp *relic_udp_bank_find(relic_udp_bank *bank, long long id) {
    slot *entry = find_slot(bank, id);
    return entry ? entry->udp : NULL;
}

int relic_udp_bank_close(relic_udp_bank *bank, long long id) {
    slot *entry = find_slot(bank, id);
    if (!entry) return 0;
    relic_udp_close(entry->udp);
    entry->udp = NULL;
    return 1;
}
