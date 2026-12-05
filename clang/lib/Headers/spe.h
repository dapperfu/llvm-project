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
/* The 32-bit elements are unsigned int and int, as in __ev64_u32__ and
 * __ev64_s32__; uint32_t and int32_t are long on the PowerPC EABI (Power
 * Architecture 32-bit ABI Supplement 1.0 Embedded, 6.1.3). */
typedef unsigned int __spe_v2u32 __attribute__((__vector_size__(8)));
typedef int __spe_v2s32 __attribute__((__vector_size__(8)));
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

/* SPE2PIM 2.2.4.2: the predicates return a truth value. */
#ifdef __cplusplus
#define __SPE_BOOL bool
#else
#define __SPE_BOOL _Bool
#endif

/* The EFP2 operations that only EFPU2 has, such as __ev_fsmax, compile in
 * functions with the efpu2 feature. */
#define __SPE_EFPU2_ATTRS                                                      \
  __attribute__((__always_inline__, __nodebug__, __target__("efpu2")))

/* The SPE2 operations of SPE2PIM 3.7.1 that SPE 1.1 lacks, such as __ev_absb,
 * compile in functions with the spe2 feature. SPE2PIM 2.2.5 names no macro for
 * SPE2. The intrinsics that are macros rely on the builtins' own feature
 * check. */
#define __SPE_SPE2_ATTRS                                                       \
  __attribute__((__always_inline__, __nodebug__, __target__("spe2")))

/* The modify forms (SPE2PIM 3.2.3), for example __ev_lddmx (p. 3-418): rA
 * holds the mode in bits 0:3 and the index in bits 32:63, EA = rA32:63 + b,
 * and rA32:63 is updated after the access. The intrinsics pass parameter a as
 * a pointer (T *&p), which holds no mode bits, so they use the linear mode
 * of 3.2.3.1 (mode 0000): EA = p + b, then p = p + b. SPE2PIM 3.6.1.4 is "STILL
 * IN DEFINITION". The circular and bit-reversed modes (3.2.3.2, 3.2.3.3) are
 * reached through the builtins, which take the whole 64-bit rA. */
#define __SPE_LOAD_MX(__builtin, __p, __b)                                     \
  __extension__({                                                              \
    __typeof__(__p) *__spe_pp = &(__p);                                        \
    __spe_v2s32 __spe_ra = {0, (int32_t)(__INTPTR_TYPE__) * __spe_pp};         \
    __ev64_opaque__ __spe_d = __spe_from_v2s32(__builtin(&__spe_ra, (__b)));   \
    *__spe_pp = (__typeof__(__p))(__INTPTR_TYPE__)__spe_ra[1];                 \
    __spe_d;                                                                   \
  })
#define __SPE_STORE_MX(__builtin, __v, __p, __b)                               \
  __extension__({                                                              \
    __typeof__(__p) *__spe_pp = &(__p);                                        \
    __spe_v2s32 __spe_ra = {0, (int32_t)(__INTPTR_TYPE__) * __spe_pp};         \
    __builtin(__spe_as_v2s32(__v), &__spe_ra, (__b));                          \
    *__spe_pp = (__typeof__(__p))(__INTPTR_TYPE__)__spe_ra[1];                 \
  })

/* BEGIN SPE2PIM 3.7 intrinsics (generated by plans/tools/gen_spe_header.py) */

/* SPE2PIM p. 3-17: brinc */
static __inline__ uint32_t __SPE_ATTRS __brinc(uint32_t __a, uint32_t __b) {
  return __builtin_spe_brinc(__a, __b);
}

