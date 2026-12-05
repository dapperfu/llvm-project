# Windows installer for the e200/VLE toolchain

A Windows container that builds clang, lld, the LLVM binutils and the
compiler-rt builtins for the PowerPC e200 cores, and packs them as

- `e200-toolchain-<version>-win64-setup.exe`, a self-extracting installer
- `e200-toolchain-<version>-win64.zip`, the same tree as a plain zip

It is the Windows counterpart of `make deb` in the top-level `Makefile`.

## What you need

- A Windows host (Windows 10/11 or Windows Server) with Docker in
  **Windows containers** mode. A Windows image cannot run on Linux.
- About 40 GB of free disk space and 16 GB of memory for the container.

## With make

From the root of the checkout, in a shell that has GNU make (Git Bash,
MSYS2):

```bash
make windows-toolchain
```

This builds the image, runs it and writes the installer and the zip to
`dist/`, named with the LLVM version and the commit, for example
`dist/e200-toolchain-24.0.0-git20261205.abc123def456-win64-setup.exe`.
`WIN_OUT=<dir>` picks another folder; `WIN_MEMORY`, `WIN_CPUS` and
`WIN_BUILD_ARGS` are described in the top-level `Makefile`.
`make windows-toolchain-clean` removes the two files.

The sections below are the same steps by hand.

## Build the image

From the root of the checkout:

```bat
docker build -t e200-toolchain-win utils\e200-windows
```

The image holds the build tools: the Visual Studio 2022 Build Tools (MSVC
libraries and Windows SDK), an LLVM release, CMake, Ninja, Python and NSIS.
The versions of all but the Build Tools are pinned by `ARG`s in the
`Dockerfile`, each with a SHA-256 checksum.

The base image is `mcr.microsoft.com/windows/servercore:ltsc2022`. On a host
whose Windows version does not run that image, pass a matching one, for
example `--build-arg BASE_IMAGE=mcr.microsoft.com/windows/servercore:ltsc2025`.

## Build the installer

```bat
mkdir out
docker run --rm --memory 16g --cpus 8 ^
  -v %CD%:C:\src -v e200-build:C:\build -v %CD%\out:C:\out ^
  e200-toolchain-win
```

- `C:\src` is the llvm-project checkout. Nothing is written to it.
- `C:\build` is the build tree. The named volume `e200-build` keeps it, so a
  second run only rebuilds what changed. Remove it with
  `docker volume rm e200-build`.
- `C:\out` receives the installer and the zip.
- `--memory` and `--cpus` matter: with Hyper-V isolation, the default on
  Windows 10/11, a container otherwise gets 1 GB and two processors, which
  is too little to link clang.

The version in the file names is the LLVM version of the checkout. To set
another, add for example `-e E200_VERSION=24.0.0-git20261205` before the
image name. Arguments after the image name go to `build.ps1`:
`-CMakeArgs -DLLVM_PARALLEL_LINK_JOBS=2` adds an option to the LLVM
configure step.

## How clang is built

clang is built with clang: the host compiler is `clang-cl` from the LLVM
release in the image, the linker is `lld-link` and the librarian is
`llvm-lib`. The Build Tools supply only what LLVM does not ship on Windows:
the MSVC C++ standard library, the C runtime, the Windows SDK and its `rc`
and `mt` tools. The C runtime is linked statically, so the installed tools
need no Visual C++ redistributable.

The compiler-rt builtins of the e200 multilib variants are then built with
the new clang. The variants are read from
[`plans/tools/build_e200_runtimes.sh`](../../plans/tools/build_e200_runtimes.sh),
so Linux and Windows packages hold the same set.

## The installer

The installer asks for a folder and unpacks the toolchain there. The default
is `C:\e200-toolchain`. It makes no other change to the system: no registry
keys, no `PATH` entry, no uninstaller. Delete the folder to remove the
toolchain.

Unattended, with `/D` as the last argument and without quotes:

```bat
e200-toolchain-24.0.0-win64-setup.exe /S /D=C:\e200-toolchain
```

Every tool in `bin` has the `powerpc-unknown-eabi-` prefix, as in the Debian
package, so the folder can be added to `PATH` without hiding another LLVM:

```bat
C:\e200-toolchain\bin\powerpc-unknown-eabi-clang -mcpu=e200z4251n3 -Os -c main.c
```

Unlike the Debian package there is no second tree with the plain tool names
in `lib\llvm`: a zip cannot hold links, so the tools themselves are renamed.

## Files

- `Dockerfile`: the build image.
- `build.ps1`: runs in the container; builds, checks and packs the toolchain.
- `installer.nsi`: the NSIS script of the self-extracting installer.
