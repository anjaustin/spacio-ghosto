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
 * last flush, names as of the last directory sync. Everything newer may be
 * lost or may remain, in any combination. A file may also keep a length it
 * gained without the data that came with it, which then reads as zeros. On
 * Darwin only F_FULLFSYNC flushes file contents. */

enum { NAMES = 2, FILES = 4, ROOM = 2048, DESCRIPTORS = 64 };
enum { CLOSED, OTHER, DIRECTORY, FIRST }; /* what a descriptor refers to */
typedef struct { uint8_t data[ROOM]; size_t size; } bytes;
static struct {
    struct { bytes now, kept; } file[FILES];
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
        if (*disk.name[1].path) unlink(disk.name[1].path); /* left by a failed attempt */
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
        CHECK(pwrite(fd, p, n*part/4+!part, at) > 0);
        look(fd);
    }
    if (step()) return -1;
    ssize_t done = pwrite(fd, p, n, at);
    look(fd);
    return done;
}
static ssize_t disk_write(int fd, const void *p, size_t n) { return disk_pwrite(fd, p, n, 0); }
static int disk_ftruncate(int fd, off_t n) {
    guarded();
    if (step()) return -1;
    int rc = ftruncate(fd, n);
    look(fd);
    return rc;
}
static int flushed(int fd) {
    if (refers[fd] == DIRECTORY) for (unsigned i = 0; i < NAMES; ++i)
        if (disk.name[i].dir == directory[fd]) disk.name[i].kept = disk.name[i].now;
    if (refers[fd] >= FIRST) disk.file[refers[fd]-FIRST].kept = disk.file[refers[fd]-FIRST].now;
    return 0;
}
static int disk_fsync(int fd) {
    if (step()) return -1;
#ifdef F_FULLFSYNC /* unless F_FULLFSYNC itself failed */
    if (refers[fd] >= FIRST && how < FAIL) return 0;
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

/* Bit i loses name i, bit NAMES+k the contents of file k, since the last
 * flush. Bit NAMES+files+k then keeps the length file k gained, with zeros.
 * `after` is the disk at the moment the power went. False for a combination
 * that is the same as another. */
static bool restart(unsigned lost) {
    unsigned files = after.files;
    for (unsigned k = 0; k < files; ++k)
        if (lost >> (NAMES+files+k) & 1 &&
            (!(lost >> (NAMES+k) & 1) || after.file[k].now.size <= after.file[k].kept.size))
            return false;
    for (unsigned i = 0; i < NAMES; ++i) if (*after.name[i].path) unlink(after.name[i].path);
    for (unsigned i = 0; i < NAMES; ++i) {
        int k = lost >> i & 1 ? after.name[i].kept : after.name[i].now;
        if (k < 0) continue;
        bytes b = lost >> (NAMES+k) & 1 ? after.file[k].kept : after.file[k].now;
        if (lost >> (NAMES+files+k) & 1) {
            memset(b.data+b.size, 0, after.file[k].now.size-b.size);
            b.size = after.file[k].now.size;
            ++zeroed;
        }
        int fd = open(after.name[i].path, O_WRONLY|O_CREAT|O_EXCL, 0600);
        CHECK(fd >= 0 && write(fd, b.data, b.size) == (ssize_t)b.size && !close(fd));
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
    for (unsigned lost = 0; lost < 1u << (NAMES+2*after.files); ++lost) {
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
            prepare();
            settled();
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
            /* After one failure the change is withdrawn, so it may be repeated. */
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
static sg_session old, new;
static sg_error update(void) {
    sg_session s;
    return sg_update(rt, path, SG_LOW_FIRST, evidence+had, 1, &s, NULL);
}
static void prepare_state(void) {
    remove_all();
    settled();
    sg_start(&old, SG_LOW_FIRST);
    if (had) {
        OK(sg_update(rt, path, SG_LOW_FIRST, evidence, had, &old, NULL));
    }
    new = old;
    OK(sg_observe(rt, &new, evidence+had, 1, NULL));
    *disk.name[1].path = 0;
}
/* Withdrawn unless the disk also failed the withdrawal: look first. A state
 * the caller only saw was never acknowledged. */
static bool update_again(void) {
    sg_session s;
    if (!sg_load(path, &s) && same(&s, &new)) return false;
    OK(update());
    return true;
}
static bool state_unchanged(void) {
    sg_session s;
    return had ? !sg_load(path, &s) && same(&s, &old) : access(path, F_OK) != 0;
}
/* A complete old or new file, and never the old one once the new one was
 * acknowledged. */
static void check_state(bool reported) {
    char stray[1100]; /* a temporary file may remain and is in nobody's way */
    memcpy(stray, after.name[1].path, sizeof stray);
    sg_session s;
    sg_error rc = sg_load(path, &s);
    bool absent = rc == SG_IO && access(path, F_OK);
    if (!had && !reported && absent) s = old;
    else OK(rc);
    CHECK(same(&s, &new) || (same(&s, &old) && !reported));
    if (same(&s, &old)) OK(update());
    if (*stray && !access(stray, F_OK)) CHECK(!unlink(stray));
    OK(sg_load(path, &s));
    CHECK(same(&s, &new));
}

static sg_log here = {.path = path};
static sg_digest heads[4];
static sg_error add(void) {
    sg_entry e;
    return sg_log_append(rt, &here, SG_LOW_FIRST, true, evidence, 1+had%3, NULL, NULL, &e, NULL);
}
static void prepare_log(void) {
    remove_all();
    settled();
    for (unsigned i = 0; i < had; ++i) {
        sg_entry e;
        OK(sg_log_append(rt, &here, SG_LOW_FIRST, true, evidence, 1, NULL, NULL, &e, NULL));
        heads[i] = e.hash;
    }
}
static bool log_unchanged(void) {
    struct stat info;
    return stat(path, &info) ? !had : info.st_size == (off_t)had*SG_LOG_ENTRY;
}
/* Nothing acknowledged is ever missing, and the next append just works. */
static void check_log(bool reported) {
    sg_log_info info = {0};
    sg_error rc = sg_log_verify(NULL, &here, had ? heads+had-1 : NULL, NULL, NULL, &info);
    if (had || reported || info.entries) {
        OK(rc);
        CHECK(info.witnessed && info.entries >= had+reported && info.entries <= had+1+landed);
        CHECK(!had || info.anchor == had-1);
    } else CHECK(rc == SG_IO || rc == SG_CORRUPT);
    uint64_t n = info.entries;
    OK(add());
    OK(sg_log_verify(rt, &here, NULL, NULL, NULL, &info));
    CHECK(info.entries == n+1 && info.witnessed && !info.torn);
}

/* A log that has no witness yet. */
static void prepare_adopt(void) {
    prepare_log();
    CHECK(!unlink(disk.name[1].path));
}
static sg_error adopt(void) {
    sg_log_info info;
    return sg_log_adopt(&here, &info);
}
static bool add_again(void) {
    OK(add());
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
    printf("state file: %u disks left by faults at each of up to %u operations, %u with zeros, "
           "all readable, none lost an acknowledged update\n", cases, steps_taken, zeroed);
    cases = steps_taken = zeroed = 0;
    NAME(path, "%s/log", dir);
    NAME(guard, "%s", path);
    NAME(disk.name[0].path, "%s", path);
    NAME(disk.name[1].path, "%s.head", path);
    NAME(apart, "%s/apart", dir);
    CHECK(!mkdir(apart, 0700));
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
    printf("log: %u disks left by faults at each of up to %u operations, %u with zeros, none lost an "
           "acknowledged entry\n", cases, steps_taken, zeroed);
    sg_close(rt);
    CHECK(!rmdir(dir));
    return 0;
}
