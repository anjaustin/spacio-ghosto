#define _POSIX_C_SOURCE 200809L /* clockid_t in system.h */
#include "internal.h"

#ifdef SG_STANDALONE
/* A GPU driver needs the C library it was linked with, which is not here. */
sg_error sg_cl_open(sg_runtime *rt) { (void)rt; return SG_UNAVAILABLE; }
void sg_cl_close(sg_cl *c) { (void)c; }
sg_error sg_cl_profile(const sg_runtime *rt, uint64_t *dispatches, uint64_t *ns) {
    (void)rt; (void)dispatches; (void)ns;
    return SG_INVALID;
}
sg_error sg_cl_run(sg_runtime *rt, const sg_program *p, const sg_plane *initial,
                   const sg_plane *launches, unsigned lanes, sg_step *trace) {
    (void)rt; (void)p; (void)initial; (void)launches; (void)lanes; (void)trace;
    return SG_UNAVAILABLE;
}
#else
#include "system.h"
#include <dlfcn.h>

#define SG_KERNEL(...) #__VA_ARGS__
static const char kernel[] =
#include "route.cl.h"
;

/* Resolve the small OpenCL 1.2 surface at runtime, including on Android
 * where the NDK supplies neither vendor headers nor an OpenCL stub. */
typedef uint32_t U;
typedef uint64_t L;
typedef void *Obj;
typedef void (*notify)(const char *, const void *, size_t, void *);
typedef void (*done)(Obj, void *);
#define FUNCTIONS(F) \
    F(int, GetPlatformIDs, U, Obj *, U *) \
    F(int, GetDeviceIDs, Obj, L, U, Obj *, U *) \
    F(int, GetDeviceInfo, Obj, U, size_t, void *, size_t *) \
    F(Obj, CreateContext, const intptr_t *, U, const Obj *, notify, void *, int *) \
    F(Obj, CreateCommandQueue, Obj, Obj, L, int *) \
    F(Obj, CreateProgramWithSource, Obj, U, const char **, const size_t *, int *) \
    F(int, BuildProgram, Obj, U, const Obj *, const char *, done, void *) \
    F(int, GetProgramBuildInfo, Obj, Obj, U, size_t, void *, size_t *) \
    F(Obj, CreateKernel, Obj, const char *, int *) \
    F(Obj, CreateBuffer, Obj, L, size_t, void *, int *) \
    F(int, SetKernelArg, Obj, U, size_t, const void *) \
    F(int, EnqueueNDRangeKernel, Obj, Obj, U, const size_t *, const size_t *, const size_t *, \
       U, const Obj *, Obj *) \
    F(int, EnqueueReadBuffer, Obj, Obj, U, size_t, size_t, void *, U, const Obj *, Obj *) \
    F(int, GetEventProfilingInfo, Obj, U, size_t, void *, size_t *) \
    F(int, ReleaseEvent, Obj) \
    F(int, ReleaseMemObject, Obj) \
    F(int, ReleaseKernel, Obj) \
    F(int, ReleaseProgram, Obj) \
    F(int, ReleaseCommandQueue, Obj) \
    F(int, ReleaseContext, Obj)

struct sg_cl {
    Obj lib, context, queue, program, route;
    uint64_t ns, dispatches;
#define DECL(ret, name, ...) ret (*name)(__VA_ARGS__);
    FUNCTIONS(DECL)
#undef DECL
    U in[74+13*SG_TICKS+SG_WIRES+12*SG_BATCH]; /* the largest possible request */
};

void sg_cl_close(sg_cl *c) {
    if (!c) return;
    if (c->route) c->ReleaseKernel(c->route);
    if (c->program) c->ReleaseProgram(c->program);
    if (c->queue) c->ReleaseCommandQueue(c->queue);
    if (c->context) c->ReleaseContext(c->context);
    if (c->lib) sg_os.dlclose(c->lib);
    sg_unmap(c, sizeof *c);
}

