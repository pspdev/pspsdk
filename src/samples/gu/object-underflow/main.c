/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Regression test for object stack underflow.
 */

#include <pspuser.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <pspgu.h>
#include <stdio.h>

PSP_MODULE_INFO("GU Object stack underflow", 0, 1, 0);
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

    int before = sceGuCheckList();
    int error = sceGuEndObject();
    // Avoid a second stack access on libraries that returned a positive error.
    if (error >= 0 || sceGuCheckList() != before)
        return 0;

    // A valid object must still be able to patch its conditional jump.
    const volatile unsigned int *p = commands();
    sceGuBeginObject(0, 8, NULL, NULL);
    int end = sceGuEndObject();
    return sceGuFinish() >= 0 && end == 0
        && p[2] == (0x09000000 | ((unsigned int)(p + 3) & 0x00ffffff));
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
    pspDebugScreenPrintf("GU Object stack underflow  %s\nPress X to exit.\n", result);
    FILE *log = fopen("ms0:/gu-object-underflow.txt", "w");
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
