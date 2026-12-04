; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e500 -verify-machineinstrs \
; RUN:   < %s | FileCheck %s --check-prefixes=CHECK,BOOKE
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle \
; RUN:   -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,VLE
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle \
; RUN:   -data-sections < %s | FileCheck %s --check-prefix=SECTIONS
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle \
; RUN:   -filetype=obj < %s | llvm-readobj -r - | FileCheck %s --check-prefix=RELOC
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle \
; RUN:   -ppc-small-data-limit=0 < %s | FileCheck %s --check-prefix=OFF
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e500 -relocation-model=pic \
; RUN:   < %s | FileCheck %s --check-prefix=OFF

; Small data of the 32-bit PowerPC EABI (Power Architecture 32-bit ABI
; Supplement 1.0 Embedded, 4.8), enabled by the SmallDataLimit module flag
; (clang -msdata=eabi -G 8): objects of at most 8 bytes go in .sdata, .sbss
; and .sdata2 and are reached with one instruction, sym@sda21 from base 0,
; which the linker turns into an offset from r13 (_SDA_BASE_) or r2
; (_SDA2_BASE_). Declarations of small objects are assumed to be small data,
; as with GCC.

@x = global i32 0, align 4
@y = global i32 3, align 4
@h = global [2 x i16] [i16 1, i16 2], align 2
@c = constant i32 5, align 4
@e = external global i32, align 4
@big = global [100 x i32] zeroinitializer, align 4
@named = global i32 1, section ".mydata", align 4
@forced = global [4 x i32] zeroinitializer, section ".sdata", align 4

define i32 @loads() {
; CHECK-LABEL: loads:
; BOOKE-DAG: lwz {{[0-9]+}}, x@sda21(0)
; BOOKE-DAG: lwz {{[0-9]+}}, y@sda21(0)
; BOOKE-DAG: lha {{[0-9]+}}, h@sda21+2(0)
; BOOKE-DAG: lwz {{[0-9]+}}, e@sda21(0)
; BOOKE-DAG: lwz {{[0-9]+}}, forced@sda21+12(0)
; VLE-DAG: e_lwz {{[0-9]+}}, x@sda21(0)
; VLE-DAG: e_lwz {{[0-9]+}}, y@sda21(0)
; VLE-DAG: e_lha {{[0-9]+}}, h@sda21+2(0)
; VLE-DAG: e_lwz {{[0-9]+}}, e@sda21(0)
; VLE-DAG: e_lwz {{[0-9]+}}, forced@sda21+12(0)
; CHECK-DAG: big@ha
; CHECK-DAG: named@ha
; OFF-LABEL: loads:
; OFF-NOT: sda21
; OFF: blr
  %1 = load i32, ptr @x, align 4
  %2 = load i32, ptr @y, align 4
  %3 = load i16, ptr getelementptr inbounds (i8, ptr @h, i32 2), align 2
  %4 = sext i16 %3 to i32
  %5 = load i32, ptr @e, align 4
  %6 = load i32, ptr getelementptr inbounds (i8, ptr @big, i32 12), align 4
  %7 = load i32, ptr @named, align 4
  %8 = load i32, ptr getelementptr inbounds (i8, ptr @forced, i32 12), align 4
  %a = add i32 %1, %2
  %b = add i32 %a, %4
  %c = add i32 %b, %5
  %d = add i32 %c, %6
  %f = add i32 %d, %7
  %g = add i32 %f, %8
  ret i32 %g
}

define void @store(i32 %v) {
; CHECK-LABEL: store:
; BOOKE: stw 3, x@sda21(0)
; VLE: e_stw 3, x@sda21(0)
  store i32 %v, ptr @x, align 4
  ret void
}

; Taking the address: la rD, sym@sda21(0); e_add16i rD, 0, sym@sda21 in VLE
; (R_PPC_VLE_SDA21; the linker sets RA, or makes it e_li for sdata0).
define ptr @address() {
; CHECK-LABEL: address:
; BOOKE: la 3, c@sda21(0)
; VLE: e_add16i 3, 0, c@sda21
  ret ptr @c
}

; An indexed access adds the index to the address; sym@sda21 is not an
; offset from the index register.
define i16 @indexed(i32 %i) {
; CHECK-LABEL: indexed:
; BOOKE: la [[B:[0-9]+]], h@sda21(0)
; VLE: e_add16i [[B:[0-9]+]], 0, h@sda21
; CHECK: lhzx 3, [[B]], {{[0-9]+}}
  %p = getelementptr inbounds [2 x i16], ptr @h, i32 0, i32 %i
  %v = load i16, ptr %p, align 2
  ret i16 %v
}

; CHECK-DAG: .section .sbss,"aw",@nobits
; CHECK-DAG: .section .sdata,"aw",@progbits
; CHECK-DAG: .section .sdata2,"a",@progbits
; SECTIONS-DAG: .section .sbss.x,"aw",@nobits
; SECTIONS-DAG: .section .sdata.y,"aw",@progbits
; SECTIONS-DAG: .section .sdata.h,"aw",@progbits
; SECTIONS-DAG: .section .sdata2.c,"a",@progbits
; SECTIONS-DAG: .section .bss.big,"aw",@nobits
; SECTIONS-DAG: .section .mydata,"aw",@progbits
; SECTIONS-DAG: .section .sdata,"aw",@progbits
; OFF-NOT: .sbss
; OFF-NOT: .sdata2

; RELOC-DAG: R_PPC_EMB_SDA21 x 0x0
; RELOC-DAG: R_PPC_EMB_SDA21 h 0x2
; RELOC-DAG: R_PPC_EMB_SDA21 e 0x0
; RELOC-DAG: R_PPC_VLE_SDA21 c 0x0

!llvm.module.flags = !{!0}
!0 = !{i32 8, !"SmallDataLimit", i32 8}
