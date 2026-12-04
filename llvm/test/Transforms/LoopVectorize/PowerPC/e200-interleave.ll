; RUN: opt -S -passes=loop-vectorize -mtriple=powerpc-unknown-eabi \
; RUN:   -mcpu=e200z4251n3 < %s | FileCheck %s
; RUN: opt -S -passes=loop-vectorize -mtriple=powerpc-unknown-eabi \
; RUN:   -mcpu=e200z4 < %s | FileCheck %s

; The e200 cores have one load/store unit (MPC5744P RM, Rev. 6, Table 15-2),
; so a scalar loop is not interleaved.

; CHECK-LABEL: @sum(
; CHECK-NOT: vector.body
; CHECK: ret i32

define i32 @sum(ptr %p, i32 %n) {
entry:
  %c = icmp sgt i32 %n, 0
  br i1 %c, label %loop, label %exit

loop:
  %i = phi i32 [ 0, %entry ], [ %i.next, %loop ]
  %s = phi i32 [ 0, %entry ], [ %s.next, %loop ]
  %a = getelementptr inbounds i32, ptr %p, i32 %i
  %v = load i32, ptr %a, align 4
  %s.next = add nsw i32 %v, %s
  %i.next = add nuw nsw i32 %i, 1
  %done = icmp eq i32 %i.next, %n
  br i1 %done, label %exit, label %loop

exit:
  %r = phi i32 [ 0, %entry ], [ %s.next, %loop ]
  ret i32 %r
}
