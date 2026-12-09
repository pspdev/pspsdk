#!/bin/sh
set -eu

src=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
sdk=${PSPSDK:-$(psp-config --pspsdk-path)}
startup=${PSP_STARTUP_DIR:-$(dirname "$(psp-gcc -print-file-name=crt0.o)")}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' 0

check_symbol()
{
    psp-nm "$1" | grep -Eq " [$2] $3$" || {
        echo "Expected symbol $3 (type $2) in $1" >&2
        exit 1
    }
}

check_absent()
{
    if psp-nm "$1" | grep -Eq " [[:alpha:]] $2$"; then
        echo "Unexpected symbol $2 in $1" >&2
        exit 1
    fi
}

if [ "$#" -gt 0 ]; then
    check_symbol "$1" T module_start
    check_absent "$1" __call_exitprocs
    if psp-nm --defined-only "$1" | grep -Eq ' [[:alpha:]] (_exit|_fini)$'; then
        echo "Unexpected startup implementation in $1" >&2
        exit 1
    fi
fi

for mode in c cxx cxx-no-exceptions; do
    case "$mode" in
        c) compiler=psp-gcc; set -- -x c ;;
        cxx) compiler=psp-g++; set -- -x c++ ;;
        cxx-no-exceptions) compiler=psp-g++; set -- -x c++ -fno-exceptions -fno-rtti ;;
    esac

    # No crt0 and no default libraries: the macro alone must be linkable.
    "$compiler" "$@" -O2 -Wall -Werror -I"$sdk/include" \
        -DCUSTOM_STARTUP -nostdlib -Wl,-e,_start \
        "$src/minimal.c" -o "$tmp/no-crt.elf"
    check_symbol "$tmp/no-crt.elf" T _start
    check_absent "$tmp/no-crt.elf" _exit
    check_absent "$tmp/no-crt.elf" _fini
    check_absent "$tmp/no-crt.elf" __gxx_personality_v0

    # Custom startup with the default libraries must also link.
    "$compiler" "$@" -O2 -Wall -Werror -I"$sdk/include" \
        -L"$sdk/lib" -DCUSTOM_STARTUP -nostartfiles -Wl,-e,_start \
        "$src/minimal.c" -o "$tmp/custom-start.elf"

    # Kernel PRX with its own module_start, no crt0, no default libraries.
    "$compiler" "$@" -O2 -Wall -Werror -I"$sdk/include" \
        -DCUSTOM_PRX -nostdlib -Wl,-q,-T"$sdk/lib/linkfile.prx" \
        "$src/minimal.c" -x none "$sdk/lib/prxexports.o" -L"$sdk/lib" -lpspmodinfo \
        -o "$tmp/custom-prx.elf"
    check_symbol "$tmp/custom-prx.elf" T module_start
    psp-prxgen "$tmp/custom-prx.elf" "$tmp/custom.prx"

    # Explicit minimal exit with custom termination hooks.
    psp-gcc -O2 -c "$src/custom_hooks.c" -o "$tmp/custom-hooks.o"
    "$compiler" "$@" -O2 -Wall -Werror -I"$sdk/include" \
        -DCUSTOM_STARTUP -DCALL_EXIT -nostdlib -Wl,-e,_start \
        "$src/minimal.c" -x none "$tmp/custom-hooks.o" \
        -o "$tmp/custom-hooks.elf"
    check_symbol "$tmp/custom-hooks.elf" W exit
    check_symbol "$tmp/custom-hooks.elf" T _exit
    check_symbol "$tmp/custom-hooks.elf" T _fini

    # An application can supply its own strong exit in another object.
    psp-gcc -O2 -c "$src/custom_exit.c" -o "$tmp/custom-exit.o"
    "$compiler" "$@" -O2 -Wall -Werror -I"$sdk/include" \
        -DCUSTOM_STARTUP -DCALL_EXIT -nostdlib -Wl,-e,_start \
        "$src/minimal.c" -x none "$tmp/custom-exit.o" \
        -o "$tmp/custom-exit.elf"
    check_symbol "$tmp/custom-exit.elf" T exit
    check_absent "$tmp/custom-exit.elf" _exit

    # Standard startup must retain both the minimal and full exit paths.
    "$compiler" "$@" -O2 -Wall -Werror -I"$sdk/include" \
        -B"$startup/" -L"$sdk/lib" -DCALL_EXIT \
        "$src/minimal.c" -o "$tmp/minimal-elf.elf"
    "$compiler" "$@" -O2 -Wall -Werror -I"$sdk/include" \
        -B"$startup/" -L"$sdk/lib" "$src/normal.c" -o "$tmp/normal-elf.elf"

    "$compiler" "$@" -O2 -Wall -Werror -I"$sdk/include" \
        -B"$startup/" -L"$sdk/lib" -specs="$sdk/lib/prxspecs" \
        -Wl,-q,-T"$sdk/lib/linkfile.prx" -DCALL_EXIT \
        "$src/minimal.c" -x none "$sdk/lib/prxexports.o" \
        -o "$tmp/minimal-prx.elf"
    "$compiler" "$@" -O2 -Wall -Werror -I"$sdk/include" \
        -B"$startup/" -L"$sdk/lib" -specs="$sdk/lib/prxspecs" \
        -Wl,-q,-T"$sdk/lib/linkfile.prx" \
        "$src/normal.c" -x none "$sdk/lib/prxexports.o" \
        -o "$tmp/normal-prx.elf"

    for format in elf prx; do
        check_symbol "$tmp/minimal-$format.elf" W exit
        check_symbol "$tmp/minimal-$format.elf" T _exit
        check_absent "$tmp/minimal-$format.elf" __call_exitprocs
        check_symbol "$tmp/normal-$format.elf" T exit
        check_symbol "$tmp/normal-$format.elf" T _exit
        check_symbol "$tmp/normal-$format.elf" T __call_exitprocs
    done
    for runtime in minimal normal; do
        psp-fixup-imports "$tmp/$runtime-prx.elf"
        psp-prxgen "$tmp/$runtime-prx.elf" "$tmp/$runtime.prx"
    done
