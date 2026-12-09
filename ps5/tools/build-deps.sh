#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Press5elect
# SPDX-License-Identifier: GPL-3.0-or-later
# Additional term (GPL-3.0 section 7(b)): keep the attribution "Crux2 by Press5elect"; see NOTICE.
# OGBox - the third-party sources and libraries the title builds with, for the console.
# (Crux2's ps5/tools/build-deps.sh, trimmed to what OGBox links; OGBox by Press5elect.)
#
#   ps5/tools/build-deps.sh          fetch and build what is missing into .deps/
#
# Where they come from:
#   - the ps5-payload-dev "pacbrew" ports release (prebuilt static libraries for the console):
#     zlib's headers (the library itself is the copy inside the RADV archive), libsmb2 for the
#     SMB shares of the virtual file layer (ps5/src/platform/vfs).
#   - built here with the SDK's compilers: libnfs, for its NFS shares (as Crux2 builds it: its
#     8.0.0 release and the fixes after it), and glslang (ps5/tools/build-glslang.sh), for the HLE
#     GPU's run-time GLSL -> SPIR-V compiles.
#   - (0.0.1) curl, OpenSSL and libpsl from the same ports release, and libzip (built here)
#     and RapidJSON (headers), for the updater.
#   - sources the build compiles itself (ps5/cmake/hakux.cmake), at the revisions hakuX's own
#     build names (its android/README.md): libslirp master (8fd8cf0), unmodified, the NAT's TCP/IP stack;
#     nv2a_vsh_cpu, the vertex shader interpreter, at 89315e8, the revision xemu pins
#     (subprojects/nv2a_vsh_cpu.wrap; hakuX names "561fe80", which neither xemu-project's nor
#     abaire's repository has). xxHash is its header, v0.8.4, its newest release (hakuX takes FEX's copy, which
#     OGBox does not have). libchdr (72db197, master) for CHD disc images.
#
# Everything lands in .deps/ (ignored): src/ the sources, ports/ the prefix the build reads,
# build/ the build trees and their logs. Prints nothing on success but the steps it took.
set -euo pipefail

ps5=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
root=$(dirname "$ps5")
sdk=$(bash "$ps5/tools/setup-sdk.sh")
deps="$root/.deps"
src="$deps/src"
sys="$deps/ports"
bld="$deps/build"
mkdir -p "$src" "$sys/include" "$sys/lib" "$bld"

step() { echo "==> [deps] $1" >&2; }
# (a library built here records how in its .done: a change builds it again)
have() { [[ -f $bld/$1.done && $(cat "$bld/$1.done") == "${2:-}" ]]; }
mark() { echo "${2:-}" > "$bld/$1.done"; }
# OGBox: the libraries built here are LLVM bitcode at -O3 for the title's link-time optimisation, with
# PSHAKUX_LTO (1 by default, as ps5/tools/build.sh)
lto_cflags=""
lto_stamp=""
if [[ ${PSHAKUX_LTO:-1} == 1 ]]; then
    lto_cflags=" -O3 -flto=full"
    lto_stamp="lto"
fi

# ---------------------------------------------------------------- prebuilt ports
# v0.40.2: the release Crux2 builds with (v0.41.1 is newer, 2026-11-01: not taken yet, so the
# two titles link the same ports).
pacbrew_version=v0.40.2
pacbrew_hash=a85f65de418a8e6a898c6c3e3c870d50fff7618a200e4dd59ea9692af6ecec4d
pacbrew="$deps/pacbrew/user/homebrew"
if [[ ! -d $pacbrew/lib ]]; then
    step "prebuilt ports $pacbrew_version (about 346 MB)"
    archive="$deps/pacbrew-$pacbrew_version.tar.gz"
    [[ -f $archive ]] || wget -q "https://github.com/ps5-payload-dev/pacbrew-repo/releases/download/$pacbrew_version/ps5-payload-dev.tar.gz" -O "$archive"
    printf '%s  %s\n' "$pacbrew_hash" "$archive" | sha256sum --check --strict >/dev/null
    mkdir -p "$deps/pacbrew"
    tar -xzf "$archive" -C "$deps/pacbrew" --strip-components=3 opt/ps5-payload-sdk/target/user/homebrew
