#define _DARWIN_C_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "internal.h"
#include "system.h"
#include <errno.h>

/* Fixed little-endian format, independent of ABI padding. The checksum
 * detects accidental damage. A state file is not an authenticated message. */
enum { DATA = 72, SIZE = DATA+4 };
typedef char field_layout[sizeof(sg_plane) == 48 ? 1 : -1]; /* bytes 24 to 71 */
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

/* With `was`, which receives what fstat says, a missing file is no error and
 * leaves it zero. */
static sg_error load(const char *path, sg_session *out, struct stat *was) {
    int fd = sg_os.open(path, O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
    if (fd < 0) return was && errno == ENOENT ? SG_OK : SG_IO;
    uint8_t buf[SIZE];
    struct stat info;
    sg_error rc = SG_OK;
    if (sg_os.fstat(fd, &info) || !S_ISREG(info.st_mode)) rc = SG_IO;
    else if (info.st_size != SIZE) rc = SG_CORRUPT;
    else if (sg_os.read(fd, buf, SIZE) != SIZE) rc = SG_IO;
    if (sg_os.close(fd)) return SG_IO;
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
    if (was) *was = info;
    return SG_OK;
}

sg_error sg_load(const char *path, sg_session *out) {
    if (!path || !*path || !out) return SG_INVALID;
    return load(path, out, NULL);
}

/* A new file with the new contents, flushed, then put in place. The writer's
 * lock covers its name too, so whatever is there was left by a writer that
 * was killed. Nothing that exists is opened, not even through a link. The
 * file is private, unless it replaces one of the same owner and group: then
 * it takes over the permissions of that one. */
static bool replace(const char *path, const char *tmp, const sg_session *s, const struct stat *was) {
    enum { NEW = O_RDWR|O_CREAT|O_EXCL|O_CLOEXEC };
    uint8_t buf[SIZE];
    encode(s, buf);
    int fd = sg_os.open(tmp, NEW, 0600);
    if (fd < 0 && errno == EEXIST && !sg_os.unlink(tmp)) fd = sg_os.open(tmp, NEW, 0600);
    if (fd < 0) return false;
    struct stat info;
    bool ok = !sg_os.fstat(fd, &info);
    if (ok && was->st_mode && was->st_uid == info.st_uid && was->st_gid == info.st_gid)
        ok = !sg_os.fchmod(fd, was->st_mode & 0777);
    ok = ok && sg_os.write(fd, buf, SIZE) == SIZE && !sg_settle(fd);
    if (sg_os.close(fd)) ok = false;
    if (ok && !sg_os.rename(tmp, path)) return true;
    sg_os.unlink(tmp);
    return false;
}

/* Success means the new state reached storage, under its name. A failure
 * puts back what was there before, if it can. If it cannot, the new state
 * stays, unacknowledged. If `was` is zero there was no file. */
static sg_error publish(const char *path, const char *tmp, const sg_session *s,
                        const sg_session *before, const struct stat *was) {
    if (!replace(path, tmp, s, was)) return SG_IO;
    if (!sg_settle_name(path)) return SG_OK;
    if (was->st_mode ? replace(path, tmp, before, was) : !sg_os.unlink(path)) (void)sg_settle_name(path);
    return SG_IO;
}

sg_error sg_update(sg_runtime *rt, const char *path, uint64_t at, sg_order order,
                   const sg_round *rounds, size_t count, sg_session *out, sg_stats *stats) {
    if (!rt || !path || !*path || !out || (unsigned)order > SG_HIGH_FIRST || !rounds ||
        !count || count > 3) return SG_INVALID;
    char name[SG_PATH];
    size_t n = sg_len(path);
    if (n+sizeof ".tmp.sg" > sizeof name) return SG_IO;
    sg_format(name, sizeof name, "%s.lock", path);
    int fd = sg_os.open(name, O_RDWR|O_CREAT|O_NOFOLLOW|O_CLOEXEC, 0600);
    sg_error rc = SG_IO;
    struct stat info;
    if (fd >= 0 && !sg_os.fstat(fd, &info) && S_ISREG(info.st_mode) && !sg_lock(fd, LOCK_EX)) {
        sg_session s, before;
        sg_stats measured;
        struct stat was = {0};
        sg_start(&s, order);
        rc = load(path, &s, &was);
        before = s;
        if (!rc && s.order != order) rc = SG_INVALID;
        if (!rc && at != SG_LOG_HEAD && at != s.rounds) rc = SG_STALE;
        if (!rc) rc = sg_observe(rt, &s, rounds, count, &measured);
        memcpy(name+n, ".tmp.sg", sizeof ".tmp.sg");
        if (!rc) rc = publish(path, name, &s, &before, &was);
        if (!rc) {
            *out = s;
            if (stats) *stats = measured;
        }
    }
    if (fd >= 0) sg_os.close(fd);
    return rc;
}
