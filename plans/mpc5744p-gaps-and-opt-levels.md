# MPC5744P: manual coverage gaps and the optimization levels (2026-12-04)

A second pass over the reference manuals for the DEVKIT-MPC5744P core
(e200z4251n3), followed by a look at what each `-O` level produces. It lists
only what `plans/e200-completeness.md` and `plans/e200-code-size.md` do not
already record as done; items still open there are repeated in one line.

## Method

- Manuals: MPC5744P RM ch. 14 (core overview), ch. 15 (registers, dual
  issue, timing Tables 15-2 to 15-16, cache, MPU), e200z4 RM ch. 6 (EFPU2
  instruction pages).
- LLVM: tree at `3649f89aba70`. Compiler: `build-vlebase/bin/clang`, the
  only build that has every commit up to that one (it accepts
  `-msdata=eabi`). `build-e200` is older; see gap 9.
- `plans/tools/e200_isa_audit.py`: 0 unexpected rows.
- Probes: small C files compiled with `--target=powerpc-unknown-eabi
  -mcpu=e200z4251n3` at `-O0`, `-O1`, `-O2`, `-O3`, `-Os`, `-Oz`; an
  assembler file with every register of RM Figures 15-1 and 15-2.
- Corpus: `plans/tools/vle_size_compare.py` on the DEVKIT-MPC5744P sources,
  now 118 files that both compilers build (it was 112), at all six levels.

## Part 1: gaps against the manuals

Ordered by effect on MPC5744P programs.

### 1. EFPU2 code generation (RM 14.4.4, Table 15-6; e200z4 RM ch. 6)

The core has hardware single-precision floating point in the GPRs. Add,
subtract, multiply, divide, multiply-add, min, max, abs, negate and the
integer conversions select the `efs*` instructions. These do not:

| Source | clang today | Core has |
| --- | --- | --- |
| `a < b`, `a == b` as a value | call `__ltsf2`, `__eqsf2` | `efscmplt`, `efscmpeq` (2 cycles) |
| `__builtin_isnan(a)` | call `__nesf2` | integer test of the bits |
| `union { float f; unsigned u; }`, bit casts | store to the stack and load back | nothing: both live in a GPR |
| `copysignf(a, b)` | stack round trip, then a branch | `efsabs`/`efsnabs` after a sign test, or `e_rlwimi` |
| float constants (`a * 3.5f`) | `e_lis` + `e_lwz` from a constant pool (8 bytes of code, 4 of data) | `e_lis 4, 0x4060` (4 bytes): the constant is an integer in a GPR |
| `__fp16` to and from `float` | call `__extendhfsf2`, `__truncsfhf2` | `efscfh`, `efscth` |
| `lrintf(a)` with `-fno-math-errno` | call `lrintf` | `efsctsi` (rounds in the current mode) |
| `c - a * b` | `efsneg` + `efsmadd` | `efsnmsub` |

Notes:

- The compare case is finding 7 of the completeness review, still open.
  It is also inconsistent: `x < lo ? lo : x` selects `efscmplt` + `isel`
  with no fast-math flag, while the same compare used as a value calls
  the library. `efscmp*` orders infinities correctly (they compare as the
  largest exponent); only NaN operands differ from IEEE 754 (e200z4 RM,
  `efscmplt` page). The hardware never produces a NaN (e200z4 RM 6.3.1),
  so a NaN can only come from loaded data.
- `sqrtf` becomes `efssqrt` only with `-fno-math-errno`, and `fmaf` stays a
  call. Both are deliberate (comments in `PPCISelLowering.cpp` and
  `PPCTargetTransformInfo.cpp`).
- None of this shows in the size numbers: the DEVKIT corpus contains no
  floating-point instruction at any level (gap 8).

### 2. No pipeline model (RM 15.3, 15.4)

Every e200 core uses `NoSchedModel` (plan M5, not started). LLVM then
assumes issue width 1, load latency 4 and a branch mispredict penalty of 10.
The RM gives the real values:

| | RM | LLVM default |
| --- | --- | --- |
| Issue width | 2 (Table 15-2; one load/store unit, one multiply/divide unit) | 1 |
| Load latency | 2 (Table 15-3) | 4 |
| Multiply | 2 latency, 1 throughput | (none) |
| Divide | 4-14, blocking | (none) |
| Branch | 1 predicted with BTB hit, 2 taken, 3 mispredicted | 10 |
| `efs*` | 2; `efsdiv` 13, `efssqrt` 11, both blocking (Table 15-6) | (none) |

