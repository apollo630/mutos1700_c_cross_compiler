#!/usr/bin/env python3
"""check_kernel_mode.py - the kernel's real sources built through its
makefile in each mode, and scripts/kcmp.py accounting for the differences
(docs/TOOLCHAIN_PLAN.md, decision 13; docs/KERNEL_BUILD.md, step 7).

In a scratch kernel tree (tests/mutos_ed/check_editors.py's: the kernel's
makefile, its headers, mch.c and fakeawk) with the real kernel sources of
the tree in their directories - main.c in mdep/, sys.c, tty.c and v30ide.c
in io/ (tests/mutos_cpp/c/), and the AMX driver amx.c in io/ with the
headers it includes beside it (tests/mutos_cc/11_kernel/09_amx.c, whose
two "(int)temp++" meet C1-03) -, mutos_make builds their objects and mch's
(cc -P, em with fakeawk, cc -c) with the makefile's own CFLAGS, the rule
log on (MUTOS_RULELOG):

  1. with MUTOS_MODE=original, with MUTOS_MODE=corrected and without
     MUTOS_MODE: the build without it is the default mode's
     (tests/rules/modes.py) byte for byte;
  2. kcmp.py -t, the corrected build against the original one: amx.o
     differs, the other objects are the same; with -l and the corrected
     build's log every difference is accounted for - amx.o by C1-03,
     twice - and kcmp.py's exit status is 0; with the original build's
     log, which has no "applied" entry, the difference is not accounted
     for (exit status 1);
  3. the kernel's row of kcmp.py -l, with a kernel "mutos" in each tree
     (an object stands in for it) and conf/arith.a: the original's
     archive (tests/mutos1700_arith/) in the original tree, the corrected
     copy (src/libc_fixed/arith.a) in the corrected one - accounted for
     (amx.o and arith.a); another archive in the corrected tree - not;
  4. with CFLAGS="-c -O -K1024 -1" (docs/KERNEL_BUILD_CORRECTED.md, step
     9), in the original and in the corrected mode: kcmp.py -t -l accounts
     for amx.o by C1-03 alone - the V30 rules' entries, which both builds
     have, account for nothing - with exit status 0; the -1 build against
     the 8086 build of 1, whose objects with 80186/V30 code differ by the
     V30 rules alone: not accounted for (exit status 1).

Usage: check_kernel_mode.py [ROOT]   (default: $MUTOS_ROOT, else <tree>/mutos_root)
Exit status 1 on any failure. Python 3, standard library only.
"""
import base64
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(REPO, 'tests', 'mutos_ed'))
sys.path.insert(0, HERE)
import check_editors  # noqa: E402
import modes  # noqa: E402

KCMP = os.path.join(REPO, 'scripts', 'kcmp.py')
KSRC = os.path.join(REPO, 'tests', 'mutos_cc', '11_kernel')
SOURCES = (('main.c', 'mdep'), ('sys.c', 'io'), ('tty.c', 'io'), ('v30ide.c', 'io'))
TARGETS = ['../mdep/main.o', '../io/sys.o', '../io/tty.o', '../io/v30ide.o',
           '../io/amx.o', '../mdep/mch_M7100.o']
ORIG_ARITH = os.path.join(REPO, 'tests', 'mutos1700_arith', 'arith.a.base64.txt')
FIXED_ARITH = os.path.join(REPO, 'src', 'libc_fixed', 'arith.a')

FAILED = []
CHECKS = 0


def check(ok, what):
    global CHECKS
    CHECKS += 1
    if not ok:
        FAILED.append(what)
        print('FAILED: ' + what)
    return ok


def rd(p):
    with open(p, 'rb') as f:
        return f.read()


def tree(tmp):
    conf = check_editors.tree(tmp)
    for name, d in SOURCES:
        shutil.copy(os.path.join(REPO, 'tests', 'mutos_cpp', 'c', name),
                    os.path.join(conf, '..', d, name))
    io = os.path.join(conf, '..', 'io')
    shutil.copy(os.path.join(KSRC, '09_amx.c'), os.path.join(io, 'amx.c'))
    for n in sorted(os.listdir(KSRC)):
        if n.endswith('.h'):
            shutil.copy(os.path.join(KSRC, n), io)
    return conf


V30_CFLAGS = 'CFLAGS=-c -O -K1024 -1'


