// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe -std=c++17 -fsyntax-only -verify %s

// The C++ side of the SPE2PIM rules for the __ev64_*__ types (SPE2PIM
// Rev. 1.0-2, 2.2.3 and 2.2.4).

void take_u32(__ev64_u32__);
void take_opaque(__ev64_opaque__);
void take_s32(__ev64_s32__); // expected-note {{candidate function not viable: no known conversion from '__ev64_u32__' (vector of 2 'unsigned int' values) to '__ev64_s32__' (vector of 2 'int' values) for 1st argument}}

// SPE2PIM 2.2.3.2: __ev64_opaque__ converts implicitly to and from every
// __ev64_*__ type; other pairs need a cast.
void conversions(__ev64_u32__ u32, __ev64_s32__ s32, __ev64_fs__ fs,
                 __ev64_opaque__ o) {
  take_u32(o);
  take_opaque(u32);
  take_opaque(fs);
  take_s32(u32); // expected-error {{no matching function for call to 'take_s32'}}
  __ev64_opaque__ o2 = s32;
  __ev64_fs__ f2 = o;
  u32 = s32; // expected-error {{assigning to '__ev64_u32__' (vector of 2 'unsigned int' values) from incompatible type '__ev64_s32__' (vector of 2 'int' values)}}
  u32 = static_cast<__ev64_u32__>(o);
  s32 = reinterpret_cast<__ev64_s32__>(u32);
  s32 = (__ev64_s32__)u32;
  fs = __ev64_fs__(u32);
  long long ll = reinterpret_cast<long long>(u32); // expected-error {{reinterpret_cast from '__ev64_u32__' (vector of 2 'unsigned int' values) to 'long long' is not allowed}}
  (void)(long long)u32; // expected-error {{C-style cast from '__ev64_u32__' (vector of 2 'unsigned int' values) to 'long long' is not allowed}}
}

// An __ev64_opaque__ argument converts to either overload equally well.
void overload(__ev64_u32__); // expected-note {{candidate function}}
void overload(__ev64_s32__); // expected-note {{candidate function}}
void call_overload(__ev64_opaque__ o, __ev64_u32__ u32) {
  overload(u32);
  overload(o); // expected-error {{call to 'overload' is ambiguous}}
}

// SPE2PIM 2.2.3.6: the same holds for pointers to __ev64_opaque__.
void pointers(__ev64_u32__ *pu, __ev64_s32__ *ps, __ev64_opaque__ *po,
              const __ev64_u32__ *cpu) {
  po = pu;
  pu = po;
  ps = po;
  const __ev64_opaque__ *cpo = cpu;
  po = cpu; // expected-error {{assigning to '__ev64_opaque__ *' from 'const __ev64_u32__ *' discards qualifiers}}
  pu = ps;  // expected-error {{assigning to '__ev64_u32__ *' from '__ev64_s32__ *' converts between pointers to integer types with different sign}}
  pu = reinterpret_cast<__ev64_u32__ *>(ps);
}

// SPE2PIM 2.2.4.1: no initializer list for __ev64_opaque__.
void init(__ev64_u32__ u32) {
  __ev64_opaque__ a{}; // expected-error {{'__ev64_opaque__' (vector of 2 'int' values) cannot be initialized with an initializer list}}
  __ev64_opaque__ b = {1, 2}; // expected-error {{'__ev64_opaque__' (vector of 2 'int' values) cannot be initialized with an initializer list}}
  __ev64_opaque__ c = u32;
  __ev64_opaque__ d(u32);
  __ev64_opaque__ e = __ev64_opaque__();
  __ev64_u32__ f{1, 2};
  __ev64_fs__ g = {1.5f, -2.0f};
}

// SPE2PIM 2.2.3: operators are diagnosed when a template is instantiated with
// an __ev64_*__ type.
template <typename T> T add(T x, T y) {
  return x + y; // expected-error {{operator '+' cannot take an operand of SPE vector type '__ev64_u32__' (vector of 2 'unsigned int' values)}}
}
template int add(int, int);
template __ev64_u32__ add(__ev64_u32__, __ev64_u32__); // expected-note {{in instantiation of function template specialization 'add<__ev64_u32__>' requested here}}

template <typename T> T copy(T x) { return x; }
template __ev64_opaque__ copy(__ev64_opaque__);

static_assert(sizeof(__ev64_opaque__) == 8, "");
static_assert(alignof(__ev64_s8__) == 8, "");
