; RUN: llc -verify-machineinstrs -mtriple=powerpc-unknown-eabi -mcpu=e200z4 \
; RUN:   -mattr=+vle < %s | FileCheck %s
; RUN: llc -verify-machineinstrs -mtriple=powerpc-unknown-eabi \
; RUN:   -mcpu=e200z4251n3 < %s | FileCheck %s
; RUN: llc -verify-machineinstrs -mtriple=powerpc-unknown-eabi -mcpu=e200z4 \
; RUN:   -mattr=+vle -filetype=obj < %s | llvm-objdump -dr --no-show-raw-insn \
; RUN:   --mcpu=e200z4 --mattr=+vle - | FileCheck %s --check-prefix=OBJ

; Sibling calls in VLE code: a call in tail position becomes e_b (BD24, which
; reaches +-16 MB like e_bl; VLE Programming Environments Manual, Rev. 0,
; Table 2-2), or se_bctr for an indirect call, after the epilogue. NXP GCC
; does the same: void f(int x) { g(x + 1); } is se_addi 3,1; e_b g.

declare void @g(i32)
declare i32 @h(i32)
declare void @va(i32, ...)

define void @add_then_call(i32 %x) nounwind {
; CHECK-LABEL: add_then_call:
; CHECK-NOT:   {{stwu|mflr}}
; CHECK:       se_addi 3, 1
; CHECK-NEXT:  e_b g
; CHECK-NOT:   se_blr
; OBJ-LABEL:   <add_then_call>:
; OBJ:         e_b
; OBJ-NEXT:    R_PPC_VLE_REL24 g
  %a = add i32 %x, 1
  tail call void @g(i32 %a)
  ret void
}

define i32 @return_result(i32 %x) nounwind {
; CHECK-LABEL: return_result:
; CHECK-NOT:   {{stwu|mflr}}
; CHECK:       e_b h
; The TCRETURN pseudo left behind the branch emits no bytes.
; OBJ-LABEL:   <return_result>:
; OBJ-NEXT:    e_b
; OBJ-NEXT:    R_PPC_VLE_REL24 h
; OBJ-EMPTY:
  %r = tail call i32 @h(i32 %x)
  ret i32 %r
}

; After an ordinary call, the epilogue restores the callee-saved register, LR
; and r1 first.
define void @call_then_sibcall(i32 %x) nounwind {
; CHECK-LABEL: call_then_sibcall:
; CHECK:       e_stwu 1, -16(1)
; CHECK:       e_bl g
; CHECK:       se_lwz 31, 12(1)
; CHECK-NEXT:  se_lwz 0, 20(1)
; CHECK-NEXT:  se_addi 1, 16
; CHECK-NEXT:  se_mtlr 0
; CHECK-NEXT:  e_b g
; OBJ-LABEL:   <call_then_sibcall>:
; OBJ:         e_bl
; OBJ-NEXT:    R_PPC_VLE_REL24 g
; OBJ:         e_b
; OBJ-NEXT:    R_PPC_VLE_REL24 g
  call void @g(i32 %x)
  tail call void @g(i32 %x)
  ret void
}

define void @indirect(ptr %fp, i32 %x) nounwind {
; CHECK-LABEL: indirect:
; CHECK-NOT:   {{stwu|mflr}}
; CHECK:       mtctr 3
; CHECK:       se_bctr
; CHECK-NOT:   se_blr
  tail call void %fp(i32 %x)
  ret void
}

; Branch targets are relative in VLE, so a call to an absolute address goes
; through CTR.
define void @absolute() nounwind {
; CHECK-LABEL: absolute:
; CHECK:       mtctr
; CHECK:       se_bctr
  tail call void inttoptr (i32 4096 to ptr)()
  ret void
}

; FIXME: a runtime library call in tail position could be e_b too.
define i64 @libcall(i64 %a, i64 %b) nounwind {
; CHECK-LABEL: libcall:
; CHECK:       e_bl __divdi3
  %r = sdiv i64 %a, %b
  ret i64 %r
}

define void @musttail(i32 %x) nounwind {
; CHECK-LABEL: musttail:
; CHECK:       e_b g
  musttail call void @g(i32 %x)
  ret void
}

define void @to_vararg(i32 %x) nounwind {
; CHECK-LABEL: to_vararg:
; CHECK:       e_bl va
; CHECK:       se_blr
  tail call void (i32, ...) @va(i32 %x)
  ret void
}
