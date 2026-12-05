# Packaging for the PowerPC e200/VLE LLVM toolchain.
#
#   make deb        build the toolchain and write powerpc-vle-llvm.deb
#   make deb-clean  remove the package and its staging tree (keeps the build)
#   make windows-toolchain        build the Windows installer in a Windows
#                                 container; see "Windows installer" below
#   make windows-toolchain-clean  remove the installer and the zip
#
# The package holds clang, lld, the LLVM binutils and the compiler-rt
# builtins for the e200 cores. It installs to /opt/e200-toolchain and
# puts nothing else on the system except its copyright file, so
# "dpkg -r powerpc-vle-llvm" removes it completely.
#
# The tools in the bin directory of the package carry the target triple as
# a prefix (powerpc-unknown-eabi-clang, powerpc-unknown-eabi-ld.lld,
# powerpc-unknown-eabi-llvm-objdump, ...), so that directory can be put in
# PATH without hiding the clang, lld and llvm-* tools of the system. They
# are links to the LLVM install tree in lib/llvm of the package, whose bin
# directory has the same tools under their plain names; keep that one out
# of PATH.
#
# The tools are linked statically (DEB_STATIC=ON), so the package has no
# dependencies and runs on any Debian based system of the build
# architecture. With DEB_STATIC=OFF only libstdc++ is linked statically and
# the package depends on the C library version of the build host.

DEB_NAME    ?= powerpc-vle-llvm
DEB_PREFIX  ?= /opt/e200-toolchain
# Default target of the tools and the prefix of their names in
# $(DEB_PREFIX)/bin. clang takes its target from this prefix.
DEB_TRIPLE  ?= powerpc-unknown-eabi
# The LLVM install tree, with the tools under their plain names.
DEB_LLVM_DIR ?= $(DEB_PREFIX)/lib/llvm
DEB_BUILD   ?= build-deb
DEB_STATIC  ?= ON
DEB_OUT     ?= $(DEB_NAME).deb
DEB_MAINTAINER ?= $(shell id -un) <$(shell id -un)@$(shell hostname)>
# Extra arguments for the LLVM configure step, e.g.
#   make deb DEB_CMAKE_ARGS="-DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DLLVM_USE_LINKER=lld"
DEB_CMAKE_ARGS ?=

ROOT  := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
BUILD := $(abspath $(DEB_BUILD))
STAGE := $(BUILD)/deb-root
NINJA ?= ninja

# LLVM needs CMake 3.31 or newer. Take the first one that is new enough from
# CMAKE, PATH and ~/.local/share/cmake-*.
CMAKE_MIN := 3.31
CMAKE ?= $(shell for c in cmake $(wildcard $(HOME)/.local/share/cmake-*/bin/cmake); do \
	  v=$$($$c --version 2>/dev/null | sed -n '1s/[^0-9]*//p'); \
	  [ -n "$$v" ] || continue; \
	  if [ "$$(printf '%s\n' $(CMAKE_MIN) $$v | sort -V | head -n1)" = $(CMAKE_MIN) ]; then \
	    command -v $$c; break; fi; done)

# What goes in the package: the compiler, the linker and the binutils.
DEB_COMPONENTS := clang clang-resource-headers lld \
	llvm-ar llvm-ranlib llvm-nm llvm-objdump llvm-objcopy llvm-strip \
	llvm-size llvm-readobj llvm-readelf llvm-strings llvm-cxxfilt \
	llvm-symbolizer llvm-addr2line llvm-dwarfdump llvm-mc llc opt
empty :=
space := $(empty) $(empty)

ifeq ($(DEB_STATIC),ON)
LINK_ARGS := -DLLVM_BUILD_STATIC=ON -DZLIB_USE_STATIC_LIBS=ON \
	-DLLVM_USE_STATIC_ZSTD=ON
DEB_DEPENDS :=
else
LINK_ARGS := -DLLVM_STATIC_LINK_CXX_STDLIB=ON
DEB_DEPENDS := libc6 (>= $(shell getconf GNU_LIBC_VERSION | sed 's/.* //'))
endif

# <llvm version>~git<commit date>.<commit>[.dirty]
LLVM_VERSION := $(shell sed -n 's/^ *set(LLVM_VERSION_\(MAJOR\|MINOR\|PATCH\) \([0-9]*\))/\2/p' \
	$(ROOT)/cmake/Modules/LLVMVersion.cmake | paste -sd.)
