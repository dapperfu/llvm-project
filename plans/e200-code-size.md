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
  real sibcalls exist only for 64-bit ELF (`..._64SVR4`).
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
| 6 | No sibling calls | GCC makes 51 tail calls; 16 functions become frameless (`echoLINFlexD_0`: GCC 22 bytes, clang 102) | about -300 (rough) |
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
   form.
3. VLE-aware base selection: when several accesses share a constant or global
   base, materialize `base+D` once so the displacements fit SD4, and CSE
   peripheral bases (a pre-RA MachineIR pass or an `isLegalAddressingMode`/
   `SelectAddressRegImm` change for VLE). This is where clang can beat GCC.
4. `e_li` for 20-bit constants (plan M4 item 10).
5. Sibling calls for 32-bit SVR4/EABI, non-PIC first (all VLE code is
   non-PIC). This is generic PowerPC work and could go upstream.
6. MachineOutliner support for PowerPC, starting with VLE.
7. Small data with `-msdata=`/`-G` (plan M4 item 9).
8. Once 1-3 land, recommend `-Oz` for flash-bound builds and give the DEVKIT
   makefiles an explicit `-Os`/`-Oz`.

Re-run `vle_size_compare.py` after each step; the estimates above are upper
bounds where marked, and the tiers assume every listed form is legal at its
position (for example `se_btsti` only when the `e_andi.` result is dead).