def build(tmp, root, mode, macros=()):
    """The tree built in tmp with MUTOS_MODE=mode (None: unset) and the
    makefile macros given: (conf, the rule log, exit status, output)."""
    conf = tree(tmp)
    log = os.path.join(tmp, 'rules.log')
    env = dict(os.environ, MUTOS_ROOT=root, MUTOS_RULELOG=log)
    env.pop('MUTOS_MODE', None)
    if mode is not None:
        env['MUTOS_MODE'] = mode
    r = subprocess.run([check_editors.MAKE] + list(macros) + TARGETS, cwd=conf, env=env,
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return conf, log, r.returncode, r.stdout.decode('latin-1')


def kcmp(*args):
    r = subprocess.run([sys.executable, KCMP] + list(args), capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def row(out, obj):
    for ln in out.splitlines():
        if ln.split()[:1] == [obj]:
            return ln
    return ''


def differs(line):
    """Whether kcmp.py's row reports a difference."""
    return line != '' and not line.rstrip().endswith((' same', 'not built', 'no reference'))


def main(argv):
    root = argv[0] if argv else os.environ.get('MUTOS_ROOT') or os.path.join(REPO, 'mutos_root')
    root = os.path.abspath(root)
    for t in ('cc', 'make', 'em'):
        if not os.path.exists(os.path.join(root, 'bin', t)):
            print('FAILED: %s/bin/%s missing (run make first)' % (root, t))
            return 1
    with tempfile.TemporaryDirectory(prefix='check_kernel_mode') as tmp:
        builds = {}
        for tag, mode in (('original', modes.ORIGINAL), ('corrected', modes.CORRECTED),
                          ('default', None)):
            conf, log, st, out = build(os.path.join(tmp, tag), root, mode)
            check(st == 0, 'make (%s): exit %d %r' % (tag, st, out[-300:]))
            for t in TARGETS:
                check(os.path.isfile(os.path.join(conf, t)), 'make (%s): %s missing' % (tag, t))
            builds[tag] = conf, log
        # 1. without MUTOS_MODE: the default mode's build
        dconf, _ = builds['default']
        mconf, _ = builds[modes.DEFAULT]
        for t in TARGETS:
            a, b = os.path.join(dconf, t), os.path.join(mconf, t)
            if os.path.isfile(a) and os.path.isfile(b):
                check(rd(a) == rd(b), '%s without MUTOS_MODE is not the %s mode\'s'
                      % (t, modes.DEFAULT))
        oconf, olog = builds['original']
        cconf, clog = builds['corrected']
        # 2. the objects, the differences and their accounting
        st, out = kcmp('-t', cconf, oconf)
        check(st == 1 and differs(row(out, '../io/amx.o')),
              'kcmp.py -t: amx.o not reported different: %d %r' % (st, out[-300:]))
        for t in TARGETS:
            if t != '../io/amx.o':
                check(' same' in row(out, t), 'kcmp.py -t: %r' % row(out, t))
        st, out = kcmp('-t', cconf, oconf, '-l', clog)
        check(st == 0 and 'accounted for: C1-03 2' in row(out, '../io/amx.o'),
              'kcmp.py -t -l: amx.o not accounted for by C1-03: %d %r'
              % (st, row(out, '../io/amx.o') or out[-300:]))
        st, out = kcmp('-t', cconf, oconf, '-l', olog)
        check(st == 1 and differs(row(out, '../io/amx.o')) and
              'accounted' not in row(out, '../io/amx.o'),
              'kcmp.py -t -l with the original build\'s log: %d %r'
              % (st, row(out, '../io/amx.o')))
        # 3. the kernel's row: amx.o stands in for the kernel "mutos"
        for conf in (oconf, cconf):
            shutil.copy(os.path.join(conf, '../io/amx.o'), os.path.join(conf, 'mutos'))
        with open(ORIG_ARITH, 'rb') as f:
            orig_arith = base64.b64decode(f.read())
        with open(os.path.join(oconf, 'arith.a'), 'wb') as f:
            f.write(orig_arith)
        shutil.copy(FIXED_ARITH, os.path.join(cconf, 'arith.a'))
        st, out = kcmp('-t', cconf, oconf, '-l', clog)
        check(st == 0 and 'accounted for: 1 object(s), arith.a, the corrected copy'
              in row(out, 'mutos'),
              'kcmp.py -l, the kernel: %d %r' % (st, row(out, 'mutos')))
        with open(os.path.join(cconf, 'arith.a'), 'wb') as f:
            f.write(orig_arith + b'\n')
        st, out = kcmp('-t', cconf, oconf, '-l', clog)
        check(st == 1 and 'not the corrected copy' in row(out, 'mutos'),
              'kcmp.py -l, the kernel with another arith.a: %d %r' % (st, row(out, 'mutos')))
        # 4. with -1 in both builds: the V30 rules account for nothing
        v30 = {}
        for tag, mode in (('original', modes.ORIGINAL), ('corrected', modes.CORRECTED)):
            conf, log, st, out = build(os.path.join(tmp, tag + '-1'), root, mode, [V30_CFLAGS])
            check(st == 0 and '80186/V30 instructions' in out,
                  'make %s (%s): exit %d %r' % (V30_CFLAGS, tag, st, out[-300:]))
            v30[tag] = conf, log
        o1conf, _ = v30['original']
        c1conf, c1log = v30['corrected']
        st, out = kcmp('-t', c1conf, o1conf, '-l', c1log)
        amx = row(out, '../io/amx.o')
        check(st == 0 and amx.endswith('accounted for: C1-03 2'),
              'kcmp.py -t -l with -1: amx.o not accounted for by C1-03 alone: %d %r'
              % (st, amx or out[-300:]))
        for t in TARGETS:
            if t != '../io/amx.o':
                check(' same' in row(out, t), 'kcmp.py -t -l with -1: %r' % row(out, t))
        st, out = kcmp('-t', c1conf, oconf, '-l', c1log)
        tty = row(out, '../io/tty.o')
        check(st == 1 and differs(tty) and 'accounted' not in tty,
              'kcmp.py -t -l, the -1 build against the 8086 build: %d %r' % (st, tty))
    print('check_kernel_mode: the default the %s mode; %d checks, %d failed'
          % (modes.DEFAULT, CHECKS, len(FAILED)))
    return 1 if FAILED else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
