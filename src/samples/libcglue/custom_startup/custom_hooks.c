/* A custom startup can provide its own finalizer and termination hooks. */
void _fini(void)
{
}

void _exit(int status)
{
    (void)status;
    for (;;)
        ;
}
