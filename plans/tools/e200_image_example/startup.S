# Example startup for plans/tools/e200_image_check.py: an e200z4 VLE image
# that boots from flash. Clang's integrated assembler and NXP GNU as -mvle
# both assemble it.
#
# The boot header follows the MPC55xx/MPC56xx boot assist module: the reset
# configuration halfword (RCHW) with BOOT_ID 0x5A and the VLE bit, then the
# reset vector (device reference manuals; not in reference/).

	.section .rchw, "a"
	.globl __rchw
__rchw:
	.long 0x015A0000	# RCHW: VLE, BOOT_ID 0x5A
	.long _start		# reset vector

	.section .startup, "axv"
	.globl _start
	.type _start, @function
_start:
	# Stack and small-data base registers (PPCEABI pp. 5-6).
	e_lis	%r1, __stack_top@ha
	e_add16i %r1, %r1, __stack_top@l
	e_lis	%r2, _SDA2_BASE_@ha
	e_add16i %r2, %r2, _SDA2_BASE_@l
	e_lis	%r13, _SDA_BASE_@ha
	e_add16i %r13, %r13, _SDA_BASE_@l

	# Copy .data from flash to RAM.
	e_lis	%r3, __data_load@ha
	e_add16i %r3, %r3, __data_load@l
	e_lis	%r4, __data_start@ha
	e_add16i %r4, %r4, __data_start@l
	e_lis	%r5, __data_end@ha
	e_add16i %r5, %r5, __data_end@l
1:	se_cmpl	%r4, %r5
	e_bge	2f
	e_lwz	%r6, 0(%r3)
	e_stw	%r6, 0(%r4)
	se_addi	%r3, 4
	se_addi	%r4, 4
	e_b	1b

	# Clear .bss.
2:	e_lis	%r4, __bss_start@ha
	e_add16i %r4, %r4, __bss_start@l
	e_lis	%r5, __bss_end@ha
	e_add16i %r5, %r5, __bss_end@l
	se_li	%r6, 0
3:	se_cmpl	%r4, %r5
	e_bge	4f
	e_stw	%r6, 0(%r4)
	se_addi	%r4, 4
	e_b	3b

4:	e_bl	main
5:	se_b	5b
	.size _start, . - _start

	# GCC's main calls __eabi under the EABI; r2 and r13 are already set.
	.globl __eabi
	.type __eabi, @function
__eabi:
	se_blr
	.size __eabi, . - __eabi
