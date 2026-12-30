# PARAM.SFO customization sample

Build using the PSPDEV CMake toolchain:

```sh
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$PSPDEV/psp/share/pspdev.cmake"
cmake --build build
```

Copy `build/EBOOT.PBP` to a directory under `PSP/GAME` on your PSP.
Check the title in the XMB with the system language set to English (fallback),
Japanese, French and Spanish. The Information screen should display version
`01.00` (`APP_VER`), independent of `DISC_VERSION` (`1.01`).
The sample requests firmware 6.60, so use a compatible system.

`unpack-pbp build/EBOOT.PBP` extracts the embedded PARAM.SFO for inspection.
