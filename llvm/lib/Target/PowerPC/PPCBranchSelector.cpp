//===-- PPCBranchSelector.cpp - Emit long conditional branches ------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// This file contains a pass that scans a machine function to determine which
// conditional branches need more than 16 bits of displacement to reach their
// target basic block.  It does this in two passes; a calculation of basic block
// positions pass, and a branch pseudo op to machine branch opcode pass.  This
// pass should be run last, just before the assembly printer.
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/PPCPredicates.h"
#include "PPC.h"
#include "PPCInstrInfo.h"
#include "PPCSubtarget.h"
#include "llvm/ADT/Statistic.h"
#include "llvm/CodeGen/MachineFunctionPass.h"
#include "llvm/CodeGen/MachineRegisterInfo.h"
#include "llvm/CodeGen/TargetSubtargetInfo.h"
#include "llvm/Support/MathExtras.h"
#include "llvm/Target/TargetMachine.h"
#include <algorithm>
using namespace llvm;

#define DEBUG_TYPE "ppc-branch-select"

STATISTIC(NumExpanded, "Number of branches expanded to long format");
STATISTIC(NumVLEShort, "Number of VLE branches using the 16-bit BD8 form");
STATISTIC(NumPrefixed, "Number of prefixed instructions");
STATISTIC(NumPrefixedAligned,
          "Number of prefixed instructions that have been aligned");

namespace {
  struct PPCBSel : public MachineFunctionPass {
    static char ID;
    PPCBSel() : MachineFunctionPass(ID) {}

    // The sizes of the basic blocks in the function (the first
    // element of the pair); the second element of the pair is the amount of the
    // size that is due to potential padding.
    std::vector<std::pair<unsigned, unsigned>> BlockSizes;

    // The first block number which has imprecise instruction address.
    int FirstImpreciseBlock = -1;

    unsigned GetAlignmentAdjustment(MachineBasicBlock &MBB, unsigned Offset);
    unsigned ComputeBlockSizes(MachineFunction &Fn);
    void modifyAdjustment(MachineFunction &Fn);
    int computeBranchSize(MachineFunction &Fn,
                          const MachineBasicBlock *Src,
                          const MachineBasicBlock *Dest,
                          unsigned BrOffset);
    bool reachesBD8(MachineFunction &Fn, const MachineBasicBlock *Src,
                    const MachineBasicBlock *Dest, unsigned BrOffset);
    bool shrinkVLEBranches(MachineFunction &Fn, const PPCInstrInfo *TII);
    bool widenVLEBranches(MachineFunction &Fn, const PPCInstrInfo *TII);

    bool runOnMachineFunction(MachineFunction &Fn) override;

    MachineFunctionProperties getRequiredProperties() const override {
      return MachineFunctionProperties().setNoVRegs();
    }

    StringRef getPassName() const override { return "PowerPC Branch Selector"; }
  };
  char PPCBSel::ID = 0;
}

INITIALIZE_PASS(PPCBSel, "ppc-branch-select", "PowerPC Branch Selector",
                false, false)

/// createPPCBranchSelectionPass - returns an instance of the Branch Selection
/// Pass
///
FunctionPass *llvm::createPPCBranchSelectionPass() {
  return new PPCBSel();
}

/// In order to make MBB aligned, we need to add an adjustment value to the
/// original Offset.
unsigned PPCBSel::GetAlignmentAdjustment(MachineBasicBlock &MBB,
                                         unsigned Offset) {
  const Align Alignment = MBB.getAlignment();
  if (Alignment == Align(1))
    return 0;

  const Align ParentAlign = MBB.getParent()->getAlignment();

  if (Alignment <= ParentAlign)
    return offsetToAlignment(Offset, Alignment);

  // The alignment of this MBB is larger than the function's alignment, so we
  // can't tell whether or not it will insert nops. Assume that it will.
  if (FirstImpreciseBlock < 0)
    FirstImpreciseBlock = MBB.getNumber();
  return Alignment.value() + offsetToAlignment(Offset, Alignment);
}

