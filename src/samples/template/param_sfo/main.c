/* PSP Software Development Kit - https://github.com/pspdev
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 */
#include <pspdebug.h>
#include <pspuser.h>

PSP_MODULE_INFO("param_sfo", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

int main(void)
{
    pspDebugScreenInit();
    pspDebugScreenPrintf("PARAM.SFO sample\n");
    pspDebugScreenPrintf("Change the system language and inspect the XMB title.\n");
    sceKernelSleepThread();
    return 0;
}
