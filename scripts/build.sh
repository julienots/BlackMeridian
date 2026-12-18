#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export XSDK_ROOT=${XSDK_ROOT:-"$PWD/.deps/xsdk"}
export PREFIX=${PREFIX:-"$PWD/.deps/toolchain"}
export WORK=${WORK:-"$PWD/.deps/toolchain-work"}
export JOBS=${JOBS:-2}
scripts/sdk.sh
case "${1:-}" in
    toolchain)
        if [[ ! -f "$PREFIX/.xsdk-verified" ]]; then
            if ! CFLAGS="-O0 -g0" CXXFLAGS="-O0 -g0" bash "$XSDK_ROOT/tools/toolchain/build.sh"; then
                for file in "$WORK"/logs/*.log; do
                    echo "---- $file"
                    tail -n 16 "$file"
                done
                exit 1
            fi
            touch "$PREFIX/.xsdk-verified"
        fi
        "$PREFIX/bin/powerpc-xsdk-elf-g++" --version
        test "$("$PREFIX/bin/powerpc-xsdk-elf-g++" -dumpmachine)" = powerpc-xsdk-elf
        ;;
    pc)
        cmake -S . -B build/pc -G Ninja -DXSDK_ROOT="$XSDK_ROOT" -DCMAKE_BUILD_TYPE=Debug
        cmake --build build/pc -j "$JOBS"
        ctest --test-dir build/pc --output-on-failure -V
        ;;
    xbox)
        make -C "$XSDK_ROOT" -j "$JOBS" TOOLCHAIN="$PREFIX/bin/powerpc-xsdk-elf-" build/libxsdk.a build/host/libxsc.so
        cmake -S . -B build/xbox -G Ninja -DCMAKE_TOOLCHAIN_FILE="$XSDK_ROOT/cmake/xsdk.cmake" \
            -DXSDK_TOOLCHAIN="$PREFIX" -DXSDK_GLSLANG="$(command -v glslangValidator)" -DCMAKE_BUILD_TYPE=RelWithDebInfo
        cmake --build build/xbox -j "$JOBS" --clean-first
        python3 scripts/verify_xex.py build/xbox/meridian.xex
        python3 scripts/package.py "$XSDK_ROOT"
        ;;
    *) echo "usage: scripts/build.sh {pc|toolchain|xbox}" >&2; exit 2 ;;
esac
