/*
 * PSP Software Development Kit - https://github.com/pspdev
 * -----------------------------------------------------------------------
 * Licensed under the BSD license, see LICENSE in PSPSDK root for details.
 */

#include <pspuser.h>
#include <pspdebug.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("Formatted PRX", PSP_MODULE_USER, 1, 0);

int module_start(SceSize args, void *argp)
{
    (void)args;
    (void)argp;

    char buffer[32] = {0};
    const char expected[] = "Value: 42";
    int length = snprintf(buffer, sizeof(buffer), "Value: %d", 42);
    int passed = length == sizeof(expected) - 1 && strcmp(buffer, expected) == 0;

    pspDebugScreenInit();
    pspDebugScreenPrintf("Formatted PRX without crt0\n\n%s\n%s\n",
                         buffer, passed ? "PASS" : "FAIL");
    return passed ? 0 : 1;
}
