# VLE code size: how -Os and -O2 work, and how to beat NXP GCC (2026-12-03)

Follow-up to finding 1 of `plans/e200-completeness.md`. It traces how clang's
optimization levels reach the PowerPC backend, measures where VLE code loses
bytes to NXP GCC 4.9.4, and estimates what each fix would recover.

Measurements: `python3 -I plans/tools/vle_size_compare.py build
/tun/projects/DEVKIT-Makefile OUT` then `report OUT`. Corpus: the 112
DEVKIT-MPC5744P sources both compilers build without a C library. GCC:
`-mcpu=e200z4 -mvle`; clang: `-mcpu=e200z4251n3`; both `-mhard-float
-fsigned-char -ffunction-sections -fdata-sections`. Code bytes are the
executable sections without the shared `.core_exceptions_table`.

## Where things stand

| Level | GCC bytes | clang bytes | clang/GCC | GCC insns | clang insns | 16-bit, GCC | 16-bit, clang |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `-O0` | 38,600 | 36,648 | 0.95 | 12,253 | 9,276 | 42.5% | 2.5% |
| `-Os` | 21,240 | 27,896 | 1.31 | 6,608 | 7,085 | 39.3% | 3.1% |
| `-Oz` | (none) | 27,240 | 1.28 of GCC `-Os` | | 6,921 | | 3.2% |
| `-O2` | 22,784 | 30,240 | 1.33 | 7,105 | 7,671 | 39.7% | 2.9% |

- At `-O0` clang is already 5% smaller, with 24% fewer instructions. The
  DEVKIT makefiles pass no `-O` flag (`include.mk`, `C_FLAGS`), so the images
  flashed today are `-O0` builds.
- At `-Os`/`-O2` clang emits 7-8% more instructions, and almost none of them
  in 16 bits. The encoding, not the optimizer, is most of the gap: clang's
  only 16-bit instructions are `se_blr`, `se_bctrl`, `se_rfi`, `se_illegal`.
- `-Oz` saves only 2.4% over `-Os` today; after a 16-bit pass it saves more
  (see the projection).

## How the levels are implemented

clang:

- `-Os` and `-Oz` set `OptimizationLevel = 2` and `OptimizeSize = 1` or `2`
  (`clang/lib/Frontend/CompilerInvocation.cpp`,
  `getOptimizationLevelSize`). `mapToLevel` in
  `clang/lib/CodeGen/BackendUtil.cpp` gives all three the same `O2` pass
  pipeline; this LLVM has no separate `Os`/`Oz` pipelines.
- Size is carried by function attributes: every function gets `optsize`, and
  `-Oz` adds `minsize` (`clang/lib/CodeGen/CGCall.cpp`, around line 2430).
- The middle end reads them. The inliner threshold drops from 225 to 50
  (`optsize`) or 5 (`minsize`) (`llvm/include/llvm/Analysis/InlineCost.h`,
  `OptSizeThreshold`, `OptMinSizeThreshold`), loop unrolling stops, and
  vectorization and SimplifyCFG become size-aware.
- Code generation runs at `CodeGenOptLevel::Default` for all three; size
  decisions are made by target hooks that check `hasOptSize()`/`hasMinSize()`.

The PowerPC backend barely uses those hooks:

- `PPCISelLowering.cpp`: `MaxStoresPerMemset/Memcpy/MemmoveOptSize` are tuned
  only for e500mc/e5500 (around line 1539), `MaxLoadsPerMemcmpOptSize`, the
  multiply-by-constant decomposition (`hasMinSize`, around line 20501) and an
  FMA combine (around line 20590).
- Nothing in the VLE code reads them: `PPCVLEPrepare`, `PPCVLEConversion`,
  frame lowering and branch selection make the same choices at `-O2` and
  `-Os`. There is no 32-to-16-bit pass at any level (plan M4 item 8).
- No sibling calls on 32-bit PowerPC: `IsEligibleForTailCallOptimization`
  (`PPCISelLowering.cpp`, around line 5187) needs `-tailcallopt` and `fastcc`;
  real sibcalls exist only for 64-bit ELF (`..._64SVR4`). Since done for
  non-PIC code; see "Sibling calls (cause 6): results" below.
- No MachineOutliner hooks (`getOutliningCandidateInfo` and friends); AArch64,
  ARM, RISC-V and X86 have them.
