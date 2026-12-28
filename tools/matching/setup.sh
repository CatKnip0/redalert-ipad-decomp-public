#!/bin/bash
# Builds the matching toolchain in ~/ra-match (or $RA_MATCH). Runs in Ubuntu under WSL, needs no root and changes
# nothing outside that folder. About 2 GB and a few minutes; safe to run again.
#   wsl bash tools/matching/setup.sh
#
# 1. Ubuntu's own build packages, unpacked into root/
# 2. Apple GCC as ARM cross compilers, 32-bit programs like Apple's own:
#    5666.3 (4.2.1, the game code), 5575.11 (4.2.1, JSON and TinyXML) and 5493 (4.0.1, the engine library)
# 3. zlib 1.2.1 / 1.2.2 / 1.2.3 and TinyXML 2.5.3, the libraries whose source is public
set -u
ulimit -v 6000000
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
export B=${RA_MATCH:-$HOME/ra-match}; R=$B/root; L=$B/hostlibs
JOBS=${JOBS:-8}
mkdir -p $B/dl $B/src $B/bin
die() { echo "setup: $*" >&2; exit 1; }

packages() {
    [ -x $R/usr/bin/arm-none-eabi-as ] && return
    local A=$B/apt; mkdir -p $A/lists/partial $A/cache/archives/partial $R/usr/{bin,lib,lib32,lib64,libx32,sbin}
    local O="-o Dir::State::Lists=$A/lists -o Dir::Cache=$A/cache -o Debug::NoLocking=1 -o APT::Sandbox::User="
    apt-get $O -qq update 2>&1 | tail -3
    apt-get $O -s --no-install-recommends install gcc g++ gcc-multilib g++-multilib make bison flex m4 gperf libc6-dev \
        binutils-arm-none-eabi 7zip 2>/dev/null | awk '/^Inst/{print $2}' > $A/pkgs
    [ -s $A/pkgs ] || die "apt lists no packages"
    ( cd $A/cache/archives && xargs -P 4 -n 12 apt-get $O -qq download < $A/pkgs 2>&1 | grep -v '^W:' )
    for d in bin lib lib32 lib64 libx32 sbin; do ln -sfn usr/$d $R/$d; done
    for d in $A/cache/archives/*.deb; do dpkg-deb --fsys-tarfile "$d" | tar -x -C $R --keep-directory-symlink || die "$d"; done
    rm -rf $A
}

environment() {
    # libraries of the unpacked programs, without the C library itself (that one must fit the running system)
    mkdir -p $L
    for f in $R/usr/lib/x86_64-linux-gnu/*.so.*; do
        case $(basename $f) in
            libc.so*|ld-linux*|libm.so*|libpthread*|libdl*|librt*|libutil*|libresolv*|libnss*|libanl*|libBrokenLocale*|libmvec*|libthread_db*|libnsl*|libmemusage*|libpcprofile*|libc_malloc*) ;;
            *) ln -sf $f $L/ ;;
        esac
    done
    local v; v=$(basename $(ls $R/usr/bin/x86_64-linux-gnu-gcc-[0-9]* | head -1)); v=${v##*-}
    for t in gcc g++; do
        printf '#!/bin/sh\nexec %s/usr/bin/%s-%s --sysroot=%s -B%s/usr/bin/ "$@"\n' $R $t $v $R $R > $B/bin/$t; chmod +x $B/bin/$t
    done
    ln -sf gcc $B/bin/cc
    export LD_LIBRARY_PATH=$L M4=$R/usr/bin/m4 BISON_PKGDATADIR=$R/usr/share/bison PATH=$B/bin:$R/usr/bin:/usr/bin:/bin
}

fetch() {   # <file> <url> <sha256>
    [ -s $B/dl/$1 ] || curl -fsSL --retry 2 -m 240 -o $B/dl/$1 "$2" || die "download of $1 failed"
    echo "$3  $B/dl/$1" | sha256sum -c --quiet || die "$1 is not the expected file"
    local d=$B/src/${1%.tar.gz}
    [ -d $d ] || { mkdir -p $d.tmp && tar -xzf $B/dl/$1 -C $d.tmp --strip-components=1 && mv $d.tmp $d; } || die "unpacking $1"
}

compiler40() {   # Apple GCC 4.0.1: no libdecnumber, and a parser that needs a macro Bison no longer has
    local S=$B/src/gcc-$1 O=$B/build-$1
    [ -x $O/gcc/cc1 ] && [ -x $O/gcc/cc1plus ] && [ -x $O/gcc/cc1obj ] && return
    sed -i 's/^#include <ctype.h>$//' $S/gcc/config/arm/arm.c
    grep -q 'define YYLEX' $S/gcc/c-parse.in || sed -i '0,/^%{/s//%{\n#define YYLEX yylex ()/' $S/gcc/c-parse.in
    local F="-O2 -std=gnu89 -fgnu89-inline -fcommon -fno-strict-aliasing -fwrapv -w -m32 -static -D_FILE_OFFSET_BITS=64"
    mkdir -p $O && cd $O || die $O
    export CC=gcc CFLAGS="$F" CFLAGS_FOR_BUILD="$F"
    $S/configure --disable-checking --disable-nls --disable-werror --disable-bootstrap --prefix=/usr \
        --enable-languages=c,objc,c++,obj-c++ --with-gxx-include-dir=/usr/include/c++/4.0.0 \
        --build=i686-pc-linux-gnu --host=i686-pc-linux-gnu --target=arm-apple-darwin9 > configure.log 2>&1 || die "gcc-$1: see $O/configure.log"
    make -j$JOBS CFLAGS="$F" MAKEINFO=true configure-gcc all-libcpp all-libiberty all-build-libiberty > libs.log 2>&1 || die "gcc-$1: see $O/libs.log"
    make -C gcc CFLAGS="$F -D'YYLEX=yylex()'" MAKEINFO=true objc/objc-parse.o > gcc.log 2>&1 || die "gcc-$1: see $O/gcc.log"
    make -j$JOBS -C gcc CFLAGS="$F" MAKEINFO=true cc1 cc1plus cc1obj >> gcc.log 2>&1 || die "gcc-$1: see $O/gcc.log"
    echo "gcc-$1 built"
}

compiler() {   # <Apple build number>
    local S=$B/src/gcc-$1 O=$B/build-$1
    [ -x $O/gcc/cc1 ] && [ -x $O/gcc/cc1plus ] && [ -x $O/gcc/cc1objplus ] && return
    # arm.c includes ctype.h before GCC's own safe-ctype.h, which glibc's header turns into an error
    sed -i 's/^#include <ctype.h>$//' $S/gcc/config/arm/arm.c
    local F="-O2 -std=gnu89 -fgnu89-inline -fcommon -fno-strict-aliasing -fwrapv -w -m32 -static -D_FILE_OFFSET_BITS=64"
    mkdir -p $O && cd $O || die $O
    export CC=gcc CFLAGS="$F" CFLAGS_FOR_BUILD="$F"
    $S/configure --disable-checking --disable-nls --disable-werror --disable-bootstrap --prefix=/usr \
        --enable-languages=c,objc,c++,obj-c++ --with-gxx-include-dir=/usr/include/c++/4.2.1 \
        --build=i686-pc-linux-gnu --host=i686-pc-linux-gnu --target=arm-apple-darwin10 > configure.log 2>&1 || die "gcc-$1: see $O/configure.log"
    make -j$JOBS CFLAGS="$F" MAKEINFO=true configure-gcc all-libcpp all-libdecnumber all-libiberty all-build-libiberty > libs.log 2>&1 || die "gcc-$1: see $O/libs.log"
    make -j$JOBS -C gcc CFLAGS="$F" MAKEINFO=true cc1 cc1plus cc1obj cc1objplus > gcc.log 2>&1 || die "gcc-$1: see $O/gcc.log"
    echo "gcc-$1 built"
}

packages; environment
GCC=https://github.com/apple-oss-distributions/gcc/archive/refs/tags
fetch gcc-5666.3.tar.gz $GCC/gcc-5666.3.tar.gz 2e9889ce0136f5a33298cf7cce5247d31a5fb1856e6f301423bde4a81a5e7ea6
fetch gcc-5575.11.tar.gz $GCC/gcc-5575.11.tar.gz d87a17ca14d0fb6b94c1470e61caae02975d78017a9a7417c3eb4695cc7e8c99
fetch gcc-5493.tar.gz $GCC/gcc-5493.tar.gz f79fde3c97461ade24c024d742ef798a2a075a13e5e9c32c80b4d6d459310d8c
fetch zlib-1.2.1.tar.gz https://zlib.net/fossils/zlib-1.2.1.tar.gz 94ded52040ee9dd1c70cc3b9f01da283803c28c1194a5a40659e8cf7545990e3
fetch zlib-1.2.2.tar.gz https://zlib.net/fossils/zlib-1.2.2.tar.gz ebb6f4ded5d95b9c4915c60b53926e4268c4ff06079a4ee15b1714df16d61881
fetch zlib-1.2.3.tar.gz https://zlib.net/fossils/zlib-1.2.3.tar.gz 1795c7d067a43174113fdf03447532f373e1c6c57c08d61d9e4e9be5e244b05e
fetch tinyxml_2_5_3.tar.gz https://downloads.sourceforge.net/project/tinyxml/tinyxml/2.5.3/tinyxml_2_5_3.tar.gz c0b88bc5413e41ed566dab9f7a192e0e9e6060cc13ebdeab4766168559620d2b
python3 $HERE/engine_tinyxml.py $B/src/tinyxml_2_5_3 $B/src/tinyxml_engine || die "TinyXML edit"
python3 $HERE/engine_zlib.py $B/src/zlib-1.2.1 $B/src/zlib_engine_cut $B/src/zlib-1.2.2 $B/src/zlib_game_cpp || die "zlib edit"
compiler 5666.3
compiler 5575.11
compiler40 5493
bash $HERE/mac_sort.sh 5666.3 cc1 cc1plus cc1obj cc1objplus || die "mac_sort"
bash $HERE/mac_sort.sh 5575.11 cc1 cc1plus cc1obj cc1objplus || die "mac_sort"
bash $HERE/mac_sort.sh 5493 cc1 cc1plus cc1obj || die "mac_sort"
echo "ready: $B"