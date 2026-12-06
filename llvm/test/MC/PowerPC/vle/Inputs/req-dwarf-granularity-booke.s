# Book E code on a Linux triple; its DWARF granularity stays 4.
	.text
	.file 1 "b.c"
f:
	.cfi_startproc
	.loc 1 1
	stwu 1, -16(1)
	.cfi_def_cfa_offset 16
	.loc 1 2
	blr
	.cfi_endproc