sg_error sg_cl_profile(const sg_runtime *rt, uint64_t *dispatches, uint64_t *ns) {
    if (!rt || !rt->cl || !dispatches || !ns) return SG_INVALID;
    *dispatches = rt->cl->dispatches;
    *ns = rt->cl->ns;
    return SG_OK;
}

sg_error sg_cl_open(sg_runtime *rt) {
#if __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
    return SG_UNAVAILABLE; /* the kernel reads its buffers as little-endian words */
#endif
    sg_cl *c = rt->cl = sg_map(sizeof *c);
    if (!c) return SG_NOMEM;
#ifdef __APPLE__
    c->lib = sg_os.dlopen("/System/Library/Frameworks/OpenCL.framework/OpenCL", RTLD_NOW);
#else
    c->lib = sg_os.dlopen("libOpenCL.so.1", RTLD_NOW);
    if (!c->lib) c->lib = sg_os.dlopen("libOpenCL.so", RTLD_NOW);
#ifdef __ANDROID__
    if (!c->lib) c->lib = sg_os.dlopen("/vendor/lib64/libOpenCL.so", RTLD_NOW);
#endif
#endif
    if (!c->lib) return SG_UNAVAILABLE;
#define LOAD(ret, name, ...) c->name = (ret (*)(__VA_ARGS__))sg_os.dlsym(c->lib, "cl" #name); \
                             if (!c->name) return SG_UNAVAILABLE;
    FUNCTIONS(LOAD)
#undef LOAD
    Obj platforms[16], dev = NULL;
    U n = 0, little = 0;
    if (c->GetPlatformIDs(16, platforms, &n)) return SG_UNAVAILABLE;
    for (U i = 0; i < n && i < 16; ++i) {
        if (!c->GetDeviceIDs(platforms[i], 4, 1, &dev, NULL)) break; /* GPU only */
        dev = NULL;
    }
    if (!dev || c->GetDeviceInfo(dev, 0x1026, sizeof little, &little, NULL) || !little)
        return SG_UNAVAILABLE;
    if (c->GetDeviceInfo(dev, 0x102b, sizeof rt->device, rt->device, NULL)) return SG_DEVICE_ERROR;
    int err;
    c->context = c->CreateContext(NULL, 1, &dev, NULL, NULL, &err);
    if (err) return SG_DEVICE_ERROR;
    c->queue = c->CreateCommandQueue(c->context, dev, 2, &err); /* profiling enabled */
    if (err) return SG_DEVICE_ERROR;
    const char *src = kernel;
    c->program = c->CreateProgramWithSource(c->context, 1, &src, NULL, &err);
    if (err) return SG_DEVICE_ERROR;
    if (c->BuildProgram(c->program, 1, &dev, "-cl-std=CL1.2", NULL, NULL)) {
        char log[8192] = {0};
        c->GetProgramBuildInfo(c->program, dev, 0x1183, sizeof(log)-1, log, NULL);
        sg_warn("OpenCL build: %s\n", log);
        return SG_DEVICE_ERROR;
    }
    c->route = c->CreateKernel(c->program, "route", &err);
    return err ? SG_DEVICE_ERROR : SG_OK;
}

typedef char trace_layout[sizeof(sg_step) == 36*sizeof(U) ? 1 : -1];
static void plane(U *dest, const sg_plane *v) { memcpy(dest, v, sizeof *v); }

/* Check returned drives, including delayed arrivals, and each local edge.
 * sg_audit subsequently checks flips, protection, and drain. */
