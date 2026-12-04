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
- The LLVM toolchain assembles and links e200 programs without any GCC
  component (requirement from 2026-12-02): clang's integrated assembler,
  `ld.lld` as the default linker for the PowerPC EABI bare-metal targets, and
  compiler-rt builtins in place of libgcc. The C library is the user's choice
  (newlib or another); it is not a GCC dependency.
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
| EB689 | `EB689.pdf` (Engineering Bulletin, Rev. 0, 2/2008) | `efsmadd`/`evfsmadd` family on e200z3/z6 VLE parts |
| AN4802 | `AN4802.pdf` (MPC57xx e200zx Core Differences, Rev. 0, 10/2013) | Per-core SPE 1.1, SPE2, LSP and FPU options (Table 3) |
| AN4175 | `AN4175.pdf` (MPC5674F to MPC5676R Migration Guide, Rev. 1, 12/2012) | e200z760 has SPE2, e200z759 has SPE 1.1 (sec. 4) |
| MPC5744PRM | `MPC5744PRM-cankao.pdf` (MPC5744PRM Rev. 6.1 set: RM Rev. 6, 06/2016, and Addendum Rev. 2, 10/2017; `539505274-MPC5744PRM-cankao.pdf` has the same text) | e200z4251n3/e200z424 core (14.2, 14.3), core MPU and `mpure`/`mpuwe`/`mpusync` (15.9), register access sizes |
| MPC5674F DS | `MPC5674F_DS.pdf` (data sheet) | e200z760 SPE2 (features, p. 1) |
| SPE2PIM | `228988733-Freescale-Signal-Processing-Extension-2-ISA-Reference-Manual.pdf` (SPE2PIM Rev. 1.0-2, 08/2013, 1,110 pp, sha1 2332c9e3de8dc66a42a9307949492fa0f4b6c344) | C interface: `__ev64_*__` types (2.2.1), alignment (2.2.2), operators (2.2.3, 2.2.4), `<spe.h>` and `__SPE__` (2.2.5); per-intrinsic RTL and "Maps to" assembler forms of SPE 1.1, SPE2 (3.7.1) and EFP2 (3.7.2); prototypes (3.8); SPEFSCR and ACC (3.1); no opcodes. Index: `plans/spe2pim-index.tsv` |

### Reference gaps

These documents are cited by the manuals above but are not in `reference/`:

- **e200z2 core reference manual.** NXP publishes no standalone e200z2 core
  manual (its list covers z0, z1, z3, z4, z6 and z7); e200z2 stays dropped.
- **PowerPC VLE APU Definition v1.01** (cited by Z1RM 1.1). No public copy was
  found. VLEPEM and Power ISA 2.07B Book VLE supersede it for encodings.

Sources added on 2026-12-02: `E500ABIUG.pdf` (third-party mirror of the
Freescale document), `Power-Arch-32-bit-ABI-supp-1.0-Embedded.pdf` (copy hosted
by polyomino.org.uk), `PPCEABI.pdf` and `PowerISA_V2.07B.pdf`.

### SPE and SPE2 references (research, 2026-12-02)

Which cores have which signal-processing unit:

| Core (devices) | Signal processing | Floating point | Source |
| --- | --- | --- | --- |
| e200z1 | none | none | Z1RM |
| e200z3 (MPC5533/4) | SPE APU | EFPU (single, scalar and vector), plus `efsmadd` family on VLE parts | Z3RM 5.10.3, Table 3; EB689 Table 1 |
| e200z4: e200z446n3 (MPC564xA) | SPE 1.1 | EFPU2 | Z4RM 1.1, ch. 6, ch. 7 |
| e200z6 (MPC5553/4/65/66/67) | SPE APU | EFPU, plus `efsmadd` family on the VLE parts MPC5565/6/7 | Z6RM 3.6.3, 3.6.4; EB689 Table 1 |
| e200z759n3 (MPC5676R) | SPE 1.1 | EFPU2 | Z759CRM ch. 5, ch. 6; AN4175 sec. 4 |
| e200z760n3 (MPC5674F) | SPE 2.1 | EFPU2 | Z7RM (z760) ch. 6; MPC5674F data sheet p. 1; AN4175 sec. 4 |
| e200z7260n3 (MPC5775K) | SPE2 | EFPU2, vector | AN4802 Table 3 |
| MPC57xx e200z410/z420/z4201/z4204, e200z710/z720 | none (32x32 GPRs) | scalar | AN4802 Table 3 |
| MPC57xx e200z225/z425/z4251 | LSP (not SPE) | scalar | AN4802 Table 3 |

Consequences for the processor records: `-mcpu=e200z7` cites the e200z760 RM,
whose SPE is SPE 2.1, while e200z759n3 has SPE 1.1, so SPE2 needs its own
feature (NXP GCC uses `-mspe2`) or separate CPU names. The SPE in
`-mcpu=e200z4` (`FeatureEFPU2` implies `FeatureSPE`) is that of e200z446n3; the
MPC57xx e200z4 variants have 32-bit GPRs and no SPE. M7 models SPE 1.1 for
all of them, and `FeatureSPE2` (`spe2`) adds SPE 2.1 to `-mcpu=e200z7`; code
for the e200z759n3 can turn it off with `-mattr=-spe2`.

Manuals in `reference/` that cover SPE 1.1 and EFPU2:

- SPEPEM Rev. 0 (01/2008): instruction pages and encodings of the SPE APU
  and the embedded floating-point APUs.
- EREF and Power ISA 2.07B Book I (categories SPE, SPE.Embedded Float Scalar
  Single/Double, SPE.Embedded Float Vector): cross-check for SPEPEM.
- Core RMs: the implemented subset, SPEFSCR, the SPE interrupts (IVOR32-34)
  and timing. The EFPU2 additions (`efsmax`, `efssqrt`, `evfsaddsub`, ...)
  have instruction pages with encodings in Z4RM ch. 6, Z759CRM ch. 5 and Z7RM
  ch. 5.
- E500ABI and PA32EABI: SPE ABI (64-bit GPR save and restore, `__ev64_opaque__`
  alignment, the `R_PPC_EMB_SPE*` relocations, apuinfo).
- EB689 Rev. 0 (2/2008, added): encodings of `efsmadd`, `efsmsub`,
  `efsnmadd`, `efsnmsub` and their `evfs*` forms on e200z3 and e200z6 VLE
  parts. Z3RM lists only the mnemonics; Z6RM Rev. 0 does not have them.
- AN4802 Rev. 0 (10/2013), AN4175 Rev. 1 (12/2012) and the MPC5674F data sheet
  (all added): the core-to-SPE-version table above.

**SPE2PIM**, "Enhanced Signal Processing Extension and Embedded
Floating-Point Version 2 Auxiliary Processing Units Programming Interface
Manual", Rev. 1.0-2, 08/2013 (NXP), is now in `reference/` as
`228988733-Freescale-Signal-Processing-Extension-2-ISA-Reference-Manual.pdf`
(1,110 pp; NXP lists it behind an account login). It is the C interface:
for each `__ev_*` intrinsic of SPE 1.1, SPE2 and EFP2 it gives the RTL and
the instruction it maps to with its assembler operands, but no opcodes. Z7RM
ch. 6 has only mnemonic tables (Tables 6-3 to 6-13) and timing, so no
document in `reference/` gives the SPE2 binary encodings.

