#include <stdlib.h>

/* A strong application-provided exit must override the minimal fallback. */
void exit(int status)
{
    (void)status;
    for (;;)
        ;
}
