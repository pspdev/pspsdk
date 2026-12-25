/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Regression test for mipmap bias limits.
 */

#include <pspuser.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <pspgu.h>
#include <stdio.h>

PSP_MODULE_INFO("GU Mipmap bias limits", 0, 1, 0);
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
    sceGuTexLevelMode(GU_TEXTURE_CONST, -9.0f);
    sceGuTexLevelMode(GU_TEXTURE_CONST, -0.125f);
    sceGuTexLevelMode(GU_TEXTURE_CONST, 7.9375f);
    sceGuTexLevelMode(GU_TEXTURE_CONST, 8.0f);
    sceGuTexLevelMode(GU_TEXTURE_CONST, 16.0f);

    // The upper byte of the TLEVEL payload is signed 4.4.
    return sceGuFinish() >= 0 && p[0] == 0xc8800001 && p[1] == 0xc8fe0001
        && p[2] == 0xc87f0001 && p[3] == 0xc87f0001 && p[4] == 0xc87f0001;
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
    pspDebugScreenPrintf("GU Mipmap bias limits  %s\nPress X to exit.\n", result);
    FILE *log = fopen("ms0:/gu-mipmap-bias.txt", "w");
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
