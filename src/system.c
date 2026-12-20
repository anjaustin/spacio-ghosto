#define _DARWIN_C_SOURCE
#define _DEFAULT_SOURCE
#include "internal.h"
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <sys/mman.h>
#include <unistd.h>
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("no-tree-loop-distribute-patterns") /* sg_len is not strlen */
#endif

/* Pages, text and numbers. Everything else here comes from the kernel. */

enum { UNIT = 65536 }; /* a multiple of every page size in use */
static size_t whole(size_t size) { return (size+UNIT-1)/UNIT*UNIT; }
static size_t lead(size_t size) { return whole(size)-(size+63)/64*64; }

/* Zeroed memory that ends at an inaccessible page. An overrun stops the
 * program there, and so does any use after sg_unmap. */
void *sg_map(size_t size) {
    size_t n = whole(size);
    uint8_t *p = mmap(NULL, n+UNIT, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANON, -1, 0);
    if (p == MAP_FAILED) return NULL;
    if (!mprotect(p+n, UNIT, PROT_NONE)) return p+lead(size);
    munmap(p, n+UNIT);
    return NULL;
}
void sg_unmap(void *p, size_t size) {
    if (p) munmap((uint8_t *)p-lead(size), whole(size)+UNIT);
}

/* A new private file. Six digits from `start` up go to `end`, the last part
 * of `name`. Nothing that exists is opened, not even through a link. */
int sg_fresh(const char *name, char *end, unsigned start) {
    for (unsigned i = 0; i < 1u << 24; ++i) {
        sg_format(end, 7, "%06x", (start+i) & 0xffffff);
        int fd = open(name, O_RDWR|O_CREAT|O_EXCL|O_CLOEXEC, 0600);
        if (fd >= 0 || errno != EEXIST) return fd;
    }
    return -1;
}

size_t sg_len(const char *s) {
    size_t n = 0;
    while (s[n]) ++n;
    return n;
}
bool sg_starts(const char *s, const char *with) {
    while (*with && *s == *with) ++s, ++with;
    return !*with;
}
bool sg_equal(const char *a, const char *b) { return sg_starts(a, b) && !a[sg_len(b)]; }
const char *sg_last(const char *s, char c) {
    const char *found = NULL;
    for (; *s; ++s) if (*s == c) found = s;
    return found;
}

/* Decimal, or hexadecimal after a lowercase 0x. No sign, space or rest. */
bool sg_number(const char *s, uint64_t max, uint64_t *out) {
    unsigned base = sg_starts(s, "0x") ? 16 : 10;
    uint64_t v = 0;
    if (base == 16) s += 2;
    if (!*s) return false;
    for (; *s; ++s) {
        unsigned d = *s >= '0' && *s <= '9' ? (unsigned)(*s-'0') :
                     *s >= 'a' && *s <= 'f' ? (unsigned)(*s-'a'+10) :
                     *s >= 'A' && *s <= 'F' ? (unsigned)(*s-'A'+10) : 16;
        if (d >= base || v > (max-d)/base || d > max) return false;
        v = base*v+d;
    }
    *out = v;
    return true;
}

bool sg_flush(sg_text *t) {
    for (size_t at = 0; at < t->used && !t->failed; ) {
        ssize_t n = write(t->fd, t->buf+at, t->used-at);
        if (n > 0) at += (size_t)n;
        else if (!n || errno != EINTR) t->failed = true;
    }
    t->used = 0;
    return !t->failed;
}

static void emit(sg_text *t, char c) {
    ++t->total;
    if (t->used == t->size) {
        if (t->fd < 0) return;
        sg_flush(t);
    }
    t->buf[t->used++] = c;
}

/* %s, and %u or %x with optional l or ll. A width pads with zeros. */
static void format(sg_text *t, const char *f, va_list args) {
    for (; *f; ++f) {
        if (*f != '%') { emit(t, *f); continue; }
        unsigned width = 0, longs = 0, n = 0;
        while (*++f >= '0' && *f <= '9') width = 10*width+(unsigned)(*f-'0');
        for (; *f == 'l'; ++f) ++longs;
        if (*f == 's') {
            for (const char *s = va_arg(args, const char *); *s; ++s) emit(t, *s);
            continue;
        }
        uint64_t v = longs == 2 ? va_arg(args, unsigned long long) :
                     longs ? va_arg(args, unsigned long) : va_arg(args, unsigned);
        unsigned base = *f == 'x' ? 16 : 10;
        char digits[20];
        do digits[n++] = "0123456789abcdef"[v%base]; while (v /= base);
        for (; width > n; --width) emit(t, '0');
        while (n) emit(t, digits[--n]);
    }
}

void sg_print(sg_text *t, const char *f, ...) {
    va_list args;
    va_start(args, f);
    format(t, f, args);
    va_end(args);
}

/* Always terminated. Returns the length the whole text needs. */
size_t sg_format(char *out, size_t size, const char *f, ...) {
    sg_text t = {.buf = out, .size = size-1, .fd = -1};
    va_list args;
    va_start(args, f);
    format(&t, f, args);
    va_end(args);
    out[t.used] = 0;
    return t.total;
}

/* One message to standard error. */
void sg_warn(const char *f, ...) {
    char buf[1024];
    sg_text t = {.buf = buf, .size = sizeof buf, .fd = 2};
    va_list args;
    va_start(args, f);
    format(&t, f, args);
    va_end(args);
    sg_flush(&t);
}

/* Proleptic Gregorian date, counting years from March in 400-year eras. */
void sg_utc(char out[SG_UTC], uint64_t seconds) {
    uint64_t days = seconds/86400+719468, era = days/146097;
    unsigned rest = (unsigned)(seconds%86400), day = (unsigned)(days%146097);
    unsigned year = (day-day/1460+day/36524-day/146096)/365;
    day -= 365*year+year/4-year/100;
    unsigned m = (5*day+2)/153, month = m < 10 ? m+3 : m-9;
    sg_format(out, SG_UTC, "%04llu-%02u-%02uT%02u:%02u:%02uZ",
              (unsigned long long)(year+400*era+(month <= 2)), month, day-(153*m+2)/5+1,
              rest/3600, rest/60%60, rest%60);
}
