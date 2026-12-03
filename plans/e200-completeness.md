# e200 support in LLVM: completeness review (2026-12-03)

A review of branch `ppc-e200-vle-claude` against the manuals in `reference/`
and against NXP's GCC 4.9.4 e200 port. It records what is complete, what is
missing, and what differs from GCC, with the evidence for each item.

## Method and sources

- LLVM: the tree at `c88686e6b37a` and `build-e200` (built 2026-12-03 14:24
  from a working tree that already had the e200z4251n3 commits).
- Manuals: `reference/*.pdf`, cited as in `plans/ppc-vle-e200.md`.
- GCC: the NXP patches in
  `S32DS/build_tools/powerpc-eabivle-4_9/patches_applied` (the set the oracle
  binaries were built from): `gcc.vle_494`, `gcc.vle_spe2`,
  `gcc.vle_LSP_49x`, `gcc.vle_short_double`, `gcc.vle_fix_sdata`,
  `gcc.builtin_isel-49x` and `newlib.vle-2.2`, applied to
  the pristine gcc-4.9.4 and newlib-2.2.0 sources from
  `e200_gcc_1.2.tar.bz2` where a file needed its base. That tarball is NXP's
  "e200 GCC 1.2" source release; its `gcc.vle_494` is an older revision (55
  lines shorter) and it lacks `gcc.vle_fix_sdata`, so the S32DS set was used.
  GCC was read for feature-level comparison only. No binutils or GDB source
  was read, which keeps the SPE2 black-box rule intact.
- Oracle: `S32DS/build_tools/powerpc-eabivle-4_9/bin/powerpc-eabivle-{gcc,as}`.
- Checks run for this review:
  - `plans/tools/e200_isa_audit.py --gnu ...`: 0 unexpected rows.
  - 365 lit tests (`MC/PowerPC`, `MC/Disassembler/PowerPC`,
    `CodeGen/PowerPC/vle`, `CodeGen/PowerPC/spe*`, the lld `ppc32` VLE, SDA
    and apuinfo tests, `clang/test/CodeGen/PowerPC`, the clang e200 driver
    and preprocessor tests): all pass.
  - GCC's e200 regression inputs (`cmpe200gcc-00NN.c`, `vle_decorated*.c`,
    `e200-spe-abi.c`, `spe2-api.c`, `spe2-builtin.c`) compiled with clang.
  - The 112 DEVKIT-MPC5744P sources that both compilers build without a C
    library, compiled with both (`-mvle`, `-mhard-float`, `-ffunction-sections
    -fdata-sections`; clang `-mcpu=e200z4251n3`, GCC `-mcpu=e200z4`).
  - NXP's e200 assembly sources (libgcc `e200crt*.S`, `eabivle*.S`, newlib
    `setjmp.S` with the VLE patch) assembled with clang and with GNU as.
  - Probes of predefined macros, command-line flags, the target attribute,
    stack protection, small data, PIC, DWARF and C++ exceptions.

## Summary

| Area | State |
| --- | --- |
| VLE and e200 instruction set (MC layer) | Complete against every table in `reference/`; gaps are decorated storage, LSP, `e_dni`/`se_dni` |
| ELF, relocations, apuinfo, lld | Complete for what LLVM emits; no VLE thunks |
| VLE code generation, correctness | Works; one bug with per-function VLE/Book E mixing; LE VLE not rejected |
| VLE code generation, code size | 31-33% larger than NXP GCC; almost no 16-bit `se_` forms |
| ABI | Integer typedefs differ from the Power.org Embedded ABI; stack alignment follows Power.org (16), GCC follows PPCEABI (8) |
| SPE 1.1, EFPU2, SPE2 | Complete, including SPE2PIM's C interface |
| Cores | z1, z3, z4, z6, z7, z4251n3; GCC also has z0 (RM in `reference/`) and z2 |
| clang driver and macros | Core set done; several GCC e200 flags and macros missing |
| Runtimes and C library | compiler-rt builtins done; newlib not built; `ppc-asm.h` missing |
| Execution testing | None for VLE yet (QEMU Q3 not started) |

## Findings

Ordered by impact. "GCC" means NXP GCC 4.9.4 with the patches above.

### 1. Code size: 31-33% larger than GCC

On the 112 DEVKIT sources (code sections only, the shared
`.core_exceptions_table` excluded):

