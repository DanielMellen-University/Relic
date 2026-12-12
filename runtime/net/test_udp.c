#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include "udp.h"

#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static void pause_briefly(void) { Sleep(1); }
#else
#include <time.h>
static void pause_briefly(void) {
    const struct timespec delay = {0, 1000000};
    nanosleep(&delay, NULL);
}
#endif

static int wait_for_datagram(relic_udp *socket, char *payload, size_t *size,
                             char peer[16], uint16_t *port) {
    int tries;
    for (tries = 0; tries < 250; ++tries) {
        int received = relic_udp_receive(socket, payload, size, peer, port);
        if (received) return received;
        pause_briefly();
    }
    return 0;
}

int main(void) {
    relic_udp *left = relic_udp_bind("127.0.0.1", 0);
    relic_udp *right = relic_udp_bind("127.0.0.1", 0);
    relic_udp *invalid = relic_udp_bind("not an IPv4 address", 0);
    char buffer[RELIC_UDP_MAX_PAYLOAD], peer[16];
    const unsigned char payload[] = {'r', 0, 0xffu};
    const char *const bytes = (const char *)payload;
    size_t size;
    uint16_t sender;
    int result = 1;
    if (!left || !right || invalid || !relic_udp_port(left) || !relic_udp_port(right) ||
        relic_udp_port(left) == relic_udp_port(right)) goto done;
    if (relic_udp_receive(left, buffer, &size, peer, &sender) != 0) goto done;
    if (relic_udp_send(right, "127.0.0.1", 0, bytes, sizeof(payload)) != -1) goto done;
    if (relic_udp_send(right, "127.0.0.1", relic_udp_port(left), bytes, sizeof(payload)) != 1) goto done;
    if (wait_for_datagram(left, buffer, &size, peer, &sender) != 1 ||
        size != sizeof(payload) || memcmp(payload, buffer, size) ||
        strcmp(peer, "127.0.0.1") || sender != relic_udp_port(right)) goto done;
    if (relic_udp_send(left, peer, sender, "", 0) != 1) goto done;
    if (wait_for_datagram(right, buffer, &size, peer, &sender) != 1 ||
        size || sender != relic_udp_port(left)) goto done;
    {
        relic_udp_bank *bank = relic_udp_bank_new();
        long long first = relic_udp_bank_bind(bank, "127.0.0.1", 0);
        int closed = relic_udp_bank_find(bank, first) && relic_udp_bank_close(bank, first);
        long long second = relic_udp_bank_bind(bank, "127.0.0.1", 0);
        int safe = closed && second > first && !relic_udp_bank_find(bank, first) &&
                   !relic_udp_bank_close(bank, first) && relic_udp_bank_find(bank, second);
        relic_udp_bank_free(bank);
        if (!safe) goto done;
    }
    result = 0;
done:
    relic_udp_close(left);
    relic_udp_close(right);
    relic_udp_close(invalid);
    if (result) fputs("UDP loopback expectations failed\n", stderr);
    return result;
}