Tables 15-4 and 15-5 give a latency for every mnemonic, so the model can be
written from the RM alone. It feeds the machine scheduler, if-conversion
(`isel` against a 3-cycle branch) and the unrolling heuristics at `-O1` and
above.

### 3. Function alignment

clang aligns every function to 4 bytes (`setMinFunctionAlignment(Align(4))`)
in VLE code too. VLE instructions and branch targets are aligned on halfword
boundaries (VLEPEM 2.3.2), and NXP GCC emits `.align 1`
at every level (plus `.p2align 2,,3` at `-O0` and `-O2`). In the corpus
135-157 of 586 functions end on an odd halfword, so each costs 2 bytes of
padding at link time: up to about 300 bytes at `-Os` (1.6%). The compare
tool does not see it, because it adds up section sizes.

### 4. Assembler: core registers (RM Figures 15-1, 15-2)

- `mftmr`/`mttmr` are missing (TMCFG0 is TMR 16). `mfpmr`/`mtpmr` and
  `mfdcr`/`mtdcr` assemble.
- No mnemonic for MPU0CFG (692), MPU0CSR0 (1014), NPIDR (517), SIR (992; the
  user-mode figure prints 962), TIR (446), DDEAR (600), EDBRAC0 (638) or
  DMEMCFG0 (694). `mfspr`/`mtspr` with the number work.
- Accepted although the core has no such register: MAS4 and MAS6 (the core
  has MAS0-MAS3), IVOR0-IVOR35 (only IVPR; fixed vector offsets), DEC, TCR,
  TSR, DECAR and the time base. Same cause as the Book E MMU instructions
  already listed in the plan: the asm parser does not gate by core.

### 5. Smaller items

- Cache line: the RM gives 32-byte lines for both caches (L1CFG0, L1CFG1);
  `PPCTTIImpl::getCacheLineSize` returns 64.
- `dcbz` takes an alignment interrupt on this core (Table 15-5). The backend
  never emits it by itself; the assembler accepts it.
- The interleave factor is the PowerPC default of 2. At `-O3` a summing loop
  gets two loads per iteration plus a remainder loop, although the core has
  one load/store unit (Table 15-2).

### 6. LSP (RM 14.4.5, Tables 15-7 to 15-16)

Still absent. The RM names about 150 LSP mnemonics with timing only; no
document in `reference/` has operands or encodings. Needs the user's
decision recorded in finding 5 of the completeness review (NXP manual, or
black-box probing as for SPE2).

### 7. Still open from the earlier reviews

`e_dni`/`se_dni` and `dsncb` (no encoding in any reference);
`llvm.readcyclecounter` reads a time base the core lacks; MachineOutliner
support; the EABI integer typedefs (another session has this change
uncommitted in the tree); execution testing (QEMU fork: Book E boot, SWT,
LINFlexD and SSCM done, VLE not started).

### 8. Measurement gaps

- No floating point in the corpus, so EFPU2 code quality is unmeasured.
- No timing measurement of any kind; `-O2` against `-O3` can only be
  compared by size until VLE code runs somewhere.
- LTO was not measured: only `build-e200` has `ld.lld`, and it is stale.

### 9. build-e200 is stale and can hang

`build-e200` was built on 2026-12-03 17:42 from a tree with an unfinished
size-reduction pass. Its clang rejects `-msdata=eabi` and never finishes on

```c
void _start(void) { volatile int *p = (int *)0x40000000; *p = 3; for (;;); }
```

at `-Os`. `build-vlebase/bin/clang`, built from the committed sources,
compiles it. The DEVKIT makefiles and `vle_size_compare.py` point at
`build-e200`, so it needs a rebuild at HEAD.

## Part 2: the optimization levels

### Where each level stands

Code bytes on the 118 DEVKIT sources (executable sections, the shared
`.core_exceptions_table` excluded; section sizes, so without link-time
padding):

