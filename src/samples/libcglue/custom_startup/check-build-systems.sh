#!/bin/sh
set -eu

src=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' 0

# Use the actual SDK build helpers, including out-of-tree .exp generation.
cmake -S "$src" -B "$tmp/cmake" \
    -DCMAKE_TOOLCHAIN_FILE="$PSPDEV/psp/share/pspdev.cmake"
cmake --build "$tmp/cmake"

mkdir "$tmp/make"
cp "$src/formatted.c" "$src/formatted_exports.exp" \
    "$src/Makefile.formatted" "$tmp/make/"
make -C "$tmp/make" -f Makefile.formatted

for elf in "$tmp/cmake/formatted_prx" "$tmp/make/formatted_prx.elf"; do
    psp-nm --defined-only "$elf" | grep -Eq ' W _exit$'
    psp-nm --defined-only "$elf" | grep -Eq ' T module_start$'
    if psp-nm "$elf" | grep -Eq ' [[:alpha:]] (_start|__libcglue_init)$'; then
        echo "Unexpected standard startup in $elf" >&2
        exit 1
    fi
done
test -s "$tmp/cmake/formatted_prx.prx"
test -s "$tmp/make/formatted_prx.prx"
echo "Custom PRX build system checks passed"
