/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Regression test for depth range precision.
 */

#include <pspuser.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <pspgu.h>
#include <stdio.h>

PSP_MODULE_INFO("GU Depth range precision", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static unsigned int __attribute__((aligned(64))) list[512];

// GU writes through the uncached alias. Skip any first-list setup commands.
static const volatile unsigned int *commands(void)
{
    return (const volatile unsigned int *)((unsigned int)list | 0x40000000)
        + sceGuCheckList() / sizeof(unsigned int);
}

static int run_test(void)
{
    if (sceGuStart(GU_CALL, list) < 0)
        return 0;

    const volatile unsigned int *p = commands();
    sceGuDepthRange(0, 1);
    sceGuDepthOffset(1);
    sceGuDepthRange(3, 0);
    sceGuDepthRange(0, 2);

    // Each group starts with Z scale and center in GE float24 format.
    return sceGuFinish() >= 0
        && p[0] == 0x443f0000 && p[1] == 0x473f0000  //  0.5, 0.5
        && p[4] == 0x443f0000 && p[5] == 0x473fc000  //  0.5, 1.5
        && p[8] == 0x44bfc000 && p[9] == 0x47402000  // -1.5, 2.5
        && p[10] == 0xd6000000 && p[11] == 0xd7000003
        && p[12] == 0x443f8000 && p[13] == 0x47400000;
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
    pspDebugScreenPrintf("GU Depth range precision  %s\nPress X to exit.\n", result);
    FILE *log = fopen("ms0:/gu-depth-range.txt", "w");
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
