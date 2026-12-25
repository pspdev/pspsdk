/*
 * PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * Regression test for powered diffuse lighting.
 */

#include <pspuser.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <pspgu.h>
#include <stdio.h>

PSP_MODULE_INFO("GU powered-diffuse", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static unsigned int __attribute__((aligned(64))) list[512];

// GU writes through the uncached alias. Skip any first-list setup commands.
static const volatile unsigned int *commands(void)
{
    return (const volatile unsigned int *)((unsigned int)list | 0x40000000)
        + sceGuCheckList() / sizeof(unsigned int);
}

#include <setjmp.h>

static jmp_buf assertion;
static volatile int testing;

void __real___assert_func(const char *, int, const char *, const char *);

void __wrap___assert_func(const char *file, int line, const char *func, const char *expr)
{
    if (testing)
        longjmp(assertion, 1);
    __real___assert_func(file, line, func, expr);
}

static int run_test(void)
{
    const ScePspFVector3 position = { 0, 0, 1 };
    if (sceGuStart(GU_CALL, list) < 0)
        return 0;

    const volatile unsigned int *p = commands();
    // The old debug library aborts here. Catch that assertion as a failure.
    if (setjmp(assertion))
    {
        testing = 0;
        sceGuFinish();
        return 0;
    }
    testing = 1;
    sceGuLight(0, GU_DIRECTIONAL, GU_POWERED_DIFFUSE, &position);
    testing = 0;

    return sceGuFinish() >= 0 && p[3] == 0x5f000002;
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
    pspDebugScreenPrintf("GU Powered diffuse lighting  %s\nPress X to exit.\n", result);
    FILE *log = fopen("ms0:/gu-powered-diffuse.txt", "w");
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
