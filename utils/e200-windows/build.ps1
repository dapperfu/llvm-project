# Build the PowerPC e200/VLE LLVM toolchain for Windows and package it.
#
# This is the entry point of the image built from the Dockerfile next to it
# and runs inside the Visual Studio developer environment. It is the Windows
# counterpart of "make deb" in the top-level Makefile:
#
#   1. build clang, lld and the LLVM binutils with clang-cl and lld-link
#   2. build the compiler-rt builtins for each e200 multilib variant with the
#      clang from step 1
#   3. give every tool the target triple as a prefix, as in the Debian package
#      (powerpc-unknown-eabi-clang.exe, powerpc-unknown-eabi-ld.lld.exe, ...),
#      so the bin folder can be put in PATH without hiding another LLVM
#   4. write <Out>\e200-toolchain-<version>-win64.zip and the self-extracting
#      <Out>\e200-toolchain-<version>-win64-setup.exe
#
# Written for Windows PowerShell 5.1, which is what Server Core ships.

param(
  # llvm-project checkout (mounted; nothing is written to it).
  [string]$Source = 'C:\src',
  # Build tree. Mount a volume here to keep it between runs.
  [string]$Build = 'C:\build',
  # Where the zip and the installer go.
  [string]$Out = 'C:\out',
  # Version in the file names and the installer title. Default: the LLVM
  # version of the checkout.
  [string]$Version = $env:E200_VERSION,
  # LLVM release that provides the host compiler.
  [string]$HostLLVM = 'C:\LLVM',
  # Extra arguments for the LLVM configure step.
  [string[]]$CMakeArgs = @()
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2

# Run a program and stop the script when it fails.
function Invoke-Tool {
  $exe = $args[0]
  $rest = @($args | Select-Object -Skip 1)
  Write-Host "> $exe $($rest -join ' ')"
  & $exe @rest
  if ($LASTEXITCODE -ne 0) { throw "$exe failed with exit code $LASTEXITCODE" }
}

# CMake wants forward slashes.
function ConvertTo-CMakePath([string]$Path) { $Path -replace '\\', '/' }

if (-not (Test-Path "$Source\llvm\CMakeLists.txt")) {
  throw "No llvm-project checkout at $Source. Mount it with -v <checkout>:C:\src."
}
if (-not $Version) {
  $text = Get-Content -Raw "$Source\cmake\Modules\LLVMVersion.cmake"
  $parts = foreach ($field in 'MAJOR', 'MINOR', 'PATCH') {
    if ($text -notmatch "set\(LLVM_VERSION_$field (\d+)\)") {
      throw "LLVM_VERSION_$field not found in LLVMVersion.cmake"
    }
    $Matches[1]
  }
  $Version = $parts -join '.'
}

$src = ConvertTo-CMakePath $Source
$llvmBuild = ConvertTo-CMakePath "$Build\llvm"
$rtBuild = ConvertTo-CMakePath "$Build\e200-rt"
# The folder name inside the zip, and the installer's default folder name.
$stage = "$Build\stage\e200-toolchain"
$hostBin = ConvertTo-CMakePath "$HostLLVM\bin"
# Default target of the tools and the prefix of their names in bin: keep in
# step with DEB_TRIPLE in the top-level Makefile.
$triple = 'powerpc-unknown-eabi'

# The same tools as the Debian package: keep in step with DEB_COMPONENTS in
# the top-level Makefile.
$components = @(
  'clang', 'clang-resource-headers', 'lld',
  'llvm-ar', 'llvm-ranlib', 'llvm-nm', 'llvm-objdump', 'llvm-objcopy',
  'llvm-strip', 'llvm-size', 'llvm-readobj', 'llvm-readelf', 'llvm-strings',
  'llvm-cxxfilt', 'llvm-symbolizer', 'llvm-addr2line', 'llvm-dwarfdump',
  'llvm-mc', 'llc', 'opt'
)

# --- 1. clang, lld and the LLVM tools, built with clang ---------------------
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
$configure = @(
  '-G', 'Ninja', '-S', "$src/llvm", '-B', $llvmBuild,
  '-DCMAKE_BUILD_TYPE=Release',
  "-DCMAKE_C_COMPILER=$hostBin/clang-cl.exe",
  "-DCMAKE_CXX_COMPILER=$hostBin/clang-cl.exe",
  "-DCMAKE_LINKER=$hostBin/lld-link.exe",
  "-DCMAKE_AR=$hostBin/llvm-lib.exe",
  '-DLLVM_ENABLE_LLD=ON',
  # Static C runtime: the installed tools need no Visual C++ redistributable.
  '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded',
  "-DCMAKE_INSTALL_PREFIX=$(ConvertTo-CMakePath $stage)",
  '-DLLVM_ENABLE_PROJECTS=clang;lld',
  '-DLLVM_TARGETS_TO_BUILD=PowerPC',
  "-DLLVM_DEFAULT_TARGET_TRIPLE=$triple",
  '-DLLVM_ENABLE_ASSERTIONS=OFF',
  '-DLLVM_INSTALL_TOOLCHAIN_ONLY=OFF',
  "-DLLVM_DISTRIBUTION_COMPONENTS=$($components -join ';')",
  '-DLLVM_INCLUDE_TESTS=OFF', '-DLLVM_INCLUDE_EXAMPLES=OFF',
  '-DLLVM_INCLUDE_BENCHMARKS=OFF', '-DLLVM_INCLUDE_DOCS=OFF',
  '-DLLVM_ENABLE_BINDINGS=OFF', '-DLLVM_ENABLE_PLUGINS=OFF',
  '-DCLANG_PLUGIN_SUPPORT=OFF',
  '-DLLVM_ENABLE_LIBXML2=OFF', '-DLLVM_ENABLE_LIBEDIT=OFF',
  '-DLLVM_ENABLE_LIBPFM=OFF',
  # Not in the image; off so the result does not depend on what is found.
  '-DLLVM_ENABLE_ZLIB=OFF', '-DLLVM_ENABLE_ZSTD=OFF'
) + $CMakeArgs
Invoke-Tool cmake @configure
Invoke-Tool ninja -C $llvmBuild distribution
Invoke-Tool ninja -C $llvmBuild install-distribution

# --- 2. compiler-rt builtins for each e200 multilib variant -----------------
# The variant table lives in plans/tools/build_e200_runtimes.sh, which does
# this step on Linux. Columns: name, cpu, vle (yes/no), float ABI (soft/hard).
$script = Get-Content -Raw "$Source\plans\tools\build_e200_runtimes.sh"
if ($script -notmatch '(?s)\nVARIANTS="(.*?)"') {
  throw 'VARIANTS table not found in plans/tools/build_e200_runtimes.sh'
}
$variants = @($Matches[1] -split "`r?`n" | Where-Object { $_.Trim() } |
  ForEach-Object { , @($_.Trim() -split '\s+') })
if ($variants.Count -eq 0) { throw 'VARIANTS table is empty' }

$bin = "$llvmBuild/bin"
$runtimes = "$stage\lib\clang-runtimes"
$yaml = @('# Generated by utils/e200-windows/build.ps1.', 'MultilibVersion: 1.0', 'Variants:')
foreach ($v in $variants) {
  if ($v.Count -ne 4) { throw "Bad VARIANTS row: $($v -join ' ')" }
  $name, $cpu, $vle, $float = $v
  $flags = "-mcpu=$cpu"
  if ($vle -eq 'yes') { $flags += ' -mvle' }
  if ($float -eq 'soft') { $flags += ' -msoft-float' }
  $dir = "$rtBuild/$name"
  Invoke-Tool cmake -G Ninja -S "$src/compiler-rt/lib/builtins" -B $dir `
    '-DCMAKE_BUILD_TYPE=Release' `
    "-DCMAKE_C_COMPILER=$bin/clang.exe" "-DCMAKE_ASM_COMPILER=$bin/clang.exe" `
    "-DCMAKE_AR=$bin/llvm-ar.exe" "-DCMAKE_RANLIB=$bin/llvm-ranlib.exe" `
    "-DCMAKE_NM=$bin/llvm-nm.exe" `
    "-DCMAKE_C_COMPILER_TARGET=$triple" "-DCMAKE_ASM_COMPILER_TARGET=$triple" `
    "-DCMAKE_C_FLAGS=$flags" "-DCMAKE_ASM_FLAGS=$flags" `
    '-DCMAKE_SYSTEM_NAME=Generic' '-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY' `
    '-DCOMPILER_RT_BAREMETAL_BUILD=ON' '-DCOMPILER_RT_DEFAULT_TARGET_ONLY=ON' `
    '-DCOMPILER_RT_BUILTINS_ENABLE_PIC=OFF' `
    "-DLLVM_CMAKE_DIR=$llvmBuild/lib/cmake/llvm"
  Invoke-Tool ninja -C $dir
  New-Item -ItemType Directory -Force "$runtimes\$name\lib" | Out-Null
  Copy-Item "$dir/lib/generic/libclang_rt.builtins-powerpc.a" `
    "$runtimes\$name\lib\libclang_rt.builtins.a"

  $vleFlag = if ($vle -eq 'yes') { '-mvle' } else { '-mno-vle' }
  $yaml += "- Dir: $name"
  $yaml += "  Flags: [--target=powerpc-unknown-unknown-eabi, -mcpu=$cpu, $vleFlag, -m$float-float]"
  Write-Host "built $name ($flags)"
}
# Written last, and only in the staged tree: the clang that built the
# variants is the one in the build tree, which must not see a multilib.yaml.
# UTF-8 without a byte order mark, LF line ends.
[IO.File]::WriteAllText("$runtimes\multilib.yaml", ($yaml -join "`n") + "`n")
Copy-Item "$Source\LICENSE.TXT" "$stage\LICENSE.TXT"

# --- 3. <triple>-<tool>.exe ---------------------------------------------------
# Windows has no links that survive a zip, so the tools are renamed instead of
# linked from a second directory. clang finds <triple>-ld.lld.exe next to
# itself, and lld and the binutils take their mode from the end of the name.
Get-ChildItem "$stage\bin" -Filter *.exe | ForEach-Object {
  Rename-Item $_.FullName "$triple-$($_.Name)"
}

# --- 4. check the staged tree, then package it -------------------------------
$clang = "$stage\bin\$triple-clang.exe"
Invoke-Tool $clang --version
Invoke-Tool $clang -print-multi-lib
$probe = "$Build\probe.c"
[IO.File]::WriteAllText($probe, "long long mul(long long a, long long b) { return a * b; }`nint _start(void) { return (int)mul(3, 4); }`n")
foreach ($v in $variants) {
  $name, $cpu, $vle, $float = $v
  $flags = @("-mcpu=$cpu")
  if ($vle -eq 'yes') { $flags += '-mvle' }
  if ($float -eq 'soft') { $flags += '-msoft-float' }
  # Each variant must compile and link (clang has to find the renamed
  # ld.lld), and must resolve to its own builtins library.
  Invoke-Tool $clang @flags -Os -nostartfiles -nodefaultlibs $probe -o "$Build\probe.elf"
  $lib = & $clang @flags -print-libgcc-file-name
  if ($LASTEXITCODE -ne 0 -or -not (Test-Path $lib) -or
      (Split-Path -Leaf (Split-Path (Split-Path $lib))) -ne $name) {
    throw "clang $($flags -join ' ') does not select the $name builtins: $lib"
  }
}

New-Item -ItemType Directory -Force $Out | Out-Null
$base = "$Out\e200-toolchain-$Version-win64"
foreach ($f in "$base.zip", "$base-setup.exe") {
  if (Test-Path $f) { Remove-Item -Force $f }
}
Push-Location (Split-Path $stage)
try {
  Invoke-Tool cmake -E tar cf "$base.zip" --format=zip (Split-Path -Leaf $stage)
} finally {
  Pop-Location
}
Invoke-Tool makensis /V2 "/DVERSION=$Version" "/DSTAGE=$stage" `
  "/DOUTFILE=$base-setup.exe" "$PSScriptRoot\installer.nsi"

Get-Item "$base.zip", "$base-setup.exe" | ForEach-Object {
  Write-Host ("wrote {0} ({1:N0} MB)" -f $_.FullName, ($_.Length / 1MB))
}
