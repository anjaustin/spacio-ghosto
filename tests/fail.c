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
static unsigned calls, target, mode, runs;
static long held, mapped, objects;
static bool doomed, swapped;

static bool hit(void) { return ++calls == target; }
static bool fails(void) { return hit() && mode != SHORT; }
static int refuse(void) {
    errno = mode == INTERRUPT ? EINTR : EIO;
    return -1;
}

static int w_open(const char *path, int flags, ...) {
    va_list args;
    va_start(args, flags);
    int permissions = flags & O_CREAT ? va_arg(args, int) : 0;
    va_end(args);
    if (fails()) return refuse();
    int fd = real.open(path, flags, permissions);
    held += fd >= 0;
    return fd;
}
static int w_close(int fd) {
    bool failed = fails();
    int rc = real.close(fd);
    held -= !rc;
    return failed ? refuse() : rc;
}
#define TRANSFER(call) do { \
    if (hit()) { \
        if (mode != SHORT) return refuse(); \
        n /= 2; \
    } \
    return call; \
} while (0)
static ssize_t w_read(int fd, void *p, size_t n) { TRANSFER(real.read(fd, p, n)); }
static ssize_t w_pread(int fd, void *p, size_t n, off_t at) { TRANSFER(real.pread(fd, p, n, at)); }
static ssize_t w_pwrite(int fd, const void *p, size_t n, off_t at) {
    TRANSFER(real.pwrite(fd, p, n, at));
}
static ssize_t w_send(int fd, const void *p, size_t n, int flags) {
    TRANSFER(real.send(fd, p, n, flags));
}
/* Standard output and error reach nobody here. */
static ssize_t w_write(int fd, const void *p, size_t n) {
    TRANSFER(fd <= 2 ? (ssize_t)n : real.write(fd, p, n));
}
static int w_fstat(int fd, struct stat *s) { return fails() ? refuse() : real.fstat(fd, s); }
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
static int w_flock(int fd, int how) { return fails() ? refuse() : real.flock(fd, how); }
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
    int rc = real.socketpair(domain, type, protocol, fd);
    held += rc ? 0 : 2;
    if (!rc && swapped) {
        int first = fd[0];
        fd[0] = fd[1];
        fd[1] = first;
    }
    return rc;
}
/* These report an error number instead of setting errno. */
static int w_spawn_init(posix_spawn_file_actions_t *a) { return fails() ? EIO : real.spawn_init(a); }
static int w_spawn_dup2(posix_spawn_file_actions_t *a, int from, int to) {
    return fails() ? EIO : real.spawn_dup2(a, from, to);
}
static int w_spawn_destroy(posix_spawn_file_actions_t *a) {
    bool failed = fails();
    int rc = real.spawn_destroy(a);
    return failed ? EIO : rc;
}
static int w_spawn(pid_t *pid, const char *path, const posix_spawn_file_actions_t *a,
                   const posix_spawnattr_t *attributes, char *const *argv, char *const *envp) {
    return fails() ? EIO : real.spawn(pid, path, a, attributes, argv, envp);
}
/* A failed wait still collects the child, or it would linger. */
static pid_t w_waitpid(pid_t pid, int *status, int options) {
    if (!fails()) return real.waitpid(pid, status, options);
    if (mode == FAIL) real.waitpid(pid, status, options);
    return refuse();
}

