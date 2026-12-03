// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe -fsyntax-only -verify %s

// The literal operands of the SPE builtins: the 5-bit unsigned and signed
// literals of SPE2PIM 3.8 and the four predicate forms of SPE2PIM 2.2.4.2.

typedef int v2i __attribute__((vector_size(8)));

void uimm5(v2i a, unsigned n) {
  (void)__builtin_spe_evaddiw(a, 0);
  (void)__builtin_spe_evaddiw(a, 31);
  (void)__builtin_spe_evaddiw(a, 32);  // expected-error {{argument value 32 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evsubifw(a, 32); // expected-error {{argument value 32 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evslwi(a, 32);   // expected-error {{argument value 32 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evsrwiu(a, 32);  // expected-error {{argument value 32 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evsrwis(a, 32);  // expected-error {{argument value 32 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evrlwi(a, 32);   // expected-error {{argument value 32 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evaddiw(a, n);   // expected-error {{argument to '__builtin_spe_evaddiw' must be a constant integer}}
}

void simm5(int n) {
  (void)__builtin_spe_evsplati(-16);
  (void)__builtin_spe_evsplati(15);
  (void)__builtin_spe_evsplatfi(-16);
  (void)__builtin_spe_evsplati(16);   // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfi(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplati(n);    // expected-error {{argument to '__builtin_spe_evsplati' must be a constant integer}}
}

void kinds(v2i a, v2i b) {
  (void)__builtin_spe_evcmpeq(0, a, b);
  (void)__builtin_spe_evcmpeq(3, a, b);
  (void)__builtin_spe_evcmpeq(4, a, b);   // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evcmpgts(-1, a, b); // expected-error {{argument value -1 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evcmpgtu(4, a, b);  // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evcmplts(4, a, b);  // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evcmpltu(4, a, b);  // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evfscmpeq(4, a, b); // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evfscmpgt(4, a, b); // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evfscmplt(4, a, b); // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evfststeq(4, a, b); // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evfststgt(4, a, b); // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evfststlt(4, a, b); // expected-error {{argument value 4 is outside the valid range [0, 3]}}
}
