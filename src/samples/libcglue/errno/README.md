# libcglue errno regression

Build with `make -f Makefile.sample` in the source tree (or `make` in the
installed sample), then launch the EBOOT on PSP or PPSSPP. The screen reports
the number of checks and failures. The result is also written to
`ms0:/pspsdk-errno-results.txt` when the Memory Stick is available. Exit with
the emulator or the PSP HOME menu.

Linker wrappers inject `sceIoLseek()` results for a synthetic file descriptor,
so the error reported in issue #414 can be reproduced without suspending the
console or modifying a file. The sample covers POSIX errno mapping, unknown
firmware failures, successful offsets, 64-bit offset overflow and buffered
`fseek()` error propagation.
