#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "check.h"
#include "system.h"
#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <stdarg.h>

/* The command line runs here too, in this process, and each of its calls
 * into the library can be made to fail. */
static unsigned inner, inner_at;
static sg_error hurt(sg_error rc) { return ++inner == inner_at ? SG_DEVICE_ERROR : rc; }
#define sg_gate(...) hurt(sg_gate(__VA_ARGS__))
#define sg_clean_start(...) hurt(sg_clean_start(__VA_ARGS__))
#define sg_teach(...) hurt(sg_teach(__VA_ARGS__))
#define sg_predict(...) hurt(sg_predict(__VA_ARGS__))
#define sg_observe(...) hurt(sg_observe(__VA_ARGS__))
#define sg_query(...) hurt(sg_query(__VA_ARGS__))
#define sg_probe(...) hurt(sg_probe(__VA_ARGS__))
#define main program_main /* the program calls sg_main */
#include "../src/main.c"
#undef main
#undef sg_gate
#undef sg_clean_start
#undef sg_teach
#undef sg_predict
#undef sg_observe
#undef sg_query
#undef sg_probe

/* Every call the library makes into the system fails in turn, is
 * interrupted by a signal, or transfers less than it asked for. A GPU
 * driver is simulated for the same purpose. Each operation must then
 * report an error or give the right result, leave what it stores as it was
 * or as it should be, and give back every descriptor, mapping and driver
 * object it took. Flushes are counted but not passed on: what survives a
 * power cut is the subject of the crash test. A full flush that fails takes
 * the plain one after it down too, as a disk that cannot flush would. */
enum { FAIL, INTERRUPT, SHORT };
static sg_system real;
static sg_process real_client;
static unsigned calls, target, mode, runs;
static long held, mapped, objects;
static bool doomed, swapped, struck, moving; /* struck: the call to fail was made; moving: it was a read or a send */

static bool hit(void) {
    bool now = ++calls == target;
    struck |= now;
    return now;
}
static bool fails(void) { return hit() && mode != SHORT; }
static int refuse(void) {
    errno = mode == INTERRUPT ? EINTR : EIO;
    return -1;
}

/* What another process does to the log just before this one creates it, or
 * locks it. */
static enum { NEVER, CREATING, LOCKING } moment;
static void (*meanwhile)(void);
static void overtake(void) {
    moment = NEVER;
    meanwhile();
}
static unsigned zeroth, returned; /* which open is to get descriptor 0; whether it came back */
static int stale; /* the errno it leaves, as a call that succeeds may */
static int fresh = -1; /* the new state file while it is open */
static bool lost; /* closing it failed: what was written may be gone */
static int w_open(const char *path, int flags, ...) {
    if (moment == CREATING && flags & O_CREAT) overtake();
    va_list args;
    va_start(args, flags);
    int permissions = flags & O_CREAT ? va_arg(args, int) : 0;
    va_end(args);
    if (fails()) return refuse();
    int fd = real.open(path, flags, permissions);
    held += fd >= 0;
    size_t n = strlen(path);
    bool new = fd >= 0 && n > 7 && !strcmp(path+n-7, ".tmp.sg");
    if (new) fresh = fd;
    if (fd > 0 && zeroth && !--zeroth) {
        CHECK(!dup2(fd, 0) && !real.close(fd));
        if (new) fresh = 0;
        errno = stale;
        return 0;
    }
    return fd;
}
static int w_close(int fd) {
    bool failed = fails();
    if (fd == fresh) {
        lost |= failed;
        fresh = -1;
    }
    int rc = real.close(fd);
    CHECK(!rc); /* it was open */
    held -= !rc;
    if (!rc && !fd) returned += real.open("/dev/null", O_RDONLY) == 0;
    return failed ? refuse() : rc;
}
#define TRANSFER(call) do { \
    if (hit()) { \
        if (mode != SHORT) return refuse(); \
        n /= 2; \
    } \
    return call; \
} while (0)
static ssize_t w_read(int fd, void *p, size_t n) {
    moving |= calls+1 == target;
    TRANSFER(real.read(fd, p, n));
}
static ssize_t w_pread(int fd, void *p, size_t n, off_t at) { TRANSFER(real.pread(fd, p, n, at)); }
static ssize_t w_pwrite(int fd, const void *p, size_t n, off_t at) {
    TRANSFER(real.pwrite(fd, p, n, at));
}
static ssize_t w_send(int fd, const void *p, size_t n, int flags) {
    moving |= calls+1 == target;
    TRANSFER(real_client.send(fd, p, n, flags));
}
/* Standard output and error reach nobody here. */
static ssize_t w_write(int fd, const void *p, size_t n) {
    TRANSFER(fd == 1 || fd == 2 ? (ssize_t)n : real.write(fd, p, n));
}
static unsigned foreign; /* a file with content belongs to someone else, or to another group */
static bool volumes; /* each file is the first one of its own volume */
static ino_t restless; /* unless 0, no file has the same number twice */
static int w_fstat(int fd, struct stat *s) {
    if (fails()) return refuse();
    int rc = real.fstat(fd, s);
    if (!rc && s->st_size) s->st_uid += foreign == 1, s->st_gid += foreign == 2;
    if (!rc) s->st_nlink = 1; /* as exFAT and FAT say even of a removed file */
    if (!rc && volumes) s->st_dev = (dev_t)s->st_ino, s->st_ino = 1;
    if (!rc && restless) s->st_ino = ++restless;
    return rc;
}
static int w_fsync(int fd) {
    (void)fd;
    bool failed = fails() || doomed;
    doomed = false;
    return failed ? refuse() : 0;
}
static int w_fcntl(int fd, int command, ...) {
    if (fails()) {
#ifdef F_FULLFSYNC
        doomed = command == F_FULLFSYNC && mode == FAIL;
#endif
        return refuse();
    }
    if (command != F_SETFD) return 0;
    va_list args;
    va_start(args, command);
    int value = va_arg(args, int);
    va_end(args);
    return real.fcntl(fd, command, value);
}
static int w_fchmod(int fd, mode_t to) { return fails() ? refuse() : real.fchmod(fd, to); }
static int w_flock(int fd, int how) {
    if (moment == LOCKING) overtake();
    return fails() ? refuse() : real.flock(fd, how);
}
static int w_ftruncate(int fd, off_t n) { return fails() ? refuse() : real.ftruncate(fd, n); }
static int w_rename(const char *from, const char *to) {
    return fails() ? refuse() : real.rename(from, to);
}
static int w_unlink(const char *path) { return fails() ? refuse() : real.unlink(path); }
static void *w_mmap(void *p, size_t n, int protection, int flags, int fd, off_t at) {
    if (fails()) {
        errno = ENOMEM;
        return MAP_FAILED;
    }
    void *q = real.mmap(p, n, protection, flags, fd, at);
    mapped += q != MAP_FAILED;
    return q;
}
static int w_munmap(void *p, size_t n) {
    bool failed = fails();
    int rc = real.munmap(p, n);
    mapped -= !rc;
    return failed ? refuse() : rc;
}
static int w_mprotect(void *p, size_t n, int protection) {
    return fails() ? refuse() : real.mprotect(p, n, protection);
}
static int w_clock(clockid_t id, struct timespec *t) {
    return fails() ? refuse() : real.clock_gettime(id, t);
}
static int w_socketpair(int domain, int type, int protocol, int *fd) {
    if (fails()) return refuse();
    int rc = real_client.socketpair(domain, type, protocol, fd);
    held += rc ? 0 : 2;
    if (!rc && swapped) {
        int first = fd[0];
        fd[0] = fd[1];
        fd[1] = first;
    }
    return rc;
}
/* These report an error number instead of setting errno. */
static int w_spawn_init(posix_spawn_file_actions_t *a) { return fails() ? EIO : real_client.spawn_init(a); }
static int w_spawn_dup2(posix_spawn_file_actions_t *a, int from, int to) {
    return fails() ? EIO : real_client.spawn_dup2(a, from, to);
}
static int w_spawn_destroy(posix_spawn_file_actions_t *a) {
    bool failed = fails();
    int rc = real_client.spawn_destroy(a);
    return failed ? EIO : rc;
}
static int w_spawn(pid_t *pid, const char *path, const posix_spawn_file_actions_t *a,
                   const posix_spawnattr_t *attributes, char *const *argv, char *const *envp) {
    return fails() ? EIO : real_client.spawn(pid, path, a, attributes, argv, envp);
}
/* A failed wait still collects the child, or it would linger. */
static pid_t w_waitpid(pid_t pid, int *status, int options) {
    if (!fails()) return real_client.waitpid(pid, status, options);
    if (mode == FAIL) real_client.waitpid(pid, status, options);
    return refuse();
}