fi
# zlib's headers, and libz.a for the configure steps (the title links the RADV archive's zlib)
if ! have ports-zlib; then
    for header in zlib.h zconf.h; do
        cp "$pacbrew/include/$header" "$sys/include/"
    done
    cp "$pacbrew/lib/libz.a" "$sys/lib/"
    mark ports-zlib
fi
# (with PSHAKUX_LTO these five are built from their sources instead, below: "ports from source")
if [[ $lto_stamp != lto ]] && ! have ports-copy; then
    step "copying the ports the title uses"
    for header in zlib.h zconf.h; do
        cp "$pacbrew/include/$header" "$sys/include/"
    done
    rm -rf "$sys/include/smb2"
    cp -r "$pacbrew/include/smb2" "$sys/include/"
    cp "$pacbrew/lib/libsmb2.a" "$sys/lib/"
    mark ports-copy
fi
# OGBox 0.0.1: HTTPS for the updater (ps5/src/platform/ps5_update.cpp), as Crux2 has it: curl with
# OpenSSL and libpsl, from the same ports release. zlib is still the RADV archive's; curl's zstd
# decoding is libchdr's copy of zstd's decoder, which the build compiles. (libpsl names iconv, but
# nothing of it is linked in.)
if [[ $lto_stamp != lto ]] && ! have ports-https; then
    step "copying the HTTPS ports (curl, OpenSSL, libpsl)"
    cp "$pacbrew/include/libpsl.h" "$sys/include/"
    for folder in curl openssl; do
        rm -rf "$sys/include/$folder"
        cp -r "$pacbrew/include/$folder" "$sys/include/"
    done
    for library in libcurl.a libssl.a libcrypto.a libpsl.a libz.a; do
        cp "$pacbrew/lib/$library" "$sys/lib/"
    done
    mark ports-https
fi

# OGBox 0.0.9: the startup video's decoder (ps5/src/ogbox_intro.cpp): libvpx's VP9 (BSD-3-Clause), the
# same ports release's.
if [[ $lto_stamp != lto ]] && ! have ports-vpx; then
    step "copying the video decoder's port (libvpx)"
    rm -rf "$sys/include/vpx"
    cp -r "$pacbrew/include/vpx" "$sys/include/"
    cp "$pacbrew/lib/libvpx.a" "$sys/lib/"
    mark ports-vpx
fi

