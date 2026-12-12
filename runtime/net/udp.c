#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include "udp.h"

#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef SOCKET udp_fd;
typedef int udp_socklen;
typedef int udp_result;
#define UDP_INVALID INVALID_SOCKET
#define close_fd closesocket
static int retry_error(void) { return WSAGetLastError() == WSAEINTR; }
static int would_block(void) { return WSAGetLastError() == WSAEWOULDBLOCK; }
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int udp_fd;
typedef socklen_t udp_socklen;
typedef ssize_t udp_result;
#define UDP_INVALID (-1)
#define close_fd close
static int retry_error(void) { return errno == EINTR; }
static int would_block(void) { return errno == EAGAIN || errno == EWOULDBLOCK; }
#endif

struct relic_udp {
    udp_fd fd;
    uint16_t port;
};

static int make_address(const char *ip, uint16_t port, struct sockaddr_in *addr) {
    memset(addr, 0, sizeof(*addr));
    addr->sin_family = AF_INET;
    addr->sin_port = htons(port);
    return inet_pton(AF_INET, ip, &addr->sin_addr) == 1;
}

static int nonblocking(udp_fd fd) {
#ifdef _WIN32
    u_long enabled = 1;
    return ioctlsocket(fd, FIONBIO, &enabled) == 0 &&
           SetHandleInformation((HANDLE)fd, HANDLE_FLAG_INHERIT, 0);
#else
    int flags = fcntl(fd, F_GETFL);
    return flags != -1 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0 &&
           fcntl(fd, F_SETFD, FD_CLOEXEC) == 0;
#endif
}

relic_udp *relic_udp_bind(const char *ip, uint16_t port) {
    struct sockaddr_in addr;
    udp_socklen size = sizeof(addr);
    udp_fd fd = UDP_INVALID;
    relic_udp *out;
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return NULL;
#endif
    if (!make_address(ip, port, &addr)) goto fail;
    fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (fd == UDP_INVALID || !nonblocking(fd) ||
        bind(fd, (struct sockaddr *)&addr, size) != 0 ||
        getsockname(fd, (struct sockaddr *)&addr, &size) != 0) goto fail;

    out = (relic_udp *)malloc(sizeof(*out));
    if (!out) goto fail;
    out->fd = fd;
    out->port = ntohs(addr.sin_port);
    return out;

fail:
    if (fd != UDP_INVALID) close_fd(fd);
#ifdef _WIN32
    WSACleanup();
#endif
    return NULL;
}

uint16_t relic_udp_port(const relic_udp *udp) { return udp->port; }

void relic_udp_close(relic_udp *udp) {
    if (!udp) return;
    close_fd(udp->fd);
    free(udp);
#ifdef _WIN32
    WSACleanup();
#endif
}

int relic_udp_send(relic_udp *udp, const char *ip, uint16_t port,
                   const char *data, size_t size) {
    struct sockaddr_in addr;
    udp_result result;
    if (size > RELIC_UDP_MAX_PAYLOAD || !port || !make_address(ip, port, &addr)) return -1;
    do {
        result = sendto(udp->fd, data, (int)size, 0, (struct sockaddr *)&addr, sizeof(addr));
    } while (result < 0 && retry_error());
    if (result < 0) return would_block() ? 0 : -1;
    return (size_t)result == size ? 1 : -1;
}

int relic_udp_receive(relic_udp *udp, char *data, size_t *size,
                      char ip[16], uint16_t *port) {
    struct sockaddr_in addr;
    udp_socklen addr_size;
    udp_result result;
    do {
        addr_size = sizeof(addr);
        result = recvfrom(udp->fd, data, RELIC_UDP_MAX_PAYLOAD, 0,
                          (struct sockaddr *)&addr, &addr_size);
    } while (result < 0 && retry_error());
    if (result < 0) return would_block() ? 0 : -1;
    if (!inet_ntop(AF_INET, &addr.sin_addr, ip, 16)) return -1;
    *port = ntohs(addr.sin_port);
    *size = (size_t)result;
    return 1;
}
