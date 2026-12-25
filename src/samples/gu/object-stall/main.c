/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Regression test for conditional object stall.
 */

#include <pspuser.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <pspgu.h>
#include <stdio.h>

PSP_MODULE_INFO("GU object-stall", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static unsigned int __attribute__((aligned(64))) list[512];

static int recording;
static int updates;

int __real_sceGeListUpdateStallAddr(int id, void *stall);

int __wrap_sceGeListUpdateStallAddr(int id, void *stall)
{
    if (!recording)
        return __real_sceGeListUpdateStallAddr(id, stall);
    updates++;
    return 0;
}

static int run_test(void)
{
    if (sceGuStart(GU_DIRECT, list) < 0)
        return 0;

    // Suppress stall updates while recording. Even with the old library
    // the GE cannot fetch an unpatched conditional jump.
    recording = 1;
    sceGuBeginObject(0, 8, NULL, NULL);
    sceGuBeginObject(0, 8, NULL, NULL);
    sceGuGetMemory(16);
    int early = updates;
    int inner = sceGuEndObject();
    int nested = updates;
    int outer = sceGuEndObject();
    int complete = updates;
    recording = 0;

    // Replace the test commands with NOPs before releasing the real list.
    volatile unsigned int *p = (volatile unsigned int *)((unsigned int)list | 0x40000000);
    int words = sceGuCheckList() / sizeof(*p);
    for (int i = 0; i < words; i++)
        p[i] = 0;
    return sceGuFinish() >= 0 && sceGuSync(GU_SYNC_FINISH, GU_SYNC_WAIT) >= 0
        && inner >= 0 && outer >= 0 && early == 0 && nested == 0 && complete == 1;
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
    pspDebugScreenPrintf("GU Conditional object stall  %s\nPress X to exit.\n", result);
    FILE *log = fopen("ms0:/gu-object-stall.txt", "w");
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
