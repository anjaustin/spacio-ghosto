#define _DARWIN_C_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "check.h"
#include "system.h"
#include <errno.h>
#include <setjmp.h>
#include <stdarg.h>

#define NAME(buf, ...) CHECK(snprintf(buf, sizeof buf, __VA_ARGS__) < (int)sizeof buf)

/* Cut the power, or fail, at every operation that changes the disk while a
 * state file or a log is written. The library makes those calls through the
 * ones below, which also note what would survive: file contents as of the
 * last flush, names as of the last directory sync. Every write and truncation
 * since may be lost or may remain, each on its own, in any combination. That
 * includes what an earlier operation left unflushed: the files an operation
 * starts from are as their writer left them, not as if just flushed. A file
 * may also keep a length it gained without the data that came with it, which
 * then reads as zeros. On Darwin only F_FULLFSYNC flushes file contents. */

enum { NAMES = 2, FILES = 4, ROOM = 2048, DESCRIPTORS = 64, CHANGES = 6 };
enum { CLOSED, OTHER, DIRECTORY, FIRST }; /* what a descriptor refers to */
typedef struct { uint8_t data[ROOM]; size_t size; } bytes;
typedef struct { size_t at, n; bool cut; uint8_t data[SG_LOG_ENTRY]; } change; /* cut: truncated to `at` */
static struct {
    struct { bytes now, kept; change since[CHANGES]; unsigned changes; } file[FILES];
    struct { char path[1100]; int now, kept; ino_t dir; } name[NAMES]; /* a file, or -1 */
    unsigned files;
} disk, after;
static unsigned refers[DESCRIPTORS];
static ino_t directory[DESCRIPTORS];

/* The fault begins at operation `stop`, 0 for never. */
static enum { CUT, TORN, FAIL, DEAD } how;
static unsigned steps, stop, part; /* a torn write stops after part/4, at least a byte */
static jmp_buf power;

static bool step(void) {
    if (++steps < stop || !stop || (steps > stop && how != DEAD)) return false;
    if (how == CUT || how == TORN) longjmp(power, 1);
    errno = EIO;
    return true;
}

static int named(const char *path) {
    for (int i = 0; i < NAMES; ++i) if (!strcmp(disk.name[i].path, path)) return i;
    return -1;
}
/* A write or truncation of a watched file, not yet flushed. */
static void note(int fd, off_t at, const void *p, size_t n, bool cut) {
    if (refers[fd] < FIRST) return;
    unsigned k = refers[fd]-FIRST;
    CHECK(disk.file[k].changes < CHANGES && n <= SG_LOG_ENTRY);
    change *c = &disk.file[k].since[disk.file[k].changes++];
    *c = (change){.at = (size_t)at, .n = n, .cut = cut};
    if (n) memcpy(c->data, p, n);
}
static void look(int fd) {
    if (refers[fd] < FIRST) return;
    bytes *b = &disk.file[refers[fd]-FIRST].now;
    ssize_t n = pread(fd, b->data, ROOM, 0);
    CHECK(n >= 0 && n < ROOM);
    b->size = (size_t)n;
}
static int attach(int fd, int name, bool created) {
    CHECK(fd < DESCRIPTORS);
    if (fd < 0) return fd;
    struct stat info;
    CHECK(!fstat(fd, &info));
    refers[fd] = S_ISDIR(info.st_mode) ? DIRECTORY : OTHER;
    directory[fd] = info.st_ino;
    if (name < 0) return fd;
    if (created) {
        CHECK(disk.files < FILES);
        disk.name[name].now = (int)disk.files++;
        memset(&disk.file[disk.name[name].now], 0, sizeof *disk.file);
    }
    refers[fd] = FIRST+(unsigned)disk.name[name].now;
    return fd;
}

/* Whoever changes a file must hold the lock alone. */
static char guard[1100];
static void guarded(void) {
    int fd = open(guard, O_RDONLY);
    CHECK(fd >= 0 && flock(fd, LOCK_SH|LOCK_NB) && errno == EWOULDBLOCK && !close(fd));
}

/* An exclusive file without a name of its own is the private temporary
 * file of a state update. */
