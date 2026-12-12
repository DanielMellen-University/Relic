#include "rl_internal.h"
#include "../net/udp.h"
#include <string.h>

static rl_str *checked_ip(rl_value val) {
    rl_str *s;
    if (val.k != RL_STR) return NULL;
    s = (rl_str *)val.u.o;
    return memchr(s->data, 0, s->len) ? NULL : s;
}

int rl_bi_udp_bind(rl_ctx *cx, rl_fun *self, int argc, const rl_value *a, rl_value *out) {
    long long id;
    rl_str *ip = checked_ip(a[0]);
    (void)self; (void)argc;
    if (!ip || a[1].k != RL_INT || a[1].u.i < 0 || a[1].u.i > 65535)
        return rl_fail(cx, "host_udp_bind(): expected IPv4 address and port (0..65535)");
    if (!cx->udp_bank) cx->udp_bank = relic_udp_bank_new();
    id = relic_udp_bank_bind(cx->udp_bank, ip->data, (uint16_t)a[1].u.i);
    if (!id) return rl_fail(cx, "host_udp_bind(): could not bind socket");
    *out = rl_int(id);
    return RL_OK;
}

static relic_udp *lookup(rl_ctx *cx, rl_value val) {
    return val.k == RL_INT ? relic_udp_bank_find(cx->udp_bank, val.u.i) : NULL;
}

int rl_bi_udp_port(rl_ctx *cx, rl_fun *self, int argc, const rl_value *a, rl_value *out) {
    relic_udp *socket = lookup(cx, a[0]);
    (void)self; (void)argc;
    if (!socket) return rl_fail(cx, "host_udp_port(): invalid or closed socket");
    *out = rl_int(relic_udp_port(socket));
    return RL_OK;
}

int rl_bi_udp_close(rl_ctx *cx, rl_fun *self, int argc, const rl_value *a, rl_value *out) {
    (void)self; (void)argc;
    if (a[0].k != RL_INT || !relic_udp_bank_close(cx->udp_bank, a[0].u.i))
        return rl_fail(cx, "host_udp_close(): invalid or closed socket");
    *out = rl_none();
    return RL_OK;
}

int rl_bi_udp_send(rl_ctx *cx, rl_fun *self, int argc, const rl_value *a, rl_value *out) {
    relic_udp *socket = lookup(cx, a[0]);
    rl_str *ip = checked_ip(a[1]), *data;
    int result;
    (void)self; (void)argc;
    if (!socket) return rl_fail(cx, "host_udp_send(): invalid or closed socket");
    if (!ip || a[2].k != RL_INT || a[2].u.i < 1 || a[2].u.i > 65535 || a[3].k != RL_STR)
        return rl_fail(cx, "host_udp_send(): expected IPv4 address, port (1..65535) and string data");
    data = (rl_str *)a[3].u.o;
    if (data->len > RELIC_UDP_MAX_PAYLOAD)
        return rl_fail(cx, "host_udp_send(): data exceeds 65507 bytes");
    result = relic_udp_send(socket, ip->data, (uint16_t)a[2].u.i, data->data, data->len);
    if (result < 0) return rl_fail(cx, "host_udp_send(): could not send datagram");
    *out = rl_bool(result);
    return RL_OK;
}

static void put(rl_value map, const char *field, rl_value value) {
    rl_value key = rl_str_c(field);
    rl_map_set((rl_map *)map.u.o, (rl_str *)key.u.o, value);
    rl_release(key);
    rl_release(value);
}

int rl_bi_udp_receive(rl_ctx *cx, rl_fun *self, int argc, const rl_value *a, rl_value *out) {
    relic_udp *socket = lookup(cx, a[0]);
    char data[RELIC_UDP_MAX_PAYLOAD], ip[16];
    size_t bytes;
    uint16_t port;
    int result;
    (void)self; (void)argc;
    if (!socket) return rl_fail(cx, "host_udp_receive(): invalid or closed socket");
    result = relic_udp_receive(socket, data, &bytes, ip, &port);
    if (result < 0) return rl_fail(cx, "host_udp_receive(): could not receive datagram");
    if (!result) {
        *out = rl_none();
        return RL_OK;
    }
    *out = rl_map_new();
    put(*out, "data", rl_str_new(data, bytes));
    put(*out, "address", rl_str_c(ip));
    put(*out, "port", rl_int(port));
    return RL_OK;
}