Where the SPE2 encodings are (web search, 2026-12-03):

- SPE2PIM Appendix A names its sources. Rev. 0.904-1 (8/2006) is "Based on
  SPEPIM Rev 0 and Hardware Specification SPE2 APU Rev 0.904" and 0.904-2
  adds confidential markings. Later revisions track SPE2 APU Rev. 0.93 and
  EFP2 Rev. 1.3 (0.93-1, 10/2007), SPE2 APU Rev. 0.94 and EFP2 Rev. 1.4
  (0.94-1, 10/2008), and SPE2 APU Rev. 1.0 (1.0-1, 10/2011). The history
  has no "Rev. 2", so the "SPE2PIM Rev. 2 08/2011" that NXP binutils cites
  is most likely 1.0-1. No PIM revision has had opcodes, and SPEPIM had none
  either.
- The encodings are therefore in Freescale's "Hardware Specification SPE2
  APU" (Rev. 1.0) and "EFP2 rev1.4 spec". Both are internal and were never
  published. No copy was found online. On the NXP community thread "Full
  Power APU list/info?" (2020), the NXP reply says the SPE2.1 specification
  is not public and the PIM documents have no opcodes. The "AMF-DES-T1052"
  that the thread also cites is a QorIQ Layerscape tools slide deck.
- The Z7RM Rev. 2 revision history (NXP PCN 15263) changes only the EFPU
  opcode tables (Tables 5-16, 5-17). Ch. 6 still has no SPE2 encodings.
- The only public encodings are in GNU binutils (from NXP, upstream since
  August 2017) and the NXP GNU tools. Both are GPL and excluded as sources
  here. On the binutils list (2017-08-24), Joseph Myers asked where the
  canonical SPE2/EFP2 documentation is; the thread has no answer.

Needed, not in `reference/`:

1. **SPE2 encodings**: the SPE2 APU hardware specification, obtainable only
   from NXP under NDA (see above). In its place, the user decided on
   2026-12-03 to derive them as a black box from the NXP assembler (M7 item
   7).
2. **SPE PIM**, the SPE APU Programming Interface Manual (Freescale SPEPIM
   Rev. 0, 2004, or ST PM0045 Rev. 3, 09/2013, 315 pp, public on st.com).
   Needed only for C-level SPE support: the `__ev64_opaque__` type, the
   `__ev_*` intrinsics and `spe.h`, which clang does not have today. Not
   needed for the MC layer or code generation. SPE2PIM also lists the SPE 1.1
   intrinsics, so it may be enough.

Not available or out of scope:

- No e200z7260n3 core RM exists (NXP community answer); the S32R274/S32R264
  reference manual, sec. 16.1, has the core overview.
- "EFP2 rev1.4 spec", cited by the NXP GNU release notes, is NXP-internal. The
  core RMs and SPE2PIM cover EFPU2.
- The LSP APU reference manual (cited by AN5092) belongs to the e200z425/z225
  LSP unit, a different APU from SPE. NXP GNU implements it with `-mlsp`.
- EB689 Table 1 lists e200z6 parts with VLE (MPC5565/6/7). Z6RM Rev. 0 does
  not describe VLE, so a later e200z6 RM revision may exist.

## Architecture decisions

1. **`FeatureVLE` ("vle") means "generate and accept VLE code"**, the same as
   GCC's `-mvle`. Choosing an e200 `-mcpu` does not turn it on, because
   z1/z3/z4/z6/z7 run both Book E and VLE pages (Z4RM 3.4; VLEPEM 2.2).
   `HasVLE` predicates every `e_`/`se_` instruction.
2. **VLE instructions live in a new `PPCInstrVLE.td`**, like `PPCInstrSPE.td`.
   The 16-bit formats get a new base class with `field bits<16> Inst` and
   `Size = 2`. The 32-bit VLE formats reuse the existing `I` base class with
   new form classes from VLEPEM App. A.
