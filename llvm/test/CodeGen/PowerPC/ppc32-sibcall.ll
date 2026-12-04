; RUN: llc -verify-machineinstrs -mtriple=powerpc-unknown-linux-gnu < %s \
; RUN:   | FileCheck %s --check-prefixes=CHECK,FPU
; RUN: llc -verify-machineinstrs -mtriple=powerpc-unknown-eabi -mcpu=e500 \
; RUN:   < %s | FileCheck %s --check-prefixes=CHECK,SPE
; RUN: llc -verify-machineinstrs -mtriple=powerpc-unknown-eabi -mcpu=e500 \
; RUN:   -filetype=obj < %s | llvm-objdump -d --no-show-raw-insn - \
; RUN:   | FileCheck %s --check-prefix=OBJ
; RUN: llc -verify-machineinstrs -mtriple=powerpc-unknown-linux-gnu \
; RUN:   -ppc-sco=false < %s | FileCheck %s --check-prefix=NOSCO
; RUN: llc -verify-machineinstrs -mtriple=powerpc-unknown-linux-gnu \
; RUN:   -relocation-model=pic < %s | FileCheck %s --check-prefix=NOSCO
; RUN: llc -verify-machineinstrs -mtriple=powerpc-unknown-linux-gnu \
; RUN:   -tailcallopt < %s | FileCheck %s --check-prefix=NOSCO

; Sibling calls on 32-bit SVR4 and the embedded EABI (Book E e500): a call in
; tail position becomes a branch after the epilogue, without -tailcallopt.
; Not done in PIC code, with -ppc-sco=false, or with -tailcallopt (which keeps
; only its guaranteed fastcc tail calls).
; NOSCO-NOT: {{^[[:space:]]+(b [^.]|bctr$)}}

%struct.S = type { i32, i32, i32, i32 }

declare void @g(i32)
declare i32 @h(i32)
declare i32 @h2(i32)
declare fastcc i32 @fast(i32)
declare coldcc i32 @cold(i32)
declare void @va(i32, ...)
declare void @byval_callee(ptr byval(%struct.S))
declare void @nine(i32, i32, i32, i32, i32, i32, i32, i32, i32)
declare void @mk(ptr sret(%struct.S))
declare void @nest_callee(ptr nest, i32)

; GCC: addi 3,3,1; b g. No frame is set up.
define void @add_then_call(i32 %x) nounwind {
; CHECK-LABEL: add_then_call:
; CHECK-NOT:   stwu
; CHECK:       addi 3, 3, 1
; CHECK-NEXT:  b g
; The TCRETURN pseudo left behind the branch emits no bytes.
; OBJ-LABEL:   <add_then_call>:
; OBJ-NEXT:    addi 3, 3, 1
; OBJ-NEXT:    b
; OBJ-EMPTY:
  %a = add i32 %x, 1
  tail call void @g(i32 %a)
  ret void
}

define i32 @return_result(i32 %x) nounwind {
; CHECK-LABEL: return_result:
; CHECK-NOT:   stwu
; CHECK:       b h
  %r = tail call i32 @h(i32 %x)
  ret i32 %r
}

; After an ordinary call, the epilogue restores r30, LR and r1 before the
; branch.
define void @call_then_sibcall(i32 %x) nounwind {
; CHECK-LABEL: call_then_sibcall:
; CHECK:       stwu 1, -16(1)
; CHECK:       stw 30, 8(1)
; CHECK:       bl g
; CHECK:       lwz 30, 8(1)
; CHECK-DAG:   mtlr 0
; CHECK-DAG:   addi 1, 1, 16
; CHECK:       b g
  call void @g(i32 %x)
  tail call void @g(i32 %x)
  ret void
}

define void @indirect(ptr %fp, i32 %x) nounwind {
; CHECK-LABEL: indirect:
; CHECK-NOT:   stwu
; CHECK:       mtctr 3
; CHECK:       mr 3, 4
; CHECK-NEXT:  bctr
  tail call void %fp(i32 %x)
  ret void
}

; fastcc is the C convention here without -tailcallopt.
define i32 @to_fastcc(i32 %x) nounwind {
; CHECK-LABEL: to_fastcc:
; CHECK-NOT:   bl
; CHECK:       b fast
  %r = tail call fastcc i32 @fast(i32 %x)
  ret i32 %r
}

; coldcc preserves more registers than the C convention: a coldcc caller may
; tail call only a coldcc callee.
define coldcc i32 @cold_to_c(i32 %x) nounwind {
; CHECK-LABEL: cold_to_c:
; CHECK:       bl h
  %r = tail call i32 @h(i32 %x)
  ret i32 %r
}

