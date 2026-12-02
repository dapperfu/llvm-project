## VLE branches: BD8 (se_b[l], se_bc), BD15 (e_bc[l]) and BD24 (e_b[l]) forms
## (VLE Programming Environments Manual (VLEPEM), Rev. 0, Appendix A and
## Table B-3), their R_PPC_VLE_REL8/15/24 relocations (VLE Programming
## Interface Manual (VLEPIM), Rev. 1, Table 2-4) and the simplified mnemonics
## of VLEPIM Appendix A.5 and Table A-23. Conditional branches print with the
## simplified mnemonics, as GNU objdump does.

# RUN: llvm-mc -triple=powerpc -mattr=+vle %s | FileCheck %s --check-prefix=ASM
# RUN: llvm-mc -triple=powerpc -mattr=+vle -filetype=obj %s -o %t.o
# RUN: llvm-objdump -d --mattr=+vle --no-leading-addr %t.o | \
# RUN:   FileCheck %s --check-prefix=OBJ
# RUN: llvm-readobj -r %t.o | FileCheck %s --check-prefix=REL

back:
# ASM: se_b back
# OBJ: e8 00 se_b 0x0 <back>
  se_b back
# ASM: se_bl back
# OBJ: e9 ff se_bl 0x0 <back>
  se_bl back
# ASM: se_beq back
# OBJ: e6 fe se_beq 0x0 <back>
  se_bc 1, 2, back
# ASM: se_bge fwd
# OBJ: e0 43 se_bge 0x8c <fwd>
  se_bc 0, 0, fwd
# ASM: e_b back
# OBJ: 79 ff ff f8 e_b 0x0 <back>
  e_b back
# ASM: e_bl fwd
# OBJ: 78 00 00 81 e_bl 0x8c <fwd>
  e_bl fwd
# ASM: e_beq 1, back
# OBJ: 7a 16 ff f0 e_beq 1, 0x0 <back>
  e_bc 1, 6, back
# ASM: e_bnsl 3, fwd
# OBJ: 7a 0f 00 79 e_bnsl 3, 0x8c <fwd>
  e_bcl 0, 15, fwd
# ASM: e_bdnz back
# OBJ: 7a 20 ff e8 e_bdnz 0x0 <back>
  e_bc 2, 0, back
# ASM: e_bdz fwd
# OBJ: 7a 30 00 70 e_bdz 0x8c <fwd>
  e_bc 3, 0, fwd
# ASM: e_beq back
# OBJ: 7a 12 ff e0 e_beq 0x0 <back>
  e_beq back
# ASM: e_bne 1, fwd
# OBJ: 7a 06 00 68 e_bne 1, 0x8c <fwd>
  e_bne 1, fwd
# ASM: e_blt 2, back
# OBJ: 7a 18 ff d8 e_blt 2, 0x0 <back>
  e_blt 2, back
# ASM: e_bgel 3, fwd
# OBJ: 7a 0c 00 61 e_bgel 3, 0x8c <fwd>
  e_bgel 3, fwd
# ASM: e_ble back
# OBJ: 7a 01 ff d0 e_ble 0x0 <back>
  e_ble back
# ASM: e_bgt 1, back
# OBJ: 7a 15 ff cc e_bgt 1, 0x0 <back>
  e_bgt 1, back
# ASM: e_bso fwd
# OBJ: 7a 13 00 54 e_bso 0x8c <fwd>
  e_bso fwd
# ASM: e_bns 3, fwd
# OBJ: 7a 0f 00 50 e_bns 3, 0x8c <fwd>
  e_bns 3, fwd
# ASM: e_bso back
# OBJ: 7a 13 ff c0 e_bso 0x0 <back>
  e_bun back
# ASM: e_bns back
# OBJ: 7a 03 ff bc e_bns 0x0 <back>
  e_bnu back
# ASM: e_ble back
# OBJ: 7a 01 ff b8 e_ble 0x0 <back>
  e_bng back
# ASM: e_bge back
# OBJ: 7a 00 ff b4 e_bge 0x0 <back>
  e_bnl back
# ASM: e_bdnz back
# OBJ: 7a 20 ff b0 e_bdnz 0x0 <back>
  e_bdnz back
# ASM: e_bdz fwd
# OBJ: 7a 30 00 38 e_bdz 0x8c <fwd>
  e_bdz fwd
# ASM: e_bdnzl back
# OBJ: 7a 20 ff a9 e_bdnzl 0x0 <back>
  e_bdnzl back
# ASM: e_bdzl fwd
# OBJ: 7a 30 00 31 e_bdzl 0x8c <fwd>
  e_bdzl fwd
# ASM: e_bgt 1, back
# OBJ: 7a 15 ff a0 e_bgt 1, 0x0 <back>
  e_bt 5, back
# ASM: e_bne 3, fwd
# OBJ: 7a 0e 00 28 e_bne 3, 0x8c <fwd>
  e_bf 14, fwd
# ASM: se_beq back
# OBJ: e6 cc se_beq 0x0 <back>
  se_beq back
# ASM: se_bne fwd
# OBJ: e2 11 se_bne 0x8c <fwd>
  se_bne fwd
# ASM: se_blt back
# OBJ: e4 ca se_blt 0x0 <back>
  se_blt back
# ASM: se_bge fwd
# OBJ: e0 0f se_bge 0x8c <fwd>
  se_bge fwd
# ASM: se_bgt back
# OBJ: e5 c8 se_bgt 0x0 <back>
  se_bgt back
# ASM: se_ble fwd
# OBJ: e1 0d se_ble 0x8c <fwd>
  se_ble fwd
# ASM: se_bso back
# OBJ: e7 c6 se_bso 0x0 <back>
  se_bso back
# ASM: se_bns fwd
# OBJ: e3 0b se_bns 0x8c <fwd>
  se_bns fwd
# ASM: se_bso back
# OBJ: e7 c4 se_bso 0x0 <back>
  se_bt 3, back
# ASM: se_ble fwd
# OBJ: e1 09 se_ble 0x8c <fwd>
  se_bf 1, fwd
# ASM: e_b ext
# OBJ: 78 00 00 00 e_b 0x7c <back+0x7c>
  e_b ext
# ASM: e_bl ext
# OBJ: 78 00 00 01 e_bl 0x80 <back+0x80>
  e_bl ext
# ASM: e_beq 2, ext
# OBJ: 7a 1a 00 00 e_beq 2, 0x84 <back+0x84>
  e_beq 2, ext
# ASM: se_b ext
# OBJ: e8 00 se_b 0x88 <back+0x88>
  se_b ext
# ASM: se_bne ext
# OBJ: e2 00 se_bne 0x8a <back+0x8a>
  se_bne ext
fwd:
# ASM: se_isync
# OBJ: 00 01 se_isync
  se_isync

## Branches to undefined symbols need relocations.
# REL: 0x7C R_PPC_VLE_REL24 ext 0x0
# REL: 0x80 R_PPC_VLE_REL24 ext 0x0
# REL: 0x84 R_PPC_VLE_REL15 ext 0x0
# REL: 0x88 R_PPC_VLE_REL8 ext 0x0
# REL: 0x8A R_PPC_VLE_REL8 ext 0x0
