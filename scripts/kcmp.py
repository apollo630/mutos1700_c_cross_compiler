#!/usr/bin/env python3
"""kcmp.py - compare the objects of a MUTOS kernel build with reference objects.

Step 6 of docs/KERNEL_BUILD.md: after the MUTOS kernel's own conf/Makefile
has run through mutos_make (the 7100 configuration, "TYP = M7100"), every
object it made is compared with the real-hardware object of
tests/mutos_as/kernel_opt/ (made with exactly that configuration), or with
the same file of another build.

Usage:
    kcmp.py CONF REFDIR            every object of the 7100 build against
                                   REFDIR/<name>.o.golden (the repo's
                                   tests/mutos_as/kernel_opt)
    kcmp.py -t CONF REFCONF        every object and the kernel "mutos" against
                                   the same files of another build (REFCONF is
                                   that tree's conf/ directory)
    kcmp.py -t CONF REFCONF -l LOG the same, CONF built in the corrected mode
                                   with the rule log LOG (MUTOS_RULELOG),
                                   REFCONF in the original mode with the
                                   same CFLAGS: every difference must be
                                   accounted for
    kcmp.py A B                    two objects or two kernels

CONF is the kernel's conf/ directory after "make". An object counts as the same
when its header (but the symbol table's size), its text and data and its
relocation (an external relocation by its symbol's name) are the reference's.
The symbol tables are compared apart: the repo's goldens were assembled
without -C, so they carry the local L symbols that cc's "as -gC" leaves out.

With -l (docs/KERNEL_BUILD.md, step 7; docs/TOOLCHAIN_PLAN.md, step F5) an
object that differs is accounted for when the rule log has an "applied"
entry of a correction of c1 or c2 for its source (src=, the source cc
compiled: its name the object's, or the object's up to its configuration
suffix - cons_M7100.o from cons_NOBIOS.c, intr_AC.o from intr.c). The
entries of the V30 rules (V30-PUSH, V30-SHIFT, V30-IMUL) account for
nothing: both builds are made with the same CFLAGS, so with -1
(docs/KERNEL_BUILD_CORRECTED.md, step 9) the reference has them too, and
without -1 they are not applied. The kernel "mutos" is accounted for when
every object that differs is accounted for and something differs - an
object, or conf/arith.a, which must then be the corrected copy the
repository builds (src/libc_fixed/arith.a: L-04, L-08 of
docs/MUTOS_ORIGINAL_BUGS.md).
An entry of as or ld names no source: an object that differs by one alone
stays DIFFERENT, for a person to read the log.

Exit status: 0 all the same (with -l: every difference accounted for), 1 a
difference (with -l: one not accounted for), 2 a usage error.
"""
import os
import struct
import sys

# object of the build (relative to conf/) -> name of the reference
OBJECTS = [
    ('symtab_M7100.o', 'symtab'), ('c_M7100.o', 'c'),
    ('../mdep/mch_M7100.o', 'mch'), ('../mdep/gcpc_NOBIOS.o', 'gcpc'),
    ('../mdep/genio_M7100.o', 'genio'),
] + [('../mdep/%s.o' % n, n) for n in (
    'debug', 'main', 'trap', 'machdep', 'sbreak', 'physio', 'text',
    'dosent', 'load86', 'msdos', 'kdebug')] + [
    ('../io/intr_AC.o', 'intr'), ('../io/cons_M7100.o', 'cons_NOBIOS'),
] + [('../io/%s.o' % n, n) for n in (
    'lp_AC', 'bus', 'amx', 'k5170', 'ifss', 'v24', 'ifsp', 'v30ide',
    'mem', 'sys', 'tty', 'delay', 'dsort', 'ramfl', 'dlock')] + [
    ('../cfg/clp_AC.o', 'clp'),
] + [('../cfg/%s.o' % n, n) for n in (
    'c5170', 'casp', 'camx', 'cram', 'ccons')] + [
    ('../sys/%s.o' % n, n) for n in (
    'acct', 'alloc', 'bio', 'clocal', 'clock', 'fio', 'iget', 'malloc',
    'nami', 'pipe', 'prf', 'prim', 'rdwri', 'sig', 'slp', 'subr', 'sys1',
    'sys2', 'sys3', 'sys4', 'sysent', 'sysx')]


def aout(b):
    """header words, text+data, relocation, symbols (12 bytes each)."""
    if len(b) < 16:
        raise ValueError('shorter than an a.out header')
    h = struct.unpack_from('<8H', b, 0)
    t, d, syms = h[1], h[2], h[4]
    norel = h[7] & 1
    body = b[16:16 + t + d]
    reloc = b'' if norel else b[16 + t + d:16 + 2 * (t + d)]
    off = 16 + (t + d) * (1 if norel else 2)
    st = [b[off + i:off + i + 12] for i in range(0, syms, 12)]
    return h, body, reloc, st


def named(rel, st):
    """relocation words, an external one by its symbol's name (bits 4-14)."""
    out = []
    for i in range(0, len(rel), 2):
        r = struct.unpack_from('<H', rel, i)[0]
        if r & 0x0e == 0x08:
            k = (r >> 4) & 0x7ff
            out.append((r & 0x800f, st[k][:8] if k < len(st) else k))
        else:
            out.append(r)
    return out


