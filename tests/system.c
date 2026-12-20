#define _DARWIN_C_SOURCE
#define _DEFAULT_SOURCE
#include "check.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#define OWN(name) own_##name
#include "../src/memory.c"
#ifdef __ARM_FEATURE_SHA2
enum { accelerated = 1 };
#undef __ARM_FEATURE_SHA2
#else
enum { accelerated = 0 };
#endif
#define sg_sha_start own_sha_start
#define sg_sha_add own_sha_add
#define sg_sha_end own_sha_end
#include "../src/sha256.c"
#undef sg_sha_start
#undef sg_sha_add
#undef sg_sha_end

/* Everything written to replace the C library, compared with the library of
 * this host. The program itself does not use that library. */
static uint64_t seed = 88172645463325252u;
static uint64_t draw(void) { seed ^= seed << 13; seed ^= seed >> 7; return seed ^= seed << 17; }
static int sign(int x) { return (x > 0)-(x < 0); }

static void memory(void) {
    enum { MOST = 1 << 17, ROOM = MOST+512 };
    static uint8_t start[ROOM], a[ROOM], b[ROOM];
    uint64_t cases = 0;
    for (unsigned i = 0; i < ROOM; ++i) start[i] = (uint8_t)draw();
    for (unsigned k = 0; k < 400000; ++k) {
        size_t n = k < 330*256 ? k/256 : k%64 ? draw()%1200 : draw()%MOST;
        size_t span = n < 1200 ? 2048 : ROOM, d = draw()%(span-n), s = draw()%(span-n);
        if (k%3) s = d+draw()%200 < span-n ? d+draw()%64 : s; /* near and overlapping */
        if (s > span-n) s = span-n;
        memcpy(a, start, span);
        memcpy(b, start, span);
        CHECK(own_memmove(a+d, a+s, n) == a+d);
        memmove(b+d, b+s, n);
        CHECK(!memcmp(a, b, span));
        size_t gap = d > s ? d-s : s-d;
        if (gap >= n) {
            CHECK(own_memcpy(a+s, a+d, n) == a+s);
            memcpy(b+s, b+d, n);
            CHECK(!memcmp(a, b, span));
        }
        int v = (int)(draw()%600)-300;
        CHECK(own_memset(a+d, v, n) == a+d);
        memset(b+d, v, n);
        CHECK(!memcmp(a, b, span));
        memcpy(a, start, span);
        memcpy(b, start, span);
        if (n && k%2) b[d+draw()%n] ^= (uint8_t)(1u << draw()%8);
        if (n && k%5 == 1) b[d+draw()%n] ^= (uint8_t)(1u << draw()%8);
        CHECK(sign(own_memcmp(a+d, b+d, n)) == sign(memcmp(a+d, b+d, n)));
        ++cases;
    }
    printf("memory: %" PRIu64 " moves, copies, fills and comparisons up to %u bytes\n", cases, MOST);
}

/* What the command line accepted through strtoull. */
static bool before(const char *s, unsigned long long max, unsigned long long *out) {
    char *end;
    errno = 0;
    *out = strtoull(s, &end, !strncmp(s, "0x", 2) ? 16 : 10);
    return !errno && !*end && *out <= max && *s >= '0' && *s <= '9';
}

static void text(void) {
    static const char letters[] = "00123456789abcdefABCDEFxX +-g/:@`";
    for (unsigned k = 0; k < 2000000; ++k) {
        char a[32], b[32], x[200], y[200];
        unsigned n = draw()%24, m = draw()%24;
        for (unsigned i = 0; i < n; ++i) a[i] = letters[draw()%(k%2 ? 11 : sizeof letters-1)];
        a[n] = 0;
        if (k%4 > 1 && n > 2) { a[0] = '0'; a[1] = 'x'; }
        uint64_t max = k%3 ? UINT64_MAX-1 : k%2 ? 255 : draw(), v = 0;
        unsigned long long w = 0;
        bool good = sg_number(a, max, &v);
        CHECK(good == before(a, max, &w) && (!good || v == w));
        memcpy(b, a, sizeof b);
        b[m < n ? m : n] = k%5 ? 0 : 'x';
        b[n] = 0;
        CHECK(sg_len(a) == strlen(a) && sg_equal(a, b) == !strcmp(a, b));
        CHECK(sg_starts(a, b) == !strncmp(a, b, strlen(b)) && sg_last(a, '0') == strrchr(a, '0'));
        unsigned u = (unsigned)(draw() >> draw()%64);
        unsigned long l = (unsigned long)(draw() >> draw()%64);
        unsigned long long q = draw() >> draw()%64;
        size_t size = k%4 ? sizeof x : 1+draw()%60;
#define FORMAT "%s|%u|%x|%02x|%06x|%08x|%lu|%lx|%llu|%llx|%016llx|%04llu|%02u", \
               a, u, u, u & 255, u, u, l, l, q, q, q, q, u
        int want = snprintf(x, size, FORMAT);
        CHECK(sg_format(y, size, FORMAT) == (size_t)want && !strcmp(x, y));
    }
    unsigned dates = 0;
    for (uint64_t s = 0; s < UINT64_MAX/1000000000; s += 1+draw()%(s < 6000000000 ? 90000 : 900000), ++dates) {
        char x[40], y[SG_UTC];
        time_t t = (time_t)s;
        CHECK(strftime(x, sizeof x, "%Y-%m-%dT%H:%M:%SZ", gmtime(&t)));
        sg_utc(y, s);
        CHECK(!strcmp(x, y));
    }
    printf("text: 2000000 numbers, strings and formats, %u dates from 1970 to 2554\n", dates);
}