static int disk_open(const char *path, int flags, ...) {
    int name = named(path);
    bool creates = flags & O_CREAT && access(path, F_OK);
    if (name < 0 && flags & O_EXCL) {
        guarded();
        if (step()) return -1;
        int fd = open(path, flags, 0600);
        CHECK(fd >= 0);
        NAME(disk.name[1].path, "%s", path);
        return attach(fd, 1, true);
    }
    if (creates && step()) return -1;
    return attach(open(path, flags, 0600), name, creates);
}
static int disk_close(int fd) {
    refers[fd] = CLOSED;
    return close(fd);
}
static ssize_t disk_pwrite(int fd, const void *p, size_t n, off_t at) {
    guarded();
    if (how == TORN && steps+1 == stop) {
        size_t some = n*part/4+!part;
        CHECK(pwrite(fd, p, some, at) == (ssize_t)some);
        note(fd, at, p, some, false);
        look(fd);
    }
    if (step()) return -1;
    ssize_t done = pwrite(fd, p, n, at);
    CHECK(done == (ssize_t)n);
    note(fd, at, p, n, false);
    look(fd);
    return done;
}
static ssize_t disk_write(int fd, const void *p, size_t n) { return disk_pwrite(fd, p, n, 0); }
static int disk_ftruncate(int fd, off_t n) {
    guarded();
    if (step()) return -1;
    int rc = ftruncate(fd, n);
    CHECK(!rc);
    note(fd, n, NULL, 0, true);
    look(fd);
    return rc;
}
static int flushed(int fd) {
    if (refers[fd] == DIRECTORY) for (unsigned i = 0; i < NAMES; ++i)
        if (disk.name[i].dir == directory[fd]) disk.name[i].kept = disk.name[i].now;
    if (refers[fd] >= FIRST) {
        disk.file[refers[fd]-FIRST].kept = disk.file[refers[fd]-FIRST].now;
        disk.file[refers[fd]-FIRST].changes = 0;
    }
    return 0;
}
static int disk_fsync(int fd) {
    if (step()) return -1;
#ifdef F_FULLFSYNC /* A plain flush can leave the drive's cache dirty. */
    if (refers[fd] >= FIRST) return 0;
#endif
    return flushed(fd);
}
#ifdef F_FULLFSYNC /* the only control the library sends a file */
static int disk_fcntl(int fd, int command, ...) {
    CHECK(command == F_FULLFSYNC);
    return step() ? -1 : flushed(fd);
}
#endif
static int disk_rename(const char *from, const char *to) {
    guarded();
    if (step()) return -1;
    int a = named(from), b = named(to);
    CHECK(a >= 0 && b >= 0 && !rename(from, to));
    disk.name[b].now = disk.name[a].now;
    disk.name[a].now = -1;
    return 0;
}
static int disk_unlink(const char *path) {
    guarded();
    if (step()) return -1;
    disk.name[named(path)].now = -1;
    return unlink(path);
}

/* A read can fail too, or return one wrong bit. Number `blind` does, 0 for
 * none: with `lie` negative it fails, otherwise that bit is changed. */
static unsigned reads, blind;
static int lie;
static size_t seen; /* bytes returned by that read */
static ssize_t altered(void *p, ssize_t n) {
    if (++reads != blind) return n;
    if (lie < 0) {
        errno = EIO;
        return -1;
    }
    seen = n > 0 ? (size_t)n : 0;
    if ((size_t)lie < 8*seen) ((uint8_t *)p)[lie/8] ^= (uint8_t)(1u << lie%8);
    return n;
}
static ssize_t disk_pread(int fd, void *p, size_t n, off_t at) { return altered(p, pread(fd, p, n, at)); }
static ssize_t disk_read(int fd, void *p, size_t n) { return altered(p, read(fd, p, n)); }

static void watch(void) {
    sg_os.open = disk_open;
    sg_os.close = disk_close;
    sg_os.read = disk_read;
    sg_os.write = disk_write;
    sg_os.pread = disk_pread;
    sg_os.pwrite = disk_pwrite;
    sg_os.ftruncate = disk_ftruncate;
    sg_os.fsync = disk_fsync;
#ifdef F_FULLFSYNC
    sg_os.fcntl = disk_fcntl;
#endif
    sg_os.rename = disk_rename;
    sg_os.unlink = disk_unlink;
}

static sg_runtime *rt;
static char dir[1024], path[1100], apart[1060];
static const sg_round evidence[] = {{{7,7,0,7}}, {{0,0,0,7}}, {{0,0,0,7}}};
static unsigned cases, zeroed;

/* Start watching: what is there now is safe. */
static void settled(void) {
    disk.files = 0;
    steps = stop = 0;
    for (int i = 0; i < NAMES; ++i) {
        char parent[1100];
        struct stat info;
        NAME(parent, "%s", *disk.name[i].path ? disk.name[i].path : path);
        *strrchr(parent, '/') = 0;
        CHECK(!stat(parent, &info));
        disk.name[i].dir = info.st_ino;
        disk.name[i].now = disk.name[i].kept = -1;
        int fd = *disk.name[i].path ? open(disk.name[i].path, O_RDONLY) : -1;
        if (fd < 0) continue;
        attach(fd, i, true);
        look(fd);
        flushed(fd);
        disk.name[i].kept = disk.name[i].now;
        disk_close(fd);
    }
}