- No allocation-order preference for the 16-bit register class. ARM does this
  for Thumb with `AltOrders` (`ARMRegisterInfo.td`, `(trunc GPR, 8)`).

NXP GCC (`gcc.vle_494`):

- Every VLE `.md` pattern has a 16-bit alternative selected by register
  constraints (`kregs` = RX r0-r7/r24-r31, `kareg` = ARX r8-r23; 75 uses), so
  16-bit forms appear at every level, `-O0` included.
- `REG_ALLOC_ORDER` (`e200.h`) hands out RX registers first.
- `TARGET_VLE_MULTIPLE` enables `e_stmw`/`e_lmw`; sibling calls (`e_b`) work;
  `e_li` takes 20-bit constants.
- Only a handful of patterns test `optimize_size`.

## Where the bytes go, and what each fix recovers (`-Os`)

Estimates come from `vle_size_compare.py report`, which classifies each clang
instruction against the 16-bit forms of VLEPEM Table A-1 and the `se_` pages.

| # | Cause | Evidence | Recovers |
| --- | --- | --- | --- |
| 1 | No 32-to-16-bit conversion | 2,739 of clang's 32-bit instructions have a 16-bit form with their current operands: `e_stw` 546, `e_lwz` 359, `e_li` 354, single-bit `e_ori`/`e_or2i` 327 (`se_bseti`), `e_add16i` 220, short `e_beq`/`e_bne` 240, ... | 27,896 to 22,418 (-19.6%) |
| 2 | Allocation order ignores RX | Same count with every GPR in RX: 2,955 | another -432 (21,986) |
| 3 | Two-address forms not tied | `se_add`, `se_slwi`, `se_extzb`, ... need rD = rS: 3,005 with ties met | another -100 (21,886) |
| 4 | Base address choice | clang folds struct offsets into large displacements from a raw base (`e_lwz 6,16384(5)`) and builds two bases for one peripheral; GCC builds the struct's base (`e_lis` + `se_bseti`) and keeps offsets in 0-60. Loads and stores that would enter the SD4 range under a shared `base+D` register: up to 844 (GCC leaves the same kind of opportunity) | up to -1,688 |
| 5 | Constants | 84 `e_lis`+`e_or2i`/`e_add16i` pairs fit `e_li` (LI20); powers of two via `se_bgeni`, low masks via `se_bmaski` (counted in 1) | -336 |
| 6 | No sibling calls | GCC makes 51 tail branches: 14 sibling calls and 37 jumps to its `_restgpr_*_x` epilogue helpers | -192 measured (done) |
| 7 | No outlining | Repeated runs of register-setup code within a file: a greedy estimate on today's encoding finds about 1,000 bytes; less after 1-3 | up to about -1,000 |
| 8 | No small data | 47 `e_lis sym@ha` and 64 `sym@l` accesses; small-data variables would drop the `e_lis` | up to about -190 |
| 9 | Inlining at `-Os` | clang `-Os` keeps 49 calls where GCC keeps 90: it inlines small external functions that stay in the object anyway (`rxLINFlexD_0` and `txLINFlexD_0` into `echoLINFlexD_0`). `-Oz` keeps 91 | `-Oz`: -656 today, about -900 after 1 |

What clang already does better: single-bit field writes are `e_lwz`/`e_ori`/
`e_stw`, which become `se_lwz`/`se_bseti`/`se_stw` (6 bytes) after 1, where
GCC uses `se_lwz`/`e_rlwimi`/`se_stw` (8 bytes); and it folds constant
multiplies GCC leaves as `e_lis`/`e_or2i`/`se_mullw`.

## Projection

| Step (cumulative) | `-Os` | `-Oz` | vs GCC `-Os` 21,240 |
| --- | --- | --- | --- |
| Today | 27,896 | 27,240 | +31% / +28% |
| 1: 16-bit pass | 22,418 | 21,516 | +5.5% / +1.3% |
| 2, 3: RX order and ties | 21,886 | 21,264 | +3.0% / +0.1% |
| 4: rebasing (upper bound) | about 20,200 | about 19,600 | -5% / -8% |
| 5, 6: `e_li`, sibling calls | about 19,550 | about 19,000 | -8% / -11% |
| 7, 8: outlining, small data | lower still | lower still | |

