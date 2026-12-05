; Self-extracting installer for the PowerPC e200/VLE LLVM toolchain.
;
; It asks for a folder, C:\e200-toolchain unless the user picks another, and
; unpacks the toolchain there. Nothing else is changed: no registry keys, no
; PATH entry, no uninstaller. Delete the folder to remove the toolchain.
;
; Unattended:  e200-toolchain-<version>-win64-setup.exe /S /D=C:\some\folder
; (/D must be the last argument and is not quoted, even with spaces.)
;
; build.ps1 runs:
;   makensis /DVERSION=<version> /DSTAGE=<toolchain tree> /DOUTFILE=<exe> installer.nsi

!ifndef VERSION
  !error "pass /DVERSION=<version>"
!endif
!ifndef STAGE
  !error "pass /DSTAGE=<directory holding bin and lib>"
!endif
!ifndef OUTFILE
  !error "pass /DOUTFILE=<installer to write>"
!endif

Unicode true
SetCompressor /SOLID lzma
SetCompressorDictSize 64

!include "MUI2.nsh"

Name "e200 toolchain ${VERSION}"
OutFile "${OUTFILE}"
; No trailing backslash: a folder chosen with Browse gets \e200-toolchain
; appended, so the files never land loose in, say, C:\Tools.
InstallDir "C:\e200-toolchain"
; A user may create a folder in C:\. For a protected folder such as
; Program Files, start the installer with "Run as administrator".
RequestExecutionLevel user
ShowInstDetails show

!define MUI_DIRECTORYPAGE_TEXT_TOP "The PowerPC e200/VLE LLVM toolchain (clang, lld, the LLVM binutils and the compiler-rt builtins) will be unpacked into the folder below. The tools are in its bin folder, named powerpc-unknown-eabi-clang.exe, powerpc-unknown-eabi-ld.lld.exe and so on."
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

Section "Toolchain"
  SetOutPath "$INSTDIR"
  File /r "${STAGE}\*.*"
SectionEnd
