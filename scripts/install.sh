#!/bin/sh
# install.sh - install the toolchain ("make install"), or remove it
# ("make uninstall").
#
# docs/TOOLCHAIN_PLAN.md, decision 17 (2026-12-05). What is installed:
#
#   $BINDIR/mutos_cc, mutos_as, mutos_ld, mutos_ar, mutos_ranlib,
#   mutos_make, mutos_nm, mutos_size, mutos_strip, mutos_tsort,
#   mutos_lorder, mutos_ed, mutos_em
#                  the commands - built again for the installation, with
#                  the installed root ($ROOTDIR) as the compiled-in default
#                  of src/h/mutos_root.h in place of the build tree's
#                  mutos_root/ (decision 2); the build tree's own tools and
#                  mutos_root/ are not touched
#   $ROOTDIR/      the installed MUTOS root, as scripts/mutos_root.sh makes
#                  the build tree's (decision 3), but:
#     lib/cpp, lib/c0, lib/c1, lib/c2
#                  the passes themselves (files, not links): they are not
#                  in $BINDIR - on MUTOS they are /lib/cpp .. /lib/c2, and
#                  cc runs them from there
#     bin/as .. bin/em
#                  symbolic links to the commands in $BINDIR, relative
#                  (../../../bin/mutos_cc) where $BINDIR is $ROOTDIR's
#                  grandparent's bin/ - the default layout -, else absolute
#     lib/crt0.o, lib/libc.a (with its __.SYMDEF time), lib/fixed/libc.a
#                  (with the time src/libc_fixed/ gave it), usr/include/,
#                  usr/lib/ (empty)
#                  as in the build tree's root
#     tmp          a symbolic link to the host's /tmp: the root itself stays
#                  read-only (on a host whose /usr is read-only too)
#   $MANDIR/manN/  every manual page of man/ (or $MANSRC) whose name ends
#                  in .N (N 1 to 9) - so the pages decide which there are.
#                  A page that defines the string Mr - the line
#                  ".ds Mr <path>", the path its text shows as \*(Mr - gets
#                  $ROOTDIR as its value; any other line is copied as it is.
#
# DESTDIR stages the files for a package: they go to $DESTDIR$BINDIR, ...,
# while the tools look for $ROOTDIR - the root where the package installs.
#
# Uninstall removes what install puts there and nothing else: the
# commands, the pages of man/ and those named in RETIRED_MAN below, and in
# the root the files and links listed here and the headers of
# mutos/mutos_include/usr/include/; then each of the root's directories
# that is empty (a library put into usr/lib/ keeps it and its parents).
# $BINDIR and $MANDIR/manN/ themselves stay.
#
# Usage: scripts/install.sh install|uninstall
# The places, from the environment (the top-level Makefile passes its
# variables of the same names): PREFIX (default /usr/local), BINDIR
# ($PREFIX/bin), ROOTDIR ($PREFIX/lib/mutos_root), MANDIR
# ($PREFIX/share/man), DESTDIR (empty), MANSRC (the tree's man/), MAKE
# (make). The four places must be absolute paths of the characters
# A-Z a-z 0-9 _ . / + - (they are compiled into C strings and sed
# expressions), without . or .. components.
# Needs: sh, make and a C compiler (install), base64 (-d), cmp, cp, find,
# ln (-s), mktemp (-d), sed, touch (-t and -r).

set -e
umask 022

top=$(cd "$(dirname "$0")/.." && pwd)
make=${MAKE:-make}
# A calling make's jobserver is not this script's (the Makefile's line has
# no "+", so that "make -n install" installs nothing): its makes keep the
# -j and the variables of MAKEFLAGS and start jobservers of their own.
MAKEFLAGS=$(printf '%s\n' "${MAKEFLAGS:-}" | sed 's/ *--jobserver-[a-z]*=[^ ]*//g')
export MAKEFLAGS

# The pages earlier versions of the tree installed and this one has not
# (in the form manN/<page>): install and uninstall remove them. Since
# 2026-12-06 the passes are described in mutos_cc(1) and the a.out format
# in mutos_a.out(5) (docs/TOOLCHAIN_PLAN.md, section 8.4).
RETIRED_MAN='man1/mutos_c0.1 man1/mutos_c1.1 man1/mutos_cpp.1 man5/mutos_aout.h.5'