/// We need to be careful about the offset of the first block in the function
/// because it might not have the function's alignment. This happens because,
/// under the ELFv2 ABI, for functions which require a TOC pointer, we add a
/// two-instruction sequence to the start of the function.
/// Note: This needs to be synchronized with the check in
/// PPCLinuxAsmPrinter::EmitFunctionBodyStart.
static inline unsigned GetInitialOffset(MachineFunction &Fn) {
  unsigned InitialOffset = 0;
  if (Fn.getSubtarget<PPCSubtarget>().isELFv2ABI() &&
      !Fn.getRegInfo().use_empty(PPC::X2))
    InitialOffset = 8;
  return InitialOffset;
}

/// Measure each MBB and compute a size for the entire function.
unsigned PPCBSel::ComputeBlockSizes(MachineFunction &Fn) {
  const PPCInstrInfo *TII =
      static_cast<const PPCInstrInfo *>(Fn.getSubtarget().getInstrInfo());
  unsigned FuncSize = GetInitialOffset(Fn);

  for (MachineBasicBlock &MBB : Fn) {
    // The end of the previous block may have extra nops if this block has an
    // alignment requirement.
    if (MBB.getNumber() > 0) {
      unsigned AlignExtra = GetAlignmentAdjustment(MBB, FuncSize);

      auto &BS = BlockSizes[MBB.getNumber()-1];
      BS.first += AlignExtra;
      BS.second = AlignExtra;

      FuncSize += AlignExtra;
    }

    unsigned BlockSize = 0;
    unsigned UnalignedBytesRemaining = 0;
    for (MachineInstr &MI : MBB) {
      unsigned MINumBytes = TII->getInstSizeInBytes(MI);
      if (MI.isInlineAsm() && (FirstImpreciseBlock < 0))
        FirstImpreciseBlock = MBB.getNumber();
      if (TII->isPrefixed(MI.getOpcode())) {
        NumPrefixed++;

        // All 8 byte instructions may require alignment. Each 8 byte
        // instruction may be aligned by another 4 bytes.
        // This means that an 8 byte instruction may require 12 bytes
        // (8 for the instruction itself and 4 for the alignment nop).
        // This will happen if an 8 byte instruction can be aligned to 64 bytes
        // by only adding a 4 byte nop.
        // We don't know the alignment at this point in the code so we have to
        // adopt a more pessimistic approach. If an instruction may need
        // alignment we assume that it does need alignment and add 4 bytes to
        // it. As a result we may end up with more long branches than before
        // but we are in the safe position where if we need a long branch we
        // have one.
        // The if statement checks to make sure that two 8 byte instructions
        // are at least 64 bytes away from each other. It is not possible for
        // two instructions that both need alignment to be within 64 bytes of
        // each other.
        if (!UnalignedBytesRemaining) {
          BlockSize += 4;
          UnalignedBytesRemaining = 60;
          NumPrefixedAligned++;
        }
      }
      UnalignedBytesRemaining -= std::min(UnalignedBytesRemaining, MINumBytes);
      BlockSize += MINumBytes;
    }

    BlockSizes[MBB.getNumber()].first = BlockSize;
    FuncSize += BlockSize;
  }

  return FuncSize;
}

/// Modify the basic block align adjustment.
void PPCBSel::modifyAdjustment(MachineFunction &Fn) {
  unsigned Offset = GetInitialOffset(Fn);
  for (MachineBasicBlock &MBB : Fn) {
    if (MBB.getNumber() > 0) {
      auto &BS = BlockSizes[MBB.getNumber()-1];
      BS.first -= BS.second;
      Offset -= BS.second;

      unsigned AlignExtra = GetAlignmentAdjustment(MBB, Offset);

      BS.first += AlignExtra;
      BS.second = AlignExtra;

      Offset += AlignExtra;
    }

    Offset += BlockSizes[MBB.getNumber()].first;
  }
}