At `-O0` the 16-bit pass alone takes clang from 36,648 to about 28,040 bytes,
27% below GCC `-O0`. The pass must therefore run at every level, as GCC's
16-bit alternatives do, not only under `optsize`.

## Recommended work, in order

1. The 16-bit pass (plan M4 item 8), after `PPCVLEConversion` and before
   branch selection, with BD8 branches chosen by the branch selector. Run it at
   all levels.
2. A VLE allocation order with RX first (`AltOrders`/`AltOrderSelect` on the
   GPR class, as ARM does for Thumb), and register hints that tie the
   destination to a source for instructions that have a two-address 16-bit
   form. Done: the order came with the 16-bit pass, the hints are in
   `PPCRegisterInfo::getRegAllocationHints`; see "After base selection"
   below.
3. VLE-aware base selection: when several accesses share a constant or global
   base, materialize `base+D` once so the displacements fit SD4, and CSE
   peripheral bases (a pre-RA MachineIR pass or an `isLegalAddressingMode`/
   `SelectAddressRegImm` change for VLE). This is where clang can beat GCC.
   Done as `PPCVLEBaseSelect`; see "Base selection (cause 4)" below.
4. `e_li` for 20-bit constants (plan M4 item 10). Done in `PPCVLEPrepare`.
5. Sibling calls for 32-bit SVR4/EABI, non-PIC first (all VLE code is
   non-PIC). This is generic PowerPC work and could go upstream. Done; see
   "Sibling calls (cause 6): results" below.
6. MachineOutliner support for PowerPC, starting with VLE.
7. Small data with `-msdata=`/`-G` (plan M4 item 9). Done: `-msdata=eabi`.
8. Once 1-3 land, recommend `-Oz` for flash-bound builds and give the DEVKIT
   makefiles an explicit `-Os`/`-Oz`.

Re-run `vle_size_compare.py` after each step; the estimates above are upper
bounds where marked, and the tiers assume every listed form is legal at its
position (for example `se_btsti` only when the `e_andi.` result is dead).

## Base selection (cause 4): design and results

### ISel or MachineIR

Two places could choose the bases:

- Instruction selection: `SelectAddressRegImm`, or `isLegalAddressingMode`
  under `hasVLE()`. SelectionDAG sees one block at a time and splits each
  address on its own, so it cannot count how many accesses would share a
  base. Calling displacements above 60 illegal in `isLegalAddressingMode`
  would also be wrong (`e_lwz` takes a 16-bit D), and ConstantHoisting,
  CodeGenPrepare and LSR would then build a base even for a lone access,
  4-8 bytes to save 2.
- A MachineIR pass before register allocation sees every access of the
  function after MachineCSE and MachineLICM, with final displacements. It can
  count the accesses each base value brings into SD4 range, cost the base,
  place it at the nearest common dominator, check for calls, and compare
  constant bases by value.

The DEVKIT MIR (`-Os`, before `PPCVLEPrepare`) settles it: 1,626 of the 1,628
loads and stores whose displacement leaves SD4 have a constant base (705
`lis`, 921 `lis`+`ori`). Instruction selection writes the same `lis` two ways
(`LIS 65516` and `LIS -20` both build `0xFFEC0000`; 263 and 200 such `LIS`
in the corpus), which MachineCSE compares by spelling, and ConstantHoisting
builds a peripheral's `lis`+`ori` base after the accesses to the base address
itself, which stay at `16384(lis)`. Neither shows up in a DAG.

Choice: the pass `PPCVLEBaseSelect` (`llvm/lib/Target/PowerPC`), in
`addPreRegAlloc` before `PPCVLEPrepare`, at `-O1` and above, only with VLE and
only while `PPCVLESizeReduction` runs (`-ppc-vle-16bit-forms`); it saves
nothing without the 16-bit forms. `-ppc-vle-sd4-bases=false` turns it off.

### What the pass does

Accesses are `lbz`, `lhz`, `lwz`, `stb`, `sth`, `stw` and the SPE word forms
(`lha` too, for merging only). Each base register gets a value Root + Off:
one group for all constants of the function, and one per register that other
bases are built from by `addi`.

1. An access outside SD4 moves to another base of its group from which it
   fits and that dominates it. A constant base built later in the same block
   (`lis`+`ori`, no call in between) moves up first.
