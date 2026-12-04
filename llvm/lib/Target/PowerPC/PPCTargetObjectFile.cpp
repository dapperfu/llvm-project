//===-- PPCTargetObjectFile.cpp - PPC Object Info -------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "PPCTargetObjectFile.h"
#include "MCTargetDesc/PPCMCAsmInfo.h"
#include "MCTargetDesc/PPCMCTargetDesc.h"
#include "llvm/CodeGen/TargetSubtargetInfo.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/GlobalVariable.h"
#include "llvm/IR/Metadata.h"
#include "llvm/IR/Module.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/MCSectionELF.h"
#include "llvm/Support/CommandLine.h"

using namespace llvm;

static cl::opt<unsigned> SmallDataLimitOpt(
    "ppc-small-data-limit", cl::Hidden,
    cl::desc("Put 32-bit EABI globals of at most this many bytes in the small "
             "data areas (overrides the SmallDataLimit module flag)"));

void PPC64LinuxTargetObjectFile::initialize(MCContext &Ctx,
                                            const TargetMachine &TM,
                                            const Module &M) {
  TargetLoweringObjectFileELF::initialize(Ctx, TM, M);
  // clang -msdata=eabi -G N records N as the SmallDataLimit module flag.
  SmallDataLimit = 0;
  if (auto *Limit = mdconst::extract_or_null<ConstantInt>(
          M.getModuleFlag("SmallDataLimit")))
    SmallDataLimit = Limit->getZExtValue();
  if (SmallDataLimitOpt.getNumOccurrences())
    SmallDataLimit = SmallDataLimitOpt;
  if (!TM.getTargetTriple().isPPC32() || TM.isPositionIndependent())
    SmallDataLimit = 0;
}

// The small data areas of the 32-bit PowerPC EABI (Power Architecture 32-bit
// ABI Supplement 1.0 Embedded, 4.8): writable data in .sdata and .sbss,
// addressed from r13 = _SDA_BASE_, and read-only data in .sdata2, from r2 =
// _SDA2_BASE_. As with GCC's -msdata=eabi, every unit of a program must use
// the same limit: a declaration of a small object is assumed to be defined
// in one of these sections.
bool PPC64LinuxTargetObjectFile::isGlobalInSmallSection(
    const GlobalObject *GO, const TargetMachine &TM) const {
  const auto *GV = dyn_cast<GlobalVariable>(GO);
  if (!SmallDataLimit || !GV || GV->isThreadLocal())
    return false;
  if (GV->hasSection()) {
    StringRef Section = GV->getSection();
    return Section == ".sdata" || Section == ".sbss" ||
           Section == ".sdata2" || Section.starts_with(".sdata.") ||
           Section.starts_with(".sbss.") || Section.starts_with(".sdata2.");
  }
  if (GV->hasCommonLinkage())
    return false;
  Type *Ty = GV->getValueType();
  if (!Ty->isSized())
    return false;
  uint64_t Size = GV->getDataLayout().getTypeAllocSize(Ty);
  return Size > 0 && Size <= SmallDataLimit;
}

MCSection *PPC64LinuxTargetObjectFile::SelectSectionForGlobal(
    const GlobalObject *GO, SectionKind Kind, const TargetMachine &TM) const {
  // Here override ReadOnlySection to DataRelROSection for PPC64 SVR4 ABI
  // when we have a constant that contains global relocations.  This is
  // necessary because of this ABI's handling of pointers to functions in
  // a shared library.  The address of a function is actually the address
  // of a function descriptor, which resides in the .opd section.  Generated
  // code uses the descriptor directly rather than going via the GOT as some
  // other ABIs do, which means that initialized function pointers must
  // reference the descriptor.  The linker must convert copy relocs of
  // pointers to functions in shared libraries into dynamic relocations,
  // because of an ordering problem with initialization of copy relocs and
  // PLT entries.  The dynamic relocation will be initialized by the dynamic
  // linker, so we must use DataRelROSection instead of ReadOnlySection.
  // For more information, see the description of ELIMINATE_COPY_RELOCS in
  // GNU ld.
  if (Kind.isReadOnly()) {
    const auto *GVar = dyn_cast<GlobalVariable>(GO);

    if (GVar && GVar->isConstant() &&
        GVar->getInitializer()->needsDynamicRelocation())
      Kind = SectionKind::getReadOnlyWithRel();
  }

  if (isGlobalInSmallSection(GO, TM) && !GO->hasSection()) {
    StringRef Base = Kind.isBSS()        ? ".sbss"
                     : Kind.isReadOnly() ? ".sdata2"
                                         : ".sdata";
    unsigned Type = Kind.isBSS() ? ELF::SHT_NOBITS : ELF::SHT_PROGBITS;
    unsigned Flags = ELF::SHF_ALLOC | (Kind.isReadOnly() ? 0 : ELF::SHF_WRITE);
    if (TM.getDataSections())
      return getContext().getELFSection(Base + "." + GO->getName(), Type,
                                        Flags);
    return getContext().getELFSection(Base, Type, Flags);
  }

  // A section holds either VLE or non-VLE code, never both (VLE Programming
  // Interface Manual, Rev. 1, 2.2.2: SHF_PPC_VLE marks the whole section).
  // A function whose VLE mode differs from the module's default, such as one
  // with __attribute__((target("vle"))) or target("no-vle"), gets a section
  // of its own, as with -ffunction-sections.
  if (const auto *F = dyn_cast<Function>(GO); F && Kind.isText()) {
    bool DefaultVLE = TM.getMCSubtargetInfo().hasFeature(PPC::FeatureVLE);
    bool FunctionVLE = TM.getSubtargetImpl(*F)->hasFeature(PPC::FeatureVLE);
    if (DefaultVLE != FunctionVLE)
      return getUniqueSectionForFunction(*F, TM);
  }

  return TargetLoweringObjectFileELF::SelectSectionForGlobal(GO, Kind, TM);
}

const MCExpr *PPC64LinuxTargetObjectFile::
getDebugThreadLocalSymbol(const MCSymbol *Sym) const {
  const MCExpr *Expr =
      MCSymbolRefExpr::create(Sym, PPC::S_DTPREL, getContext());
  return MCBinaryExpr::createAdd(Expr,
                                 MCConstantExpr::create(0x8000, getContext()),
                                 getContext());
}