define coldcc i32 @cold_to_cold(i32 %x) nounwind {
; CHECK-LABEL: cold_to_cold:
; CHECK-NOT:   bl
; CHECK:       b cold
  %r = tail call coldcc i32 @cold(i32 %x)
  ret i32 %r
}

define i32 @c_to_cold(i32 %x) nounwind {
; CHECK-LABEL: c_to_cold:
; CHECK:       bl cold
  %r = tail call coldcc i32 @cold(i32 %x)
  ret i32 %r
}

; A variadic callee needs CR bit 6 set up: not a sibling call.
define void @to_vararg(i32 %x) nounwind {
; CHECK-LABEL: to_vararg:
; CHECK:       crxor 6, 6, 6
; CHECK:       bl va
  tail call void (i32, ...) @va(i32 %x)
  ret void
}

; The byval copy would live in the frame being removed.
define void @to_byval(ptr %p) nounwind {
; CHECK-LABEL: to_byval:
; CHECK:       bl byval_callee
  tail call void @byval_callee(ptr byval(%struct.S) %p)
  ret void
}

; The ninth argument goes on the stack. The caller's own arguments, passed
; unchanged, are already in place.
define void @same_stack_args(i32 %a, i32 %b, i32 %c, i32 %d, i32 %e, i32 %f,
                             i32 %g, i32 %h, i32 %i) nounwind {
; CHECK-LABEL: same_stack_args:
; CHECK-NOT:   stwu
; CHECK-NOT:   stw
; CHECK:       b nine
  tail call void @nine(i32 %a, i32 %b, i32 %c, i32 %d, i32 %e, i32 %f, i32 %g,
                       i32 %h, i32 %i)
  ret void
}

; Different stack arguments would overwrite the caller's incoming ones.
define void @other_stack_args(i32 %a, i32 %b, i32 %c, i32 %d, i32 %e, i32 %f,
                              i32 %g, i32 %h, i32 %i) nounwind {
; CHECK-LABEL: other_stack_args:
; CHECK:       bl nine
  tail call void @nine(i32 %i, i32 %b, i32 %c, i32 %d, i32 %e, i32 %f, i32 %g,
                       i32 %h, i32 %a)
  ret void
}

define void @sret_passthrough(ptr sret(%struct.S) %p) nounwind {
; CHECK-LABEL: sret_passthrough:
; CHECK-NOT:   bl
; CHECK:       b mk
  tail call void @mk(ptr sret(%struct.S) %p)
  ret void
}

; The static chain is passed in r11, which the epilogue may clobber.
define void @to_nest(ptr %env, i32 %x) nounwind {
; CHECK-LABEL: to_nest:
; CHECK:       bl nest_callee
  tail call void @nest_callee(ptr nest %env, i32 %x)
  ret void
}

; FIXME: a runtime library call in tail position could be a sibling call too.
; That needs TargetLowering::isUsedByReturnOnly, which PowerPC lacks.
define i64 @libcall(i64 %a, i64 %b) nounwind {
; CHECK-LABEL: libcall:
; CHECK:       bl __divdi3
  %r = sdiv i64 %a, %b
  ret i64 %r
}

define double @fp_args(double %a, double %b) nounwind {
; CHECK-LABEL: fp_args:
; FPU:         fmr 0, 1
; FPU-NEXT:    fmr 1, 2
; FPU-NEXT:    fmr 2, 0
; SPE:         evmergelo
; CHECK-NOT:   bl
; CHECK:       b fpcallee
  %r = tail call double @fpcallee(double %b, double %a)
  ret double %r
}
declare double @fpcallee(double, double)

; CodeGenPrepare duplicates the return into both predecessors, so that both
; calls become sibling calls.
define i32 @both_arms(i32 %c, i32 %x) nounwind {
; CHECK-LABEL: both_arms:
; CHECK-NOT:   bl
; CHECK-DAG:   b h
; CHECK-DAG:   b h2
entry:
  %t = icmp eq i32 %c, 0
  br i1 %t, label %else, label %then
then:
  %a = tail call i32 @h(i32 %x)
  br label %ret
else:
  %b = tail call i32 @h2(i32 %x)
  br label %ret
ret:
  %r = phi i32 [ %a, %then ], [ %b, %else ]
  ret i32 %r
}

define void @disabled(i32 %x) nounwind "disable-tail-calls"="true" {
; CHECK-LABEL: disabled:
; CHECK:       bl g
  tail call void @g(i32 %x)
  ret void
}