/* Bit i loses name i. Then each file has a bit for each change since its
 * last flush, which that bit loses, and one that keeps the length the file
 * had reached, with zeros where data is missing. `after` is the disk at the
 * moment the power went. False for a combination that is the same as another. */
static unsigned choices(void) {
    unsigned n = NAMES;
    for (unsigned k = 0; k < after.files; ++k) n += after.file[k].changes+1;
    CHECK(n < 24);
    return n;
}
static bool restart(unsigned lost) {
    static bytes made[FILES];
    unsigned bit = NAMES;
    for (unsigned k = 0; k < after.files; ++k) {
        bytes *b = &made[k];
        *b = after.file[k].kept;
        for (unsigned j = 0; j < after.file[k].changes; ++j) {
            const change *c = &after.file[k].since[j];
            if (lost >> bit++ & 1) continue;
            if (c->at > b->size) memset(b->data+b->size, 0, c->at-b->size);
            if (c->cut || c->at+c->n > b->size) b->size = c->at+c->n;
            memcpy(b->data+c->at, c->data, c->n);
        }
        const bytes *now = &after.file[k].now;
        if (lost >> bit++ & 1) {
            if (b->size >= now->size) return false;
            memset(b->data+b->size, 0, now->size-b->size);
            b->size = now->size;
            ++zeroed;
        }
        /* With nothing lost, the file is as it is now: no change went unnoted. */
        if (!lost) CHECK(b->size == now->size && !memcmp(b->data, now->data, now->size));
    }
    for (unsigned i = 0; i < NAMES; ++i) if (*after.name[i].path) unlink(after.name[i].path);
    for (unsigned i = 0; i < NAMES; ++i) {
        int k = lost >> i & 1 ? after.name[i].kept : after.name[i].now;
        if (k < 0) continue;
        int fd = open(after.name[i].path, O_WRONLY|O_CREAT|O_EXCL, 0600);
        CHECK(fd >= 0 && write(fd, made[k].data, made[k].size) == (ssize_t)made[k].size && !close(fd));
    }
    memcpy(&disk, &after, sizeof disk);
    settled();
    return true;
}

/* Returns whether the power stayed on. */
static bool attempt(sg_error (*act)(void), sg_error *rc) {
    if (setjmp(power)) {
        for (int fd = 0; fd < DESCRIPTORS; ++fd) if (refers[fd] != CLOSED) disk_close(fd);
        rt->tape = NULL;
        return false;
    }
    *rc = act();
    return true;
}

/* Try every fault at every operation. After each, every disk that could
 * remain goes to `check`, with whether success had been reported. */
static unsigned landed; /* entries that a failed attempt may have left */
static void aftermath(void (*check)(bool), bool reported) {
    memcpy(&after, &disk, sizeof after);
    for (unsigned lost = 0, n = choices(); lost < 1u << n; ++lost) {
        if (!restart(lost)) continue;
        check(reported);
        ++cases;
    }
}

/* `again` is what a caller told of a failure does next. It returns whether
 * the library acknowledged something. */
static unsigned sweep(void (*prepare)(void), sg_error (*act)(void), void (*check)(bool),
                      bool (*unchanged)(void), bool (*again)(void)) {
    unsigned most = 0;
    for (unsigned kind = CUT; kind <= DEAD; ++kind) {
        for (unsigned p = 0; p < (kind == TORN ? 4 : 1); ++p) for (unsigned at = 1; ; ++at) {
          bool reached = false;
          /* The second time, if the power stayed on, try again before it goes. */
          for (unsigned second = 0; second < (kind < FAIL ? 1 : 2); ++second) {
            prepare(); /* what it leaves unflushed stays so */
            steps = stop = 0;
            how = kind;
            part = p;
            stop = at;
            landed = 0;
            sg_error rc = SG_IO;
            bool on = attempt(act, &rc);
            reached = steps >= at;
            CHECK(reached || (on && !rc));
            CHECK(!on || !rc || rc == SG_IO);
            for (int fd = 0; fd < DESCRIPTORS; ++fd) CHECK(refers[fd] == CLOSED);
            if (steps > most && !reached) most = steps;
            /* After one failure the change is withdrawn, as far as it can be. */
            if (on && rc && kind == FAIL) CHECK(unchanged());
            if (second && rc) {
                stop = 0;
                landed = 1;
                if (again()) rc = SG_OK; /* acknowledged now, so it must outlast the cut */
            }
            aftermath(check, on && !rc);
          }
          if (!reached) break;
        }
    }
    return most;
}

