// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe2 -fsyntax-only -verify %s

// The literal operands of the SPE2 builtins (SPE2PIM 3.7.1): the width of
// each "n-bit literal", narrowed where a page says larger values are illegal,
// and the update forms' nonzero literal (3.2.2). Each builtin is checked at
// both ends of its range and one past each end.

typedef int v2i __attribute__((vector_size(8)));

void ranges(v2i a, void *p, int n) {
  (void)__builtin_spe_evlbbsplatbu(&p, 1);
  (void)__builtin_spe_evlbbsplatbu(&p, 31);
  (void)__builtin_spe_evlbbsplatbu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlbbsplatbu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evldbu(&p, 1);
  (void)__builtin_spe_evldbu(&p, 31);
  (void)__builtin_spe_evldbu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evldbu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlddu(&p, 1);
  (void)__builtin_spe_evlddu(&p, 31);
  (void)__builtin_spe_evlddu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlddu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evldhu(&p, 1);
  (void)__builtin_spe_evldhu(&p, 31);
  (void)__builtin_spe_evldhu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evldhu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evldwu(&p, 1);
  (void)__builtin_spe_evldwu(&p, 31);
  (void)__builtin_spe_evldwu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evldwu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlhhesplatu(&p, 1);
  (void)__builtin_spe_evlhhesplatu(&p, 31);
  (void)__builtin_spe_evlhhesplatu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlhhesplatu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlhhossplatu(&p, 1);
  (void)__builtin_spe_evlhhossplatu(&p, 31);
  (void)__builtin_spe_evlhhossplatu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlhhossplatu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlhhousplatu(&p, 1);
  (void)__builtin_spe_evlhhousplatu(&p, 31);
  (void)__builtin_spe_evlhhousplatu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlhhousplatu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlhhsplathu(&p, 1);
  (void)__builtin_spe_evlhhsplathu(&p, 31);
  (void)__builtin_spe_evlhhsplathu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlhhsplathu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwbeu(&p, 1);
  (void)__builtin_spe_evlwbeu(&p, 31);
  (void)__builtin_spe_evlwbeu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwbeu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwbosu(&p, 1);
  (void)__builtin_spe_evlwbosu(&p, 31);
  (void)__builtin_spe_evlwbosu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwbosu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwbouu(&p, 1);
  (void)__builtin_spe_evlwbouu(&p, 31);
  (void)__builtin_spe_evlwbouu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwbouu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwbsplatwu(&p, 1);
  (void)__builtin_spe_evlwbsplatwu(&p, 31);
  (void)__builtin_spe_evlwbsplatwu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwbsplatwu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwheu(&p, 1);
  (void)__builtin_spe_evlwheu(&p, 31);
  (void)__builtin_spe_evlwheu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwheu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwhosu(&p, 1);
  (void)__builtin_spe_evlwhosu(&p, 31);
  (void)__builtin_spe_evlwhosu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwhosu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwhouu(&p, 1);
  (void)__builtin_spe_evlwhouu(&p, 31);
  (void)__builtin_spe_evlwhouu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwhouu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwhsplatu(&p, 1);
  (void)__builtin_spe_evlwhsplatu(&p, 31);
  (void)__builtin_spe_evlwhsplatu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwhsplatu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwhsplatwu(&p, 1);
  (void)__builtin_spe_evlwhsplatwu(&p, 31);
  (void)__builtin_spe_evlwhsplatwu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwhsplatwu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwwsplatu(&p, 1);
  (void)__builtin_spe_evlwwsplatu(&p, 31);
  (void)__builtin_spe_evlwwsplatu(&p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evlwwsplatu(&p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evsplatfia(-16);
  (void)__builtin_spe_evsplatfia(15);
  (void)__builtin_spe_evsplatfia(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfia(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfib(-16);
  (void)__builtin_spe_evsplatfib(15);
  (void)__builtin_spe_evsplatfib(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfib(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfiba(-16);
  (void)__builtin_spe_evsplatfiba(15);
  (void)__builtin_spe_evsplatfiba(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfiba(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfibo(-16);
  (void)__builtin_spe_evsplatfibo(15);
  (void)__builtin_spe_evsplatfibo(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfibo(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfiboa(-16);
  (void)__builtin_spe_evsplatfiboa(15);
  (void)__builtin_spe_evsplatfiboa(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfiboa(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfid(-16);
  (void)__builtin_spe_evsplatfid(15);
  (void)__builtin_spe_evsplatfid(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfid(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfida(-16);
  (void)__builtin_spe_evsplatfida(15);
  (void)__builtin_spe_evsplatfida(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfida(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfih(-16);
  (void)__builtin_spe_evsplatfih(15);
  (void)__builtin_spe_evsplatfih(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfih(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfiha(-16);
  (void)__builtin_spe_evsplatfiha(15);
  (void)__builtin_spe_evsplatfiha(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfiha(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfiho(-16);
  (void)__builtin_spe_evsplatfiho(15);
  (void)__builtin_spe_evsplatfiho(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfiho(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfihoa(-16);
  (void)__builtin_spe_evsplatfihoa(15);
  (void)__builtin_spe_evsplatfihoa(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfihoa(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfio(-16);
  (void)__builtin_spe_evsplatfio(15);
  (void)__builtin_spe_evsplatfio(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfio(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfioa(-16);
  (void)__builtin_spe_evsplatfioa(15);
  (void)__builtin_spe_evsplatfioa(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatfioa(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatia(-16);
  (void)__builtin_spe_evsplatia(15);
  (void)__builtin_spe_evsplatia(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatia(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatib(-16);
  (void)__builtin_spe_evsplatib(15);
  (void)__builtin_spe_evsplatib(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatib(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatiba(-16);
  (void)__builtin_spe_evsplatiba(15);
  (void)__builtin_spe_evsplatiba(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatiba(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatibe(-16);
  (void)__builtin_spe_evsplatibe(15);
  (void)__builtin_spe_evsplatibe(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatibe(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatibea(-16);
  (void)__builtin_spe_evsplatibea(15);
  (void)__builtin_spe_evsplatibea(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatibea(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatid(-16);
  (void)__builtin_spe_evsplatid(15);
  (void)__builtin_spe_evsplatid(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatid(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatida(-16);
  (void)__builtin_spe_evsplatida(15);
  (void)__builtin_spe_evsplatida(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatida(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatie(-16);
  (void)__builtin_spe_evsplatie(15);
  (void)__builtin_spe_evsplatie(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatie(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatiea(-16);
  (void)__builtin_spe_evsplatiea(15);
  (void)__builtin_spe_evsplatiea(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatiea(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatih(-16);
  (void)__builtin_spe_evsplatih(15);
  (void)__builtin_spe_evsplatih(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatih(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatiha(-16);
  (void)__builtin_spe_evsplatiha(15);
  (void)__builtin_spe_evsplatiha(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatiha(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatihe(-16);
  (void)__builtin_spe_evsplatihe(15);
  (void)__builtin_spe_evsplatihe(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatihe(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatihea(-16);
  (void)__builtin_spe_evsplatihea(15);
  (void)__builtin_spe_evsplatihea(-17); // expected-error {{argument value -17 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evsplatihea(16); // expected-error {{argument value 16 is outside the valid range [-16, 15]}}
  (void)__builtin_spe_evstdbu(a, &p, 1);
  (void)__builtin_spe_evstdbu(a, &p, 31);
  (void)__builtin_spe_evstdbu(a, &p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstdbu(a, &p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstddu(a, &p, 1);
  (void)__builtin_spe_evstddu(a, &p, 31);
  (void)__builtin_spe_evstddu(a, &p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstddu(a, &p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstdhu(a, &p, 1);
  (void)__builtin_spe_evstdhu(a, &p, 31);
  (void)__builtin_spe_evstdhu(a, &p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstdhu(a, &p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstdwu(a, &p, 1);
  (void)__builtin_spe_evstdwu(a, &p, 31);
  (void)__builtin_spe_evstdwu(a, &p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstdwu(a, &p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evsthbu(a, &p, 1);
  (void)__builtin_spe_evsthbu(a, &p, 31);
  (void)__builtin_spe_evsthbu(a, &p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evsthbu(a, &p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwbeu(a, &p, 1);
  (void)__builtin_spe_evstwbeu(a, &p, 31);
  (void)__builtin_spe_evstwbeu(a, &p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwbeu(a, &p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwbou(a, &p, 1);
  (void)__builtin_spe_evstwbou(a, &p, 31);
  (void)__builtin_spe_evstwbou(a, &p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwbou(a, &p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwbu(a, &p, 1);
  (void)__builtin_spe_evstwbu(a, &p, 31);
  (void)__builtin_spe_evstwbu(a, &p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwbu(a, &p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwheu(a, &p, 1);
  (void)__builtin_spe_evstwheu(a, &p, 31);
  (void)__builtin_spe_evstwheu(a, &p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwheu(a, &p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwhou(a, &p, 1);
  (void)__builtin_spe_evstwhou(a, &p, 31);
  (void)__builtin_spe_evstwhou(a, &p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwhou(a, &p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwweu(a, &p, 1);
  (void)__builtin_spe_evstwweu(a, &p, 31);
  (void)__builtin_spe_evstwweu(a, &p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwweu(a, &p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwwou(a, &p, 1);
  (void)__builtin_spe_evstwwou(a, &p, 31);
  (void)__builtin_spe_evstwwou(a, &p, 0); // expected-error {{argument value 0 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evstwwou(a, &p, 32); // expected-error {{argument value 32 is outside the valid range [1, 31]}}
  (void)__builtin_spe_evaddib(a, 0);
  (void)__builtin_spe_evaddib(a, 31);
  (void)__builtin_spe_evaddib(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evaddib(a, 32); // expected-error {{argument value 32 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evaddih(a, 0);
  (void)__builtin_spe_evaddih(a, 31);
  (void)__builtin_spe_evaddih(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evaddih(a, 32); // expected-error {{argument value 32 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evsli(a, 0);
  (void)__builtin_spe_evsli(a, 31);
  (void)__builtin_spe_evsli(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evsli(a, 32); // expected-error {{argument value 32 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evsris(a, 0);
  (void)__builtin_spe_evsris(a, 31);
  (void)__builtin_spe_evsris(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evsris(a, 32); // expected-error {{argument value 32 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evsriu(a, 0);
  (void)__builtin_spe_evsriu(a, 31);
  (void)__builtin_spe_evsriu(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evsriu(a, 32); // expected-error {{argument value 32 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evsubifb(a, 0);
  (void)__builtin_spe_evsubifb(a, 31);
  (void)__builtin_spe_evsubifb(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evsubifb(a, 32); // expected-error {{argument value 32 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evsubifh(a, 0);
  (void)__builtin_spe_evsubifh(a, 31);
  (void)__builtin_spe_evsubifh(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evsubifh(a, 32); // expected-error {{argument value 32 is outside the valid range [0, 31]}}
  (void)__builtin_spe_evclrbe(a, 0);
  (void)__builtin_spe_evclrbe(a, 15);
  (void)__builtin_spe_evclrbe(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evclrbe(a, 16); // expected-error {{argument value 16 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evclrbo(a, 0);
  (void)__builtin_spe_evclrbo(a, 15);
  (void)__builtin_spe_evclrbo(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evclrbo(a, 16); // expected-error {{argument value 16 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evclrh(a, 0);
  (void)__builtin_spe_evclrh(a, 15);
  (void)__builtin_spe_evclrh(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evclrh(a, 16); // expected-error {{argument value 16 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evrlhi(a, 0);
  (void)__builtin_spe_evrlhi(a, 15);
  (void)__builtin_spe_evrlhi(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evrlhi(a, 16); // expected-error {{argument value 16 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evslhi(a, 0);
  (void)__builtin_spe_evslhi(a, 15);
  (void)__builtin_spe_evslhi(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evslhi(a, 16); // expected-error {{argument value 16 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evsrhis(a, 0);
  (void)__builtin_spe_evsrhis(a, 15);
  (void)__builtin_spe_evsrhis(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evsrhis(a, 16); // expected-error {{argument value 16 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evsrhiu(a, 0);
  (void)__builtin_spe_evsrhiu(a, 15);
  (void)__builtin_spe_evsrhiu(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evsrhiu(a, 16); // expected-error {{argument value 16 is outside the valid range [0, 15]}}
  (void)__builtin_spe_evsloi(a, 0);
  (void)__builtin_spe_evsloi(a, 7);
  (void)__builtin_spe_evsloi(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evsloi(a, 8); // expected-error {{argument value 8 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evsrois(a, 0);
  (void)__builtin_spe_evsrois(a, 7);
  (void)__builtin_spe_evsrois(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evsrois(a, 8); // expected-error {{argument value 8 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evsroiu(a, 0);
  (void)__builtin_spe_evsroiu(a, 7);
  (void)__builtin_spe_evsroiu(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evsroiu(a, 8); // expected-error {{argument value 8 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evsplatb(a, 0);
  (void)__builtin_spe_evsplatb(a, 7);
  (void)__builtin_spe_evsplatb(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evsplatb(a, 8); // expected-error {{argument value 8 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evrlbi(a, 0);
  (void)__builtin_spe_evrlbi(a, 7);
  (void)__builtin_spe_evrlbi(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evrlbi(a, 8); // expected-error {{argument value 8 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evslbi(a, 0);
  (void)__builtin_spe_evslbi(a, 7);
  (void)__builtin_spe_evslbi(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evslbi(a, 8); // expected-error {{argument value 8 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evsrbis(a, 0);
  (void)__builtin_spe_evsrbis(a, 7);
  (void)__builtin_spe_evsrbis(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evsrbis(a, 8); // expected-error {{argument value 8 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evsrbiu(a, 0);
  (void)__builtin_spe_evsrbiu(a, 7);
  (void)__builtin_spe_evsrbiu(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evsrbiu(a, 8); // expected-error {{argument value 8 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evsplath(a, 0);
  (void)__builtin_spe_evsplath(a, 3);
  (void)__builtin_spe_evsplath(a, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evsplath(a, 4); // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evxtrb(a, 0, 1);
  (void)__builtin_spe_evxtrb(a, 7, 1);
  (void)__builtin_spe_evxtrb(a, -1, 1); // expected-error {{argument value 4294967295 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evxtrb(a, 8, 1); // expected-error {{argument value 8 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evxtrb(a, 1, 0);
  (void)__builtin_spe_evxtrb(a, 1, 7);
  (void)__builtin_spe_evxtrb(a, 1, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evxtrb(a, 1, 8); // expected-error {{argument value 8 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evxtrh(a, 0, 1);
  (void)__builtin_spe_evxtrh(a, 3, 1);
  (void)__builtin_spe_evxtrh(a, -1, 1); // expected-error {{argument value 4294967295 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evxtrh(a, 4, 1); // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evxtrh(a, 1, 0);
  (void)__builtin_spe_evxtrh(a, 1, 3);
  (void)__builtin_spe_evxtrh(a, 1, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evxtrh(a, 1, 4); // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evinsb(a, a, 0, 1);
  (void)__builtin_spe_evinsb(a, a, 7, 1);
  (void)__builtin_spe_evinsb(a, a, -1, 1); // expected-error {{argument value 4294967295 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evinsb(a, a, 8, 1); // expected-error {{argument value 8 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evinsb(a, a, 1, 0);
  (void)__builtin_spe_evinsb(a, a, 1, 7);
  (void)__builtin_spe_evinsb(a, a, 1, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evinsb(a, a, 1, 8); // expected-error {{argument value 8 is outside the valid range [0, 7]}}
  (void)__builtin_spe_evinsh(a, a, 0, 1);
  (void)__builtin_spe_evinsh(a, a, 3, 1);
  (void)__builtin_spe_evinsh(a, a, -1, 1); // expected-error {{argument value 4294967295 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evinsh(a, a, 4, 1); // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evinsh(a, a, 1, 0);
  (void)__builtin_spe_evinsh(a, a, 1, 3);
  (void)__builtin_spe_evinsh(a, a, 1, -1); // expected-error {{argument value 4294967295 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evinsh(a, a, 1, 4); // expected-error {{argument value 4 is outside the valid range [0, 3]}}
  (void)__builtin_spe_evxtrd(a, a, 1);
  (void)__builtin_spe_evxtrd(a, a, 7);
  (void)__builtin_spe_evxtrd(a, a, 0); // expected-error {{argument value 0 is outside the valid range [1, 7]}}
  (void)__builtin_spe_evxtrd(a, a, 8); // expected-error {{argument value 8 is outside the valid range [1, 7]}}
}

void constant(v2i a, void *p, int n) {
  (void)__builtin_spe_evaddib(a, n); // expected-error {{argument to '__builtin_spe_evaddib' must be a constant integer}}
  (void)__builtin_spe_evlddu(&p, n); // expected-error {{argument to '__builtin_spe_evlddu' must be a constant integer}}
}
