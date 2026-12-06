# libcglue select regression

Build with `make -f Makefile.sample` (or `make` in the installed sample) and
run the EBOOT on a PSP or PPSSPP. The result appears on screen and is written
to `ms0:/pspsdk-select-results.txt` if the Memory Stick is available.

Linker wrappers model the firmware's 256-bit socket bitmap and inject native
socket IDs independently of libc descriptors. No network connection is needed.
The checks cover IDs across every bitmap boundary, read/write/exception sets,
readiness counts, caller guards, zero timeout, repeated polling, invalid
descriptor limits, and immediate error propagation (issue #401).