/// Determine the offset from the branch in Src block to the Dest block.
/// BrOffset is the offset of the branch instruction inside Src block.
int PPCBSel::computeBranchSize(MachineFunction &Fn,
                               const MachineBasicBlock *Src,
                               const MachineBasicBlock *Dest,
                               unsigned BrOffset) {
  int BranchSize;
  Align MaxAlign = Align(4);
  bool NeedExtraAdjustment = false;
  if (Dest->getNumber() <= Src->getNumber()) {
    // If this is a backwards branch, the delta is the offset from the
    // start of this block to this branch, plus the sizes of all blocks
    // from this block to the dest.
    BranchSize = BrOffset;
    MaxAlign = std::max(MaxAlign, Src->getAlignment());

    int DestBlock = Dest->getNumber();
    BranchSize += BlockSizes[DestBlock].first;
    for (unsigned i = DestBlock+1, e = Src->getNumber(); i < e; ++i) {
      BranchSize += BlockSizes[i].first;
      MaxAlign = std::max(MaxAlign, Fn.getBlockNumbered(i)->getAlignment());
    }

    NeedExtraAdjustment = (FirstImpreciseBlock >= 0) &&
                          (DestBlock >= FirstImpreciseBlock);
  } else {
    // Otherwise, add the size of the blocks between this block and the
    // dest to the number of bytes left in this block.
    unsigned StartBlock = Src->getNumber();
    BranchSize = BlockSizes[StartBlock].first - BrOffset;

    MaxAlign = std::max(MaxAlign, Dest->getAlignment());
    for (unsigned i = StartBlock+1, e = Dest->getNumber(); i != e; ++i) {
      BranchSize += BlockSizes[i].first;
      MaxAlign = std::max(MaxAlign, Fn.getBlockNumbered(i)->getAlignment());
    }

    NeedExtraAdjustment = (FirstImpreciseBlock >= 0) &&
                          (Src->getNumber() >= FirstImpreciseBlock);
  }

  // We tend to over estimate code size due to large alignment and
  // inline assembly. Usually it causes larger computed branch offset.
  // But sometimes it may also causes smaller computed branch offset
  // than actual branch offset. If the offset is close to the limit of
  // encoding, it may cause problem at run time.
  // Following is a simplified example.
  //
  //              actual        estimated
  //              address        address
  //    ...
  //   bne Far      100            10c
  //   .p2align 4
  //   Near:        110            110
  //    ...
  //   Far:        8108           8108
  //
  //   Actual offset:    0x8108 - 0x100 = 0x8008
  //   Computed offset:  0x8108 - 0x10c = 0x7ffc
  //
  // This example also shows when we can get the largest gap between
  // estimated offset and actual offset. If there is an aligned block
  // ABB between branch and target, assume its alignment is <align>
  // bits. Now consider the accumulated function size FSIZE till the end
  // of previous block PBB. If the estimated FSIZE is multiple of
  // 2^<align>, we don't need any padding for the estimated address of
  // ABB. If actual FSIZE at the end of PBB is 4 bytes more than
  // multiple of 2^<align>, then we need (2^<align> - 4) bytes of
  // padding. It also means the actual branch offset is (2^<align> - 4)
  // larger than computed offset. Other actual FSIZE needs less padding
  // bytes, so causes smaller gap between actual and computed offset.
  //
  // On the other hand, if the inline asm or large alignment occurs
  // between the branch block and destination block, the estimated address
  // can be <delta> larger than actual address. If padding bytes are
  // needed for a later aligned block, the actual number of padding bytes
  // is at most <delta> more than estimated padding bytes. So the actual
  // aligned block address is less than or equal to the estimated aligned
  // block address. So the actual branch offset is less than or equal to
  // computed branch offset.
  //
  // The computed offset is at most ((1 << alignment) - 4) bytes smaller
  // than actual offset. So we add this number to the offset for safety.
  if (NeedExtraAdjustment)
    BranchSize += MaxAlign.value() - 4;

  return BranchSize;
}

// VLE has 16-bit branches with an 8-bit displacement in halfwords, BD8: se_b
// and se_bc, which tests one bit of CR0 (VLEPEM 2.3.2, Table A-1 and ch. 3).
// The target is CIA + EXTS(BD8 || 0b0), so a BD8 branch reaches 256 bytes
// back and 254 bytes forward.
//
// Branches are made short only when they reach under a bound that never
// grows while other branches shrink: the code bytes between branch and target
// plus, for each aligned block in between, the largest padding its alignment
// can need (VLE instructions are halfword aligned, so A - 2 bytes). Shrinking
// can move an aligned block's padding, but never past that bound. Branches
// that grow afterwards (long-branch expansion in large functions) are checked
// again with the same bound by widenVLEBranches.
static unsigned maxPaddingBefore(const MachineBasicBlock &MBB) {
  uint64_t A = MBB.getAlignment().value();
  return A > 2 ? A - 2 : 0;
}