/* An OpenCL driver that runs the library's kernel on the processor. Its text
 * is also C, so a request must mean to it what the library meant. */
typedef uint32_t U;
typedef uint64_t L;
typedef void *Obj;
typedef struct { size_t size; uint8_t *data; } buffer;
static char handle;
static U platforms = 1, little = 1;
static bool no_device, backwards, lie;
static buffer *bound[3];
static U item; /* the lane a kernel computes */
#define SG_KERNEL(...) __VA_ARGS__
#define __kernel static
#define __global
#define uint uint32_t
#define get_global_id(dimension) (item+dimension)
#include "../src/route.cl.h"
#undef uint
#undef get_global_id

static Obj made(int *err) {
    if (fails()) {
        *err = -1;
        return NULL;
    }
    *err = 0;
    ++objects;
    return &handle;
}
static int gone(Obj o) { (void)o; --objects; return 0; }
static const char *installed; /* the only name of the library, or any */
static void *gpu_open(const char *name, int how) {
    (void)how;
    if (installed && strcmp(name, installed)) return NULL;
    if (fails()) {
#ifndef __APPLE__
        struck = false; /* another name is tried */
#endif
        return NULL;
    }
    ++objects;
    return &handle;
}
static int gpu_close(void *library) { return gone(library); }
static int platform_ids(U room, Obj *found, U *n) {
    CHECK(room == 16);
    if (fails()) return -1;
    for (U i = 0; i < room && i < platforms; ++i) found[i] = &handle;
    *n = platforms;
    return 0;
}
static int device_ids(Obj platform, L type, U room, Obj *found, U *n) {
    (void)n;
    CHECK(platform == &handle && type == 4 && room == 1);
    *found = &handle; /* also when it fails: what it leaves then means nothing */
    return fails() || no_device ? -1 : 0;
}
static int device_info(Obj device, U what, size_t size, void *value, size_t *n) {
    (void)n;
    CHECK(device == &handle);
    if (fails()) return -1;
    if (what == 0x1026) {
        CHECK(size == sizeof little);
        memcpy(value, &little, sizeof little);
    } else {
        CHECK(what == 0x102b);
        snprintf(value, size, "simulated GPU");
    }
    return 0;
}
static Obj context(const intptr_t *properties, U n, const Obj *devices,
                   void (*notify)(const char *, const void *, size_t, void *), void *user, int *err) {
    (void)properties; (void)notify; (void)user;
    CHECK(n == 1 && *devices == &handle);
    return made(err);
}
static Obj queue(Obj c, Obj device, L properties, int *err) {
    CHECK(c == &handle && device == &handle && properties == 2); /* events with times */
    return made(err);
}
static Obj source(Obj c, U n, const char **text, const size_t *lengths, int *err) {
    CHECK(c == &handle && n == 1 && !lengths && !strncmp(*text, "__kernel void route(", 20));
    return made(err);
}
static int build(Obj p, U n, const Obj *devices, const char *options, void (*done)(Obj, void *),
                 void *user) {
    (void)done; (void)user;
    CHECK(p == &handle && n == 1 && *devices == &handle && !strcmp(options, "-cl-std=CL1.2"));
    return fails() ? -1 : 0;
}
static int build_info(Obj p, Obj device, U what, size_t size, void *value, size_t *n) {
    (void)n;
    CHECK(p == &handle && device == &handle && what == 0x1183);
    snprintf(value, size, "simulated build log");
    return 0;
}
static Obj kernel(Obj p, const char *name, int *err) {
    (void)p;
    CHECK(!strcmp(name, "route"));
    return made(err);
}
static Obj create_buffer(Obj c, L flags, size_t size, void *host, int *err) {
    CHECK(c == &handle && flags == (host ? 4|32 : size%sizeof(sg_step) ? 2 : flags & 3));
    if (fails()) {
        *err = -1;
        return NULL;
    }
    buffer *b = malloc(sizeof *b);
    CHECK(b && (b->data = malloc(size)));
    b->size = size;
    if (host) memcpy(b->data, host, size);
    else memset(b->data, 0x5a, size);
    *err = 0;
    ++objects;
    return b;
}
static int release_buffer(Obj o) {
    buffer *b = o;
    gone(o);
    free(b->data);
    free(b);
    return 0;
}
static int kernel_arg(Obj k, U index, size_t size, const void *value) {
    (void)k;
    if (fails()) return -1;
    CHECK(index < 3 && size == sizeof(Obj));
    memcpy(bound+index, value, sizeof(Obj));
    return 0;
}
static int launch(Obj q, Obj k, U dimensions, const size_t *offset, const size_t *global,
                  const size_t *local, U waits, const Obj *wait, Obj *event) {
    (void)local; (void)waits; (void)wait;
    CHECK(q == &handle && k == &handle && dimensions == 1 && !offset);
    if (fails()) return -1;
    /* The buffers hold exactly what the request says. */
    const U *in = (const U *)bound[0]->data;
    U at = 74;
    for (U t = 0; t < in[0]; ++t) at += 13+in[at+12];
    if (in[1]) {
        CHECK(in[1] == at);
        at += 12*(U)*global;
    }
    CHECK(bound[0]->size == 4*at && bound[1]->size == *global*in[0]*sizeof(sg_step));
    CHECK(bound[2]->size == 4**global);
    for (item = 0; item < *global; ++item) route(in, (U *)bound[1]->data, (U *)bound[2]->data);
    if (lie) ((sg_step *)bound[1]->data)->bits.w[0] ^= 1;
    *event = &handle;
    ++objects;
    return 0;
}
static int read_buffer(Obj q, Obj from, U blocking, size_t offset, size_t size, void *to,
                       U waits, const Obj *wait, Obj *event) {
    (void)waits; (void)wait; (void)event;
    CHECK(q == &handle && blocking == 1);
    if (fails()) return -1;
    const buffer *b = from;
    CHECK(offset+size <= b->size);
    memcpy(to, b->data+offset, size);
    return 0;
}
static int profiling(Obj event, U what, size_t size, void *value, size_t *n) {
    (void)event; (void)n;
    if (fails()) return -1;
    L t = what == 0x1282 ? 1000 : backwards ? 500 : 3000;
    CHECK(size == sizeof t);
    memcpy(value, &t, sizeof t);
    return 0;
}
static void *gpu_symbol(void *library, const char *name) {
    static const struct { const char *name; void *f; } driver[] = {
        {"clGetPlatformIDs", (void *)platform_ids}, {"clGetDeviceIDs", (void *)device_ids},
        {"clGetDeviceInfo", (void *)device_info}, {"clCreateContext", (void *)context},
        {"clCreateCommandQueue", (void *)queue}, {"clCreateProgramWithSource", (void *)source},
        {"clBuildProgram", (void *)build}, {"clGetProgramBuildInfo", (void *)build_info},
        {"clCreateKernel", (void *)kernel}, {"clCreateBuffer", (void *)create_buffer},
        {"clSetKernelArg", (void *)kernel_arg}, {"clEnqueueNDRangeKernel", (void *)launch},
        {"clEnqueueReadBuffer", (void *)read_buffer},
        {"clGetEventProfilingInfo", (void *)profiling}, {"clReleaseEvent", (void *)gone},
        {"clReleaseMemObject", (void *)release_buffer}, {"clReleaseKernel", (void *)gone},
        {"clReleaseProgram", (void *)gone}, {"clReleaseCommandQueue", (void *)gone},
        {"clReleaseContext", (void *)gone},
    };
    (void)library;
    if (fails()) return NULL;
    for (unsigned i = 0; i < sizeof driver/sizeof *driver; ++i)
        if (!strcmp(driver[i].name, name)) return driver[i].f;
    CHECK(!"an OpenCL function the simulation lacks");
    return NULL;
}

