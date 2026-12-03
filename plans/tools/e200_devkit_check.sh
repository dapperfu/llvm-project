#!/bin/bash
# Pre-flash check of DEVKIT-MPC5744P board images: build each example with
# clang/ld.lld and, when NXP GCC is there, with GCC, then check the images
# with e200_image_check.py:
#   smoke    each image: ELF, boot header, startup registers, decode for the
#            e200z4251n3 (the MPC5744P core), the linker map, and the Intel HEX and S-record files the
#            build wrote (make flash programs the ELF itself)
#   startup  the GCC image against the LLVM image, through both maps
#   opcodes  16-bit/32-bit VLE and mnemonic counts, per function
#   registers
#            the peripheral registers each function of the two images reads
#            and writes, named from the example's include/MPC5744P.h, with
#            the access widths, and each access checked against the access
#            sizes the MPC5744P Reference Manual allows
#            (mpc5744p_access_rules.tsv)
# and at the end the registers all the examples exercise (coverage).
#
# Usage: plans/tools/e200_devkit_check.sh DEVKIT_DIR [EXAMPLE...]
#   DEVKIT_DIR  a DEVKIT-Makefile checkout (TOOLCHAIN=gcc|llvm make)
#   EXAMPLE     directories under Examples/MPC5744P (default: all of them)
# Environment:
#   OUT          where to build (default: a new temporary directory). The
#                checkout is copied there, once per toolchain, so its own
#                files and outputs are not touched.
#   BUILD_DIR    LLVM build with clang, ld.lld, the LLVM binutils and the
#                e200z4 VLE compiler-rt builtins (default: build-e200)
#   GCC_BIN      NXP GCC bin directory, a differential oracle only (default:
#                S32DS/build_tools/powerpc-eabivle-4_9/bin). Without it only
#                the LLVM images are built and checked.
#   VLE_EWL_DIR  the EWL C library (default: S32DS/build_tools/e200_ewl2)
#   CHECK_ARGS   extra e200_image_check.py options, e.g. -q
# The regions are those of MPC5744P/Linker_Files/57xx_flash.ld.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
DEVKIT=$(cd "${1:?usage: $0 DEVKIT_DIR [EXAMPLE...]}" && pwd) || exit 1
shift
OUT=${OUT:-$(mktemp -d)}
BUILD=$(cd "${BUILD_DIR:-$ROOT/build-e200}" && pwd) || exit 1
GCC_BIN=${GCC_BIN:-$ROOT/S32DS/build_tools/powerpc-eabivle-4_9/bin}
export VLE_EWL_DIR=${VLE_EWL_DIR:-$ROOT/S32DS/build_tools/e200_ewl2}
CHECK=(python3 "$HERE/e200_image_check.py" --llvm-bin "$BUILD/bin"
       --mcpu=e200z4251n3 ${CHECK_ARGS:-})
REGIONS=(--flash flash_rchw=0x00FA0000:4 --flash cpu0_reset_vec=0x00FA0004:4
         --flash m_text=0x01000000:2048K --ram m_data=0x40000000:384K
         --ram local_dmem=0x50800000:64K)

TOOLCHAINS=(llvm)
[ -x "$GCC_BIN/powerpc-eabivle-gcc" ] && TOOLCHAINS=(gcc llvm)
for tc in "${TOOLCHAINS[@]}"; do
  mkdir -p "$OUT/$tc"
  tar -C "$DEVKIT" --exclude=.git -cf - . | tar -C "$OUT/$tc" -xf - ||
    exit 1
done
if [ $# -eq 0 ]; then
  set -- $(cd "$DEVKIT/Examples/MPC5744P" &&
           for d in */Makefile; do echo "${d%/Makefile}"; done)
fi

build() { # TOOLCHAIN EXAMPLE: build it in $OUT/TOOLCHAIN, log to .build.log
  local dir=$OUT/$1/Examples/MPC5744P/$2
  local env=(TOOLCHAIN=$1)
  if [ "$1" = gcc ]; then
    env+=(VLE_TOOLCHAIN_DIR="$(dirname "$GCC_BIN")")
  else
    env+=(LLVM_TOOLCHAIN_DIR="$BUILD")
  fi
  (cd "$dir" && env "${env[@]}" make clean && env "${env[@]}" make -j8) \
    > "$dir/.build.log" 2>&1
}

check() { # LABEL LOG COMMAND...: run a check, log it, print its summary
  local label=$1 log=$2; shift 2
  "$@" > "$log" 2>&1
  local st=$?
  printf '    %-12s %s\n' "$label" "$(tail -1 "$log")"
  return $st
}

status=0
summary=()
jsons=()
for ex in "$@"; do
  echo "== $ex"
  line="$ex:"
  ok=()
  for tc in "${TOOLCHAINS[@]}"; do
    dir=$OUT/$tc/Examples/MPC5744P/$ex
    if build "$tc" "$ex"; then
      ok+=("$tc")
      check "$tc smoke" "$dir/.check.smoke" "${CHECK[@]}" smoke "$dir/$ex.elf" \
        --map "$dir/$ex.map" --hex "$dir/$ex.hex" --hex "$dir/$ex.s19" \
        "${REGIONS[@]}" || {
        status=1; line+=" smoke-$tc"; }
    else
      echo "    $tc build failed: $dir/.build.log"
      status=1
      line+=" build-$tc"
    fi
  done
  l=$OUT/llvm/Examples/MPC5744P/$ex
  hdr=(--rules "$HERE/mpc5744p_access_rules.tsv")
  [ -f "$l/include/MPC5744P.h" ] && hdr+=(--header "$l/include/MPC5744P.h")
  if [ "${#ok[@]}" -eq 2 ]; then
    g=$OUT/gcc/Examples/MPC5744P/$ex
    check startup "$l/.check.startup" "${CHECK[@]}" startup "$g/$ex.elf" "$g/$ex.map" \
      "$l/$ex.elf" "$l/$ex.map" || { status=1; line+=" startup"; }
    check opcodes "$l/.check.opcodes" "${CHECK[@]}" opcodes "$g/$ex.elf" \
      "$l/$ex.elf" || { status=1; line+=" opcodes"; }
    check registers "$l/.check.registers" "${CHECK[@]}" registers \
      "$g/$ex.elf" "$l/$ex.elf" "${hdr[@]}" --json "$l/.registers.json" \
      --name "$ex" || { status=1; line+=" registers"; }
    jsons+=("$l/.registers.json")
  elif [[ " ${ok[*]} " == *" llvm "* ]]; then
    check registers "$l/.check.registers" "${CHECK[@]}" registers \
      "$l/$ex.elf" --labels llvm "${hdr[@]}" --json "$l/.registers.json" \
      --name "$ex" || { status=1; line+=" registers"; }
    jsons+=("$l/.registers.json")
  fi
  [ "$line" = "$ex:" ] && line+=" ok"
  summary+=("$line")
done
if [ "${#jsons[@]}" -gt 0 ]; then
  echo
  "${CHECK[@]}" coverage "${jsons[@]}"
fi
echo
echo "== summary (logs: $OUT/<toolchain>/Examples/MPC5744P/<example>/.check.*)"
printf '  %s\n' "${summary[@]}"
exit $status
