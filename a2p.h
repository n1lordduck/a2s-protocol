#ifndef A2S_H
#define A2S_H

#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/time.h>

#define A2S_INFO_RESPONSE 0x49
#define A2S_PLAYER_RESPONSE 0x44
#define A2S_CHALLENGE 0x41
#define A2S_BUF_SIZE 4096
#define A2S_INLINE __attribute__((always_inline)) inline

typedef struct {
    char name[256];
    char map[256];
    char game[256];
    uint8_t players;
    uint8_t max_players;
    uint8_t bots;
    uint8_t vac;
    uint8_t protocol;
} A2SInfo;

typedef struct {
    uint8_t index;
    char name[256];
    int32_t score;
    float duration;
} A2SPlayer;

int a2s_info(const char *ip, uint16_t port, A2SInfo *out);
int a2s_players(const char *ip, uint16_t port, A2SPlayer *out, int max);

#endif

#ifdef A2S_IMPLEMENTATION

// :troll:
static A2S_INLINE uint8_t r8(const uint8_t *b, int *o) { return b[(*o)++]; }
static A2S_INLINE int16_t r16(const uint8_t *b, int *o) { int16_t v = *(const int16_t *)(b + *o); *o += 2; return v; }
static A2S_INLINE int32_t r32(const uint8_t *b, int *o) { int32_t v = *(const int32_t *)(b + *o); *o += 4; return v; }
static A2S_INLINE float rf(const uint8_t *b, int *o) { float v = *(const float *)(b + *o); *o += 4; return v; }

static A2S_INLINE void rs(const uint8_t *b, int *o, char *out) 
{
    const char *s = (const char *)(b + *o);
    int i = 0;
    while ((out[i] = s[i])) i++;
    *o += i + 1;
}

static int sock(const char *ip, uint16_t port, struct sockaddr_in *a, int t) 
{
    int fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (fd < 0) return -1;

    struct timeval tv;
    tv.tv_sec = t / 1000;
    tv.tv_usec = (t % 1000) * 1000;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    int r = 1 << 20;
    setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &r, sizeof(r));

    a->sin_family = AF_INET;
    a->sin_port = htons(port);
    if (inet_pton(AF_INET, ip, &a->sin_addr) != 1) {
        close(fd);
        return -1;
    }

    if (connect(fd, (struct sockaddr *)a, sizeof(*a)) < 0) {
        close(fd);
        return -1;
    }

    return fd;
}

static A2S_INLINE int txrx(int fd, const void *q, int ql, uint8_t *b, int bl) 
{
    if (send(fd, q, ql, 0) < 0) return -1;
    return recv(fd, b, bl, 0);
}

int a2s_info(const char *ip, uint16_t port, A2SInfo *o) {
    struct sockaddr_in a;
    int fd = sock(ip, port, &a, 3000);
    if (fd < 0) return -1;

    static const uint8_t q[] = "\xFF\xFF\xFF\xFF\x54Source Engine Query\x00";
    uint8_t b[A2S_BUF_SIZE];

    int n = txrx(fd, q, sizeof(q) - 1, b, sizeof(b));
    close(fd);
    if (n < 5) return -1;

    int off = 4;
    if (r8(b, &off) != A2S_INFO_RESPONSE) return -1;

    o->protocol = r8(b, &off);
    rs(b, &off, o->name);
    rs(b, &off, o->map);
    rs(b, &off, o->game);

    r16(b, &off);

    o->players = r8(b, &off);
    o->max_players = r8(b, &off);
    o->bots = r8(b, &off);

    off += 3;
    o->vac = r8(b, &off);

    return 0;
}

int a2s_players(const char *ip, uint16_t port, A2SPlayer *out, int max) 
{
    struct sockaddr_in a;
    int fd = sock(ip, port, &a, 3000);
    if (fd < 0) return -1;

    uint8_t q[9] = "\xFF\xFF\xFF\xFF\x55\xFF\xFF\xFF\xFF";
    uint8_t b[A2S_BUF_SIZE];

    int n = txrx(fd, q, 9, b, sizeof(b));
    if (n < 5) { close(fd); return -1; }

    if (b[4] == A2S_CHALLENGE) 
    {
        q[5] = b[5];
        q[6] = b[6];
        q[7] = b[7];
        q[8] = b[8];
        n = txrx(fd, q, 9, b, sizeof(b));
    }

    close(fd);
    if (n < 6) return -1;

    int off = 5;
    int c = r8(b, &off);
    if (c > max) c = max;

    for (int i = 0; i < c; i++) 
    {
        out[i].index = r8(b, &off);
        rs(b, &off, out[i].name);
        out[i].score = r32(b, &off);
        out[i].duration = rf(b, &off);
    }

    return c;
}

#endif
