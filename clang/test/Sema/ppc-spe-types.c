// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe -flax-vector-conversions=all -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +efpu2 -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -fsyntax-only -verify=nospe -DNOSPE %s

// The __ev64_*__ types of the SPE2 programming interface (SPE2PIM Rev. 1.0-2)
// and the C operators that take them (SPE2PIM 2.2.3, 2.2.4).

#ifdef NOSPE
// The types exist only when SPE is enabled.
__ev64_opaque__ o; // nospe-error {{unknown type name '__ev64_opaque__'}}
#else

// SPE2PIM 2.2.1, Table 2-1, and 2.2.3.1: each type is 8 bytes.
_Static_assert(sizeof(__ev64_u8__) == 8, "");
_Static_assert(sizeof(__ev64_s8__) == 8, "");
_Static_assert(sizeof(__ev64_u16__) == 8, "");
_Static_assert(sizeof(__ev64_s16__) == 8, "");
_Static_assert(sizeof(__ev64_u32__) == 8, "");
_Static_assert(sizeof(__ev64_s32__) == 8, "");
_Static_assert(sizeof(__ev64_u64__) == 8, "");
_Static_assert(sizeof(__ev64_s64__) == 8, "");
_Static_assert(sizeof(__ev64_fs__) == 8, "");
_Static_assert(sizeof(__ev64_opaque__) == 8, "");

// SPE2PIM 2.2.2.1: naturally aligned on an 8-byte boundary.
_Static_assert(_Alignof(__ev64_u8__) == 8, "");
_Static_assert(_Alignof(__ev64_s16__) == 8, "");
_Static_assert(_Alignof(__ev64_u64__) == 8, "");
_Static_assert(_Alignof(__ev64_fs__) == 8, "");
_Static_assert(_Alignof(__ev64_opaque__) == 8, "");

// SPE2PIM 2.2.2.2: aggregates are padded so that each member is aligned.
struct S {
  char c;
  __ev64_s16__ v;
};
_Static_assert(__builtin_offsetof(struct S, v) == 8, "");
_Static_assert(_Alignof(struct S) == 8, "");
_Static_assert(sizeof(__ev64_u32__[3]) == 24, "");

// SPE2PIM 2.2.4.1: the C99 array initialization syntax, for every type but
// __ev64_opaque__.
__ev64_u8__ a = { 0, 1, 2, 3, 4, 5, 6, 7 };
__ev64_s8__ b = { -1, -2, -3, -4, -5, -6, 0, 7 };
__ev64_u16__ c = { 0, 1, 2, 3 };
__ev64_s16__ d = { -1, -2, -3, 4 };
__ev64_u32__ e = { 3, 4 };
__ev64_s32__ f = { -2, 4 };
__ev64_u64__ g = { 17 };
__ev64_s64__ h = { 23 };
__ev64_fs__ i = { 2.4, -3.2 };
__ev64_opaque__ o1 = { 1, 2 }; // expected-error {{'__ev64_opaque__' (vector of 2 'int' values) cannot be initialized with an initializer list}}
__ev64_opaque__ o2 = {}; // expected-error {{'__ev64_opaque__' (vector of 2 'int' values) cannot be initialized with an initializer list}}
struct T {
  __ev64_opaque__ o;
  int x;
} t = { 1, 2, 3 }; // expected-error {{'__ev64_opaque__' (vector of 2 'int' values) cannot be initialized with an initializer list}}
__ev64_opaque__ o3; // Zero-initialized, as any other static object.

// The example of SPE2PIM 2.2.4.1, with a declaration standing in for the
// intrinsic of SPE2PIM 3.7.1.
__ev64_opaque__ __ev_addw(__ev64_opaque__ a, __ev64_opaque__ b);
void init_example(void) {
  e = __ev_addw(a, (__ev64_s16__){2, 1, 5, 2});
}

// SPE2PIM 2.2.3.2: assignment between the same type, and between
// __ev64_opaque__ and any __ev64_*__ type. -flax-vector-conversions does not
// change this.
void assign(__ev64_u32__ u32, __ev64_s32__ s32, __ev64_fs__ fs,
            __ev64_u64__ u64, __ev64_opaque__ o) {
  u32 = u32;
  o = u32;
  u32 = o;
  fs = o;
  o = fs;
  u64 = o;
  o = o;
  u32 = s32; // expected-error {{assigning to '__ev64_u32__' (vector of 2 'unsigned int' values) from incompatible type '__ev64_s32__' (vector of 2 'int' values)}}
  fs = u32;  // expected-error {{assigning to '__ev64_fs__' (vector of 2 'float' values) from incompatible type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  u64 = s32; // expected-error {{assigning to '__ev64_u64__' (vector of 1 'unsigned long long' value) from incompatible type '__ev64_s32__' (vector of 2 'int' values)}}
}

__ev64_fs__ ret_opaque(__ev64_opaque__ o) { return o; }
__ev64_opaque__ ret_u8(__ev64_u8__ v) { return v; }
__ev64_s32__ ret_u32(__ev64_u32__ v) {
  return v; // expected-error {{returning '__ev64_u32__' (vector of 2 'unsigned int' values) from a function with incompatible result type '__ev64_s32__' (vector of 2 'int' values)}}
}

// No conversion to or from an existing type (SPE2PIM 2.2.3.6).
void scalars(__ev64_u64__ u64, __ev64_opaque__ o, long long ll) {
  ll = u64; // expected-error {{assigning to 'long long' from incompatible type '__ev64_u64__' (vector of 1 'unsigned long long' value)}}
  u64 = ll; // expected-error {{assigning to '__ev64_u64__' (vector of 1 'unsigned long long' value) from incompatible type 'long long'}}
  o = 0;    // expected-error {{assigning to '__ev64_opaque__' (vector of 2 'int' values) from incompatible type 'int'}}
}