static void install(void) {
    real = sg_os;
    real_client = sg_client;
    sg_os = (sg_system){
        w_open, w_close, w_read, w_write, w_pread, w_pwrite, w_fstat, w_fsync, w_fcntl, w_fchmod,
        w_flock, w_ftruncate, w_rename, w_unlink, w_mmap, w_munmap, w_mprotect, w_clock, gpu_open,
        gpu_symbol, gpu_close,
    };
    sg_client = (sg_process){
        w_socketpair, w_send, w_spawn_init, w_spawn_dup2, w_spawn_destroy, w_spawn, w_waitpid,
    };
}

static char dir[1024], state[1100], lg[1100], apart[1100], peer[1100], self[1100], longer[1100];
static sg_runtime *rt, *gpu, *device;
static const sg_round r[] = {{{7,7,0,7}}, {{0,0,0,7}}, {{0,0,0,7}}};
static sg_session one, two, ready;
static sg_log here = {lg, NULL};
static sg_entry entries[3];
static unsigned landings; /* failed appends whose entry stayed */
static uint8_t x[200], y[200], answers[200];
static sg_program *small;
static sg_step trace[SG_TICKS], expected[SG_TICKS], two_ticks[2];
static sg_devonn client;
static unsigned before, replayed; /* rounds or entries already stored; ticks of a replay */

static void erase(const char *path) {
    DIR *d = opendir(path);
    CHECK(d);
    for (struct dirent *e; (e = readdir(d)); ) {
        char name[1400];
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        snprintf(name, sizeof name, "%s/%s", path, e->d_name);
        CHECK(!unlink(name) || (errno == EPERM && !rmdir(name)) || (errno == EISDIR && !rmdir(name)));
    }
    closedir(d);
}
static void clear(void) {
    erase(apart);
    CHECK(!rmdir(apart));
    erase(dir);
    CHECK(!mkdir(apart, 0700));
}
static sg_log_info verified(sg_error want) {
    sg_log_info info;
    CHECK(sg_log_verify(NULL, &here, NULL, NULL, NULL, &info) == want);
    return info;
}
/* Files as the library wrote them once, put back without flushing. */
enum { SLOT = 120 }; /* one record of a witness */
typedef struct { uint8_t data[512]; size_t size; } contents;
static contents saved_state, saved_log, saved_witness;
static void keep(const char *path, contents *c) {
    int fd = open(path, O_RDONLY);
    CHECK(fd >= 0);
    ssize_t n = read(fd, c->data, sizeof c->data);
    CHECK(n > 0 && (size_t)n < sizeof c->data && !close(fd));
    c->size = (size_t)n;
}
static void restore(const char *path, const contents *c) {
    int fd = open(path, O_WRONLY|O_CREAT|O_EXCL, 0600);
    CHECK(fd >= 0 && write(fd, c->data, c->size) == (ssize_t)c->size && !close(fd));
}
static void log_of(unsigned n) {
    clear();
    before = n;
    if (!n) return;
    CHECK(n == 2);
    char w[1200];
    snprintf(w, sizeof w, "%s", here.witness ? here.witness : lg);
    if (!here.witness) strcat(w, ".head");
    restore(lg, &saved_log);
    restore(w, &saved_witness);
}

/* One operation, how to prepare for it, and what may come of it. */
typedef struct {
    const char *name;
    void (*setup)(void);
    sg_error (*act)(void);
    void (*judge)(sg_error);
} operation;

static unsigned sweep(const operation *o) {
    unsigned most = 0;
    for (mode = FAIL; mode <= SHORT; ++mode) {
        for (unsigned at = 1; ; ++at) {
            target = 0;
            if (o->setup) o->setup();
            long h = held, m = mapped, g = objects;
            calls = 0;
            struck = moving = lost = false;
            target = at;
            alarm(60); /* a lock that is never released ends the test */
            sg_error rc = o->act();
            alarm(0);
            bool reached = calls >= at;
            target = 0;
            if (held != h || mapped != m || objects != g)
                fprintf(stderr, "%s: call %u %s left %ld descriptors, %ld mappings, %ld objects\n",
                        o->name, at, mode == FAIL ? "failing" : mode == INTERRUPT ? "interrupted" :
                        "short", held-h, mapped-m, objects-g);
            CHECK(held == h && mapped == m && objects == g);
            o->judge(rc);
            ++runs;
            if (!reached) {
                OK(rc);
                if (calls > most) most = calls;
                break;
            }
        }
    }
    return most;
}

static sg_error open_model(void) {
    sg_runtime *model;
    sg_error rc = sg_open(&model, SG_AIE_MODEL);
    if (!rc) sg_close(model);
    return rc;
}
static void memory_only(sg_error rc) { CHECK(!rc || rc == SG_NOMEM); }
static sg_error new_program(void) {
    sg_program *p = sg_program_new(SG_TICKS);
    sg_program_free(p);
    return p ? SG_OK : SG_NOMEM;
}

static void no_state(void) {
    clear();
    before = 0;
}
static void one_round(void) {
    clear();
    restore(state, &saved_state);
    CHECK(!chmod(state, 0751));
    before = 1;
}
/* A writer was killed before it could put its new file in place. */
static char unsaved[1200];
static void unsaved_round(void) {
    one_round();
    restore(unsaved, &saved_log);
}
static void unsaved_first(void) {
    no_state();
    restore(unsaved, &saved_log);
}
static unsigned permissions(const char *path) {
    struct stat info;
    CHECK(!stat(path, &info) && S_ISREG(info.st_mode));
    return info.st_mode & 07777;
}
static sg_error add_round(void) {
    sg_session s;
    sg_error rc = sg_update(rt, state, SG_LOG_HEAD, SG_LOW_FIRST, r+before, 1, &s, NULL);
    CHECK(rc || s.rounds == before+1);
    CHECK(rc == SG_IO || !lost);
    return rc;
}
static void created(sg_error rc) {
    sg_session s;
    sg_error loaded = sg_load(state, &s);
    if (rc) CHECK(rc == SG_IO && loaded == SG_IO && access(state, F_OK));
    else {
        char lock[1200];
        snprintf(lock, sizeof lock, "%s.lock", state);
        CHECK(!loaded && same(&s, &one) && permissions(state) == 0600 && permissions(lock) == 0600);
    }
    CHECK(access(unsaved, F_OK));
}
static void begun(sg_error rc) {
    if (rc) CHECK(rc == SG_IO && access(state, F_OK)); /* the leftover may still be there */
    else created(rc);
}
static void extended(sg_error rc) {
    sg_session s;
    OK(sg_load(state, &s));
    CHECK(same(&s, rc ? &one : &two) && permissions(state) == 0751);
    CHECK(rc ? rc == SG_IO : access(unsaved, F_OK) != 0);
}
static sg_error load_state(void) {
    sg_session s;
    sg_error rc = sg_load(state, &s);
    CHECK(rc || same(&s, &one));
    return rc;
}
static void read_only(sg_error rc) { CHECK(!rc || rc == SG_IO || rc == SG_CORRUPT || rc == SG_WITNESS); }

