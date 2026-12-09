/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 */

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <pspdebug.h>
#include <pspuser.h>

PSP_MODULE_INFO("directory regression", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);

extern int getdents(int fd, void *buf, int count);

static const char path[] = "ms0:/pspsdk-directory-regression";
enum { FIRST_UID = INT_MAX - 1, SECOND_UID = INT_MAX };
static int positions[2] = {-1, -1};
static int open_error, read_error, close_error, reads;
static unsigned checks, failures;

static void check(const char *name, int ok)
{
    ++checks;
    if (!ok) {
        ++failures;
        pspDebugScreenPrintf("FAIL: %s\n", name);
    }
}

static int slot(SceUID uid)
{
    return uid == FIRST_UID ? 0 : uid == SECOND_UID ? 1 : -1;
}

SceUID __real_sceIoDopen(const char *name);
int __real_sceIoDread(SceUID uid, SceIoDirent *entry);
int __real_sceIoDclose(SceUID uid);

SceUID __wrap_sceIoDopen(const char *name)
{
    if (strcmp(name, path) != 0)
        return __real_sceIoDopen(name);
    if (open_error)
        return open_error;
    for (int i = 0; i < 2; ++i) {
        if (positions[i] < 0) {
            positions[i] = 0;
            return FIRST_UID + i;
        }
    }
    return (int)(0x80010000u | EMFILE);
}

int __wrap_sceIoDread(SceUID uid, SceIoDirent *entry)
{
    int i = slot(uid);
    if (i < 0)
        return __real_sceIoDread(uid, entry);
    ++reads;
    check("native private pointer initialized", entry->d_private == NULL && entry->dummy == 0);
    if (read_error)
        return read_error;
    if (positions[i] < 0)
        return (int)(0x80010000u | EBADF);
    if (positions[i] == 2)
        return 0;
    if (positions[i]++ == 0) {
        entry->d_stat.st_mode = FIO_S_IFREG;
        memset(entry->d_name, 'x', sizeof(entry->d_name));
    } else {
        entry->d_stat.st_mode = FIO_S_IFDIR;
        strcpy(entry->d_name, "subdirectory");
    }
    return 1;
}

int __wrap_sceIoDclose(SceUID uid)
{
    int i = slot(uid);
    if (i < 0)
        return __real_sceIoDclose(uid);
    if (close_error && i == 0)
        return close_error;
    positions[i] = -1;
    return 0;
}

static void expect_error(const char *name, int result, int expected)
{
    check(name, result == -1 && errno == expected);
}

