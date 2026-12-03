#!/bin/bash
# Build the example with clang/ld.lld and, when NXP GCC is there, with GCC,
# then check both images with e200_image_check.py: smoke (pre-flash) on each,
# and the startup and opcode comparisons.
#
# Usage: plans/tools/e200_image_example/run.sh [OUT_DIR] [BUILD_DIR]
#   OUT_DIR    where the images go (default: a new temporary directory)
#   BUILD_DIR  LLVM build with clang, lld and the LLVM binutils
#              (default: build-e200)
# NXP GCC is a differential oracle only. GCC_BIN names its bin directory
# (default: S32DS/build_tools/powerpc-eabivle-4_9/bin); without it only the
# LLVM image is built and checked.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
OUT=${1:-$(mktemp -d)}
BUILD=$(cd "${2:-$ROOT/build-e200}" && pwd)
GCC_BIN=${GCC_BIN:-$ROOT/S32DS/build_tools/powerpc-eabivle-4_9/bin}
CHECK=(python3 "$HERE/../e200_image_check.py" --llvm-bin "$BUILD/bin"
       --mcpu=e200z4)
CFLAGS=(-mcpu=e200z4 -mvle -O2 -ffreestanding)
REGIONS=(--flash flash=0x00FC0000:256K --ram ram=0x40000000:64K)
status=0

build() { # NAME CC [CC_ARGS...]: $OUT/NAME/NAME.{elf,map}
  local dir=$OUT/$1; shift
  local name=${dir##*/}
  mkdir -p "$dir"
  "$@" "${CFLAGS[@]}" -c "$HERE/startup.S" -o "$dir/startup.o" &&
  "$@" "${CFLAGS[@]}" -c "$HERE/main.c" -o "$dir/main.o" &&
  "$@" "${CFLAGS[@]}" -nostdlib -nostartfiles -T "$HERE/link.ld" \
    "$dir/startup.o" "$dir/main.o" -Wl,-Map="$dir/$name.map" \
    -o "$dir/$name.elf"
}

build llvm "$BUILD/bin/clang" --target=powerpc-unknown-eabi || exit 1
"${CHECK[@]}" smoke "$OUT/llvm/llvm.elf" --map "$OUT/llvm/llvm.map" \
  "${REGIONS[@]}" --write-hex "$OUT/llvm/llvm.hex" || status=1

if [ -x "$GCC_BIN/powerpc-eabivle-gcc" ]; then
  build gcc "$GCC_BIN/powerpc-eabivle-gcc" || exit 1
  "${CHECK[@]}" smoke "$OUT/gcc/gcc.elf" --map "$OUT/gcc/gcc.map" \
    "${REGIONS[@]}" --write-hex "$OUT/gcc/gcc.hex" || status=1
  "${CHECK[@]}" startup "$OUT/gcc/gcc.elf" "$OUT/gcc/gcc.map" \
    "$OUT/llvm/llvm.elf" "$OUT/llvm/llvm.map" || status=1
  "${CHECK[@]}" opcodes "$OUT/gcc/gcc.elf" "$OUT/llvm/llvm.elf" \
    --top 20 || status=1
else
  echo "note: no NXP GCC in $GCC_BIN; checked the LLVM image only"
fi
echo "images in $OUT"
exit $status
