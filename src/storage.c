#define _DARWIN_C_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "internal.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h> /* rename */
#include <sys/file.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* Fixed little-endian format, independent of ABI padding. The checksum
 * detects accidental damage. A state file is not an authenticated message. */
enum { DATA = 72, SIZE = DATA+4 };
static uint32_t crc(const uint8_t *buf) {
    uint32_t r = UINT32_MAX;
    for (unsigned i = 0; i < DATA; ++i) {
        r ^= buf[i];
        for (unsigned b = 0; b < 8; ++b) r = (r >> 1) ^ ((r & 1) ? 0xedb88320u : 0);
    }
    return ~r;
}

static void encode(const sg_session *s, uint8_t buf[SIZE]) {
    memcpy(buf, "SGS1", 4);
    buf[4] = s->order;
    buf[5] = s->rounds;
    buf[6] = s->status;
    buf[7] = s->candidates;
    for (unsigned j = 0; j < 3; ++j) {
        memcpy(buf+8+4*j, s->raw[j].samples, 4);
        buf[20+j] = s->reports[j];
    }
    buf[23] = 0;
    for (unsigned j = 0; j < 48; ++j) buf[24+j] = s->field.w[j/8] >> (8*(j%8));
    uint32_t sum = crc(buf);
    for (unsigned j = 0; j < 4; ++j) buf[DATA+j] = sum >> (8*j);
}

static sg_error load(const char *path, sg_session *out, bool create) {
    int fd = open(path, O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
    if (fd < 0) return create && errno == ENOENT ? SG_OK : SG_IO;
    uint8_t buf[SIZE];
    struct stat info;
    sg_error rc = SG_OK;
    if (fstat(fd, &info) || !S_ISREG(info.st_mode)) rc = SG_IO;
    else if (info.st_size != SIZE) rc = SG_CORRUPT;
    else if (read(fd, buf, SIZE) != SIZE) rc = SG_IO;
    if (close(fd)) return SG_IO;
    if (rc) return rc;
    if (memcmp(buf, "SGS1", 4) || buf[23]) return SG_CORRUPT;
    uint32_t sum = crc(buf);
    for (unsigned j = 0; j < 4; ++j)
        if (buf[DATA+j] != (uint8_t)(sum >> (8*j))) return SG_CORRUPT;
    sg_session s = {.order=buf[4], .rounds=buf[5], .status=buf[6], .candidates=buf[7]};
    for (unsigned j = 0; j < 3; ++j) {
        memcpy(s.raw[j].samples, buf+8+4*j, 4);
        s.reports[j] = buf[20+j];
    }
    for (unsigned j = 0; j < 48; ++j) s.field.w[j/8] |= (uint64_t)buf[24+j] << (8*(j%8));
    TRY(sg_validate(&s));
    *out = s;
    return SG_OK;
}

sg_error sg_load(const char *path, sg_session *out) {
    if (!path || !*path || !out) return SG_INVALID;
    return load(path, out, false);
}

static sg_error publish(const char *path, char *tmp, char *end, const sg_session *s) {
    uint8_t buf[SIZE];
    encode(s, buf);
    struct timespec now = {0};
    (void)clock_gettime(CLOCK_REALTIME, &now);
    int fd = sg_fresh(tmp, end, (unsigned)now.tv_nsec);
    if (fd < 0) return SG_IO;
    bool ok = write(fd, buf, SIZE) == SIZE && !fsync(fd);
    if (close(fd)) ok = false;
    if (ok && !rename(tmp, path)) return SG_OK;
    unlink(tmp);
    return SG_IO;
}

sg_error sg_update(sg_runtime *rt, const char *path, sg_order order, const sg_round *rounds,
                   size_t count, sg_session *out, sg_stats *stats) {
    if (!rt || !path || !*path || !out || (unsigned)order > SG_HIGH_FIRST || !rounds ||
        !count || count > 3) return SG_INVALID;
    char name[SG_PATH];
    size_t n = sg_len(path);
    if (n+12 > sizeof name) return SG_IO;
    sg_format(name, sizeof name, "%s.lock", path);
    int fd = open(name, O_RDWR|O_CREAT|O_NOFOLLOW|O_CLOEXEC, 0600);
    sg_error rc = SG_IO;
    struct stat info;
    if (fd >= 0 && !fstat(fd, &info) && S_ISREG(info.st_mode) && !flock(fd, LOCK_EX)) {
        sg_session s;
        sg_stats measured;
        sg_start(&s, order);
        rc = load(path, &s, true);
        if (!rc && s.order != order) rc = SG_INVALID;
        if (!rc) rc = sg_observe(rt, &s, rounds, count, &measured);
        memcpy(name+n, ".tmp.", 5);
        if (!rc) rc = publish(path, name, name+n+5, &s);
        if (!rc) {
            *out = s;
            if (stats) *stats = measured;
        }
    }
    if (fd >= 0) close(fd);
    return rc;
}
