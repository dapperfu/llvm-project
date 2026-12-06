# On 32-bit big-endian EABI targets the line table minimum instruction length
# and the CIE code alignment factor are 2, so line entries and CFA changes at
# 2-byte VLE offsets keep their exact addresses. Other PowerPC triples keep 4.

# RUN: llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4251n3 -filetype=obj %s -o %t.o
# RUN: llvm-dwarfdump --debug-line %t.o | FileCheck %s
# RUN: llvm-dwarfdump --debug-frame %t.o | FileCheck %s --check-prefix=FRAME
# RUN: llvm-mc -triple=powerpc-unknown-linux-gnu -filetype=obj %S/Inputs/req-dwarf-granularity-booke.s -o %t.linux.o
# RUN: llvm-dwarfdump --debug-line %t.linux.o | FileCheck %s --check-prefix=LINUX
# RUN: llvm-dwarfdump --debug-frame %t.linux.o | FileCheck %s --check-prefix=LINUXFRAME

# CHECK: min_inst_length: 2
# CHECK: 0x0000000000000000 1 0
# CHECK-NEXT: 0x0000000000000002 2 0
# CHECK-NEXT: 0x0000000000000006 3 0
# CHECK-NEXT: 0x0000000000000008 4 0
# FRAME: Code alignment factor: 2
# FRAME: DW_CFA_advance_loc: 6 to 0x6
# FRAME-NEXT: DW_CFA_def_cfa_offset: +16

# LINUX: min_inst_length: 4
# LINUXFRAME: Code alignment factor: 4

	.text
	.file 1 "a.c"
	.globl f
	.type f,@function
f:
	.cfi_startproc
	.loc 1 1
	se_mflr 0
	.loc 1 2
	e_stwu 1, -16(1)
	.cfi_def_cfa_offset 16
	.loc 1 3
	se_stw 0, 20(1)
	.loc 1 4
	se_blr
	.cfi_endproc
.Lend:
	.size f, .Lend-f

# Verifies: SRS149
