#ifndef SG_SYSTEM_H
#define SG_SYSTEM_H

/* Every call the library makes into the kernel or the dynamic loader goes
 * through sg_os, or through sg_client if only the AIE network client makes
 * it. The library never changes them. A test can replace any entry, to make
 * that call fail or to watch what it does. Include this after the module's
 * feature macros. */
#include <fcntl.h>
#include <stdio.h> /* rename */
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#ifndef SG_STANDALONE
#include <spawn.h>
#include <sys/socket.h>
#include <sys/wait.h>
#endif

typedef struct {
    int (*open)(const char *, int, ...);
    int (*close)(int);
    ssize_t (*read)(int, void *, size_t);
    ssize_t (*write)(int, const void *, size_t);
    ssize_t (*pread)(int, void *, size_t, off_t);
    ssize_t (*pwrite)(int, const void *, size_t, off_t);
    int (*fstat)(int, struct stat *);
    int (*fsync)(int);
    int (*fcntl)(int, int, ...);
    int (*fchmod)(int, mode_t);
    int (*flock)(int, int);
    int (*ftruncate)(int, off_t);
    int (*rename)(const char *, const char *);
    int (*unlink)(const char *);
    void *(*mmap)(void *, size_t, int, int, int, off_t);
    int (*munmap)(void *, size_t);
    int (*mprotect)(void *, size_t, int);
    int (*clock_gettime)(clockid_t, struct timespec *);
#ifndef SG_STANDALONE /* the GPU driver */
    void *(*dlopen)(const char *, int);
    void *(*dlsym)(void *, const char *);
    int (*dlclose)(void *);
#endif
} sg_system;
extern sg_system sg_os;

#ifndef SG_STANDALONE
/* Kept in devonn.c, so that a program without the client, such as sg, does
 * not ask the system for these. */
typedef struct {
    int (*socketpair)(int, int, int, int *);
    ssize_t (*send)(int, const void *, size_t, int);
    int (*spawn_init)(posix_spawn_file_actions_t *);
    int (*spawn_dup2)(posix_spawn_file_actions_t *, int, int);
    int (*spawn_destroy)(posix_spawn_file_actions_t *);
    int (*spawn)(pid_t *, const char *, const posix_spawn_file_actions_t *,
                 const posix_spawnattr_t *, char *const *, char *const *);
    pid_t (*waitpid)(pid_t, int *, int);
} sg_process;
extern sg_process sg_client;
#endif

/* Contents, then the name, of a file made durable. Zero on success. */
int sg_settle(int fd);
int sg_settle_name(const char *path);
/* flock, waiting through signals. */
int sg_lock(int fd, int how);

#endif