static void remove_all(void) {
    for (unsigned i = 0; i < NAMES; ++i)
        if (*disk.name[i].path && !access(disk.name[i].path, F_OK)) CHECK(!unlink(disk.name[i].path));
}

static unsigned had; /* rounds or entries before the fault */
static unsigned strays;
static sg_session old, new;
static sg_error update_at(uint64_t at) {
    sg_session s;
    return sg_update(rt, path, at, SG_LOW_FIRST, evidence+had, 1, &s, NULL);
}
static sg_error update(void) { return update_at(SG_LOG_HEAD); }
static void prepare_state(void) {
    remove_all();
    settled();
    sg_start(&old, SG_LOW_FIRST);
    if (had) {
        OK(sg_update(rt, path, SG_LOG_HEAD, SG_LOW_FIRST, evidence, had, &old, NULL));
    }
    new = old;
    OK(sg_observe(rt, &new, evidence+had, 1, NULL));
    *disk.name[1].path = 0;
}
/* Withdrawn unless the disk also failed the withdrawal: repeat at the same
 * position. A refusal means it is there, seen but never acknowledged. */
static bool update_again(void) {
    sg_error rc = update_at(had);
    sg_session s;
    if (rc == SG_STALE) {
        OK(sg_load(path, &s));
        CHECK(same(&s, &new));
        return false;
    }
    OK(rc);
    return true;
}
static bool state_unchanged(void) {
    sg_session s;
    return had ? !sg_load(path, &s) && same(&s, &old) : access(path, F_OK) != 0;
}
/* A complete old or new file, and never the old one once the new one was
 * acknowledged. */
static void check_state(bool reported) {
    char stray[1100]; /* a temporary file may remain, until the next update */
    memcpy(stray, after.name[1].path, sizeof stray);
    sg_session s;
    sg_error rc = sg_load(path, &s);
    bool absent = rc == SG_IO && access(path, F_OK);
    if (!had && !reported && absent) s = old;
    else OK(rc);
    CHECK(same(&s, &new) || (same(&s, &old) && !reported));
    if (same(&s, &old)) {
        strays += *stray && !access(stray, F_OK);
        OK(update());
        CHECK(!*stray || access(stray, F_OK));
    } else if (*stray && !access(stray, F_OK)) CHECK(!unlink(stray));
    OK(sg_load(path, &s));
    CHECK(same(&s, &new));
}

static sg_log here = {.path = path};
static sg_digest heads[4];
static uint64_t stamp; /* the clock's reading for an entry given a time, else none */
static uint64_t stamped(void *user) { (void)user; return stamp; }
static sg_error add_at(uint64_t at) {
    sg_entry e;
    return sg_log_append(rt, &here, at, SG_LOW_FIRST, true, evidence, 1+had%3, stamp ? stamped : NULL,
                         NULL, &e, NULL);
}
static sg_error add(void) { return add_at(SG_LOG_HEAD); }
static void prepare_log(void) {
    remove_all();
    settled();
    for (unsigned i = 0; i < had; ++i) {
        sg_entry e;
        OK(sg_log_append(rt, &here, SG_LOG_HEAD, SG_LOW_FIRST, true, evidence, 1, NULL, NULL, &e, NULL));
        heads[i] = e.hash;
    }
}
/* Whether the newest sealed record of the witness is final and names n entries. */
enum { SLOT = 120 };
static bool final_names(uint64_t n) {
    return witness_final(disk.name[1].path, n);
}
/* In the single-failure sweep only a failed final flush can leave a new entry. */
static bool log_unchanged(void) {
    struct stat info;
    if (stat(path, &info)) return !had;
    return (had && info.st_size == (off_t)had*SG_LOG_ENTRY) ||
           (info.st_size == (off_t)(had+1)*SG_LOG_ENTRY && final_names(had+1));
}
/* Nothing acknowledged is ever missing, nor can it be cut off the log alone,
 * and the next append just works. */
