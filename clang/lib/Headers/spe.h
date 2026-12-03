/*===---- spe.h - PowerPC SPE and SPE2 programming interface ---------------===
 *
 * Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
 * See https://llvm.org/LICENSE.txt for license information.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 *
 *===-----------------------------------------------------------------------===
 */

/* The C interface of "Enhanced Signal Processing Extension and Embedded
 * Floating-Point Version 2 Auxiliary Processing Units Programming Interface
 * Manual" (SPE2PIM), Rev. 1.0-2, 08/2013. Section numbers refer to it.
 *
 * The compiler predeclares the __ev64_*__ types of SPE2PIM 2.2.1 whenever SPE
 * is enabled, and defines __SPE__, which SPE2PIM 2.2.5 keeps out of this
 * header. This header holds the intrinsics (SPE2PIM 2.2.5).
 *
 * Elements are numbered as in SPE2PIM 4.1, Figures 4-1 and 4-2: element 0 is
 * the most significant word, halfword or byte of the 64-bit register.
 */

#ifndef __SPE_H
#define __SPE_H

/* On a big-endian target the most significant element of the register is
 * also element 0 of the vector in memory (SPE2PIM 3.2, Figure 3-294). */
#if !defined(__SPE__)
#error "SPE is not enabled; use -mspe or an -mcpu that has SPE"
#elif __BYTE_ORDER__ != __ORDER_BIG_ENDIAN__
#error "<spe.h> supports big-endian targets only"
#else

#include <stdint.h>

#define __SPE_ATTRS __attribute__((__always_inline__, __nodebug__))

/* GCC vectors with the layout of the SPE types. An __ev64_*__ type other
 * than __ev64_opaque__ converts implicitly to and from the GCC vector with
 * its element type, which is how this header reaches the elements: SPE2PIM
 * 2.2.3 gives the __ev64_*__ types no subscript operator. */
typedef uint8_t __spe_v8u8 __attribute__((__vector_size__(8)));
typedef int8_t __spe_v8s8 __attribute__((__vector_size__(8)));
typedef uint16_t __spe_v4u16 __attribute__((__vector_size__(8)));
typedef int16_t __spe_v4s16 __attribute__((__vector_size__(8)));
typedef uint32_t __spe_v2u32 __attribute__((__vector_size__(8)));
typedef int32_t __spe_v2s32 __attribute__((__vector_size__(8)));
typedef uint64_t __spe_v1u64 __attribute__((__vector_size__(8)));
typedef int64_t __spe_v1s64 __attribute__((__vector_size__(8)));
typedef float __spe_v2fs __attribute__((__vector_size__(8)));

/* Reinterpret an __ev64_opaque__ value as a GCC vector. __ev64_opaque__
 * converts implicitly to every other __ev64_*__ type (SPE2PIM 2.2.3.2), and
 * no conversion changes the bits (SPE2PIM 2.2.3.6). */
#define __SPE_AS(__ev64_type, __gcc_type, __tag)                               \
  static __inline__ __gcc_type __SPE_ATTRS __spe_as_##__tag(                   \
      __ev64_opaque__ __a) {                                                   \
    __ev64_type __v = __a;                                                     \
    return __v;                                                                \
  }                                                                            \
  static __inline__ __ev64_opaque__ __SPE_ATTRS __spe_from_##__tag(            \
      __gcc_type __a) {                                                        \
    __ev64_type __v = __a;                                                     \
    return __v;                                                                \
  }
__SPE_AS(__ev64_u8__, __spe_v8u8, v8u8)
__SPE_AS(__ev64_s8__, __spe_v8s8, v8s8)
__SPE_AS(__ev64_u16__, __spe_v4u16, v4u16)
__SPE_AS(__ev64_s16__, __spe_v4s16, v4s16)
__SPE_AS(__ev64_u32__, __spe_v2u32, v2u32)
__SPE_AS(__ev64_s32__, __spe_v2s32, v2s32)
__SPE_AS(__ev64_u64__, __spe_v1u64, v1u64)
__SPE_AS(__ev64_s64__, __spe_v1s64, v1s64)
__SPE_AS(__ev64_fs__, __spe_v2fs, v2fs)
#undef __SPE_AS