# --------------------------------------------------------------------- sources
fetch() {
    local name=$1 url=$2 revision=$3
    [[ -d $src/$name/.git && $(cat "$src/$name/.pshakux-revision" 2>/dev/null) == "$revision" ]] && return 0
    step "fetching $name ($revision)"
    rm -rf "$src/$name"
    mkdir -p "$src/$name"
    git -C "$src/$name" init -q
    git -C "$src/$name" remote add origin "$url"
    git -C "$src/$name" fetch -q --depth 1 origin "$revision"
    git -C "$src/$name" -c advice.detachedHead=false checkout -q FETCH_HEAD
    echo "$revision" > "$src/$name/.pshakux-revision"
}
# hakuX's pins (android/README.md, "NC_DEPS") were libslirp "4.7.0 (26be815b)"; OGBox 1.0.8: master's
# newest (8fd8cf0, 2026-12-06), as the owner's rule (nightly sources) has it.
fetch libslirp https://gitlab.freedesktop.org/slirp/libslirp.git 8fd8cf06996e0057de6450bcca711df5479e13c7
fetch nv2a_vsh_cpu https://github.com/xemu-project/nv2a_vsh_cpu 89315e8eff62605d2a96fe14429ebeac1dacaa8c
fetch xxhash https://github.com/Cyan4973/xxHash refs/tags/v0.8.4
# libchdr: master's newest (72db197, 2026-11-28; hakuX-lr's pin was 47d7941): CHD disc
# images (hakuX-native's native/core/chd.c), with its LZMA, zstd and FLAC decoders.
fetch libchdr https://github.com/rtissera/libchdr 72db197125ab29f1ef3bec4066884ec0e10851c8
# libnfs: master's newest (03882db, 2026-12-05; Crux2's pin was 7613236, 8.0.0 and four commits).
fetch libnfs https://github.com/sahlberg/libnfs 03882db5ba07f489e88bfc58c060849586dc127e
# OGBox 0.0.1, the updater's: libzip's newest release (v1.12.1) for the release's ZIP, and
# RapidJSON's master (297637b, 2026-11-03: its last release, v1.1.0, is of 2016) for GitHub's answers,
# as Crux2 has them (PCSX2's 3rdparty copies).
fetch libzip https://github.com/nih-at/libzip refs/tags/v1.12.1
fetch rapidjson https://github.com/Tencent/rapidjson 297637bc0a0f00dc504dbc1a47ebdaa577f8ae19
# OGBox 0.0.4: the DSP56300 JIT for the APU's full DSP: Matt Borgerson's dsp56300 (MIT, the
# Cranelift JIT xemu takes; its master on 2026-11-30, after its 1.0.0 release), with
# ps5/patches/dsp56300.
fetch dsp56300 https://github.com/mborgerson/dsp56300 425e1cd343401bc7a1bc1b41558bb834f6f7b5ac

# ---------------------------------------------------------------- cross builds
common=(-G Ninja -DCMAKE_TOOLCHAIN_FILE="$sdk/toolchain/prospero.cmake" -DCMAKE_BUILD_TYPE=Release
        -DCMAKE_INSTALL_PREFIX="$sys" -DCMAKE_PREFIX_PATH="$sys" -DCMAKE_FIND_ROOT_PATH="$sys"
        -DBUILD_SHARED_LIBS=OFF -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_VERBOSE_MAKEFILE=OFF
        -DCMAKE_POLICY_VERSION_MINIMUM=3.5)
build() {
    local name=$1 stamp=$2
    shift 2
    cmake "${common[@]}" -B "$bld/$name" "$@" >"$bld/$name.log" 2>&1 &&
        cmake --build "$bld/$name" >>"$bld/$name.log" 2>&1 &&
        cmake --install "$bld/$name" >>"$bld/$name.log" 2>&1 ||
        { tail -30 "$bld/$name.log" >&2; exit 1; }
    mark "$name" "$stamp"
}

