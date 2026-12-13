#!/usr/bin/env python3
"""check_install.py - "make install" and "make uninstall" (scripts/install.sh).

docs/TOOLCHAIN_PLAN.md, decision 17 (2026-12-05). One installation, staged
and then moved into place as a package would be: scripts/install.sh install
with PREFIX=<tmp>/usr and DESTDIR=<tmp>/stage builds the tools again, with
<tmp>/usr/lib/mutos_root as their root, and puts them under
<tmp>/stage<tmp>/usr; the check moves that tree to <tmp>/usr, where the
tools look for their root, and checks:

  1. the files: bin/ holds the thirteen commands (mutos_cc .. mutos_em) and
     nothing else; the root's bin/ links to them, relative, under the names
     the build tree's root (mutos_root/bin/) has; its lib/ has the passes as
     programs (not links) under the names of the build tree's root's lib/
     links, crt0.o and libc.a the references of tests/ (libc.a with its
     __.SYMDEF time), fixed/libc.a the corrected copy src/libc_fixed/ built,
     with its time; usr/include/ is mutos/mutos_include/usr/include/ file for
     file, usr/lib/ is empty, tmp is a link to /tmp, and nothing else is
     there; share/man/manN/ holds every page of the pages given to the
     install - man/ and a page of the check's that defines the string Mr -
     with Mr's value the installed root, every other line as it is; a page
     in section 1 for every command, and every page a page refers to as
     mutos_<name>(N) among them; nothing was put outside
     <tmp>/stage<tmp>/usr;
  2. the root compiled in: no installed file holds the build tree's root
     (<tree>/mutos_root) or the staging directory, and each tool that looks
     up the root - cc, cpp, as, ld, ar, ranlib, make, strip, ed, em and the
     script lorder - holds the installed one;
  3. the tools, run from the installed bin/ with MUTOS_ROOT, MUTOS_MODE and
     MUTOS_RULELOG unset (cc's passes and headers from the installed root):
     a program with <stdio.h>, <sys/types.h> and <sys/stat.h> and the
     corpus's 08_float/01_floatbas.c compiled and linked as the build tree's
     tools with their root compile and link them, byte for byte, without a
     switch, with -O, with -H and with -O -1; a library made by mutos_ar and
     mutos_ranlib (which runs the root's bin/ar), put into the installed
     root's usr/lib/ and linked with -lx - the program the build tree's cc
     links from the archive by name; mutos_make running "cc" from a makefile
     (the root's bin/ first in the PATH): the same program; mutos_lorder
     (the root's bin/nm), mutos_nm, mutos_size and mutos_strip (its
     temporary file under the root's tmp, so in /tmp) as the build tree's;
     mutos_ed writing a file (its temporary file the same way);
  4. uninstall: with the library still in usr/lib/, everything installed is
     gone - the commands, the pages, the root's files, links and empty
     directories - but the library and the directories above it; with the
     library removed, a second uninstall removes the root.

Usage: check_install.py
Exit status 1 on any failure.
"""
import base64
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..'))
TREE_ROOT = os.path.join(REPO, 'mutos_root')
INSTALL_SH = os.path.join(REPO, 'scripts', 'install.sh')
INCLUDE = os.path.join(REPO, 'mutos', 'mutos_include', 'usr', 'include')
FIXED = os.path.join(REPO, 'src', 'libc_fixed', 'libc.a')
FLOATBAS = os.path.join(REPO, 'tests', 'mutos_cc', '08_float', '01_floatbas.c')
SYMDEF_TIME = 602282477

COMMANDS = ('mutos_cc', 'mutos_as', 'mutos_ld', 'mutos_ar', 'mutos_ranlib',
            'mutos_make', 'mutos_nm', 'mutos_size', 'mutos_strip',
            'mutos_tsort', 'mutos_lorder', 'mutos_ed', 'mutos_em')
# the tools that look up the root (src/h/mutos_root.h), and lorder's script
ROOTED = ('bin/mutos_cc', 'bin/mutos_as', 'bin/mutos_ld', 'bin/mutos_ar',
          'bin/mutos_ranlib', 'bin/mutos_make', 'bin/mutos_strip',
          'bin/mutos_ed', 'bin/mutos_em', 'bin/mutos_lorder',
          'lib/mutos_root/lib/cpp')

