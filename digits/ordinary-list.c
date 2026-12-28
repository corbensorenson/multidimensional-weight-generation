// POSIX companion. Authenticate both snapshots, then call the unchanged
// single-export interface once per available position. No model code.
#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#else
#define _POSIX_C_SOURCE 200809L
#endif
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <zlib.h>
#if defined(__APPLE__) && !defined(USE_OPENSSL)
#include <CommonCrypto/CommonDigest.h>
#else
#include <openssl/evp.h>
#endif

enum { N = 10, BYTES = 2076 };
typedef struct {
    const char *id, *seed, *digest;
    const unsigned char *packet;
    unsigned expected, hits, ties;
} Slot;

static void need(int ok, const char *why) {
    if (!ok) { fprintf(stderr, "Ordinary list refused: %s\n", why); exit(1); }
}

static void verify(const unsigned char *p, size_t n, const char *pin) {
    unsigned char d[32];
    need(strlen(pin) == 64, "digest length");
#if defined(__APPLE__) && !defined(USE_OPENSSL)
    need(CC_SHA256(p, (CC_LONG)n, d) != NULL, "SHA256");
#else
    unsigned count = 0;
    need(EVP_Digest(p, n, d, &count, EVP_sha256(), NULL) == 1 && count == 32, "SHA256");
#endif
    const char *hex = "0123456789abcdef";
    for (int i = 0; i < 32; i++)
        need(pin[2*i] == hex[d[i] >> 4] && pin[2*i+1] == hex[d[i] & 15], "identity");
}