| | GCC bytes | clang bytes | clang/GCC | 16-bit insns, GCC | 16-bit insns, clang |
| --- | --- | --- | --- | --- | --- |
| `-Os` | 21,240 | 27,896 | 1.31 | 39.3% | 3.1% |
| `-O2` | 22,784 | 30,240 | 1.33 | 39.7% | 2.9% |

clang's only 16-bit instructions are `se_blr`, `se_bctrl`, `se_rfi` and
`se_illegal`. The `-Os` instruction mix shows where the bytes go:

- No `se_` size reduction (plan M4 item 8). GCC's most frequent 16-bit forms
  are `se_li`, `se_stw`, `se_lwz`, `se_mr`, `se_blr`, `se_bseti`, `se_bclri`,
  `se_btsti`, `se_bgeni`, `se_bmaski`, `se_cmpi`, `se_extzb`. GCC also
  allocates r0-r7 and r24-r31 first (`e200.h`, `REG_ALLOC_ORDER`), the
  registers the 16-bit forms can name [VLEPEM Table A-1]; the reduction pass
  will need a matching allocation order to pay off.
- No `e_stmw`/`e_lmw` for callee-saved registers at `-Os` (GCC: 16 uses).
- Constants: no 20-bit `e_li` (plan M4 item 10) and no `se_bgeni`/
  `se_bmaski`. `0x12345` is `e_lis`+`e_or2i` (8 bytes) where GCC uses one
  `e_li`; `0x80000` is `e_lis` (4 bytes) where GCC uses `se_bgeni` (2).
- 528 `e_rlwinm` against GCC's 65: zero-extensions and bit-field masks that GCC
  does with `se_extzb`/`se_extzh`, `se_bclri`/`se_bseti`, and 32-bit
  read-modify-write of volatile bit-fields (plan, Open items).
- No small data (finding 6): every global costs an `e_lis` pair.

This is the largest gap between LLVM and the toolchain it replaces.

### 2. ABI: integer typedefs differ from the Power.org Embedded ABI

Power.org 32-bit ABI Embedded 6.1.3 (pp. 95-96) fixes the types of the
freestanding headers. GCC (via `newlib-stdint.h`) matches it; clang's
`powerpc-*-eabi` target does not:

| Type | ABI 6.1.3 | GCC | clang |
| --- | --- | --- | --- |
| `size_t` | `unsigned int` | `unsigned int` | `unsigned long` |
| `ptrdiff_t` | `int` | `int` | `long` |
| `intptr_t` / `uintptr_t` | `int` / `unsigned int` | same | `long` / `unsigned long` |
| `wchar_t` | `long` | `long` | `int` |
| `wint_t` | `unsigned int` | `unsigned int` | `int` |
| `int32_t` / `uint32_t` | `long` / `unsigned long` | same | `int` / `unsigned int` |

Sizes agree, so C data layout is unaffected, but C++ mangling differs
(`operator new(size_t)` is `_Znwj` with GCC, `_Znwm` with clang; every
function taking `uint32_t` mangles differently), `int32_t *` and `long *` are
incompatible pointer types, and printf format checks disagree. Code linked
against GCC-built C++ libraries, or headers that assume the ABI types, breaks.
Fix: set the EABI type choices in clang's PPC32 `TargetInfo`; it changes
clang's own mangling for these targets, so it needs a release note.

### 3. Bug: Book E and VLE functions share one section

With `__attribute__((target("vle")))` or `target("no-vle")` (GCC supports both
through `rs6000_opt_masks`), clang emits both kinds of function into the
default `.text`, which the object writer then marks `SHF_PPC_VLE`. Repro:

```c
__attribute__((target("vle")))    int fv(int a, int b) { return a + b; }
__attribute__((target("no-vle"))) int fb(int a, int b) { return a + b; }
```

`clang --target=powerpc-unknown-eabi -mcpu=e200z4 -O2 -c` gives one `AXV`
`.text` holding `se_blr` and the Book E `blr`, which a VLE page cannot execute
[VLEPIM 2.2.2]. `-ffunction-sections` avoids it (`.text.fv` is `AXV`, `.text.fb`
is `AX`). Fix: put a function whose VLE mode differs from the module's in its
own section, or diagnose the mix. GNU has the same flaw (one `.text`).