static void no_log(void) { log_of(0); }
static void two_entries(void) { log_of(2); }
static void two_apart(void) {
    static char w[1200];
    snprintf(w, sizeof w, "%s/log.head", apart);
    here.witness = w;
    log_of(2);
}
/* An append that stopped after its intent, leaving the length it gained
 * as zeros: the witness names the entry, the log holds none of it. */
static void unfinished_append(void) {
    clear();
    before = 1;
    contents half = saved_log, intent = saved_witness;
    memset(half.data+SG_LOG_ENTRY, 0, SG_LOG_ENTRY);
    memset(intent.data, 0, SLOT);
    restore(lg, &half);
    char w[1200];
    snprintf(w, sizeof w, "%s.head", lg);
    restore(w, &intent);
}
static sg_error append_at(uint64_t at) {
    sg_entry e;
    sg_error rc = sg_log_append(rt, &here, at, SG_LOW_FIRST, false, r+before, 1, NULL, NULL, &e, NULL);
    CHECK(rc || e.seq == before);
    if (!rc) entries[before] = e;
    return rc;
}
static sg_error append(void) { return append_at(SG_LOG_HEAD); }
/* Whether the newest whole record of the witness is final and names `n` entries. */
static bool final_names(uint64_t n) {
    char w[1200];
    snprintf(w, sizeof w, "%s", here.witness ? here.witness : lg);
    if (!here.witness) strcat(w, ".head");
    contents c;
    keep(w, &c);
    uint64_t newest = 0, named = 0;
    bool pending = true;
    for (unsigned i = 0; i < 2 && (i+1)*SLOT <= c.size; ++i) {
        const uint8_t *b = c.data+i*SLOT;
        sg_sha h;
        sg_sha_start(&h);
        sg_sha_add(&h, b, SLOT-32);
        sg_digest seal = sg_sha_end(&h);
        uint64_t turn = 0, entries = 0;
        for (unsigned k = 0; k < 8; ++k) turn |= (uint64_t)b[8+k] << 8*k, entries |= (uint64_t)b[16+k] << 8*k;
        if (memcmp(b, "SGW1", 4) || memcmp(&seal, b+SLOT-32, 32) || turn <= newest) continue;
        newest = turn, named = entries, pending = b[4];
    }
    return newest && !pending && named == n;
}
/* After a failure the log is as it was, unless the final record naming the
 * entry was already written. A repeat at the same position finds out which. */
static unsigned empties; /* new logs left empty by an append that failed */
static void appended(sg_error rc) {
    CHECK(!rc || rc == SG_IO);
    sg_log_info info;
    if (rc && !before && !access(lg, F_OK)) {
        struct stat file;
        CHECK(!stat(lg, &file));
        empties += !file.st_size;
    }
    sg_error now = sg_log_verify(NULL, &here, NULL, NULL, NULL, &info);
    uint64_t n = !now ? info.entries : 0;
    if (!rc) {
        char w[1200];
        snprintf(w, sizeof w, "%s.head", lg);
        CHECK(!now && info.witnessed && n >= 1 && !memcmp(&info.head, &entries[n-1].hash, 32));
        CHECK(permissions(lg) == 0600 && permissions(here.witness ? here.witness : w) == 0600);
    }
    else CHECK(now ? now == SG_CORRUPT || now == SG_IO : info.witnessed);
    if (rc) {
        bool landed = !now && n == before+1;
        CHECK(landed ? final_names(n) : !now ? n == before : true);
        CHECK(append_at(before) == (landed ? SG_STALE : SG_OK));
        landings += landed;
    }
    info = verified(SG_OK);
    CHECK(info.witnessed && !info.torn);
}
static sg_error load_head(void) {
    sg_entry e;
    sg_error rc = sg_log_load(&here, SG_LOG_HEAD, &e);
    CHECK(rc || !memcmp(&e.hash, &entries[1].hash, 32));
    return rc;
}
static sg_error load_first(void) {
    sg_entry e;
    sg_error rc = sg_log_load(&here, 0, &e);
    CHECK(rc || (!memcmp(&e.hash, &entries[0].hash, 32) && same(&e.state, &one)));
    return rc;
}
static sg_error verify_all(void) {
    sg_log_info info;
    sg_error rc = sg_log_verify(NULL, &here, NULL, NULL, NULL, &info);
    CHECK(rc || (info.entries == 2 && info.witnessed));
    return rc;
}
static sg_error replay_one(void) {
    unsigned ticks;
    sg_error rc = sg_log_replay(rt, &here, 1, trace, SG_TICKS, &ticks);
    CHECK(rc || (ticks == replayed && !memcmp(trace, expected, ticks*sizeof *trace)));
    return rc;
}
static sg_log far = {longer, NULL};
enum { LONG = 241 }; /* entries: more than one read takes */
static sg_error verify_long(void) {
    sg_log_info info;
    sg_error rc = sg_log_verify(NULL, &far, NULL, NULL, NULL, &info);
    CHECK(rc || (info.entries == LONG && info.witnessed));
    return rc;
}
static void unwitnessed(void) {
    log_of(2);
    char w[1200];
    snprintf(w, sizeof w, "%s.head", lg);
    CHECK(!unlink(w));
}
static sg_error adopt_log(void) {
    sg_log_info info;
    return sg_log_adopt(&here, &info);
}
static void adopted(sg_error rc) {
    CHECK(!rc || rc == SG_IO);
    sg_log_info info;
    if (rc) OK(sg_log_adopt(&here, &info));
    info = verified(SG_OK);
    CHECK(info.witnessed && info.entries == 2);
}

static void fresh_budget(void) { client = (sg_devonn){peer, 1}; }
/* The peer reports its own failure when the library hangs up on it. */
static sg_error exchange(void) {
    int error = dup(2), null = open("/dev/null", O_WRONLY);
    CHECK(error > 2 && null > 2 && dup2(null, 2) == 2 && !close(null));
    sg_error rc = sg_execute(device, small, &(sg_plane){{0}}, trace, 2, NULL);
    CHECK(dup2(error, 2) == 2 && !close(error));
    return rc;
}
static void exchanged(sg_error rc) {
    CHECK(!client.frames_left);
    /* A frame goes on after an interruption or a short transfer, not after a failure. */
    if (moving) CHECK(rc == (mode == FAIL ? SG_DEVICE_ERROR : SG_OK));
    if (rc) CHECK(rc == SG_IO || rc == SG_DEVICE_ERROR || rc == SG_NOMEM);
    else CHECK(!memcmp(trace, two_ticks, sizeof two_ticks));
}

