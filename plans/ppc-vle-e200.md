# PowerPC VLE and e200 cores in LLVM: implementation plan

Branch: `ppc-e200-vle-claude` (from `main` @ 24b1941da3f6).

## Goal

1. Add the PowerPC Variable-Length Encoding (VLE) instruction category to the
   LLVM PowerPC backend: assembler, encoder, printer, disassembler, ELF object
   support, and code generation.
2. Add the e200 cores `e200z1`, `e200z3`, `e200z4`, `e200z6` and `e200z7` as
   `-mcpu` targets, each with the feature set its reference manual documents.

`e200z2` is out of scope. There is no e200z2 reference manual in `reference/`.

## Ground rules

- Every encoding, operand range, relocation and per-core feature cites a
  document in `reference/`, using the manual name and its section, table or
  figure, for example `VLEPEM Table B-3` or `VLEPIM Table 2-4`.
- The NXP GCC 4.9 / binutils 2.28 patches in
  `S32DS/build_tools/powerpc-eabivle-4_9/patches_applied` are used only where
  the manuals are silent, such as assembler syntax and predefined macros. Each
  such use is called out as "GNU compatibility" with the reason.
- The NXP binaries in `S32DS/build_tools/powerpc-eabivle-4_9/bin` may be run
  locally as a differential oracle. Committed tests never depend on them.
- Code follows the LLVM Coding Standards and the existing PowerPC backend
  layout and naming: `PPC` prefixes, TableGen records in CamelCase, and VLE
  instruction records named after the mnemonic in upper case (`E_ADD16I`,
  `SE_MR`).

## Reference map

