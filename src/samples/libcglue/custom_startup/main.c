/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 *
 * A minimal user PRX with its own startup and no newlib initialization.
 */
#include <pspuser.h>
#include <pspctrl.h>
#include <pspdebug.h>

PSP_MODULE_INFO("Custom startup", PSP_MODULE_USER, 1, 0);
PSP_DISABLE_NEWLIB()

static int sample_thread(SceSize args, void *argp)
{
    SceCtrlData pad;
    (void)args;
    (void)argp;

    pspDebugScreenInit();
    pspDebugScreenPuts("Custom startup sample\n\n");
    pspDebugScreenPuts("PASS: module_start ran without crt0.\n");
    pspDebugScreenPuts("Newlib initialization is disabled.\n");
    pspDebugScreenPuts("No _fini or _exit implementation is needed.\n\n");
    pspDebugScreenPuts("Press CROSS to exit using sceKernelExitGame.\n");

    while (1) {
        if (sceCtrlPeekBufferPositive(&pad, 1) > 0 &&
            (pad.Buttons & PSP_CTRL_CROSS))
            break;
        sceKernelDelayThread(16667);
    }

    sceKernelExitGame();
    return 0;
}

int module_start(SceSize args, void *argp)
{
    SceUID thread = sceKernelCreateThread("custom_startup", sample_thread,
                                          32, 0x4000, PSP_THREAD_ATTR_USER, NULL);
    if (thread < 0)
        return thread;

    int result = sceKernelStartThread(thread, args, argp);
    if (result < 0)
        sceKernelDeleteThread(thread);

    return result;
}
