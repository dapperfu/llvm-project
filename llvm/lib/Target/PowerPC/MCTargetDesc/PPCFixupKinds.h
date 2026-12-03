//===-- PPCFixupKinds.h - PPC Specific Fixup Entries ------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_POWERPC_MCTARGETDESC_PPCFIXUPKINDS_H
#define LLVM_LIB_TARGET_POWERPC_MCTARGETDESC_PPCFIXUPKINDS_H

#include "llvm/MC/MCFixup.h"

#undef PPC

namespace llvm {
namespace PPC {
enum Fixups {
  // 24-bit PC relative relocation for direct branches like 'b' and 'bl'.
  fixup_ppc_br24 = FirstTargetFixupKind,

  // 24-bit PC relative relocation for direct branches like 'b' and 'bl' where
  // the caller does not use the TOC.
  fixup_ppc_br24_notoc,

  /// 14-bit PC relative relocation for conditional branches.
  fixup_ppc_brcond14,

  /// 24-bit absolute relocation for direct branches like 'ba' and 'bla'.
  fixup_ppc_br24abs,

  /// 14-bit absolute relocation for conditional branches.
  fixup_ppc_brcond14abs,

  /// A 16-bit fixup corresponding to lo16(_foo) or ha16(_foo) for instrs like
  /// 'li' or 'addis'.
  fixup_ppc_half16,

  /// A 14-bit fixup corresponding to lo16(_foo) with implied 2 zero bits for
  /// instrs like 'std'.
  fixup_ppc_half16ds,

  // A 32-bit fixup corresponding to PC-relative paddis.
  fixup_ppc_pcrel32,

  // A 32-bit fixup corresponding to Non-PC-relative paddis.
  fixup_ppc_imm32,

  // A 34-bit fixup corresponding to PC-relative paddi.
  fixup_ppc_pcrel34,

  // A 34-bit fixup corresponding to Non-PC-relative paddi.
  fixup_ppc_imm34,

  /// Not a true fixup, but ties a symbol to a call to __tls_get_addr for the
  /// TLS general and local dynamic models, or inserts the thread-pointer
  /// register number.
  fixup_ppc_nofixup,

  /// A 16-bit fixup corresponding to lo16(_foo) with implied 3 zero bits for
  /// instrs like 'lxv'. Produces the same relocation as fixup_ppc_half16ds.
  fixup_ppc_half16dq,

  /// A VLE split16a field: the high 5 bits of a 16-bit value in instruction
  /// bits 11:15 and the low 11 bits in bits 21:31, as in e_lis and e_or2i
  /// (VLEPIM Rev. 1, Figure 2-2 and Table 2-2).
  fixup_ppc_vle_split16a,

  /// A VLE split16d field: the high 5 bits in bits 6:10 and the low 11 bits
  /// in bits 21:31, as in e_add2i. and e_cmp16i (VLEPIM Rev. 1, Figure 2-2).
  fixup_ppc_vle_split16d,

  /// The low21 field (bits 11:31) of e_add16i for the VLE small-data
  /// relocations R_PPC_VLE_SDA21 and R_PPC_VLE_SDA21_LO (VLEPIM Rev. 1,
  /// Table 2-2 and Table 2-5).
  fixup_ppc_vle_sda21,

  /// The low21 field (bits 11:31: rA and the displacement or immediate) of a
  /// D-form load, store or addi for R_PPC_EMB_SDA21 (PowerPC EABI v1.0,
  /// Table 4-2; Power.org 32-bit ABI Supplement 1.0 - Embedded, 4.13.6).
  fixup_ppc_emb_sda21,

  /// The PC-relative halfword displacements of the VLE branches: BD8 (bits
  /// 8:15 of a 16-bit instruction), BD15 (bits 16:30) and BD24 (bits 7:30)
  /// (VLEPIM Rev. 1, Figure 2-2 and Table 2-4).
  fixup_ppc_vle_rel8,
  fixup_ppc_vle_rel15,
  fixup_ppc_vle_rel24,

  // Marker
  LastTargetFixupKind,
  NumTargetFixupKinds = LastTargetFixupKind - FirstTargetFixupKind
};
}
}

#endif