GIT_STAMP := $(shell git -C $(ROOT) log -1 --date=format:%Y%m%d --format=%cd.%h 2>/dev/null)
GIT_DIRTY := $(shell git -C $(ROOT) diff --quiet HEAD -- llvm clang lld compiler-rt cmake 2>/dev/null || echo .dirty)
DEB_VERSION ?= $(LLVM_VERSION)$(if $(GIT_STAMP),~git$(GIT_STAMP)$(GIT_DIRTY))
# Expanded only by the deb recipe: there is no dpkg on a Windows host.
DEB_ARCH = $(shell dpkg --print-architecture)

.PHONY: deb deb-clean
deb:
	@[ -n "$(CMAKE)" ] || { echo "make deb: need CMake >= $(CMAKE_MIN); set CMAKE=/path/to/cmake" >&2; exit 1; }
	$(CMAKE) -G Ninja -S $(ROOT)/llvm -B $(BUILD) \
	  -DCMAKE_BUILD_TYPE=Release \
	  -DCMAKE_INSTALL_PREFIX=$(DEB_LLVM_DIR) \
	  -DLLVM_ENABLE_PROJECTS="clang;lld" \
	  -DLLVM_TARGETS_TO_BUILD=PowerPC \
	  -DLLVM_DEFAULT_TARGET_TRIPLE=$(DEB_TRIPLE) \
	  -DLLVM_ENABLE_ASSERTIONS=OFF \
	  -DLLVM_INSTALL_TOOLCHAIN_ONLY=OFF \
	  "-DLLVM_DISTRIBUTION_COMPONENTS=$(subst $(space),;,$(strip $(DEB_COMPONENTS)))" \
	  -DLLVM_INCLUDE_TESTS=OFF -DLLVM_INCLUDE_EXAMPLES=OFF \
	  -DLLVM_INCLUDE_BENCHMARKS=OFF -DLLVM_INCLUDE_DOCS=OFF \
	  -DLLVM_ENABLE_BINDINGS=OFF -DLLVM_ENABLE_PLUGINS=OFF \
	  -DCLANG_PLUGIN_SUPPORT=OFF \
	  -DLLVM_ENABLE_LIBXML2=OFF -DLLVM_ENABLE_LIBEDIT=OFF \
	  -DLLVM_ENABLE_LIBPFM=OFF \
	  $(LINK_ARGS) $(DEB_CMAKE_ARGS)
	$(NINJA) -C $(BUILD) distribution
	rm -rf $(STAGE)
	DESTDIR=$(STAGE) $(NINJA) -C $(BUILD) install-distribution-stripped
	# compiler-rt builtins for each e200 multilib variant, built with the
	# clang that was just built.
	PATH="$(dir $(CMAKE)):$$PATH" $(ROOT)/plans/tools/build_e200_runtimes.sh \
	  $(BUILD) $(BUILD)/e200-rt
	cp -a $(BUILD)/lib/clang-runtimes $(STAGE)$(DEB_LLVM_DIR)/lib/
	# $(DEB_PREFIX)/bin: every tool as <triple>-<tool>, a relative link
	# into the LLVM install tree.
	mkdir -p $(STAGE)$(DEB_PREFIX)/bin
	for tool in $(STAGE)$(DEB_LLVM_DIR)/bin/*; do \
	  ln -sr $$tool $(STAGE)$(DEB_PREFIX)/bin/$(DEB_TRIPLE)-$${tool##*/} || exit 1; \
	done
	install -D -m 644 $(ROOT)/LICENSE.TXT \
	  $(STAGE)/usr/share/doc/$(DEB_NAME)/copyright
	chmod -R u+rwX,go+rX,go-w $(STAGE)
	mkdir -p $(STAGE)/DEBIAN
	{ echo "Package: $(DEB_NAME)"; \
	  echo "Version: $(DEB_VERSION)"; \
	  echo "Architecture: $(DEB_ARCH)"; \
	  echo "Maintainer: $(DEB_MAINTAINER)"; \
	  echo "Installed-Size: $$(du -sk --exclude=DEBIAN $(STAGE) | cut -f1)"; \
	  $(if $(DEB_DEPENDS),echo "Depends: $(DEB_DEPENDS)";) \
	  echo "Section: devel"; \
	  echo "Priority: optional"; \
	  echo "Homepage: https://llvm.org/"; \
	  echo "Description: LLVM toolchain for PowerPC e200 cores with VLE"; \
	  echo " clang, lld and the LLVM binutils for bare-metal PowerPC EABI,"; \
	  echo " with the compiler-rt builtins for the NXP e200 cores in Book E"; \
	  echo " and VLE encodings. Installed in $(DEB_PREFIX);"; \
	  echo " the tools are in $(DEB_PREFIX)/bin as"; \
	  echo " $(DEB_TRIPLE)-clang, $(DEB_TRIPLE)-ld.lld,"; \
	  echo " $(DEB_TRIPLE)-llvm-objdump and so on."; \
	} > $(STAGE)/DEBIAN/control
	# xz: read by every dpkg, unlike the zstd default of newer Ubuntu.
	dpkg-deb --root-owner-group -Zxz --build $(STAGE) $(DEB_OUT)
	@echo "wrote $(DEB_OUT) ($(DEB_NAME) $(DEB_VERSION) $(DEB_ARCH))"