/* An OpenCL driver that computes each lane on the processor. */
typedef uint32_t U;
typedef uint64_t L;
typedef void *Obj;
typedef struct { size_t size; uint8_t *data; } buffer;
static char handle;
static U platforms = 1, little = 1;
static bool no_device, backwards, lie;
static const sg_program *running; /* what the next kernel computes */
static buffer *bound[3];
static sg_program lane;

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
static void *gpu_open(const char *name, int how) {
    (void)name; (void)how;
    if (fails()) return NULL;
    ++objects;
    return &handle;
}
static int gpu_close(void *library) { return gone(library); }
static int platform_ids(U room, Obj *found, U *n) {
    if (fails()) return -1;
    for (U i = 0; i < room && i < platforms; ++i) found[i] = &handle;
    *n = platforms;
    return 0;
}
static int device_ids(Obj platform, L type, U room, Obj *found, U *n) {
    (void)platform; (void)room; (void)n;
    if (fails() || no_device || type != 4) return -1;
    *found = &handle;
    return 0;
}
static int device_info(Obj device, U what, size_t size, void *value, size_t *n) {
    (void)device; (void)n;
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
    (void)properties; (void)n; (void)devices; (void)notify; (void)user;
    return made(err);
}
static Obj queue(Obj c, Obj device, L properties, int *err) {
    (void)c; (void)device; (void)properties;
    return made(err);
}
static Obj source(Obj c, U n, const char **text, const size_t *lengths, int *err) {
    (void)c; (void)n; (void)text; (void)lengths;
    return made(err);
}
static int build(Obj p, U n, const Obj *devices, const char *options, void (*done)(Obj, void *),
                 void *user) {
    (void)p; (void)n; (void)devices; (void)options; (void)done; (void)user;
    return fails() ? -1 : 0;
}
static int build_info(Obj p, Obj device, U what, size_t size, void *value, size_t *n) {
    (void)p; (void)device; (void)what; (void)n;
    snprintf(value, size, "simulated build log");
    return 0;
}
static Obj kernel(Obj p, const char *name, int *err) {
    (void)p;
    CHECK(!strcmp(name, "route"));
    return made(err);
}
static Obj create_buffer(Obj c, L flags, size_t size, void *host, int *err) {
    (void)c; (void)flags;
    if (fails()) {
        *err = -1;
        return NULL;
    }
    buffer *b = malloc(sizeof *b);
    CHECK(b && (b->data = calloc(1, size)));
    b->size = size;
    if (host) memcpy(b->data, host, size);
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
    (void)q; (void)k; (void)dimensions; (void)offset; (void)local; (void)waits; (void)wait;
    if (fails()) return -1;
    const U *in = (const U *)bound[0]->data;
    sg_plane initial;
    memcpy(&initial, in+62, sizeof initial);
    lane = *running;
    for (size_t j = 0; j < *global; ++j) {
        if (in[1]) {
            memcpy(lane.drive, in+in[1]+12*j, sizeof(sg_plane));
            lane.drive[1] = lane.drive[0];
        }
        sg_step *trace = (sg_step *)bound[1]->data+j*lane.ticks;
        ((U *)bound[2]->data)[j] = sg_run_cpu(&lane, &initial, trace, false) != SG_OK;
    }
    if (lie) ((sg_step *)bound[1]->data)->bits.w[0] ^= 1;
    *event = &handle;
    ++objects;
    return 0;
}
static int read_buffer(Obj q, Obj from, U blocking, size_t offset, size_t size, void *to,
                       U waits, const Obj *wait, Obj *event) {
    (void)q; (void)blocking; (void)waits; (void)wait; (void)event;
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
    sg_os = (sg_system){
        w_open, w_close, w_read, w_write, w_pread, w_pwrite, w_fstat, w_fsync, w_fcntl, w_flock,
        w_ftruncate, w_rename, w_unlink, w_mmap, w_munmap, w_mprotect, w_clock, w_socketpair,
        w_send, w_spawn_init, w_spawn_dup2, w_spawn_destroy, w_spawn, w_waitpid, gpu_open,
        gpu_symbol, gpu_close,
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
            target = at;
            sg_error rc = o->act();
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
    before = 1;
}
static sg_error add_round(void) {
    sg_session s;
    sg_error rc = sg_update(rt, state, SG_LOG_HEAD, SG_LOW_FIRST, r+before, 1, &s, NULL);
    CHECK(rc || s.rounds == before+1);
    return rc;
}
static void created(sg_error rc) {
    sg_session s;
    sg_error loaded = sg_load(state, &s);
    if (rc) CHECK(rc == SG_IO && loaded == SG_IO && access(state, F_OK));
    else CHECK(!loaded && same(&s, &one));
}
static void extended(sg_error rc) {
    sg_session s;
    OK(sg_load(state, &s));
    CHECK(same(&s, rc ? &one : &two));
    CHECK(!rc || rc == SG_IO);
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
static void appended(sg_error rc) {
    CHECK(!rc || rc == SG_IO);
    sg_log_info info;
    sg_error now = sg_log_verify(NULL, &here, NULL, NULL, NULL, &info);
    uint64_t n = !now ? info.entries : 0;
    if (!rc) CHECK(!now && info.witnessed && n >= 1 && !memcmp(&info.head, &entries[n-1].hash, 32));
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
    if (rc) CHECK(rc == SG_IO || rc == SG_DEVICE_ERROR || rc == SG_NOMEM);
    else CHECK(!memcmp(trace, two_ticks, sizeof two_ticks));
}

static sg_error open_gpu(void) {
    sg_runtime *g;
    sg_error rc = sg_open(&g, SG_OPENCL);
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
    running = small;
    return sg_execute(gpu, small, &(sg_plane){{0}}, trace, 2, NULL);
}
static void ran(sg_error rc) {
    if (rc) CHECK(rc == SG_DEVICE_ERROR);
    else CHECK(!memcmp(trace, two_ticks, sizeof two_ticks));
}
static sg_error ask_gpu(void) {
    running = &gpu->program;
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
    while (read(0, input, sizeof input) > 0) {}
    size_t n = !strcmp(how, "short") ? BODY+1 : !strcmp(how, "long") ? sizeof reply : BODY+3;
    if (!strcmp(how, "nul")) memcpy(reply, "a\0\n", 3);
    for (size_t at = 0; at < n; ) {
        ssize_t sent = write(1, reply+at, n-at);
        if (sent <= 0) break;
        at += (size_t)sent;
    }
    return 0;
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

/* The device client hangs up, answers wrongly, or would share a standard stream. */
static unsigned devices(void) {
    unsigned cases = 0;
    static const char *const wrong[] = {"short", "long", "nul"};
    for (unsigned i = 0; i < 3; ++i, ++cases) {
        CHECK(!setenv("SG_FAIL_PEER", wrong[i], 1));
        client = (sg_devonn){self, 1};
        CHECK(sg_execute(device, small, &(sg_plane){{0}}, trace, 2, NULL) == SG_DEVICE_ERROR);
    }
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
    running = small;
    backwards = true;
    CHECK(sg_execute(gpu, small, &(sg_plane){{0}}, trace, 2, NULL) == SG_DEVICE_ERROR);
    backwards = false;
    running = &gpu->program;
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
    return 11;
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
    return 4;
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
    CHECK(run(3+257, many, plain) == 2); /* 257 questions */
    cases += 10;
    /* Without a time, an entry records none. */
    int (*clock)(clockid_t, struct timespec *) = sg_os.clock_gettime;
    sg_os.clock_gettime = zero_clock;
    CHECK(!command(plain, "sg", "record", lg, "000000000111", (char *)NULL));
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
    for (unsigned i = 0; i < sizeof x; ++i) x[i] = (uint8_t)(i*37);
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
    /* A flush that fails after the final record leaves the entry; a repeat at its position is refused. */
    CHECK(landings > 0);
    printf("appends: %u failed after naming their entry, which stayed, and refused a repeat\n", landings);
    unsigned d = devices(), g = drivers(), f = strangers(), c = commands();
    printf("refusals: %u device clients, %u GPU drivers, %u strange files, %u command lines\n", d, g, f, c);

    sg_close(gpu);
    sg_close(device);
    sg_close(rt);
    sg_program_free(small);
    sg_os = real;
    clear();
    char w2[1200];
    snprintf(w2, sizeof w2, "%s.head", longer);
    CHECK(!unlink(longer) && !unlink(w2) && !rmdir(apart) && !rmdir(dir));
    return 0;
}
