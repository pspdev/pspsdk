/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 */

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <pspdebug.h>
#include <pspkerror.h>
#include <pspuser.h>

PSP_MODULE_INFO("libcglue errno regression", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);

extern int __set_errno(int code);

/* Inject firmware results without requiring sleep/wake or an actual file. */
static const char test_path[] = "ms0:/pspsdk-errno-regression";
static const SceUID test_uid = INT_MAX;
static SceOff seek_result;

SceUID __real_sceIoOpen(const char *file, int flags, SceMode mode);
int __real_sceIoClose(SceUID fd);
SceOff __real_sceIoLseek(SceUID fd, SceOff offset, int whence);

SceUID __wrap_sceIoOpen(const char *file, int flags, SceMode mode)
{
    if (strcmp(file, test_path) == 0)
        return test_uid;
    return __real_sceIoOpen(file, flags, mode);
}

int __wrap_sceIoClose(SceUID fd)
{
    if (fd == test_uid)
        return 0;
    return __real_sceIoClose(fd);
}

SceOff __wrap_sceIoLseek(SceUID fd, SceOff offset, int whence)
{
    if (fd == test_uid)
        return seek_result;
    return __real_sceIoLseek(fd, offset, whence);
}

static unsigned int checks, failures;

static void check(const char *name, long long result, long long expected,
                  int actual_errno, int expected_errno)
{
    ++checks;
    if (result != expected || actual_errno != expected_errno) {
        ++failures;
        pspDebugScreenPrintf("FAIL %s: %lld/%d expected %lld/%d\n",
                             name, result, actual_errno, expected, expected_errno);
    }
}

static void check_errno(const char *name, int code, int expected, int expected_errno)
{
    errno = EBUSY;
    int result = __set_errno(code);
    check(name, result, expected, errno, expected_errno);
}

static void check_seek(int fd, const char *name, SceOff code, off_t expected, int expected_errno)
{
    seek_result = code;
    errno = EBUSY;
    off_t result = lseek(fd, 0, SEEK_SET);
    check(name, result, expected, errno, expected_errno);
}

int main(void)
{
    const int posix_error = (int)(0x80010000u | EACCES);
    const int driver_deleted = (int)SCE_KERNEL_ERROR_DRIVER_DELETED;

    pspDebugScreenInit();
    check_errno("zero", 0, 0, EBUSY);
    check_errno("positive", 42, 42, EBUSY);
    check_errno("INT_MAX", INT_MAX, INT_MAX, EBUSY);
    check_errno("POSIX error", posix_error, -1, EACCES);
    check_errno("driver deleted", driver_deleted, -1, EIO);
    check_errno("other facility", (int)0x80030005u, -1, EIO);
    check_errno("zero errno", (int)0x80010000u, -1, EIO);
    check_errno("generic failure", -1, -1, EIO);

    int fd = open(test_path, O_RDONLY);
    if (fd < 0) {
        ++failures;
        pspDebugScreenPrintf("FAIL opening mock file: %d\n", errno);
    } else {
        check_seek(fd, "seek zero", 0, 0, EBUSY);
        check_seek(fd, "seek positive", 42, 42, EBUSY);
        check_seek(fd, "seek LONG_MAX", LONG_MAX, LONG_MAX, EBUSY);
        check_seek(fd, "seek POSIX error", posix_error, -1, EACCES);
        check_seek(fd, "seek driver deleted", driver_deleted, -1, EIO);
        check_seek(fd, "seek overflow", (SceOff)LONG_MAX + 1, -1, EOVERFLOW);
        check_seek(fd, "seek error-like offset", 0x80010005LL, -1, EOVERFLOW);
        check_seek(fd, "seek 4 GiB + 17", 0x100000011LL, -1, EOVERFLOW);
        check_seek(fd, "seek invalid 64-bit error", (SceOff)INT_MIN - 1, -1, EIO);

        FILE *fp = fdopen(fd, "r");
        if (fp != NULL) {
            char buffer[BUFSIZ];
            if (setvbuf(fp, buffer, _IOFBF, sizeof(buffer)) == 0) {
                seek_result = driver_deleted;
                errno = 0;
                int result = fseek(fp, 1, SEEK_SET);
                check("buffered fseek", result, -1, errno, EIO);
            } else {
                ++failures;
                pspDebugScreenPrintf("FAIL setvbuf\n");
            }
            fclose(fp);
        } else {
            ++failures;
            pspDebugScreenPrintf("FAIL fdopen: %d\n", errno);
            close(fd);
        }
    }

    pspDebugScreenPrintf("%s: %u checks, %u failures\n",
                         failures ? "FAIL" : "PASS", checks, failures);
    printf("errno regression: %s (%u checks, %u failures)\n",
           failures ? "FAIL" : "PASS", checks, failures);
    fflush(stdout);

    /* Use native I/O to record the outcome independently of libcglue. */
    SceUID log = sceIoOpen("ms0:/pspsdk-errno-results.txt",
                          PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
    if (log >= 0) {
        char report[80];
        int length = snprintf(report, sizeof(report), "%s: %u checks, %u failures\n",
                              failures ? "FAIL" : "PASS", checks, failures);
        if (length > 0 && length < sizeof(report))
            sceIoWrite(log, report, length);
        sceIoClose(log);
    }

    for (;;)
        sceKernelDelayThread(1000000);
}
