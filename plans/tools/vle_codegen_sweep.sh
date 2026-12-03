#!/bin/bash
# Static validation of VLE code generation (plan M4, Testing).
#
# Compiles every llvm/test/CodeGen/PowerPC/*.ll file for e200z4 with and
# without +vle, lists the files that fail only with +vle and the instructions
# the asm printer rejected, then reassembles each successful VLE output with
# llvm-mc and with NXP GNU as -mvle and compares the GNU disassembly of the two
# objects.
#
# Usage: plans/tools/vle_codegen_sweep.sh OUTDIR [BUILD_DIR]
set -u
OUT=$1
BUILD=${2:-build-e200}
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
GNU=$ROOT/S32DS/build_tools/powerpc-eabivle-4_9/bin
export ROOT BUILD GNU

compile() { # DIR EXTRA_LLC_ARGS...
  local dir=$1; shift
  mkdir -p "$dir"; rm -f "$dir"/*
  ls "$ROOT"/llvm/test/CodeGen/PowerPC/*.ll |
    xargs -P"$(nproc)" -I{} sh -c 'b=$(basename {} .ll)
      timeout 60 "$ROOT/$BUILD/bin/llc" -mtriple=powerpc-unknown-eabi \
        -mcpu=e200z4 -O2 '"$*"' {} -o "'"$dir"'/$b.s" 2> "'"$dir"'/$b.err"
      echo $? > "'"$dir"'/$b.rc"'
}

compile "$OUT/booke"
compile "$OUT/vle" -mattr=+vle

: > "$OUT/vle-only-failures.txt"
for rc in "$OUT"/vle/*.rc; do
  b=$(basename "$rc" .rc)
  if [ "$(cat "$rc")" != 0 ] && [ "$(cat "$OUT/booke/$b.rc")" = 0 ]; then
    echo "$b: $(grep -o 'instruction [A-Za-z0-9_]* in\|error: .*' \
      "$OUT/vle/$b.err" | sort -u | tr '\n' ' ')" >> "$OUT/vle-only-failures.txt"
  fi
done
echo "files that fail only with +vle: $(wc -l < "$OUT/vle-only-failures.txt")"

mkdir -p "$OUT/check"; rm -f "$OUT"/check/*
for rc in "$OUT"/vle/*.rc; do
  [ "$(cat "$rc")" = 0 ] && basename "$rc" .rc
done | xargs -P"$(nproc)" -I{} sh -c 'b={}; s="'"$OUT"'/vle/$b.s"; c="'"$OUT"'/check"
  "$ROOT/$BUILD/bin/llvm-mc" -triple=powerpc-unknown-eabi -mcpu=e200z4 \
    -mattr=+vle -filetype=obj "$s" -o "$c/$b.llvm.o" 2> "$c/$b.mc.err" ||
    echo "$b" >> "$c/llvm-mc-failures.txt"
  "$GNU/powerpc-eabivle-as" -mvle -me200z4 "$s" -o "$c/$b.gnu.o" 2> "$c/$b.gas.err" ||
    echo "$b" >> "$c/gnu-as-failures.txt"
  if [ -f "$c/$b.llvm.o" ] && [ -f "$c/$b.gnu.o" ]; then
    "$GNU/powerpc-eabivle-objdump" -d "$c/$b.llvm.o" | tail -n +4 > "$c/$b.llvm.dis"
    "$GNU/powerpc-eabivle-objdump" -d "$c/$b.gnu.o" | tail -n +4 > "$c/$b.gnu.dis"
    cmp -s "$c/$b.llvm.dis" "$c/$b.gnu.dis" || echo "$b" >> "$c/disassembly-differences.txt"
  fi'
for f in llvm-mc-failures gnu-as-failures disassembly-differences; do
  echo "$f: $(cat "$OUT/check/$f.txt" 2>/dev/null | wc -l)"
done
