#ifndef RELIC_NATIVE_UDP_H
#define RELIC_NATIVE_UDP_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RELIC_UDP_MAX_PAYLOAD 65507u

typedef struct relic_udp relic_udp;

/* Numeric IPv4 only. Port zero chooses an available local port. */
relic_udp *relic_udp_bind(const char *address, uint16_t port);
uint16_t relic_udp_port(const relic_udp *socket);
void relic_udp_close(relic_udp *socket);

/* 1 on success, 0 if the operation would block, -1 on error. */
int relic_udp_send(relic_udp *socket, const char *address, uint16_t port,
                   const char *data, size_t size);
/* Supply RELIC_UDP_MAX_PAYLOAD bytes and 16 characters for the sender address. */
int relic_udp_receive(relic_udp *socket, char *data, size_t *size,
                      char address[16], uint16_t *port);

/* Language runtimes own a bank per program and never expose OS descriptors. */
typedef struct relic_udp_bank relic_udp_bank;
relic_udp_bank *relic_udp_bank_new(void);
void relic_udp_bank_free(relic_udp_bank *bank);
long long relic_udp_bank_bind(relic_udp_bank *bank, const char *address, uint16_t port);
relic_udp *relic_udp_bank_find(relic_udp_bank *bank, long long id);
int relic_udp_bank_close(relic_udp_bank *bank, long long id);

#ifdef __cplusplus
}
#endif
#endif