static void test_mock(void)
{
    struct {
        unsigned char before[16];
        struct dirent entry;
        unsigned char after[16];
    } guarded;
    unsigned char untouched[sizeof(guarded)];
    memset(&guarded, 0xa5, sizeof(guarded));
    memset(untouched, 0xa5, sizeof(untouched));

    int fd = open(path, O_RDONLY | O_DIRECTORY);
    check("open mock directory", fd >= 0);
    if (fd < 0)
        return;

    int initial_reads = reads;
    expect_error("negative fd", getdents(-1, &guarded.entry, sizeof(guarded.entry)), EBADF);
    expect_error("large fd", getdents(INT_MAX, &guarded.entry, sizeof(guarded.entry)), EBADF);
    expect_error("not directory", getdents(1, &guarded.entry, sizeof(guarded.entry)), ENOTDIR);
    expect_error("null buffer", getdents(fd, NULL, sizeof(guarded.entry)), EFAULT);
    expect_error("negative count", getdents(fd, &guarded.entry, -1), EINVAL);
    expect_error("small buffer", getdents(fd, &guarded.entry, sizeof(guarded.entry) - 1), EINVAL);
    check("invalid calls do not read", reads == initial_reads);
    check("invalid calls leave buffer untouched", memcmp(&guarded, untouched, sizeof(guarded)) == 0);

    check("record size", getdents(fd, &guarded.entry, sizeof(guarded.entry)) == sizeof(guarded.entry));
    check("record length", guarded.entry.d_reclen == sizeof(guarded.entry));
    check("offset initialized", guarded.entry.d_off == 0);
    check("long filename terminated", strlen(guarded.entry.d_name) == sizeof(guarded.entry.d_name) - 1);
    check("regular file type", guarded.entry.d_type == DT_REG);
    check("guard before", memcmp(guarded.before, untouched, sizeof(guarded.before)) == 0);
    check("guard after", memcmp(guarded.after, untouched, sizeof(guarded.after)) == 0);

    open_error = (int)(0x80010000u | EACCES);
    expect_error("reopen error", lseek(fd, 0, SEEK_SET), EACCES);
    open_error = 0;
    read_error = (int)(0x80010000u | EIO);
    expect_error("seek read error", lseek(fd, 1, SEEK_SET), EIO);
    expect_error("read error", getdents(fd, &guarded.entry, sizeof(guarded.entry)), EIO);
    read_error = 0;
    expect_error("seek past end", lseek(fd, LONG_MAX, SEEK_SET), EINVAL);
    expect_error("negative seek", lseek(fd, -1, SEEK_SET), EINVAL);
    expect_error("invalid whence", lseek(fd, 0, SEEK_CUR), EINVAL);
    close_error = (int)(0x80010000u | EIO);
    expect_error("old close error", lseek(fd, 0, SEEK_SET), EIO);
    close_error = 0;
    check("old position preserved", getdents(fd, &guarded.entry, sizeof(guarded.entry)) == sizeof(guarded.entry)
          && strcmp(guarded.entry.d_name, "subdirectory") == 0 && guarded.entry.d_type == DT_DIR);
    errno = EBUSY;
    check("EOF preserves errno", getdents(fd, &guarded.entry, sizeof(guarded.entry)) == 0 && errno == EBUSY);
    check("seek to entry", lseek(fd, 1, SEEK_SET) == 1);
    check("entry after seek", getdents(fd, &guarded.entry, sizeof(guarded.entry)) == sizeof(guarded.entry)
          && strcmp(guarded.entry.d_name, "subdirectory") == 0);
    check("close", close(fd) == 0 && positions[0] == -1 && positions[1] == -1);
    expect_error("closed fd", getdents(fd, &guarded.entry, sizeof(guarded.entry)), EBADF);

    DIR *dir = opendir(path);
    check("opendir", dir != NULL);
    if (dir != NULL) {
        struct dirent *entry = readdir(dir);
        check("first POSIX entry", entry && entry->d_type == DT_REG);
        entry = readdir(dir);
        check("second POSIX entry", entry && strcmp(entry->d_name, "subdirectory") == 0);
        check("POSIX EOF", readdir(dir) == NULL);
        rewinddir(dir);
        entry = readdir(dir);
        check("rewinddir", entry && entry->d_type == DT_REG);
        check("closedir", closedir(dir) == 0);
    }
}

/* Read a real directory without modifying existing files. */
static void test_native(void)
{
    SceUID uid = sceIoDopen("ms0:/PSP");
    if (uid < 0) {
        pspDebugScreenPrintf("SKIP native directory: %08x\n", uid);
        return;
    }
    int result = 0;
    unsigned entries = 0;
    for (; entries < 4096; ++entries) {
        SceIoDirent entry = {0};
        result = sceIoDread(uid, &entry);
        if (result <= 0)
            break;
        check("native name terminated", memchr(entry.d_name, 0, sizeof(entry.d_name)) != NULL);
    }
    check("native EOF", result == 0);
    check("native close", sceIoDclose(uid) == 0);
}

int main(void)
{
    pspDebugScreenInit();
    test_mock();
    test_native();
    pspDebugScreenPrintf("%u checks, %u failures\n", checks, failures);
    FILE *log = fopen("ms0:/pspsdk-directory-results.txt", "w");
    if (log) {
        fprintf(log, "%u checks, %u failures\n", checks, failures);
        fclose(log);
    }
    sceKernelExitGame();
    return failures != 0;
}
