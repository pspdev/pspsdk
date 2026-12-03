#include <stdlib.h>
#include <pspmoduleinfo.h>

PSP_MODULE_INFO("startup_normal", PSP_MODULE_USER, 1, 0);

static void cleanup(void)
{
}

int main(void)
{
    if (atexit(cleanup) != 0)
        return 1;
    exit(0);
}