static sg_error open_gpu(void) {
    sg_runtime *g;
    sg_error rc = sg_open(&g, SG_OPENCL);
    CHECK(rc || !struck || mode == SHORT); /* no failed call goes unreported */
    if (!rc) {
        CHECK(!strcmp(sg_device_name(g), "simulated GPU"));
        sg_close(g);
    }
    return rc;
}
static void gpu_opened(sg_error rc) {
    CHECK(!rc || rc == SG_UNAVAILABLE || rc == SG_DEVICE_ERROR || rc == SG_NOMEM);
}
static sg_error run_gpu(void) {
    return sg_execute(gpu, small, &(sg_plane){{0}}, trace, 2, NULL);
}
static void ran(sg_error rc) {
    if (rc) CHECK(rc == SG_DEVICE_ERROR);
    else CHECK(!memcmp(trace, two_ticks, sizeof two_ticks));
}
static sg_error ask_gpu(void) {
    memset(y, 0, sizeof y);
    return sg_query(gpu, &ready, x, y, sizeof x);
}
static void answered(sg_error rc) {
    if (rc) CHECK(rc == SG_DEVICE_ERROR || rc == SG_NOMEM);
    else CHECK(!memcmp(y, answers, sizeof y));
}

/* The command line, as a process would run it. */
static int run(int argc, char **argv, char **envp) {
    witnesses = NULL;
    return sg_main(argc, argv, envp);
}
static int command(char **envp, ...) {
    char *argv[8];
    int argc = 0;
    va_list args;
    va_start(args, envp);
    for (char *a; (a = va_arg(args, char *)); ) argv[argc++] = a;
    va_end(args);
    argv[argc] = NULL;
    return run(argc, argv, envp);
}
static char *plain[] = {NULL};
static sg_error record_cli(void) {
    return command(plain, "sg", "record", lg, "111111000111", (char *)NULL) ? SG_IO : SG_OK;
}
static void recorded(sg_error rc) {
    (void)rc;
    sg_log_info info = verified(SG_OK);
    CHECK(info.witnessed && info.entries <= 3);
}

/* A device client that answers wrongly, as SG_FAIL_PEER says. */
enum { BODY = 1717200, HEADER = 256*1024 }; /* what the library reads after a header */
static int misbehave(const char *how) {
    static uint8_t reply[BODY+HEADER+1], input[65536];
    signal(SIGPIPE, SIG_IGN);
    bool hasty = !strcmp(how, "hasty"); /* a perfect reply, whatever follows the request's id */
    char id[33] = {0};
    if (hasty) CHECK(read(0, id, 32) == 32);
    while (read(0, input, sizeof input) > 0) {}
    size_t n = !strcmp(how, "short") ? BODY+1 : !strcmp(how, "long") ? sizeof reply : BODY+3;
    if (hasty) n = BODY+(size_t)snprintf((char *)reply, HEADER,
        "{\"target_build\":\"motorola/devonn_g_sys/devonn:14/U1TO34.1-157-5/2804ae-5eee1:user/release-keys\","
        "\"request_id\":\"%s\",\"wait\":1,\"dequeued\":1,\"buffers_matched\":true,\"released\":true,"
        "\"total\":0}\n", id);
    if (!strcmp(how, "nul")) memcpy(reply, "a\0\n", 3);
    for (size_t at = 0; at < n; ) {
        ssize_t sent = write(1, reply+at, n-at);
        if (sent <= 0) break;
        at += (size_t)sent;
    }
    return 0;
}
/* The request's id goes out, and nothing after it. */
static ssize_t cut_off;
static ssize_t id_only(int fd, const void *p, size_t n, int flags) {
    if (n == 32) return w_send(fd, p, n, flags);
    errno = EIO;
    return cut_off;
}
static sg_error refusing(void *user, const uint8_t packet[SG_PACKET], uint8_t out[SG_TENSOR]) {
    (void)user; (void)packet; (void)out;
    return SG_DEVICE_ERROR;
}
static int zero_clock(clockid_t id, struct timespec *t) {
    (void)id;
    *t = (struct timespec){0};
    return 0;
}

static struct timespec told;
static int told_clock(clockid_t id, struct timespec *t) {
    (void)id;
    *t = told;
    return told.tv_nsec == 999 ? -1 : 0;
}

/* The device client hangs up, answers wrongly, or would share a standard stream. */
static unsigned devices(void) {
    unsigned cases = 0;
    static const char *const wrong[] = {"short", "long", "nul"};
    for (unsigned i = 0; i < 3; ++i, ++cases) {
        CHECK(!setenv("SG_FAIL_PEER", wrong[i], 1));
        client = (sg_devonn){self, 1};
        CHECK(sg_execute(device, small, &(sg_plane){{0}}, trace, 2, NULL) == SG_DEVICE_ERROR);
    }
    /* A reply to a request that was not sent whole counts for nothing. */
    static uint8_t packet[SG_PACKET], tensor[SG_TENSOR];
    CHECK(!setenv("SG_FAIL_PEER", "hasty", 1));
    client = (sg_devonn){self, 2};
    OK(sg_devonn_submit(&client, packet, tensor));
    CHECK(client.frames_left == 1);
    sg_client.send = id_only;
    for (cut_off = -1; cut_off <= 0; ++cut_off, ++cases) {
        client = (sg_devonn){self, 2};
        CHECK(sg_devonn_submit(&client, packet, tensor) == SG_DEVICE_ERROR && !client.frames_left);
    }
    sg_client.send = w_send;
    int error = dup(2);
    CHECK(error > 2 && !close(2));
    for (unsigned k = 0; k < 2; ++k, ++cases) {
        swapped = k;
        client = (sg_devonn){peer, 1};
        long h = held;
        sg_error rc = sg_execute(device, small, &(sg_plane){{0}}, trace, 2, NULL);
        CHECK(rc == SG_IO && held == h && client.frames_left == 0);
    }
    swapped = false;
    CHECK(dup2(error, 2) == 2 && !close(error));
    /* A device that fails every frame, under each kind of work. */
    sg_runtime *broken;
    OK(sg_open(&broken, SG_AIE_DEVICE));
    OK(sg_attach_aie(broken, refusing, NULL));
    sg_learner l, kept;
    OK(sg_clean_start(&l, SG_LOW_FIRST, SG_KEEP_RECORDS));
    kept = l;
    sg_answer answer;
    CHECK(sg_teach(broken, &l, 7, NULL) == SG_DEVICE_ERROR && !memcmp(&l, &kept, sizeof l));
    CHECK(sg_predict(broken, &l, x, y, 1) == SG_DEVICE_ERROR);
    CHECK(sg_probe(broken, &ready, 0xaa, &answer, trace, NULL) == SG_DEVICE_ERROR);
    sg_close(broken);
    return cases+3;
}

/* Drivers without a usable GPU, a clock that runs backwards, a lane that
 * lies, and requests no caller of the library makes. */