3. **Shared Book E instructions** are the non-VLE rows of VLEPEM Table B-3,
   kept as opcode/mask pairs in `MCTargetDesc/PPCVLESharedInstrs.def`
   (generated by `plans/tools/gen_vle_shared.py`; the `efs*` rows use the EREF
   and SPEPEM opcodes because Table B-3 copies the `efd*` ones). The asm
   parser and the disassembler test an instruction's encoding against it. A
   `PPCII::VLE` TSFlags bit marks the `e_`/`se_` instructions.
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
6. **Codegen keeps Book E instructions until a late conversion pass.** The
   PPC backend builds Book E opcodes in C++ throughout ISel, lowering, frame
   lowering, spilling and its peepholes (about 2,900 `PPC::` opcode
   references). Parallel VLE ISel patterns, as in the microMIPS model, would
   have to touch most of that code. Instead:
   - ISel, register allocation and the post-RA passes run on Book E
     instructions, so their opcode-based logic (branch analysis, stack-slot
     recognition, peepholes) keeps working.
   - A pre-RA pass, `PPCVLEPrepare`, rewrites the Book E instructions that
     have no single VLE equivalent while virtual registers exist. Examples:
     a compare immediate that only `e_cmp16i`/`e_cmpl16i` (CR0) can hold, an
     `addic`/`subfic`/`twi` immediate outside SCI8, and the two-operand
     `e_or2i`/`e_or2is`/`e_and2i.`/`e_and2is.`/`e_add2is`/`e_mull2i` forms,
     tied so the register allocator can avoid a copy.
   - A late pass, `PPCVLEConversion`, runs after atomic expansion and before
     branch selection. It rewrites every remaining Book E instruction to its
     VLE equivalent, either by an opcode change or by an expansion that needs
     no scratch register. It reports an error for an instruction it cannot
     convert.
   - Code with VLE-specific limits is VLE-aware: the 8-bit `e_stwu`
     displacement in the prologue, CR0-CR3 for compare and branch fields, no
     conditional branches to LR or CTR (early return, if-conversion) and no
     absolute branches.
   - A size-reduction pass then rewrites `e_` forms to `se_` forms where the
     operands fit, and branch selection picks the BD8, BD15 or BD24 form.
   - The asm printer applies the asm parser's VLE check to every
     instruction, so a missed case is an error, not Book E code in a VLE
     section.

   Other backends use late table-driven rewrites in the same way: the X86
   EVEX-to-VEX compression, `Thumb2SizeReduction` and
   `MicroMipsSizeReduction`.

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
  instruction model chapter (and, later, the MPC5744P's e200z4251n3 from
  MPC5744P RM ch. 14-15; see Open items):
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
Design: architecture decision 6. There is no VLE execution environment here
(GDB's psim has no VLE and there is no qemu-ppc with VLE), so validation is
static (see Testing).
1. Done: CR allocation restricted to CR0-CR3 under VLE: BF32 and BI32 name
   CR0-CR3 [VLEPEM 2.3.2, Table A-1].
2. Done: asm printer check that every emitted instruction is VLE or shared
   Book E [VLEPEM 2.2.1, Table B-3]. The shared table also has the e200z4/z7
   byte and halfword reservations [Power ISA 2.07B Book VLE 6.1].
3. Done: `PPCVLEConversion` (late): loads and stores to D/D8 forms,
   immediates to `e_add16i`/`e_li`/`e_lis`/SCI8, rotates to
   `e_rlwinm`/`e_rlwimi`, CR logical to `e_cr*`, branches to `e_b`/`e_bc` and
   `se_blr`/`se_bctr`. Primary opcode 31 instructions stay [VLEPEM 2.2.1,
   2.4, 2.5, ch. 3].
4. Done: `PPCVLEPrepare` (pre-RA): the cases listed in decision 6. Post-RA
   immediate folding stays within what the conversion handles.
5. Done: frame lowering. `e_stwu` holds an 8-bit displacement [VLEPEM D8
   form], so frames of 128 bytes or more use `stwux` with the size in r0
   (NXP GCC does the same). Inline stack probing of a realigned stack probes
   every 128 bytes.
6. Branches:
   - Done: no early return and nothing predicable under VLE. The only
     branches to LR and CTR are the unconditional `se_blr[l]` and
     `se_bctr[l]` [VLEPEM Table B-3], and BO32 has no CTR-plus-condition
     encodings [VLEPEM 2.3.2, Table 2-5].
   - Done: no absolute calls (`e_b` has no AA bit) [VLEPEM Table 2-2].
   - Done: branch selection for BD15 (inverted `e_bc` over `e_b`).
7. Asm printer pseudos: done for the acquire fence (`CFENCE_VLE`, CR0, as
   NXP GCC), `MovePCtoLR` and `llvm.ppc.eieio`. TLS is diagnosed (see Open
   items). PIC is diagnosed (see Open items).
8. Done: 32-to-16-bit size reduction [VLEPEM 2.2.1, ch. 3; register fields
   in Table A-1, immediates in Table 3-2]:
   - `PPCVLESizeReduction` runs after `PPCVLEConversion` at every
     optimization level and replaces an instruction by its `se_` form when
     the operands fit: SD4 loads and stores, `se_li`/`se_bgeni`/`se_bmaski`,
     `se_mr`/`se_mtar`/`se_mfar`, `se_addi`/`se_subi`, `se_bseti`/
     `se_bclri`/`se_andi`/`se_extzb`/`se_extzh`/`se_slwi`/`se_srwi`, the
     CR0 compares `se_cmp[l][i]`, the two-operand ALU forms when the result
     is a source, and the LR/CTR moves. A one-bit and-record or `e_rlwinm`
     compared with 0 whose result is dead becomes `se_btsti` (not for the
     sign bit of a signed compare), and an unsigned compare with 0 whose EQ
     bit alone is read becomes `se_cmpi 0`; both use a backward liveness walk.
   - At `-Os`/`-Oz` it merges the saves and restores of r(N)-r31 into
     `e_stmw`/`e_lmw` when that is shorter and D8 holds the offset.
   - Branch selection picks `se_b`/`se_bc` (BD8: -256 to +254 bytes) for
     `e_b` and CR0 `e_bc` under a bound that counts the largest padding of
     aligned blocks, and lengthens them again if long-branch expansion
     moves code apart.
   - GPRs are allocated r3-r7, r0, r8-r12, then r31 down to r14 under VLE
     (`AltOrders` on GPRC). GCC's order (r24-r31 before r8-r12) gives the
     same code here: `RegisterClassInfo` puts unused callee-saved registers
     last in any order.
   Result on the 112 DEVKIT-MPC5744P sources, 2026-12-03
   (`plans/tools/vle_size_compare.py report`; the clang objects before and
   after are the same clang IR compiled by `llc`, which matches `clang -c`
   byte for byte):

   | Level | clang before | clang after | NXP GCC | after/GCC | 16-bit after (GCC) |
   | --- | --- | --- | --- | --- | --- |
   | `-O0` | 36,648 | 27,578 | 38,600 | 0.71 | 50.5% (42.5%) |
   | `-Os` | 27,896 | 22,016 | 21,240 | 1.04 | 44.5% (39.3%) |
   | `-Oz` | 27,240 | 21,270 | (21,240 at `-Os`) | 1.00 | 45.0% |
   | `-O2` | 30,240 | 24,112 | 22,784 | 1.06 | 42.8% (39.7%) |

   BD8 branches alone save 678 bytes at `-Os`; `e_stmw`/`e_lmw` fire in 2
   functions. The report finds no 32-bit instruction left that has a 16-bit
   form with its operands; 111 at `-Os` would have one with RX registers,
   161 with a destination tied to a source (register hints, open). The rest
   of the gap is instruction count (7,077 against 6,608 at `-Os`): bases
   outside SD4 (VLE-aware base selection), `e_lis` constants (item 10) and
   small data (item 9); see `plans/e200-code-size.md`.
   Base selection is done (`PPCVLEBaseSelect`, before register allocation):
   `-Os` 19,136 (0.90 of GCC), `-Oz` 18,516, `-O2` 20,872 (0.92); see
   "Base selection (cause 4)" in `plans/e200-code-size.md`.
9. Done: small data with `-msdata=eabi` (`-G`, default 8; off by default, as
   in NXP GCC): objects of at most `-G` bytes go in `.sdata`, `.sbss` and
   `.sdata2` [Power.org 32-bit ABI 4.8]; loads and stores are
   `e_lwz rD, sym@sda21(0)` (`R_PPC_EMB_SDA21`) and addresses
   `e_add16i rD, 0, sym@sda21` (`R_PPC_VLE_SDA21`) [Power.org 32-bit ABI
   4.13.6, VLEPIM Table 2-4]; lld supplies r13, r2 or r0. DEVKIT `-Os`:
   18,100 to 17,974 bytes. See `plans/e200-code-size.md`.
10. `e_li` for 17-20-bit constants instead of `lis`/`ori`: done in
    `PPCVLEPrepare` (DEVKIT `-Os` 19,140 to 18,398 bytes). Not started:
    dropping the unused old-SP copy after `stwux`.

### M5: e200 scheduling models
- Pipeline and latency models from each RM's "Instruction Pipeline and
  Execution Timing" chapter. Until then the cores use a generic in-order
  model.

### M6: Toolchain without GCC (required)
1. Done: assembler. Clang's integrated assembler handles VLE (M3); section
   directives may add or omit the `v` flag, as with GNU as.
2. Done: lld.
   - VLE relocations `R_PPC_VLE_REL8` through `R_PPC_VLE_HA16D` [VLEPIM
     Table 2-2, Table 2-4] and `R_PPC_VLE_ADDR20` [Power.org 32-bit ABI
     4.13.5].
   - `PF_PPC_VLE` on segments of `SHF_PPC_VLE` sections; VLE and Book E code
     never share an output section or a VLE segment (error) [VLEPIM 2.2.2].
   - `.PPC.EMB.apuinfo` merged per APU, highest revision [VLEPIM 2.2.1].
   - Small data: `_SDA_BASE_`/`_SDA2_BASE_` 32 KB into their areas, `.sdata`
     next to `.sbss`, `R_PPC_EMB_SDA21`, `R_PPC_VLE_SDA21[_LO]` (with the
     `e_li` rewrite for sdata0) and `R_PPC_VLE_SDAREL_*` [PPCEABI Table 4-2,
     Power.org 32-bit ABI 4.8 and 4.13, VLEPIM Table 2-4, Table 2-5].
   - Gaps in VLE code, and in PF_PPC_VLE segments with `-z separate-code`,
     are filled with `se_illegal` (0x0000) rather than the Book E trap
     word: a gap can start at a halfword, where half of 0x7fe00008 is not
     a VLE instruction (0x0008 is `se_rfi`) [VLEPEM ch. 3, `se_illegal`].
     Found by the image check.
   All checked against NXP GNU ld 2.28 on the same objects.
3. Done: clang driver. `ld.lld` is the default linker of the
   `powerpc*-*-eabi` bare-metal toolchain, which uses compiler-rt. PowerPC
   multilib flags (`-mcpu`, `-mvle`/`-mno-vle`, float ABI) select runtime
   variants from `lib/clang-runtimes/multilib.yaml`.
4. Done: compiler-rt builtins build for e200 (Book E and VLE), with the
   32-bit GPR save/restore functions `_savegpr_m`, `_restgpr_m[_x|_t]` that
   libgcc's crtsavres provided [Power.org 32-bit ABI 3.3.4, 6.1.2], and
   `se_isync` in `__clear_cache` under VLE.
   `plans/tools/build_e200_runtimes.sh` builds the variants and the
   `multilib.yaml`.
5. Done: end to end. With NXP's newlib (the user's C library, not a GCC
   component) in a variant directory, `clang --target=powerpc-unknown-eabi
   -mcpu=e200z4 [-mvle] prog.c` compiles, assembles and links with clang,
   ld.lld and compiler-rt only, for VLE and for Book E.