static void check_log(bool reported) {
    sg_log_info info = {0};
    sg_error rc = sg_log_verify(NULL, &here, had ? heads+had-1 : NULL, NULL, NULL, &info);
    if (had || reported || info.entries) {
        OK(rc);
        CHECK(info.witnessed && info.entries >= had+reported && info.entries <= had+1+landed);
        CHECK(!had || info.anchor == had-1);
    } else CHECK(rc == SG_IO || rc == SG_CORRUPT);
    uint64_t n = info.entries;
    if (reported) {
        static uint8_t whole[ROOM];
        int fd = open(path, O_RDWR);
        ssize_t size = read(fd, whole, sizeof whole);
        CHECK(size == (ssize_t)(n*SG_LOG_ENTRY) && !ftruncate(fd, size-SG_LOG_ENTRY));
        sg_log_info cut;
        sg_error shorter = sg_log_verify(NULL, &here, NULL, NULL, NULL, &cut);
        CHECK(shorter == SG_WITNESS || (shorter == SG_CORRUPT && n == 1));
        CHECK(pwrite(fd, whole, (size_t)size, 0) == size && !close(fd));
    }
    OK(add());
    OK(sg_log_verify(rt, &here, NULL, NULL, NULL, &info));
    CHECK(info.entries == n+1 && info.witnessed && !info.torn);
}

/* A log that has no witness yet. */
static void prepare_adopt(void) {
    prepare_log();
    CHECK(!unlink(disk.name[1].path));
    disk.name[1].now = disk.name[1].kept = -1;
}
static sg_error adopt(void) {
    sg_log_info info;
    return sg_log_adopt(&here, &info);
}
static bool add_again(void) {
    sg_error rc = add_at(had);
    if (rc == SG_STALE) return false; /* it landed, unacknowledged */
    OK(rc);
    return true;
}
static bool adopt_again(void) {
    OK(adopt());
    return true;
}
static void check_adopt(bool reported) {
    sg_log_info info;
    sg_error rc = sg_log_verify(NULL, &here, heads+had-1, NULL, NULL, &info);
    CHECK(info.entries == had && info.anchor == had-1);
    /* The hash vouches for a log without any witness; a blank one does not. */
    CHECK(!rc || (rc == SG_WITNESS && !reported));
    CHECK(info.witnessed || !reported);
    OK(adopt());
    OK(sg_log_verify(rt, &here, NULL, NULL, NULL, &info));
    CHECK(info.witnessed && info.entries == had);
    OK(add());
}

/* Stop one writer, but leave the kernel and its dirty files running for
 * the next writer. Only the second interruption loses cached changes. */
static bool kill_adopter;
static int stop_at_directory(const char *name, int flags, ...) {
    if (strcmp(name, dir) && strcmp(name, apart)) return disk_open(name, flags, 0600);
    if (kill_adopter) longjmp(power, 1);
    errno = EIO;
    return -1;
}

static void expect_two(bool reported) {
    sg_log_info info;
    OK(sg_log_verify(rt, &here, heads, NULL, NULL, &info));
    CHECK(info.witnessed && info.entries == 2 && !info.torn && info.anchor == 0);
    if (reported) CHECK(final_names(2));
    CHECK(add_at(1) == SG_STALE);
    OK(add_at(2));
}

static void continue_adopt(bool killed) {
    prepare_adopt();
    kill_adopter = killed;
    sg_os.open = stop_at_directory;
    sg_error rc;
    CHECK(attempt(adopt, &rc) == !killed);
    CHECK(killed || rc == SG_IO);
    sg_os.open = disk_open;
    /* The new name is visible but has never reached the disk. */
    CHECK(disk.name[1].now >= 0 && disk.name[1].kept < 0);
    OK(add_at(1));
    aftermath(expect_two, true);
}

enum pause_at { AFTER_INTENT, AFTER_DATA, BEFORE_DATA, FAIL_FINAL, FAIL_RECORD, TEAR_INTENT, SHORT_FINAL };
static enum pause_at pause_at;
static size_t tear;
static unsigned flush_hits;
static int flush_error;
static bool unflushed_log(int fd) {
    return refers[fd] == FIRST+(unsigned)disk.name[0].now && disk.file[disk.name[0].now].changes;
}
static ssize_t pause_writer(int fd, const void *p, size_t n, off_t at) {
    bool log = refers[fd] == FIRST+(unsigned)disk.name[0].now;
    if (log && pause_at == BEFORE_DATA) longjmp(power, 1);
    if (!log && pause_at == FAIL_RECORD && !((const uint8_t *)p)[4]) {
        errno = EIO;
        return -1;
    }
    if (!log && pause_at == TEAR_INTENT) {
        CHECK(tear < n && disk_pwrite(fd, p, tear, at) == (ssize_t)tear);
        longjmp(power, 1);
    }
    if (!log && pause_at == SHORT_FINAL && !((const uint8_t *)p)[4]) {
        /* The write returns of its own accord with fewer bytes than asked. */
        CHECK(tear < n);
        return disk_pwrite(fd, p, tear, at);
    }
    ssize_t done = disk_pwrite(fd, p, n, at);
    CHECK(done == (ssize_t)n);
    if (!log && pause_at == AFTER_INTENT) longjmp(power, 1);
    if (log && pause_at == AFTER_DATA) longjmp(power, 1);
    if (!log && pause_at == FAIL_FINAL && !((const uint8_t *)p)[4]) {
        how = DEAD;
        stop = steps+1; /* fail the final flush */
    }
    return done;
}