# ---------------------------------------------------------------- ports from source
# OGBox: with PSHAKUX_LTO the five prebuilt ports above (libsmb2, curl, OpenSSL, libpsl, libvpx) are
# built here from the same releases, with the same options as the ports release's recipes
# (pacbrew-repo v0.40.2: openssl, curl, libpsl, libsmb2, libvpx PKGBUILDs), as LLVM bitcode at -O3
# for the title's link-time optimisation. The tarballs are the ones those recipes name, checked by
# their SHA-256 (the recipes' own where they give one); libsmb2 and libvpx come from their release
# tags, checked by their commits. OpenSSL's assembly stays machine code. curl is configured against
# the ports release's zstd (zstd.h and libzstd.a, for its configure step only: the title takes the
# ZSTD_ functions from libchdr's decoder, as it did). Into .deps/ports-lto, then copied over the
# ports' place (.deps/ports); the marks of the prebuilt copies then say "lto", so a build without
# LTO copies the prebuilt ones back.
if [[ $lto_stamp == lto ]]; then
    lto_root="$deps/ports-lto"
    cfg="$deps/ports-cfg"
    port_cflags="-O3 -flto=full -ffunction-sections -fdata-sections -fno-omit-frame-pointer"
    mkdir -p "$lto_root/include" "$lto_root/lib" "$cfg/include" "$cfg/lib" "$deps/dl"
    cp "$pacbrew/include/zstd.h" "$pacbrew/include/zstd_errors.h" "$pacbrew/include/zlib.h" \
        "$pacbrew/include/zconf.h" "$cfg/include/"
    cp "$pacbrew/lib/libzstd.a" "$pacbrew/lib/libz.a" "$cfg/lib/"
    # a release tarball, checked, unpacked afresh into $src/<name>
    port_tar() {
        local name=$1 url=$2 sum=$3 file="$deps/dl/${2##*/}"
        if [[ ! -f $file ]] || ! printf '%s  %s\n' "$sum" "$file" | sha256sum --check --strict >/dev/null 2>&1; then
            curl -fsSL --retry 3 "$url" -o "$file"
        fi
        printf '%s  %s\n' "$sum" "$file" | sha256sum --check --strict >/dev/null ||
            { echo "build-deps: $file is not the expected $name" >&2; exit 1; }
        rm -rf "$src/$name"
        mkdir -p "$src/$name"
        tar -xf "$file" -C "$src/$name" --strip-components=1
    }
    # a release tag, its commit checked, cleaned
    port_git() {
        local name=$1 url=$2 tag=$3 commit=$4
        fetch "$name" "$url" "refs/tags/$tag"
        [[ $(git -C "$src/$name" rev-parse HEAD) == "$commit" ]] ||
            { echo "build-deps: $name $tag is not $commit" >&2; exit 1; }
        git -C "$src/$name" clean -qfdx -e .pshakux-revision
        git -C "$src/$name" checkout -q -- .
    }
    # runs a build step with the SDK's compilers (its prospero.sh), its output into $bld/<name>.log
    in_sdk() {
        local name=$1
        shift
        ( source "$sdk/toolchain/prospero.sh" && "$@" ) >>"$bld/$name.log" 2>&1 ||
            { tail -30 "$bld/$name.log" >&2; exit 1; }
    }
    jobs=$(nproc)
    if ! have openssl-src lto; then
        step "OpenSSL 3.5.2 (bitcode)"
        port_tar openssl https://github.com/openssl/openssl/releases/download/openssl-3.5.2/openssl-3.5.2.tar.gz \
            c53a47e5e441c930c3928cf7bf6fb00e5d129b630e0aa873b08258656e7345ec
        : >"$bld/openssl.log"
        in_sdk openssl bash -c "cd '$src/openssl' && ./Configure BSD-x86_64 no-tests no-apps no-shared \
            --prefix='$lto_root' --libdir=lib $port_cflags && make -j$jobs build_sw && make install_sw DESTDIR="
        mark openssl-src lto
    fi
    if ! have libpsl-src lto; then
        step "libpsl 0.21.5 (bitcode)"
        port_tar libpsl https://github.com/rockdaboot/libpsl/releases/download/0.21.5/libpsl-0.21.5.tar.gz \
            1dcc9ceae8b128f3c0b3f654decd0e1e891afc6ff81098f227ef260449dae208
        : >"$bld/libpsl.log"
        in_sdk libpsl bash -c "cd '$src/libpsl' && ./configure --prefix='$lto_root' --host=x86_64-pc-freebsd \
            --enable-static --disable-shared --disable-nls --disable-gtk-doc-html CFLAGS='$port_cflags' \
            && make -j$jobs && make install DESTDIR="
        mark libpsl-src lto
    fi
    if ! have curl-src lto; then
        step "curl 8.18.0 (bitcode)"
        port_tar curl https://curl.se/download/curl-8.18.0.tar.xz \
            40df79166e74aa20149365e11ee4c798a46ad57c34e4f68fd13100e2c9a91946
        : >"$bld/curl.log"
        in_sdk curl bash -c "cd '$src/curl' && PKG_CONFIG=pkg-config PKG_CONFIG_LIBDIR='$lto_root/lib/pkgconfig' \
            ./configure --prefix='$lto_root' --host=x86_64-pc-freebsd --enable-static --disable-shared \
            --with-openssl='$lto_root' --with-ca-bundle=/user/homebrew/etc/ca-bundle.crt --disable-docs \
            --with-zlib='$cfg' --with-zstd='$cfg' --without-brotli --without-nghttp2 --without-libidn2 \
            --without-libssh2 CPPFLAGS='-I$cfg/include' LDFLAGS='-L$cfg/lib' CFLAGS='$port_cflags' \
            && make -j$jobs -C lib && make -C lib install DESTDIR= && make -C include install DESTDIR="
        mark curl-src lto
    fi
    if ! have libsmb2-src lto; then
        step "libsmb2 6.2 (bitcode)"
        port_git libsmb2 https://github.com/sahlberg/libsmb2 libsmb2-6.2 d67e213a5c4e7e4969fd81f0b95e4ca5831fbba1
        rm -rf "$bld/libsmb2"
        build libsmb2 lto -S "$src/libsmb2" -DCMAKE_INSTALL_PREFIX="$lto_root" \
            "-DCMAKE_C_FLAGS=$port_cflags"
        mark libsmb2-src lto
    fi
    if ! have libvpx-src lto; then
        step "libvpx 1.14.1 (bitcode)"
        port_git libvpx https://chromium.googlesource.com/webm/libvpx v1.14.1 12f3a2ac603e8f10742105519e0cd03c3b8f71dd
        : >"$bld/libvpx.log"
        # (generic-gnu: C only, as the recipe's; no examples or tools, which the title doesn't take)
        # (HAVE_GNU_STRIP=no: the archive is copied, not stripped; strip can't read bitcode, and -g is off)
        in_sdk libvpx bash -c "cd '$src/libvpx' && ./configure --prefix='$lto_root' --target=generic-gnu \
            --enable-static --disable-shared --disable-install-docs --disable-install-srcs --disable-unit-tests \
            --enable-postproc --enable-vp8 --enable-vp9 --enable-vp9-highbitdepth \
            --enable-vp9-temporal-denoising --disable-examples --disable-tools --disable-docs \
            --extra-cflags='$port_cflags' && make -j$jobs HAVE_GNU_STRIP=no \
            && make install HAVE_GNU_STRIP=no DESTDIR="
        mark libvpx-src lto
    fi
    # over the ports' place, every time (cheap): the headers and the five libraries
    for folder in smb2 curl openssl vpx; do
        rm -rf "$sys/include/$folder"
        cp -r "$lto_root/include/$folder" "$sys/include/"
    done
    cp "$lto_root/include/libpsl.h" "$sys/include/"
    for library in libsmb2.a libcurl.a libssl.a libcrypto.a libpsl.a libvpx.a; do
        cp "$lto_root/lib/$library" "$sys/lib/"
    done
    mark ports-copy lto
    mark ports-https lto
    mark ports-vpx lto