static unsigned drivers(void) {
    sg_runtime *g;
    long before_objects = objects;
    platforms = 17;
    no_device = true;
    CHECK(sg_open(&g, SG_OPENCL) == SG_UNAVAILABLE);
    platforms = 1;
    no_device = false;
    little = 0;
    CHECK(sg_open(&g, SG_OPENCL) == SG_UNAVAILABLE && objects == before_objects);
    little = 1;
    /* The library is found under each of its names, and opened once. */
    static const char *const names[] = {
#ifdef __APPLE__
        "/System/Library/Frameworks/OpenCL.framework/OpenCL",
#else
        "libOpenCL.so.1", "libOpenCL.so",
#endif
        "libOpenCL.so.2"
    };
    for (unsigned i = 0; i < sizeof names/sizeof *names; ++i) {
        installed = names[i];
        bool known = i+1 < sizeof names/sizeof *names;
        CHECK(sg_open(&g, SG_OPENCL) == (known ? SG_OK : SG_UNAVAILABLE));
        if (known) sg_close(g);
        CHECK(objects == before_objects);
    }
    installed = NULL;
    backwards = true;
    CHECK(sg_execute(gpu, small, &(sg_plane){{0}}, trace, 2, NULL) == SG_DEVICE_ERROR);
    backwards = false;
    lie = true;
    CHECK(sg_query(gpu, &ready, x, y, sizeof x) == SG_MISMATCH);
    lie = false;
    static sg_plane launches[SG_BATCH+1];
    CHECK(sg_cl_run(gpu, small, &(sg_plane){{0}}, launches, 0, trace) == SG_INVALID);
    CHECK(sg_cl_run(gpu, small, &(sg_plane){{0}}, launches, SG_BATCH+1, trace) == SG_INVALID);
    CHECK(sg_cl_run(gpu, small, &(sg_plane){{0}}, NULL, 2, trace) == SG_INVALID);
    uint64_t n = 0, ns = 0;
    CHECK(sg_cl_profile(gpu, NULL, &ns) == SG_INVALID && sg_cl_profile(gpu, &n, NULL) == SG_INVALID);
    OK(sg_cl_profile(gpu, &n, &ns));
    CHECK(n > 0 && ns == 2000*n && objects == before_objects);
    sg_backend backend = rt->backend; /* no runtime holds another */
    rt->backend = (sg_backend)(SG_AIE_DEVICE+1);
    CHECK(sg_execute(rt, small, &(sg_plane){{0}}, trace, 2, NULL) == SG_UNAVAILABLE);
    rt->backend = backend;
    return 12;
}

/* The kernel gives what the scalar executor gives: sessions in one call and
 * in two, every batch size, all the links a program can have, a collision. */
static uint64_t kernel_steps(void) {
    uint64_t steps = 0;
    for (unsigned v = 0; v < 512; ++v) {
        sg_round given[3] = {code(v & 15), code(v >> 4 & 15), code(8)};
        for (unsigned first = 1; first <= 3; ++first) {
            sg_session a, b;
            sg_start(&a, v >> 8);
            b = a;
            for (unsigned at = 0; at < 3 && a.status == SG_HOLD; at += at ? 3-at : first) {
                sg_stats m, n;
                unsigned count = at ? 3-at : first;
                OK(sg_observe(rt, &a, given+at, count, &m));
                OK(sg_observe(gpu, &b, given+at, count, &n));
                CHECK(same(&a, &b) && !memcmp(&m, &n, sizeof m));
                CHECK(!memcmp(rt->trace, gpu->trace, (a.rounds == 2 && a.status == SG_READY ? 3 : m.ticks)*sizeof(sg_step)));
                steps += m.ticks;
            }
        }
    }
    for (unsigned n = 1; n <= sizeof x; ++n) {
        memset(y, 7, sizeof y);
        OK(sg_query(gpu, &ready, x, y, n));
        for (unsigned i = 0; i < sizeof y; ++i) CHECK(y[i] == (i < n ? answers[i] : 7));
    }
    sg_program *p = sg_program_new(SG_TICKS);
    static sg_step a[SG_TICKS], b[SG_TICKS], some[6*SG_TICKS];
    CHECK(p);
    for (unsigned i = 0; i < SG_SITES; ++i) OK(sg_grid(p, 1, 1));
    for (unsigned k = 0; k < SG_WIRES; ++k) { /* one from each word at every tick */
        unsigned t = k/6, i = k%6;
        OK(sg_drive(p, t, 64*i+1));
        OK(sg_wire(p, t, 64*i+1, t+1+i%3, 12+62*i+t%40));
    }
    sg_stats m;
    OK(sg_execute(rt, p, &(sg_plane){{0}}, a, SG_TICKS, &m));
    OK(sg_execute(gpu, p, &(sg_plane){{0}}, b, SG_TICKS, NULL));
    CHECK(m.fired == SG_WIRES && !memcmp(a, b, sizeof a));
    OK(sg_run_cpu(p, &(sg_plane){{0}}, b, false));
    CHECK(!memcmp(a, b, sizeof a));
    /* The largest request there can be. A lane's launch replaces the pulses of
     * the first two ticks; each lacks one of six. */
    static sg_step all[SG_BATCH*SG_TICKS];
    sg_plane launches[SG_BATCH], first = p->drive[0];
    for (unsigned j = 0; j < SG_BATCH; ++j) launches[j] = first, launches[j].w[j%6] = 0;
    OK(sg_cl_run(gpu, p, &(sg_plane){{0}}, launches, SG_BATCH, all));
    for (unsigned j = 0; j < SG_BATCH; ++j) {
        p->drive[0] = p->drive[1] = launches[j];
        if (j < 6) OK(sg_execute(rt, p, &(sg_plane){{0}}, some+j*SG_TICKS, SG_TICKS, NULL));
        CHECK(!memcmp(all+j*SG_TICKS, some+j%6*SG_TICKS, sizeof a));
    }
    sg_program_free(p);
    CHECK((p = sg_program_new(2)));
    OK(sg_grid(p, 2, 2));
    OK(sg_drive(p, 0, 0));
    OK(sg_drive(p, 1, 2));
    CHECK(sg_execute(gpu, p, &(sg_plane){{0}}, b, 2, NULL) == SG_COLLISION);
    sg_program_free(p);
    return steps+(1+SG_BATCH)*SG_TICKS;
}

/* Another process changes the log between two calls of this one. */
static void rival(void) {
    OK(sg_log_append(rt, &here, 0, SG_LOW_FIRST, true, r, 1, NULL, NULL, &(sg_entry){0}, NULL));
}
static void withdraw(void) { CHECK(!unlink(lg)); }
/* A state file takes the name of a new log, then the next call fails. The
 * clock is the last thing an append reads before it writes. */
