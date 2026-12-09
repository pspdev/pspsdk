# libcglue directory regression

Build with `make -f Makefile.sample` in the source tree (or `make` in the
installed sample) against the updated PSPSDK. Run the EBOOT on a PSP or
PPSSPP. The result is displayed and written to
`ms0:/pspsdk-directory-results.txt` if available.

Linker wrappers provide deterministic directory entries and firmware failures.
The checks cover invalid descriptors, undersized buffers, record metadata,
long-name termination, native structure initialization, EOF, seek failures,
handle preservation, and newlib readdir/rewinddir. A read-only native listing
of ms0:/PSP is also attempted; it is skipped if that directory is unavailable.

The private FAT output is optional and is deliberately not requested by
libcglue. The SDK header documents its version-dependent layout; this sample
does not change the process's compiled SDK version.
