// The PowerPC EABI types of Power Architecture 32-bit ABI Supplement 1.0
// Embedded, 6.1.3: size_t is unsigned int, int32_t long and uint32_t unsigned
// long, so C++ names mangle as with NXP GCC 4.9.4 (powerpc-eabivle).

// RUN: %clang_cc1 -triple powerpc-unknown-eabi -emit-llvm -o - %s | FileCheck %s

typedef __SIZE_TYPE__ size_t;
typedef __INT32_TYPE__ int32_t;
typedef __UINT32_TYPE__ uint32_t;
typedef __PTRDIFF_TYPE__ ptrdiff_t;

void *operator new(size_t);
void *operator new[](size_t);

// CHECK: define{{.*}} void @_Z1fi(i32
void f(ptrdiff_t) {}
// CHECK: define{{.*}} void @_Z1gl(i32
void g(int32_t) {}
// CHECK: define{{.*}} void @_Z1hm(i32
void h(uint32_t) {}

int *alloc() {
  // CHECK: call{{.*}} @_Znwj(i32
  return new int;
}
