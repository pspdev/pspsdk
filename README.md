# PSP Software Development Kit

[![CI](https://img.shields.io/github/actions/workflow/status/pspdev/pspsdk/.github/workflows/compilation.yml?branch=master&style=for-the-badge&logo=github&label=CI)](https://github.com/pspdev/pspsdk/actions?query=workflow:CI) [![CI-Docker](https://img.shields.io/github/actions/workflow/status/pspdev/pspsdk/.github/workflows/docker.yml?branch=master&style=for-the-badge&logo=github&label=CI-Docker)](https://github.com/pspdev/pspsdk/actions?query=workflow:CI-Docker)

[https://pspdev.github.io/](https://pspdev.github.io/)

## Introduction

PSPSDK is a collection of open source libraries and tools written for Sony's Playstation Portable (PSP) gaming console. It is part of the [PSPDEV SDK](https://pspdev.github.io/).

## Features

### PSPSDK provides a full set of libraries for creating PSP software:

* Stub libraries and headers for interfacing with the PSP operating system,
  ranging from threading libraries, file io, display driver and wifi networking.
* Basic runtime support (crt0) for executables and libraries.
* A libcglue library for fulfill newlib system call requirements.
* Support code for linking with the full Standard C Library provided with the
  PSPDEV toolchain.
* An implementation of the libGU graphics library. libGU provides an interface
  to the 2D and 3D hardware acceleration features found in the PSP's Graphic
  Engine.
* An implementation of the libGUM library. libGUM provides an interface for
  manipulating matrices for use in 3D software.
* A simple audio library that can be used to play back PCM audio streams.
* Support for building static executables and PRX files (relocatable modules).

### PSPSDK also includes several tools to assist in building PSP software:

* `bin2c`, `bin2o`, and `bin2s` for converting binary files into C source, object
  files, and assembler source files, respectively.
* `mksfo` and `mksfoex` for creating PARAM.SFO files.
* `pack-pbp` and `unpack-pbp` for adding and removing files from EBOOT.PBP.
* `psp-config` for locating PSPDEV tools and libraries.
* `psp-prxgen` for converting specially made ELFs to PRX files.
* `psp-build-exports` for creating export tables
* `psp-fixup-imports` for fixing up import tables post-linking to remove unused
  functions from the executable.

Documentation for the libraries are also provided, and can be found in the
`doc/` directory of the PSPSDK source and binary distributions.

A library for Make (`build.mak`) is also included to provide an easy way to build
simple programs and libraries. See any PSPSDK sample program for details on how
`build.mak` is used.

### Customizing PARAM.SFO with CMake

The PSPDEV CMake toolchain provides `create_pbp_file()`, which packages a
PSP executable into an EBOOT.PBP (or PBOOT.PBP). For example:

```cmake
create_pbp_file(
  TARGET my_game
  TITLE "My game"
  VERSION "01.30"
  DISC_VERSION "1.02"
  CATEGORY MG
  PARENTAL_LEVEL 1
  PSP_SYSTEM_VER "6.60"
  MEMSIZE 1
  TITLE_2 "Mon jeu"
  TITLE_3 "Mi juego"
)
```

In addition to the packaging options, the following optional metadata arguments
are accepted:

| Argument | PARAM.SFO type | Default when omitted |
| --- | --- | --- |
| `ATTRIBUTE` | DWORD | Absent |
| `BOOTABLE` | DWORD | 1 |
| `CATEGORY` | String | MG |
| `DISC_ID` | String | UCJS10041 |
| `DISC_NUMBER`, `DISC_TOTAL` | DWORD | Absent |
| `DISC_VERSION` | String | 1.00 |
| `DRIVER_PATH` | String | Absent |
| `HRKGMP_VER` | DWORD | Absent |
| `PARENTAL_LEVEL` | DWORD | 1 |
| `PBOOT_TITLE` | String | TITLE for PBOOT; otherwise absent |
| `PSP_SYSTEM_VER` | String | 1.00 |
| `REGION` | DWORD | 0x8000 |
| `TITLE_0` through `TITLE_11` | String | Absent |
| `UPDATER_VER` | String | Absent |
| `USE_USB` | DWORD | Absent |
| `MEMSIZE` | DWORD | 2 |
| `EFAWARE` | DWORD | Absent |

`VERSION` continues to set `APP_VER` (empty by default), not `DISC_VERSION`.
`TITLE` remains the default/fallback title. The localized suffix corresponds
to the PSP system language: 0 Japanese, 1 English, 2 French, 3 Spanish,
4 German, 5 Italian, 6 Dutch, 7 Portuguese, 8 Russian, 9 Korean, 10 Traditional
Chinese and 11 Simplified Chinese. Use `TITLE_3` for Spanish, for example.
The zero-padded alias `TITLE_03` is also accepted by CMake, but the generated
SFO uses the PSP firmware spelling `TITLE_3`. Do not specify both spellings
for the same language.

DWORD values are unsigned 32-bit integers (decimal, hexadecimal with `0x`,
or octal with a leading zero); explicit zero is not treated as omission.
Strings use UTF-8. Quote values containing spaces. The supported metadata
string limits, including the terminating NUL, are 4 bytes for `CATEGORY`,
16 for `DISC_ID`, 8 for `DISC_VERSION`, `PSP_SYSTEM_VER` and `UPDATER_VER`,
64 for `DRIVER_PATH`, and 128 for `TITLE`, `PBOOT_TITLE` and localized titles.
The SFO writer stores the used byte length and rounds the allocated length up
to four-byte alignment. The values of less-documented fields such as
`HRKGMP_VER` are written as supplied; generation does not guarantee that a
given firmware or content category will use or accept every combination.

The existing `SFO_PATH` option takes precedence over generated metadata and
packages the supplied file unchanged.

For standalone generation or Make-based projects, use `mksfoex -d NAME=VALUE`
for DWORDs and `-s NAME=VALUE` for strings (e.g. in `SFOFLAGS` with
`build.mak`). Use the unpadded PSP language keys when calling `mksfoex`
directly. The legacy `mksfo` tool still generates its fixed default template.
See the [PARAM.SFO sample](src/samples/template/param_sfo) and the PSP
[PBP format reference](https://www.psdevwiki.com/ps3/PBP#PARAM.SFO) and
[localized PSF keys](https://hitmen.c02.at/files/yapspd/psp_doc/chap26.html).

## Installation

See [https://pspdev.github.io/](https://pspdev.github.io/installation.html) for instructions on how to easily install PSPSDK along with other tools provided in the PSPDEV SDK.

## Installation from source

### Requirements

To use PSPSDK you must have the following software installed:

* [PSPDEV Toolchain](https://github.com/pspdev/psptoolchain-allegrex)
* [GNU Make](http://www.gnu.org/software/make/)
* [Git client](https://git-scm.com/downloads)
* [GNU autoconf](http://www.gnu.org/software/autoconf/) and [automake](http://sourceware.org/automake/)(GNU Autotools)
* [Zlib development libraries and headers](https://www.zlib.net/)

The following packages are not required to build PSPSDK, but are used to build
documentation:

* [Doxygen](http://doxygen.nl/)
* [Graphviz](http://www.graphviz.org/)

### Building

PSPSDK can be found in the Git repository located at
https://github.com/pspdev/pspsdk. You can do the following command to download PSPSDK:

```bash
git clone https://github.com/pspdev/pspsdk.git
```

Once you've downloaded PSPSDK, run the following command from the pspsdk directory to
create the configure script and support files (you must have `autoconf` and
`automake` installed):

```bash
./bootstrap
```

PSPSDK uses the GNU autotools (`autoconf` and `automake`) for its build system. To
install PSPSDK, run the following commands:

```bash
./configure
make
make doxygen-doc
make install
```

> [!NOTE]
> If you haven't installed Doxygen or don't want to build the library documentation, you can skip the `make doxygen-doc` command.

> [!TIP]
> You can use `build-and-install.sh` script for convenience.

## Notes

* By default PSPSDK will install into the directory where the PSPDEV toolchain
  is installed. If you decide to install PSPSDK somewhere else then you must
  define a PSPSDK environment variable that points to your alternate directory.
  The psp-config build utility will look for PSPSDK in the location specified in
  the PSPSDK environment variable first, or use its own location to determine
  where PSPSDK is installed.

* The Makefile templates provided by the sample code are designed for building a
  single executable or a library, but not both. If you plan on using these
  templates in your project to build both libraries and executables be aware
  that you will have to structure your project so that each library and
  executable are built in a seperate directory.

## Bugs

If you find a bug in PSPSDK, open an issue at https://github.com/pspdev/pspsdk/issues. If possible, include any
code or documentation that can be used by the PSPSDK developers to recreate the
bug.

## License

PSPSDK is distributed under a [BSD-compatible license](https://github.com/pspdev/pspsdk/blob/master/LICENSE), with the exception of the
files located in `tools/PrxEncrypter`. The files located in the `tools/PrxEncrypter`
directory are subject to the terms of the GNU General Public License version 3.
See the `LICENSE` files for more information.

## Resources

### Official Source Documentation

This is generated automatically from the repository `master` branch:
https://pspdev.github.io/pspsdk/

### Additional Documentation

Here are links to additional community made documentation for contributors to the PSPSDK, mostly on the PSP hardware:

 - [PSP Allegrex documentation](https://pspdev.github.io/vfpu-docs/):
   Non-official documentation on the PSP CPU and VFPU.
 - [Unofficial PSP docs](https://uofw.github.io/upspd/docs/): A collection of docs
   from different authors and sources, covering more specific topics.
 - [Yet Another PSP Documentation](http://hitmen.c02.at/files/yapspd/): A very
   detailed hardware documentation, including software interfaces.

### Discord

You can find PSPDEV Maintainers over at https://discord.gg/bePrj9W in the `#psp-toolchain` channel :)

### Code of Conduct

We're all here to build software and have fun with our PSPs, and everyone deserves to be able to do that without fear of harassment.

Please follow our [Code of Conduct](CODE_OF_CONDUCT.md), and we encourage you to contact the PSPDEV Maintainers if you think something isn't right.

## Thanks

The PSPSDK developers wish to thank all the people who have contributed bug
fixes, ideas and support for the project. Also big thanks to nem for kicking off
PSP development with all his work, the original imports system is based on his
work in the hello world demo.