def local_l(s):
    typ = struct.unpack_from('<H', s, 8)[0]
    return s[:1] == b'L' and (typ & 0x20) == 0 and (typ & 0x1f) != 0


def compare(new, ref):
    """'same' or a short reason."""
    h, body, reloc, syms = aout(new)
    gh, gbody, greloc, gsyms = aout(ref)
    if h[:4] != gh[:4] or h[5:] != gh[5:]:
        return 'header: text %d data %d bss %d, reference %d %d %d' % (
            h[1], h[2], h[3], gh[1], gh[2], gh[3])
    if body != gbody:
        n = next(i for i in range(len(body)) if body[i] != gbody[i])
        seg = 'text' if n < h[1] else 'data'
        off = n if n < h[1] else n - h[1]
        return 'text/data differ (first at %s 0x%04x)' % (seg, off)
    if named(reloc, syms) != named(greloc, gsyms):
        return 'relocation differs'
    if syms != gsyms and syms != [s for s in gsyms if not local_l(s)]:
        return 'same code, symbol table differs'
    return 'same'


def rd(p):
    with open(p, 'rb') as f:
        return f.read()


REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FIXED_ARITH = os.path.join(REPO, 'src', 'libc_fixed', 'arith.a')


def applied_by_source(log):
    """{source stem: {rule: count}} of the log's "applied" entries of the
    corrections of c1 and c2 (the V30 rules' entries, which both builds
    have with -1, and c2's chunk=1 entries, a function's range, left out)."""
    out = {}
    with open(log, encoding='latin-1') as f:
        for line in f:
            parts = line.split()
            if len(parts) < 3 or parts[0] not in ('c1', 'c2') or parts[2] != 'applied':
                continue
            if parts[1].startswith('V30-'):
                continue
            keys = dict(p.split('=', 1) for p in parts[3:] if '=' in p)
            if keys.get('chunk') == '1' or 'src' not in keys:
                continue
            stem = os.path.splitext(os.path.basename(keys['src']))[0]
            rules = out.setdefault(stem, {})
            rules[parts[1]] = rules.get(parts[1], 0) + 1
    return out


def accounted(obj, name, applied):
    """The rules that account for the object's difference, or None."""
    stem = os.path.splitext(os.path.basename(obj))[0]
    rules = {}
    for s in {stem, name, stem.split('_')[0]}:
        for rule, n in applied.get(s, {}).items():
            rules[rule] = rules.get(rule, 0) + n
    return rules or None


def main(argv):
    log = None
    if '-l' in argv:
        i = argv.index('-l')
        if i + 1 >= len(argv):
            sys.stderr.write(__doc__)
            return 2
        log = argv[i + 1]
        argv = argv[:i] + argv[i + 2:]
    tree = len(argv) == 4 and argv[1] == '-t'
    if tree:
        argv = argv[:1] + argv[2:]
    if len(argv) != 3 or (log is not None and not tree):
        sys.stderr.write(__doc__)
        return 2
    applied = applied_by_source(log) if log is not None else None
    a, b = argv[1], argv[2]
    if not tree and os.path.isfile(a) and os.path.isfile(b):
        r = compare(rd(a), rd(b))
        print(r)
        return 0 if r == 'same' else 1
    if not (os.path.isdir(a) and os.path.isdir(b)):
        sys.stderr.write(__doc__)
        return 2
    counts = {}
    bad = 0
    differ = unaccounted = 0
    arith = None
    if applied is not None:
        pa, pb = os.path.join(a, 'arith.a'), os.path.join(b, 'arith.a')
        if os.path.isfile(pa) and os.path.isfile(pb) and rd(pa) != rd(pb):
            arith = os.path.isfile(FIXED_ARITH) and rd(pa) == rd(FIXED_ARITH)
    for obj, name in OBJECTS + ([('mutos', 'mutos')] if tree else []):
        p = os.path.join(a, obj)
        ref = None
        cands = [obj] if tree else [name + '.o.golden']
        for cand in cands:
            if os.path.isfile(os.path.join(b, cand)):
                ref = os.path.join(b, cand)
                break
        if not os.path.isfile(p):
            r = 'not built'
        elif ref is None:
            r = 'no reference'
        else:
            try:
                r = compare(rd(p), rd(ref))
            except (ValueError, struct.error, IndexError) as e:
                r = 'unreadable: %s' % e
        key = r if r in ('same', 'not built', 'no reference') else 'DIFFERENT'
        if key == 'DIFFERENT' and applied is not None:
            if obj == 'mutos':
                if not unaccounted and arith is not False and (differ or arith):
                    key = 'accounted for'
                    r += '; accounted for: %s' % ', '.join(
                        (['%d object(s)' % differ] if differ else []) +
                        (['arith.a, the corrected copy'] if arith else []))
                elif arith is False:
                    r += '; arith.a differs and is not the corrected copy'
            else:
                differ += 1
                rules = accounted(obj, name, applied)
                if rules:
                    key = 'accounted for'
                    r += '; accounted for: %s' % ', '.join(
                        '%s %d' % (k, rules[k]) for k in sorted(rules))
                else:
                    unaccounted += 1
        counts[key] = counts.get(key, 0) + 1
        if key == 'DIFFERENT':
            bad += 1
        print('%-24s %-14s %s' % (obj, name, r))
    print()
    print(', '.join('%s: %d' % (k, counts[k]) for k in sorted(counts)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