# The commands: the name in $BINDIR, the name in the root's bin/, the
# directory under src/ that builds it. Their MUTOS names are those of the build
# tree's root (scripts/mutos_root.sh; tests/install/check_install.py
# checks that the two agree).
COMMANDS='
mutos_cc cc mutos_cc
mutos_as as mutos_as
mutos_ld ld mutos_ld
mutos_ar ar mutos_ar
mutos_ranlib ranlib mutos_ranlib
mutos_make make mutos_make
mutos_nm nm mutos_nm
mutos_size size mutos_size
mutos_strip strip mutos_strip
mutos_tsort tsort mutos_tsort
mutos_lorder lorder mutos_lorder
mutos_ed ed mutos_ed
mutos_em em mutos_em
'
# the passes: the root's lib/<name>, the directory, the program built there
PASSES='
cpp mutos_cpp mutos_cpp
c0 mutos_cc mutos_c0
c1 mutos_cc mutos_c1
c2 mutos_cc mutos_c2
'

die() {
    echo "install.sh: $*" >&2
    exit 1
}

# place NAME VALUE: an absolute path of the safe characters, without a
# trailing slash; prints it
place() {
    p=$2
    while [ "${#p}" -gt 1 ] && [ "${p%/}" != "$p" ]; do
        p=${p%/}
    done
    case $p in
    /*) ;;
    *) die "$1 must be an absolute path: '$2'" ;;
    esac
    case $p in
    *[!A-Za-z0-9_./+-]*)
        die "$1 may have only the characters A-Z a-z 0-9 _ . / + -: '$2'" ;;
    */./* | */../* | */. | */.. | *//*)
        die "$1 must not have . or .. components or //: '$2'" ;;
    esac
    printf '%s\n' "$p"
}

PREFIX=$(place PREFIX "${PREFIX:-/usr/local}")
BINDIR=$(place BINDIR "${BINDIR:-$PREFIX/bin}")
ROOTDIR=$(place ROOTDIR "${ROOTDIR:-$PREFIX/lib/mutos_root}")
MANDIR=$(place MANDIR "${MANDIR:-$PREFIX/share/man}")
MANSRC=${MANSRC:-$top/man}
DESTDIR=${DESTDIR:-}
case $DESTDIR in
'' | /*) ;;
*) die "DESTDIR must be empty or an absolute path: '$DESTDIR'" ;;
esac
DESTDIR=${DESTDIR%/}
[ "$ROOTDIR" != "$top/mutos_root" ] ||
    die "ROOTDIR is the build tree's own root, which 'make clean' removes: $ROOTDIR"

d_bin=$DESTDIR$BINDIR
d_root=$DESTDIR$ROOTDIR
d_man=$DESTDIR$MANDIR

# the headers of the root, relative to usr/include/, one per line
INCLUDE=$top/mutos/mutos_include/usr/include
headers() {
    (cd "$INCLUDE" && find . -type f | sed 's|^\./||' | sort)
}

# the pages of $MANSRC: the files whose names end in .1 .. .9
pages() {
    for f in "$MANSRC"/*.[1-9]; do
        [ -f "$f" ] && printf '%s\n' "${f##*/}"
    done
}

# put SOURCE TARGET MODE: copy SOURCE to TARGET with MODE through a new
# file renamed over it (a running program can be replaced)
put() {
    cp "$1" "$2.new.$$"
    chmod "$3" "$2.new.$$"
    mv -f "$2.new.$$" "$2"
}

# build DIR: the commands and passes, compiled with ROOTDIR as the root,
# in a copy of src/ under DIR
build() {
    echo "install.sh: building the tools with the root $ROOTDIR"
    cp -R "$top/src" "$1/src"
    for d in mutos_cc mutos_as mutos_ld mutos_cpp mutos_ar mutos_ranlib \
             mutos_make mutos_nm mutos_size mutos_strip mutos_tsort \
             mutos_lorder mutos_ed mutos_em; do
        # the copy's build products are as new as its sources: away
        # with them (mutos_as's "clean" keeps its programs)
        if [ "$d" = mutos_as ]; then
            "$make" -s -C "$1/src/$d" distclean
        else
            "$make" -s -C "$1/src/$d" clean
        fi
        case $d in
        mutos_cc) targets='mutos_cc mutos_c0 mutos_c1 mutos_c2' ;;
        *) targets=$d ;;
        esac
        # shellcheck disable=SC2086
        "$make" -C "$1/src/$d" MUTOS_ROOT_DEFAULT="$ROOTDIR" $targets
    done
}

