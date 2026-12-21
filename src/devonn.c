/* Optional transport for the original one-frame binary. Never send an
 * automatic retry or signal a client with unconfirmed device completion. */
#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "internal.h"
#include "system.h"
#include <errno.h>
#include <inttypes.h>

extern char **environ;

sg_process sg_client = {
    socketpair, send, posix_spawn_file_actions_init, posix_spawn_file_actions_adddup2,
    posix_spawn_file_actions_destroy, posix_spawn, waitpid
};

enum { BODY = 1717200, HEADER = 256*1024 };

static void close_pair(const int fd[2]) {
    sg_os.close(fd[0]);
    sg_os.close(fd[1]);
}

/* Clear of the standard streams, and not inherited. */
static bool private_pair(int fd[2]) {
    if (sg_client.socketpair(AF_UNIX, SOCK_STREAM, 0, fd)) return false;
    if (fd[0] > 2 && fd[1] > 2 &&
        !sg_os.fcntl(fd[0], F_SETFD, FD_CLOEXEC) && !sg_os.fcntl(fd[1], F_SETFD, FD_CLOEXEC)) return true;
    close_pair(fd);
    return false;
}

static bool send_all(int fd, const uint8_t *data, size_t n) {
    while (n) {
        ssize_t sent = sg_client.send(fd, data, n, MSG_NOSIGNAL);
        if (sent < 0 && errno == EINTR) continue;
        if (sent <= 0) return false;
        data += sent;
        n -= sent;
    }
    return true;
}

static bool contains(const char *s, const char *what) {
    for (; *s; ++s) if (sg_starts(s, what)) return true;
    return false;
}

static bool receive(int fd, const char *id, uint8_t *tensor) {
    const size_t limit = BODY+HEADER+1;
    uint8_t *reply = sg_map(limit);
    if (!reply) return false;
    size_t used = 0;
    bool ok = false;
    while (used < limit) {
        ssize_t n = sg_os.read(fd, reply+used, limit-used);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) goto end;
        if (!n) break;
        used += n;
    }
    if (used <= BODY+1 || used >= limit) goto end;
    size_t head = used-BODY-1;
    for (size_t i = 0; i < head; ++i) if (!reply[i] || reply[i] == '\n') goto end;
    if (reply[head] != '\n') goto end;
    reply[head] = 0;
    char prefix[192];
    sg_format(prefix, sizeof prefix, "{\"target_build\":\"motorola/devonn_g_sys/devonn:14/"
             "U1TO34.1-157-5/2804ae-5eee1:user/release-keys\",\"request_id\":\"%s\",", id);
    if (!sg_starts((char *)reply, prefix) ||
        !contains((char *)reply, "\"wait\":1,\"dequeued\":1,\"buffers_matched\":true,\"released\":true,"))
        goto end;
    memcpy(tensor, reply+used-SG_TENSOR, SG_TENSOR);
    ok = true;
end:
    sg_unmap(reply, limit);
    return ok;
}

sg_error sg_devonn_submit(void *user, const uint8_t packet[SG_PACKET],
                          uint8_t tensor[SG_TENSOR]) {
    sg_devonn *d = user;
    if (!d || !d->client || !*d->client || !packet || !tensor) return SG_INVALID;
    if (!d->frames_left) return SG_LIMIT;
    unsigned remaining = d->frames_left-1;
    d->frames_left = 0;
    struct timespec now;
    if (sg_os.clock_gettime(CLOCK_MONOTONIC, &now)) return SG_IO;
    char id[33];
    sg_format(id, sizeof id, "%016" PRIx64 "%08x%08x",
             (uint64_t)now.tv_sec*1000000000+now.tv_nsec, (unsigned)getpid(), remaining);
    /* The client waits for the end of its input. On macOS a reader sometimes
     * misses shutdown() on a shared socket, so its input has one of its own,
     * which is closed. */
    int in[2], out[2];
    if (!private_pair(in)) return SG_IO;
    if (!private_pair(out)) {
        close_pair(in);
        return SG_IO;
    }
    posix_spawn_file_actions_t actions;
    if (sg_client.spawn_init(&actions)) goto fail;
    pid_t pid;
    char *const args[] = {(char *)d->client, "network", NULL};
    int failed = sg_client.spawn_dup2(&actions, in[1], STDIN_FILENO) ||
                 sg_client.spawn_dup2(&actions, out[1], STDOUT_FILENO) ||
                 sg_client.spawn(&pid, d->client, &actions, NULL, args, environ);
    sg_client.spawn_destroy(&actions);
    if (failed) goto fail;
    sg_os.close(in[1]);
    sg_os.close(out[1]);
    bool sent = send_all(in[0], (const uint8_t *)id, 32) && send_all(in[0], packet, SG_PACKET);
    sg_os.close(in[0]);
    bool ok = sent && receive(out[0], id, tensor);
    sg_os.close(out[0]);
    int status;
    pid_t waited;
    do { waited = sg_client.waitpid(pid, &status, 0); } while (waited < 0 && errno == EINTR);
    if (!ok || waited != pid || !WIFEXITED(status) || WEXITSTATUS(status)) return SG_DEVICE_ERROR;
    d->frames_left = remaining;
    return SG_OK;
fail:
    close_pair(in);
    close_pair(out);
    return SG_IO;
}