fi

# libnfs: NFS versions 3 and 4 with AUTH_SYS, for ps5/src/platform/vfs/ps5_vfs_nfs.cpp, as Crux2
# builds it (its ps5/tools/build-deps.sh says why each flag).
if ! have libnfs "$lto_stamp"; then
    step "libnfs 8.0.0+ (03882db)"
    rm -rf "$sys/include/nfsc" "$sys/lib/libnfs.a" "$sys/lib/cmake/libnfs"
    nfs_flags="-ffunction-sections -fdata-sections -fno-omit-frame-pointer -DCLOCK_MONOTONIC_COARSE=CLOCK_MONOTONIC"
    nfs_flags+=" -DNO_SRV_AUTOSCAN -Dgetservbyport=ps5vfs_nfs_getservbyport -Dgetuid=ps5vfs_nfs_getuid"
    nfs_flags+=" -Dgetgid=ps5vfs_nfs_getgid$lto_cflags"
    rm -rf "$bld/libnfs"
    build libnfs "$lto_stamp" -S "$src/libnfs" -DENABLE_TLS=OFF -DENABLE_MULTITHREADING=OFF -DENABLE_UTILS=OFF \
        -DENABLE_EXAMPLES=OFF -DENABLE_TESTS=OFF -DENABLE_DOCUMENTATION=OFF "-DCMAKE_C_FLAGS=$nfs_flags"
    rm -rf "$sys/lib/cmake/libnfs" "$sys/lib/pkgconfig/libnfs.pc"
