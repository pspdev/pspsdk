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

The checks also cover newlib formatting functions and `abort()` in user PRXs
linked without startup files. The SDK supplies a weak `_exit()` fallback for
these modules. It traps if called, rather than assuming ownership of the
application or its runtime. Modules requiring a different termination policy
must provide their own strong `_exit()` implementation. Standard ELF and PRX
applications retain their startup-provided implementation. This fallback does
not initialize newlib or make its functions safe to use without initialization.

Run `sh check-build-systems.sh` with CMake and the PSP toolchain on PATH to
exercise the same formatting probe using `add_prx_module()` and
`build_prx.mak`. CI runs both checks; the generated PRXs are link probes,
not runnable samples.

The additional source files are isolated link probes, not applications
intended to run on the PSP. In particular, the pthread probe supplies a stub
`pthread_init()` to exercise the SDK hook without initializing a runtime.