/* SPE2PIM 4.1.1, Creation Intrinsics. The first argument is element 0. */

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_create_u64(uint64_t __a) {
  return __spe_from_v1u64((__spe_v1u64){__a});
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_create_s64(int64_t __a) {
  return __spe_from_v1s64((__spe_v1s64){__a});
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_create_fs(float __a,
                                                             float __b) {
  return __spe_from_v2fs((__spe_v2fs){__a, __b});
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_create_u32(uint32_t __a,
                                                              uint32_t __b) {
  return __spe_from_v2u32((__spe_v2u32){__a, __b});
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_create_s32(int32_t __a,
                                                              int32_t __b) {
  return __spe_from_v2s32((__spe_v2s32){__a, __b});
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_create_u16(uint16_t __a,
                                                              uint16_t __b,
                                                              uint16_t __c,
                                                              uint16_t __d) {
  return __spe_from_v4u16((__spe_v4u16){__a, __b, __c, __d});
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_create_s16(int16_t __a,
                                                              int16_t __b,
                                                              int16_t __c,
                                                              int16_t __d) {
  return __spe_from_v4s16((__spe_v4s16){__a, __b, __c, __d});
}

static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_create_u8(uint8_t __a, uint8_t __b, uint8_t __c, uint8_t __d, uint8_t __e,
               uint8_t __f, uint8_t __g, uint8_t __h) {
  return __spe_from_v8u8((__spe_v8u8){__a, __b, __c, __d, __e, __f, __g, __h});
}

static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_create_s8(int8_t __a, int8_t __b, int8_t __c, int8_t __d, int8_t __e,
               int8_t __f, int8_t __g, int8_t __h) {
  return __spe_from_v8s8((__spe_v8s8){__a, __b, __c, __d, __e, __f, __g, __h});
}

/* "maps to __ev_create_u32" and "maps to __ev_create_s32" (SPE2PIM 4.1.1). */
#define __ev_create_ufix32_u32 __ev_create_u32
#define __ev_create_sfix32_s32 __ev_create_s32

/* SPE2PIM 4.1.2, Convert Intrinsics. */

static __inline__ uint64_t __SPE_ATTRS __ev_convert_u64(__ev64_opaque__ __a) {
  return __spe_as_v1u64(__a)[0];
}

static __inline__ int64_t __SPE_ATTRS __ev_convert_s64(__ev64_opaque__ __a) {
  return __spe_as_v1s64(__a)[0];
}

/* SPE2PIM 4.1.3.2, Get Explicit Position. pos is 0 or 1 for words, 0 to 3
 * for halfwords and 0 to 7 for bytes. */

static __inline__ uint32_t __SPE_ATTRS __ev_get_u32(__ev64_opaque__ __a,
                                                    uint32_t __pos) {
  return __spe_as_v2u32(__a)[__pos];
}

static __inline__ int32_t __SPE_ATTRS __ev_get_s32(__ev64_opaque__ __a,
                                                   uint32_t __pos) {
  return __spe_as_v2s32(__a)[__pos];
}

static __inline__ float __SPE_ATTRS __ev_get_fs(__ev64_opaque__ __a,
                                                uint32_t __pos) {
  return __spe_as_v2fs(__a)[__pos];
}

static __inline__ uint16_t __SPE_ATTRS __ev_get_u16(__ev64_opaque__ __a,
                                                    uint32_t __pos) {
  return __spe_as_v4u16(__a)[__pos];
}

static __inline__ int16_t __SPE_ATTRS __ev_get_s16(__ev64_opaque__ __a,
                                                   uint32_t __pos) {
  return __spe_as_v4s16(__a)[__pos];
}

static __inline__ uint8_t __SPE_ATTRS __ev_get_u8(__ev64_opaque__ __a,
                                                  uint32_t __pos) {
  return __spe_as_v8u8(__a)[__pos];
}

static __inline__ int8_t __SPE_ATTRS __ev_get_s8(__ev64_opaque__ __a,
                                                 uint32_t __pos) {
  return __spe_as_v8s8(__a)[__pos];
}

/* "maps to __ev_get_u32" and "maps to __ev_get_s32" (SPE2PIM 4.1.3.2). */
#define __ev_get_ufix32_u32 __ev_get_u32
#define __ev_get_sfix32_s32 __ev_get_s32

/* SPE2PIM 4.1.3.1, Get_Upper/Lower: the upper word is element 0. */

static __inline__ uint32_t __SPE_ATTRS __ev_get_upper_u32(__ev64_opaque__ __a) {
  return __ev_get_u32(__a, 0);
}

static __inline__ uint32_t __SPE_ATTRS __ev_get_lower_u32(__ev64_opaque__ __a) {
  return __ev_get_u32(__a, 1);
}

static __inline__ int32_t __SPE_ATTRS __ev_get_upper_s32(__ev64_opaque__ __a) {
  return __ev_get_s32(__a, 0);
}

static __inline__ int32_t __SPE_ATTRS __ev_get_lower_s32(__ev64_opaque__ __a) {
  return __ev_get_s32(__a, 1);
}

static __inline__ float __SPE_ATTRS __ev_get_upper_fs(__ev64_opaque__ __a) {
  return __ev_get_fs(__a, 0);
}

static __inline__ float __SPE_ATTRS __ev_get_lower_fs(__ev64_opaque__ __a) {
  return __ev_get_fs(__a, 1);
}

/* The "maps to" aliases of SPE2PIM 4.1.3.1. */
#define __ev_get_upper_ufix32_u32 __ev_get_upper_u32
#define __ev_get_lower_ufix32_u32 __ev_get_lower_u32
#define __ev_get_upper_sfix32_s32 __ev_get_upper_s32
#define __ev_get_lower_sfix32_s32 __ev_get_lower_s32

/* SPE2PIM 4.1.4.3, Set Explicit Position: a copy of a with element pos set to
 * b. */

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_set_u32(__ev64_opaque__ __a,
                                                           uint32_t __b,
                                                           uint32_t __pos) {
  __spe_v2u32 __v = __spe_as_v2u32(__a);
  __v[__pos] = __b;
  return __spe_from_v2u32(__v);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_set_s32(__ev64_opaque__ __a,
                                                           int32_t __b,
                                                           uint32_t __pos) {
  __spe_v2s32 __v = __spe_as_v2s32(__a);
  __v[__pos] = __b;
  return __spe_from_v2s32(__v);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_set_fs(__ev64_opaque__ __a,
                                                          float __b,
                                                          uint32_t __pos) {
  __spe_v2fs __v = __spe_as_v2fs(__a);
  __v[__pos] = __b;
  return __spe_from_v2fs(__v);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_set_u16(__ev64_opaque__ __a,
                                                           uint16_t __b,
                                                           uint32_t __pos) {
  __spe_v4u16 __v = __spe_as_v4u16(__a);
  __v[__pos] = __b;
  return __spe_from_v4u16(__v);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_set_s16(__ev64_opaque__ __a,
                                                           int16_t __b,
                                                           uint32_t __pos) {
  __spe_v4s16 __v = __spe_as_v4s16(__a);
  __v[__pos] = __b;
  return __spe_from_v4s16(__v);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_set_u8(__ev64_opaque__ __a,
                                                          uint8_t __b,
                                                          uint32_t __pos) {
  __spe_v8u8 __v = __spe_as_v8u8(__a);
  __v[__pos] = __b;
  return __spe_from_v8u8(__v);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_set_s8(__ev64_opaque__ __a,
                                                          int8_t __b,
                                                          uint32_t __pos) {
  __spe_v8s8 __v = __spe_as_v8s8(__a);
  __v[__pos] = __b;
  return __spe_from_v8s8(__v);
}

/* "maps to __ev_set_u32" and "maps to __ev_set_s32" (SPE2PIM 4.1.4.3). */
#define __ev_set_ufix32_u32 __ev_set_u32
#define __ev_set_sfix32_s32 __ev_set_s32

/* SPE2PIM 4.1.4.1, Set_Upper/Lower. */

static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_set_upper_u32(__ev64_opaque__ __a, uint32_t __b) {
  return __ev_set_u32(__a, __b, 0);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_set_lower_u32(__ev64_opaque__ __a, uint32_t __b) {
  return __ev_set_u32(__a, __b, 1);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_set_upper_s32(__ev64_opaque__ __a, int32_t __b) {
  return __ev_set_s32(__a, __b, 0);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_set_lower_s32(__ev64_opaque__ __a, int32_t __b) {
  return __ev_set_s32(__a, __b, 1);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_set_upper_fs(__ev64_opaque__ __a, float __b) {
  return __ev_set_fs(__a, __b, 0);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_set_lower_fs(__ev64_opaque__ __a, float __b) {
  return __ev_set_fs(__a, __b, 1);
}

/* The "maps to" aliases of SPE2PIM 4.1.4.1. */
#define __ev_set_upper_ufix32_u32 __ev_set_upper_u32
#define __ev_set_lower_ufix32_u32 __ev_set_lower_u32
#define __ev_set_upper_sfix32_s32 __ev_set_upper_s32
#define __ev_set_lower_sfix32_s32 __ev_set_lower_s32

/* Not here yet: the fixed-point <-> float accessors (*_sfix32_fs and
 * *_ufix32_fs of SPE2PIM 4.1.1, 4.1.3 and 4.1.4; examples in 5.2), which
 * convert as the EFP2 intrinsics __ev_fsctsf, __ev_fsctuf, __ev_fscfsf and
 * __ev_fscfuf do, and the accumulator intrinsics __ev_set_acc_* (SPE2PIM
 * 4.1.4.2), which need evmra. Both wait for the SPE builtins. */

/* SPE2PIM 4.2.2.1, SPEFSCR Low-Level Accessors. SPEFSCR is SPR 512
 * (SPE2PIM 4.2.1, Figure 4-3); field bit n of Table 4-1 (n = 32 to 63) is bit
 * 63 - n of the 32-bit value that mfspr returns. As with <fenv.h>, the
 * compiler does not order these accesses against floating-point operations.
 */

static __inline__ uint32_t __SPE_ATTRS __spe_mfspefscr(void) {
  uint32_t __r;
  __asm__ __volatile__("mfspr %0, 512" : "=r"(__r));
  return __r;
}

static __inline__ void __SPE_ATTRS __spe_mtspefscr(uint32_t __v) {
  __asm__ __volatile__("mtspr 512, %0" : : "r"(__v));
}

#define __SPE_GET_SPEFSCR(__field, __bit)                                      \
  static __inline__ uint32_t __SPE_ATTRS __ev_get_spefscr_##__field(void) {    \
    return (__spe_mfspefscr() >> (63 - (__bit))) & 1;                          \
  }
__SPE_GET_SPEFSCR(sovh, 32)
__SPE_GET_SPEFSCR(ovh, 33)
__SPE_GET_SPEFSCR(fgh, 34)
__SPE_GET_SPEFSCR(fxh, 35)
__SPE_GET_SPEFSCR(finvh, 36)
__SPE_GET_SPEFSCR(fdbzh, 37)
__SPE_GET_SPEFSCR(funfh, 38)
__SPE_GET_SPEFSCR(fovfh, 39)
__SPE_GET_SPEFSCR(finxs, 42)
__SPE_GET_SPEFSCR(finvs, 43)
__SPE_GET_SPEFSCR(fdbzs, 44)
__SPE_GET_SPEFSCR(funfs, 45)
__SPE_GET_SPEFSCR(fovfs, 46)
__SPE_GET_SPEFSCR(mode, 47)
__SPE_GET_SPEFSCR(sov, 48)
__SPE_GET_SPEFSCR(ov, 49)
__SPE_GET_SPEFSCR(fg, 50)
__SPE_GET_SPEFSCR(fx, 51)
__SPE_GET_SPEFSCR(finv, 52)
__SPE_GET_SPEFSCR(fdbz, 53)
__SPE_GET_SPEFSCR(funf, 54)
__SPE_GET_SPEFSCR(fovf, 55)
__SPE_GET_SPEFSCR(finxe, 57)
__SPE_GET_SPEFSCR(finve, 58)
__SPE_GET_SPEFSCR(fdbze, 59)
__SPE_GET_SPEFSCR(funfe, 60)
__SPE_GET_SPEFSCR(fovfe, 61)
#undef __SPE_GET_SPEFSCR

/* FRMC is bits 62:63 (SPE2PIM Table 4-1): 0 nearest, 1 toward zero,
 * 2 toward +infinity, 3 toward -infinity. */
static __inline__ uint32_t __SPE_ATTRS __ev_get_spefscr_frmc(void) {
  return __spe_mfspefscr() & 3;
}

/* SPEFSCR Clear and Set Functions (SPE2PIM 4.2.2.1): the summary overflow
 * and sticky bits can be cleared, and only the rounding mode can be set. */

#define __SPE_CLR_SPEFSCR(__field, __bit)                                      \
  static __inline__ void __SPE_ATTRS __ev_clr_spefscr_##__field(void) {        \
    __spe_mtspefscr(__spe_mfspefscr() & ~(UINT32_C(1) << (63 - (__bit))));     \
  }
__SPE_CLR_SPEFSCR(sovh, 32)
__SPE_CLR_SPEFSCR(sov, 48)
__SPE_CLR_SPEFSCR(finxs, 42)
__SPE_CLR_SPEFSCR(finvs, 43)
__SPE_CLR_SPEFSCR(fdbzs, 44)
__SPE_CLR_SPEFSCR(funfs, 45)
__SPE_CLR_SPEFSCR(fovfs, 46)
#undef __SPE_CLR_SPEFSCR

static __inline__ void __SPE_ATTRS __ev_set_spefscr_frmc(uint32_t __rnd) {
  __spe_mtspefscr((__spe_mfspefscr() & ~UINT32_C(3)) | (__rnd & 3));
}

#undef __SPE_ATTRS

/* SPE2PIM 4.3.3, Additional Library Routines. SPE2PIM 2.2.5 requires their
 * prototypes in <spe.h>; the C library provides them. */
#ifdef __cplusplus
extern "C" {
#endif
int8_t atosfix8(const char *__str);
int16_t atosfix16(const char *__str);
int32_t atosfix32(const char *__str);
int64_t atosfix64(const char *__str);
uint8_t atoufix8(const char *__str);
uint16_t atoufix16(const char *__str);
uint32_t atoufix32(const char *__str);
uint64_t atoufix64(const char *__str);
int8_t strtosfix8(const char *__str, char **__endptr);
int16_t strtosfix16(const char *__str, char **__endptr);
int32_t strtosfix32(const char *__str, char **__endptr);
int64_t strtosfix64(const char *__str, char **__endptr);
uint8_t strtoufix8(const char *__str, char **__endptr);
uint16_t strtoufix16(const char *__str, char **__endptr);
uint32_t strtoufix32(const char *__str, char **__endptr);
uint64_t strtoufix64(const char *__str, char **__endptr);
#ifdef __cplusplus
}
#endif

#endif /* __SPE__ and big-endian */
#endif /* __SPE_H */