static size_t snapshot(int dir, const char *name, unsigned char *p, size_t cap, const char *pin) {
    int fd = openat(dir, name, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    struct stat st;
    need(fd >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_nlink == 1 &&
         st.st_size >= 0 && (uint64_t)st.st_size <= cap, name);
    size_t n = 0;
    while (n < (size_t)st.st_size) {
        ssize_t got = read(fd, p + n, (size_t)st.st_size - n);
        need(got > 0, "short file");
        n += (size_t)got;
    }
    unsigned char end;
    need(read(fd, &end, 1) == 0 && !close(fd), "file extent");
    verify(p, n, pin);
    return n;
}

static unsigned decimal(const char *s, unsigned high) {
    uint64_t v = 0;
    need(*s && strlen(s) <= 10 && (*s != '0' || !s[1]), "decimal");
    for (; *s; s++) {
        need(*s >= '0' && *s <= '9', "digits");
        v = v*10 + (*s-'0');
    }
    need(v <= high, "integer range");
    return (unsigned)v;
}

static uint32_t word(const unsigned char *p) {
    return p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}

static void preflight(Slot slots[N], char *line, const unsigned char *b, size_t n) {
    const uint32_t header[] = {0x37333149,7,7,8,8,8,511};
    for (int i = 0; i < N; i++) {
        Slot *s = slots+i;
        char id[4], *field[6];
        snprintf(id, sizeof id, "O%02d", i+1);
        for (int j = 0; j < 6; j++) {
            field[j] = line;
            line += strcspn(line, "\t\n");
            need(*line == (j == 5 ? '\n' : '\t'), "six fields and LF");
            *line++ = 0;
        }
        s->id = field[0]; s->seed = field[1];
        need(!strcmp(s->id, id) && !strcmp(field[2],"EMA"), "position or role");
        need(decimal(s->seed, UINT32_MAX) > 0, "zero seed");
        for (int j = 0; j < i; j++) need(strcmp(slots[j].seed, s->seed), "duplicate seed");
        if (!strcmp(field[3],"FAILED")) {
            need(!strcmp(field[4],"-") && !strcmp(field[5],"-"), "failure evidence");
            continue;
        }
        need(!strcmp(field[3],"OK") && n >= BYTES, "status or packet count");
        s->expected = decimal(field[4],10000);
        s->digest = field[5];
        verify(b, BYTES, s->digest);
        for (int j = 0; j < i; j++)
            need(!slots[j].digest || strcmp(slots[j].digest, s->digest), "duplicate packet");
        for (int j = 0; j < 7; j++) need(word(b+4*j) == header[j], "I137 header");
        need(word(b+2072) == crc32(0,b,2072), "I137 checksum");
        for (int j = 0; j < 511; j++)
            need((word(b+28+4*j) & 0x7f800000u) != 0x7f800000u, "nonfinite word");
        s->packet = b;
        b += BYTES;
        n -= BYTES;
    }
    need(!*line && !n, "extra positions or bytes");
}

// Only fixed arguments, no shell and no paths taken from the list.
static void evaluate(Slot *s, char **a) {
    int fd = open(a[3], O_CREAT | O_EXCL | O_WRONLY, 0600);
    need(fd >= 0 && write(fd, s->packet, BYTES) == BYTES && !close(fd), "temporary packet");
    int channel[2];
    need(!pipe(channel), "pipe");
    pid_t child = fork();
    need(child >= 0, "fork");
    if (!child) {
        close(channel[0]);
        if (dup2(channel[1], STDOUT_FILENO) < 0 || setenv("I137_SHA256",s->digest,1)) _exit(126);
        close(channel[1]);
        execl(a[2], a[2], a[1], a[4], a[5], a[3], (char *)NULL);
        _exit(127);
    }
    close(channel[1]);
    char reply[256], expected[256];
    size_t used = 0;
    while (used < sizeof reply) {
        ssize_t r = read(channel[0], reply+used, sizeof reply-used);
        if (r < 0 && errno == EINTR) continue;
        if (r < 0) { used = sizeof reply; break; }
        if (!r) break;
        used += (size_t)r;
    }
    close(channel[0]);
    int status;
    pid_t ended;
    do { ended = waitpid(child, &status, 0); } while (ended < 0 && errno == EINTR);
    need(!unlink(a[3]), "packet cleanup");
    need(ended == child && WIFEXITED(status) && WEXITSTATUS(status) == 0, s->id);
    need(used < sizeof reply, "response size");
    reply[used] = 0;
    const char *fmt = "local 511 I137 (role unverified) hits %u/10000 ties %u sha256 %s\n";
    need(sscanf(reply, "local 511 I137 (role unverified) hits %5u/10000 ties %5u",
                &s->hits, &s->ties) == 2 && s->hits <= 10000 && s->ties <= 10000,
         "response counts");
    int len = snprintf(expected, sizeof expected, fmt, s->hits, s->ties, s->digest);
    need(len > 0 && (size_t)len == used && !memcmp(reply, expected, used), "response identity or format");
}

int main(int argc, char **argv) {
    need(argc == 8, "use evaluate-ordinary");
    int dir = open(argv[1],O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    need(dir >= 0,"directory");
    unsigned char list[4097], data[N*BYTES];
    size_t len = snapshot(dir,"ordinary.tsv",list,sizeof list-1,argv[6]);
    size_t bytes = snapshot(dir,"ordinary.bin",data,sizeof data,argv[7]);
    close(dir);
    for (size_t i=0; i<len; i++)
        need(list[i]=='\t' || list[i]=='\n' || (list[i]>=33 && list[i]<=126),"list characters");
    list[len]=0;
    Slot slots[N] = {0};
    preflight(slots, (char *)list, data, bytes);
    for (int i=0; i<N; i++) if (slots[i].packet) evaluate(&slots[i],argv);
    int incomplete=0, mismatch=0;
    puts("slot seed role hits rows ties expected status");
    for (int i=0; i<N; i++) {
        Slot *s=slots+i;
        printf("%s %s EMA ",s->id,s->seed);
        if (!s->packet) {
            puts("- - - - FAILED");
            incomplete=1;
        } else {
            int same = s->hits == s->expected;
            printf("%u 10000 %u %u %s\n",s->hits,s->ties,s->expected,same?"match":"MISMATCH");
            mismatch |= !same;
        }
    }
    need(!fflush(stdout) && !ferror(stdout),"stdout");
    return mismatch ? 2 : incomplete ? 3 : 0;
}
