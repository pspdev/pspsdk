/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#include <pspdebug.h>
#include <pspnet_inet.h>
#include <pspuser.h>

PSP_MODULE_INFO("libcglue select regression", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);

enum { READ = 1, WRITE = 2, EXCEPT = 4 };
enum { NATIVE_WORDS = 8 };

static int next_socket, error_socket = -1, ready_mask, delayed_ready;
static unsigned int native_calls, bad_requests, checks, failures;

int __wrap_sceNetInetSocket(int domain, int type, int protocol)
{
    (void)domain;
    (void)type;
    (void)protocol;
    return next_socket;
}

int __wrap_sceNetInetClose(int s)
{
    (void)s;
    return 0;
}

int __wrap_sceNetInetGetErrno(void)
{
    return EBADF;
}

/* Model the firmware's full 256-bit in/out bitmap, not newlib's fd_set. */
static int mock_set(fd_set *set, int id, int ready)
{
    uint32_t words[NATIVE_WORDS];
    if (!set)
        return 0;

    memcpy(words, set, sizeof(words));
    for (unsigned int i = 0; i < NATIVE_WORDS; ++i) {
        uint32_t expected = i == (unsigned int)id / 32 ? 1u << (id % 32) : 0;
        if (words[i] != expected)
            ++bad_requests;
    }
    if (!ready)
        memset(set, 0, sizeof(words));
    return ready;
}

int __wrap_sceNetInetSelect(int n, fd_set *r, fd_set *w, fd_set *e, SceNetInetTimeval *tv)
{
    ++native_calls;
    if (n <= 0 || n > 256 || !tv || tv->tv_sec || tv->tv_usec) {
        ++bad_requests;
        return -1;
    }
    int id = n - 1;
    int mask = delayed_ready && native_calls == 1 ? 0 : ready_mask;
    int count = mock_set(r, id, !!(mask & READ)) +
                mock_set(w, id, !!(mask & WRITE)) +
                mock_set(e, id, !!(mask & EXCEPT));
    return id == error_socket ? -1 : count;
}

static void check(const char *name, int id, int ok)
{
    ++checks;
    if (!ok) {
        ++failures;
        pspDebugScreenPrintf("FAIL %s (ID %d)\n", name, id);
    }
}

/* Guards detect writes beyond the caller's public fd_set. */
typedef struct {
    uint32_t before;
    fd_set set;
    uint32_t after;
} GuardedSet;

static void init_set(GuardedSet *set, int fd)
{
    set->before = 0x12345678u;
    set->after = 0xabcdef01u;
    FD_ZERO(&set->set);
    FD_SET(fd, &set->set);
}

static int intact(const GuardedSet *set)
{
    return set->before == 0x12345678u && set->after == 0xabcdef01u;
}

static void test_socket(int id)
{
    next_socket = id;
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0 || fd >= FD_SETSIZE) {
        check("open mock socket", id, 0);
        if (fd >= 0)
            close(fd);
        return;
    }
    GuardedSet r, w, e;
    for (int mask = 0; mask <= (READ | WRITE | EXCEPT); ++mask) {
        init_set(&r, fd);
        init_set(&w, fd);
        init_set(&e, fd);
        struct timeval tv = {0, 0};
        ready_mask = mask;
        native_calls = bad_requests = 0;
        int count = select(fd + 1, &r.set, &w.set, &e.set, &tv);
        int expected = !!(mask & READ) + !!(mask & WRITE) + !!(mask & EXCEPT);
        check("ready bitmap/count/guards", id,
              count == expected && !!FD_ISSET(fd, &r.set) == !!(mask & READ) &&
              !!FD_ISSET(fd, &w.set) == !!(mask & WRITE) &&
              !!FD_ISSET(fd, &e.set) == !!(mask & EXCEPT) &&
              intact(&r) && intact(&w) && intact(&e) &&
              native_calls > 0 && bad_requests == 0);
    }
    init_set(&w, fd);
    struct timeval tv = {0, 0};
    ready_mask = WRITE;
    error_socket = id;
    errno = EINPROGRESS;
    int count = select(fd + 1, NULL, &w.set, NULL, &tv);
    check("write error replaces errno", id, count == -1 && errno == EBADF);

    init_set(&r, fd);
    init_set(&e, fd);
    tv = (struct timeval){0, 0};
    errno = EINPROGRESS;
    count = select(fd + 1, &r.set, NULL, &e.set, &tv);
    check("read error with exceptfds", id, count == -1 && errno == EBADF);
    error_socket = -1;

    init_set(&e, fd);
    tv = (struct timeval){0, 0};
    ready_mask = EXCEPT;
    count = select(fd + 1, NULL, NULL, &e.set, &tv);
    check("exception-only request", id, count == 1 && FD_ISSET(fd, &e.set));
    close(fd);
}

int main(void)
{
    static const int ids[] = {0, 31, 32, 63, 64, 98, 127, 128, 255};
    pspDebugScreenInit();
    for (unsigned int i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i)
        test_socket(ids[i]);

    next_socket = 98;
    int first = socket(AF_INET, SOCK_DGRAM, 0);
    next_socket = 180;
    int second = socket(AF_INET, SOCK_DGRAM, 0);
    if (first >= 0 && second > first && second < FD_SETSIZE) {
        fd_set w;
        FD_ZERO(&w);
        FD_SET(first, &w);
        FD_SET(second, &w);
        struct timeval tv = {0, 0};
        error_socket = 98;
        ready_mask = WRITE;
        native_calls = 0;
        errno = EINPROGRESS;
        int count = select(second + 1, NULL, &w, NULL, &tv);
        check("hard error stops descriptor loop", 98,
              count == -1 && errno == EBADF && native_calls == 1);
        error_socket = -1;

        FD_ZERO(&w);
        FD_SET(first, &w);
        tv = (struct timeval){1, 0};
        delayed_ready = 1;
        native_calls = 0;
        count = select(first + 1, NULL, &w, NULL, &tv);
        check("retry retains request set", 98,
              count == 1 && FD_ISSET(first, &w) && native_calls >= 2);
        delayed_ready = 0;
    } else {
        check("open multiple mock sockets", 98, 0);
    }
    if (first >= 0)
        close(first);
    if (second >= 0)
        close(second);

    next_socket = 256;
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd >= 0 && fd < FD_SETSIZE) {
        fd_set w;
        FD_ZERO(&w);
        FD_SET(fd, &w);
        struct timeval tv = {0, 0};
        native_calls = 0;
        int count = select(fd + 1, NULL, &w, NULL, &tv);
        check("reject invalid native ID", 256,
              count == -1 && errno == EBADF && native_calls == 0);
    } else {
        check("open invalid mock socket", 256, 0);
    }
    if (fd >= 0)
        close(fd);

    struct timeval tv = {0, 0};
    int count = select(-1, NULL, NULL, NULL, &tv);
    check("negative nfds", -1, count == -1 && errno == EINVAL);
    count = select(FD_SETSIZE + 1, NULL, NULL, NULL, &tv);
    check("oversized nfds", -1, count == -1 && errno == EINVAL);

    char report[80];
    int length = snprintf(report, sizeof(report), "%s: %u checks, %u failures\n",
                          failures ? "FAIL" : "PASS", checks, failures);
    pspDebugScreenPrintf("%s", report);
    SceUID log = sceIoOpen("ms0:/pspsdk-select-results.txt",
                          PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
    if (log >= 0) {
        if (length > 0 && length < sizeof(report))
            sceIoWrite(log, report, length);
        sceIoClose(log);
    }
    for (;;)
        sceKernelDelayThread(1000000);
}