bool PPCBSel::reachesBD8(MachineFunction &Fn, const MachineBasicBlock *Src,
                         const MachineBasicBlock *Dest, unsigned BrOffset) {
  auto CodeSize = [&](unsigned N) {
    return BlockSizes[N].first - BlockSizes[N].second;
  };
  unsigned S = Src->getNumber(), D = Dest->getNumber();
  uint64_t Dist;
  if (D <= S) {
    Dist = BrOffset;
    for (unsigned N = D; N < S; ++N)
      Dist += CodeSize(N) + maxPaddingBefore(*Fn.getBlockNumbered(N + 1));
    return Dist <= 256;
  }
  Dist = CodeSize(S) - BrOffset;
  for (unsigned N = S + 1; N <= D; ++N)
    Dist +=
        maxPaddingBefore(*Fn.getBlockNumbered(N)) + (N < D ? CodeSize(N) : 0);
  return Dist <= 254;
}

/// Return the target block of a VLE branch that has a BD8 form, or nullptr:
/// e_b, e_bc on a CR0 field predicate, and e_bc 0 or 1 on a CR0 bit (BO16
/// has no CTR forms; VLEPEM Table 2-6).
static MachineBasicBlock *getBD8Candidate(const MachineInstr &MI) {
  switch (MI.getOpcode()) {
  case PPC::E_B:
    return MI.getOperand(0).isMBB() ? MI.getOperand(0).getMBB() : nullptr;
  case PPC::E_BCC:
    if (MI.getOperand(1).getReg() != PPC::CR0)
      return nullptr;
    return MI.getOperand(2).isMBB() ? MI.getOperand(2).getMBB() : nullptr;
  case PPC::E_BC:
    if (MI.getOperand(0).getImm() > 1 ||
        !PPC::VLECR0BITRCRegClass.contains(MI.getOperand(1).getReg()))
      return nullptr;
    return MI.getOperand(2).isMBB() ? MI.getOperand(2).getMBB() : nullptr;
  default:
    return nullptr;
  }
}

static MachineInstr *replaceBranch(MachineInstr &MI, const MCInstrDesc &Desc,
                                   ArrayRef<MachineOperand> Ops) {
  MachineFunction &MF = *MI.getMF();
  MachineInstr *NewMI =
      MF.CreateMachineInstr(Desc, MI.getDebugLoc(), /*NoImplicit=*/true);
  MI.getParent()->insert(MI, NewMI);
  MachineInstrBuilder MIB(MF, NewMI);
  for (const MachineOperand &MO : Ops)
    MIB.add(MO);
  MI.eraseFromParent();
  return NewMI;
}

bool PPCBSel::shrinkVLEBranches(MachineFunction &Fn, const PPCInstrInfo *TII) {
  bool EverChanged = false;
  bool Changed = true;
  while (Changed) {
    Changed = false;
    for (MachineBasicBlock &MBB : Fn) {
      unsigned Offset = 0;
      for (MachineInstr &MI : make_early_inc_range(MBB)) {
        unsigned Size = TII->getInstSizeInBytes(MI);
        MachineBasicBlock *Dest = getBD8Candidate(MI);
        if (Dest && reachesBD8(Fn, &MBB, Dest, Offset)) {
          if (MI.getOpcode() == PPC::E_B) {
            replaceBranch(MI, TII->get(PPC::SE_B), {MI.getOperand(0)});
          } else {
            // A PPC::Predicate holds the bit within the CR field in bits 5-6
            // and, in bit 3, whether the branch is taken on a set bit.
            static const MCPhysReg CR0Bits[] = {PPC::CR0LT, PPC::CR0GT,
                                                PPC::CR0EQ, PPC::CR0UN};
            unsigned BO;
            Register Bit;
            if (MI.getOpcode() == PPC::E_BCC) {
              unsigned Pred = MI.getOperand(0).getImm();
              BO = (Pred >> 3) & 1;
              Bit = CR0Bits[(Pred >> 5) & 3];
            } else {
              BO = MI.getOperand(0).getImm();
              Bit = MI.getOperand(1).getReg();
            }
            replaceBranch(MI, TII->get(PPC::SE_BC),
                          {MachineOperand::CreateImm(BO),
                           MachineOperand::CreateReg(Bit, /*isDef=*/false),
                           MI.getOperand(2)});
          }
          BlockSizes[MBB.getNumber()].first -= Size - 2;
          Size = 2;
          Changed = true;
          ++NumVLEShort;
        }
        Offset += Size;
      }
    }
    EverChanged |= Changed;
  }
  return EverChanged;
}