/* SPE2PIM p. 3-18: circinc */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_circinc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_circinc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-20: evabs */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_abs(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evabs(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-21: evabsb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_absb(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evabsb(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-22: evabsbs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_absbs(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evabsbs(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-23: evabsd */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_absd(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evabsd(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-24: evabsdifsb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_absdifsb(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evabsdifsb(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-25: evabsdifsh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_absdifsh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evabsdifsh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-26: evabsdifsw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_absdifsw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evabsdifsw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-27: evabsdifub */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_absdifub(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evabsdifub(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-28: evabsdifuh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_absdifuh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evabsdifuh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-29: evabsdifuw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_absdifuw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evabsdifuw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-30: evabsds */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_absds(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evabsds(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-31: evabsh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_absh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evabsh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-32: evabshs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_abshs(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evabshs(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-33: evabss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_abss(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evabss(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-34: evadd2subf2h */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_add2subf2h(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evadd2subf2h(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-35: evadd2subf2hss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_add2subf2hss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evadd2subf2hss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-36: evaddsmiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addsmiaa(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evaddsmiaa(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-37: evaddb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addb(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddb(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-38: evaddbss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addbss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddbss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-39: evaddbus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addbus(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddbus(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-40: evaddd */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addd(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddd(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-41: evadddss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_adddss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evadddss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-42: evadddus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_adddus(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evadddus(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-43: evaddh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-44: evaddhhisw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addhhisw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddhhisw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-45: evaddhhiuw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addhhiuw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddhhiuw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-46: evaddhlosw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addhlosw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddhlosw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-47: evaddhlouw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addhlouw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddhlouw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-48: evaddhss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addhss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddhss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-49: evaddhus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addhus(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddhus(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-50: evaddhx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addhx(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddhx(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-51: evaddhxss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addhxss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddhxss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-52: evaddhxus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addhxus(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddhxus(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-53: evaddib */
#define __ev_addib(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evaddib(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-54: evaddih */
#define __ev_addih(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evaddih(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-55: evaddiw */
#define __ev_addiw(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evaddiw(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-56: evaddsmiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_addsmiaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evaddsmiaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-57: evaddssiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addssiaa(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evaddssiaa(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-58: evaddssiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_addssiaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evaddssiaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-59: evaddsubfh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addsubfh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddsubfh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-60: evaddsubfhss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addsubfhss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddsubfhss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-61: evaddsubfhx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addsubfhx(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddsubfhx(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-62: evaddsubfhxss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addsubfhxss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddsubfhxss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-63: evaddsubfw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addsubfw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddsubfw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-64: evaddsubfwss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addsubfwss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddsubfwss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-65: evaddsubfwx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addsubfwx(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddsubfwx(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-66: evaddsubfwxss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addsubfwxss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddsubfwxss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-67: evaddumiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_addumiaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evaddumiaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-68: evaddusiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addusiaa(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evaddusiaa(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-69: evaddusiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_addusiaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evaddusiaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-70: evaddw */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_addw(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-71: evaddwegsf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addwegsf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddwegsf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-72: evaddwegsi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addwegsi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddwegsi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-73: evaddwogsf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addwogsf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddwogsf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-74: evaddwogsi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addwogsi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddwogsi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-75: evaddwss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addwss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddwss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-76: evaddwus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addwus(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddwus(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-77: evaddwx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addwx(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddwx(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-78: evaddwxss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addwxss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddwxss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-79: evaddwxus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_addwxus(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddwxus(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-80: evcmpeq */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_all_eq(__ev64_opaque__ __a,
                                                     __ev64_opaque__ __b) {
  return __builtin_spe_evcmpeq(0, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-81: evcmpgts */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_all_gts(__ev64_opaque__ __a,
                                                      __ev64_opaque__ __b) {
  return __builtin_spe_evcmpgts(0, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-82: evcmpgtu */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_all_gtu(__ev64_opaque__ __a,
                                                      __ev64_opaque__ __b) {
  return __builtin_spe_evcmpgtu(0, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-83: evcmplts */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_all_lts(__ev64_opaque__ __a,
                                                      __ev64_opaque__ __b) {
  return __builtin_spe_evcmplts(0, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-84: evcmpltu */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_all_ltu(__ev64_opaque__ __a,
                                                      __ev64_opaque__ __b) {
  return __builtin_spe_evcmpltu(0, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-85: evand */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_and(__ev64_opaque__ __a,
                                                       __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evand(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-86: evandc */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_andc(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evandc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-87: evavgbs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avgbs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavgbs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-88: evavgbsr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avgbsr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavgbsr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-89: evavgbu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avgbu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavgbu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-90: evavgbur */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avgbur(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavgbur(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-91: evavgds */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avgds(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavgds(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-92: evavgdsr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avgdsr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavgdsr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-93: evavgdu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avgdu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavgdu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-94: evavgdur */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avgdur(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavgdur(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-95: evavghs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avghs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavghs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-96: evavghsr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avghsr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavghsr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-97: evavghu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avghu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavghu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-98: evavghur */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avghur(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavghur(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-99: evavgws */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avgws(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavgws(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-100: evavgwsr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avgwsr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavgwsr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-101: evavgwu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avgwu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavgwu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-102: evavgwur */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_avgwur(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evavgwur(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-103: evclrbe */
#define __ev_clrbe(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evclrbe(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-104: evclrbo */
#define __ev_clrbo(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evclrbo(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-105: evclrh */
#define __ev_clrh(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evclrh(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-106: evcmpeq */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_any_eq(__ev64_opaque__ __a,
                                                     __ev64_opaque__ __b) {
  return __builtin_spe_evcmpeq(1, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-107: evcmpgts */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_any_gts(__ev64_opaque__ __a,
                                                      __ev64_opaque__ __b) {
  return __builtin_spe_evcmpgts(1, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-108: evcmpgtu */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_any_gtu(__ev64_opaque__ __a,
                                                      __ev64_opaque__ __b) {
  return __builtin_spe_evcmpgtu(1, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-109: evcmplts */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_any_lts(__ev64_opaque__ __a,
                                                      __ev64_opaque__ __b) {
  return __builtin_spe_evcmplts(1, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-110: evcmpltu */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_any_ltu(__ev64_opaque__ __a,
                                                      __ev64_opaque__ __b) {
  return __builtin_spe_evcmpltu(1, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-111: evcntlsh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_cntlsh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evcntlsh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-112: evcntlsw */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_cntlsw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evcntlsw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-113: evcntlzh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_cntlzh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evcntlzh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-114: evcntlzw */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_cntlzw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evcntlzw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-115: evdiff2his */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_diff2his(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evdiff2his(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-115: evdiff2hisa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_diff2hisa(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evdiff2hisa(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-116: evdiff2hisaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_diff2hisaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evdiff2hisaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-117: evdivs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_divs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdivs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-118: evdivu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_divu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdivu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-119: evdivws */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_divws(__ev64_opaque__ __a,
                                                         __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdivws(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-120: evdivwsf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_divwsf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdivwsf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-121: evdivwu */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_divwu(__ev64_opaque__ __a,
                                                         __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdivwu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-122: evdivwuf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_divwuf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdivwuf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-123: evdlveb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dlveb(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdlveb(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-124: evdlveh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dlveh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdlveh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-125: evdlveob */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dlveob(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdlveob(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-126: evdlveoh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dlveoh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdlveoh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-127: evdlvob */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dlvob(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdlvob(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-128: evdlvoeb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dlvoeb(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdlvoeb(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-129: evdlvoeh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dlvoeh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdlvoeh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-130: evdlvoh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dlvoh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdlvoh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-131: evdotp4hgasmf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgasmf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgasmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-131: evdotp4hgasmfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgasmfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgasmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-132: evdotp4hgasmfaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgasmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgasmfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-134: evdotp4hgasmfaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotp4hgasmfaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotp4hgasmfaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-135: evdotp4hgasmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgasmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgasmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-135: evdotp4hgasmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgasmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgasmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-136: evdotp4hgasmiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgasmiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgasmiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-137: evdotp4hgasmiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotp4hgasmiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotp4hgasmiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-138: evdotp4hgasumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgasumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgasumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-138: evdotp4hgasumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgasumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgasumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-139: evdotp4hgasumiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgasumiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgasumiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-140: evdotp4hgasumiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotp4hgasumiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotp4hgasumiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-141: evdotp4hgaumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgaumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgaumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-141: evdotp4hgaumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgaumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgaumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-142: evdotp4hgaumiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgaumiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgaumiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-143: evdotp4hgaumiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotp4hgaumiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotp4hgaumiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-145: evdotp4hgssmf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgssmf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgssmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-145: evdotp4hgssmfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgssmfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgssmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-147: evdotp4hgssmfaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgssmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgssmfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-149: evdotp4hgssmfaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotp4hgssmfaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotp4hgssmfaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-151: evdotp4hgssmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgssmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgssmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-151: evdotp4hgssmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgssmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgssmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-153: evdotp4hgssmiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hgssmiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hgssmiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-155: evdotp4hgssmiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotp4hgssmiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotp4hgssmiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-157: evdotp4hxgasmf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hxgasmf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hxgasmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-157: evdotp4hxgasmfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hxgasmfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hxgasmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-159: evdotp4hxgasmfaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hxgasmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hxgasmfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-161: evdotp4hxgasmfaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotp4hxgasmfaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotp4hxgasmfaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-163: evdotp4hxgasmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hxgasmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hxgasmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-163: evdotp4hxgasmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hxgasmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hxgasmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-165: evdotp4hxgasmiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hxgasmiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hxgasmiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-167: evdotp4hxgasmiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotp4hxgasmiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotp4hxgasmiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-169: evdotp4hxgssmf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hxgssmf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hxgssmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-169: evdotp4hxgssmfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hxgssmfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hxgssmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-171: evdotp4hxgssmfaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hxgssmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hxgssmfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-173: evdotp4hxgssmfaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotp4hxgssmfaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotp4hxgssmfaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-175: evdotp4hxgssmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hxgssmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hxgssmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-175: evdotp4hxgssmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hxgssmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hxgssmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-177: evdotp4hxgssmiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotp4hxgssmiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotp4hxgssmiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-179: evdotp4hxgssmiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotp4hxgssmiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotp4hxgssmiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-180: evdotpbasmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpbasmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpbasmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-180: evdotpbasmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpbasmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpbasmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-181: evdotpbasmiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpbasmiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpbasmiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-183: evdotpbasmiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpbasmiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpbasmiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-184: evdotpbasumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpbasumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpbasumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-184: evdotpbasumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpbasumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpbasumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-185: evdotpbasumiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpbasumiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpbasumiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-187: evdotpbasumiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpbasumiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpbasumiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-188: evdotpbaumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpbaumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpbaumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-188: evdotpbaumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpbaumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpbaumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-189: evdotpbaumiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpbaumiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpbaumiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-191: evdotpbaumiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpbaumiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpbaumiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-192: evdotphasmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphasmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphasmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-192: evdotphasmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphasmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphasmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-193: evdotphasmiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphasmiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphasmiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-195: evdotphasmiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphasmiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphasmiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-197: evdotphassf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphassf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphassf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-197: evdotphassfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphassfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphassfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-199: evdotphassfaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphassfaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphassfaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-201: evdotphassfaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphassfaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphassfaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-203: evdotphassfr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphassfr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphassfr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-203: evdotphassfra */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphassfra(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphassfra(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-205: evdotphassfraaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphassfraaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphassfraaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-207: evdotphassfraaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphassfraaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphassfraaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-208: evdotphassi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphassi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphassi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-208: evdotphassia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphassia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphassia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-209: evdotphassiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphassiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphassiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-211: evdotphassiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphassiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphassiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-212: evdotphasumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphasumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphasumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-212: evdotphasumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphasumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphasumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-213: evdotphasumiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphasumiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphasumiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-215: evdotphasumiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphasumiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphasumiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-216: evdotphasusi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphasusi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphasusi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-216: evdotphasusia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphasusia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphasusia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-217: evdotphasusiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphasusiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphasusiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-219: evdotphasusiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphasusiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphasusiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-220: evdotphaumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphaumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphaumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-220: evdotphaumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphaumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphaumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-221: evdotphaumiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphaumiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphaumiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-223: evdotphaumiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphaumiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphaumiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-224: evdotphausi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphausi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphausi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-224: evdotphausia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphausia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphausia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-225: evdotphausiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphausiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphausiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-227: evdotphausiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphausiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphausiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-229: evdotphihcsmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphihcsmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphihcsmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-229: evdotphihcsmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphihcsmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphihcsmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-231: evdotphihcsmiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphihcsmiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphihcsmiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-233: evdotphihcsmiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphihcsmiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphihcsmiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-235: evdotphihcssf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphihcssf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphihcssf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-235: evdotphihcssfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphihcssfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphihcssfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-237: evdotphihcssfaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphihcssfaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphihcssfaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-239: evdotphihcssfaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphihcssfaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphihcssfaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-241: evdotphihcssfr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphihcssfr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphihcssfr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-241: evdotphihcssfra */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphihcssfra(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphihcssfra(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-243: evdotphihcssfraaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphihcssfraaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(__builtin_spe_evdotphihcssfraaw(__spe_as_v2s32(__a),
                                                          __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-245: evdotphihcssfraaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphihcssfraaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphihcssfraaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-247: evdotphihcssi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphihcssi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphihcssi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-247: evdotphihcssia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphihcssia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphihcssia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-249: evdotphihcssiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphihcssiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphihcssiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-251: evdotphihcssiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphihcssiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphihcssiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-253: evdotphssmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphssmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphssmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-253: evdotphssmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphssmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphssmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-255: evdotphssmiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphssmiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphssmiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-257: evdotphssmiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphssmiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphssmiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-259: evdotphsssf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphsssf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphsssf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-259: evdotphsssfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphsssfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphsssfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-261: evdotphsssfaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphsssfaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphsssfaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-263: evdotphsssfaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphsssfaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphsssfaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-265: evdotphsssfr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphsssfr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphsssfr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-265: evdotphsssfra */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphsssfra(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphsssfra(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-267: evdotphsssfraaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphsssfraaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphsssfraaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-269: evdotphsssfraaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphsssfraaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphsssfraaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-270: evdotphssmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphsssi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphssmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-270: evdotphssmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphsssia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphssmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-271: evdotphsssiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotphsssiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotphsssiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-273: evdotphsssiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotphsssiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotphsssiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-275: evdotplohcsmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotplohcsmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotplohcsmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-275: evdotplohcsmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotplohcsmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotplohcsmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-277: evdotplohcsmiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotplohcsmiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotplohcsmiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-279: evdotplohcsmiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotplohcsmiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotplohcsmiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-281: evdotplohcssf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotplohcssf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotplohcssf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-281: evdotplohcssfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotplohcssfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotplohcssfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-283: evdotplohcssfaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotplohcssfaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotplohcssfaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-285: evdotplohcssfaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotplohcssfaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotplohcssfaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-287: evdotplohcssfr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotplohcssfr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotplohcssfr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-287: evdotplohcssfra */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotplohcssfra(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotplohcssfra(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-289: evdotplohcssfraaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotplohcssfraaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(__builtin_spe_evdotplohcssfraaw(__spe_as_v2s32(__a),
                                                          __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-291: evdotplohcssfraaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotplohcssfraaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotplohcssfraaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-293: evdotplohcssi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotplohcssi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotplohcssi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-293: evdotplohcssia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotplohcssia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotplohcssia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-295: evdotplohcssiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotplohcssiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotplohcssiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-297: evdotplohcssiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotplohcssiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotplohcssiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-298: evdotpwasmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwasmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwasmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-298: evdotpwasmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwasmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwasmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-299: evdotpwasmiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwasmiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwasmiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-300: evdotpwasmiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwasmiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwasmiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-301: evdotpwassi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwassi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwassi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-301: evdotpwassia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwassia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwassia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-302: evdotpwassiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwassiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwassiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-304: evdotpwassiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwassiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwassiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-305: evdotpwasumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwasumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwasumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-305: evdotpwasumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwasumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwasumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-306: evdotpwasumiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwasumiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwasumiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-307: evdotpwasumiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwasumiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwasumiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-308: evdotpwasusi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwasusi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwasusi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-308: evdotpwasusia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwasusia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwasusia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-309: evdotpwasusiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwasusiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwasusiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-311: evdotpwasusiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwasusiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwasusiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-312: evdotpwaumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwaumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwaumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-312: evdotpwaumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwaumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwaumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-313: evdotpwaumiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwaumiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwaumiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-314: evdotpwaumiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwaumiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwaumiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-315: evdotpwausi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwausi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwausi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-315: evdotpwausia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwausia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwausia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-316: evdotpwausiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwausiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwausiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-317: evdotpwausiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwausiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwausiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-319: evdotpwcsmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwcsmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwcsmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-319: evdotpwcsmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwcsmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwcsmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-321: evdotpwcsmiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwcsmiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwcsmiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-323: evdotpwcsmiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwcsmiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwcsmiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-325: evdotpwcssf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwcssf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwcssf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-325: evdotpwcssfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwcssfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwcssfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-327: evdotpwcssfaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwcssfaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwcssfaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-329: evdotpwcssfaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwcssfaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwcssfaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-331: evdotpwcssfr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwcssfr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwcssfr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-331: evdotpwcssfra */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwcssfra(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwcssfra(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-333: evdotpwcssfraaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwcssfraaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwcssfraaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-335: evdotpwcssfraaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwcssfraaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwcssfraaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-337: evdotpwcssi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwcssi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwcssi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-337: evdotpwcssia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwcssia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwcssia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-339: evdotpwcssiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwcssiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwcssiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-341: evdotpwcssiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwcssiaaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwcssiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-343: evdotpwgasmf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwgasmf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwgasmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-343: evdotpwgasmfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwgasmfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwgasmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-345: evdotpwgasmfaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwgasmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwgasmfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-347: evdotpwgasmfaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwgasmfaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwgasmfaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-349: evdotpwgasmfr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwgasmfr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwgasmfr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-349: evdotpwgasmfra */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwgasmfra(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwgasmfra(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-351: evdotpwgasmfraa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwgasmfraa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwgasmfraa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-353: evdotpwgasmfraa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwgasmfraa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwgasmfraa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-355: evdotpwgssmf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwgssmf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwgssmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-355: evdotpwgssmfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwgssmfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwgssmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-357: evdotpwgssmfaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwgssmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwgssmfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-359: evdotpwgssmfaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwgssmfaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwgssmfaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-361: evdotpwgssmfr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwgssmfr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwgssmfr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-361: evdotpwgssmfra */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwgssmfra(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwgssmfra(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-363: evdotpwgssmfraa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwgssmfraa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwgssmfraa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-365: evdotpwgssmfraa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwgssmfraa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwgssmfraa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-366: evdotpwssmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwssmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwssmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-366: evdotpwssmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwssmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwssmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-367: evdotpwssmiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwssmiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwssmiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-368: evdotpwssmiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwssmiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwssmiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-369: evdotpwssmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwsssi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwssmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-369: evdotpwssmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwsssia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwssmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-370: evdotpwsssiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwsssiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwsssiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-372: evdotpwsssiaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwsssiaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwsssiaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-374: evdotpwxgasmf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwxgasmf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwxgasmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-374: evdotpwxgasmfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwxgasmfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwxgasmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-376: evdotpwxgasmfaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwxgasmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwxgasmfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-378: evdotpwxgasmfaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwxgasmfaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwxgasmfaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-380: evdotpwxgasmfr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwxgasmfr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwxgasmfr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-380: evdotpwxgasmfra */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwxgasmfra(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwxgasmfra(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-382: evdotpwxgasmfraa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwxgasmfraa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwxgasmfraa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-384: evdotpwxgasmfraa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwxgasmfraa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwxgasmfraa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-386: evdotpwxgssmf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwxgssmf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwxgssmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-386: evdotpwxgssmfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwxgssmfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwxgssmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-388: evdotpwxgssmfaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwxgssmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwxgssmfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-390: evdotpwxgssmfaa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwxgssmfaa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwxgssmfaa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-392: evdotpwxgssmfr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwxgssmfr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwxgssmfr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-392: evdotpwxgssmfra */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwxgssmfra(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwxgssmfra(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-394: evdotpwxgssmfraa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_dotpwxgssmfraa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdotpwxgssmfraa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-396: evdotpwxgssmfraa3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_dotpwxgssmfraa3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evdotpwxgssmfraa3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-397: eveqv */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_eqv(__ev64_opaque__ __a,
                                                       __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_eveqv(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-398: evextsb */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_extsb(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evextsb(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-399: evextsbh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_extsbh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evextsbh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-400: evextsh */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_extsh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evextsh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-401: evextsw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_extsw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evextsw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-402: evextzb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_extzb(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evextzb(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-403: evinsb */
#define __ev_insb(__a, __b, __c, __d)                                          \
  (__spe_from_v2s32(__builtin_spe_evinsb(__spe_as_v2s32(__a),                  \
                                         __spe_as_v2s32(__b), (__c), (__d))))

/* SPE2PIM p. 3-404: evinsh */
#define __ev_insh(__a, __b, __c, __d)                                          \
  (__spe_from_v2s32(__builtin_spe_evinsh(__spe_as_v2s32(__a),                  \
                                         __spe_as_v2s32(__b), (__c), (__d))))

/* SPE2PIM p. 3-405: evilveh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_ilveh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evilveh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-406: evilveoh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_ilveoh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evilveoh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-407: evilvhih */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_ilvhih(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evilvhih(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-408: evilvhiloh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_ilvhiloh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evilvhiloh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-409: evilvloh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_ilvloh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evilvloh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-410: evilvlohih */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_ilvlohih(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evilvlohih(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-411: evilvoeh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_ilvoeh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evilvoeh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-412: evilvoh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_ilvoh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evilvoh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-413: evlbbsplatb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lbbsplatb(const uint8_t *__a, uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlbbsplatb((const char *)__a + __b));
}

/* SPE2PIM p. 3-413: evlbbsplatbu */
#define __ev_lbbsplatbu(__a, __b)                                              \
  (__spe_from_v2s32(__builtin_spe_evlbbsplatbu(&(__a), (__b))))

/* SPE2PIM p. 3-414: evlbbsplatbx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lbbsplatbx(const uint8_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlbbsplatb((const char *)__a + __b));
}

/* SPE2PIM p. 3-414: evlbbsplatbmx */
#define __ev_lbbsplatbmx(__a, __b)                                             \
  (__SPE_LOAD_MX(__builtin_spe_evlbbsplatbmx, __a, __b))

/* SPE2PIM p. 3-415: evldb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_ldb(const __ev64_opaque__ *__a, uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldb((const char *)__a + __b * 8));
}

/* SPE2PIM p. 3-415: evldbu */
#define __ev_ldbu(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evldbu(&(__a), (__b))))

/* SPE2PIM p. 3-416: evldbx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_ldbx(const __ev64_opaque__ *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldb((const char *)__a + __b));
}

/* SPE2PIM p. 3-416: evldbmx */
#define __ev_ldbmx(__a, __b) (__SPE_LOAD_MX(__builtin_spe_evldbmx, __a, __b))

/* SPE2PIM p. 3-417: evldd */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_ldd(const __ev64_opaque__ *__a, uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldd((const char *)__a + __b * 8));
}

/* SPE2PIM p. 3-417: evlddu */
#define __ev_lddu(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evlddu(&(__a), (__b))))

/* SPE2PIM p. 3-418: evlddx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lddx(const __ev64_opaque__ *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldd((const char *)__a + __b));
}

/* SPE2PIM p. 3-418: evlddmx */
#define __ev_lddmx(__a, __b) (__SPE_LOAD_MX(__builtin_spe_evlddmx, __a, __b))

/* SPE2PIM p. 3-419: evldh */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_ldh(const __ev64_opaque__ *__a, uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldh((const char *)__a + __b * 8));
}

/* SPE2PIM p. 3-419: evldhu */
#define __ev_ldhu(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evldhu(&(__a), (__b))))

/* SPE2PIM p. 3-420: evldhx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_ldhx(const __ev64_opaque__ *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldh((const char *)__a + __b));
}

/* SPE2PIM p. 3-420: evldhmx */
#define __ev_ldhmx(__a, __b) (__SPE_LOAD_MX(__builtin_spe_evldhmx, __a, __b))

/* SPE2PIM p. 3-421: evldw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_ldw(const __ev64_opaque__ *__a, uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldw((const char *)__a + __b * 8));
}

/* SPE2PIM p. 3-421: evldwu */
#define __ev_ldwu(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evldwu(&(__a), (__b))))

/* SPE2PIM p. 3-422: evldwx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_ldwx(const __ev64_opaque__ *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldw((const char *)__a + __b));
}

/* SPE2PIM p. 3-422: evldwmx */
#define __ev_ldwmx(__a, __b) (__SPE_LOAD_MX(__builtin_spe_evldwmx, __a, __b))

/* SPE2PIM p. 3-423: evlhhesplat */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lhhesplat(const uint16_t *__a, uint32_t __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlhhesplat((const char *)__a + __b * 2));
}

/* SPE2PIM p. 3-423: evlhhesplatu */
#define __ev_lhhesplatu(__a, __b)                                              \
  (__spe_from_v2s32(__builtin_spe_evlhhesplatu(&(__a), (__b))))

/* SPE2PIM p. 3-424: evlhhesplatx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lhhesplatx(const uint16_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlhhesplat((const char *)__a + __b));
}

/* SPE2PIM p. 3-424: evlhhesplatmx */
#define __ev_lhhesplatmx(__a, __b)                                             \
  (__SPE_LOAD_MX(__builtin_spe_evlhhesplatmx, __a, __b))

/* SPE2PIM p. 3-425: evlhhossplat */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lhhossplat(const uint16_t *__a, uint32_t __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlhhossplat((const char *)__a + __b * 2));
}

/* SPE2PIM p. 3-425: evlhhossplatu */
#define __ev_lhhossplatu(__a, __b)                                             \
  (__spe_from_v2s32(__builtin_spe_evlhhossplatu(&(__a), (__b))))

/* SPE2PIM p. 3-426: evlhhossplatx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lhhossplatx(const uint16_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlhhossplat((const char *)__a + __b));
}

/* SPE2PIM p. 3-426: evlhhossplatmx */
#define __ev_lhhossplatmx(__a, __b)                                            \
  (__SPE_LOAD_MX(__builtin_spe_evlhhossplatmx, __a, __b))

/* SPE2PIM p. 3-427: evlhhousplat */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lhhousplat(const uint16_t *__a, uint32_t __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlhhousplat((const char *)__a + __b * 2));
}

/* SPE2PIM p. 3-427: evlhhousplatu */
#define __ev_lhhousplatu(__a, __b)                                             \
  (__spe_from_v2s32(__builtin_spe_evlhhousplatu(&(__a), (__b))))

/* SPE2PIM p. 3-428: evlhhousplatx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lhhousplatx(const uint16_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlhhousplat((const char *)__a + __b));
}

/* SPE2PIM p. 3-428: evlhhousplatmx */
#define __ev_lhhousplatmx(__a, __b)                                            \
  (__SPE_LOAD_MX(__builtin_spe_evlhhousplatmx, __a, __b))

/* SPE2PIM p. 3-429: evlhhsplath */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lhhsplath(const uint16_t *__a, uint32_t __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlhhsplath((const char *)__a + __b * 2));
}

/* SPE2PIM p. 3-429: evlhhsplathu */
#define __ev_lhhsplathu(__a, __b)                                              \
  (__spe_from_v2s32(__builtin_spe_evlhhsplathu(&(__a), (__b))))

/* SPE2PIM p. 3-430: evlhhsplathx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lhhsplathx(const uint16_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlhhsplath((const char *)__a + __b));
}

/* SPE2PIM p. 3-430: evlhhsplathmx */
#define __ev_lhhsplathmx(__a, __b)                                             \
  (__SPE_LOAD_MX(__builtin_spe_evlhhsplathmx, __a, __b))

/* SPE2PIM p. 3-431: evcmpeq */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_lower_eq(__ev64_opaque__ __a,
                                                       __ev64_opaque__ __b) {
  return __builtin_spe_evcmpeq(3, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-432: evcmpgts */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_lower_gts(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evcmpgts(3, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-433: evcmpgtu */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_lower_gtu(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evcmpgtu(3, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-434: evcmplts */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_lower_lts(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evcmplts(3, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-435: evcmpltu */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_lower_ltu(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evcmpltu(3, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-436: evlvsl */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lvsl(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlvsl(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-437: evlvsr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lvsr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlvsr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-438: evlwbe */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lwbe(const uint32_t *__a, uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwbe((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-438: evlwbeu */
#define __ev_lwbeu(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evlwbeu(&(__a), (__b))))

/* SPE2PIM p. 3-440: evlwbex */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lwbex(const uint32_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwbe((const char *)__a + __b));
}

/* SPE2PIM p. 3-440: evlwbemx */
#define __ev_lwbemx(__a, __b) (__SPE_LOAD_MX(__builtin_spe_evlwbemx, __a, __b))

/* SPE2PIM p. 3-441: evlwbos */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lwbos(const uint32_t *__a, uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwbos((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-441: evlwbosu */
#define __ev_lwbosu(__a, __b)                                                  \
  (__spe_from_v2s32(__builtin_spe_evlwbosu(&(__a), (__b))))

/* SPE2PIM p. 3-442: evlwbosx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lwbosx(const uint32_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwbos((const char *)__a + __b));
}

/* SPE2PIM p. 3-442: evlwbosmx */
#define __ev_lwbosmx(__a, __b)                                                 \
  (__SPE_LOAD_MX(__builtin_spe_evlwbosmx, __a, __b))

/* SPE2PIM p. 3-443: evlwbou */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lwbou(const uint32_t *__a, uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwbou((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-443: evlwbouu */
#define __ev_lwbouu(__a, __b)                                                  \
  (__spe_from_v2s32(__builtin_spe_evlwbouu(&(__a), (__b))))

/* SPE2PIM p. 3-444: evlwboux */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lwboux(const uint32_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwbou((const char *)__a + __b));
}

/* SPE2PIM p. 3-444: evlwboumx */
#define __ev_lwboumx(__a, __b)                                                 \
  (__SPE_LOAD_MX(__builtin_spe_evlwboumx, __a, __b))

/* SPE2PIM p. 3-445: evlwbsplatw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lwbsplatw(const uint32_t *__a, uint32_t __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlwbsplatw((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-445: evlwbsplatwu */
#define __ev_lwbsplatwu(__a, __b)                                              \
  (__spe_from_v2s32(__builtin_spe_evlwbsplatwu(&(__a), (__b))))

/* SPE2PIM p. 3-446: evlwbsplatwx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lwbsplatwx(const uint32_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwbsplatw((const char *)__a + __b));
}

/* SPE2PIM p. 3-446: evlwbsplatwmx */
#define __ev_lwbsplatwmx(__a, __b)                                             \
  (__SPE_LOAD_MX(__builtin_spe_evlwbsplatwmx, __a, __b))

/* SPE2PIM p. 3-447: evlwhe */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhe(const uint32_t *__a,
                                                        uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhe((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-447: evlwheu */
#define __ev_lwheu(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evlwheu(&(__a), (__b))))

/* SPE2PIM p. 3-448: evlwhex */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhex(const uint32_t *__a,
                                                         int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhe((const char *)__a + __b));
}

/* SPE2PIM p. 3-448: evlwhemx */
#define __ev_lwhemx(__a, __b) (__SPE_LOAD_MX(__builtin_spe_evlwhemx, __a, __b))

/* SPE2PIM p. 3-449: evlwhos */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhos(const uint32_t *__a,
                                                         uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhos((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-449: evlwhosu */
#define __ev_lwhosu(__a, __b)                                                  \
  (__spe_from_v2s32(__builtin_spe_evlwhosu(&(__a), (__b))))

/* SPE2PIM p. 3-450: evlwhosx */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhosx(const uint32_t *__a,
                                                          int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhos((const char *)__a + __b));
}

/* SPE2PIM p. 3-450: evlwhosmx */
#define __ev_lwhosmx(__a, __b)                                                 \
  (__SPE_LOAD_MX(__builtin_spe_evlwhosmx, __a, __b))

/* SPE2PIM p. 3-451: evlwhou */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhou(const uint32_t *__a,
                                                         uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhou((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-451: evlwhouu */
#define __ev_lwhouu(__a, __b)                                                  \
  (__spe_from_v2s32(__builtin_spe_evlwhouu(&(__a), (__b))))

/* SPE2PIM p. 3-452: evlwhoux */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhoux(const uint32_t *__a,
                                                          int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhou((const char *)__a + __b));
}

/* SPE2PIM p. 3-452: evlwhoumx */
#define __ev_lwhoumx(__a, __b)                                                 \
  (__SPE_LOAD_MX(__builtin_spe_evlwhoumx, __a, __b))

/* SPE2PIM p. 3-453: evlwhsplat */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhsplat(const uint32_t *__a,
                                                            uint32_t __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlwhsplat((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-453: evlwhsplatu */
#define __ev_lwhsplatu(__a, __b)                                               \
  (__spe_from_v2s32(__builtin_spe_evlwhsplatu(&(__a), (__b))))

/* SPE2PIM p. 3-454: evlwhsplatw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lwhsplatw(const uint32_t *__a, uint32_t __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlwhsplatw((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-454: evlwhsplatwu */
#define __ev_lwhsplatwu(__a, __b)                                              \
  (__spe_from_v2s32(__builtin_spe_evlwhsplatwu(&(__a), (__b))))

/* SPE2PIM p. 3-455: evlwhsplatwx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_lwhsplatwx(const uint32_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhsplatw((const char *)__a + __b));
}

/* SPE2PIM p. 3-455: evlwhsplatwmx */
#define __ev_lwhsplatwmx(__a, __b)                                             \
  (__SPE_LOAD_MX(__builtin_spe_evlwhsplatwmx, __a, __b))

/* SPE2PIM p. 3-456: evlwhsplatx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lwhsplatx(const uint32_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhsplat((const char *)__a + __b));
}

/* SPE2PIM p. 3-456: evlwhsplatmx */
#define __ev_lwhsplatmx(__a, __b)                                              \
  (__SPE_LOAD_MX(__builtin_spe_evlwhsplatmx, __a, __b))

/* SPE2PIM p. 3-457: evlwwsplat */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwwsplat(const uint32_t *__a,
                                                            uint32_t __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlwwsplat((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-457: evlwwsplatu */
#define __ev_lwwsplatu(__a, __b)                                               \
  (__spe_from_v2s32(__builtin_spe_evlwwsplatu(&(__a), (__b))))

/* SPE2PIM p. 3-458: evlwwsplatx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lwwsplatx(const uint32_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwwsplat((const char *)__a + __b));
}

/* SPE2PIM p. 3-458: evlwwsplatmx */
#define __ev_lwwsplatmx(__a, __b)                                              \
  (__SPE_LOAD_MX(__builtin_spe_evlwwsplatmx, __a, __b))

/* SPE2PIM p. 3-459: evmar */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_mar(void) {
  return __spe_from_v2s32(__builtin_spe_evmar());
}

/* SPE2PIM p. 3-460: evmaxbpsh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxbpsh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evmaxbpsh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-461: evmaxbpuh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxbpuh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evmaxbpuh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-462: evmaxbs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxbs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmaxbs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-463: evmaxbu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxbu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmaxbu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-464: evmaxds */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxds(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmaxds(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-465: evmaxdu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxdu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmaxdu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-466: evmaxhpsw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxhpsw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evmaxhpsw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-467: evmaxhpuw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxhpuw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evmaxhpuw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-468: evmaxhs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxhs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmaxhs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-469: evmaxhu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxhu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmaxhu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-470: evmaxmagws */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxmagws(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmaxmagws(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-471: evmaxwpsd */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxwpsd(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evmaxwpsd(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-472: evmaxwpud */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxwpud(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evmaxwpud(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-473: evmaxws */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxws(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmaxws(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-474: evmaxwu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_maxwu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmaxwu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-475: evmbesmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbesmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbesmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-475: evmbesmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbesmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbesmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-476: evmbesmiaah */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbesmiaah(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbesmiaah(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-477: evmbesmianh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbesmianh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbesmianh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-479: evmbessiaah */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbessiaah(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbessiaah(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-481: evmbessianh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbessianh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbessianh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-482: evmbesumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbesumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbesumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-482: evmbesumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbesumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbesumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-483: evmbesumiaah */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbesumiaah(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbesumiaah(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-484: evmbesumianh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbesumianh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbesumianh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-486: evmbesusiaah */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbesusiaah(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbesusiaah(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-488: evmbesusianh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbesusianh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbesusianh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-489: evmbeumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbeumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbeumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-489: evmbeumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbeumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbeumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-490: evmbeumiaah */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbeumiaah(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbeumiaah(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-491: evmbeumianh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbeumianh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbeumianh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-493: evmbeusiaah */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbeusiaah(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbeusiaah(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-495: evmbeusianh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbeusianh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbeusianh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-496: evmbosmi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbosmi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbosmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-496: evmbosmia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbosmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbosmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-497: evmbosmiaah */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbosmiaah(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbosmiaah(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-498: evmbosmianh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbosmianh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbosmianh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-500: evmbossiaah */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbossiaah(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbossiaah(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-502: evmbossianh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbossianh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbossianh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-503: evmbosumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbosumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbosumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-503: evmbosumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbosumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbosumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-504: evmbosumiaah */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbosumiaah(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbosumiaah(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-505: evmbosumianh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbosumianh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbosumianh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-507: evmbosusiaah */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbosusiaah(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbosusiaah(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-509: evmbosusianh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbosusianh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbosusianh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-510: evmboumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mboumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmboumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-510: evmboumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mboumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmboumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-511: evmboumiaah */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mboumiaah(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmboumiaah(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-512: evmboumianh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mboumianh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmboumianh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-514: evmbousiaah */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbousiaah(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbousiaah(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-516: evmbousianh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mbousianh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmbousianh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-517: evmergehi */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mergehi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmergehi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-518: evmergehilo */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mergehilo(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmergehilo(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-519: evmergelo */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mergelo(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmergelo(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-520: evmergelohi */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mergelohi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmergelohi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-521: evmhegsmfaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhegsmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhegsmfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-522: evmhegsmfan */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhegsmfan(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhegsmfan(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-523: evmhegsmiaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhegsmiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhegsmiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-524: evmhegsmian */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhegsmian(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhegsmian(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-525: evmhegumiaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhegumiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhegumiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-526: evmhegumian */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhegumian(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhegumian(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-527: evmhesmf */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mhesmf(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-527: evmhesmfa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhesmfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-528: evmhesmfaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhesmfaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesmfaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-529: evmhesmfanw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhesmfanw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesmfanw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-530: evmhesmi */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mhesmi(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-530: evmhesmia */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhesmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-531: evmhesmiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhesmiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesmiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-532: evmhesmianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhesmianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesmianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-534: evmhessf */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mhessf(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhessf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-534: evmhessfa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhessfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhessfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-536: evmhessfaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhessfaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhessfaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-538: evmhessfanw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhessfanw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhessfanw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-539: evmhessiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhessiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhessiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-540: evmhessianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhessianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhessianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-541: evmhesumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhesumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-541: evmhesumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhesumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-542: evmhesumiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhesumiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesumiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-543: evmhesumianw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhesumianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesumianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-544: evmhesusiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhesusiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesusiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-545: evmhesusianw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhesusianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhesusianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-546: evmheumi */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mheumi(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmheumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-546: evmheumia */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mheumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmheumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-547: evmheumiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mheumiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmheumiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-548: evmheumianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mheumianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmheumianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-549: evmheusiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mheusiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmheusiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-550: evmheusianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mheusianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmheusianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-551: evmhogsmfaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhogsmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhogsmfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-552: evmhogsmfan */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhogsmfan(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhogsmfan(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-553: evmhogsmiaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhogsmiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhogsmiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-554: evmhogsmian */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhogsmian(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhogsmian(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-555: evmhogumiaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhogumiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhogumiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-556: evmhogumian */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhogumian(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhogumian(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-557: evmhosmf */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mhosmf(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-557: evmhosmfa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhosmfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-558: evmhosmfaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhosmfaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosmfaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-559: evmhosmfanw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhosmfanw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosmfanw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-560: evmhosmi */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mhosmi(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-560: evmhosmia */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhosmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-561: evmhosmiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhosmiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosmiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-562: evmhosmianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhosmianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosmianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-564: evmhossf */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mhossf(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhossf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-564: evmhossfa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhossfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhossfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-565: evmhossfaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhossfaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhossfaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-566: evmhossfanw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhossfanw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhossfanw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-567: evmhossiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhossiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhossiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-568: evmhossianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhossianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhossianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-569: evmhosumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhosumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-569: evmhosumia */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhosumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-570: evmhosumiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhosumiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosumiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-571: evmhosumianw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhosumianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosumianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-572: evmhosusiaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhosusiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosusiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-573: evmhosusianw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhosusianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhosusianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-574: evmhoumi */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mhoumi(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhoumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-574: evmhoumia */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhoumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhoumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-575: evmhoumiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhoumiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhoumiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-576: evmhoumianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhoumianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhoumianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-577: evmhousiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhousiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhousiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-578: evmhousianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mhousianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhousianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-579: evmhssf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhssf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhssf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-580: evmhssfr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhssfr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhssfr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-581: evmhssi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhssi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhssi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-582: evmhsusi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhsusi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhsusi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-583: evmhumi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhumi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-584: evmhusi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mhusi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmhusi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-585: evminbpsh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_minbpsh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evminbpsh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-586: evminbpuh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_minbpuh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evminbpuh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-587: evminbs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_minbs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evminbs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-588: evminbu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_minbu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evminbu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-589: evminds */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_minds(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evminds(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-590: evmindu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mindu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmindu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-591: evminhpsw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_minhpsw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evminhpsw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-592: evminhpuw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_minhpuw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evminhpuw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-593: evminhs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_minhs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evminhs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-594: evminhu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_minhu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evminhu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-595: evminwpsd */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_minwpsd(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evminwpsd(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-596: evminwpud */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_minwpud(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evminwpud(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-597: evminws */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_minws(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evminws(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-598: evminwu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_minwu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evminwu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-599: evmra */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mra(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evmra(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-600: evmwehgsmf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwehgsmf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwehgsmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-600: evmwehgsmfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwehgsmfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwehgsmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-602: evmwehgsmfaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwehgsmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwehgsmfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-604: evmwehgsmfan */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwehgsmfan(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwehgsmfan(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-606: evmwehgsmfr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwehgsmfr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwehgsmfr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-606: evmwehgsmfra */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwehgsmfra(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwehgsmfra(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-608: evmwehgsmfraa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwehgsmfraa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwehgsmfraa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-610: evmwehgsmfran */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwehgsmfran(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwehgsmfran(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-611: evmwhsmf */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mwhsmf(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwhsmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-611: evmwhsmfa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhsmfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwhsmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-612: evmwhsmi */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mwhsmi(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwhsmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-612: evmwhsmia */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhsmia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwhsmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-613: evmwhssf */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mwhssf(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwhssf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-613: evmwhssfa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhssfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwhssfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-615: evmwhssfaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwhssfaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwhssfaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-617: evmwhssfaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwhssfaaw3(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evmwhssfaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-619: evmwhssfanw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwhssfanw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwhssfanw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-621: evmwhssfanw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwhssfanw3(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evmwhssfanw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-622: evmwhssfr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwhssfr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwhssfr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-622: evmwhssfra */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwhssfra(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwhssfra(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-624: evmwhssfraaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwhssfraaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwhssfraaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-626: evmwhssfraaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_mwhssfraaw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evmwhssfraaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-628: evmwhssfranw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwhssfranw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwhssfranw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-630: evmwhssfranw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS __ev_mwhssfranw3(
    __ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evmwhssfranw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-631: evmwhumi */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mwhumi(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwhumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-632: evmwlsmiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlsmiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlsmiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-633: evmwlsmiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwlsmiaaw3(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evmwlsmiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-634: evmwlsmianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlsmianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlsmianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-635: evmwlsmianw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwlsmianw3(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evmwlsmianw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-636: evmwlssiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlssiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlssiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-637: evmwlssiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwlssiaaw3(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evmwlssiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-638: evmwlssianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlssianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlssianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-639: evmwlssianw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwlssianw3(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evmwlssianw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-640: evmwlumi */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mwlumi(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-640: evmwlumia */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlumia(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-641: evmwlumiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlumiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlumiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-642: evmwlumiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwlumiaaw3(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evmwlumiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-643: evmwlumianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlumianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlumianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-644: evmwlumianw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwlumianw3(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evmwlumianw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-645: evmwlusiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlusiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlusiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-646: evmwlusiaaw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwlusiaaw3(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evmwlusiaaw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-647: evmwlusianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlusianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlusianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-649: evmwlusianw3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwlusianw3(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evmwlusianw3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-650: evmwohgsmf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwohgsmf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwohgsmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-650: evmwohgsmfa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwohgsmfa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwohgsmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-652: evmwohgsmfaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwohgsmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwohgsmfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-654: evmwohgsmfan */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwohgsmfan(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwohgsmfan(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-656: evmwohgsmfr */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwohgsmfr(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwohgsmfr(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-656: evmwohgsmfra */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwohgsmfra(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwohgsmfra(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-658: evmwohgsmfraa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwohgsmfraa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwohgsmfraa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-660: evmwohgsmfran */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwohgsmfran(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwohgsmfran(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-661: evmwsmf */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mwsmf(__ev64_opaque__ __a,
                                                         __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwsmf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-661: evmwsmfa */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mwsmfa(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwsmfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-662: evmwsmfaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwsmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwsmfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-663: evmwsmfan */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwsmfan(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwsmfan(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-664: evmwsmi */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mwsmi(__ev64_opaque__ __a,
                                                         __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwsmi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-664: evmwsmia */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mwsmia(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwsmia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-665: evmwsmiaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwsmiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwsmiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-666: evmwsmian */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwsmian(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwsmian(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-667: evmwssf */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mwssf(__ev64_opaque__ __a,
                                                         __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwssf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-667: evmwssfa */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mwssfa(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwssfa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-668: evmwssfaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwssfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwssfaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-669: evmwssfan */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwssfan(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwssfan(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-670: evmwssiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwssiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwssiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-671: evmwssian */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwssian(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwssian(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-672: evmwssiw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwssiw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwssiw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-673: evmwumi */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mwumi(__ev64_opaque__ __a,
                                                         __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwumi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-673: evmwumia */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mwumia(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwumia(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-674: evmwumiaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwumiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwumiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-675: evmwumian */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwumian(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwumian(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-676: evmwusiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwusiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwusiaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-677: evmwusian */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwusian(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwusian(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-678: evmwusiw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_mwusiw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwusiw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-679: evnand */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_nand(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evnand(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-680: evneg */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_neg(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evneg(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-681: evnegb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_negb(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evnegb(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-682: evnegbo */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_negbo(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evnegbo(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-684: evnegbos */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_negbos(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evnegbos(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-685: evnegbs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_negbs(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evnegbs(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-686: evnegd */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_negd(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evnegd(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-687: evnegds */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_negds(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evnegds(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-688: evnegh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_negh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evnegh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-689: evnegho */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_negho(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evnegho(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-690: evneghos */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_neghos(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evneghos(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-691: evneghs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_neghs(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evneghs(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-692: evnegs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_negs(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evnegs(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-693: evnegwo */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_negwo(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evnegwo(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-694: evnegwos */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_negwos(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evnegwos(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-695: evnor */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_nor(__ev64_opaque__ __a,
                                                       __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evnor(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-696: evor */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_or(__ev64_opaque__ __a,
                                                      __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evor(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-697: evorc */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_orc(__ev64_opaque__ __a,
                                                       __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evorc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-698: evperm */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_perm(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evperm(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-699: evperm2 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_perm2(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evperm2(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-700: evperm3 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_perm3(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evperm3(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-702: evpksdshefrs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pksdshefrs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpksdshefrs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-703: evpksdswfrs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pksdswfrs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpksdswfrs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-704: evpksdsws */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pksdsws(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpksdsws(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-705: evpkshsbs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pkshsbs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpkshsbs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-706: evpkshubs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pkshubs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpkshubs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-707: evpkswgswfrs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pkswgshefrs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpkswgswfrs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-709: evpkswgswfrs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pkswgswfrs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpkswgswfrs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-711: evpkswshfrs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pkswshfrs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpkswshfrs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-713: evpkswshilvfrs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pkswshilvfrs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpkswshilvfrs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-714: evpkswshilvs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pkswshilvs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpkswshilvs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-715: evpkswshs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pkswshs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpkswshs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-716: evpkswuhs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pkswuhs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpkswuhs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-717: evpkuduws */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pkuduws(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpkuduws(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-718: evpkuhubs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pkuhubs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpkuhubs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-719: evpkuwuhs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_pkuwuhs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evpkuwuhs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-720: evpopcntb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_popcntb(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evpopcntb(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-721: evrlb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rlb(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evrlb(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-722: evrlbi */
#define __ev_rlbi(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evrlbi(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-723: evrlh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rlh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evrlh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-724: evrlhi */
#define __ev_rlhi(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evrlhi(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-725: evrlw */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_rlw(__ev64_opaque__ __a,
                                                       __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evrlw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-726: evrlwi */
#define __ev_rlwi(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evrlwi(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-727: evrnddnw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rnddnw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrnddnw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-728: evrnddnwss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rnddnwss(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrnddnwss(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-729: evrnddnwus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rnddnwus(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrnddnwus(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-730: evrnddw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rnddw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrnddw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-731: evrnddwss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rnddwss(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrnddwss(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-732: evrnddwus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rnddwus(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrnddwus(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-733: evrndhb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rndhb(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndhb(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-735: evrndhbss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rndhbss(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndhbss(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-737: evrndhbus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rndhbus(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndhbus(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-738: evrndhnb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rndhnb(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndhnb(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-740: evrndhnbss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rndhnbss(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndhnbss(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-742: evrndhnbus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rndhnbus(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndhnbus(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-743: evrndw */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_rndw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-743: evrndwh, the same instruction as evrndw */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_rndwh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-744: evrndwhss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rndwhss(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndwhss(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-745: evrndwhus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rndwhus(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndwhus(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-746: evrndwnh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rndwnh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndwnh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-747: evrndwnhss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rndwnhss(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndwnhss(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-748: evrndwnhus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_rndwnhus(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndwnhus(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-750: evsad2sh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sad2sh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsad2sh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-750: evsad2sha */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sad2sha(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsad2sha(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-751: evsad2shaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sad2shaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsad2shaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-752: evsad2uh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sad2uh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsad2uh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-752: evsad2uha */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sad2uha(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsad2uha(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-754: evsad2uhaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sad2uhaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsad2uhaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-755: evsad4sb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sad4sb(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsad4sb(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-755: evsad4sba */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sad4sba(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsad4sba(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-756: evsad4sbaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sad4sbaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsad4sbaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-757: evsad4ub */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sad4ub(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsad4ub(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-757: evsad4uba */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sad4uba(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsad4uba(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-758: evsad4ubaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sad4ubaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsad4ubaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-759: evsadsw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sadsw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsadsw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-759: evsadswa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sadswa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsadswa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-760: evsadswaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sadswaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsadswaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-761: evsaduw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_saduw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsaduw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-761: evsaduwa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_saduwa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsaduwa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-762: evsaduwaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_saduwaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsaduwaa(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-763: evsatsbub */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satsbub(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatsbub(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-764: evsatsdsw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satsdsw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatsdsw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-765: evsatsduw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satsduw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatsduw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-766: evsatshsb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satshsb(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatshsb(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-767: evsatshub */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satshub(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatshub(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-768: evsatshuh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satshuh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatshuh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-769: evsatswgsdf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satswgsdf(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatswgsdf(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-770: evsatswsh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satswsh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatswsh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-771: evsatswuh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satswuh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatswuh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-772: evsatswuw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satswuw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatswuw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-773: evsatuduw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satuduw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatuduw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-774: evsatubsb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satubsb(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatubsb(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-775: evsatuhsh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satuhsh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatuhsh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-776: evsatuhub */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satuhub(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatuhub(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-777: evsatuwsw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satuwsw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatuwsw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-778: evsatuwuh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_satuwuh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsatuwuh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-779: evcmpeq, evsel */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_select_eq(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c,
               __ev64_opaque__ __d) {
  return __spe_from_v2s32(
      __builtin_spe_evsel_eq(__spe_as_v2s32(__a), __spe_as_v2s32(__b),
                             __spe_as_v2s32(__c), __spe_as_v2s32(__d)));
}

/* SPE2PIM p. 3-780: evcmpgts, evsel */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_select_gts(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c,
                __ev64_opaque__ __d) {
  return __spe_from_v2s32(
      __builtin_spe_evsel_gts(__spe_as_v2s32(__a), __spe_as_v2s32(__b),
                              __spe_as_v2s32(__c), __spe_as_v2s32(__d)));
}

/* SPE2PIM p. 3-781: evcmpgtu, evsel */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_select_gtu(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c,
                __ev64_opaque__ __d) {
  return __spe_from_v2s32(
      __builtin_spe_evsel_gtu(__spe_as_v2s32(__a), __spe_as_v2s32(__b),
                              __spe_as_v2s32(__c), __spe_as_v2s32(__d)));
}

/* SPE2PIM p. 3-782: evcmplts, evsel */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_select_lts(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c,
                __ev64_opaque__ __d) {
  return __spe_from_v2s32(
      __builtin_spe_evsel_lts(__spe_as_v2s32(__a), __spe_as_v2s32(__b),
                              __spe_as_v2s32(__c), __spe_as_v2s32(__d)));
}

/* SPE2PIM p. 3-783: evcmpltu, evsel */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_select_ltu(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c,
                __ev64_opaque__ __d) {
  return __spe_from_v2s32(
      __builtin_spe_evsel_ltu(__spe_as_v2s32(__a), __spe_as_v2s32(__b),
                              __spe_as_v2s32(__c), __spe_as_v2s32(__d)));
}

/* SPE2PIM p. 3-784: evselbit */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_selbit(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evselbit(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-785: evselbitm0 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_selbitm0(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evselbitm0(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-786: evselbitm1 */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_selbitm1(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c) {
  return __spe_from_v2s32(__builtin_spe_evselbitm1(
      __spe_as_v2s32(__a), __spe_as_v2s32(__b), __spe_as_v2s32(__c)));
}

/* SPE2PIM p. 3-787: evseteqb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_seteqb(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evseteqb(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-787: evseteqb. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_seteqb_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evseteqb_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-788: evseteqh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_seteqh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evseteqh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-788: evseteqh. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_seteqh_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evseteqh_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-789: evseteqw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_seteqw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evseteqw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-789: evseteqw. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_seteqw_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evseteqw_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-790: evsetgtbs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setgtbs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetgtbs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-790: evsetgtbs. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setgtbs_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetgtbs_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-791: evsetgtbu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setgtbu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetgtbu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-791: evsetgtbu. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setgtbu_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetgtbu_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-792: evsetgths */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setgths(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetgths(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-792: evsetgths. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setgths_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetgths_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-793: evsetgthu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setgthu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetgthu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-793: evsetgthu. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setgthu_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetgthu_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-794: evsetgtws */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setgtws(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetgtws(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-794: evsetgtws. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setgtws_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetgtws_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-795: evsetgtwu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setgtwu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetgtwu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-795: evsetgtwu. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setgtwu_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetgtwu_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-796: evsetltbs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setltbs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetltbs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-796: evsetltbs. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setltbs_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetltbs_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-797: evsetltbu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setltbu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetltbu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-797: evsetltbu. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setltbu_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetltbu_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-798: evsetlths */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setlths(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetlths(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-798: evsetlths. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setlths_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetlths_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-799: evsetlthu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setlthu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetlthu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-799: evsetlthu. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setlthu_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetlthu_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-800: evsetltws */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setltws(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetltws(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-800: evsetltws. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setltws_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetltws_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-801: evsetltwu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setltwu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetltwu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-801: evsetltwu. */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_setltwu_rc(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsetltwu_rc(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-802: evsl */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sl(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsl(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-803: evsli */
#define __ev_sli(__a, __b)                                                     \
  (__spe_from_v2s32(__builtin_spe_evsli(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-804: evslb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_slb(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evslb(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-805: evslbi */
#define __ev_slbi(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evslbi(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-806: evslh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_slh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evslh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-807: evslhi */
#define __ev_slhi(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evslhi(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-808: evsloi */
#define __ev_sloi(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evsloi(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-809: evslw */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_slw(__ev64_opaque__ __a,
                                                       __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evslw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-810: evslwi */
#define __ev_slwi(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evslwi(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-811: evsplatb */
#define __ev_splatb(__a, __b)                                                  \
  (__spe_from_v2s32(__builtin_spe_evsplatb(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-812: evsplatfi */
#define __ev_splatfi(__a) (__spe_from_v2s32(__builtin_spe_evsplatfi((__a))))

/* SPE2PIM p. 3-812: evsplatfia */
#define __ev_splatfia(__a) (__spe_from_v2s32(__builtin_spe_evsplatfia((__a))))

/* SPE2PIM p. 3-813: evsplatfib */
#define __ev_splatfib(__a) (__spe_from_v2s32(__builtin_spe_evsplatfib((__a))))

/* SPE2PIM p. 3-813: evsplatfiba */
#define __ev_splatfiba(__a) (__spe_from_v2s32(__builtin_spe_evsplatfiba((__a))))

/* SPE2PIM p. 3-814: evsplatfibo */
#define __ev_splatfibo(__a) (__spe_from_v2s32(__builtin_spe_evsplatfibo((__a))))

/* SPE2PIM p. 3-814: evsplatfiboa */
#define __ev_splatfiboa(__a)                                                   \
  (__spe_from_v2s32(__builtin_spe_evsplatfiboa((__a))))

/* SPE2PIM p. 3-815: evsplatfid */
#define __ev_splatfid(__a) (__spe_from_v2s32(__builtin_spe_evsplatfid((__a))))

/* SPE2PIM p. 3-815: evsplatfida */
#define __ev_splatfida(__a) (__spe_from_v2s32(__builtin_spe_evsplatfida((__a))))

/* SPE2PIM p. 3-816: evsplatfih */
#define __ev_splatfih(__a) (__spe_from_v2s32(__builtin_spe_evsplatfih((__a))))

/* SPE2PIM p. 3-816: evsplatfiha */
#define __ev_splatfiha(__a) (__spe_from_v2s32(__builtin_spe_evsplatfiha((__a))))

/* SPE2PIM p. 3-817: evsplatfiho */
#define __ev_splatfiho(__a) (__spe_from_v2s32(__builtin_spe_evsplatfiho((__a))))

/* SPE2PIM p. 3-817: evsplatfihoa */
#define __ev_splatfihoa(__a)                                                   \
  (__spe_from_v2s32(__builtin_spe_evsplatfihoa((__a))))

/* SPE2PIM p. 3-818: evsplatfio */
#define __ev_splatfio(__a) (__spe_from_v2s32(__builtin_spe_evsplatfio((__a))))

/* SPE2PIM p. 3-818: evsplatfioa */
#define __ev_splatfioa(__a) (__spe_from_v2s32(__builtin_spe_evsplatfioa((__a))))

/* SPE2PIM p. 3-819: evsplath */
#define __ev_splath(__a, __b)                                                  \
  (__spe_from_v2s32(__builtin_spe_evsplath(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-820: evsplati */
#define __ev_splati(__a) (__spe_from_v2s32(__builtin_spe_evsplati((__a))))

/* SPE2PIM p. 3-820: evsplatia */
#define __ev_splatia(__a) (__spe_from_v2s32(__builtin_spe_evsplatia((__a))))

/* SPE2PIM p. 3-821: evsplatib */
#define __ev_splatib(__a) (__spe_from_v2s32(__builtin_spe_evsplatib((__a))))

/* SPE2PIM p. 3-821: evsplatiba */
#define __ev_splatiba(__a) (__spe_from_v2s32(__builtin_spe_evsplatiba((__a))))

/* SPE2PIM p. 3-822: evsplatibe */
#define __ev_splatibe(__a) (__spe_from_v2s32(__builtin_spe_evsplatibe((__a))))

/* SPE2PIM p. 3-822: evsplatibea */
#define __ev_splatibea(__a) (__spe_from_v2s32(__builtin_spe_evsplatibea((__a))))

/* SPE2PIM p. 3-823: evsplatid */
#define __ev_splatid(__a) (__spe_from_v2s32(__builtin_spe_evsplatid((__a))))

/* SPE2PIM p. 3-823: evsplatida */
#define __ev_splatida(__a) (__spe_from_v2s32(__builtin_spe_evsplatida((__a))))

/* SPE2PIM p. 3-824: evsplatie */
#define __ev_splatie(__a) (__spe_from_v2s32(__builtin_spe_evsplatie((__a))))

/* SPE2PIM p. 3-824: evsplatiea */
#define __ev_splatiea(__a) (__spe_from_v2s32(__builtin_spe_evsplatiea((__a))))

/* SPE2PIM p. 3-825: evsplatih */
#define __ev_splatih(__a) (__spe_from_v2s32(__builtin_spe_evsplatih((__a))))

/* SPE2PIM p. 3-825: evsplatiha */
#define __ev_splatiha(__a) (__spe_from_v2s32(__builtin_spe_evsplatiha((__a))))

/* SPE2PIM p. 3-826: evsplatihe */
#define __ev_splatihe(__a) (__spe_from_v2s32(__builtin_spe_evsplatihe((__a))))

/* SPE2PIM p. 3-826: evsplatihea */
#define __ev_splatihea(__a) (__spe_from_v2s32(__builtin_spe_evsplatihea((__a))))

/* SPE2PIM p. 3-827: evsrbis */
#define __ev_srbis(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evsrbis(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-828: evsrbiu */
#define __ev_srbiu(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evsrbiu(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-829: evsrbs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_srbs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsrbs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-830: evsrbu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_srbu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsrbu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-831: evsrhis */
#define __ev_srhis(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evsrhis(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-832: evsrhiu */
#define __ev_srhiu(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evsrhiu(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-833: evsrhs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_srhs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsrhs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-834: evsrhu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_srhu(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsrhu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-835: evsris */
#define __ev_sris(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evsris(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-836: evsriu */
#define __ev_sriu(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evsriu(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-837: evsrois */
#define __ev_srois(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evsrois(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-838: evsroiu */
#define __ev_sroiu(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evsroiu(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-839: evsrs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_srs(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsrs(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-840: evsru */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sru(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsru(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-841: evsrwis */
#define __ev_srwis(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evsrwis(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-842: evsrwiu */
#define __ev_srwiu(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evsrwiu(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-843: evsrws */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_srws(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsrws(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-844: evsrwu */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_srwu(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsrwu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-845: evstdb */
static __inline__ void __SPE_SPE2_ATTRS __ev_stdb(__ev64_opaque__ __a,
                                                  __ev64_opaque__ *__b,
                                                  uint32_t __c) {
  __builtin_spe_evstdb(__spe_as_v2s32(__a), (char *)__b + __c * 8);
}

/* SPE2PIM p. 3-845: evstdbu */
#define __ev_stdbu(__a, __b, __c)                                              \
  (__builtin_spe_evstdbu(__spe_as_v2s32(__a), &(__b), (__c)))

/* SPE2PIM p. 3-846: evstdbx */
static __inline__ void __SPE_SPE2_ATTRS __ev_stdbx(__ev64_opaque__ __a,
                                                   __ev64_opaque__ *__b,
                                                   int32_t __c) {
  __builtin_spe_evstdb(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-846: evstdbmx */
#define __ev_stdbmx(__a, __b, __c)                                             \
  (__SPE_STORE_MX(__builtin_spe_evstdbmx, __a, __b, __c))

/* SPE2PIM p. 3-847: evstdd */
static __inline__ void __SPE_ATTRS __ev_stdd(__ev64_opaque__ __a,
                                             __ev64_opaque__ *__b,
                                             uint32_t __c) {
  __builtin_spe_evstdd(__spe_as_v2s32(__a), (char *)__b + __c * 8);
}

/* SPE2PIM p. 3-847: evstddu */
#define __ev_stddu(__a, __b, __c)                                              \
  (__builtin_spe_evstddu(__spe_as_v2s32(__a), &(__b), (__c)))

/* SPE2PIM p. 3-848: evstddx */
static __inline__ void __SPE_ATTRS __ev_stddx(__ev64_opaque__ __a,
                                              __ev64_opaque__ *__b,
                                              int32_t __c) {
  __builtin_spe_evstdd(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-848: evstddmx */
#define __ev_stddmx(__a, __b, __c)                                             \
  (__SPE_STORE_MX(__builtin_spe_evstddmx, __a, __b, __c))

/* SPE2PIM p. 3-849: evstdh */
static __inline__ void __SPE_ATTRS __ev_stdh(__ev64_opaque__ __a,
                                             __ev64_opaque__ *__b,
                                             uint32_t __c) {
  __builtin_spe_evstdh(__spe_as_v2s32(__a), (char *)__b + __c * 8);
}

/* SPE2PIM p. 3-849: evstdhu */
#define __ev_stdhu(__a, __b, __c)                                              \
  (__builtin_spe_evstdhu(__spe_as_v2s32(__a), &(__b), (__c)))

/* SPE2PIM p. 3-850: evstdhx */
static __inline__ void __SPE_ATTRS __ev_stdhx(__ev64_opaque__ __a,
                                              __ev64_opaque__ *__b,
                                              int32_t __c) {
  __builtin_spe_evstdh(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-850: evstdhmx */
#define __ev_stdhmx(__a, __b, __c)                                             \
  (__SPE_STORE_MX(__builtin_spe_evstdhmx, __a, __b, __c))

/* SPE2PIM p. 3-851: evstdw */
static __inline__ void __SPE_ATTRS __ev_stdw(__ev64_opaque__ __a,
                                             __ev64_opaque__ *__b,
                                             uint32_t __c) {
  __builtin_spe_evstdw(__spe_as_v2s32(__a), (char *)__b + __c * 8);
}

/* SPE2PIM p. 3-851: evstdwu */
#define __ev_stdwu(__a, __b, __c)                                              \
  (__builtin_spe_evstdwu(__spe_as_v2s32(__a), &(__b), (__c)))

/* SPE2PIM p. 3-852: evstdwx */
static __inline__ void __SPE_ATTRS __ev_stdwx(__ev64_opaque__ __a,
                                              __ev64_opaque__ *__b,
                                              int32_t __c) {
  __builtin_spe_evstdw(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-852: evstdwmx */
#define __ev_stdwmx(__a, __b, __c)                                             \
  (__SPE_STORE_MX(__builtin_spe_evstdwmx, __a, __b, __c))

/* SPE2PIM p. 3-853: evsthb */
static __inline__ void __SPE_SPE2_ATTRS __ev_sthb(__ev64_opaque__ __a,
                                                  uint16_t *__b, uint32_t __c) {
  __builtin_spe_evsthb(__spe_as_v2s32(__a), (char *)__b + __c * 2);
}

/* SPE2PIM p. 3-853: evsthbu */
#define __ev_sthbu(__a, __b, __c)                                              \
  (__builtin_spe_evsthbu(__spe_as_v2s32(__a), &(__b), (__c)))

/* SPE2PIM p. 3-854: evsthbx */
static __inline__ void __SPE_SPE2_ATTRS __ev_sthbx(__ev64_opaque__ __a,
                                                   uint16_t *__b, int32_t __c) {
  __builtin_spe_evsthb(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-854: evsthbmx */
#define __ev_sthbmx(__a, __b, __c)                                             \
  (__SPE_STORE_MX(__builtin_spe_evsthbmx, __a, __b, __c))

/* SPE2PIM p. 3-855: evstwb */
static __inline__ void __SPE_SPE2_ATTRS __ev_stwb(__ev64_opaque__ __a,
                                                  uint32_t *__b, uint32_t __c) {
  __builtin_spe_evstwb(__spe_as_v2s32(__a), (char *)__b + __c * 4);
}

/* SPE2PIM p. 3-855: evstwbu */
#define __ev_stwbu(__a, __b, __c)                                              \
  (__builtin_spe_evstwbu(__spe_as_v2s32(__a), &(__b), (__c)))

/* SPE2PIM p. 3-856: evstwbx */
static __inline__ void __SPE_SPE2_ATTRS __ev_stwbx(__ev64_opaque__ __a,
                                                   uint32_t *__b, int32_t __c) {
  __builtin_spe_evstwb(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-856: evstwbmx */
#define __ev_stwbmx(__a, __b, __c)                                             \
  (__SPE_STORE_MX(__builtin_spe_evstwbmx, __a, __b, __c))

/* SPE2PIM p. 3-857: evstwbe */
static __inline__ void __SPE_SPE2_ATTRS __ev_stwbe(__ev64_opaque__ __a,
                                                   uint32_t *__b,
                                                   uint32_t __c) {
  __builtin_spe_evstwbe(__spe_as_v2s32(__a), (char *)__b + __c * 4);
}

/* SPE2PIM p. 3-857: evstwbeu */
#define __ev_stwbeu(__a, __b, __c)                                             \
  (__builtin_spe_evstwbeu(__spe_as_v2s32(__a), &(__b), (__c)))

/* SPE2PIM p. 3-858: evstwbex */
static __inline__ void __SPE_SPE2_ATTRS __ev_stwbex(__ev64_opaque__ __a,
                                                    uint32_t *__b,
                                                    int32_t __c) {
  __builtin_spe_evstwbe(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-858: evstwbemx */
#define __ev_stwbemx(__a, __b, __c)                                            \
  (__SPE_STORE_MX(__builtin_spe_evstwbemx, __a, __b, __c))

/* SPE2PIM p. 3-859: evstwbo */
static __inline__ void __SPE_SPE2_ATTRS __ev_stwbo(__ev64_opaque__ __a,
                                                   uint32_t *__b,
                                                   uint32_t __c) {
  __builtin_spe_evstwbo(__spe_as_v2s32(__a), (char *)__b + __c * 4);
}

/* SPE2PIM p. 3-859: evstwbou */
#define __ev_stwbou(__a, __b, __c)                                             \
  (__builtin_spe_evstwbou(__spe_as_v2s32(__a), &(__b), (__c)))

/* SPE2PIM p. 3-860: evstwbox */
static __inline__ void __SPE_SPE2_ATTRS __ev_stwbox(__ev64_opaque__ __a,
                                                    uint32_t *__b,
                                                    int32_t __c) {
  __builtin_spe_evstwbo(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-860: evstwbomx */
#define __ev_stwbomx(__a, __b, __c)                                            \
  (__SPE_STORE_MX(__builtin_spe_evstwbomx, __a, __b, __c))

/* SPE2PIM p. 3-861: evstwhe */
static __inline__ void __SPE_ATTRS __ev_stwhe(__ev64_opaque__ __a,
                                              uint32_t *__b, uint32_t __c) {
  __builtin_spe_evstwhe(__spe_as_v2s32(__a), (char *)__b + __c * 4);
}

/* SPE2PIM p. 3-861: evstwheu */
#define __ev_stwheu(__a, __b, __c)                                             \
  (__builtin_spe_evstwheu(__spe_as_v2s32(__a), &(__b), (__c)))

/* SPE2PIM p. 3-862: evstwhex */
static __inline__ void __SPE_ATTRS __ev_stwhex(__ev64_opaque__ __a,
                                               uint32_t *__b, int32_t __c) {
  __builtin_spe_evstwhe(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-862: evstwhemx */
#define __ev_stwhemx(__a, __b, __c)                                            \
  (__SPE_STORE_MX(__builtin_spe_evstwhemx, __a, __b, __c))

/* SPE2PIM p. 3-863: evstwho */
static __inline__ void __SPE_ATTRS __ev_stwho(__ev64_opaque__ __a,
                                              uint32_t *__b, uint32_t __c) {
  __builtin_spe_evstwho(__spe_as_v2s32(__a), (char *)__b + __c * 4);
}

/* SPE2PIM p. 3-863: evstwhou */
#define __ev_stwhou(__a, __b, __c)                                             \
  (__builtin_spe_evstwhou(__spe_as_v2s32(__a), &(__b), (__c)))

/* SPE2PIM p. 3-864: evstwhox */
static __inline__ void __SPE_ATTRS __ev_stwhox(__ev64_opaque__ __a,
                                               uint32_t *__b, int32_t __c) {
  __builtin_spe_evstwho(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-864: evstwhomx */
#define __ev_stwhomx(__a, __b, __c)                                            \
  (__SPE_STORE_MX(__builtin_spe_evstwhomx, __a, __b, __c))

/* SPE2PIM p. 3-865: evstwwe */
static __inline__ void __SPE_ATTRS __ev_stwwe(__ev64_opaque__ __a,
                                              uint32_t *__b, uint32_t __c) {
  __builtin_spe_evstwwe(__spe_as_v2s32(__a), (char *)__b + __c * 4);
}

/* SPE2PIM p. 3-865: evstwweu */
#define __ev_stwweu(__a, __b, __c)                                             \
  (__builtin_spe_evstwweu(__spe_as_v2s32(__a), &(__b), (__c)))

/* SPE2PIM p. 3-866: evstwwex */
static __inline__ void __SPE_ATTRS __ev_stwwex(__ev64_opaque__ __a,
                                               uint32_t *__b, int32_t __c) {
  __builtin_spe_evstwwe(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-866: evstwwemx */
#define __ev_stwwemx(__a, __b, __c)                                            \
  (__SPE_STORE_MX(__builtin_spe_evstwwemx, __a, __b, __c))

/* SPE2PIM p. 3-867: evstwwo */
static __inline__ void __SPE_ATTRS __ev_stwwo(__ev64_opaque__ __a,
                                              uint32_t *__b, uint32_t __c) {
  __builtin_spe_evstwwo(__spe_as_v2s32(__a), (char *)__b + __c * 4);
}

/* SPE2PIM p. 3-867: evstwwou */
#define __ev_stwwou(__a, __b, __c)                                             \
  (__builtin_spe_evstwwou(__spe_as_v2s32(__a), &(__b), (__c)))

/* SPE2PIM p. 3-868: evstwwox */
static __inline__ void __SPE_ATTRS __ev_stwwox(__ev64_opaque__ __a,
                                               uint32_t *__b, int32_t __c) {
  __builtin_spe_evstwwo(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-868: evstwwomx */
#define __ev_stwwomx(__a, __b, __c)                                            \
  (__SPE_STORE_MX(__builtin_spe_evstwwomx, __a, __b, __c))

/* SPE2PIM p. 3-869: evsubf2add2h */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subf2add2h(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubf2add2h(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-870: evsubf2add2hss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subf2add2hss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubf2add2hss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-871: evsubfaddh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfaddh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfaddh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-872: evsubfaddhss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfaddhss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfaddhss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-873: evsubfaddhx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfaddhx(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfaddhx(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-874: evsubfaddhxss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfaddhxss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfaddhxss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-875: evsubfaddw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfaddw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfaddw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-876: evsubfaddwss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfaddwss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfaddwss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-877: evsubfaddwx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfaddwx(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfaddwx(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-878: evaddsubfwxss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfaddwxss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evaddsubfwxss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-879: evsubfb */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfb(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfb(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-880: evsubfbss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfbss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfbss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-881: evsubfbus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfbus(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfbus(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-882: evsubfd */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfd(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfd(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-883: evsubfdss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfdss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfdss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-884: evsubfdus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfdus(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfdus(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-885: evsubfh */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfh(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfh(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-886: evsubfhhisw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfhhisw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfhhisw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-887: evsubfhhiuw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfhhiuw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfhhiuw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-888: evsubfhlosw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfhlosw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfhlosw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-889: evsubfhlouw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfhlouw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfhlouw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-890: evsubfhss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfhss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfhss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-891: evsubfhus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfhus(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfhus(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-892: evsubfhx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfhx(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfhx(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-893: evsubfhxss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfhxss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfhxss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-894: evsubfhxus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfhxus(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfhxus(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-895: evsubfsmiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfsmiaa(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsubfsmiaa(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-896: evsubfsmiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_subfsmiaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsubfsmiaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-897: evsubfssiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfssiaa(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsubfssiaa(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-898: evsubfssiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_subfssiaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsubfssiaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-899: evsubfumiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_subfumiaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsubfumiaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-900: evsubfusiaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfusiaa(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsubfusiaa(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-901: evsubfusiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_subfusiaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsubfusiaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-902: evsubfw */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_subfw(__ev64_opaque__ __a,
                                                         __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-903: evsubfwegsf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfwegsf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfwegsf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-904: evsubfwegsi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfwegsi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfwegsi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-905: evsubfwogsf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfwogsf(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfwogsf(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-906: evsubfwogsi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfwogsi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfwogsi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-907: evsubfwss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfwss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfwss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-908: evsubfwus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfwus(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfwus(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-909: evsubfwx */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfwx(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfwx(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-910: evsubfwxss */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfwxss(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfwxss(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-911: evsubfwxus */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_subfwxus(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evsubfwxus(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-912: evsubifb */
#define __ev_subifb(__a, __b)                                                  \
  (__spe_from_v2s32(__builtin_spe_evsubifb(__spe_as_v2s32(__b), (__a))))

/* SPE2PIM p. 3-913: evsubifh */
#define __ev_subifh(__a, __b)                                                  \
  (__spe_from_v2s32(__builtin_spe_evsubifh(__spe_as_v2s32(__b), (__a))))

/* SPE2PIM p. 3-914: evsubifw */
#define __ev_subifw(__a, __b)                                                  \
  (__spe_from_v2s32(__builtin_spe_evsubifw(__spe_as_v2s32(__b), (__a))))

/* SPE2PIM p. 3-915: evsum2his */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum2his(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum2his(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-915: evsum2hisa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum2hisa(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum2hisa(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-916: evsum2hisaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum2hisaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum2hisaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-917: evsum2hs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum2hs(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum2hs(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-917: evsum2hsa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum2hsa(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum2hsa(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-918: evsum2hsaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum2hsaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum2hsaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-919: evsum2hu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum2hu(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum2hu(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-919: evsum2hua */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum2hua(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum2hua(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-920: evsum2huaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum2huaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum2huaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-921: evsum4bs */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum4bs(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum4bs(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-921: evsum4bsa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum4bsa(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum4bsa(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-922: evsum4bsaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum4bsaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum4bsaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-923: evsum4bu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum4bu(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum4bu(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-923: evsum4bua */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum4bua(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum4bua(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-924: evsum4buaaw */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sum4buaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsum4buaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-925: evsumws */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sumws(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsumws(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-925: evsumwsa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sumwsa(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsumwsa(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-926: evsumwsaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sumwsaa(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsumwsaa(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-927: evsumwu */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sumwu(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsumwu(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-927: evsumwua */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sumwua(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsumwua(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-928: evsumwuaa */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_sumwuaa(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsumwuaa(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-929: evswapbhilo */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_swapbhilo(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evswapbhilo(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-930: evswapblohi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_swapblohi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evswapblohi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-931: evswaphe */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_swaphe(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evswaphe(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-932: evswaphhi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_swaphhi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evswaphhi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-933: evswaphhilo */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_swaphhilo(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evswaphhilo(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-934: evswaphlo */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_swaphlo(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evswaphlo(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-935: evswaphlohi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_swaphlohi(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evswaphlohi(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-936: evswapho */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_swapho(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evswapho(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-937: evunpkhibsi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_unpkhibsi(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evunpkhibsi(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-938: evunpkhibui */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_unpkhibui(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evunpkhibui(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-939: evunpkhihf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_unpkhihf(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evunpkhihf(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-940: evunpkhihsi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_unpkhihsi(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evunpkhihsi(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-941: evunpkhihui */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_unpkhihui(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evunpkhihui(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-942: evunpkhiwgsf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_unpkhiwgsf(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evunpkhiwgsf(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-943: evunpklobsi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_unpklobsi(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evunpklobsi(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-944: evunpklobui */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_unpklobui(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evunpklobui(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-945: evunpklohf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_unpklohf(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evunpklohf(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-946: evunpklohsi */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_unpklohsi(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evunpklohsi(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-947: evunpklohui */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_unpklohui(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evunpklohui(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-948: evunpklowgsf */
static __inline__ __ev64_opaque__ __SPE_SPE2_ATTRS
__ev_unpklowgsf(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evunpklowgsf(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-949: evcmpeq */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_upper_eq(__ev64_opaque__ __a,
                                                       __ev64_opaque__ __b) {
  return __builtin_spe_evcmpeq(2, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-950: evcmpgts */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_upper_gts(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evcmpgts(2, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-951: evcmpgtu */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_upper_gtu(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evcmpgtu(2, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-952: evcmplts */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_upper_lts(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evcmplts(2, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-953: evcmpltu */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_upper_ltu(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evcmpltu(2, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-954: evxor */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_xor(__ev64_opaque__ __a,
                                                       __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evxor(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-955: evxtrb */
#define __ev_xtrb(__a, __b, __c)                                               \
  (__spe_from_v2s32(__builtin_spe_evxtrb(__spe_as_v2s32(__a), (__b), (__c))))

/* SPE2PIM p. 3-956: evxtrd */
#define __ev_xtrd(__a, __b, __c)                                               \
  (__spe_from_v2s32(                                                           \
      __builtin_spe_evxtrd(__spe_as_v2s32(__a), __spe_as_v2s32(__b), (__c))))

/* SPE2PIM p. 3-957: evxtrh */
#define __ev_xtrh(__a, __b, __c)                                               \
  (__spe_from_v2s32(__builtin_spe_evxtrh(__spe_as_v2s32(__a), (__b), (__c))))

/* SPE2PIM p. 3-959: evfscmplt */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_all_fs_eq(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evfscmplt(0, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-960: evfscmpgt */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_all_fs_gt(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evfscmpgt(0, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-961: evfscmplt */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_all_fs_lt(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evfscmplt(0, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-962: evfststeq */
static __inline__ __SPE_BOOL __SPE_ATTRS
__ev_all_fs_tst_eq(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __builtin_spe_evfststeq(0, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-963: evfststgt */
static __inline__ __SPE_BOOL __SPE_ATTRS
__ev_all_fs_tst_gt(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __builtin_spe_evfststgt(0, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-964: evfststlt */
static __inline__ __SPE_BOOL __SPE_ATTRS
__ev_all_fs_tst_lt(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __builtin_spe_evfststlt(0, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-965: evfscmpeq */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_any_fs_eq(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evfscmpeq(1, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-966: evfscmpgt */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_any_fs_gt(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evfscmpgt(1, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-967: evfscmplt */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_any_fs_lt(__ev64_opaque__ __a,
                                                        __ev64_opaque__ __b) {
  return __builtin_spe_evfscmplt(1, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-968: evfststeq */
static __inline__ __SPE_BOOL __SPE_ATTRS
__ev_any_fs_tst_eq(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __builtin_spe_evfststeq(1, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-969: evfststgt */
static __inline__ __SPE_BOOL __SPE_ATTRS
__ev_any_fs_tst_gt(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __builtin_spe_evfststgt(1, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-970: evfststlt */
static __inline__ __SPE_BOOL __SPE_ATTRS
__ev_any_fs_tst_lt(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __builtin_spe_evfststlt(1, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-971: evfsabs */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fsabs(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfsabs(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-972: evfsadd */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fsadd(__ev64_opaque__ __a,
                                                         __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfsadd(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-973: evfsaddsub */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fsaddsub(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfsaddsub(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-974: evfsaddsubx */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fsaddsubx(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfsaddsubx(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-975: evfsaddx */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fsaddx(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfsaddx(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-976: evfscfsf */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fscfsf(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfscfsf(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-977: evfscfsi */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fscfsi(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfscfsi(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-978: evfscfuf */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fscfuf(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfscfuf(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-979: evfscfui */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fscfui(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfscfui(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-980: evfsctsf */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fsctsf(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfsctsf(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-981: evfsctsi */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fsctsi(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfsctsi(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-982: evfsctsiz */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_fsctsiz(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfsctsiz(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-983: evfsctuf */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fsctuf(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfsctuf(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-984: evfsctui */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fsctui(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfsctui(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-985: evfsctuiz */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_fsctuiz(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfsctuiz(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-986: evfsdiff */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fsdiff(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfsdiff(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-987: evfsdiffsum */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fsdiffsum(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfsdiffsum(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-988: evfsdiv */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fsdiv(__ev64_opaque__ __a,
                                                         __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfsdiv(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-989: evfsmax */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fsmax(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfsmax(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-990: evfsmin */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fsmin(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfsmin(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-991: evfsmul */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fsmul(__ev64_opaque__ __a,
                                                         __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfsmul(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-992: evfsmule */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fsmule(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfsmule(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-993: evfsmulo */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fsmulo(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfsmulo(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-994: evfsmulx */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fsmulx(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfsmulx(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-995: evfsnabs */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fsnabs(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfsnabs(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-996: evfsneg */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fsneg(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfsneg(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-997: evfssqrt */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fssqrt(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evfssqrt(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-998: evfssub */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_fssub(__ev64_opaque__ __a,
                                                         __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfssub(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-999: evfssubadd */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fssubadd(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfssubadd(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-1000: evfssubaddx */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fssubaddx(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfssubaddx(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-1001: evfssubx */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fssubx(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfssubx(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-1002: evfssum */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fssum(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfssum(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-1003: evfssumdiff */
static __inline__ __ev64_opaque__ __SPE_EFPU2_ATTRS
__ev_fssumdiff(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evfssumdiff(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-1004: evfscmpeq */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_lower_fs_eq(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __builtin_spe_evfscmpeq(3, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-1005: evfscmpgt */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_lower_fs_gt(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __builtin_spe_evfscmpgt(3, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-1006: evfscmplt */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_lower_fs_lt(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __builtin_spe_evfscmplt(3, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-1007: evfststeq */
static __inline__ __SPE_BOOL __SPE_ATTRS
__ev_lower_fs_tst_eq(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __builtin_spe_evfststeq(3, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-1008: evfststgt */
static __inline__ __SPE_BOOL __SPE_ATTRS
__ev_lower_fs_tst_gt(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __builtin_spe_evfststgt(3, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-1009: evfststlt */
static __inline__ __SPE_BOOL __SPE_ATTRS
__ev_lower_fs_tst_lt(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __builtin_spe_evfststlt(3, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-1010: evfscmpeq, evsel */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_select_fs_eq(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c,
                  __ev64_opaque__ __d) {
  return __spe_from_v2s32(
      __builtin_spe_evsel_fseq(__spe_as_v2s32(__a), __spe_as_v2s32(__b),
                               __spe_as_v2s32(__c), __spe_as_v2s32(__d)));
}

/* SPE2PIM p. 3-1011: evfscmpgt, evsel */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_select_fs_gt(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c,
                  __ev64_opaque__ __d) {
  return __spe_from_v2s32(
      __builtin_spe_evsel_fsgt(__spe_as_v2s32(__a), __spe_as_v2s32(__b),
                               __spe_as_v2s32(__c), __spe_as_v2s32(__d)));
}

/* SPE2PIM p. 3-1012: evfscmplt, evsel */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_select_fs_lt(__ev64_opaque__ __a, __ev64_opaque__ __b, __ev64_opaque__ __c,
                  __ev64_opaque__ __d) {
  return __spe_from_v2s32(
      __builtin_spe_evsel_fslt(__spe_as_v2s32(__a), __spe_as_v2s32(__b),
                               __spe_as_v2s32(__c), __spe_as_v2s32(__d)));
}

/* SPE2PIM p. 3-1013: evfststeq, evsel */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_select_fs_tst_eq(__ev64_opaque__ __a, __ev64_opaque__ __b,
                      __ev64_opaque__ __c, __ev64_opaque__ __d) {
  return __spe_from_v2s32(
      __builtin_spe_evsel_fststeq(__spe_as_v2s32(__a), __spe_as_v2s32(__b),
                                  __spe_as_v2s32(__c), __spe_as_v2s32(__d)));
}

/* SPE2PIM p. 3-1014: evfststgt, evsel */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_select_fs_tst_gt(__ev64_opaque__ __a, __ev64_opaque__ __b,
                      __ev64_opaque__ __c, __ev64_opaque__ __d) {
  return __spe_from_v2s32(
      __builtin_spe_evsel_fststgt(__spe_as_v2s32(__a), __spe_as_v2s32(__b),
                                  __spe_as_v2s32(__c), __spe_as_v2s32(__d)));
}

/* SPE2PIM p. 3-1015: evfststlt, evsel */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_select_fs_tst_lt(__ev64_opaque__ __a, __ev64_opaque__ __b,
                      __ev64_opaque__ __c, __ev64_opaque__ __d) {
  return __spe_from_v2s32(
      __builtin_spe_evsel_fststlt(__spe_as_v2s32(__a), __spe_as_v2s32(__b),
                                  __spe_as_v2s32(__c), __spe_as_v2s32(__d)));
}

/* SPE2PIM p. 3-1016: evfscmpeq */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_upper_fs_eq(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __builtin_spe_evfscmpeq(2, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-1017: evfscmpgt */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_upper_fs_gt(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __builtin_spe_evfscmpgt(2, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-1018: evfscmplt */
static __inline__ __SPE_BOOL __SPE_ATTRS __ev_upper_fs_lt(__ev64_opaque__ __a,
                                                          __ev64_opaque__ __b) {
  return __builtin_spe_evfscmplt(2, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-1019: evfststeq */
static __inline__ __SPE_BOOL __SPE_ATTRS
__ev_upper_fs_tst_eq(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __builtin_spe_evfststeq(2, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-1020: evfststgt */
static __inline__ __SPE_BOOL __SPE_ATTRS
__ev_upper_fs_tst_gt(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __builtin_spe_evfststgt(2, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-1021: evfststlt */
static __inline__ __SPE_BOOL __SPE_ATTRS
__ev_upper_fs_tst_lt(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __builtin_spe_evfststlt(2, __spe_as_v2s32(__a), __spe_as_v2s32(__b));
}

/* SPE2PIM p. 3-1042 (3.8): __ev_mwhsmf, then __ev_mwsmiaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhgsmfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_mwsmiaa(__ev_mwhsmf(__a, __b), __ev_create_u32(1, 1));
}

/* SPE2PIM p. 3-1043 (3.8): __ev_mwhsmf, then __ev_mwsmian */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhgsmfan(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_mwsmian(__ev_mwhsmf(__a, __b), __ev_create_u32(1, 1));
}

/* SPE2PIM p. 3-1042 (3.8): __ev_mwhsmi, then __ev_mwsmiaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhgsmiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_mwsmiaa(__ev_mwhsmi(__a, __b), __ev_create_u32(1, 1));
}

/* SPE2PIM p. 3-1043 (3.8): __ev_mwhsmi, then __ev_mwsmian */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhgsmian(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_mwsmian(__ev_mwhsmi(__a, __b), __ev_create_u32(1, 1));
}

/* SPE2PIM p. 3-1042 (3.8): __ev_mwhssf, then __ev_mwsmiaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhgssfaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_mwsmiaa(__ev_mwhssf(__a, __b), __ev_create_u32(1, 1));
}

/* SPE2PIM p. 3-1043 (3.8): __ev_mwhssf, then __ev_mwsmian */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhgssfan(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_mwsmian(__ev_mwhssf(__a, __b), __ev_create_u32(1, 1));
}

/* SPE2PIM p. 3-1042 (3.8): __ev_mwhumi, then __ev_mwumiaa */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhgumiaa(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_mwumiaa(__ev_mwhumi(__a, __b), __ev_create_u32(1, 1));
}

/* SPE2PIM p. 3-1043 (3.8): __ev_mwhumi, then __ev_mwumian */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhgumian(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_mwumian(__ev_mwhumi(__a, __b), __ev_create_u32(1, 1));
}

/* SPE2PIM p. 3-1041 (3.8): __ev_mwhsmi, then __ev_addsmiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhsmiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_addsmiaaw(__ev_mwhsmi(__a, __b));
}

/* SPE2PIM p. 3-1042 (3.8): __ev_mwhsmi, then __ev_subfsmiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhsmianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_subfsmiaaw(__ev_mwhsmi(__a, __b));
}

/* SPE2PIM p. 3-1041 (3.8): __ev_mwhsmi, then __ev_addssiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhssiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_addssiaaw(__ev_mwhsmi(__a, __b));
}

/* SPE2PIM p. 3-1041 (3.8): __ev_mwhsmi, then __ev_subfssiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhssianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_subfssiaaw(__ev_mwhsmi(__a, __b));
}

/* SPE2PIM p. 3-1041 (3.8): __ev_mwhumi, then __ev_addumiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhumiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_addumiaaw(__ev_mwhumi(__a, __b));
}

/* SPE2PIM p. 3-1042 (3.8): __ev_mwhumi, then __ev_subfumiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhumianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_subfumiaaw(__ev_mwhumi(__a, __b));
}

/* SPE2PIM p. 3-1041 (3.8): __ev_mwhumi, then __ev_addusiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhusiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_addusiaaw(__ev_mwhumi(__a, __b));
}

/* SPE2PIM p. 3-1042 (3.8): __ev_mwhumi, then __ev_subfusiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwhusianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __ev_subfusiaaw(__ev_mwhumi(__a, __b));
}

/* SPE2PIM p. 3-1044 (3.8): maps to __ev_addsmiaaw */
#define __ev_addsmfaaw __ev_addsmiaaw

/* SPE2PIM p. 3-1044 (3.8): maps to __ev_addssiaaw */
#define __ev_addssfaaw __ev_addssiaaw

/* SPE2PIM p. 3-1043 (3.8): maps to __ev_addumiaaw */
#define __ev_addumfaaw __ev_addumiaaw

/* SPE2PIM p. 3-1043 (3.8): maps to __ev_addusiaaw */
#define __ev_addusfaaw __ev_addusiaaw

/* SPE2PIM p. 3-1041 (3.8): maps to __ev_mhegumiaa */
#define __ev_mhegumfaa __ev_mhegumiaa

/* SPE2PIM p. 3-1041 (3.8): maps to __ev_mhegumian */
#define __ev_mhegumfan __ev_mhegumian

/* SPE2PIM p. 3-1040 (3.8): maps to __ev_mheumi */
#define __ev_mheumf __ev_mheumi

/* SPE2PIM p. 3-1040 (3.8): maps to __ev_mheumia */
#define __ev_mheumfa __ev_mheumia

/* SPE2PIM p. 3-1040 (3.8): maps to __ev_mheumiaaw */
#define __ev_mheumfaaw __ev_mheumiaaw

/* SPE2PIM p. 3-1041 (3.8): maps to __ev_mheumianw */
#define __ev_mheumfanw __ev_mheumianw

/* SPE2PIM p. 3-1040 (3.8): maps to __ev_mheusiaaw */
#define __ev_mheusfaaw __ev_mheusiaaw

/* SPE2PIM p. 3-1040 (3.8): maps to __ev_mheusianw */
#define __ev_mheusfanw __ev_mheusianw

/* SPE2PIM p. 3-1041 (3.8): maps to __ev_mhogumiaa */
#define __ev_mhogumfaa __ev_mhogumiaa

/* SPE2PIM p. 3-1041 (3.8): maps to __ev_mhogumian */
#define __ev_mhogumfan __ev_mhogumian

/* SPE2PIM p. 3-1040 (3.8): maps to __ev_mhoumi */
#define __ev_mhoumf __ev_mhoumi

/* SPE2PIM p. 3-1040 (3.8): maps to __ev_mhoumia */
#define __ev_mhoumfa __ev_mhoumia

/* SPE2PIM p. 3-1040 (3.8): maps to __ev_mhoumiaaw */
#define __ev_mhoumfaaw __ev_mhoumiaaw

/* SPE2PIM p. 3-1040 (3.8): maps to __ev_mhoumianw */
#define __ev_mhoumfanw __ev_mhoumianw

/* SPE2PIM p. 3-1040 (3.8): maps to __ev_mhousiaaw */
#define __ev_mhousfaaw __ev_mhousiaaw

/* SPE2PIM p. 3-1040 (3.8): maps to __ev_mhousianw */
#define __ev_mhousfanw __ev_mhousianw

/* SPE2PIM p. 3-1042 (3.8): maps to __ev_mwhgumiaa */
#define __ev_mwhgumfaa __ev_mwhgumiaa

/* SPE2PIM p. 3-1043 (3.8): maps to __ev_mwhgumian */
#define __ev_mwhgumfan __ev_mwhgumian

/* SPE2PIM p. 3-1041 (3.8): maps to __ev_mwhumi */
#define __ev_mwhumf __ev_mwhumi

/* SPE2PIM p. 3-1041 (3.8): maps to __ev_mwhumiaaw */
#define __ev_mwhumfaaw __ev_mwhumiaaw

/* SPE2PIM p. 3-1041 (3.8): maps to __ev_mwhusiaaw */
#define __ev_mwhusfaaw __ev_mwhusiaaw

/* SPE2PIM p. 3-1043 (3.8): maps to __ev_mwumi */
#define __ev_mwumf __ev_mwumi

/* SPE2PIM p. 3-1043 (3.8): maps to __ev_mwumia */
#define __ev_mwumfa __ev_mwumia

/* SPE2PIM p. 3-1043 (3.8): maps to __ev_mwumiaa */
#define __ev_mwumfaa __ev_mwumiaa

/* SPE2PIM p. 3-1043 (3.8): maps to __ev_mwumian */
#define __ev_mwumfan __ev_mwumian

/* SPE2PIM p. 3-1044 (3.8): maps to __ev_subfsmiaaw */
#define __ev_subfsmfaaw __ev_subfsmiaaw

/* SPE2PIM p. 3-1044 (3.8): maps to __ev_subfssiaaw */
#define __ev_subfssfaaw __ev_subfssiaaw

/* SPE2PIM p. 3-1044 (3.8): maps to __ev_subfumiaaw */
#define __ev_subfumfaaw __ev_subfumiaaw

/* SPE2PIM p. 3-1044 (3.8): maps to __ev_subfusiaaw */
#define __ev_subfusfaaw __ev_subfusiaaw
/* END SPE2PIM 3.7 intrinsics */

/* SPE2PIM 4.1, the fixed-point accessors: a float converts to and from a
 * signed (1.31) or unsigned (0.32) fraction as __ev_fsctsf, __ev_fsctuf,
 * __ev_fscfsf and __ev_fscfuf do (SPE2PIM pp. 3-976 to 3-983): in the current
 * rounding mode, saturating, NaN to 0. That gives the results of the examples
 * in SPE2PIM 5.2. */

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_create_sfix32_fs(float __a,
                                                                    float __b) {
  return __ev_fsctsf(__ev_create_fs(__a, __b));
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_create_ufix32_fs(float __a,
                                                                    float __b) {
  return __ev_fsctuf(__ev_create_fs(__a, __b));
}

static __inline__ float __SPE_ATTRS __ev_get_sfix32_fs(__ev64_opaque__ __a,
                                                       uint32_t __pos) {
  return __ev_get_fs(__ev_fscfsf(__a), __pos);
}

static __inline__ float __SPE_ATTRS __ev_get_ufix32_fs(__ev64_opaque__ __a,
                                                       uint32_t __pos) {
  return __ev_get_fs(__ev_fscfuf(__a), __pos);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_set_sfix32_fs(__ev64_opaque__ __a, float __b, uint32_t __pos) {
  return __ev_set_u32(__a, __ev_get_u32(__ev_create_sfix32_fs(__b, __b), 0),
                      __pos);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_set_ufix32_fs(__ev64_opaque__ __a, float __b, uint32_t __pos) {
  return __ev_set_u32(__a, __ev_get_u32(__ev_create_ufix32_fs(__b, __b), 0),
                      __pos);
}

/* "equivalent to __ev_get_sfix32_fs(a, 0)" and the like (SPE2PIM 4.1.3.1,
 * 4.1.4.1). */
#define __ev_get_upper_sfix32_fs(__a) __ev_get_sfix32_fs((__a), 0)
#define __ev_get_lower_sfix32_fs(__a) __ev_get_sfix32_fs((__a), 1)
#define __ev_get_upper_ufix32_fs(__a) __ev_get_ufix32_fs((__a), 0)
#define __ev_get_lower_ufix32_fs(__a) __ev_get_ufix32_fs((__a), 1)
#define __ev_set_upper_sfix32_fs(__a, __b) __ev_set_sfix32_fs((__a), (__b), 0)
#define __ev_set_lower_sfix32_fs(__a, __b) __ev_set_sfix32_fs((__a), (__b), 1)
#define __ev_set_upper_ufix32_fs(__a, __b) __ev_set_ufix32_fs((__a), (__b), 0)
#define __ev_set_lower_ufix32_fs(__a, __b) __ev_set_ufix32_fs((__a), (__b), 1)

/* SPE2PIM 4.1.4.2, Set Accumulator: evmra (Initialize Accumulator) copies its
 * operand to the accumulator and to its result. */

static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_set_acc_vec64(__ev64_opaque__ __a) {
  return __ev_mra(__a);
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_set_acc_u64(uint64_t __a) {
  return __ev_mra(__ev_create_u64(__a));
}

static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_set_acc_s64(int64_t __a) {
  return __ev_mra(__ev_create_s64(__a));
}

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
#undef __SPE_EFPU2_ATTRS
#undef __SPE_BOOL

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