fi

# libzip: reading only, with zlib (deflate) and nothing else; its headers and libzip.a.
# (libz.a is there for its configure step: the title links the RADV archive's zlib.) The SDK's
# stubs have functions the console's headers do not declare (memcpy_s and the other _s ones,
# _close, arc4random, getprogname): libzip is told they are not there, as Crux2's build is.
if ! have libzip "$lto_stamp"; then
    step "libzip v1.12.1"
    rm -rf "$sys/include/zip.h" "$sys/include/zipconf.h" "$sys/lib/libzip.a" "$sys/lib/cmake/libzip"
    rm -rf "$bld/libzip"
    build libzip "$lto_stamp" -S "$src/libzip" -DENABLE_COMMONCRYPTO=OFF -DENABLE_GNUTLS=OFF -DENABLE_MBEDTLS=OFF \
        -DENABLE_OPENSSL=OFF -DENABLE_WINDOWS_CRYPTO=OFF -DENABLE_BZIP2=OFF -DENABLE_LZMA=OFF -DENABLE_ZSTD=OFF \
        -DBUILD_TOOLS=OFF -DBUILD_REGRESS=OFF -DBUILD_OSSFUZZ=OFF -DBUILD_EXAMPLES=OFF -DBUILD_DOC=OFF \
        -DZLIB_INCLUDE_DIR="$sys/include" -DZLIB_LIBRARY="$sys/lib/libz.a" \
        -DHAVE_MEMCPY_S=OFF -DHAVE_STRNCPY_S=OFF -DHAVE_STRERROR_S=OFF -DHAVE_STRERRORLEN_S=OFF \
        -DHAVE__CLOSE=OFF -DHAVE_ARC4RANDOM=OFF -DHAVE_GETPROGNAME=OFF \
        "-DCMAKE_C_FLAGS=-ffunction-sections -fdata-sections -fno-omit-frame-pointer$lto_cflags"
    rm -rf "$sys/lib/cmake/libzip" "$sys/lib/pkgconfig/libzip.pc"
fi
# RapidJSON: headers only.
if ! have rapidjson; then
    rm -rf "$sys/include/rapidjson"
    cp -r "$src/rapidjson/include/rapidjson" "$sys/include/"
    mark rapidjson
fi

# The DSP56300 JIT: dsp56300-emu-ffi as a static library for the console (hakux.cmake links it;
# without it the DSP interpreter runs). Rust's standard library is built again for the console's
# target (ps5/rust/ps5/x86_64-unknown-freebsd.json: FreeBSD's, with emulated thread-locals, as the
# console's clang makes them, and no dynamic linking), so the build takes a nightly toolchain,
# pinned, with rust-src. Its patches (ps5/patches/dsp56300): ogbox-ps5.patch, the JIT's code in
# read-write-execute memory, where the PS5 makes read+execute pages execute-only, which OGBox gives it
# (host-memory: ps5/hakux/apu/dsp_jit_mem_ps5.c). Six of std's imports that the
# console's libkernel stub defines (and lld would export a definition of) are renamed in the
# archive to ogbox_rs_<name>; ps5/hakux/compat/rust_std_stubs.c defines them and the calls the
# console lacks. Then 0001-loop-back-after-a-return-to-la.patch (hakuX-lr's, 2026-11-08): a DO
# loop whose last instruction is a subroutine call ran once, the return to LA+1 ending it. Its
# crates' licences go to $bld/dsp56300-THIRD-PARTY.txt (the notices).
dsp_toolchain=nightly-2026-11-05
dsp_symbols="chown chroot lchown linkat setpgid pthread_setname_np"
# OGBox: with PSHAKUX_LTO the crate and the standard library built with it are optimised as one
# program (Cargo's fat LTO, one code generation unit). Not with the title's own link: this Rust's LLVM
# (22) writes bitcode the SDK's LLVM 20 linker cannot read, and the std renames below work on objects.
dsp_lto=()
if [[ $lto_stamp == lto ]]; then
    dsp_lto=(CARGO_PROFILE_RELEASE_LTO=fat CARGO_PROFILE_RELEASE_CODEGEN_UNITS=1)