static void continue_append(bool final) {
    prepare_log();
    sg_os.pwrite = pause_writer;
    pause_at = final ? FAIL_FINAL : AFTER_DATA;
    sg_error rc;
    CHECK(attempt(add, &rc) == final);
    CHECK(!final || rc == SG_IO);
    stop = 0;
    sg_log_info info;
    OK(sg_log_verify(NULL, &here, heads, NULL, NULL, &info));
    CHECK(info.entries == 2 && info.witnessed);
    if (!final) {
        /* If the visible log cannot be flushed, no new intent may be written. */
        how = DEAD;
        stop = steps+1;
        CHECK(add_at(2) == SG_IO);
        stop = 0;
        OK(sg_log_verify(NULL, &here, heads, NULL, NULL, &info));
        CHECK(info.entries == 2 && info.witnessed);
    }
    pause_at = final ? TEAR_INTENT : BEFORE_DATA;
    CHECK(!attempt(add, &rc));
    sg_os.pwrite = disk_pwrite;
    aftermath(expect_two, false);
}

/* The first intent extends the witness to 240 bytes. Stop one byte short,
 * including when the missing byte would be zero. No entry was written. */
static unsigned zero_ends;
static ssize_t short_intent(int fd, const void *p, size_t n, off_t at) {
    const uint8_t *record = p;
    CHECK(n == SLOT && at == SLOT && record[4]);
    zero_ends += !record[SLOT-1];
    return disk_pwrite(fd, p, SLOT-1, at);
}
static void first_intent(void) {
    zero_ends = 0;
    for (stamp = 1; stamp <= 1024; ++stamp) {
        prepare_log();
        sg_os.pwrite = short_intent;
        CHECK(add_at(0) == SG_IO);
        sg_os.pwrite = disk_pwrite;
        CHECK(disk.name[0].now < 0 && disk.name[1].now >= 0);
        CHECK(disk.file[disk.name[1].now].now.size == 2*SLOT-1);
        OK(add_at(0));
        sg_log_info info;
        OK(sg_log_verify(rt, &here, NULL, NULL, NULL, &info));
        CHECK(info.witnessed && info.entries == 1 && !info.torn);
    }
    CHECK(zero_ends && zero_ends < 1024);
    stamp = 0;
    printf("short first intent: 1024 retries accepted, %u missing a zero byte\n", zero_ends);
}

/* The final record stops short of its end, at every length it can. The
 * bytes it did not reach may already have held the right ones, so the
 * record may nevertheless name the entry: its seal holds, and at some
 * clock readings it does. Or its seal fails, and the intent before it,
 * which is durable, names the entry as the next head. In both cases the
 * entry has reached the disk and nothing may withdraw it. */
static void short_final(void) {
    unsigned sealed = 0;
    uint64_t seals = 0, plain = 0;
    /* The entry's hash depends on the clock, and so do the bytes a short
     * write leaves in the slot. Find a reading at which the part written is
     * already the whole record, and one at which it is not. */
    for (stamp = 1; stamp <= 1024; ++stamp) {
        prepare_log();
        sg_os.pwrite = pause_writer, pause_at = SHORT_FINAL, tear = SLOT-1;
        sg_error rc;
        CHECK(attempt(add, &rc) && rc == SG_IO);
        sg_os.pwrite = disk_pwrite;
        if (final_names(2)) {
            ++sealed;
            if (!seals) seals = stamp;
        } else if (!plain) plain = stamp;
    }
    CHECK(seals && plain);
    for (int pass = 0; pass < 2; ++pass) {
        stamp = pass ? seals : plain;
        for (tear = 1; tear < SLOT; ++tear) {
            prepare_log();
            sg_os.pwrite = pause_writer, pause_at = SHORT_FINAL;
            sg_error rc;
            CHECK(attempt(add, &rc) && rc == SG_IO);
            sg_os.pwrite = disk_pwrite;
            CHECK(final_names(2) == (pass && tear == SLOT-1));
            aftermath(expect_two, false);
        }
    }
    stamp = 0;
    printf("short final records: %u of 1024 clock readings leave a sealed record; %u lengths tried at two readings\n",
           sealed, (unsigned)SLOT-1);
}