static sg_error check_readback(const sg_program *p, const sg_plane *initial,
                               const sg_plane *launch, const sg_step *tr) {
    const sg_plane *old = initial;
    sg_plane pending = {{0}};
    for (unsigned t = 0; t < p->ticks; ++t) {
        sg_plane a = launch && t < 2 ? *launch : p->drive[t];
        for (unsigned j = p->incoming[t]; j; j = p->links[j].next) {
            const sg_link *l = p->links+j;
            if (has(&tr[l->tick].active, l->src)) put(&a, l->dest);
        }
        for (unsigned k = 0; k < SG_WORDS; ++k) {
            if (a.w[k] & pending.w[k]) return SG_COLLISION;
            a.w[k] |= pending.w[k];
        }
        if (memcmp(&a, &tr[t].active, sizeof a)) return SG_MISMATCH;
        pending = (sg_plane){{0}};
        for (unsigned k = 0; k < SG_WORDS; ++k) {
            for (L x = a.w[k]; x; x &= x-1) {
                unsigned site = k*64+__builtin_ctzll(x);
                unsigned dest = p->neighbor[site][has(old, site)];
                if (dest != SG_SITES) put(&pending, dest);
            }
        }
        if (memcmp(&pending, &tr[t].pending, sizeof pending)) return SG_MISMATCH;
        old = &tr[t].bits;
    }
    return SG_OK;
}

sg_error sg_cl_run(sg_runtime *rt, const sg_program *p, const sg_plane *initial,
                   const sg_plane *launches, unsigned lanes, sg_step *trace) {
    if (!lanes || lanes > SG_BATCH || (lanes > 1 && !launches)) return SG_INVALID;
    sg_cl *c = rt->cl;
    size_t words = 74 + 13*p->ticks + p->wires + (launches ? lanes*12 : 0);
    U *in = c->in;
    in[0] = p->ticks;
    in[1] = 0;
    plane(in+2, &p->east);
    for (unsigned j = 0; j < 4; ++j) plane(in+14+12*j, &p->north[j]);
    plane(in+62, initial);
    U at = 74;
    for (unsigned t = 0; t < p->ticks; ++t) {
        plane(in+at, &p->drive[t]);
        U slot = at+12;
        at += 13;
        for (unsigned i = p->incoming[t]; i; i = p->links[i].next) {
            const sg_link *l = &p->links[i];
            in[at++] = ((U)l->tick << 18) | (l->src << 9) | l->dest;
        }
        in[slot] = at-slot-1;
    }
    if (launches) {
        in[1] = at;
        memcpy(in+at, launches, sizeof(*launches)*lanes);
    }
    size_t n = lanes, bytes = n*p->ticks*sizeof(*trace);
    Obj buffers[3] = {0}, event = NULL;
    U failures[SG_BATCH];
    sg_error result = SG_DEVICE_ERROR;
    int err;
    buffers[0] = c->CreateBuffer(c->context, 4|32, words*sizeof(U), in, &err);
    if (err) goto cleanup;
    buffers[1] = c->CreateBuffer(c->context, 1, bytes, NULL, &err);
    if (err) goto cleanup;
    buffers[2] = c->CreateBuffer(c->context, 2, n*sizeof(U), NULL, &err);
    if (err) goto cleanup;
    for (U k = 0; k < 3; ++k)
        if (c->SetKernelArg(c->route, k, sizeof(Obj), buffers+k)) goto cleanup;
    L start, end;
    if (c->EnqueueNDRangeKernel(c->queue, c->route, 1, NULL, &n, NULL, 0, NULL, &event) ||
        c->EnqueueReadBuffer(c->queue, buffers[1], 1, 0, bytes, trace, 0, NULL, NULL) ||
        c->EnqueueReadBuffer(c->queue, buffers[2], 1, 0, n*sizeof(U), failures, 0, NULL, NULL) ||
        c->GetEventProfilingInfo(event, 0x1282, sizeof start, &start, NULL) ||
        c->GetEventProfilingInfo(event, 0x1283, sizeof end, &end, NULL) || end < start)
        goto cleanup;
    c->ns += end-start;
    ++c->dispatches;
    result = SG_OK;
    for (unsigned j = 0; j < lanes && !result; ++j)
        result = failures[j] ? SG_COLLISION : check_readback(p, initial,
                 launches ? launches+j : NULL, trace+j*p->ticks);
cleanup:
    if (event) c->ReleaseEvent(event);
    for (unsigned k = 0; k < 3; ++k)
        if (buffers[k]) c->ReleaseMemObject(buffers[k]);
    return result;
}
#endif