HELLO_C = '''#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>

main()
{
	struct stat st;
	long n;

	n = 70000L;
	printf("hello, %d %d %ld\\n", BUFSIZ, sizeof st, n / 7);
}
'''
LIB_A = 'twice(n) { return n + n; }\n'
LIB_B = 'thrice(n) { return twice(n) + n; }\n'
MAIN_C = 'main() { return thrice(14); }\n'
MAKEFILE = 'prog: main.o\n\tcc -o prog main.o -lx\n'
# a page that defines Mr, as the manual pages may (scripts/install.sh)
TEST_PAGE = ('.ds Mr /usr/local/lib/mutos_root\n'
             '.TH MUTOS_INSTALLTEST 7\n'
             '.SH FILES\n'
             '\\*(Mr/lib/c0\n'
             '.\\" .ds Mr is replaced only at the start of a line\n')

FAILED = []
CHECKS = 0


def check(ok, what):
    global CHECKS
    CHECKS += 1
    if not ok:
        FAILED.append(what)
        print('FAILED: ' + what)
    return ok


def read(path):
    with open(path, 'rb') as f:
        return f.read()


def decoded(rel):
    return base64.b64decode(read(os.path.join(REPO, rel)))


def tool_env(**extra):
    """The environment of a tool: no MUTOS_ROOT, MUTOS_MODE, MUTOS_RULELOG."""
    e = {k: v for k, v in os.environ.items()
         if k not in ('MUTOS_ROOT', 'MUTOS_MODE', 'MUTOS_RULELOG')}
    e.update(extra)
    return e


def run(argv, cwd, env, stdin=None):
    return subprocess.run(argv, cwd=cwd, env=env, input=stdin,
                          capture_output=True)


def files_under(top):
    """Every path under top, relative, with '/' after a directory."""
    out = set()
    for d, dirs, files in os.walk(top):
        rel = os.path.relpath(d, top)
        for n in dirs:
            p = os.path.join(d, n)
            r = os.path.normpath(os.path.join(rel, n))
            out.add(r if os.path.islink(p) else r + '/')
        for n in files:
            out.add(os.path.normpath(os.path.join(rel, n)))
    return out


def install(action, prefix, destdir, mansrc):
    env = {k: v for k, v in os.environ.items()
           if k not in ('MAKEFLAGS', 'MFLAGS', 'MAKELEVEL', 'MAKEFILES')}
    env.update(PREFIX=prefix, DESTDIR=destdir, MANSRC=mansrc,
               MAKEFLAGS='-j%d' % min(8, os.cpu_count() or 1))
    for k in ('BINDIR', 'ROOTDIR', 'MANDIR'):
        env.pop(k, None)
    r = run(['sh', INSTALL_SH, action], REPO, env)
    check(r.returncode == 0, 'install.sh %s: exit status %d\n%s' % (
        action, r.returncode, (r.stdout + r.stderr).decode(errors='replace')[-3000:]))
    return r


