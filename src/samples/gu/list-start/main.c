/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Regression test for nested display lists.
 */

#include <pspuser.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <pspgu.h>
#include <stdio.h>

PSP_MODULE_INFO("GU Nested display lists", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static unsigned int __attribute__((aligned(64))) list[512];

static unsigned int __attribute__((aligned(64))) other[512];
static int reject;

int __real_sceGeListEnQueue(const void *, void *, int, PspGeListArgs *);

int __wrap_sceGeListEnQueue(const void *p, void *stall, int id, PspGeListArgs *args)
{
    return reject ? -123 : __real_sceGeListEnQueue(p, stall, id, args);
}

static int run_test(void)
{
    if (sceGuStart(GU_CALL, list) < 0)
        return 0;

    sceGuDepthMask(GU_TRUE);
    int before = sceGuCheckList();
    // Fail an enqueue deterministically, without filling the GE queue.
    reject = 1;
    int failure = sceGuStart(GU_DIRECT, other);
    reject = 0;
    if (failure != -123 || sceGuCheckList() != before)
        return 0;

    int duplicate = sceGuStart(GU_CALL, other);
    if (duplicate >= 0 || sceGuCheckList() != before)
        return 0;

    if (sceGuStart(GU_DIRECT, other) < 0 || sceGuFinish() < 0
        || sceGuSync(GU_SYNC_FINISH, GU_SYNC_WAIT) < 0)
        return 0;
    return sceGuCheckList() == before && sceGuFinish() == before + 4
        && sceGuStart(GU_CALL, list) >= 0 && sceGuFinish() == 4;
}

int main(void)
{
    int passed = 0;
    if (sceGuInit() >= 0)
    {
        passed = run_test();
        sceGuTerm();
    }

    const char *result = passed ? "PASS" : "FAIL";
    pspDebugScreenInit();
    pspDebugScreenPrintf("GU Nested display lists  %s\nPress X to exit.\n", result);
    FILE *log = fopen("ms0:/gu-list-start.txt", "w");
    if (log)
    {
        fprintf(log, "%s\n", result);
        fclose(log);
    }

    SceCtrlData pad;
    do
    {
        sceCtrlReadBufferPositive(&pad, 1);
    } while (!(pad.Buttons & PSP_CTRL_CROSS));
    sceKernelExitGame();
    return !passed;
}
