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

/* BEGIN SPE2PIM 3.7 intrinsics (generated by plans/tools/gen_spe_header.py) */

/* SPE2PIM p. 3-17: brinc */
static __inline__ uint32_t __SPE_ATTRS __brinc(uint32_t __a, uint32_t __b) {
  return __builtin_spe_brinc(__a, __b);
}

/* SPE2PIM p. 3-20: evabs */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_abs(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evabs(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-55: evaddiw */
#define __ev_addiw(__a, __b)                                                   \
  (__spe_from_v2s32(__builtin_spe_evaddiw(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-56: evaddsmiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_addsmiaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evaddsmiaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-58: evaddssiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_addssiaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evaddssiaaw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-67: evaddumiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_addumiaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evaddumiaaw(__spe_as_v2s32(__a)));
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

/* SPE2PIM p. 3-112: evcntlsw */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_cntlsw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evcntlsw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-114: evcntlzw */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_cntlzw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evcntlzw(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-119: evdivws */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_divws(__ev64_opaque__ __a,
                                                         __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdivws(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-121: evdivwu */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_divwu(__ev64_opaque__ __a,
                                                         __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evdivwu(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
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

/* SPE2PIM p. 3-400: evextsh */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_extsh(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evextsh(__spe_as_v2s32(__a)));
}

/* SPE2PIM p. 3-417: evldd */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_ldd(const __ev64_opaque__ *__a, uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldd((const char *)__a + __b * 8));
}

/* SPE2PIM p. 3-418: evlddx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lddx(const __ev64_opaque__ *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldd((const char *)__a + __b));
}

/* SPE2PIM p. 3-419: evldh */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_ldh(const __ev64_opaque__ *__a, uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldh((const char *)__a + __b * 8));
}

/* SPE2PIM p. 3-420: evldhx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_ldhx(const __ev64_opaque__ *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldh((const char *)__a + __b));
}

/* SPE2PIM p. 3-421: evldw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_ldw(const __ev64_opaque__ *__a, uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldw((const char *)__a + __b * 8));
}

/* SPE2PIM p. 3-422: evldwx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_ldwx(const __ev64_opaque__ *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evldw((const char *)__a + __b));
}

/* SPE2PIM p. 3-423: evlhhesplat */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lhhesplat(const uint16_t *__a, uint32_t __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlhhesplat((const char *)__a + __b * 2));
}

/* SPE2PIM p. 3-424: evlhhesplatx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lhhesplatx(const uint16_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlhhesplat((const char *)__a + __b));
}

/* SPE2PIM p. 3-425: evlhhossplat */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lhhossplat(const uint16_t *__a, uint32_t __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlhhossplat((const char *)__a + __b * 2));
}

/* SPE2PIM p. 3-426: evlhhossplatx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lhhossplatx(const uint16_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlhhossplat((const char *)__a + __b));
}

/* SPE2PIM p. 3-427: evlhhousplat */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lhhousplat(const uint16_t *__a, uint32_t __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlhhousplat((const char *)__a + __b * 2));
}

/* SPE2PIM p. 3-428: evlhhousplatx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lhhousplatx(const uint16_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlhhousplat((const char *)__a + __b));
}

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

/* SPE2PIM p. 3-447: evlwhe */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhe(const uint32_t *__a,
                                                        uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhe((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-448: evlwhex */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhex(const uint32_t *__a,
                                                         int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhe((const char *)__a + __b));
}

/* SPE2PIM p. 3-449: evlwhos */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhos(const uint32_t *__a,
                                                         uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhos((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-450: evlwhosx */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhosx(const uint32_t *__a,
                                                          int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhos((const char *)__a + __b));
}

/* SPE2PIM p. 3-451: evlwhou */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhou(const uint32_t *__a,
                                                         uint32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhou((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-452: evlwhoux */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhoux(const uint32_t *__a,
                                                          int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhou((const char *)__a + __b));
}

/* SPE2PIM p. 3-453: evlwhsplat */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwhsplat(const uint32_t *__a,
                                                            uint32_t __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlwhsplat((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-456: evlwhsplatx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lwhsplatx(const uint32_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwhsplat((const char *)__a + __b));
}

/* SPE2PIM p. 3-457: evlwwsplat */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_lwwsplat(const uint32_t *__a,
                                                            uint32_t __b) {
  return __spe_from_v2s32(
      __builtin_spe_evlwwsplat((const char *)__a + __b * 4));
}

/* SPE2PIM p. 3-458: evlwwsplatx */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_lwwsplatx(const uint32_t *__a, int32_t __b) {
  return __spe_from_v2s32(__builtin_spe_evlwwsplat((const char *)__a + __b));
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

/* SPE2PIM p. 3-599: evmra */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_mra(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evmra(__spe_as_v2s32(__a)));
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

/* SPE2PIM p. 3-634: evmwlsmianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlsmianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlsmianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-636: evmwlssiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlssiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlssiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-638: evmwlssianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlssianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlssianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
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

/* SPE2PIM p. 3-643: evmwlumianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlumianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlumianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-645: evmwlusiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlusiaaw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlusiaaw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-647: evmwlusianw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_mwlusianw(__ev64_opaque__ __a, __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evmwlusianw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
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

/* SPE2PIM p. 3-725: evrlw */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_rlw(__ev64_opaque__ __a,
                                                       __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evrlw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-726: evrlwi */
#define __ev_rlwi(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evrlwi(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-743: evrndw */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_rndw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evrndw(__spe_as_v2s32(__a)));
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

/* SPE2PIM p. 3-809: evslw */
static __inline__ __ev64_opaque__ __SPE_ATTRS __ev_slw(__ev64_opaque__ __a,
                                                       __ev64_opaque__ __b) {
  return __spe_from_v2s32(
      __builtin_spe_evslw(__spe_as_v2s32(__a), __spe_as_v2s32(__b)));
}

/* SPE2PIM p. 3-810: evslwi */
#define __ev_slwi(__a, __b)                                                    \
  (__spe_from_v2s32(__builtin_spe_evslwi(__spe_as_v2s32(__a), (__b))))

/* SPE2PIM p. 3-812: evsplatfi */
#define __ev_splatfi(__a) (__spe_from_v2s32(__builtin_spe_evsplatfi((__a))))

/* SPE2PIM p. 3-820: evsplati */
#define __ev_splati(__a) (__spe_from_v2s32(__builtin_spe_evsplati((__a))))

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

/* SPE2PIM p. 3-847: evstdd */
static __inline__ void __SPE_ATTRS __ev_stdd(__ev64_opaque__ __a,
                                             __ev64_opaque__ *__b,
                                             uint32_t __c) {
  __builtin_spe_evstdd(__spe_as_v2s32(__a), (char *)__b + __c * 8);
}

/* SPE2PIM p. 3-848: evstddx */
static __inline__ void __SPE_ATTRS __ev_stddx(__ev64_opaque__ __a,
                                              __ev64_opaque__ *__b,
                                              int32_t __c) {
  __builtin_spe_evstdd(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-849: evstdh */
static __inline__ void __SPE_ATTRS __ev_stdh(__ev64_opaque__ __a,
                                             __ev64_opaque__ *__b,
                                             uint32_t __c) {
  __builtin_spe_evstdh(__spe_as_v2s32(__a), (char *)__b + __c * 8);
}

/* SPE2PIM p. 3-850: evstdhx */
static __inline__ void __SPE_ATTRS __ev_stdhx(__ev64_opaque__ __a,
                                              __ev64_opaque__ *__b,
                                              int32_t __c) {
  __builtin_spe_evstdh(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-851: evstdw */
static __inline__ void __SPE_ATTRS __ev_stdw(__ev64_opaque__ __a,
                                             __ev64_opaque__ *__b,
                                             uint32_t __c) {
  __builtin_spe_evstdw(__spe_as_v2s32(__a), (char *)__b + __c * 8);
}

/* SPE2PIM p. 3-852: evstdwx */
static __inline__ void __SPE_ATTRS __ev_stdwx(__ev64_opaque__ __a,
                                              __ev64_opaque__ *__b,
                                              int32_t __c) {
  __builtin_spe_evstdw(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-861: evstwhe */
static __inline__ void __SPE_ATTRS __ev_stwhe(__ev64_opaque__ __a,
                                              uint32_t *__b, uint32_t __c) {
  __builtin_spe_evstwhe(__spe_as_v2s32(__a), (char *)__b + __c * 4);
}

/* SPE2PIM p. 3-862: evstwhex */
static __inline__ void __SPE_ATTRS __ev_stwhex(__ev64_opaque__ __a,
                                               uint32_t *__b, int32_t __c) {
  __builtin_spe_evstwhe(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-863: evstwho */
static __inline__ void __SPE_ATTRS __ev_stwho(__ev64_opaque__ __a,
                                              uint32_t *__b, uint32_t __c) {
  __builtin_spe_evstwho(__spe_as_v2s32(__a), (char *)__b + __c * 4);
}

/* SPE2PIM p. 3-864: evstwhox */
static __inline__ void __SPE_ATTRS __ev_stwhox(__ev64_opaque__ __a,
                                               uint32_t *__b, int32_t __c) {
  __builtin_spe_evstwho(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-865: evstwwe */
static __inline__ void __SPE_ATTRS __ev_stwwe(__ev64_opaque__ __a,
                                              uint32_t *__b, uint32_t __c) {
  __builtin_spe_evstwwe(__spe_as_v2s32(__a), (char *)__b + __c * 4);
}

/* SPE2PIM p. 3-866: evstwwex */
static __inline__ void __SPE_ATTRS __ev_stwwex(__ev64_opaque__ __a,
                                               uint32_t *__b, int32_t __c) {
  __builtin_spe_evstwwe(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-867: evstwwo */
static __inline__ void __SPE_ATTRS __ev_stwwo(__ev64_opaque__ __a,
                                              uint32_t *__b, uint32_t __c) {
  __builtin_spe_evstwwo(__spe_as_v2s32(__a), (char *)__b + __c * 4);
}

/* SPE2PIM p. 3-868: evstwwox */
static __inline__ void __SPE_ATTRS __ev_stwwox(__ev64_opaque__ __a,
                                               uint32_t *__b, int32_t __c) {
  __builtin_spe_evstwwo(__spe_as_v2s32(__a), (char *)__b + __c);
}

/* SPE2PIM p. 3-896: evsubfsmiaaw */
static __inline__ __ev64_opaque__ __SPE_ATTRS
__ev_subfsmiaaw(__ev64_opaque__ __a) {
  return __spe_from_v2s32(__builtin_spe_evsubfsmiaaw(__spe_as_v2s32(__a)));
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

/* SPE2PIM p. 3-914: evsubifw */
#define __ev_subifw(__a, __b)                                                  \
  (__spe_from_v2s32(__builtin_spe_evsubifw(__spe_as_v2s32(__b), (__a))))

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