def check_files(usr, mansrc):
    print('== the files ==')
    root = os.path.join(usr, 'lib', 'mutos_root')
    tree_bin = sorted(os.listdir(os.path.join(TREE_ROOT, 'bin')))
    tree_lib = sorted(n for n in os.listdir(os.path.join(TREE_ROOT, 'lib'))
                      if os.path.islink(os.path.join(TREE_ROOT, 'lib', n)))
    links = {}
    for n in tree_bin:
        p = os.path.join(root, 'bin', n)
        links[n] = os.readlink(p) if os.path.islink(p) else None
    check(len(tree_bin) == len(COMMANDS),
          'the build tree\'s root has %d commands in bin/, the install %d'
          % (len(tree_bin), len(COMMANDS)))
    check(sorted(links.values(), key=str) ==
          sorted('../../../bin/' + c for c in COMMANDS),
          'root bin/: relative links to the thirteen commands under the '
          'tree root\'s names: %s' % links)
    for n, target in links.items():
        if target is None:
            continue
        tree_target = os.path.basename(os.readlink(os.path.join(TREE_ROOT, 'bin', n)))
        check(os.path.basename(target) == tree_target,
              'root bin/%s -> %s, the tree root\'s -> %s' % (n, target, tree_target))
    for c in COMMANDS:
        p = os.path.join(usr, 'bin', c)
        check(os.path.isfile(p) and not os.path.islink(p)
              and os.stat(p).st_mode & 0o777 == 0o755,
              'bin/%s a program, mode 755' % c)
    for n in tree_lib:
        p = os.path.join(root, 'lib', n)
        check(os.path.isfile(p) and not os.path.islink(p)
              and os.stat(p).st_mode & 0o777 == 0o755,
              'root lib/%s a program (not a link), mode 755' % n)
    check(read(os.path.join(root, 'lib', 'crt0.o')) ==
          decoded('tests/mutos1700_crt0/crt0.o.base64.txt'), 'lib/crt0.o')
    libc = os.path.join(root, 'lib', 'libc.a')
    check(read(libc) == decoded('tests/mutos1700_libc/libc.a.base64.txt'),
          'lib/libc.a')
    check(int(os.stat(libc).st_mtime) == SYMDEF_TIME,
          'lib/libc.a has its __.SYMDEF time: %d' % os.stat(libc).st_mtime)
    fixed = os.path.join(root, 'lib', 'fixed', 'libc.a')
    check(read(fixed) == read(FIXED), 'lib/fixed/libc.a is src/libc_fixed/libc.a')
    check(int(os.stat(fixed).st_mtime) == int(os.stat(FIXED).st_mtime),
          'lib/fixed/libc.a has the time of src/libc_fixed/libc.a')
    headers = {os.path.relpath(os.path.join(d, n), INCLUDE)
               for d, _, fs in os.walk(INCLUDE) for n in fs}
    for h in sorted(headers):
        p = os.path.join(root, 'usr', 'include', h)
        if not check(os.path.isfile(p) and read(p) == read(os.path.join(INCLUDE, h)),
                     'usr/include/%s' % h):
            break
    check(os.path.islink(os.path.join(root, 'tmp'))
          and os.readlink(os.path.join(root, 'tmp')) == '/tmp', 'tmp -> /tmp')
    check(os.path.isdir(os.path.join(root, 'usr', 'lib'))
          and not os.listdir(os.path.join(root, 'usr', 'lib')), 'usr/lib/ empty')
    want = {'bin/', 'lib/', 'lib/fixed/', 'lib/fixed/libc.a', 'lib/crt0.o',
            'lib/libc.a', 'tmp', 'usr/', 'usr/lib/', 'usr/include/'}
    want |= {'bin/' + n for n in tree_bin} | {'lib/' + n for n in tree_lib}
    for h in headers:
        want.add('usr/include/' + h)
        d = os.path.dirname(h)
        while d:
            want.add('usr/include/' + d + '/')
            d = os.path.dirname(d)
    have = files_under(root)
    check(have == want, 'the root holds what it should: extra %s, missing %s'
          % (sorted(have - want), sorted(want - have)))
    check(set(os.listdir(os.path.join(usr, 'bin'))) == set(COMMANDS),
          'bin/ holds the commands alone: %s' % sorted(os.listdir(os.path.join(usr, 'bin'))))

    pages = sorted(n for n in os.listdir(mansrc) if n[-2:-1] == '.' and n[-1] in '123456789')
    man = os.path.join(usr, 'share', 'man')
    have = files_under(man)
    want = {p for n in pages for p in ('man%s/' % n[-1], 'man%s/%s' % (n[-1], n))}
    check(have == want, 'share/man/ holds the pages: extra %s, missing %s'
          % (sorted(have - want), sorted(want - have)))
    for n in pages:
        p = os.path.join(man, 'man' + n[-1], n)
        if not os.path.isfile(p):
            continue
        src = read(os.path.join(mansrc, n))
        if src.startswith(b'.ds Mr ') or b'\n.ds Mr ' in src:
            lines = src.split(b'\n')
            k = [i for i, l in enumerate(lines) if l.startswith(b'.ds Mr ')]
            check(len(k) == 1, 'man%s/%s defines Mr once' % (n[-1], n))
            lines[k[0]] = b'.ds Mr ' + root.encode()
            src = b'\n'.join(lines)
        if n == 'mutos_installtest.7':
            check(src.count(root.encode()) == 1, 'the test page\'s Mr: one line')
        check(read(p) == src, 'man%s/%s: the page, Mr the installed root' % (n[-1], n))
        check(os.stat(p).st_mode & 0o777 == 0o644, 'man%s/%s mode 644' % (n[-1], n))
    # every installed command has its page in section 1 (decision 17,
    # docs/TOOLCHAIN_PLAN.md, section 8.2), and every page of man/ that
    # another page refers to as name(N) is there
    check(set(c + '.1' for c in COMMANDS) <= set(pages),
          'a page in section 1 for every command: missing %s'
          % sorted(set(c + '.1' for c in COMMANDS) - set(pages)))
    refs = set()
    for n in pages:
        for m in re.finditer(rb'\b(mutos_[a-z_.0-9]+) ?\(([1-9])\)',
                             read(os.path.join(mansrc, n)).replace(b'\\', b'')):
            refs.add(m.group(1).decode() + '.' + m.group(2).decode())
    check(refs <= set(pages), 'the pages refer to pages that are there: missing %s'
          % sorted(refs - set(pages)))


