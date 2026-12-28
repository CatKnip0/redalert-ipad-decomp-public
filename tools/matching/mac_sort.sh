# mac_sort.sh <Apple build number> <program>...: links a second copy of the compilers, ~/ra-match/build-<number>-mac, with the
# qsort of Mac OS X (mac_qsort.c) in place of glibc's. Called by setup.sh, with its environment.
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
B=${RA_MATCH:-$HOME/ra-match}; v=$1; O=$B/build-$v-mac/gcc; shift
F="-O2 -std=gnu89 -fgnu89-inline -fcommon -fno-strict-aliasing -fwrapv -w -m32 -static -D_FILE_OFFSET_BITS=64"
mkdir -p $O && cd $B/build-$v/gcc && gcc -m32 -O2 -c $HERE/mac_qsort.c -o $O/mac_qsort.o || exit 1
for p in "$@"; do
    [ $O/$p -nt $O/mac_qsort.o ] && continue
    # the command that make would use to link the program
    l=$(CC=gcc make -n -W main.o -W libbackend.a CC=gcc CFLAGS="$F" MAKEINFO=true $p 2>/dev/null | sed ':a;/\\$/N;s/\\\n//;ta' | grep -- "-o $p " | tail -1)
    [ -n "$l" ] && sh -c "${l/-o $p /-o $O/$p $O/mac_qsort.o }" && [ -x $O/$p ] || { echo "$p of $v: not linked" >&2; exit 1; }
done
echo "gcc-$v-mac linked"