fi
dsp_stamp="$dsp_toolchain 425e1cd ${lto_stamp:+lto }$(sha256sum "$ps5/patches/dsp56300/"*.patch "$ps5/rust/ps5/x86_64-unknown-freebsd.json" | cut -c1-16 | tr '\n' ' ')"
if [[ $(cat "$bld/dsp56300.done" 2>/dev/null) != "$dsp_stamp" ]]; then
    rm -f "$sys/lib/libdsp56300_emu_ffi.a" "$sys/include/dsp56300.h"
    if ! command -v rustup >/dev/null; then
        echo "==> [deps] no rustup: the DSP56300 JIT is not built (full DSP interprets; https://rustup.rs)" >&2
    else
        step "the DSP56300 JIT (dsp56300 425e1cd, Rust $dsp_toolchain)"
        rustup toolchain install "$dsp_toolchain" --profile minimal --component rust-src >/dev/null 2>&1
        git -C "$src/dsp56300" checkout -q -- . && git -C "$src/dsp56300" clean -qfd -e .pshakux-revision
        git -C "$src/dsp56300" apply "$ps5/patches/dsp56300/ogbox-ps5.patch"
        # then the fixes from elsewhere, in their names' order (0001-...: hakuX-lr's DO loop fix)
        for patch in "$ps5/patches/dsp56300/"[0-9]*.patch; do
            if [[ -e $patch ]]; then git -C "$src/dsp56300" apply "$patch"; fi
        done
        rm -f "$src/dsp56300/rust-toolchain.toml"   # (its channel, 1.99.1, can't build std for a target)
        target_dir="$bld/dsp56300"
        # (unwinding: the crate catches its panics at the C boundary, logs them and stops the JIT, the
        # interpreter going on, instead of the title aborting; the console's libunwind unwinds)
        ( cd "$src/dsp56300" && env "${dsp_lto[@]}" CARGO_TARGET_DIR="$target_dir" \
            cargo "+$dsp_toolchain" build --locked --release -Zjson-target-spec -Zbuild-std=std,panic_unwind \
            --target "$ps5/rust/ps5/x86_64-unknown-freebsd.json" \
            -p dsp56300-emu-ffi --no-default-features --features host-memory ) > "$bld/dsp56300.log" 2>&1 \
            || { tail -30 "$bld/dsp56300.log" >&2; exit 1; }
        objcopy=$(dirname "$("$sdk/toolchain/../bin/prospero-clang" -print-prog-name=clang 2>/dev/null || echo /usr/lib/llvm-20/bin/clang)")/llvm-objcopy
        [[ -x $objcopy ]] || objcopy=/usr/lib/llvm-20/bin/llvm-objcopy
        renames=()
        for name in $dsp_symbols; do renames+=(--redefine-sym "$name=ogbox_rs_$name"); done
        "$objcopy" "${renames[@]}" "$target_dir/x86_64-unknown-freebsd/release/libdsp56300_emu_ffi.a" \
            "$sys/lib/libdsp56300_emu_ffi.a"
        cp "$src/dsp56300/crates/emu-ffi/include/dsp56300.h" "$sys/include/"
        # every crate linked (the standard library's included) with its licence and its texts
        python3 "$ps5/tools/rust-licences.py" "$src/dsp56300" "$dsp_toolchain" "$target_dir" \
            > "$bld/dsp56300-THIRD-PARTY.txt"
        rustc "+$dsp_toolchain" --version > "$bld/dsp56300.toolchain.txt"
        echo "$dsp_stamp" > "$bld/dsp56300.done"
    fi
fi

# glslang (its own script: it is also built for the PC's tests).
bash "$ps5/tools/build-glslang.sh" ps5 > /dev/null