| Level | clang | NXP GCC | clang/GCC | clang 16-bit share |
| --- | --- | --- | --- | --- |
| `-O0` | 28,318 | 40,008 | 0.71 | 50.7% |
| `-O1` | 20,536 | 22,860 | 0.90 | 65.9% |
| `-O2` | 20,532 | 23,544 | 0.87 | 66.4% |
| `-O3` | 20,564 | 25,408 | 0.81 | 66.4% |
| `-Os` | 18,518 | 21,932 | 0.84 | 66.7% |
| `-Oz` | 17,872 | (no `-Oz`) | 0.81 of GCC `-Os` | 67.9% |

clang is smaller than GCC at every level. `-O1`, `-O2` and `-O3` differ by
32 bytes: the corpus is register setup code with few loops, so it cannot
rank the speed levels.

### `-O0`

The DEVKIT makefiles pass no `-O` flag, so this is what gets flashed.

| Cause | Evidence | Bytes |
| --- | --- | --- |
| Branches to the next instruction | 570 of 817 `se_b` jump to the address that follows them (SelectionDAG keeps them at `-O0`) | 1,140 (4.0%) |
| Frame pointer | 257 functions save r31, copy r1 to it and restore it; DWARF CFI does not need it | about 1,540 (5.4%) |
| Peripheral addresses | `e_lis` + `e_stw D(rX)` is 8 bytes; where the whole address fits LI20 (0xFFF80000 and above), `e_li` + `se_stw 0(rX)` is 6. At least 453 such accesses | at least 906 (3.2%) |
| Function alignment | gap 3 | about 270 at link |

The first is safe at any level: delete an unconditional branch to the layout
successor in `PPCVLESizeReduction` or the branch selector. The second is a
clang default (`-mframe-pointer=all` at `-O0`); `-fomit-frame-pointer` in the
DEVKIT makefiles gets it today.

### `-O1`, `-O2`, `-O3`

- The pipeline model (gap 2) is the main missing piece for speed.
- EFPU2 (gap 1): a float compare is a call to a soft-float routine with a
  stack frame around it, where the core needs one 2-cycle instruction.
- Interleaving (gap 5) grows loops at `-O3` without a second load unit to
  use.
- `-O3` unrolls a 32-word copy loop into 64 16-bit instructions (132 bytes);
  `-O2` keeps the `e_lwzu`/`e_stwu`/`e_bdnz` loop. Expected at `-O3`.
- Jump tables stay off (PowerPC needs 64 cases). For a 12-way switch the
  compare tree is 106 bytes, a jump table 122 and GCC 126, so no change.
- CTR loops, update-form loads and stores, `isel`, `lwbrx`, `mulhwu` for
  division by constants, `lbarx`/`lwarx` atomics and volatile bit-field
  access through the declared container all work.

### `-Os`, `-Oz`

| Cause | Evidence | Bytes |
| --- | --- | --- |
| Function alignment | gap 3 | up to about 300 at link |
| RX registers and tied operands | tool tiers 2 and 3: 168 instructions at `-Os`, 85 at `-Oz` | 336 / 170 |
| MachineOutliner | not implemented for PowerPC; earlier estimate about 1,000 before the 16-bit pass | unknown, lower now |
| Float constants and bit casts | gap 1 | none in this corpus |

Checked and not worth doing: `e_rlwinm` is 9.4% of the `-Os` bytes (434
uses), almost all clearing a register field before a constant is added in.
Rewriting those as `se_bclri`/`se_bseti` runs or `se_li` + `e_rlwimi` saves
56 bytes in the whole corpus.

## Recommended order

1. Rebuild `build-e200` at HEAD (gap 9).
2. Function alignment of 2 in VLE code at `-Os`/`-Oz`, and at `-O0` (gap 3).
3. Drop branches to the next instruction (`-O0`).
4. EFPU2: bit casts without the stack, float constants as integer
   immediates, `efscfh`/`efscth`, `efsnmsub`, `lrintf`; then the decision on
   float compares (gap 1).
5. The e200z4251n3 pipeline model from RM Tables 15-2 to 15-6 (gap 2), with
   an interleave factor of 1.
6. A corpus with floating point and loops, so that 4 and 5 can be measured.
7. The assembler register names and `mftmr`/`mttmr` (gap 4).
8. `e_li` for whole peripheral addresses at `-O0`; MachineOutliner.
9. LSP, once its source is decided (gap 6).

## Done on 2026-12-04

Measured on the same 118 files with the rebuilt `build-e200`.