2. New bases: for each group, the base value that brings the most remaining
   accesses into range (ties: `lis` plus a single bit, then the highest value)
   is built at the nearest common dominator of those accesses, before the
   first of them, and outside loops without calls. It is an `addi` (or `ori`)
   from a dominating base of the group, or `lis`/`li`/`lis`+`ori`. It is built
   only if 2 bytes per access exceed its cost: 4 bytes per instruction, plus 8
   when a base that cannot be rematerialized would live across a call.
   An `addi` of a single bit to a `lis` that has no other use becomes `ori`
   (`e_lis` + `se_bseti`, as GCC does).
3. The accesses of a constant base move to other constant bases that
   dominate them, keeping those in SD4 that were, when that leaves the first
   base without uses; its `lis`/`ori` are erased.

### Results (DEVKIT corpus, 112 files)

Measured on 2026-12-03 with `vle_size_compare.py report` on objects from
`llc` of build-vlebase, built from the shared tree with
`PPCVLESizeReduction` (uncommitted at the time). Clang objects come from the
tool's clang command with `-emit-llvm`, then `llc -O2`
`-filetype=obj -function-sections -data-sections -disable-tail-calls`; this
gives the same objects as the tool's direct build (0 of 112 differ at
`-Os`), and `-disable-tail-calls` keeps out another session's uncommitted
sibling-call change, which did not compile 12 of the files. GCC as above.
"No 16-bit pass" is `-ppc-vle-16bit-forms=false`, which also turns base
selection off; the branch selector still picks BD8 branches there.

| Level | no 16-bit pass | 16-bit pass | + base selection | change | GCC |
| --- | --- | --- | --- | --- | --- |
| `-Os` | 27,218 | 22,016 | 19,136 | -2,880 (-13.1%) | 21,240 |
| `-Oz` | 26,716 | 21,270 | 18,516 | -2,754 (-12.9%) | (21,240 at `-Os`) |
| `-O2` | 29,490 | 24,112 | 20,872 | -3,240 (-13.4%) | 22,784 |

- 16-bit share at `-Os`: 44.5% before, 63.1% after (GCC 39.3%). Clang `-Os`
  is now 9.9% below GCC `-Os`, `-Oz` 12.8% below, `-O2` 8.4% below GCC
  `-O2`.
- Where the `-Os` bytes went: 1,274 loads and stores became 16-bit
  (`e_stw` 687 to 128, `e_lwz` 513 to 103, ...; -2,548), 112 `e_lis` and 48
  `e_ori` were erased (-640), and 87 `e_add16i` bases were added (+348).
- The tool's rebasing estimate falls from "up to 844" to 28 accesses. The
  pass does better than that estimate because it also merges different
  registers that hold one peripheral's base.
- Addresses: per function, the multiset of effective addresses of every
  load and store whose base resolves to a constant or an argument register
  plus constants (2,646 accesses at `-Os`, 2,492 at `-Oz`, 2,962 at `-O2`) is
  the same with and without the pass.

Left over: `e_lis` constants fitting `e_li` (cause 5, now 69 pairs), bases
for symbol@l accesses (64; small data, cause 8, is the better fix), and RX
allocation for the new bases (tier 2 lists 280 instructions that would be
16-bit with every GPR in RX).

## Sibling calls (cause 6): results

`IsEligibleForSibCall_32SVR4` (`PPCISelLowering.cpp`) turns a call in tail
position on 32-bit SVR4 and the EABI into a branch after the epilogue,
without `-tailcallopt`: `b` or `bctr`, which `PPCVLEConversion` makes `e_b`
or `se_bctr`. Such a call stays a call in these cases:

- PIC code, where calls go through the PLT and the secure-PLT stub uses r30.
- Variadic callees, which need CR bit 6.
- `byval` or `nest` arguments, or a caller with `byval` parameters.
- Stack arguments, unless they are the caller's own arguments unchanged.
- `coldcc` paired with another convention.
- `-tailcallopt`, which keeps only its guaranteed `fastcc` tail calls.

`-ppc-sco=false` turns sibling calls off. The `TCRETURN` pseudos left behind
the branch are now zero-size. Before, each one put a zero word after the
branch in object files, and the VLE check rejected that word.

Measured on 2026-12-03 with `vle_size_compare.py`'s direct build, using one
clang built from the shared tree with and without `-mllvm -ppc-sco=false`:

| Level | without | with | change |
| --- | --- | --- | --- |
| `-O0` | 27,352 | 27,352 | 0 |
| `-Os` | 18,372 | 18,180 | -192 (-1.0%) |
| `-Oz` | 17,766 | 17,570 | -196 (-1.1%) |
| `-O2` | 20,070 | 20,070 | 0 |

- At `-Os` the report counts 12 tail calls and 12 fewer stack frames (38 to
  26; `-Oz` 64 to 52). Every one of the 12 is `system160mhz`, which drops
  from 42 to 26 bytes and ends in `e_b PLL_160MHz`; GCC's version is 36
  bytes.
- GCC `-Os` makes 14 sibling calls: 12 to `PLL_160MHz`, plus `txLINFlexD_0`
  and `txLINFlexD_1`. Clang inlines the last two into `echoLINFlexD_0/1`
  (cause 9), so no call is left to turn into a branch. GCC's other 37 tail
  branches jump to its out-of-line register restore helpers
  (`_restgpr_29_x` to `_restgpr_31_x`), which clang does not use. The old
  estimate of about -300 counted them.
- At `-O2` clang inlines `PLL_160MHz` into `system160mhz` and GCC does not,
  so no sibling call remains.

Not done yet: tail calls to runtime library functions (`__divdi3` and
friends need `TargetLowering::isUsedByReturnOnly`), PIC, and variadic
callees. GCC makes none of these in the corpus.

## After base selection: e_li, allocation hints, small data

Measured on 2026-12-03 as in "Base selection (cause 4)" (bitcode through
`llc` of build-vlebase, `-disable-tail-calls`, 112 files); each row adds one
change to the one above and was compared with it in the same `llc` through
its switch.

| Step | `-Os` | `-Oz` | `-O2` |
| --- | --- | --- | --- |
| Base selection | 19,140 | 18,508 | 20,876 |
| + `e_li` for 20-bit constants (`-ppc-vle-li20`) | 18,398 | 17,802 | 20,104 |
| + allocation hints (`-ppc-vle-regalloc-hints`) | 18,100 | 17,490 | 19,798 |
| + small data, `-msdata=eabi -G 8` (`-ppc-small-data-limit=8`) | 17,974 | 17,398 | 19,692 |
| NXP GCC | 21,240 | (21,240 at `-Os`) | 22,784 |
| NXP GCC `-msdata=eabi` | 21,160 | | |

- `e_li` (plan M4 item 10): `PPCVLEPrepare` folds `lis` with `ori` or `addi`
  into one `e_li` when the value fits LI20, and erases the `lis` when nothing
  else reads it: 235 `e_li` replace 166 `e_lis`, 149 `e_or2i`, 57
  `e_add16i` and 15 `e_ori` at `-Os` (-742 bytes). The tool's "pairs
  fitting e_li" (69) counted only adjacent pairs.
- Allocation hints (causes 2 and 3): for a register used by an instruction
  with a 16-bit form, the source register of a two-operand form, then r0 and
  r3-r7, then the r24-r31 the function already saves; with at least 4 such
  uses (`-ppc-vle-csr-hint-uses`) any r24-r31, which costs a save and
  restore. Thresholds 4, 6 and 10 gave the same sizes; 2 and 3 were larger.
  At `-O2` this adds 16 save/restore instructions in exchange for 306 bytes;
  GCC also hands out r24-r31 before r8-r12 at every level.
- Small data (plan M4 item 9): with `-msdata=eabi` (`-G`, default 8),
  objects of at most `-G` bytes go in `.sdata`, `.sbss` and `.sdata2` and
  are reached as `sym@sda21(0)`. It is off by default, as in NXP GCC, and
  needs r13 and r2 set to `_SDA_BASE_` and `_SDA2_BASE_`. The DEVKIT startup
  sets them and its linker script defines them, but it copies only `.data`
  and `.sdata` from flash: small `const` objects in `.sdata2` would read
  uninitialized RAM until `.sdata2` is copied too or placed in flash (the
  same holds for GCC with `-msdata=eabi`).
- Per-function effective addresses are unchanged by each step (the one
  difference the checker reports with small data is a relocated
  `e_lbz 8, 0(0)`, an `@sda21` access it cannot resolve).
- The codegen sweep gives the same failure lists with each switch on and off.

Clang `-Os` is now 15% below GCC `-Os` (17,974 against 21,160 with small
data on both sides), `-Oz` 18% below, and `-O2` 14% below GCC `-O2`.