// A typed __ev64_*__ type converts to and from the GCC vector with the same
// elements, as AltiVec and Neon types do; __ev64_opaque__ does not.
typedef unsigned int v2u32 __attribute__((vector_size(8)));
typedef int v2s32 __attribute__((vector_size(8)));
void gcc_vectors(__ev64_u32__ u32, __ev64_opaque__ o, v2u32 gu, v2s32 gs) {
  gu = u32;
  u32 = gu;
  gu = (v2u32)u32;
  u32 = (__ev64_u32__)gu;
  u32 = gs; // expected-error {{assigning to '__ev64_u32__' (vector of 2 'unsigned int' values) from incompatible type 'v2s32' (vector of 2 'int' values)}}
  o = gu;   // expected-error {{assigning to '__ev64_opaque__' (vector of 2 'int' values) from incompatible type 'v2u32' (vector of 2 'unsigned int' values)}}
  gu = o;   // expected-error {{assigning to 'v2u32' (vector of 2 'unsigned int' values) from incompatible type '__ev64_opaque__' (vector of 2 'int' values)}}
  (void)(v2s32)u32; // expected-error {{cannot cast between SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values) and 'v2s32' (vector of 2 'int' values)}}
}

// SPE2PIM 2.2.3.3-2.2.3.6: addresses, pointer arithmetic, dereference and
// pointer casts. Pointers to __ev64_opaque__ convert implicitly.
void pointers(__ev64_u32__ *pu, __ev64_s32__ *ps, __ev64_fs__ *pf,
              __ev64_opaque__ *po, const __ev64_u32__ *cpu, __ev64_u32__ u32) {
  po = pu;
  pu = po;
  pf = po;
  po = &u32;
  po = cpu; // expected-warning {{assigning to '__ev64_opaque__ *' from 'const __ev64_u32__ *' discards qualifiers}}
  pf = pu;  // expected-error {{incompatible pointer types assigning to '__ev64_fs__ *' from '__ev64_u32__ *'}}
  pu = ps;  // expected-warning {{assigning to '__ev64_u32__ *' from '__ev64_s32__ *' converts between pointers to integer types with different sign}}
  pu = (__ev64_u32__ *)ps;
  pu = (__ev64_u32__ *)(int *)ps;
  __ev64_u16__ *p16 = (__ev64_u16__ *)0x48;
  pu = pu + 1;
  ++pu;
  *po = *ps;
  *pu = *po;
  *pu = *ps; // expected-error {{assigning to '__ev64_u32__' (vector of 2 'unsigned int' values) from incompatible type '__ev64_s32__' (vector of 2 'int' values)}}
}

// SPE2PIM 2.2.3.6: casts between __ev64_*__ types, and none to or from
// existing types.
void casts(__ev64_u32__ u32, __ev64_opaque__ o, long long ll, int *p) {
  (void)(__ev64_s32__)u32;
  (void)(__ev64_fs__)u32;
  (void)(__ev64_u8__)o;
  (void)(__ev64_opaque__)u32;
  (void)(__ev64_u64__)(__ev64_s16__)o;
  (void)(long long)u32;     // expected-error {{cannot cast between SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values) and 'long long'}}
  (void)(__ev64_u64__)ll;   // expected-error {{cannot cast between SPE vector type '__ev64_u64__' (vector of 1 'unsigned long long' value) and 'long long'}}
  (void)(int)u32;           // expected-error {{cannot cast between SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values) and 'int'}}
  (void)(int *)u32;         // expected-error {{cannot cast between SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values) and 'int *'}}
  (void)(__ev64_u32__)p;    // expected-error {{cannot cast between SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values) and 'int *'}}
  (void)(float)o;           // expected-error {{cannot cast between SPE vector type '__ev64_opaque__' (vector of 2 'int' values) and 'float'}}
}

// SPE2PIM 2.2.3: no other C operator takes an __ev64_*__ operand; the SPE2
// operations are intrinsics (SPE2PIM 2.2.4.2).
void operators(__ev64_u32__ x, __ev64_u32__ y, __ev64_opaque__ o, int n) {
  (void)(x + y);  // expected-error {{operator '+' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(x - y);  // expected-error {{operator '-' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(x * y);  // expected-error {{operator '*' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(x / y);  // expected-error {{operator '/' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(x % y);  // expected-error {{operator '%' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(o & o);  // expected-error {{operator '&' cannot take an operand of SPE vector type '__ev64_opaque__' (vector of 2 'int' values)}}
  (void)(x | y);  // expected-error {{operator '|' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(x ^ y);  // expected-error {{operator '^' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(x << n); // expected-error {{operator '<<' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(n >> x); // expected-error {{operator '>>' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(x == y); // expected-error {{operator '==' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(x < y);  // expected-error {{operator '<' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(x && n); // expected-error {{operator '&&' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  x += y;         // expected-error {{operator '+=' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  x <<= 1;        // expected-error {{operator '<<=' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(-x);     // expected-error {{operator '-' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(+x);     // expected-error {{operator '+' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)(~o);     // expected-error {{operator '~' cannot take an operand of SPE vector type '__ev64_opaque__' (vector of 2 'int' values)}}
  (void)(!x);     // expected-error {{operator '!' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  x++;            // expected-error {{operator '++' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  --x;            // expected-error {{operator '--' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)x[0];     // expected-error {{operator '[]' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
  (void)0[x];     // expected-error {{operator '[]' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}

  // Allowed: sizeof, '&', assignment, comma and selecting a whole value.
  (void)sizeof(x);
  (void)&o;
  x = y;
  x = (y = x, y);
  x = n ? x : y;
  o = __extension__ o;
}

#endif
