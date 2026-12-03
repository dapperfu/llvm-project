// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z4 \
// RUN:   -emit-llvm -o - %s | FileCheck %s

// Power.org 32-bit ABI, ATR-SPE: a 64-bit vector takes one 64-bit GPR (3.2.3),
// except for a variable-argument function, which takes it, before and after
// the ellipsis, in two registers like a long long (3.2.4).

#include <stdarg.h>

typedef int v2i __attribute__((vector_size(8)));
typedef float v2f __attribute__((vector_size(8)));

// CHECK-LABEL: define{{.*}} <2 x i32> @fixed(<2 x i32> noundef %a, <2 x float> noundef %b)
v2i fixed(v2i a, v2f b) { return a; }

// CHECK-LABEL: define{{.*}} void @variadic(i64 noundef %a.coerce, ...)
void variadic(v2i a, ...);
void variadic(v2i a, ...) {}

// CHECK-LABEL: @call_variadic(
// CHECK: call void (i64, ...) @variadic(i64 noundef %{{.*}}, i64 noundef %{{.*}})
void call_variadic(v2i a, v2f b) { variadic(a, b); }

// va_arg takes an aligned register pair, as for a long long.
// CHECK-LABEL: @get_vector(
// CHECK: %numUsedRegs = load i8, ptr %gpr
// CHECK-NEXT: [[ADD:%.*]] = add i8 %numUsedRegs, 1
// CHECK-NEXT: [[ALIGNED:%.*]] = and i8 [[ADD]], -2
// CHECK: add i8 [[ALIGNED]], 2
v2i get_vector(va_list ap) { return va_arg(ap, v2i); }
