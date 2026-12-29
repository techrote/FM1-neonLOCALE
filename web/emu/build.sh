#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build LOCAL for the browser as build/web/local.wasm.
# Requires Clang with the wasm32 target and wasm-ld.
#   sh web/emu/build.sh local
set -eu
cd "$(dirname "$0")/../.."
CLANG=${CLANG:-$( [ -x /usr/local/opt/llvm@22/bin/clang ] && echo /usr/local/opt/llvm@22/bin/clang || echo clang )}
WASM_LD=${WASM_LD:-$( [ -x /usr/local/opt/lld@22/bin/wasm-ld ] && echo /usr/local/opt/lld@22/bin/wasm-ld || echo wasm-ld )}
JOBS=${BR_DSP_JOBS:-4}
OUT=build/web
OBJ=$OUT/obj
mkdir -p "$OBJ"
export CLANG OBJ
COMMON="--target=wasm32 -O2 -ffreestanding -fbuiltin -fno-math-errno -nostdlib -mbulk-memory -msign-ext -mnontrapping-fptoint -w -isystem web/emu/libc/include"
export COMMON

# Host flags and definitions for the instrument builds.
FLAGS="-std=c11 -fwrapv -DBR_ENABLE_PLAITS=1 -DFM1_NATIVE_OUTPUT_32K=0 -DFM1_NATIVE_OUTPUT_48K=0
 -DBR_AUDIO_INTERNAL_BLOCK160=0 -DBR_AUDIO_INTERNAL_BLOCK256=1 -DPLAITS_INTERNAL_SAMPLE_RATE=44100
 -DFM1_PLAITS_SOURCE_RATE_32K=0 -DFM1_PLAITS_SOURCE_RATE_44100=1 -DFM1_PLAITS_SOURCE_RATE_38400=0
 -DFM1_PLAITS_SOURCE_RATE_48000=0 -DFM1_PLAITS_SRC_LAGRANGE4=0 -DFM1_PLAITS_SRC_FLOAT_PHASE_FRACTION=0
 -DFM1_PLAITS_PHASE_LUT=0 -DBR_FX_RATE_SIGNED_441_RECIP=0 -DBR_FX_TAPE_WOW_DELTA_LUT=0
 -DBR_AUDIO_FOREGROUND_FIXED8_PLAN=0 -DRV2_LINE_STRUCT=1 -DBR_MODEL_MOD=1 -Ifirmware/src -Ifirmware/gen"

"$CLANG" $COMMON -std=c11 -c web/emu/libc/libc.c -o "$OBJ/libc.o"
target=local
ENTRY=web/signe/engine.c
OUTPUT=local.wasm
export PRODUCT="-DBR_CAP_POLY=1 -DSIGNE_HOST=1 -DPLAITS_SIGNE_VOICES=1"
mkdir -p "$OBJ/$target"
{
            for src in firmware/plaits/plaits_c_api.cc firmware/plaits_kit/plaits_kit_c_api.cc \
                $(find firmware/plaits/upstream/plaits firmware/plaits/upstream/stmlib -name '*.cc' -type f | sort); do
                rel=${src#firmware/plaits/}
                rel=${rel#firmware/plaits_kit/}
                echo "$src $OBJ/$target/dsp_plaits_$(printf '%s' "$rel" | tr '/' '_').o"
            done
        } | xargs -L 1 -P "$JOBS" sh -c '
            src=$1; obj=$2
                exec "$CLANG" $COMMON $PRODUCT -x c++ -std=c++14 -DTEST -ffp-contract=off -fno-exceptions -fno-rtti \
                    -fno-threadsafe-statics -Dstmlib=plaits_stmlib \
                    -Ifirmware/plaits -Ifirmware/src -Ifirmware/plaits/upstream -c "$src" -o "$obj"
        ' _
    # shellcheck disable=SC2086
    "$CLANG" $COMMON $FLAGS $PRODUCT -c firmware/src/audio_fixed8_plan_unit.c -o "$OBJ/planner-$target.o"
    # shellcheck disable=SC2086
    "$CLANG" $COMMON $FLAGS $PRODUCT -c "$ENTRY" -o "$OBJ/emu-$target.o"
    "$WASM_LD" --no-entry --gc-sections --strip-all --import-undefined --export=__wasm_call_ctors \
        -z stack-size=1048576 "$OBJ/emu-$target.o" "$OBJ/planner-$target.o" "$OBJ/$target"/dsp_*.o "$OBJ/libc.o" \
        -o "$OUT/$OUTPUT"
    ls -l "$OUT/$OUTPUT"