### 4. Missing: decorated storage instructions

`lbdx`, `lhdx`, `lwdx`, `stbdx`, `sthdx`, `stwdx`, the cache-bypass forms
`lbdcbx` ... `stwdcbx`, and `dsn`/`dsncb` are rejected by the assembler. The
MPC5744P's core issues them to the Decorated Storage Memory Controller
(MPC5744P RM ch. 34, Table 34-1 gives the encodings; the `DBYPDEC` field of
DMEMCTL0, Table 2-30 of the RM set, lists the full set). EREF and Power ISA
2.07B define the non-`cb` forms. GCC's `vle_decorated.c` test uses `lwdx` from
inline asm, which fails with clang in both VLE and Book E mode. The RM's text
gives the operands as `rT,rB,rA` in one place and `rS,rA,rB` in another; take
the order from EREF/Power ISA. Gate on a new feature implied by
`-mcpu=e200z4251n3`.

Done (2026-12-03): features `decorated-storage` and `decorated-cache-bypass`
(implied by `-mcpu=e200z4251n3`) with thirteen instructions, in VLE and Book E
code. `dsncb` is left out: no reference encodes it and NXP GNU as rejects it. `dsn` uses Power ISA
2.07B's extended opcode 483; EREF 2.0 gives 473, an error. The ISA audit now
checks MPC5744P Table 34-1.

### 5. Missing: LSP APU (the MPC5744P's e200z4251n3 has it)

