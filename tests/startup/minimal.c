#include <stdlib.h>
#include <unistd.h>
#include <pspmoduleinfo.h>

PSP_DISABLE_NEWLIB()

#if defined(CUSTOM_PRX)
PSP_MODULE_INFO("startup_custom", PSP_MODULE_KERNEL, 1, 0);

#ifdef __cplusplus
extern "C"
#endif
int module_start(void)
#elif defined(CUSTOM_STARTUP)
#ifdef __cplusplus
extern "C"
#endif
int _start(void)
#else
PSP_MODULE_INFO("startup_minimal", PSP_MODULE_USER, 1, 0);

int main(void)
#endif
{
#ifdef CALL_EXIT
    exit(7);
#else
    return 0;
#endif
}
