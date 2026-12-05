# Reference manuals

The PowerPC VLE, e200, SPE and EABI support in this fork is written from the
documents in this directory. They are kept in the tree so that each encoding,
operand range, relocation and per-core feature can be checked against its
source. This directory is specific to the fork and is not part of upstream
LLVM.

## How the code links to the manuals

- Code comments and tests cite a manual by its short name and the section,
  table, figure or page, for example `VLEPEM Table B-3` or `SPE2PIM p. 3-418`.
- A commit that implements something from a manual names the file in a
  trailer, one line per manual, and gives the section in the message text:

  ```
  Reference: reference/VLEPEM.pdf
  ```

- To list the commits that rest on one manual:

  ```
  git log --grep='^Reference: reference/VLEPEM.pdf'
  ```

## Short names

| Short name | File | Document | Used for |
| --- | --- | --- | --- |
| VLEPEM | `VLEPEM.pdf` | VLE Programming Environments Manual, Rev. 0, 2007 | Instruction pages (ch. 3), formats (App. A), opcode tables (App. B) |
| VLEPIM | `VLEPIM.pdf` | VLE Programming Interface Manual, Rev. 1, 2006 | ELF: apuinfo (2.2.1), `SHF_PPC_VLE`/`PF_PPC_VLE` (2.2.2), relocations (2.2.3); simplified mnemonics (App. A) |
| EREF | `EREFRM.pdf` | EREF: A Programmer's Reference Manual for Freescale Embedded Processors | Book E and EIS instructions shared with VLE |
| SPEPEM | `SPEPEM.pdf` | SPE Programming Environments Manual | SPE and embedded floating-point APUs |
| SPE2PIM | `228988733-Freescale-Signal-Processing-Extension-2-ISA-Reference-Manual.pdf` | SPE2 and EFP2 Programming Interface Manual, Rev. 1.0-2, 08/2013 | C interface, `<spe.h>`, per-intrinsic semantics and assembler forms of SPE 1.1, SPE2 and EFP2; no opcodes |
| BookE | `IBM_Enhanced_PowerPC_Architecture_Book_E_Ver_1.0_200205.pdf`, `BOOK_EUM.pdf` | Book E: Enhanced PowerPC Architecture, Version 1.0, 2002 | Book E base architecture |
| PEM, Books I-III | `IBM_PowerPC_*.pdf` | PowerPC Programming Environments Manual and Architecture Books I-III, Version 2.01 | Classic PowerPC UISA, VEA and OEA |
| ISA207 | `PowerISA_V2.07B.pdf` | Power ISA Version 2.07 B | Book VLE (the last Power ISA to include it), Book III-E, decorated storage |
| Z0RM | `E200Z0.pdf` | e200z0 Core Reference Manual | Cross-check only |
| Z1RM | `e200z1RM.pdf` | e200z1 Core Reference Manual | e200z1 instruction set and pipeline |
| Z3RM | `um0434-e200z3-powerpc-core-reference-manual-stmicroelectronics.pdf` | e200z3 Core Reference Manual (ST UM0434) | e200z3 instruction set and pipeline |
| Z4RM | `e200Z4.pdf` | e200z4 Core Reference Manual | e200z4 instruction set and pipeline, EFPU2 |
| Z6RM | `E200Z6_RM.pdf` | e200z6 Core Reference Manual | e200z6 instruction set and pipeline |
| Z7RM | `e200z760RM.pdf` | e200z760n3 Core Reference Manual | e200z7 instruction set and pipeline |
| Z759CRM | `e200z759CRM.pdf` | e200z759n3 Core Reference Manual | e200z7 with SPE 1.1 |
| PPCEABI | `PPCEABI.pdf` | PowerPC Embedded Application Binary Interface, Version 1.0, 1995 | `R_PPC_EMB_*` relocations, small data sections and registers |
| E500ABI | `E500ABIUG.pdf` | PowerPC e500 ABI User's Guide, Rev. 1.0, 2003 | Calling sequence, SPE register usage, apuinfo base format |
| PA32EABI | `Power-Arch-32-bit-ABI-supp-1.0-Embedded.pdf` | Power Architecture 32-bit ABI Supplement 1.0, Embedded (Power.org, 2011) | Small data areas (4.8), relocations (4.13), SPE argument passing |
| EB689 | `EB689.pdf` | Engineering Bulletin EB689, Rev. 0, 2/2008 | `efsmadd` and `evfsmadd` families |
| AN4802 | `AN4802.pdf` | MPC57xx e200zx Core Differences, Rev. 0, 10/2013 | Per-core SPE, LSP and FPU options |
| AN4175 | `AN4175.pdf` | MPC5674F to MPC5676R Migration Guide, Rev. 1, 12/2012 | e200z760 has SPE2, e200z759 has SPE 1.1 |
| MPC5674F DS | `MPC5674F_DS.pdf` | MPC5674F data sheet | e200z760 SPE2 |
| MPC5744PRM | `MPC5744PRM-cankao.pdf` | MPC5744P Reference Manual, Rev. 6, 06/2016, with Addendum Rev. 2, 10/2017 | e200z4251n3 core (ch. 14, 15), core MPU, decorated storage (ch. 34), register access sizes |

`plans/ppc-vle-e200.md` lists the documents that the manuals cite but that are
not available, and what each gap leaves open.