GCC has `-mlsp`, `__LSP_APU__`, `lsp.md` and about 640 `__builtin_lsp_*`
builtins (`gcc.vle_LSP_49x`; `zvaddih`, `zvsubfh`, `zlddu`, ...). LLVM has
nothing, and no LSP manual is in `reference/` (plan "Not available or out of
scope"). As with SPE2 there is no clean source for the encodings: the
options are the LSP APU reference manual from NXP, or black-box probing of
NXP `as -mlsp` as was done for SPE2. This needs a decision.

### 6. Missing: small-data code generation and its flags

clang rejects `-msdata=eabi|sysv|none` and `-G N`, and puts small variables in
`.bss`/`.data`. GCC places them in `.sdata`/`.sbss` by default and, with
`-msdata=eabi`, addresses them as `x@sda21(0)` (one instruction per access).
lld already handles the SDA relocations and bases (M6). This is plan M4 item
9 [PPCEABI pp. 6, 11-14; Power.org 32-bit ABI 4.8, 4.13.6; VLEPIM Table 2-4].

### 7. Float compares are library calls on SPE/EFPU2 cores

Already in the plan's Open items: since upstream #153238, `f32`/`f64` compares
call `__ltsf2`, `__eqsf2`, ... unless the compare is `nnan ninf`, because
`efscmp*` treats NaN and infinity as normal numbers [SPEPEM p. 5-53]. GCC uses
`efscmp*` directly. On the MPC5744P, a hard-float core, every float compare
in ordinary code is a call. A deliberate choice is needed (for example an
option, or `efscmp*` plus an `efststeq`-style NaN check).

### 8. Cores

| Core | GCC | LLVM | Reference |
| --- | --- | --- | --- |
| e200z0 / z0h | yes, and GCC's default (`--with-cpu=e200z0`) | no | `E200Z0.pdf`: VLE only, ISEL and WAIT APUs (1.1, 3.1, 3.7) |
| e200z2 | yes | no (dropped) | none |
| e200z4201n3 and other MPC57xx variants | via `-mcpu=e200z4` | no | none (AN4802 Table 3 only) |

`e200z0` is cheap to add like `e200z4251n3` (implies VLE, soft-float, no SPE;
Table 3-1 lists the unsupported instructions, 3.3 hardware misaligned
accesses), and the ISA audit can take its tables.

### 9. Driver: GCC e200 options clang does not accept

| Option | Use in GCC | Note |
| --- | --- | --- |
| `-msdata=`, `-G` | small data | finding 6 |
| `-mlsp` | LSP | finding 5 |
| `-mstrict-align` | all 37 GCC e200 multilibs are built with it | e200 handles misaligned accesses in hardware (Z0RM 3.3, Z4RM 3.5), so it is a performance choice |
| `-meabi`, `-mno-eabi` | EABI mode, `__eabi` call | |
| `-mabi=spe`, `-mfloat-gprs=` | SPE ABI selection | `-mspe`/`-mhard-float` cover the same ground |
| `-fshort-double` | the optional `spfp` multilib (`gcc.vle_short_double`) | clang removed `-fshort-double` |
| `-fstrict-volatile-bitfields` | volatile bit-field width | see plan Open items |
| `-mmultiple`, `-mno-string`, `-mbig`, `-mrelocatable`, `-msim`, `-mads` | legacy | low value |

Also:

- `-mcpu=e200zN` implies VLE in GCC (`POWERPC_E200_MASK` = ISEL | VLE), even for
  `e200z6`. In LLVM only `e200z4251n3` implies it (architecture decision 1).
  S32DS projects pass `-mvle` explicitly, so this rarely matters, but a
  makefile that passes only `-mcpu=e200z4` gets Book E code from clang.
- GCC defaults e200 cores to soft-float and needs `-mhard-float` (scalar
  `efs*`) or `-mspe` (vectors); clang defaults z3/z4/z6/z7 to hard-float with
  SPE and defines `__SPE__`. newlib's `setjmp.S` then takes its 64-bit
  `evstdd` path under clang and the 32-bit path under GCC, so `jmp_buf`
  layouts differ between a clang-built and a GCC-built newlib (consistent
  within each).
- `--target=powerpcle-unknown-eabi -mvle` is accepted and produces a
  little-endian VLE object. VLEPEM 2.5.5: fetching VLE instructions from a
  little-endian page is an instruction storage interrupt. GCC rejects it.
- Runtime variants: `build_e200_runtimes.sh` builds 10; GCC ships 37
  (`-print-multi-lib`: each core x soft / `fp` / `spe` x VLE / `booke`). No
  soft-float variant exists for the cores clang defaults to hard-float.

### 10. Predefined macros

| Macro | GCC | clang |
| --- | --- | --- |
| `__PPC_EABI__`, `__embedded__` | yes (`e200.h`, `eabi.h`) | no |
| `_CALL_SYSV` | yes | no |
| `__SPE2__` | with `-mspe2` (`gcc.vle_spe2`) | no (SPE2PIM 2.2.5 names only `__SPE__`) |
| `__LSP_APU__` | with `-mlsp` | no |
| `_SOFT_FLOAT` | e200 default | only for soft-float |
| `__VLE__`, `__PPCVLE__`, `__PPCE200Z<n>__`, `__NO_LWSYNC__`, `__NO_FPRS__` | yes | yes |

`__PPC_EABI__`, `__embedded__` and `__SPE2__` are cheap GNU-compatibility
additions.

### 11. Assembler compatibility with NXP sources

NXP's e200 assembly assembles to the same bytes with clang and GNU as: ten
libgcc `e200crt*.S` files (VLE and Book E), `crtsavfpr.S`, `crtresfpr.S` and
`eabivle.S` (VLE), and the patched newlib `setjmp.S` (VLE, with matching
`-mspe`). Three more `e200crt*.S` files need libgcc build context and failed
with both assemblers. Differences:

- `ppc-asm.h` is a GCC-installed header; clang has none, so newlib's PowerPC
  assembly does not build without supplying one.
- `.section ".eh_frame","aw"` and `".gcc_except_table","aw"` (NXP
  `eabivle-ci.S`, `eabivle-cn.S`) are errors in LLVM MC ("changed section
  flags"). Generic LLVM behaviour.
- `bclr+ 4,2` (newlib Book E `longjmp`) is rejected for every PowerPC CPU.
  GNU accepts it only under `-many`, which GCC always passes. Generic.
- Branch hints: for `beq+`/`beq-` LLVM sets the `at` bits, GNU `-me200z4` the
  old `y` bit. Both are valid (EREF Table 4-27 note), and the e200 ignores
  hints and the `z` bits (Z4RM 3.17.4), so only the bytes differ.

### 12. Runtime pieces GCC provides that LLVM does not

- `__eabi`: GCC's `main` calls it (`e200.h` `NAME__MAIN`; `e_bl __eabi`) to
  set r2/r13. clang does not call it and compiler-rt lacks it. Fine for
  startup code that sets r2/r13 itself (the DEVKIT one does); a GCC-built
  `main` will not link with compiler-rt alone.
- The SPE save/restore routines (`_save64gpr_*`, the `ctr` forms;
  `e200crtsav64gpr*.S`) are absent from compiler-rt. LLVM never calls them;
  only GCC-built objects need them.
- newlib is not built (plan M6). NXP's newlib patch adds `libgloss/ppc_vle`
  (simulator and semihosting syscalls, `sim-crt0.S`) and VLE `setjmp`.

### 13. Stack alignment: Power.org vs PPCEABI

clang keeps r1 16-byte aligned (Power.org 32-bit ABI 3.2.2.1, "The stack
shall be quadword-aligned"); GCC with `-meabi` keeps 8 (PPCEABI p. 5, "Unlike
the SVR4 ABI, the stack pointer (GPR1) shall maintain 8-byte alignment"). For
a 20-byte local buffer, clang allocates 32 bytes and GCC 40, so neither wins
on RAM. Mixed code works unless clang code relies on 16-byte alignment of an
incoming frame (nothing on e200 needs more than 8). Recorded for completeness;
no change suggested.

### 14. Things LLVM already does better or differently on purpose

- `-fstack-protector` works in VLE code; GCC rejects it ("not supported for
  VLE mode").
- PIC and TLS are diagnosed in VLE code; GCC emits Book E sequences its own
  assembler rejects.
- `lbarx`/`lharx`/`stbcx.`/`sthcx.`, `popcntb` and `e_dnh` assemble in VLE,
  as the manuals allow; GNU rejects them.
- GCC's nine `cmpe200gcc-00NN.c` regression inputs (internal compiler
  errors, an illegal `e_subfic` immediate, a bit-field miscompile, isel use)
  all compile with clang, with `isel` used and no bad `e_andi.` mask
  (old-style C needs `-std=gnu89`; 0049 needs `-Wno-error=parentheses`).
- clang's `<spe.h>` has every SPE2PIM intrinsic. GCC's `spe2-api.c` uses 12
  names SPE2PIM lacks (`__ev_select_ltds`, `__ev_fscfh`, ...), and GCC spells
  its SPE2 builtins `__builtin_spe2_*`, clang `__builtin_spe_*`. Both are GNU
  extensions, not gaps.
- GCC has no e200 pipeline model either (only a cost table, `ppce200_cost`),
  so plan M5 is not a GCC-parity item.

### 15. Open items already in the plan (unchanged)

`e_dni`/`se_dni` (no reference encodes them); `se_rfgi`; per-core gating of
Book E MMU instructions and of AltiVec decoding; no time base on
e200z4251n3 while `readcyclecounter` reads SPR 268/269; the upstream SPR
aliases `mtesr`/`mtdear`/`mttcr`/`mtsprg4-7`; `R_PPC_VLE_ADDR20` not emitted;
lld VLE thunks; `EF_PPC_EMB`; GCC-only `__builtin_isel*` builtins.

### 16. Validation coverage

- Static: the ISA audit (all manual tables, 0 unexpected), lit, the codegen
  sweep, the image checker and the 20-example DEVKIT board check.
- Execution: none yet for VLE. The QEMU fork (`/projects/qemu`, branch
  `e200-vle-mpc5744p`) has Q0-Q2 done (Book E boot on e200z446n3/z760n3); Q3
  (VLE) has not started. The copy of `plans/qemu-mpc5744p.md` in this
  repository still shows Q0-Q2 as not started.

## Recommended order

1. Correctness and ABI: the ABI typedefs (2), mixed-mode sections (3),
   rejecting little-endian VLE (9), decorated storage (4).
2. Code size and speed: `se_` size reduction with a VLE-friendly allocation
   order, `e_stmw`/`e_lmw` at `-Os`, 20-bit `e_li` and `se_bgeni`/`se_bmaski`
   (1); small data with `-msdata`/`-G` (6); a decision on `efscmp*` (7).
3. GCC compatibility: `-mcpu=e200z0` (8); `-mstrict-align`, `__PPC_EABI__`,
   `__embedded__`, `__SPE2__` (9, 10); a `ppc-asm.h` and the two generic
   assembler gaps (11).
4. Needs a source or a decision: LSP (5); `e_dni`/`se_dni`; MPC57xx core
   variants.
5. Execution testing: QEMU Q3 (VLE), then run the DEVKIT images under it.