| Short name | File | Used for |
| --- | --- | --- |
| VLEPEM | `VLEPEM.pdf` (VLE Programming Environments Manual, Rev. 0, 2007) | Instruction pages (ch. 3), formats (App. A), opcode tables (App. B, Tables B-2/B-3) |
| VLEPIM | `VLEPIM.pdf` (VLE Programming Interface Manual, Rev. 1, 2006) | ELF: apuinfo (2.2.1), SHF/PF_PPC_VLE (2.2.2), relocations (2.2.3); simplified mnemonics (App. A) |
| EREF | `EREFRM.pdf` (EREF, Freescale) | Book E / EIS instruction definitions shared with VLE |
| SPEPEM | `SPEPEM.pdf` | SPE and embedded floating-point APUs |
| BookE | `IBM_Enhanced_PowerPC_Architecture_Book_E_Ver_1.0_200205.pdf`, `BOOK_EUM.pdf` | Book E base architecture |
| PEM / Books I-III | `IBM_PowerPC_*` | Classic PowerPC UISA/VEA/OEA |
| Z1RM | `e200z1RM.pdf` | e200z1 instruction set and pipeline |
| Z3RM | `um0434-e200z3-...pdf` (ST UM0434) | e200z3 instruction set and pipeline |
| Z4RM | `e200Z4.pdf` | e200z4 instruction set and pipeline |
| Z6RM | `E200Z6_RM.pdf` | e200z6 instruction set and pipeline |
| Z7RM | `e200z760RM.pdf`, `e200z759CRM.pdf` | e200z7 instruction set and pipeline |
| Z0RM | `E200Z0.pdf` | Cross-check only (e200z0 is VLE-only; not a deliverable) |
| PPCEABI | `PPCEABI.pdf` (PowerPC Embedded ABI v1.0, 1995) | `R_PPC_EMB_*` relocations (Table 4-2), small-data sections and registers (ch. 3, 4) |
| E500ABI | `E500ABIUG.pdf` (e500 ABI User's Guide Rev. 1.0, 2003) | Calling sequence, SPE register usage, stack frame, apuinfo base format |
| PA32EABI | `Power-Arch-32-bit-ABI-supp-1.0-Embedded.pdf` (Power.org, 2011) | Successor of the e500 ABI: small data areas (4.8), relocations (4.13.6) incl. `R_PPC_VLE_ADDR20` (233) and the EMB SPE relocations |
| ISA207 | `PowerISA_V2.07B.pdf` | Book VLE of the Power ISA (the last ISA to include it); cross-check for VLEPEM |

### Reference gaps

These documents are cited by the manuals above but are not in `reference/`:

- **e200z2 core reference manual.** NXP publishes no standalone e200z2 core
  manual (its list covers z0, z1, z3, z4, z6 and z7); e200z2 stays dropped.
- **PowerPC VLE APU Definition v1.01** (cited by Z1RM 1.1). No public copy was
  found. VLEPEM and Power ISA 2.07B Book VLE supersede it for encodings.

Sources added on 2026-12-02: `E500ABIUG.pdf` (third-party mirror of the
Freescale document), `Power-Arch-32-bit-ABI-supp-1.0-Embedded.pdf` (copy hosted
by polyomino.org.uk), `PPCEABI.pdf` and `PowerISA_V2.07B.pdf`.

## Architecture decisions

1. **`FeatureVLE` ("vle") means "generate and accept VLE code"**, the same as
   GCC's `-mvle`. Choosing an e200 `-mcpu` does not turn it on, because
   z1/z3/z4/z6/z7 run both Book E and VLE pages (Z4RM 3.4; VLEPEM 2.2).
   `HasVLE` predicates every `e_`/`se_` instruction.
2. **VLE instructions live in a new `PPCInstrVLE.td`**, like `PPCInstrSPE.td`.
   The 16-bit formats get a new base class with `field bits<16> Inst` and
   `Size = 2`. The 32-bit VLE formats reuse the existing `I` base class with
   new form classes from VLEPEM App. A.
3. **Shared Book E instructions** (VLEPEM Table 3-1 / Table B-2, mostly
   primary opcode 31 and opcode 4) are marked with a new TSFlags bit, `VLE`
   shared. In a VLE section the asm parser and disassembler accept only `e_`
   and `se_` instructions plus those shared ones.
4. **VLE mode follows the subtarget (`+vle`), as GNU as `-mvle` does.**
   - With `+vle` the asm parser accepts `e_`/`se_` instructions and the
     shared Book E instructions, and rejects the rest. GNU as behaves the
     same way: under `-mvle`, `addi`, `li` and `blr` are "unrecognized
     opcode", `add` and `mr` assemble unchanged, and `nop` becomes `se_nop`.
   - The ELF streamer sets `SHF_PPC_VLE` (VLEPIM 2.2.2) on every section that
     receives an instruction, and emits `.PPC.EMB.apuinfo` (VLEPIM 2.2.1).
     GNU as does the same, including for sections declared without `v`.
   - The disassembler takes VLE mode from the subtarget. llvm-objdump picks it
     per section from `SHF_PPC_VLE`.
5. **e200z6 is modelled without VLE.** `E200Z6_RM.pdf` (Rev. 0, 2004/2006)
   never mentions VLE. `-mcpu=e200z6 -mvle` is accepted, because features are
   orthogonal, but it is not backed by the manual.
6. **Codegen** follows the microMIPS model in the Mips backend:
   - ISel patterns for VLE instructions are predicated `HasVLE`.
   - Book E instructions that have no VLE encoding get `NotVLE` where a VLE
     pattern replaces them.
   - C++ that builds opcodes directly (frame lowering, branch handling,
     spills) goes through subtarget-aware opcode helpers.
   - A late size-reduction pass rewrites 32-bit `e_` forms to 16-bit `se_`
     forms when the operands fit.

## Milestones

Each milestone lands as a series of atomic commits with lit tests.

### M0: Plan (this file)

### M1: ELF and binary-format support for VLE
- `R_PPC_VLE_REL8` (216) through `R_PPC_VLE_SDAREL_HA16D` (232) in
  `ELFRelocs/PowerPC.def` [VLEPIM Table 2-4].
- `SHF_PPC_VLE` and `PF_PPC_VLE` = `0x10000000` in `BinaryFormat/ELF.h`
  [VLEPIM 2.2.2].
- llvm-readobj/readelf flag printing and ObjectYAML round-trip for the new
  flags and relocations.
- An assembler section flag for `SHF_PPC_VLE` in `.section`. The letter (`v`)
  is GNU compatibility; VLEPIM does not define assembler syntax.

### M2: Subtarget features, cores and clang driver
- `FeatureVLE` plus the `HasVLE`/`NotVLE` predicates.
- Processor records for e200z1, z3, z4, z6 and z7, built from each RM's
  instruction model chapter:
  - Z1RM ch. 3
  - Z3RM 3.3/3.4 and ch. 5
  - Z4RM 3.1-3.15
  - Z6RM 3.2-3.6
  - Z7RM 3.1-3.14

  The records cover Book E, isel, msync, SPE (APU 1.1), embedded FP (EFPU2
  on z4/z7), wait, cache locking, and no classic FPU and no 64-bit
  instructions (all RMs, "Unsupported Instructions").
- A new `DirectiveE200` (scheduling directive) for profitability hooks.
- clang:
  - Accept the CPU names in `-mcpu` and `-mtune`.
  - Add `-mvle`/`-mno-vle`.
  - Predefine `__VLE__` and `__PPCVLE__` when VLE is on, and
    `__PPCE200Z<n>__` per core (GNU compatibility with NXP GCC 4.9.4; the
    manuals define no macros).
  - Default to soft-float unless SPE/EFPU is on.

### M3: VLE in the MC layer
1. Register classes for the 16-bit forms: RX/RY/RZ = r0-r7, r24-r31 and
   ARX/ARY = r8-r23 [VLEPEM Table A-1]. Add CR0-CR3 field and bit classes for
   BF32/BI32 and CR0 bits for BI16 [VLEPEM 2.3.2, Table A-1].
2. Instruction formats BD8, C, IM5, OIM5, IM7, R, RR, SD4, BD15, BD24, D8,
   I16A, I16L, M, SCI8 and LI20 [VLEPEM App. A]. Reuse the D, X and XL forms
   where the layout is identical [VLEPEM Table B-3].
3. Operands, each with an encoder, decoder, parser and printer:
   - `sci8` (F/SCL/UI8 synthesis) [VLEPEM 3.2, App. A note]
   - OIM5 (1-32) [VLEPEM Table 3-2]
   - SD4 byte, halfword and word scaled displacements
   - D8 displacement
   - I16A/I16L split immediates
   - LI20 split immediate
   - BD8/BD15/BD24 branch targets
4. All instructions of VLEPEM Table B-3 whose form is VLE-specific, one
   format family per commit. Then the e200z4/z7 additions: `e_lmv*`/`e_stmv*`
   [Z4RM 3.15, Z7RM 3.14] and `e_dnh`/`se_dnh` [Z4RM 3.11.1, Z7RM 3.10.1].
5. Mark the shared Book E instructions [VLEPEM Table 3-1] and enforce the VLE
   and non-VLE instruction sets per section.
6. Fixups and relocations:
   - BD8/BD15/BD24 → `R_PPC_VLE_REL8/15/24`
   - `@l/@h/@ha` on split16 fields → `LO16A/D`, `HI16A/D`, `HA16A/D`
   - SDA forms → `SDA21`, `SDA21_LO`, `SDAREL_*` [VLEPIM Table 2-4]
7. Simplified mnemonics [VLEPIM App. A].
8. `SHF_PPC_VLE` marking and the `.PPC.EMB.apuinfo` note, VLE id 0x0104 rev 1
   [VLEPIM 2.2.1].
9. Disassembler VLE mode with 16-bit and 32-bit decoder tables, plus
   llvm-objdump section-based mode selection.

### M4: VLE code generation
- ISel patterns for VLE arithmetic, logical, compare, load/store, rotate and
  branch instructions. Map immediates to `e_add16i`, `e_add2i.`, `e_li` and
  `e_lis`, `e_or2i`, and SCI8 by range.
- Branch constraints:
  - CR field restricted to CR0-CR3 for `e_bc` and to CR0 for `se_bc`
    [VLEPEM 2.3.2].
  - No CTR-plus-condition branches (BO32 Table 2-5).
  - A branch selector for the BD8 → BD15 → BD24 ranges.
- Frame lowering, prologue/epilogue, spills and reloads use `e_stw`/`e_lwz`,
  `e_stmw`/`e_lmw`, `se_mflr`/`se_mtlr` and `se_blr`.
- 32→16-bit size reduction pass (`se_` forms) [VLEPEM 2.2.1, register limits].
- Small data: `R_PPC_VLE_SDA21` on `e_add16i` and EMB SDA21 on loads/stores,
  pending the EABI reference [VLEPIM 2.2.3 note].

### M5: e200 scheduling models
- Pipeline and latency models from each RM's "Instruction Pipeline and
  Execution Timing" chapter. Until then the cores use a generic in-order
  model.

### M6: lld (stretch)
- Apply the VLE relocations.
- Keep `SHF_PPC_VLE` output sections separate and set `PF_PPC_VLE` on their
  segments [VLEPIM 2.2.2].
- Merge `.PPC.EMB.apuinfo` [VLEPIM 2.2.1].

## Testing
- `llvm/test/MC/PowerPC/vle/`: encoding round-trip for every instruction,
  operand range errors, relocations (`llvm-readobj -r`), section flags.
- `llvm/test/MC/Disassembler/PowerPC/`: VLE decode tables.
- `llvm/test/CodeGen/PowerPC/vle/`: ISel and frame lowering.
- `clang/test/Driver/`, `clang/test/Preprocessor/`: e200 CPUs, `-mvle`,
  macros.
- Build directory: `build-e200` (Release + assertions, targets PowerPC;X86).

## Status

| Milestone | State |
| --- | --- |
| M0 Plan | done |
| M1 ELF/binary format | done (apuinfo emission moves to M3 item 8) |
| M2 Features/cores/clang | done |
| M3 MC layer | next: 16-bit base class, C/R/RR forms, VLE GPR classes |
| M4 Codegen | not started |
| M5 Scheduling | not started |
| M6 lld | not started |