deb-clean:
	rm -rf $(STAGE) $(DEB_OUT)

# Windows installer
#
# "make windows-toolchain" builds the image in utils/e200-windows and runs it
# on this checkout. It writes
#   $(WIN_OUT)/e200-toolchain-<version>-win64-setup.exe  self-extracting
#                                 installer, default folder C:\e200-toolchain
#   $(WIN_OUT)/e200-toolchain-<version>-win64.zip        the same tree
# It needs a Windows host with Docker in Windows containers mode and a make
# with a POSIX shell (Git Bash, MSYS2). See utils/e200-windows/README.md.

# Where the installer and the zip go.
WIN_OUT     ?= dist
WIN_IMAGE   ?= e200-toolchain-win
# Docker volume that keeps the build tree between runs.
WIN_VOLUME  ?= e200-build
# Limits of the container. With Hyper-V isolation the defaults (1 GB, two
# processors) are too small to link clang.
WIN_MEMORY  ?= 16g
WIN_CPUS    ?= $(or $(NUMBER_OF_PROCESSORS),$(shell nproc 2>/dev/null),4)
# <llvm version>-git<commit date>.<commit>[.dirty]
WIN_VERSION ?= $(LLVM_VERSION)$(if $(GIT_STAMP),-git$(GIT_STAMP)$(GIT_DIRTY))
# Extra arguments for docker build, e.g.
#   WIN_BUILD_ARGS="--build-arg BASE_IMAGE=mcr.microsoft.com/windows/servercore:ltsc2025"
WIN_BUILD_ARGS ?=
DOCKER      ?= docker

WIN_BASE  = $(WIN_OUT)/e200-toolchain-$(WIN_VERSION)-win64
# docker wants C:/... paths for the mounts, not the /c/... of an MSYS shell.
win_path  = $(shell cygpath -m '$(1)' 2>/dev/null || echo '$(1)')

.PHONY: windows-toolchain windows-toolchain-clean
# MSYS must not rewrite the C:\... container paths.
windows-toolchain: export MSYS_NO_PATHCONV = 1
windows-toolchain: export MSYS2_ARG_CONV_EXCL = *
windows-toolchain:
	@os=$$($(DOCKER) info --format '{{.OSType}}') || exit 1; \
	[ "$$os" = windows ] || { \
	  echo "make windows-toolchain: docker runs $$os containers; this needs a Windows host with Docker in Windows containers mode" >&2; \
	  exit 1; }
	$(DOCKER) build -t $(WIN_IMAGE) $(WIN_BUILD_ARGS) '$(call win_path,$(ROOT)/utils/e200-windows)'
	mkdir -p $(WIN_OUT)
	$(DOCKER) run --rm --memory $(WIN_MEMORY) --cpus $(WIN_CPUS) \
	  -v '$(call win_path,$(ROOT)):C:\src' \
	  -v '$(WIN_VOLUME):C:\build' \
	  -v '$(call win_path,$(abspath $(WIN_OUT))):C:\out' \
	  -e E200_VERSION=$(WIN_VERSION) \
	  $(WIN_IMAGE)
	@test -f $(WIN_BASE)-setup.exe || { \
	  echo "make windows-toolchain: $(WIN_BASE)-setup.exe was not written" >&2; exit 1; }
	@echo "wrote $(WIN_BASE)-setup.exe and $(WIN_BASE).zip"

windows-toolchain-clean:
	rm -f $(WIN_OUT)/e200-toolchain-*-win64-setup.exe \
	  $(WIN_OUT)/e200-toolchain-*-win64.zip