Using it:
1. Build LLVM with `clang` and `lld` (`build-e200`).
2. Run `plans/tools/build_e200_runtimes.sh`.
3. Put a C library (headers, `libc.a`, `crt0.o`, ...) in
   `build-e200/lib/clang-runtimes/<variant>/{include,lib}`.

### M7: SPE 1.1 and embedded floating point
Sources: SPEPEM, the core RMs, EB689 and Power ISA 2.07B (see "SPE and SPE2
references").
1. Done: audit of the SPE instructions against SPEPEM Table B-1 and the SPE
   opcode tables of Z4RM and Z759CRM (172 rows, identical). Fixed
   `evfscfui` (opcode 0x290, was 650, the `evfsnmadd` opcode) and the
   `evfsctuf`/`evfsctuiz` mnemonics.
2. Done: features.
   - `spfp`: single-precision embedded floating point only, no `efd*`
     (Z3RM 5.10.4; Z6RM 3.6.4). Double is soft-float.
   - `efp-madd`: `efsmadd`, `efsmsub`, `efsnmadd`, `efsnmsub` and their
     `evfs*` forms (EB689 Table 2).
   - `efpu2` implies both and adds 23 instructions (Z4RM Tables 6-16 and
     6-17; the Z759CRM and Z7RM ch. 5 tables are identical).
   - e200z3: `spfp`, `efp-madd`; e200z6: `spfp` (EB689 gives the
     multiply-add only to the e200z6 parts with VLE); e200z4 and e200z7:
     `efpu2`. The assembler rejects `efd*` on all of them.
3. Done: the 31 new instructions in the VLE shared table (Power ISA 2.07B
   Book VLE 7.4). Encodings match NXP GNU `as -me200z4` byte for byte.
4. Done: code generation with the new f32 instructions. Special values follow
   the embedded floating-point rules, as for the efs* instructions LLVM
   already selects: infinities and NaNs give pmax/nmax and denormals give
   zero.
   - EFPU2: `efssqrt` for `llvm.sqrt` (and the strict form), `efsmin`/
     `efsmax` for `minnum`/`maxnum` and `minimumnum`/`maximumnum`. They return
     the non-NaN operand and order -0.0 below +0.0 (Z4RM `efsmin`,
     `efsmax`), as LangRef requires.
   - `efp-madd`: `efsmadd`, `efsmsub`, `efsnmadd`, `efsnmsub` for
     `llvm.fmuladd` (what C emits for `a * b + c` under the default
     `-ffp-contract=on`) and for a `contract` multiply and add or subtract
     whose multiply has one use. The RMs do not say whether the product is
     rounded, so `llvm.fma` stays a call to `fmaf`.
   - A `sqrtf` call that may set errno stays a call: `haveFastSqrt` is false
     with SPE. Partial inlining would add a soft-float compare (SPE
     `LowerSETCC`), and `efssqrt` returns -0.0, not a NaN, for a negative
     operand, so the errno check on the result never fired.
     `-fno-math-errno` gives `efssqrt`.
   - Not used: `efscfh`/`efscth` for half-precision conversions. They turn
     half-precision denormals, which are common values, into zero, so the
     library conversions stay. The `evfs*` vector forms need SPE vector
     types, which LLVM does not model.
   - NXP GCC 4.9 uses none of these instructions, even with `-ffast-math`.
5. Done: `evaddiw` had its register and immediate operand classes swapped,
   and `evsel` printed a literal `crD` (SPEPEM Table B-1).
6. C interface (SPE2PIM). The backend and builtins are done here; the
   clang types, their conversion rules and `<spe.h>` are done by the SPE2PIM
   session (plans/spe2pim.md).
   - Done: the 64-bit SPE vector types (v2i32, v4i16, v8i8, v1i64, v2f32)
     are legal in the 64-bit GPRs, with evldd/evstdd, evmerge* for words, and
     the ATR-SPE calling convention: one 64-bit GPR per vector argument (r3 to
     r10, then an 8-byte aligned stack doubleword), returned in r3, matching
     Power.org Table 3-30. Other vector types keep their one-value-per-element
     breakdown.
   - Done: 203 `llvm.ppc.spe.*` intrinsics and `__builtin_spe_*` builtins for
     the SPE2PIM 3.7.1/3.7.2 operations whose instructions LLVM has, generated
     by `plans/tools/gen_spe_intrinsics.py`. The accumulator is the reserved
     register SPEACC, defined or used by the 78 instructions SPEPEM Table 3-1
     marks. Predicates read one bit of the evcmp CR field
     (ch || cl || any || all).
   - Done: clang passes 64-bit vectors to variadic functions like a long long
     (ATR-SPE 3.2.4), including `va_arg`.
   - Done: constant offsets that fit the 5-bit UIMM scaled by the access size
     use the D-form loads and stores (evldd 24(r3), evlhhesplat 6(r3)); other
     offsets use the indexed forms.
7. Done: SPE2 MC layer (4ee67db6b557). No manual has the encodings, so by
   the user's decision (2026-12-03, "blackbox") they come from probing the NXP
   assembler, never from binutils source:
   - `plans/tools/probe_spe2_encodings.py` assembles each SPE2PIM "Maps to"
     mnemonic with `powerpc-eabivle-as -mspe2`, changes one operand bit at a
     time and derives each field, its bit order, scale and range, then checks
     the layout on three more operand sets. Output: `plans/spe2-encodings.tsv`
     (995 mnemonics: SPE2PIM's 988 and 7 SPE 2.1 ones of Z7RM Tables 6-3,
     6-6 and 6-9 that SPE2PIM lacks).
   - Validation: the probe reproduces the SPEPEM encodings of all 211 SPE 1.1
     and EFPU2 mnemonics LLVM already had, on four operand sets each with a
     different value per field (`plans/tools/check_spe2_probe.py`); no two
     probed words overlap except `evrndwh`/`evrndw` (one instruction,
     SPE2PIM p. 3-743).
   - `PPCInstrSPE2.td` (783 defs, `plans/tools/gen_spe2_td.py`): SPE2PIM
     syntax, accumulator uses and defs from the SPE2PIM pages (they match
     LLVM's SPE 1.1 records on all 209 shared mnemonics), D-form, X-form,
     update and modify loads and stores (SPE2PIM 3.2). Update forms refuse a
     0 displacement and `evxtrd` a 0 offset, as the NXP assembler does.
   - Tests from the probe table (`plans/tools/gen_spe2_tests.py`): every
     SPE2 mnemonic assembled and disassembled in Book E and VLE.
   - Z7RM erratum-like names: `evrndndw[ss|us]` (SPE2PIM `evrnddnw`),
     `evunkpkhihui` (`evunpkhihui`); `evextzh` has no encoding ("use
     evclrh").
   - Not checked by the assembler: rA = 0 in the update and modify forms
     (SPE2PIM 3.2.2, 3.2.3 call it illegal; the NXP assembler and LLVM's
     `lwzu` accept it).
   - The modify forms take a 64-bit rA other than r0 (`SPERC_NOR0`,
     32e3c61675d2): SPE2PIM 3.2.3 keeps the mode, offset and length in
     a0:31.
   - clang: the `spe2` feature and `-mspe2` (SPE2PIM session, a31e47386f5c,
     68d0b3ee6f12).
8. Done: SPE2 intrinsics and builtins (`plans/tools/gen_spe_intrinsics.py`):
   763 `llvm.ppc.spe.*` intrinsics and `__builtin_spe_*` builtins, gated on
   `spe2`, for the SPE2PIM 3.7.1 operations whose instructions are SPE2 only.
   - Arguments in SPE2PIM prototype order, literals as immediates; the "d=a"
     instructions (the `*aa3` dot products, `evinsb`, `evinsh`) take rD as the
     first argument. Record forms are `__builtin_spe_<mn>_rc`.
   - D-form loads and stores take the effective address, as in SPE 1.1, and
     select the D form when the offset fits (`SPEAddr1` for the byte forms).
   - Update forms: `__builtin_spe_<mn>u(void *pp, n)` and `(v, pp, n)`, with
     n of 1-31 units; the intrinsic returns the new effective address, which
     clang stores to `*pp`.
   - Modify forms: `__builtin_spe_<mn>mx(V2i *pa, b)` and `(v, pa, b)`; `*pa`
     is the 64-bit control word (element 0 = a0:31, element 1 = a32:63), and
     the intrinsic returns its new value, which clang stores back. SPE2PIM
     3.6.1.4, the C view of these, is marked "STILL IN DEFINITION".
   - Accumulator uses and defs come from the TableGen records (SPE2PIM pages).
   - Open: `<spe.h>` and the Sema literal ranges (SPE2PIM session).

## Testing
- `llvm/test/MC/PowerPC/vle/`: encoding round-trip for every instruction,
  operand range errors, relocations (`llvm-readobj -r`), section flags.
- `llvm/test/MC/Disassembler/PowerPC/`: VLE decode tables.
- `llvm/test/CodeGen/PowerPC/vle/`: conversion, frame lowering, branch
  selection (BD8 and BD15) and 16-bit size reduction.
- Codegen sweep (`plans/tools/vle_codegen_sweep.sh`): compile the
  `llvm/test/CodeGen/PowerPC` inputs with
  `-mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle`. The asm printer
  check fails on any non-VLE instruction. The output is then reassembled with
  `llvm-mc` and with the NXP GNU `as -mvle` as an independent oracle, and the
  GNU disassembly of both objects is compared. On 2026-12-02: the 117 files
  that fail only with +vle use the classic FPU, VSX, AltiVec, POWER-only
  instructions or TLS. Of the 1,518 outputs both assemblers accept, 1,516
  give the same code. The two differences are `eieio` (GNU `mbar 1`, see
  Open items) and GNU writing the `R_PPC_VLE_HA16A` value into the RELA
  section contents, where LLVM writes 0. On 2026-12-03, after the 16-bit
  size reduction (M4 item 8), the results are the same file for file;
  1,515 outputs now use `se_` instructions, and GNU as assembles them to
  the same code.
- Link check: a C program built with `clang -mcpu=e200z4 [-mvle]` links
  against NXP's newlib with ld.lld and compiler-rt only (M6). All its calls
  land on function entries, except calls to undefined weak functions, which
  lld resolves to the branch itself on PowerPC.
- lld: `lld/test/ELF/ppc32-vle-reloc.s`, `ppc32-vle-sections.s`,
  `ppc32-apuinfo.s` and `ppc32-sda.s`; the results match NXP GNU ld on the
  same objects.
- `clang/test/Driver/`, `clang/test/Preprocessor/`: e200 CPUs, `-mvle`,
  macros.
- Image check (`plans/tools/e200_image_check.py`), using llvm-readobj,
  llvm-objdump and llvm-objcopy only:
  - `smoke ELF [--map] [--hex]` before flashing: entry, PT_LOAD overlaps,
    `PF_PPC_VLE` [VLEPIM 2.2.2], load addresses in flash, copy-down load
    address alignment, RCHW BOOT_ID, VLE bit and reset vector, r1/r2/r13 as
    the startup sets them [PPCEABI pp. 6, 11; Power.org 32-bit ABI 4.8],
    instruction decode, the GNU ld or ld.lld map against the ELF, and the
    Intel HEX or S-record file against the ELF load image.
  - `startup GCC_ELF GCC_MAP LLVM_ELF LLVM_MAP`: the startup code
    instruction by instruction, with address operands compared by symbol
    or role (`start(.data)`, `lma(.data)`, ...), and the maps' input
    sections.
  - `opcodes A_ELF B_ELF`: 16-bit and 32-bit VLE and shared Book E counts,
    mnemonics and per-function code.
  - It relies on llvm-objdump printing the address that a 32-bit
    `lis`/`addi` or `e_lis`/`e_add16i` pair builds, and on llvm-readobj
    naming `PF_PPC_VLE`.
  - `plans/tools/e200_image_example/run.sh` builds a sample startup with
    clang/ld.lld and NXP GCC. On 2026-12-02 the startup matched instruction
    for instruction; the differences were `_SDA_BASE_`/`_SDA2_BASE_` and
    the GNU ld segment flags (Open items). LLVM's `main` and `sum` are
    larger, since `se_` size reduction (M4 item 8) was not done then.
  - Board check (`plans/tools/e200_devkit_check.sh DEVKIT_DIR
    [EXAMPLE...]`): builds the DEVKIT-MPC5744P examples of a
    DEVKIT-Makefile checkout with `TOOLCHAIN=llvm` and with NXP GCC, in a
    copy of the checkout, and runs `smoke` (`--mcpu=e200z4`, the
    `57xx_flash.ld` regions, the `.hex` and `.s19` the build wrote; `make
    flash` programs the ELF), `startup` and `opcodes` on each pair. On
    2026-12-03 all 20 examples built with both toolchains and passed with
    no errors. The startup (`startup.S`, the IVOR vectors and the
    `e_stmv*`/`e_lmv*` interrupt prologue) matched instruction for
    instruction. What differs: GCC links crtbegin/crtend and libgcc's
    `__eabi`, whose `.bss` and `.got2` (0x20 bytes each) the startup copies
    and clears, so `__DATA_SIZE`, `__BSS_SIZE` and `_SDA_BASE_` differ; GNU
    ld's segment flags (Open items); GCC 4.9 keeps small variables in plain
    `.sbss`/`.sdata` or COMMON, where `--gc-sections` cannot drop the
    unused ones; and the float compares (Open items).
    `registers` names every load and store of a device register from the
    example's `MPC5744P.h` (clang's record layouts give the offsets) and
    compares the two images function by function. On 2026-12-03 the 20
    examples exercised 391 registers in 30 module instances (of SIUL2,
    MC_ME, MC_CGM, PLLDIG, INTC, SWT, eDMA, DMAMUX, AIPS, SMPU, PIT, eTimer,
    FlexPWM, SGEN, ADC, FlexCAN, LINFlexD, DSPI, FCCU, C55FMC, MEMU, XBIC,
    XBAR, WKPU and PRAMC), plus UTEST and code flash and the SIUL2
    register protection area, which the header has no module for. No
    register was accessed by only one toolchain; every difference was a
    bit-field access width (Open items).
    The first run also corrected the checker: llvm-objdump decodes
    `e_lmv*`/`e_stmv*` only for an e200z4/z7 `--mcpu`, adjacent 4-byte
    RCHW and reset vector regions count as one, the r1/r2/r13 scan follows
    the startup across its labels (`sram_loop`, `bss_Init_end`, ...), and
    `e_subi rX, rX, 1` after an address pair compares by the symbol it
    adjusts.
- Instruction-set audit (`plans/tools/e200_isa_audit.py [--gnu DIR]`, LLVM
  tools and `reference/` only; the GNU comparison is optional): decodes every
  row of the Book E instruction indexes of Z1RM, Z3RM, Z4RM, Z6RM, Z759CRM
  and Z7RM for that core and re-assembles it; VLEPEM Table B-2 in VLE mode;
  SPEPEM Table B-1; the EFPU2 and SPE 1.1 opcode tables of Z4RM ch. 6,
  Z759CRM Tables 5-16, 5-17, 6-8 to 6-10 and Z7RM Tables 5-16, 5-17; the
  mnemonics of Z3RM Table 112 (its full listing, VLE included); the VLEPIM
  Table A-23 simplified mnemonics; for `-mcpu=e200z4251n3` (`mpc5744p`),
  the mnemonics of MPC5744P RM Tables 15-4 to 15-6, the MPU words of
  15.9.3-15.9.5, the decorated load and store words of Table 34-1, and
  SPEPEM Table B-1 and Z4RM ch. 6 with only the `efs*` rows decoding; and, with `--gnu`, all 32,768 16-bit VLE words against the
  NXP GNU objdump. On 2026-12-03 it found `mcrxr`
  (in all six indexes), `dcbtls`, `dcbtstls`, `dcblc` (Z4RM, Z6RM, Z7RM)
  and `subo[.]`/`subco[.]` (VLEPIM Table A-2) missing; they are added, and
  the run now has no unexpected row. A second pass the same day (adding
  the `mpc5744p` check) found `efscfd` accepted on the single-precision
  cores, though Z4RM Table 6-17, Z759CRM and Z7RM mark it "optional, not
  implemented" and Z3RM/Z6RM do not list it; it now needs double precision
  (`HasSPEFloatDouble`), and rows a table marks "not implemented" must not
  decode. It also found `e_sc` in MPC5744P Table 15-5 (now `vle-esc`). On an
  SPE core the disassembler no longer decodes the rest of primary opcode 4
  as AltiVec (Power ISA 2.07B Figure 1, note 1: SPE excludes Vector). The
  rows it accepts, with the reason for each: floating-point, string and
  `mfapidi`/`mfdcrx`/`mtdcrx` rows
  (unsupported, "Unsupported Instructions" of each RM); `cmp*` (printed as
  `cmpw*`), `msync` (printed as `sync`) and `mbar 0` (printed as `eieio`);
  errors in the manuals (below). A random 32-bit VLE sample (96,000 words)
  against GNU objdump differed only where GNU prints `e_bdnz`/`e_bdz`, knows
  SPE2/LSP/`efd*` or the MPU instructions, ignores reserved bits, or
  rejects `lbarx`, `e_dnh`, the MCSRR context forms and the 64-bit and
  external-PID rows.
- Errors found in the manuals during the audit (the code follows the other
  source in each case):
  - VLEPEM Table B-2/B-3: the `efs*` rows carry the `efd*` opcodes; nine
    `evmwh*aaw`/`*anw` rows are in no other manual, and `evmwhusiaaw`/
    `evmwhusianw` are in SPEPEM's opcode tables only, with no instruction
    page and in no e200 RM.
  - VLEPIM Table A-23: `twlge` is `tw 12` (Table A-19 gives `lge` = 5);
    `subo` maps to `subf` (Table A-2: `subfo`); `e_slwi`/`e_srwi` are listed
    as `e_rlwinm` forms, but VLEPEM defines them as X-form instructions,
    which LLVM uses.
  - SPEPEM Table B-1: `evrndw` shows UIMM in the rB field (the page has
    `rD,rA`).
  - Z6RM Table 3-9: `dcbtlst` for `dcbtls`. Z3RM Tables 106 and 112 and
    Z6RM Table 3-5: `evmwlsmi` for `evmwlumi` (the row says "Low Unsigned").
    Z3RM Table 112 lists `mfdcrx`/`mtdcrx`, which its Table 100 says are
    unsupported.
  - EREF 2.0 (`dsn` page and both opcode tables): `dsn` extended opcode 473;
    Power ISA 2.07B Book II 8.3 gives 483, as NXP GNU `as -many` encodes it.
    LLVM uses 483.
  - MPC5744P RM 34.1: the text gives the decorated syntax as `rT,rB,rA` and
    `rS,rB,rA`; the 34.3 headings, Table 34-1, EREF and Power ISA 2.07B put
    rA (decoration) before rB (address), which LLVM and NXP GNU as use.
- Build directory: `build-e200` (Release + assertions, targets PowerPC;X86).

## Status

| Milestone | State |
| --- | --- |
| M0 Plan | done |
| M1 ELF/binary format | done (apuinfo emission moves to M3 item 8) |
| M2 Features/cores/clang | done |
| M3 MC layer | done |
| M4 Codegen | in progress: items 1-8 done, 9-10 open |
| M5 Scheduling | not started |
| M6 Toolchain without GCC | done (see Open items) |
| M7 SPE 1.1 and embedded FP | done, SPE2 MC layer included; SPE2 intrinsics in the SPE2PIM session |

## Open items

- Done (2026-12-03): `-mcpu=e200z4251n3`, the MPC57xx e200z4 core of the
  DEVKIT-MPC5744P (rev. 2.0 silicon; e200z424 checker core). MPC5744P RM
  14.2-14.3, 15.9 and Tables 15-4 to 15-6; AN4802 Tables 2, 3 and 5. It
  implies VLE ("the base PowerISA 2.06 fixed-length 32-bit instruction set
  is not directly supported"), so `-mvle` is not needed; the multilib flags
  get `-mvle` from the CPU too. New features:
  - `efp-scalar-only` (`FeatureOnlyScalarEFP`, implies `spfp`): 32-bit GPRs,
    scalar `efs*` only. `brinc`, the SPE vector, vector floating-point
    (`evfs*`) and `efd*` instructions are rejected and do not decode; the
    64-bit SPE vector types are not legal, so `<2 x i32>`/`<2 x float>` are
    two GPRs. (`-mcpu=e200z4` legally uses `evldd`/`evstdd`/`evmerge*` for
    them, which would fault on the MPC5744P.) clang defines no `__SPE__`.
  - `mpu`: `mpure`, `mpuwe`, `mpusync` (15.9.3-15.9.5: primary 31, bit 6 =
    1, extended opcodes 946, 978, 566), also in VLE code. NXP GNU objdump
    decodes `mpuwe`.
  - `vle-esc`: `e_sc [ELEV]` (Power ISA 2.07B Book VLE 4.3; listed in Table
    15-5, in none of the e200z1-z7 RMs).
  - `decorated-storage`: `lbdx`, `lhdx`, `lwdx`, `stbdx`, `sthdx`, `stwdx`
    and `dsn` (Power ISA 2.07B Book II ch. 8; EREF 2.0 4.6.1.2.9), and
    `decorated-cache-bypass`: `l[bhw]dcbx`, `st[bhw]dcbx` (MPC5744P RM 34.1,
    Table 34-1), for the Decorated Storage Memory Controller (ch. 34). Primary
    opcode 31, so also in VLE code (Power ISA 2.07B Book VLE ch. 7). NXP GNU
    `as -many` gives the same words. GCC's `vle_decorated.c` test uses
    `lwdx` from inline asm. Found by the completeness review
    (`plans/e200-completeness.md`, finding 4).
  The core also has EFPU2 (with multiply-add), `lbarx`/`lharx`/`stbcx.`/
  `sthcx.`, `e_dnh`/`se_dnh`, `wait`, isel, msync and `e_lmv*`/`e_stmv*`
  (Table 15-5 omits them, but the e200z4 RM 3.15 defines them for the
  family and NXP's MPC5744P interrupt handlers use them). clang defines
  `__PPCE200Z4__` (NXP GCC builds for this core with `-mcpu=e200z4 -mvle`),
  `__VLE__`, `__PPCVLE__`, `__NO_FPRS__`. `build_e200_runtimes.sh` builds an
  `e200z4251n3` variant, and `e200_devkit_check.sh` decodes the DEVKIT
  images for this core. The DEVKIT-Makefile builds use it for clang
  (`LLVM_CPU`, DEVKIT-Makefile 3f384f9; GCC and the EWL directory keep
  `e200z4`): all 20 clang images are byte-identical to the `-mcpu=e200z4`
  ones. Still not modelled:
  - LSP: no LSP APU reference manual is in `reference/` (see "Not available
    or out of scope").
  - `e_dni`/`se_dni` (Table 15-5) and `dsncb` (DMEMCTL0[DBYPDEC]): no
    reference in `reference/` encodes them, and NXP GNU as rejects `dsncb`.
  - The core has no time base (Figure 15-1 has no TBL/TBU), but
    `llvm.readcyclecounter` still reads SPRs 268/269 as on the other cores.
  - `tlbre`/`tlbwe`/`tlbsync` and the other Book E MMU and cache-locking
    instructions are still accepted (they are not in Table 15-5); the asm
    parser does not gate Book E instructions by core.
  - The e200z4201n3 (MPC5744P rev. 1.0, no LSP) and the other MPC57xx
    e200z4/z7 variants of AN4802 Table 3 have no `-mcpu` of their own; their
    manuals are not in `reference/`.
- Done: SPR mnemonics (VLEPIM A.8, `mt<spr> rS` = `mtspr <n>,rS`). The asm
  parser accepts `mt<spr>`/`mf<spr>` for every SPR in Table 2-15 of Z1RM,
  Z4RM and Z7RM (only `mf` for the read-only ones; `mtmmucsr0` and
  `mtmmucsr` for SPR 1012; `mtsprg8`/`mtsprg9` = 604/605), test
  `llvm/test/MC/PowerPC/booke-e200-spr.s`. They are not used for printing:
  the output stays `mtspr`/`mfspr`, except that SPRs 528-531 (IVOR32-35)
  print as the PPC 6xx `mtibatu`/`mtibatl` aliases, which upstream prints
  for every CPU. Left as upstream has them, since upstream tests pin them:
  - `mtesr`/`mfesr`, `mtdear`/`mfdear`, `mttcr`/`mftcr` are the PPC4xx SPRs
    980, 981 and 986 for every CPU, not ESR 62, DEAR 61 and TCR 340, so on
    an e200 they name SPRs the core does not have (an invalid SPR
    reference, Z4RM Table 2-13). Use `mtspr 62, rS` and so on.
  - `mtsprg 4`-`7` and `mtsprg4`-`7` write SPRs 260-263, which Table 2-15
    marks read-only; VLEPIM Table A-22 gives 272 + n (276-279). Reads
    through 260-263 work.
  - `mtsprg n` for n = 8, 9 is not defined: Table A-22's 272 + n gives 280
    and 281, but SPRG8 and SPRG9 are 604 and 605.
  NXP GNU `as -me200z4` follows the manuals on these (62, 61, 340, 276;
  "invalid sprg number" for `mtsprg 8`). It gives the same words for the
  143 test mnemonics it knows, with and without `-mvle`, and rejects
  `mfdsrr0`/`mfdsrr1`, `mfmas*`, `mtdevent`/`mfdevent` and
  `mtmmucsr`/`mfmmucsr`, which Table 2-15 defines.
- The disassembler does not gate by core: for an e200 `--mcpu` it decodes
  AltiVec, 64-bit and external-PID words that the core does not implement
  (an unknown primary-opcode-4 word becomes an AltiVec instruction). The
  asm parser accepts SPE and `lbarx`/`stbcx.` for any core, as upstream
  does; the e200-only additions (`e_lmv*`, `dnh`, EFPU2, SPE2) are gated.
- `R_PPC_VLE_ADDR20` (Power.org ABI 4.13.5) is defined but not emitted: no
  reference gives its assembler syntax.
- `se_rfgi` is in Power ISA 2.07B Book VLE but in none of the e200 RMs, so
  it is not defined. `e_sc` is defined only with `vle-esc` (the
  e200z4251n3; MPC5744P RM Table 15-5).
- `@sdarel` / `R_PPC_SDAREL16` (SVR4 ABI) is not supported: neither ABI in
  `reference/` defines it.
- Thread-local storage is diagnosed in VLE code: VLEPIM Table 2-4 has no
  TLS relocations for split fields, and the Power.org 32-bit ABI Embedded
  (B.2) excludes TLS from the EABI. (NXP GCC emits Book E `addis`/`addi`
  for TLS under `-mvle`, which its own assembler rejects.)
- Position-independent code is diagnosed in VLE code. No reference
  defines it for VLE: VLEPIM is silent, and none of the VLE relocations
  216-233 refers to the GOT or the PLT. The Power.org 32-bit ABI Embedded
  defines the GOT and PLT relocations only on Book E fields (Table 4-9:
  `R_PPC_GOT16*` half16; `R_PPC_PLTREL24` and `R_PPC_LOCAL24PC`, which
  sets up the GOT pointer, low24, bits 6-29 of `bl`, where `e_bl` has BD24
  in bits 7-30), gives EABI files absolute load addresses (5.3) and
  excludes the secure PLT (B.2). Code generation reports each access that
  needs the PIC base, the GOT or the PLT (global, constant pool, jump table
  and block addresses, calls to preemptible functions and libcalls) with
  "position-independent code is not supported in VLE code" and lowers it
  as absolute; code without such accesses compiles. llvm-mc rejects
  `@plt`/`@local` on VLE branches and `@got` on split16 fields, and keeps
  the half16 `@got` forms on `e_lwz`/`e_add16i`. GNU as puts
  `R_PPC_PLTREL24` on `e_bl foo@plt`, which is the Book E `bl` field, not
  BD24.
- GNU-only differences found by the codegen sweep: GNU as -mvle rejects
  `lbarx`/`lharx`/`stbcx.`/`sthcx.` and `popcntb`, which Power ISA 2.07B
  Book VLE and VLEPEM 2.4.7 allow; it assembles `eieio` as `mbar 1` where
  LLVM uses `mbar 0` (both order like eieio, EREF `mbar`).
- Found while sweeping, not VLE-specific and not fixed here: the PPC32 setjmp
  lowering can print `**BASE POINTER**` as a register, and the asm parser
  does not accept quoted symbol names as branch targets.
- M6 gaps, all outside what LLVM codegen or newlib needs today:
  - compiler-rt has no SPE save/restore functions (`_save32gpr_m`,
    `_save64gpr_m`, ...) and no GOT forms (`_g`, which return through a
    `blrl` at `_GLOBAL_OFFSET_TABLE_-4`).
  - lld rejects the EABI relocations llvm-mc never emits (`R_PPC_EMB_NADDR*`,
    `SDAI16`, `SDA2I16`, `SDA2REL`, `RELSEC16`, `RELST_*`, `BIT_FLD`,
    `RELSDA`, `MRKREF` and `R_PPC_EMB_SPE_*`).
  - lld has no VLE thunks: an `e_bl` beyond +-16 MB is an error.
  - lld does not warn when merging raises an APU revision (optional in
    VLEPIM 2.2.1).
  - No C library is built; newlib's own build for VLE is not covered here.
- Found by the image check:
  - Linker-defined small-data bases differ when the script puts `.sdata`
    and `.sbss` inside `.data` and `.bss`, or leaves `.sdata2` empty: lld
    sets `_SDA_BASE_` and `_SDA2_BASE_` to 0, as Power.org 32-bit ABI 4.8.1
    and 4.8.2 and PPCEABI p. 11 say for an executable without those
    sections; NXP GNU ld sets them 32 KB past where the input sections
    went. SDA21 relocations against data outside those sections fail to
    link with both, so only a startup that loads the symbol into r13 or r2
    sees the difference.
  - NXP GNU ld (GNU-only behaviour): it can put a data section (the RCHW)
    in a `PF_PPC_VLE` segment and VLE `.text` in a segment without
    `PF_PPC_VLE`, which VLEPIM 2.2.2 does not allow; and without an
    `ALIGN` on the output section it gives `.data` an unaligned load
    address.
  - Neither toolchain's executables set `EF_PPC_EMB` in `e_flags`, which
    PPCEABI p. 10 asks of EABI objects.
- Found by the board check, not changed here: f32 and f64 compares on SPE
  and EFPU2 cores are compiler-rt calls (`__ltsf2`, `__eqsf2`, ...) unless
  the compare has `nnan` and `ninf` (`-ffinite-math-only`), since upstream
  #153238: `efscmp*` treats NaNs and infinities as normalized numbers when
  invalid exceptions are disabled [SPEPEM p. 5-53, `efscmplt`]. NXP GCC
  uses `efscmp*` in both cases.
- Found by the board check, not changed here (GNU-only behaviour; Power.org
  32-bit ABI 3.1.2.4 gives bit-field layout, not access width): clang
  reads and writes a volatile bit-field through its declared container
  (`vuint32_t`, `vuint16_t`, `vuint8_t`), as NXP GCC does with
  `-fstrict-volatile-bitfields`. NXP GCC 4.9 by default, and S32DS does not
  change it, narrows a field that fills an aligned byte or halfword of a
  32-bit register to a byte or halfword access, and reads a field of an
  8- or 16-bit register with the aligned 32-bit word around it. In 15 of
  the 20 DEVKIT examples this gives different accesses: `LINFlexD.BDRL.B.DATA0
  = c` is a byte store with GCC and a 32-bit read-modify-write with clang
  (12 examples), likewise LINFlexD `BDRM` and SGEN `CTRL`; ADC `CDR` and
  FlexCAN `MB.CS` timestamp reads are 16-bit with GCC and 32-bit with
  clang; eDMA `TCD.CITER`/`CSR` and SIUL2 `GPDO` reads are 32-bit with GCC
  and 16-/8-bit with clang. `-ffine-grained-bitfield-accesses` does not
  reproduce GCC: it splits every bit-field run into byte and halfword
  accesses (MSCR, PLLDIG, UARTSR, ...).
  Checked against the MPC5744P Reference Manual (MPC5744PRM Rev. 6 with
  Addendum Rev. 2, `reference/MPC5744PRM-cankao.pdf`), clang's accesses are
  valid in all 20 examples:
  - LINFlexD `BDRL`: Table 52-3 (52.3.4.7) allows every access in UART
    buffer mode and LIN mode, which the examples use (`UARTCR = 0x0033`,
    TFBM = 0); writing byte 0 starts transmission. In UART FIFO mode
    (TFBM = 1, needed for DMA transmit) a read or any write but byte 0 is
    an IPS transfer error, so clang's read-modify-write of `DATA0` would
    fail there and GCC's byte store would not. `BDRM` (Table 52-4): in UART
    mode any write is an error, and in FIFO mode any read but byte 4; both
    compilers read it as a word.
  - SIUL2 `GPDO`: 8-, 16- and 32-bit accesses (16.2.13).
  - eDMA `TCD.CITER`/`CSR` are 16-bit registers; no rule forbids GCC's
    32-bit read over two of them, and the peripheral bridge supports
    32-, 16- and 8-bit accesses (19.3.1).
  - ADC `CDR` is a 32-bit register whose `VALID` "is automatically cleared
    when data is read" (36.4.19); clang's read includes it. The examples
    wait on `ISR[ECH]`, not `VALID`.
  - FlexCAN: reading an Rx MB's C/S word locks it and reading `TIMER`
    unlocks it (45.4.6.3); both images read the C/S word as a word before
    the timestamp, so they lock and unlock alike.
  - SGEN `CTRL`: chapter 38 has no access-size rule.
  The registers that take only 32-bit accesses (SIUL2 `MIDR1/2`, `IFMCR`,
  `IFCPR`, `MSCR`, `IMCR`, `MPGPDO`; XBAR, XBIC, SMPU, EIM, PRAMC, PFLASH,
  STM and SWT: 16.2.x, 17.2, 18.5, 20.2, 24.2, 30.2, 31.4, 42.3, 43.3) are
  in `plans/tools/mpc5744p_access_rules.tsv`; `registers --rules` found no
  violation in either toolchain's images, and reports the byte accesses to
  `SIUL2.MSCR` that `-ffine-grained-bitfield-accesses` makes.
