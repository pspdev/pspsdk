# Formatted PRX

A user-mode PRX with its own `module_start()` and no SDK startup files.
It formats a string with `snprintf()` and displays the result and PASS or
FAIL using `pspDebugScreenPrintf()`. Neither an application-defined `_exit()`
nor kernel libraries are needed to link this example.

Build with `make` (or `make -f Makefile.sample` in the SDK source tree),
or use `psp-cmake -S . -B build` followed by `cmake --build build`.
Load the resulting `formatted.prx` in PPSSPP or a PSP module loader. The
example draws to the debug screen and returns from `module_start()` without
exiting the host application.

The weak `_exit()` fallback traps if invoked. Modules that need a different
termination policy must supply their own strong `_exit()`. This example does
not initialize the full newlib runtime.
