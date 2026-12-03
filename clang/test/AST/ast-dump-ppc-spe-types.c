// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe -ast-dump %s | FileCheck %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe -ast-dump=json %s | FileCheck --check-prefix=JSON %s

// The predeclared __ev64_*__ types of SPE2PIM 2.2.1, Table 2-1. A canonical
// SPE type prints as its Table 2-1 name, which is its only spelling.

// CHECK: TypedefDecl {{.*}} implicit __ev64_u8__ '__ev64_u8__'
// CHECK-NEXT: VectorType {{.*}} '__ev64_u8__' ppc spe 8
// CHECK-NEXT: BuiltinType {{.*}} 'unsigned char'
// CHECK: TypedefDecl {{.*}} implicit __ev64_s8__ '__ev64_s8__'
// CHECK-NEXT: VectorType {{.*}} '__ev64_s8__' ppc spe 8
// CHECK-NEXT: BuiltinType {{.*}} 'signed char'
// CHECK: TypedefDecl {{.*}} implicit __ev64_u16__ '__ev64_u16__'
// CHECK-NEXT: VectorType {{.*}} '__ev64_u16__' ppc spe 4
// CHECK: TypedefDecl {{.*}} implicit __ev64_s16__ '__ev64_s16__'
// CHECK-NEXT: VectorType {{.*}} '__ev64_s16__' ppc spe 4
// CHECK: TypedefDecl {{.*}} implicit {{(referenced )?}}__ev64_u32__ '__ev64_u32__'
// CHECK-NEXT: VectorType {{.*}} '__ev64_u32__' ppc spe 2
// CHECK: TypedefDecl {{.*}} implicit __ev64_s32__ '__ev64_s32__'
// CHECK-NEXT: VectorType {{.*}} '__ev64_s32__' ppc spe 2
// CHECK: TypedefDecl {{.*}} implicit __ev64_u64__ '__ev64_u64__'
// CHECK-NEXT: VectorType {{.*}} '__ev64_u64__' ppc spe 1
// CHECK-NEXT: BuiltinType {{.*}} 'unsigned long long'
// CHECK: TypedefDecl {{.*}} implicit __ev64_s64__ '__ev64_s64__'
// CHECK-NEXT: VectorType {{.*}} '__ev64_s64__' ppc spe 1
// CHECK: TypedefDecl {{.*}} implicit __ev64_fs__ '__ev64_fs__'
// CHECK-NEXT: VectorType {{.*}} '__ev64_fs__' ppc spe 2
// CHECK-NEXT: BuiltinType {{.*}} 'float'
// CHECK: TypedefDecl {{.*}} implicit __ev64_opaque__ '__ev64_opaque__'
// CHECK-NEXT: VectorType {{.*}} '__ev64_opaque__' ppc spe opaque 2
// CHECK-NEXT: BuiltinType {{.*}} 'int'

// JSON: "name": "__ev64_u32__"
// JSON: "kind": "VectorType"
// JSON: "qualType": "__ev64_u32__"
// JSON: "numElements": 2
// JSON-NEXT: "vectorKind": "ppc spe"
// JSON: "name": "__ev64_opaque__"
// JSON: "kind": "VectorType"
// JSON: "qualType": "__ev64_opaque__"
// JSON: "numElements": 2
// JSON-NEXT: "vectorKind": "ppc spe opaque"

// CHECK: VarDecl {{.*}} v '__ev64_u32__'
__ev64_u32__ v;
