/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Regression test for object stack overflow.
 */

#include <pspuser.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <pspgu.h>
#include <stdio.h>

PSP_MODULE_INFO("GU Object stack overflow", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static unsigned int __attribute__((aligned(64))) list[512];

// Give the old library a spare slot so a bad write is observable and contained.
#define MAX_OBJECTS 32
unsigned int *__wrap_gu_object_stack[MAX_OBJECTS + 1];

static int run_test(void)
{
    if (sceGuStart(GU_CALL, list) < 0)
        return 0;

    // Record only. The list is never submitted to the GE.
    for (int i = 0; i < MAX_OBJECTS; i++)
        sceGuBeginObject(0, 8, NULL, NULL);

    int before = sceGuCheckList();
    sceGuBeginObject(0, 8, NULL, NULL);
    if (__wrap_gu_object_stack[MAX_OBJECTS] || sceGuCheckList() != before)
        return 0;

    if (sceGuEndObject() >= 0)
        return 0;
    for (int i = 0; i < MAX_OBJECTS; i++)
        if (sceGuEndObject() < 0)
            return 0;
    return sceGuFinish() >= 0;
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
    pspDebugScreenPrintf("GU Object stack overflow  %s\nPress X to exit.\n", result);
    FILE *log = fopen("ms0:/gu-object-overflow.txt", "w");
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