def check_compiled_in(usr, stage):
    print('== the root compiled in ==')
    root = os.path.join(usr, 'lib', 'mutos_root')
    for d, _, fs in os.walk(usr):
        for n in fs:
            p = os.path.join(d, n)
            if os.path.islink(p):
                continue
            data = read(p)
            rel = os.path.relpath(p, usr)
            check(TREE_ROOT.encode() not in data,
                  '%s does not name the build tree\'s root' % rel)
            check(stage.encode() not in data,
                  '%s does not name the staging directory' % rel)
    for rel in ROOTED:
        check(root.encode() in read(os.path.join(usr, rel)),
              '%s holds the installed root %s' % (rel, root))


def check_tools(usr, work):
    print('== the tools, installed and of the build tree ==')
    ibin = os.path.join(usr, 'bin')
    root = os.path.join(usr, 'lib', 'mutos_root')
    ienv = tool_env()
    tenv = tool_env(MUTOS_ROOT=TREE_ROOT)
    tcc = os.path.join(REPO, 'src', 'mutos_cc', 'mutos_cc')

    def both(name, argv_i, argv_t, out, setup=None, stdin=None):
        """Runs argv_i (installed) and argv_t (tree) in two directories;
        the file out and the output must be the same."""
        res = []
        for side, argv, env in (('i', argv_i, ienv), ('t', argv_t, tenv)):
            d = os.path.join(work, name + '.' + side)
            os.makedirs(d)
            if setup:
                setup(d)
            r = run(argv, d, env, stdin)
            body = read(os.path.join(d, out)) if out and os.path.exists(
                os.path.join(d, out)) else None
            res.append((r.returncode, r.stdout, r.stderr, body))
        ok = res[0] == res[1] and res[0][0] == 0 and (out is None or res[0][3])
        check(ok, '%s: installed and tree the same, status 0: %s / %s'
              % (name, res[0][:3], res[1][:3]))
        return res[0]

    def put(name, text):
        def setup(d):
            with open(os.path.join(d, name), 'w') as f:
                f.write(text)
        return setup

    for flags in ([], ['-O'], ['-H'], ['-O', '-1']):
        tag = 'hello' + ''.join(flags)
        both(tag, [os.path.join(ibin, 'mutos_cc')] + flags + ['-o', 'a', 'h.c'],
             [tcc] + flags + ['-o', 'a', 'h.c'], 'a', put('h.c', HELLO_C))
    # by its short name in the work directory: given whole, the path of the
    # repository would be part of the source's name, and a name of 64
    # characters or more runs over c0's filename[64] (C0-09) - a valid
    # program then fails with "Symbol table overflow"
    def floatbas(d):
        shutil.copy(FLOATBAS, d)
    both('floatbas', [os.path.join(ibin, 'mutos_cc'), '-O', '-o', 'a',
                      '01_floatbas.c'],
         [tcc, '-O', '-o', 'a', '01_floatbas.c'], 'a', floatbas)

    # a library: made with the installed ar and ranlib, into usr/lib/
    lib = os.path.join(work, 'lib')
    os.makedirs(lib)
    for n, text in (('a.c', LIB_A), ('b.c', LIB_B), ('main.c', MAIN_C)):
        with open(os.path.join(lib, n), 'w') as f:
            f.write(text)
    steps = ([os.path.join(ibin, 'mutos_cc'), '-c', 'a.c', 'b.c', 'main.c'],
             [os.path.join(ibin, 'mutos_ar'), 'rc', 'libx.a', 'b.o', 'a.o'],
             [os.path.join(ibin, 'mutos_ranlib'), 'libx.a'])
    for argv in steps:
        r = run(argv, lib, ienv)
        check(r.returncode == 0 and not r.stderr, '%s: %s' % (
            ' '.join(os.path.basename(a) for a in argv[:2]), r))
    shutil.copy2(os.path.join(lib, 'libx.a'), os.path.join(root, 'usr', 'lib', 'libx.a'))
    r = run([os.path.join(ibin, 'mutos_cc'), '-o', 'prog', 'main.o', '-lx'], lib, ienv)
    check(r.returncode == 0 and not r.stdout and not r.stderr,
          'cc -lx with usr/lib/libx.a of the installed root: %s' % (r,))
    r = run([tcc, '-o', 'prog.t', 'main.o', 'libx.a'], lib, tenv)
    check(r.returncode == 0, 'the tree\'s cc with libx.a: %s' % (r,))
    prog = read(os.path.join(lib, 'prog')) if os.path.exists(os.path.join(lib, 'prog')) else None
    check(prog is not None and prog == read(os.path.join(lib, 'prog.t')),
          'cc -lx: the program the tree\'s cc links from libx.a')

    # make, with "cc" the root's bin/cc
    mk = os.path.join(work, 'make')
    os.makedirs(mk)
    shutil.copy(os.path.join(lib, 'main.c'), mk)
    with open(os.path.join(mk, 'makefile'), 'w') as f:
        f.write(MAKEFILE)
    r = run([os.path.join(ibin, 'mutos_make')], mk, ienv)
    check(r.returncode == 0 and os.path.exists(os.path.join(mk, 'prog'))
          and read(os.path.join(mk, 'prog')) == prog,
          'mutos_make: cc -c and cc -o through the root\'s bin/: %s' % (r,))

    for tool, args, out in (('mutos_lorder', ['a.o', 'b.o', 'main.o'], None),
                            ('mutos_nm', ['-g', 'libx.a'], None),
                            ('mutos_size', ['prog'], None)):
        ri = run([os.path.join(ibin, tool)] + args, lib, ienv)
        tt = os.path.join(REPO, 'src', tool, tool)
        rt = run([tt] + args, lib, tenv)
        check(ri.returncode == 0 and (ri.returncode, ri.stdout, ri.stderr) ==
              (rt.returncode, rt.stdout, rt.stderr),
              '%s: installed and tree the same: %s / %s' % (tool, ri, rt))

    def prog_copy(d):
        shutil.copy(os.path.join(lib, 'prog'), os.path.join(d, 'p'))
    both('strip', [os.path.join(ibin, 'mutos_strip'), 'p'],
         [os.path.join(REPO, 'src', 'mutos_strip', 'mutos_strip'), 'p'], 'p', prog_copy)
    r = both('ed', [os.path.join(ibin, 'mutos_ed'), '-'],
             [os.path.join(REPO, 'src', 'mutos_ed', 'mutos_ed'), '-'], 'f',
             stdin=b'a\nhello, MUTOS\n.\nw f\nq\n')
    check(r[3] == b'hello, MUTOS\n', 'mutos_ed wrote the file: %r' % (r[3],))