static void output(void) {
    int fd[2];
    char buf[7], all[4000], got[4000];
    CHECK(!pipe(fd));
    sg_text t = {.buf = buf, .size = sizeof buf, .fd = fd[1]};
    size_t n = 0;
    for (unsigned i = 0; i < 300; ++i) {
        sg_print(&t, "%u,%s;", i, i%3 ? "" : "abcdefghij");
        n += (size_t)snprintf(all+n, sizeof all-n, "%u,%s;", i, i%3 ? "" : "abcdefghij");
    }
    CHECK(sg_flush(&t) && t.total == n && !close(fd[1]));
    size_t m = 0;
    for (ssize_t r; (r = read(fd[0], got+m, sizeof got-m)) > 0; ) m += (size_t)r;
    CHECK(m == n && !memcmp(all, got, n) && !close(fd[0]));
    sg_print(&t, "lost");
    CHECK(!sg_flush(&t) && t.failed && !sg_flush(&t));
    /* A file that may hold 5 bytes takes part of a write, then refuses. */
    FILE *f = tmpfile();
    struct rlimit old, few;
    CHECK(f && !getrlimit(RLIMIT_FSIZE, &old));
    few = old;
    few.rlim_cur = 5;
    void (*handler)(int) = signal(SIGXFSZ, SIG_IGN);
    CHECK(!setrlimit(RLIMIT_FSIZE, &few));
    t = (sg_text){.buf = buf, .size = sizeof buf, .fd = fileno(f)};
    sg_print(&t, "1234567");
    bool complete = sg_flush(&t);
    CHECK(!setrlimit(RLIMIT_FSIZE, &old));
    signal(SIGXFSZ, handler);
    CHECK(!complete && pread(fileno(f), got, 10, 0) == 5 && !memcmp(got, "12345", 5) && !fclose(f));
    puts("output: buffered bytes complete and in order, failed and partial writes are reported");
}

/* 0: ends normally, else how the child touching that byte was stopped. */
static int touch(uint8_t *p) {
    fflush(stdout);
    pid_t pid = fork();
    int status;
    CHECK(pid >= 0);
    if (!pid) { /* not the sanitizer's handlers */
        signal(SIGSEGV, SIG_DFL);
        signal(SIGBUS, SIG_DFL);
        *(volatile uint8_t *)p = 1;
        _exit(0);
    }
    CHECK(waitpid(pid, &status, 0) == pid);
    return status;
}

static void pages(void) {
    static const size_t sizes[] = {64, 4096, 65536, 65600, sizeof(sg_runtime), 2000000};
    for (unsigned i = 0; i < sizeof sizes/sizeof *sizes; ++i) {
        size_t n = sizes[i];
        uint8_t *p = sg_map(n);
        CHECK(p && !((uintptr_t)p%64));
        for (size_t j = 0; j < n; ++j) CHECK(!p[j]);
        memset(p, 255, n);
        CHECK(!touch(p) && !touch(p+n-1) && touch(p+(n+63)/64*64));
        sg_unmap(p, n);
        CHECK(touch(p));
    }
    sg_unmap(NULL, 1);
    puts("pages: zeroed, writable to the last byte; overrun and use after release stop the process");
}

static void digests(void) {
    static uint8_t data[4096];
    for (unsigned i = 0; i < sizeof data; ++i) data[i] = (uint8_t)draw();
    for (unsigned n = 0; n < 2000; ++n) {
        sg_sha h, p;
        sg_sha_start(&h);
        own_sha_start(&p);
        for (unsigned i = 0; i < n; ) {
            unsigned part = 1+draw()%(n-i);
            sg_sha_add(&h, data+i, part);
            i += part;
        }
        own_sha_add(&p, data, n);
        sg_digest a = sg_sha_end(&h), b = own_sha_end(&p);
        CHECK(!memcmp(&a, &b, sizeof a));
    }
    printf("digests: 2000 lengths equal the portable version, %s\n",
           accelerated ? "ARMv8 instructions" : "no ARMv8 instructions in this build");
}

static void files(void) {
    char dir[] = "/tmp/sg-fresh.XXXXXX", name[64], other[64];
    CHECK(mkdtemp(dir));
    char *end = name+snprintf(name, sizeof name, "%s/f.", dir);
    snprintf(other, sizeof other, "%s/f.fffffe", dir);
    int fd = open(other, O_WRONLY|O_CREAT, 0600);
    CHECK(fd >= 0 && !close(fd));
    snprintf(other, sizeof other, "%s/f.ffffff", dir);
    CHECK(!symlink("target", other)); /* dangling: opening it would create a file */
    struct stat info;
    fd = sg_fresh(name, end, 0xfffffe);
    CHECK(fd >= 0 && !strcmp(end, "000000") && !fstat(fd, &info) && (info.st_mode & 0777) == 0600);
    CHECK(fcntl(fd, F_GETFD) == FD_CLOEXEC && !close(fd) && !unlink(name) && !unlink(other));
    snprintf(other, sizeof other, "%s/target", dir);
    CHECK(access(other, F_OK));
    snprintf(other, sizeof other, "%s/f.fffffe", dir);
    CHECK(!unlink(other) && !rmdir(dir) && sg_fresh(name, end, 0) < 0);
    puts("files: a fresh name skips what exists, follows no link and is private");
}

int main(void) {
    memory();
    text();
    output();
    pages();
    digests();
    files();
    return 0;
}