static uint64_t displace(void *user) {
    (void)user;
    CHECK(!rename(state, lg));
    mode = FAIL;
    target = calls+1;
    return 0;
}
static unsigned overtaken(void) {
    sg_entry e;
    unsigned cases = 0;
    /* Another writer is first, before this one creates the log or before it
     * locks what it created. Its entry counts, and the log stays. */
    for (unsigned when = CREATING; when <= LOCKING; ++when) for (unsigned any = 0; any < 2; ++any, ++cases) {
        clear();
        moment = when;
        meanwhile = rival;
        sg_error rc = sg_log_append(rt, &here, any ? SG_LOG_HEAD : 0, SG_LOW_FIRST, true, r, 1, NULL, NULL, &e, NULL);
        CHECK(rc == (any ? SG_OK : SG_STALE) && moment == NEVER);
        CHECK(verified(SG_OK).entries == 1+any);
    }
    /* The empty log it waited for is gone, whether made here or found: a writer
     * makes a new one, a reader finds none. */
    meanwhile = withdraw;
    for (unsigned found = 0; found < 3; ++found, ++cases) {
        clear();
        if (found) {
            int fd = open(lg, O_WRONLY|O_CREAT|O_EXCL, 0600);
            CHECK(fd >= 0 && !close(fd));
        }
        moment = LOCKING;
        if (found == 2) CHECK(sg_log_load(&here, SG_LOG_HEAD, &e) == SG_IO && access(lg, F_OK));
        else {
            OK(sg_log_append(rt, &here, 0, SG_LOW_FIRST, true, r, 1, NULL, NULL, &e, NULL));
            CHECK(verified(SG_OK).entries == 1);
        }
        CHECK(moment == NEVER);
    }
    /* A witness on another volume is another file, whatever its number there. */
    clear();
    volumes = true;
    OK(sg_log_append(rt, &here, 0, SG_LOW_FIRST, true, r, 1, NULL, NULL, &e, NULL));
    CHECK(verified(SG_OK).entries == 1);
    volumes = false;
    /* A new log that never looks like the one of its name is an error, not a wait. */
    clear();
    restless = 1;
    long had = held;
    CHECK(sg_log_append(rt, &here, 0, SG_LOW_FIRST, true, r, 1, NULL, NULL, &e, NULL) == SG_IO && held == had);
    restless = 0;
    OK(sg_log_append(rt, &here, 0, SG_LOW_FIRST, true, r, 1, NULL, NULL, &e, NULL));
    /* What it takes away is the file it made, not one that has the name now. */
    clear();
    restore(state, &saved_state);
    CHECK(sg_log_append(rt, &here, 0, SG_LOW_FIRST, true, r, 1, displace, NULL, &e, NULL) == SG_IO);
    CHECK(calls >= target);
    target = 0;
    contents now;
    keep(lg, &now);
    CHECK(now.size == saved_state.size && !memcmp(now.data, saved_state.data, now.size));
    return cases+2;
}

/* Files that are not what the library made, where it expects its own. */
static unsigned strangers(void) {
    clear();
    sg_session s;
    sg_log_info info;
    char lock[1200];
    snprintf(lock, sizeof lock, "%s.lock", state);
    CHECK(!mkdir(state, 0700) && sg_load(state, &s) == SG_IO);
    CHECK(sg_update(rt, state, SG_LOG_HEAD, SG_LOW_FIRST, r, 1, &s, NULL) == SG_IO && !rmdir(state) && !unlink(lock));
    CHECK(!mkfifo(lock, 0600) && sg_update(rt, state, SG_LOG_HEAD, SG_LOW_FIRST, r, 1, &s, NULL) == SG_IO);
    CHECK(access(state, F_OK) && !unlink(lock));
    CHECK(!mkdir(lg, 0700) && sg_log_verify(NULL, &here, NULL, NULL, NULL, &info) == SG_IO && !rmdir(lg));
    /* Permissions pass to the new file only if its owner and group are the same. */
    for (foreign = 1; foreign <= 2; ++foreign) {
        one_round();
        OK(add_round());
        CHECK(permissions(state) == 0600);
    }
    foreign = 0;
    /* A link in the place of the temporary file is not followed, a directory not removed. */
    char target_[1200];
    snprintf(target_, sizeof target_, "%s/target", dir);
    one_round();
    CHECK(!symlink("target", unsaved));
    extended(add_round());
    CHECK(access(target_, F_OK));
    one_round();
    CHECK(!mkdir(unsaved, 0700) && add_round() == SG_IO && !rmdir(unsaved));
    OK(sg_load(state, &s));
    CHECK(same(&s, &one));
    return 8;
}

/* Edges of the command line, and each of its calls into the library failing in turn. */
static unsigned commands(void) {
    unsigned cases = 0;
    log_of(2);
    char w[1200], wide[4300], *witness_last[] = {w, "OTHER=1", NULL}, *empty[] = {"SG_WITNESS=", NULL};
    snprintf(w, sizeof w, "SG_WITNESS=%s", apart);
    memset(wide, 'a', sizeof wide-1);
    wide[sizeof wide-1] = 0;
    memcpy(wide, "SG_WITNESS=/", 12);
    char *too_wide[] = {wide, NULL};
    CHECK(!run(0, (char *[]){NULL}, plain)); /* no name: the demo */
    CHECK(!command(empty, "sg", "verify", lg, (char *)NULL));
    CHECK(command(witness_last, "sg", "verify", "log", (char *)NULL) == 1); /* apart/log.head */
    CHECK(command(too_wide, "sg", "verify", lg, (char *)NULL) == 2);
    CHECK(command(plain, "sg", "unknown", lg, (char *)NULL) == 2);
    CHECK(command(plain, "sg", "ask", state, "1", (char *)NULL) == 1); /* none there */
    char anchor[65];
    for (unsigned k = 0; k < 2; ++k) {
        memset(anchor, '0', 64);
        anchor[64] = 0;
        anchor[63] = k ? 'g' : '!';
        CHECK(command(plain, "sg", "verify", lg, anchor, (char *)NULL) == 2);
    }
    static char *many[3+257+1] = {"sg", "ask"};
    many[2] = lg;
    for (unsigned i = 3; i < 3+257; ++i) many[i] = "1";
    CHECK(run(3+257, many, plain) == 2); /* 257 questions, then the most it takes */
    CHECK(!command(plain, "sg", "observe", state, "000000000111", "000000000111", (char *)NULL));
    many[2] = state;
    many[3+256] = NULL;
    CHECK(run(3+256, many, plain) == 0 && !unlink(state));
    cases += 10;
    /* Without a time, an entry records none. */
    int (*clock)(clockid_t, struct timespec *) = sg_os.clock_gettime;
    sg_os.clock_gettime = zero_clock;
    CHECK(!command(plain, "sg", "record", lg, "000000000111", (char *)NULL));
    /* Neither does a clock that fails, whatever it leaves, or is set before 1970. */
    static const struct { long s, ns; uint64_t time; } times[] = {{7, 999, 0}, {-1, 5, 0}, {0, 5, 0}, {1, 5, 1000000005}};
    sg_os.clock_gettime = told_clock;
    for (unsigned k = 0; k < 4; ++k) {
        told = (struct timespec){.tv_sec = times[k].s, .tv_nsec = times[k].ns};
        CHECK(wall_clock(NULL) == times[k].time);
    }
    sg_os.clock_gettime = clock;
    sg_entry e;
    OK(sg_log_load(&here, SG_LOG_HEAD, &e));
    CHECK(e.time_ns == 0 && e.seq == 2);
    /* A witness directory applies to every log named after it. */
    CHECK(!command(witness_last, "sg", "record", state, "111111000111", (char *)NULL));
    snprintf(w, sizeof w, "%s/state.head", apart);
    CHECK(!access(w, F_OK));
    clear();
    OK(sg_update(rt, state, SG_LOG_HEAD, SG_LOW_FIRST, r, 3, &(sg_session){0}, NULL));
    CHECK(!command(plain, "sg", "--backend", "opencl", "status", state, (char *)NULL));
    cases += 3;
    /* Each call from the command line into the library fails in turn. */
    unsigned demo = 0, ask = 0;
    for (inner_at = 1; ; ++inner_at, ++demo) {
        inner = 0;
        int code = command(plain, "sg", (char *)NULL);
        if (inner < inner_at) { CHECK(!code); break; }
        CHECK(code == 1);
    }
    for (inner_at = 1; ; ++inner_at, ++ask) {
        inner = 0;
        int code = command(plain, "sg", "ask", state, "1", "2", (char *)NULL);
        if (inner < inner_at) { CHECK(!code); break; }
        CHECK(code == 1);
    }
    inner_at = 0;
    CHECK(demo == 20 && ask == 1); /* the calls written in main.c */
    return cases+demo+ask;
}

/* A program without standard input gets 0 for a file it opens. Each file of
 * each operation in turn, which must use it like any other and close it. */
