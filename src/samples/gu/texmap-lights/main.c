/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Regression test for environment map lights.
 */

#include <pspuser.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <pspgu.h>
#include <stdio.h>

PSP_MODULE_INFO("GU Environment map lights", 0, 1, 0);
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
    sceGuTexMapMode(GU_ENVIRONMENT_MAP, 0, 1);
    sceGuTexMapMode(GU_ENVIRONMENT_MAP, 3, 2);

    // TSHADE stores U in bits 0..1 and V in bits 8..9.
    return sceGuFinish() >= 0 && p[1] == 0xc1000100 && p[3] == 0xc1000203;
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
    pspDebugScreenPrintf("GU Environment map lights  %s\nPress X to exit.\n", result);
    FILE *log = fopen("ms0:/gu-texmap-lights.txt", "w");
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