| Step | Result |
| --- | --- |
| 1. `build-e200` rebuilt at HEAD | the `for (;;)` hang is gone; `-msdata=eabi` is accepted |
| 2. Function alignment | VLE functions need 2 bytes and prefer 4 (`.p2align 1` + `.prefalign 2`); `optsize` and `minsize` functions get 2. `-Os`: 157 functions no longer take 2 bytes of padding at link time (up to 314 bytes); section sizes are unchanged |
| 3. Branches to the next block | removed in `PPCVLESizeReduction`: `-O0` 28,318 to 27,178 bytes (-4.0%) |
| 4. EFPU2 | `f32`/`i32` bit casts are register copies, float constants are integer immediates, `copysignf` works in registers, `efscfh`/`efscth` for half precision, `lrintf` is `efsctsi` under `-fno-math-errno`. `efsnmsub` for `c - a * b` was dropped: it returns -0 where the subtraction gives +0 |
| 5. Tuning | interleave factor 1 and 32-byte cache lines for the e200 cores |
| 5. Pipeline model | `PPCScheduleE200z4.td` written from RM Tables 15-2 to 15-6, **not attached** to the CPU: attached, it makes `-Os` 18,518 to 18,722 bytes and `-O2` 20,532 to 20,728. 184 of the 204 bytes are one function (`initTCDs`, in four examples), where the changed instruction order takes more registers and halfword accesses leave the 16-bit forms. Turning the machine schedulers off does not bring the bytes back |
| 7. Assembler | `mftmr`/`mttmr` (Power ISA 2.07B Book III-E 3.7.2) and mnemonics for TIR, NPIDR, DAC3/4, DBCR7/8, DDEAR, DVC1U/2U, EDBRAC0, MPU0CFG, DMEMCFG0, SIR, MPU0CSR0 |

Levels after these steps (section bytes): `-O0` 27,178, `-O1` 20,536, `-O2`
20,532, `-O3` 20,564, `-Os` 18,518, `-Oz` 17,872. No file of the corpus uses
floating point, so step 4 shows only in the lit tests.

Checks: 2,496 lit tests (CodeGen, MC and disassembler for PowerPC, the lld
`ppc32` tests, the clang PowerPC driver and CodeGen tests) pass; the ISA audit
reports 0 unexpected rows; `e200_devkit_check.sh` builds every example and
reports one, `FreeRTOS_XCP_MPC5744P`, under `registers` (not looked into).

Open: a corpus with floating point and
loops, the `initTCDs` register use under the pipeline model, `e_li` for whole peripheral
addresses at `-O0`, MachineOutliner, LSP, and gating registers the core
lacks.

### Pipeline model attached (user decision, 2026-12-04)

`-mcpu=e200z4251n3` now uses `PPCE200Z4Model`. Section bytes on the 118
files: `-O0` 27,178 (unchanged), `-O1` 20,716, `-O2` 20,728, `-O3` 20,760,
`-Os` 18,722, `-Oz` 18,102; about 1% above the table's numbers and still
below NXP GCC at every level (`-Os` 0.85 of GCC). The speed gain is not
measured. The lit tests and the ISA audit pass. `e200_devkit_check.sh` also
lists `Benchmark_MPC5744P` as a failed clang build: its Makefile accepts
`TOOLCHAIN=gcc` only.

### Float compares inline (user decision, 2026-12-04)

A single-precision compare no longer calls `__ltsf2`, `__eqsf2`, `__nesf2`
and the like. `LowerSETCC` and `LowerBR_CC` emit `efscmp*` for the ordering
and one integer NaN test: `(inf - |a|) | (inf - |b|)` is negative when an
operand is a NaN. An ordered predicate is ANDed with "no NaN", an unordered
one ORed with "a NaN", so the result is that of IEEE 754 (`efscmp*` already
has +0 = -0 and orders infinities; e200z4 RM, `efscmplt`). With `nnan`, or
operands known not to be NaN, the `efscmp*` instruction stands alone, and
the old `ninf` requirement is gone. `a < b` as a value is 11 instructions in
a leaf function; `isnan(a)` is 4. Both NaN tests share one compare because
VLE code has only CR0 and CR1 free. Strict compares and SPE `double`
compares that may see a NaN still call the library.

Not changed: `a < b ? a : b` (SELECT_CC) still uses `efscmplt` alone, as
upstream does, so a NaN operand there is compared as a number.
Test: `llvm/test/CodeGen/PowerPC/e200-efp-compare.ll`.
