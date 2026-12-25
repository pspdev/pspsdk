/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Regression test for display state.
 */

#include <pspuser.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <pspgu.h>
#include <stdio.h>

PSP_MODULE_INFO("GU Display state", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static int run_test(void)
{
    int on = sceGuDisplay(GU_DISPLAY_ON);
    int unchanged = sceGuDisplay(GU_DISPLAY_ON);
    int off = sceGuDisplay(GU_DISPLAY_OFF);
    return on == GU_DISPLAY_OFF && unchanged == GU_DISPLAY_ON
        && off == GU_DISPLAY_ON && guGetDisplayState() == GU_DISPLAY_OFF;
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
    pspDebugScreenPrintf("GU Display state  %s\nPress X to exit.\n", result);
    FILE *log = fopen("ms0:/gu-display-state.txt", "w");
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
