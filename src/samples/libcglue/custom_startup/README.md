# Custom startup

This user-mode PRX supplies its own `module_start()` and disables newlib
initialization with `PSP_DISABLE_NEWLIB()`. It does not link the SDK's
`crt0`, define `_exit()` or `_fini()`, or use newlib's exit dispatcher.
It creates a native PSP thread, displays a message, and exits through
`sceKernelExitGame()` when CROSS is pressed.

Run `make` from the installed sample (or `make -f Makefile.sample` from
the SDK source tree), copy the generated EBOOT.PBP to the PSP, and run it.
The normal build also runs link checks covering C and C++, custom startup
and termination hooks, normal and minimal ELF/PRX startup, and the standalone
pthread initialization hook. Run `make check` to repeat just the link checks.

The additional source files are isolated link probes, not applications
intended to run on the PSP. In particular, the pthread probe supplies a stub
`pthread_init()` to exercise the SDK hook without initializing a runtime.
