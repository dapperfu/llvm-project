# escape=`
#
# Windows build image for the PowerPC e200/VLE LLVM toolchain installer.
#
# The image holds the build tools only. The LLVM sources are mounted at run
# time and the container writes a self-extracting installer and a zip:
#
#   docker build -t e200-toolchain-win utils\e200-windows
#   docker run --rm --memory 16g --cpus 8 `
#     -v %CD%:C:\src -v e200-build:C:\build -v %CD%\out:C:\out `
#     e200-toolchain-win
#
# See README.md in this directory.
#
# clang, lld and the LLVM tools are compiled with clang-cl and linked with
# lld-link from an LLVM release. The Visual Studio Build Tools are installed
# only for what LLVM does not ship on Windows: the MSVC C++ standard library,
# the C runtime and the Windows SDK (headers, import libraries, rc and mt).

ARG BASE_IMAGE=mcr.microsoft.com/windows/servercore:ltsc2022
FROM ${BASE_IMAGE}

SHELL ["cmd", "/S", "/C"]

# MSVC libraries and the Windows SDK. The bootstrapper always installs the
# current Visual Studio 2022 release, so it has no checksum. Exit code 3010
# means "reboot required", which a container does not need.
RUN curl -fSL -o vs_buildtools.exe https://aka.ms/vs/17/release/vs_buildtools.exe `
    && (start /w vs_buildtools.exe --quiet --wait --norestart --nocache `
          --installPath C:\BuildTools `
          --add Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
          --add Microsoft.VisualStudio.Component.Windows11SDK.22621 `
        || IF "%ERRORLEVEL%"=="3010" EXIT 0) `
    && del /q vs_buildtools.exe

# Pinned tools. Each download is checked against its SHA-256 before use;
# change the version and the checksum together.
ARG LLVM_VERSION=20.1.8
ARG LLVM_SHA256=3197846a2b19063687dd56e93e34cd941e3548d907f23a6131571321bdf9fe7b
ARG CMAKE_VERSION=3.31.10
ARG CMAKE_SHA256=13d1a463d7130df5339baedd63d8ae990aaf385062b2f42f372796143ae94086
ARG NINJA_VERSION=1.12.1
ARG NINJA_SHA256=f550fec705b6d6ff58f2db3c374c2277a37691678d6aba463adcbb129108467a
ARG PYTHON_VERSION=3.12.8
ARG PYTHON_SHA256=71bd44e6b0e91c17558963557e4cdb80b483de9b0a0a9717f06cf896f95ab598
ARG NSIS_VERSION=3.10
ARG NSIS_SHA256=4313d352e0dafd1f22b6517126a655cae3b444fa758d2845eddfbe72f24f7bdd

# Host compiler: clang-cl, lld-link and llvm-lib.
RUN curl -fSL -o llvm.exe https://github.com/llvm/llvm-project/releases/download/llvmorg-%LLVM_VERSION%/LLVM-%LLVM_VERSION%-win64.exe `
    && (certutil -hashfile llvm.exe SHA256 | findstr /i /x %LLVM_SHA256%) `
    && start /w llvm.exe /S /D=C:\LLVM `
    && del /q llvm.exe

# LLVM needs CMake 3.31 or newer.
RUN curl -fSL -o cmake.zip https://github.com/Kitware/CMake/releases/download/v%CMAKE_VERSION%/cmake-%CMAKE_VERSION%-windows-x86_64.zip `
    && (certutil -hashfile cmake.zip SHA256 | findstr /i /x %CMAKE_SHA256%) `
    && tar -xf cmake.zip -C C:\ `
    && ren C:\cmake-%CMAKE_VERSION%-windows-x86_64 cmake `
    && del /q cmake.zip

RUN curl -fSL -o ninja.zip https://github.com/ninja-build/ninja/releases/download/v%NINJA_VERSION%/ninja-win.zip `
    && (certutil -hashfile ninja.zip SHA256 | findstr /i /x %NINJA_SHA256%) `
    && mkdir C:\ninja `
    && tar -xf ninja.zip -C C:\ninja `
    && del /q ninja.zip

# Python runs the LLVM build's generator scripts.
RUN curl -fSL -o python.exe https://www.python.org/ftp/python/%PYTHON_VERSION%/python-%PYTHON_VERSION%-amd64.exe `
    && (certutil -hashfile python.exe SHA256 | findstr /i /x %PYTHON_SHA256%) `
    && start /w python.exe /quiet InstallAllUsers=1 TargetDir=C:\Python `
          Include_doc=0 Include_test=0 Include_tcltk=0 Include_launcher=0 `
    && del /q python.exe

# NSIS writes the self-extracting installer.
RUN curl -fSL -o nsis.exe "https://prdownloads.sourceforge.net/nsis/nsis-%NSIS_VERSION%-setup.exe?download" `
    && (certutil -hashfile nsis.exe SHA256 | findstr /i /x %NSIS_SHA256%) `
    && start /w nsis.exe /S /D=C:\NSIS `
    && del /q nsis.exe

# C:\LLVM\bin is not on PATH: build.ps1 names the host compiler by full path,
# and the clang it builds must never be confused with the host one.
RUN setx /M PATH "C:\cmake\bin;C:\ninja;C:\Python;C:\NSIS;%PATH%"

COPY build.ps1 installer.nsi C:\e200\

VOLUME ["C:\\build", "C:\\out"]

# VsDevCmd puts the MSVC and Windows SDK directories in INCLUDE, LIB and PATH.
# Arguments after the image name go to build.ps1.
ENTRYPOINT ["C:\\BuildTools\\Common7\\Tools\\VsDevCmd.bat", "-no_logo", "-arch=amd64", "-host_arch=amd64", "&&", "powershell.exe", "-NoLogo", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", "C:\\e200\\build.ps1"]