/* The disk refuses the flush of the new entry. That is the operation's
 * error, and no plain flush follows it: a plain flush that succeeded would
 * not say that the entry survived. Nothing acknowledged is lost, and the
 * next append works. */
#ifdef F_FULLFSYNC
static int refusing_flush(int fd, int command, ...) {
    CHECK(command == F_FULLFSYNC);
    if (!unflushed_log(fd)) return disk_fcntl(fd, command);
#else
static int refusing_flush(int fd) {
    if (!unflushed_log(fd)) return disk_fsync(fd);
#endif
    ++flush_hits;
    errno = flush_error;
    return -1;
}
static void refused_flush(void) {
    const int errors[] = {EIO, ENOTSUP, EINVAL, ENOTTY};
    for (unsigned i = 0; i < sizeof errors/sizeof *errors; ++i) {
        prepare_log();
        flush_hits = 0;
        flush_error = errors[i];
#ifdef F_FULLFSYNC
        sg_os.fcntl = refusing_flush;
#else
        sg_os.fsync = refusing_flush;
#endif
        CHECK(add() == SG_IO && flush_hits == 1);
        watch();
        CHECK(log_unchanged());
        aftermath(check_log, false);
    }
}

static sg_error different_append(void) {
    sg_entry e;
    return sg_log_append(rt, &here, had, SG_LOW_FIRST, true, evidence+1, 1, NULL, NULL, &e, NULL);
}

/* The entry reached disk, but its final witness write failed. The writer
 * withdrew it. A different retry must not resurrect those bytes under a
 * witness that no longer names them. */
static void continue_withdrawal(void) {
    prepare_log();
    sg_os.pwrite = pause_writer;
    pause_at = FAIL_RECORD;
    CHECK(add() == SG_IO && log_unchanged());
    pause_at = BEFORE_DATA;
    sg_error rc;
    CHECK(!attempt(different_append, &rc));
    sg_os.pwrite = disk_pwrite;
    aftermath(check_log, false);
}

/* Copy a log to fresh files without flushing them. Adopt the log alone,
 * or append to a copy that came with its witness, then lose power. */
static void copied_log(bool with_witness) {
    prepare_log();
    bytes log = disk.file[disk.name[0].now].now, witness = disk.file[disk.name[1].now].now;
    remove_all();
    settled();
    int fd = disk_open(path, O_RDWR|O_CREAT|O_EXCL, 0600);
    CHECK(fd >= 0 && !flock(fd, LOCK_EX) && log.size == SG_LOG_ENTRY);
    CHECK(disk_pwrite(fd, log.data, log.size, 0) == SG_LOG_ENTRY);
    if (with_witness) {
        int head = disk_open(disk.name[1].path, O_RDWR|O_CREAT|O_EXCL, 0600);
        CHECK(head >= 0 && witness.size == 2*SLOT);
        for (unsigned i = 0; i < 2; ++i)
            CHECK(disk_pwrite(head, witness.data+i*SLOT, SLOT, i*SLOT) == SLOT);
        CHECK(!disk_close(head));
    }
    CHECK(!disk_close(fd));
    if (with_witness) {
        OK(add_at(1));
        aftermath(expect_two, true);
    } else {
        OK(adopt());
        aftermath(check_adopt, true);
    }
}

static unsigned continuations(void) {
    unsigned start = cases;
    had = landed = 0;
    first_intent();
    /* The first writer left a visible intent but no data. Tear the
     * replacement in the other slot and try again after a power cut. */
    prepare_log();
    sg_os.pwrite = pause_writer;
    sg_error rc;
    pause_at = AFTER_INTENT;
    CHECK(!attempt(add, &rc));
    pause_at = TEAR_INTENT;
    tear = SLOT/2;
    CHECK(!attempt(add, &rc));
    sg_os.pwrite = disk_pwrite;
    aftermath(check_log, false);
    had = 1;
    continue_adopt(false);
    continue_adopt(true);
    continue_append(false);
    continue_withdrawal();
    short_final();
    refused_flush();
    copied_log(false);
    copied_log(true);
    for (tear = 1; tear < SLOT; ++tear) continue_append(true);
    return cases-start;
}

/* Run with each read failing in turn, then with each bit of each read wrong.
 * A failure is reported as one. A wrong bit may pass unnoticed only where it
 * changes nothing that is returned, which `act` itself checks. */
static unsigned failed, lies;
static void misread(sg_error (*act)(void), bool writes) {
    for (blind = 1; ; ++blind) {
        lie = -1;
        reads = 0;
        sg_error rc = act();
        if (reads < blind) {
            OK(rc);
            break;
        }
        CHECK(rc == SG_IO);
        ++failed;
        seen = 1;
        for (lie = 0; !writes && (size_t)lie < 8*seen; ++lie) {
            reads = 0;
            rc = act();
            CHECK(!rc || rc == SG_CORRUPT || rc == SG_WITNESS);
            /* The head as read is compared with the entries, not only with
             * the witness. Nothing else is read in 32 bytes. */
            if (seen == 32) CHECK(rc == SG_CORRUPT);
            lies += seen > 0;
        }
    }
    blind = 0;
}
static sg_error read_state(void) {
    sg_session s;
    sg_error rc = sg_load(path, &s);
    CHECK(rc || same(&s, &new));
    CHECK(lie < 0 || blind != reads || rc);
    return rc;
}
static sg_entry known[4];
static unsigned position;
static sg_error read_log(void) {
    sg_entry e;
    sg_error rc = sg_log_load(&here, position, &e);
    const sg_entry *k = known+position;
    CHECK(rc || (same(&e.state, &k->state) && !memcmp(&e.hash, &k->hash, 32) && e.seq == k->seq &&
                 e.epoch == k->epoch && e.time_ns == k->time_ns && e.count == k->count &&
                 !memcmp(&e.circuit, &k->circuit, 32) && !memcmp(&e.trace, &k->trace, 32)));
    return rc;
}
static sg_error read_all(void) {
    sg_log_info info;
    sg_error rc = sg_log_verify(NULL, &here, NULL, NULL, NULL, &info);
    CHECK(rc || (info.entries == had && info.witnessed && !info.torn && !memcmp(&info.head, heads+had-1, 32)));
    return rc;
}
static sg_error append_blind(void) {
    sg_error rc = add();
    CHECK(!rc || log_unchanged());
    return rc;
}

int main(int argc, char **argv) {
    CHECK(argc == 1);
    CHECK(snprintf(dir, sizeof dir, "%s.crash.XXXXXX", argv[0]) < (int)sizeof dir && mkdtemp(dir));
    OK(sg_open(&rt, HOST));
    watch();
    NAME(path, "%s/state", dir);
    NAME(guard, "%s.lock", path);
    NAME(disk.name[0].path, "%s", path);
    unsigned steps_taken = 0;
    for (had = 0; had < 3; ++had) steps_taken = sweep(prepare_state, update, check_state, state_unchanged, update_again);
    had = 2;
    prepare_state();
    OK(update());
    misread(read_state, false);
    CHECK(failed == 1 && lies == 8*76);
    remove_all();
    CHECK(!unlink(guard));
    CHECK(strays > 0);
    printf("state file: %u restart combinations at up to %u operations, %u with zeros, "
           "all readable, none lost an acknowledged update; %u temporary files replaced\n",
           cases, steps_taken, zeroed, strays);
    cases = steps_taken = zeroed = 0;
    NAME(path, "%s/log", dir);
    NAME(guard, "%s", path);
    NAME(disk.name[0].path, "%s", path);
    NAME(disk.name[1].path, "%s.head", path);
    NAME(apart, "%s/apart", dir);
    CHECK(!mkdir(apart, 0700));
    unsigned continued = 0;
    for (unsigned place = 0; place < 2; ++place) { /* the witness beside the log, then elsewhere */
        if (place) {
            NAME(disk.name[1].path, "%s/log.head", apart);
            here.witness = disk.name[1].path;
        }
        for (had = 0; had < 3; ++had) {
            unsigned n = sweep(prepare_log, add, check_log, log_unchanged, add_again);
            if (n > steps_taken) steps_taken = n;
            if (had) sweep(prepare_adopt, adopt, check_adopt, log_unchanged, adopt_again);
        }
        continued += continuations();
        remove_all();
    }
    CHECK(!rmdir(apart));
    NAME(disk.name[1].path, "%s.head", path);
    here.witness = NULL;
    failed = lies = 0;
    had = 3;
    prepare_log();
    for (position = 0; position < had; ++position) OK(sg_log_load(&here, position, known+position));
    for (position = 0; position < had; ++position) misread(read_log, false);
    misread(read_all, false);
    misread(append_blind, true);
    CHECK(!unlink(disk.name[1].path));
    misread(adopt, true);
    remove_all();
    printf("reads: %u that failed were reported, %u with a wrong bit never gave a wrong answer\n",
           failed, lies);
    printf("log: %u restart combinations at up to %u operations, %u with zeros, none lost an "
           "acknowledged entry; %u in successive-writer tests\n", cases, steps_taken, zeroed, continued);
    sg_close(rt);
    CHECK(!rmdir(dir));
    return 0;
}