do_install() {
    [ -f "$top/src/libc_fixed/libc.a" ] ||
        die "no src/libc_fixed/libc.a - run 'make' first"

    tmp=$(mktemp -d "${TMPDIR:-/tmp}/mutos_install.XXXXXX")
    trap 'rm -rf "$tmp"' 0
    trap 'exit 1' 1 2 15
    build "$tmp"
    b=$tmp/src

    mkdir -p "$d_bin" "$d_root/bin" "$d_root/lib/fixed" "$d_root/usr/lib" \
             "$d_root/usr/include"

    # the commands, and the root's links to them
    if [ "$BINDIR" = "$(dirname "$(dirname "$ROOTDIR")")/bin" ]; then
        to=../../../bin
    else
        to=$BINDIR
    fi
    n=0
    while read -r cmd mpath dir; do
        [ -n "$cmd" ] || continue
        put "$b/$dir/$cmd" "$d_bin/$cmd" 755
        ln -sfn "$to/$cmd" "$d_root/bin/$mpath"
        n=$((n + 1))
    done <<EOF
$COMMANDS
EOF
    echo "install.sh: $d_bin: $n commands; $d_root/bin: the links to them"

    # the passes
    while read -r mpath dir prog; do
        [ -n "$mpath" ] || continue
        put "$b/$dir/$prog" "$d_root/lib/$mpath" 755
    done <<EOF
$PASSES
EOF

    # crt0.o and libc.a as the build tree's root has them
    base64 -d < "$top/tests/mutos1700_crt0/crt0.o.base64.txt" > "$tmp/crt0.o"
    put "$tmp/crt0.o" "$d_root/lib/crt0.o" 644
    base64 -d < "$top/tests/mutos1700_libc/libc.a.base64.txt" > "$tmp/libc.a"
    put "$tmp/libc.a" "$d_root/lib/libc.a" 644
    TZ=UTC0 touch -t 198901312041.17 "$d_root/lib/libc.a"
    put "$top/src/libc_fixed/libc.a" "$d_root/lib/fixed/libc.a" 644
    touch -r "$top/src/libc_fixed/libc.a" "$d_root/lib/fixed/libc.a"
    echo "install.sh: $d_root/lib: cpp, c0, c1, c2, crt0.o, libc.a, fixed/libc.a"

    # the headers
    n=0
    while read -r f; do
        dd=$(dirname "$d_root/usr/include/$f")
        [ -d "$dd" ] || mkdir -p "$dd"
        put "$INCLUDE/$f" "$d_root/usr/include/$f" 644
        n=$((n + 1))
    done <<EOF
$(headers)
EOF
    echo "install.sh: $d_root/usr/include: $n headers"

    # tmp: the host's /tmp
    if [ -d "$d_root/tmp" ] && [ ! -L "$d_root/tmp" ]; then
        rmdir "$d_root/tmp" ||
            die "$d_root/tmp is a directory that is not empty"
    fi
    ln -sfn /tmp "$d_root/tmp"

    # the manual pages
    for p in $RETIRED_MAN; do
        rm -f "$d_man/$p"
    done
    n=0
    while read -r p; do
        [ -n "$p" ] || continue
        sec=${p##*.}
        mkdir -p "$d_man/man$sec"
        sed "s|^\\.ds Mr .*|.ds Mr $ROOTDIR|" "$MANSRC/$p" > "$tmp/page"
        put "$tmp/page" "$d_man/man$sec/$p" 644
        n=$((n + 1))
    done <<EOF
$(pages)
EOF
    echo "install.sh: $d_man: $n manual pages"
}

do_uninstall() {
    while read -r cmd mpath dir; do
        [ -n "$cmd" ] || continue
        rm -f "$d_bin/$cmd" "$d_root/bin/$mpath"
    done <<EOF
$COMMANDS
EOF
    while read -r mpath dir prog; do
        [ -n "$mpath" ] || continue
        rm -f "$d_root/lib/$mpath"
    done <<EOF
$PASSES
EOF
    rm -f "$d_root/lib/crt0.o" "$d_root/lib/libc.a" "$d_root/lib/fixed/libc.a"
    while read -r f; do
        [ -n "$f" ] && rm -f "$d_root/usr/include/$f"
    done <<EOF
$(headers)
EOF
    if [ -L "$d_root/tmp" ]; then
        rm -f "$d_root/tmp"
    fi
    for p in $RETIRED_MAN; do
        rm -f "$d_man/$p"
    done
    while read -r p; do
        [ -n "$p" ] && rm -f "$d_man/man${p##*.}/$p"
    done <<EOF
$(pages)
EOF
    # the root's directories, deepest first, where they are empty
    if [ -d "$d_root" ]; then
        find "$d_root" -depth -type d | while read -r dd; do
            rmdir "$dd" 2>/dev/null || true
        done
    fi
    if [ -d "$d_root" ]; then
        echo "install.sh: kept, not empty: $d_root"
        find "$d_root" ! -type d | sed 's|^|install.sh:   |'
    fi
    echo "install.sh: removed from $d_bin, $d_root and $d_man"
}

case ${1:-} in
install) do_install ;;
uninstall) do_uninstall ;;
*) die "usage: install.sh install|uninstall" ;;
esac