def check_uninstall(prefix, usr, mansrc):
    print('== uninstall ==')
    root = os.path.join(usr, 'lib', 'mutos_root')
    install('uninstall', prefix, '', mansrc)
    check(files_under(usr) == {'bin/', 'lib/', 'lib/mutos_root/',
                               'lib/mutos_root/usr/', 'lib/mutos_root/usr/lib/',
                               'lib/mutos_root/usr/lib/libx.a',
                               'share/', 'share/man/'} |
          {'share/man/man%s/' % n[-1] for n in os.listdir(mansrc)
           if n[-2:-1] == '.' and n[-1] in '123456789'},
          'uninstall left the library in usr/lib/ and the directories: %s'
          % sorted(files_under(usr)))
    os.remove(os.path.join(root, 'usr', 'lib', 'libx.a'))
    install('uninstall', prefix, '', mansrc)
    check(not os.path.exists(root), 'a second uninstall removed the root')


def main(argv):
    if len(argv) != 1:
        print(__doc__)
        return 2
    for p in (os.path.join(TREE_ROOT, 'bin'), FIXED):
        if not os.path.exists(p):
            print('check_install.py: no %s - run "make" first' % p)
            return 1
    tmp = tempfile.mkdtemp(prefix='mutos_install_check.')
    try:
        prefix = os.path.join(tmp, 'usr')
        stage = os.path.join(tmp, 'stage')
        mansrc = os.path.join(tmp, 'man')
        shutil.copytree(os.path.join(REPO, 'man'), mansrc)
        with open(os.path.join(mansrc, 'mutos_installtest.7'), 'w') as f:
            f.write(TEST_PAGE)
        print('== install.sh install, PREFIX=%s DESTDIR=%s ==' % (prefix, stage))
        install('install', prefix, stage, mansrc)
        if FAILED:
            return 1
        staged = files_under(stage)
        under = prefix.lstrip('/')
        outside = sorted(p for p in staged
                         if not (p.rstrip('/') == under
                                 or p.startswith(under + '/')
                                 or under.startswith(p.rstrip('/') + '/')))
        check(not outside, 'DESTDIR: nothing outside %s: %s' % (under, outside))
        shutil.move(os.path.join(stage, under), prefix)
        check_files(prefix, mansrc)
        check_compiled_in(prefix, stage)
        work = os.path.join(tmp, 'work')
        os.makedirs(work)
        check_tools(prefix, work)
        check_uninstall(prefix, prefix, mansrc)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print('check_install.py: %d checks, %d failed' % (CHECKS, len(FAILED)))
    return 1 if FAILED else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
