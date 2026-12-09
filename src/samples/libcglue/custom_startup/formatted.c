/* Link-only probes for newlib functions in a user PRX without crt0. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <pspuser.h>
#ifdef PROBE_DEBUG_PRINTF
#include <pspdebug.h>
#endif

PSP_MODULE_INFO("startup_formatted", PSP_MODULE_USER, 1, 0);

#ifdef PROBE_VSNPRINTF
static int format(char *buf, size_t size, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int result = vsnprintf(buf, size, fmt, ap);
    va_end(ap);
    return result;
}
#endif

#ifdef __cplusplus
extern "C"
#endif
int module_start(SceSize args, void *argp)
{
    (void)argp;
#if defined(PROBE_PRINTF)
    return printf("%u", (unsigned)args);
#elif defined(PROBE_FPRINTF)
    return fprintf(stderr, "%u", (unsigned)args);
#elif defined(PROBE_DEBUG_PRINTF)
    pspDebugScreenPrintf("%u", (unsigned)args);
    return 0;
#elif defined(PROBE_ABORT)
    (void)args;
    abort();
#elif defined(PROBE_VSNPRINTF)
    char buf[32];
    return format(buf, sizeof(buf), "%u", (unsigned)args);
#else
    char buf[32];
    return snprintf(buf, sizeof(buf), "%u", (unsigned)args);
#endif
}
