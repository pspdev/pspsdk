/* Isolate the actual SDK hook without bringing in a C runtime or crt0. */
void __libpthreadglue_init(void);

int pthread_init(void)
{
    return 1;
}

int _start(void)
{
    __libpthreadglue_init();
    return 0;
}