static unsigned zeros(const operation *all, size_t n) {
    unsigned cases = 0;
    close(0);
    CHECK(!open("/dev/null", O_RDONLY));
    struck = false;
    for (size_t i = 0; i < 2*n; ++i) for (unsigned at = 1; ; ++at, ++cases) {
        const operation *o = all+i/2;
        stale = i%2 ? ENOENT : EEXIST;
        here.witness = NULL;
        if (o->setup) o->setup();
        long h = held;
        returned = 0;
        zeroth = at;
        sg_error rc = o->act();
        bool reached = !zeroth;
        zeroth = 0;
        OK(rc);
        CHECK(held == h && returned == reached);
        o->judge(rc);
        if (!reached) break;
    }
    /* A refused first append removes its log, whichever open got descriptor 0. */
    clear();
    for (unsigned at = 1; ; ++at, ++cases) {
        sg_entry e;
        returned = 0;
        zeroth = at;
        CHECK(sg_log_append(rt, &here, 5, SG_LOW_FIRST, false, r, 1, NULL, NULL, &e, NULL) == SG_STALE);
        bool reached = !zeroth;
        zeroth = 0;
        CHECK(access(lg, F_OK) && returned == reached);
        if (!reached) break;
    }
    /* A witness that names another head counts, too, although a hash is given. */
    sg_log_info info;
    here.witness = NULL;
    log_of(2);
    CHECK(!truncate(lg, SG_LOG_ENTRY));
    zeroth = 2;
    CHECK(sg_log_verify(NULL, &here, &entries[0].hash, NULL, NULL, &info) == SG_WITNESS && !zeroth);
    return cases+1;
}

int main(int argc, char **argv) {
    CHECK(argc == 2);
    const char *how = getenv("SG_FAIL_PEER");
    if (!strcmp(argv[1], "network")) {
        CHECK(how);
        return misbehave(how);
    }
    snprintf(peer, sizeof peer, "%s", argv[1]);
    snprintf(self, sizeof self, "%s", argv[0]);
    CHECK(snprintf(dir, sizeof dir, "%s.fail.XXXXXX", argv[0]) < (int)sizeof dir && mkdtemp(dir));
    snprintf(state, sizeof state, "%s/state", dir);
    snprintf(unsaved, sizeof unsaved, "%s.tmp.sg", state);
    snprintf(lg, sizeof lg, "%s/log", dir);
    snprintf(apart, sizeof apart, "%s/apart", dir);
    snprintf(longer, sizeof longer, "%s.long", dir);
    CHECK(!mkdir(apart, 0700));
    OK(sg_open(&rt, HOST));
    OK(sg_open(&device, SG_AIE_DEVICE));
    OK(sg_attach_aie(device, sg_devonn_submit, &client));
    sg_start(&one, SG_LOW_FIRST);
    OK(sg_observe(rt, &one, r, 1, NULL));
    two = one;
    OK(sg_observe(rt, &two, r+1, 1, NULL));
    ready = two;
    OK(sg_observe(rt, &ready, r+2, 1, NULL));
    for (unsigned i = 0; i < sizeof x; ++i) x[i] = (uint8_t)(i*37+i/64); /* no batch asks what another did */
    OK(sg_query(rt, &ready, x, answers, sizeof x));
    sg_session s;
    OK(sg_update(rt, state, SG_LOG_HEAD, SG_LOW_FIRST, r, 1, &s, NULL));
    keep(state, &saved_state);
    for (unsigned i = 0; i < 2; ++i)
        OK(sg_log_append(rt, &here, SG_LOG_HEAD, SG_LOW_FIRST, false, r+i, 1, NULL, NULL, entries+i, NULL));
    keep(lg, &saved_log);
    char w[1200];
    snprintf(w, sizeof w, "%s.head", lg);
    keep(w, &saved_witness);
    OK(sg_log_replay(rt, &here, 1, expected, SG_TICKS, &replayed));
    CHECK((small = sg_program_new(2)));
    OK(sg_grid(small, 1, 2));
    OK(sg_drive(small, 0, 0));
    OK(sg_execute(rt, small, &(sg_plane){{0}}, two_ticks, 2, NULL));
    install();
    OK(sg_open(&gpu, SG_OPENCL));
    for (unsigned i = 0; i < LONG; ++i) /* flushes are not passed on here */
        OK(sg_log_append(rt, &far, SG_LOG_HEAD, SG_LOW_FIRST, true, r, 1, NULL, NULL, &(sg_entry){0}, NULL));

    static const operation operations[] = {
        {"runtime", NULL, open_model, memory_only},
        {"program", NULL, new_program, memory_only},
        {"new state file", no_state, add_round, created},
        {"state update", one_round, add_round, extended},
        {"state update after a killed one", unsaved_round, add_round, extended},
        {"new state file after a killed one", unsaved_first, add_round, begun},
        {"state read", one_round, load_state, read_only},
        {"new log", no_log, append, appended},
        {"append", two_entries, append, appended},
        {"append, witness apart", two_apart, append, appended},
        {"append after an unfinished one", unfinished_append, append, appended},
        {"newest entry", two_entries, load_head, read_only},
        {"oldest entry", two_entries, load_first, read_only},
        {"verify", two_entries, verify_all, read_only},
        {"verify a long log", NULL, verify_long, read_only},
        {"replay", two_entries, replay_one, read_only},
        {"adopt", unwitnessed, adopt_log, adopted},
        {"adopt, witnessed", two_entries, adopt_log, adopted},
        {"AIE exchange", fresh_budget, exchange, exchanged},
        {"GPU start", NULL, open_gpu, gpu_opened},
        {"GPU run", NULL, run_gpu, ran},
        {"GPU questions", NULL, ask_gpu, answered},
        {"record command", two_entries, record_cli, recorded},
    };
    unsigned most = 0;
    for (unsigned i = 0; i < sizeof operations/sizeof *operations; ++i) {
        here.witness = NULL;
        unsigned n = sweep(operations+i);
        if (n > most) most = n;
    }
    here.witness = NULL;
    printf("system: %u runs of %zu operations, each of up to %u calls failing, interrupted or short "
           "in turn\n", runs, sizeof operations/sizeof *operations, most);
    printf("descriptors: %u files opened as 0, with either errno left behind, each used and closed\n",
           zeros(operations, sizeof operations/sizeof *operations));
    here.witness = NULL;
    /* A flush that fails after the final record leaves the entry; a repeat at its position is refused. */
    CHECK(landings > 0);
    CHECK(empties == 5); /* only where the new log could not be locked, or examined before or after */
    printf("appends: %u failed after naming their entry, which stayed, and refused a repeat\n", landings);
    printf("GPU kernel: %" PRIu64 " complete steps as C, equal to scalar, with every batch size and %u links\n",
           kernel_steps(), SG_WIRES);
    unsigned d = devices(), g = drivers();
    alarm(60);
    unsigned o = overtaken();
    alarm(0);
    unsigned f = strangers(), c = commands();
    printf("refusals: %u device clients, %u GPU drivers, %u logs changed by others, %u strange files, "
           "%u command lines\n", d, g, o, f, c);

    sg_close(gpu);
    sg_close(device);
    sg_close(rt);
    sg_program_free(small);
    sg_os = real;
    sg_client = real_client;
    clear();
    char w2[1200];
    snprintf(w2, sizeof w2, "%s.head", longer);
    CHECK(!unlink(longer) && !unlink(w2) && !rmdir(apart) && !rmdir(dir));
    return 0;
}