done

# Newlib may require _exit even if a custom PRX never calls exit itself.
# Test each function independently, so abort cannot mask a stdio regression.
for function in SNPRINTF VSNPRINTF PRINTF FPRINTF DEBUG_PRINTF ABORT; do
    set --
    if [ "$function" = DEBUG_PRINTF ]; then
        set -- -lpspdebug -lpspdisplay -lpspge
    fi
    psp-gcc -O2 -Wall -Werror -I"$sdk/include" -L"$sdk/lib" \
        -DPROBE_$function -nostartfiles -Wl,-q,-T"$sdk/lib/linkfile.prx" \
        "$src/formatted.c" "$sdk/lib/prxexports.o" "$@" -o "$tmp/formatted.elf"
    check_symbol "$tmp/formatted.elf" T module_start
    check_symbol "$tmp/formatted.elf" W _exit
    check_absent "$tmp/formatted.elf" _start
    check_absent "$tmp/formatted.elf" __libcglue_init
    psp-fixup-imports "$tmp/formatted.elf"
    psp-prxgen "$tmp/formatted.elf" "$tmp/formatted.prx"
done

psp-g++ -x c++ -O2 -Wall -Werror -I"$sdk/include" -L"$sdk/lib" \
    -DPROBE_SNPRINTF -nostartfiles -Wl,-q,-T"$sdk/lib/linkfile.prx" \
    "$src/formatted.c" -x none "$sdk/lib/prxexports.o" -o "$tmp/formatted-cxx.elf"
check_symbol "$tmp/formatted-cxx.elf" W _exit
check_symbol "$tmp/formatted-cxx.elf" T module_start
check_absent "$tmp/formatted-cxx.elf" _start

# A strong application hook in a separate object wins over the fallback.
psp-gcc -O2 -Wall -Werror -I"$sdk/include" -L"$sdk/lib" \
    -DPROBE_SNPRINTF -nostartfiles -Wl,-q,-T"$sdk/lib/linkfile.prx" \
    "$src/formatted.c" "$src/custom_hooks.c" "$sdk/lib/prxexports.o" \
    -o "$tmp/formatted-custom.elf"
check_symbol "$tmp/formatted-custom.elf" T _exit
check_absent "$tmp/formatted-custom.elf" __libcglue_init

# The fallback itself must not depend on runtime teardown or kernel imports.
psp-ar p "$sdk/lib/libcglue.a" _exit.o > "$tmp/fallback.o"
check_symbol "$tmp/fallback.o" W _exit
if [ -n "$(psp-nm -u "$tmp/fallback.o")" ]; then
    echo "Unexpected dependencies in fallback _exit" >&2
    exit 1
fi

# Pull the real SDK pthread initialization hook from its static archive.
# A stub pthread_init isolates the startup dependency under test.
psp-gcc -O2 -Wall -Werror -nostdlib -Wl,-e,_start \
    "$src/pthread.c" -L"$sdk/lib" -lcglue -o "$tmp/pthread.elf"
check_symbol "$tmp/pthread.elf" W __libpthreadglue_init
check_absent "$tmp/pthread.elf" _exit

echo "Startup link regression tests passed"
