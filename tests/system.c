#define _DARWIN_C_SOURCE
#define _DEFAULT_SOURCE
#include "check.h"
#include "system.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#ifdef __aarch64__
static uint64_t dczid; /* what memset is told the processor reports */
#define DCZID(x) ((x) = dczid)
#endif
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

#ifdef __APPLE__
/* Exits, so that what a build records at exit is still recorded. */
static void trapped(int which) { exit(which == SIGTRAP || which == SIGILL ? 0 : 1); }
static bool stops(bool fill) {
    fflush(stdout);
    pid_t pid = fork();
    int status;
    CHECK(pid >= 0);
    if (!pid) {
        signal(SIGTRAP, trapped);
        signal(SIGILL, trapped);
        uint8_t a[8] = {0}, b[9] = {0};
        volatile size_t n = sizeof b, room = sizeof a;
        if (fill) own___memset_chk(a, 1, n, room);
        else own___memcpy_chk(a, b, n, room);
        _exit(2);
    }
    CHECK(waitpid(pid, &status, 0) == pid);
    return WIFEXITED(status) && !WEXITSTATUS(status);
}
#endif

static void memory(void) {
    enum { MOST = 1 << 17, ROOM = MOST+512 };
    static uint8_t start[ROOM], a[ROOM], b[ROOM];
    uint64_t cases = 0;
    for (unsigned i = 0; i < ROOM; ++i) start[i] = (uint8_t)draw();
#ifdef __aarch64__
    uint64_t real;
    __asm__("mrs %0, dczid_el0" : "=r"(real));
#endif
    for (unsigned k = 0; k < 400000; ++k) {
#ifdef __aarch64__
        dczid = k%2 ? real : 16; /* or clearing by cache line refused */
#endif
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
        int v = k/2%2 ? 0 : (int)(draw()%600)-300;
        CHECK(own_memset(a+d, v, n) == a+d);
        memset(b+d, v, n);
        CHECK(!memcmp(a, b, span));
#ifdef __APPLE__
        if (k%7 == 3) {
            own_bzero(a+s, n);
            memset(b+s, 0, n);
            CHECK(!memcmp(a, b, span));
        }
#endif
        memcpy(a, start, span);
        memcpy(b, start, span);
        if (n && k%2) b[d+draw()%n] ^= (uint8_t)(1u << draw()%8);
        if (n && k%5 == 1) b[d+draw()%n] ^= (uint8_t)(1u << draw()%8);
        CHECK(sign(own_memcmp(a+d, b+d, n)) == sign(memcmp(a+d, b+d, n)));
#ifndef __APPLE__
        CHECK(!own_bcmp(a+d, b+d, n) == !memcmp(a+d, b+d, n));
#endif
        ++cases;
    }
    /* One bit differs in otherwise constant data, so that a byte compared with
     * any but its counterpart goes unnoticed or the difference does. */
    for (unsigned n = 1; n < 200; ++n) for (unsigned i = 0; i < n; ++i) for (unsigned k = 0; k < 4; ++k, ++cases) {
        unsigned d = 64+(k & 1)*(i%31), s = 64+(k >> 1)*(n%29);
        memset(a, 0, 400);
        memset(b, 0, 400);
        a[d+i] = (uint8_t)(1u << (i+n)%8);
        CHECK(own_memcmp(a+d, b+s, n) > 0 && own_memcmp(b+s, a+d, n) < 0);
        a[d+i] = 0;
        a[d-1] = a[d+n] = 1;
        CHECK(!own_memcmp(a+d, b+s, n));
    }
    printf("memory: %" PRIu64 " moves, copies, fills and comparisons up to %u bytes\n", cases, MOST);
#ifdef __aarch64__
    if (real & 16) puts("memory: this processor refuses clearing by cache line; zero fills also as if not");
    else printf("memory: this processor clears %u bytes at once; zero fills also as if it refused\n",
                4u << (real & 15));
#endif
#ifdef __APPLE__
    uint8_t to[8], from[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    CHECK(own___memcpy_chk(to, from, 8, 8) == to && !memcmp(to, from, 8));
    CHECK(own___memset_chk(to, 9, 8, 8) == to && to[0] == 9 && to[7] == 9 && stops(false) && stops(true));
    puts("memory: a checked copy or fill past its room stops the process");
#endif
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
        if (k < 16) { /* limits below a single digit */
            snprintf(a, sizeof a, k < 8 ? "%u" : "0x%x", k%8*2);
            max = k%8;
        }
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
        int sign = k%2 ? -1 : 1, i = k%1009 ? sign*(int)(u >> 1) : INT_MIN;
        long sl = sign*(long)(l >> 1);
        long long sq = k%1013 ? sign*(long long)(q >> 1) : LLONG_MIN;
        size_t size = k%4 ? sizeof x : 1+draw()%60;
#define FORMAT "%s|%u|%x|%02x|%06x|%08x|%lu|%lx|%llu|%llx|%016llx|%04llu|%02u|%d|%ld|%lld|%05d|" \
               "%08lld|%1d|%09u|%%", a, u, u, u & 255, u, u, l, l, q, q, q, q, u, i, sl, sq, i % 1000, \
               sq % 100000, i % 10, u
        int want = snprintf(x, size, FORMAT);
        CHECK(sg_format(y, size, FORMAT) == (size_t)want && !strcmp(x, y));
    }
    /* A conversion of a type not known here ends the text before it. */
    char y[8];
    CHECK(sg_format(y, sizeof y, "a%cb", 'x') == 1 && !strcmp(y, "a"));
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

static ssize_t single(int fd, const void *p, size_t n) { return write(fd, p, n > 1 ? 1 : n); }
static ssize_t nothing(int fd, const void *p, size_t n) {
    (void)fd; (void)p; (void)n;
    return 0;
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
    /* One byte at a time. */
    sg_system real = sg_os;
    CHECK(!pipe(fd));
    sg_os.write = single;
    t = (sg_text){.buf = buf, .size = sizeof buf, .fd = fd[1]};
    sg_print(&t, "%s", "abcdefghij");
    CHECK(sg_flush(&t) && !close(fd[1]) && read(fd[0], got, sizeof got) == 10 && !memcmp(got, "abcdefghij", 10));
    CHECK(!close(fd[0]));
    sg_os = real;
    sg_print(&t, "lost");
    CHECK(!sg_flush(&t) && t.failed && !sg_flush(&t));
    /* A write that takes nothing and reports no error. */
    sg_os.write = nothing;
    t = (sg_text){.buf = buf, .size = sizeof buf, .fd = 1};
    sg_print(&t, "x");
    CHECK(!sg_flush(&t) && t.failed);
    sg_os = real;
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
    static const size_t sizes[] = {4096, 65535, 65536, 65537, 65600, sizeof(sg_runtime), 2000000};
    for (unsigned i = 0; i < 129+sizeof sizes/sizeof *sizes; ++i) {
        size_t n = i < 129 ? i+1 : sizes[i-129];
        uint8_t *p = sg_map(n);
        CHECK(p && !((uintptr_t)p%64));
        for (size_t j = 0; j < n; ++j) CHECK(!p[j]);
        memset(p, 255, n);
        size_t rounded = (n+63)/64*64;
        CHECK(!touch(p) && !touch(p+n-1) && !touch(p+rounded-1) && touch(p+rounded));
        sg_unmap(p, n);
        CHECK(touch(p));
    }
    sg_unmap(NULL, 1);
    puts("pages: zeroed, writable through 64-byte rounding; guard and freshly unmapped pages fault");
}

/* The same functions, and the digest, on bytes that lie against an
 * inaccessible page before them or after them. A read or a write of one more
 * byte changes no result elsewhere, but ends the test here. */
static void outside(int which) {
    static const char say[] = "memory: a byte outside its range was touched\n";
    (void)which;
    (void)!write(2, say, sizeof say-1);
    _exit(1);
}
static void edges(void) {
    const size_t page = (size_t)sysconf(_SC_PAGESIZE);
    uint8_t *m[2];
    for (unsigned k = 0; k < 2; ++k) {
        m[k] = mmap(NULL, 3*page, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANON, -1, 0);
        CHECK(m[k] != MAP_FAILED && !mprotect(m[k], page, PROT_NONE) && !mprotect(m[k]+2*page, page, PROT_NONE));
    }
#ifdef __aarch64__
    __asm__("mrs %0, dczid_el0" : "=r"(dczid));
#endif
    fflush(stdout);
    signal(SIGSEGV, outside);
    signal(SIGBUS, outside);
    unsigned cases = 0;
    for (size_t n = 1; n <= 600; ++n) for (unsigned k = 0; k < 4; ++k, ++cases) {
        uint8_t *a = m[0]+(k & 1 ? 2*page-n : page), *b = m[1]+(k & 2 ? 2*page-n : page);
        for (size_t i = 0; i < n; ++i) b[i] = (uint8_t)draw();
        CHECK(own_memcpy(a, b, n) == a && !own_memcmp(a, b, n));
        CHECK(own_memset(a, 0, n) == a && own_memmove(a, b, n) == a && !own_memcmp(b, a, n));
        sg_sha h, p;
        sg_sha_start(&h);
        own_sha_start(&p);
        sg_sha_add(&h, a, n);
        own_sha_add(&p, b, n);
        sg_digest x = sg_sha_end(&h), y = own_sha_end(&p);
        CHECK(!memcmp(&x, &y, sizeof x));
        CHECK(own_memmove(a, a+1, n-1) == a && !memcmp(a, b+1, n-1) && a[n-1] == b[n-1]);
        CHECK(own_memmove(a+1, a, n-1) == a+1 && !memcmp(a+1, b+1, n-1));
        CHECK(own_memset(a, 1, n) == a && a[0] == 1 && a[n-1] == 1);
    }
    signal(SIGSEGV, SIG_DFL);
    signal(SIGBUS, SIG_DFL);
    for (unsigned k = 0; k < 2; ++k) CHECK(!munmap(m[k], 3*page));
    printf("memory: %u ranges against inaccessible pages, nothing outside them touched\n", cases);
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

/* The directory flushed after a name changes, as the system table sees it. */
static char opened[SG_PATH+8];
static int seen(const char *path, int flags, ...) {
    (void)flags;
    snprintf(opened, sizeof opened, "%s", path);
    errno = ENOENT;
    return -1;
}
static void files(void) {
    static const char *const cases[][2] = {
        {"state", "."}, {"/state", "/"}, {"a/b/state", "a/b"}, {"/a/state", "/a"}, {"a//state", "a/"},
    };
    sg_system real = sg_os;
    sg_os.open = seen;
    for (unsigned i = 0; i < sizeof cases/sizeof *cases; ++i) {
        *opened = 0;
        CHECK(sg_settle_name(cases[i][0]) == -1 && !strcmp(opened, cases[i][1]));
    }
    char longer[SG_PATH+2];
    memset(longer, 'a', sizeof longer-1);
    longer[sizeof longer-1] = 0;
    longer[SG_PATH] = '/'; /* a directory one byte too long for its buffer */
    *opened = 0;
    CHECK(sg_settle_name(longer) == -1 && !*opened);
    sg_os = real;
    puts("files: a changed name flushes its own directory");
}

/* A successful plain flush must never hide a full flush failure. */
static unsigned full, plain, left;
static int full_error, plain_error;
static int stub_fcntl(int fd, int command, ...) {
    (void)fd;
#ifdef F_FULLFSYNC
    CHECK(command == F_FULLFSYNC);
#else
    (void)command;
#endif
    ++full;
    if (left) { --left; errno = EINTR; return -1; }
    if (full_error) { errno = full_error; return -1; }
    return 0;
}
static int stub_fsync(int fd) {
    (void)fd;
    ++plain;
    if (plain_error) { errno = plain_error; return -1; }
    return 0;
}
static void flushes(void) {
    sg_system real = sg_os;
    sg_os.fcntl = stub_fcntl;
    sg_os.fsync = stub_fsync;
#ifdef F_FULLFSYNC
    static const int errors[] = {0, EIO, ENOTTY, ENOTSUP, EINVAL};
    for (unsigned i = 0; i < sizeof errors/sizeof *errors; ++i) {
        full = plain = 0;
        full_error = errors[i];
        int rc = sg_settle(7);
        CHECK(rc == (full_error ? -1 : 0) && (!rc || errno == full_error));
        CHECK(full == 1 && !plain);
    }
    full = plain = 0;
    left = 2;
    full_error = plain_error = 0;
    CHECK(!sg_settle(7) && full == 3 && !plain); /* an interrupted one is repeated */
#else
    plain_error = EIO;
    CHECK(sg_settle(7) == -1 && !full && plain == 1);
    plain_error = 0;
    CHECK(!sg_settle(7) && !full && plain == 2);
#endif
    sg_os = real;
    puts("flushes: errors propagate, including unsupported full flushes");
}

/* A directory its owner may write but not read. Where the system has a
 * search-only descriptor, that is enough to flush it; elsewhere it is not. */
static void unreadable(void) {
    char name[] = "settle.XXXXXX";
    CHECK(mkdtemp(name) && !chmod(name, 0300));
    char file[64];
    CHECK(snprintf(file, sizeof file, "%s/file", name) < (int)sizeof file);
    int fd = open(file, O_RDWR|O_CREAT, 0600);
    CHECK(fd >= 0 && write(fd, "x", 1) == 1 && !close(fd));
    int rc = sg_settle_name(file);
    fd = open(name, O_RDONLY|O_DIRECTORY);
    CHECK(fd >= 0 ? !close(fd) : errno == EACCES);
    CHECK(!chmod(name, 0700) && !unlink(file) && !rmdir(name));
    if (fd >= 0) { CHECK(!rc); return; } /* e.g. running as root */
#if defined(__APPLE__) && defined(O_SEARCH)
    CHECK(!rc);
#else
    CHECK(rc == -1);
#endif
}

int main(void) {
    memory();
    text();
    output();
    pages();
    edges();
    digests();
    flushes();
    unreadable();
    files();
    return 0;
}
