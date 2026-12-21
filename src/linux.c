/* Linux without a C library: the entry point and the kernel calls the rest
 * of the program makes, under their usual names. System headers supply the
 * types and call numbers. Nothing is linked. */
#define _DEFAULT_SOURCE
#ifndef __linux__
#error "Only Linux runs a program that links no system library."
#endif
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

int main(int argc, char **argv, char **envp);

static long call(long n, long a, long b, long c, long d, long e, long f) {
#if defined(__aarch64__)
    register long x8 __asm__("x8") = n, x0 __asm__("x0") = a, x1 __asm__("x1") = b;
    register long x2 __asm__("x2") = c, x3 __asm__("x3") = d, x4 __asm__("x4") = e;
    register long x5 __asm__("x5") = f;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5)
                     : "memory", "cc");
    return x0;
#elif defined(__x86_64__)
    register long r10 __asm__("r10") = d, r8 __asm__("r8") = e, r9 __asm__("r9") = f;
    __asm__ volatile("syscall" : "+a"(n) : "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9)
                     : "rcx", "r11", "memory", "cc");
    return n;
#else
#error "Add the call sequence of this processor."
#endif
}

static int failure;
int *__errno_location(void) { return &failure; }
static long result(long r) {
    if (r >= 0 || r < -4095) return r;
    failure = (int)-r;
    return -1;
}
#define CALL(n, a, b, c, d, e, f) \
    result(call(n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e), (long)(f)))

int open(const char *path, int flags, ...) {
    va_list args;
    va_start(args, flags);
    int mode = flags & O_CREAT ? va_arg(args, int) : 0;
    va_end(args);
    return (int)CALL(SYS_openat, AT_FDCWD, path, flags, mode, 0, 0);
}
int close(int fd) { return (int)CALL(SYS_close, fd, 0, 0, 0, 0, 0); }
ssize_t read(int fd, void *p, size_t n) { return CALL(SYS_read, fd, p, n, 0, 0, 0); }
ssize_t write(int fd, const void *p, size_t n) { return CALL(SYS_write, fd, p, n, 0, 0, 0); }
ssize_t pread(int fd, void *p, size_t n, off_t at) {
    return CALL(SYS_pread64, fd, p, n, at, 0, 0);
}
ssize_t pwrite(int fd, const void *p, size_t n, off_t at) {
    return CALL(SYS_pwrite64, fd, p, n, at, 0, 0);
}
int fstat(int fd, struct stat *s) { return (int)CALL(SYS_fstat, fd, s, 0, 0, 0, 0); }
int fsync(int fd) { return (int)CALL(SYS_fsync, fd, 0, 0, 0, 0, 0); }
int fcntl(int fd, int command, ...) {
    va_list args;
    va_start(args, command);
    long arg = va_arg(args, long);
    va_end(args);
    return (int)CALL(SYS_fcntl, fd, command, arg, 0, 0, 0);
}
int fchmod(int fd, mode_t mode) { return (int)CALL(SYS_fchmod, fd, mode, 0, 0, 0, 0); }
int flock(int fd, int how) { return (int)CALL(SYS_flock, fd, how, 0, 0, 0, 0); }
int ftruncate(int fd, off_t n) { return (int)CALL(SYS_ftruncate, fd, n, 0, 0, 0, 0); }
int rename(const char *from, const char *to) {
    return (int)CALL(SYS_renameat2, AT_FDCWD, from, AT_FDCWD, to, 0, 0);
}
int unlink(const char *path) { return (int)CALL(SYS_unlinkat, AT_FDCWD, path, 0, 0, 0, 0); }
void *mmap(void *p, size_t n, int prot, int flags, int fd, off_t at) {
    return (void *)CALL(SYS_mmap, p, n, prot, flags, fd, at);
}
int munmap(void *p, size_t n) { return (int)CALL(SYS_munmap, p, n, 0, 0, 0, 0); }
int mprotect(void *p, size_t n, int prot) { return (int)CALL(SYS_mprotect, p, n, prot, 0, 0, 0); }
int clock_gettime(clockid_t id, struct timespec *t) {
    return (int)CALL(SYS_clock_gettime, id, t, 0, 0, 0, 0);
}
/* The kernel's own layout, the same on both processors. Only for a
 * disposition that runs no handler, so no return path is needed. */
typedef void (*handler)(int);
handler signal(int number, handler how) {
    struct { handler how; unsigned long flags; void (*restorer)(void); uint64_t mask; }
        set = {how, 0, 0, 0}, was;
    return CALL(SYS_rt_sigaction, number, &set, &was, 8, 0, 0) ? (handler)-1 : was.how;
}

__attribute__((noreturn)) static void leave(int code) {
    for (;;) call(SYS_exit_group, code, 0, 0, 0, 0, 0);
}

/* GCC calls this where the processor may lack an instruction for it. */
int __popcountdi2(unsigned long v) {
    v -= v >> 1 & 0x5555555555555555;
    v = (v & 0x3333333333333333)+(v >> 2 & 0x3333333333333333);
    return (int)(((v+(v >> 4)) & 0x0f0f0f0f0f0f0f0f)*0x0101010101010101 >> 56);
}

/* The stack protector compares against a value the kernel picks per run. */
uintptr_t __stack_chk_guard;
__attribute__((noreturn)) void __stack_chk_fail(void) {
    static const char text[] = "sg: stack overwritten\n";
    call(SYS_write, 2, (long)text, sizeof text-1, 0, 0, 0);
    leave(134);
}

__attribute__((noreturn, used)) static void enter(long *stack) {
    int argc = (int)stack[0];
    char **argv = (char **)(stack+1), **envp = argv+argc+1, **end = envp;
    while (*end) ++end;
    for (const unsigned long *aux = (const unsigned long *)(end+1); aux[0]; aux += 2)
        if (aux[0] == 25) __builtin_memcpy(&__stack_chk_guard, (const void *)aux[1], 8); /* AT_RANDOM */
#ifdef __x86_64__ /* there the compiler reads it from the thread block, at 40 */
    static uintptr_t thread[8];
    thread[0] = (uintptr_t)thread;
    thread[5] = __stack_chk_guard;
    call(SYS_arch_prctl, 0x1002, (long)thread, 0, 0, 0, 0);
#endif
    leave(main(argc, argv, envp));
}

#ifdef __aarch64__
__asm__(".text\n.globl _start\n_start:\n  mov x29, xzr\n  mov x30, xzr\n  mov x0, sp\n  bl enter\n");
#else
__asm__(".text\n.globl _start\n_start:\n  xor %ebp, %ebp\n  mov %rsp, %rdi\n"
        "  and $-16, %rsp\n  call enter\n");
#endif