bool PPCBSel::widenVLEBranches(MachineFunction &Fn, const PPCInstrInfo *TII) {
  bool Changed = false;
  for (MachineBasicBlock &MBB : Fn) {
    unsigned Offset = 0;
    for (MachineInstr &MI : make_early_inc_range(MBB)) {
      unsigned Size = TII->getInstSizeInBytes(MI);
      unsigned Opc = MI.getOpcode();
      unsigned TargetIdx = Opc == PPC::SE_B ? 0 : 2;
      if ((Opc == PPC::SE_B || Opc == PPC::SE_BC) &&
          MI.getOperand(TargetIdx).isMBB() &&
          !reachesBD8(Fn, &MBB, MI.getOperand(TargetIdx).getMBB(), Offset)) {
        if (Opc == PPC::SE_B)
          replaceBranch(MI, TII->get(PPC::E_B), {MI.getOperand(0)});
        else
          replaceBranch(MI, TII->get(PPC::E_BC),
                        {MI.getOperand(0), MI.getOperand(1), MI.getOperand(2)});
        BlockSizes[MBB.getNumber()].first += 2;
        Size = 4;
        Changed = true;
        --NumVLEShort;
      }
      Offset += Size;
    }
  }
  return Changed;
}

bool PPCBSel::runOnMachineFunction(MachineFunction &Fn) {
  const PPCInstrInfo *TII =
      static_cast<const PPCInstrInfo *>(Fn.getSubtarget().getInstrInfo());
  // Give the blocks of the function a dense, in-order, numbering.
  Fn.RenumberBlocks();
  BlockSizes.resize(Fn.getNumBlockIDs());
  FirstImpreciseBlock = -1;

  // Measure each MBB and compute a size for the entire function.
  unsigned FuncSize = ComputeBlockSizes(Fn);

  // Use the 16-bit VLE branches where they reach.
  bool IsVLE = Fn.getSubtarget<PPCSubtarget>().hasVLE();
  bool EverMadeChange = false;
  if (IsVLE && shrinkVLEBranches(Fn, TII)) {
    modifyAdjustment(Fn);
    EverMadeChange = true;
  }

  // If the entire function is smaller than the displacement of a branch field,
  // we know we don't need to shrink any branches in this function.  This is a
  // common case.
  if (FuncSize < (1 << 15)) {
    BlockSizes.clear();
    return EverMadeChange;
  }

  // For each conditional branch, if the offset to its destination is larger
  // than the offset field allows, transform it into a long branch sequence
  // like this:
  //   short branch:
  //     bCC MBB
  //   long branch:
  //     b!CC $PC+8
  //     b MBB
  //
  bool MadeChange = true;
  while (MadeChange) {
    // Iteratively expand branches until we reach a fixed point.
    MadeChange = false;

    for (MachineFunction::iterator MFI = Fn.begin(), E = Fn.end(); MFI != E;
         ++MFI) {
      MachineBasicBlock &MBB = *MFI;
      unsigned MBBStartOffset = 0;
      for (MachineBasicBlock::iterator I = MBB.begin(), E = MBB.end();
           I != E; ++I) {
        MachineBasicBlock *Dest = nullptr;
        if (I->getOpcode() == PPC::BCC && !I->getOperand(2).isImm())
          Dest = I->getOperand(2).getMBB();
        else if ((I->getOpcode() == PPC::BC || I->getOpcode() == PPC::BCn) &&
                 !I->getOperand(1).isImm())
          Dest = I->getOperand(1).getMBB();
        else if ((I->getOpcode() == PPC::BDNZ8 || I->getOpcode() == PPC::BDNZ ||
                  I->getOpcode() == PPC::BDZ8  || I->getOpcode() == PPC::BDZ) &&
                 !I->getOperand(0).isImm())
          Dest = I->getOperand(0).getMBB();
        else if ((I->getOpcode() == PPC::E_BCC ||
                  I->getOpcode() == PPC::E_BC) &&
                 !I->getOperand(2).isImm())
          Dest = I->getOperand(2).getMBB();

        if (!Dest) {
          MBBStartOffset += TII->getInstSizeInBytes(*I);
          continue;
        }

        // Determine the offset from the current branch to the destination
        // block.
        int BranchSize = computeBranchSize(Fn, &MBB, Dest, MBBStartOffset);

        // If this branch is in range, ignore it.
        if (isInt<16>(BranchSize)) {
          MBBStartOffset += 4;
          continue;
        }

        // Otherwise, we have to expand it to a long branch.
        MachineInstr &OldBranch = *I;
        DebugLoc dl = OldBranch.getDebugLoc();

        if (I->getOpcode() == PPC::BCC) {
          // The BCC operands are:
          // 0. PPC branch predicate
          // 1. CR register
          // 2. Target MBB
          PPC::Predicate Pred = (PPC::Predicate)I->getOperand(0).getImm();
          Register CRReg = I->getOperand(1).getReg();

          // Jump over the uncond branch inst (i.e. $PC+8) on opposite condition.
          BuildMI(MBB, I, dl, TII->get(PPC::BCC))
            .addImm(PPC::InvertPredicate(Pred)).addReg(CRReg).addImm(2);
        } else if (I->getOpcode() == PPC::BC) {
          Register CRBit = I->getOperand(0).getReg();
          BuildMI(MBB, I, dl, TII->get(PPC::BCn)).addReg(CRBit).addImm(2);
        } else if (I->getOpcode() == PPC::BCn) {
          Register CRBit = I->getOperand(0).getReg();
          BuildMI(MBB, I, dl, TII->get(PPC::BC)).addReg(CRBit).addImm(2);
        } else if (I->getOpcode() == PPC::BDNZ) {
          BuildMI(MBB, I, dl, TII->get(PPC::BDZ)).addImm(2);
        } else if (I->getOpcode() == PPC::BDNZ8) {
          BuildMI(MBB, I, dl, TII->get(PPC::BDZ8)).addImm(2);
        } else if (I->getOpcode() == PPC::BDZ) {
          BuildMI(MBB, I, dl, TII->get(PPC::BDNZ)).addImm(2);
        } else if (I->getOpcode() == PPC::BDZ8) {
          BuildMI(MBB, I, dl, TII->get(PPC::BDNZ8)).addImm(2);
        } else if (I->getOpcode() == PPC::E_BCC) {
          // VLE branch immediates count halfwords: skip the e_b below.
          PPC::Predicate Pred = (PPC::Predicate)I->getOperand(0).getImm();
          Register CRReg = I->getOperand(1).getReg();
          BuildMI(MBB, I, dl, TII->get(PPC::E_BCC))
              .addImm(PPC::InvertPredicate(Pred))
              .addReg(CRReg)
              .addImm(4);
        } else if (I->getOpcode() == PPC::E_BC) {
          // BO32 0 and 1 branch if the condition is false or true, 2 and 3
          // decrement CTR and branch if it is nonzero or zero (VLEPEM Table
          // 2-5), so flipping the low bit inverts the branch.
          BuildMI(MBB, I, dl, TII->get(PPC::E_BC))
              .addImm(I->getOperand(0).getImm() ^ 1)
              .add(I->getOperand(1))
              .addImm(4);
        } else {
           llvm_unreachable("Unhandled branch type!");
        }

        // Uncond branch to the real destination.
        bool IsVLE =
            I->getOpcode() == PPC::E_BCC || I->getOpcode() == PPC::E_BC;
        I = BuildMI(MBB, I, dl, TII->get(IsVLE ? PPC::E_B : PPC::B))
                .addMBB(Dest);

        // Remove the old branch from the function.
        OldBranch.eraseFromParent();

        // Remember that this instruction is 8-bytes, increase the size of the
        // block by 4, remember to iterate.
        BlockSizes[MBB.getNumber()].first += 4;
        MBBStartOffset += 8;
        ++NumExpanded;
        MadeChange = true;
      }
    }

    // Long branches move code apart: lengthen the BD8 branches that no
    // longer reach.
    if (IsVLE && widenVLEBranches(Fn, TII))
      MadeChange = true;

    if (MadeChange) {
      // If we're going to iterate again, make sure we've updated our
      // padding-based contributions to the block sizes.
      modifyAdjustment(Fn);
    }

    EverMadeChange |= MadeChange;
  }

  BlockSizes.clear();
  return EverMadeChange;
}
