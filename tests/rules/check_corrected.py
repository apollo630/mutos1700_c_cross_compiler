#!/usr/bin/env python3
"""check_corrected.py - the corrections of the corrected mode compute what
C says, and link as a link must end (docs/RULES.md; docs/TOOLCHAIN_PLAN.md,
section 7.2, "Semantics instead of bytes where no golden can exist").

tests/rules/check_accounting.py shows that every byte the corrected mode
changes belongs to a rule; this script shows that what the rules write is
right. Two parts:

  * Triggers: for each active correction of docs/RULES.md, small programs
    that meet the bug, compiled by mutos_cc as the original does
    (MUTOS_MODE=original), with -H, with -F, with MUTOS_MODE=corrected and
    without a switch or MUTOS_MODE, c1's code ("cc -S") executed by
    tests/mutos_cc/fuzz/x86sim.py: main()'s value must be the original's
    as pinned here (a wrong value, the message x86sim.py stops with, or -
    "cc: ..." - the message with which c1 refuses the program, as the port
    does where the original's result depends on state it does not model)
    in the original mode and with -H, and C's with -F; -F and
    MUTOS_MODE=corrected must give the same code, and so must -H and
    MUTOS_MODE=original; without a switch the code is the default mode's
    (tests/rules/modes.py: DEFAULT). A correction of libc.a's runtime that
    c1 re-enacts in its folding has a trigger whose constants c1 folds:
    with -F the value C gives, which is what the corrected copy of libc.a
    computes at run time. With --realbin the programs are also linked ("cc -o"
    and, through c2, "cc -O -o") against the MUTOS root's crt0.o and
    libc.a and run under tests/realbin/mutosemu.py (which needs the
    Python module unicorn): with -F the exit status must be C's value
    (modulo 256) with and without c2, in the original mode the original's
    where one is pinned.
  * The triggers of the corrections that change how a compilation ends,
    not what a program computes (since step F6): a command line of
    mutos_cc in a scratch directory, in the same five ways; its exit
    status, what cc and the passes write and the files it leaves as pinned
    for the original mode and for the corrected one - with stand-ins for
    the passes where it is the names they get that count; a .s with -F, where
    the trigger says so, the twin's, its source with what the correction
    stands in for written out (C1-10: 1.0 for each constant atof() cannot
    convert).
  * The triggers of ld's corrections: links run by mutos_ld in the same
    five ways. In the original mode and with -H the link must end as the
    original's does, as pinned here (its exit status, whether the output
    is made executable, its messages), with -F and MUTOS_MODE=corrected as
    pinned for the corrected mode, without a switch as the default mode's
    run (its rule log too); the output's bytes are the same in all that
    leave one, but where the correction moves them (LD-10). Every
    corrected run must also end as a link must: exit status 0 exactly
    when every message is a warning, the output executable exactly then,
    and then as long as its header says. With --realbin the emulated
    original ld runs each trigger too, and must end as mutos_ld does in
    the original mode (tests/realbin/ldcmp.py's compare()).
  * The triggers of as's corrections (since step F4b): sources assembled by
    mutos_as in the same five ways. In the original mode and with -H the
    assembly must end as the original's does, as pinned here (its exit
    status, the object's bytes or no object, its messages), with -F and
    MUTOS_MODE=corrected as pinned for the corrected mode, without a switch
    as the default mode's run (its rule log too); once AS-17 is
    active, every corrected run must also end as an assembly must: exit
    status 0 exactly when no error is reported ("***ERROR***", or a file
    it cannot open), and an object left exactly then; once AS-19 is, no
    intermediate file left in the root's tmp/ (the triggers of AS-19 pin
    their number). With --realbin the emulated original as assembles each trigger
    too, and must end as mutos_as does in the original mode
    (tests/realbin/ascmp.py's compare()). Then every assembler source of
    the tree (the tracked .s and .s.golden files), assembled with -H and
    with -F, plain, with -gC and with -1: the same exit status, object and
    messages, but where L-05 converts a floating constant on the copy's
    runtime (the files of tests/mutos_as/float_coverage/ that are there for
    it), in the probes of a bug the corrected mode corrects
    (tests/mutos_as/float_open/fltsig.s: AS-03), and the object that an
    assembly with errors leaves with -H is not left with -F (AS-17); with
    -F no intermediate file is left (AS-19) - no correction of as may
    change what the tree assembles to otherwise.
  * A fuzz run: tests/mutos_cc/fuzz/fuzz_c.py --mode corrected on fixed
    seeds, once with arrays, once with longs and once with longs and two
    register variables (--regs, where c1 is short of registers: C1-09) -
    every program must
    compute what C says unless it fails through a bug of the original the
    corrected mode does not correct yet (fuzz_c.py tallies those by bug).

Every rule of docs/RULES.md that is active and corrects a bug of cc, c0,
c1, ld or as must have a trigger here, one at least that the correction
changes (as's
L-05, a bug of libc.a's that as re-enacts, is checked with the copy's
conversions: tests/libc_runtime/foldcheck.py, make check-libcatof).

Usage:
    check_corrected.py [--cc PATH] [--ld PATH] [--as PATH] [--realbin] [--fuzz N]

Exit status 1 if anything differs. Python 3; --realbin needs unicorn.
"""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..'))
FUZZ = os.path.join(REPO, 'tests', 'mutos_cc', 'fuzz')
sys.path.insert(0, FUZZ)
import x86sim  # noqa: E402
sys.path.insert(0, HERE)
import check_accounting  # noqa: E402
import modes  # noqa: E402

# The runs of each trigger: in the original mode (MUTOS_MODE=original),
# with -H, with -F, with MUTOS_MODE=corrected, and without a switch or
# MUTOS_MODE - which must be the run of the default mode (tests/rules/
# modes.py; docs/TOOLCHAIN_PLAN.md, decision 13 and step F5).
RUNS = (('original', [], modes.ORIGINAL), ('-H', ['-H'], None), ('-F', ['-F'], None),
        ('corrected', [], modes.CORRECTED), ('none', [], None))
DEFAULT_RUN = 'original' if modes.DEFAULT == modes.ORIGINAL else '-F'

CC = os.path.join(REPO, 'src', 'mutos_cc', 'mutos_cc')
LD = os.path.join(REPO, 'src', 'mutos_ld', 'mutos_ld')
MUTOSEMU = os.path.join(REPO, 'tests', 'realbin', 'mutosemu.py')

# (rule, name, source, C's value of main(), the original's: a value, a
# piece of the message x86sim.py stops with, or "cc: " and a piece of the
# message c1 refuses the program with; for the emulated run of the linked
# program, the original's exit status - or a pair, without and with c2,
# where c2's code leaves other stale flags - or None, not pinned)
CASES = [
    ('C1-03', 'x = l++ and x = m-- on file-scope longs, y = a++ on a local',
     '''long l, m;
int x;
main()
{
	long a;
	int y;

	l = 65535;
	x = l++;
	m = 0;
	x = m--;
	a = 65535;
	y = a++;
	return (int)(l >> 16) * 100 + (int)(m >> 16) * 10 + (int)(a >> 16);
}
''', 91, 0, 0),
    ('C1-03', 'the kernel\'s shape (amx.c): f((int)t++) and x = (int)u-- on local longs',
     '''int seen;
put(x)
{
	seen = x;
}
main()
{
	long t, u;
	int i, x;

	t = 65534;
	for (i = 0; i < 3; i++)
		put((int)t++);
	u = 65536;
	x = (int)u--;
	return (int)(t >> 16) * 10 + (int)(u >> 16) + x;
}
''', 10, 1, 1),
    ('C1-04', 'f = half(d = 3.0), half(e = 5.0), half(t[i] += 1.0), half(*p *= 2.0), '
     'half(g /= 0.5) (a float): an assignment pushed as a floating argument',
     '''double half(a) double a; { return a / 2.0; }
double d, e, f, t[3], *p;
float g;
int i, r;
main()
{
	f = half(d = 3.0);
	r = f * 10.0;
	half(e = 5.0);
	i = 1;
	t[1] = 4.0;
	f = half(t[i] += 1.0);
	r = r * 100 + f * 10.0;
	p = &t[2];
	t[2] = 3.0;
	f = half(*p *= 2.0);
	r = r * 10 + f;
	g = 1.5;
	f = half(g /= 0.5);
	return r + (d == 3.0) * 1000 + (e == 5.0) * 2000 + (g == 3.0) * 4000 + (f == 1.5) * 8000;
}
''', 30253, 'cc: floating point stack underflow', None),
    ('C1-04', 'note(d = 3.0) as a statement, add(d = i, e = 2.0) in a loop, add(*q -= 1.0, e): '
     'two arguments, an int converted',
     '''double add(a, b) double a, b; { return a + b; }
double d, e, t[2], *q;
int i, n;
note(x) double x;
{
	n = n * 10 + (int)x;
	return n;
}
main()
{
	n = 0;
	note(d = 3.0);
	note(e = d + 1.0);
	t[0] = 3.0;
	q = t;
	for (i = 0; i < 3; i++)
		e = add(d = i, e = 2.0);
	e = add(*q -= 1.0, e);
	return n * 100 + (int)(e * 10.0) + (int)d + (int)t[0] * 1000;
}
''', 5462, 'cc: floating point stack underflow', None),
    ('C1-05', 'x = (d += ++w + y) > 20.0 ten times in a loop: a value left on the '
     'floating-point stack each time',
     '''double d, w, y;
int x, n, i;
main()
{
	d = 1.5;
	w = 0.0;
	y = 1.0;
	n = 0;
	for (i = 0; i < 10; i++) {
		x = (d += ++w + y) > 20.0;
		n = n + x;
	}
	return n * 100 + (int)d;
}
''', 666, 'onto a full floating-point stack', 136),
    ('C1-05', 'nine hoisted += and -= under relations whose value is taken - an argument, '
     '?:, ==, !=, <=: c1\'s model overflows',
     '''double d, e, w;
int x, s;
g(v)
{
	s = s + v;
}
main()
{
	d = 1.0;
	e = 100.0;
	w = 2.0;
	s = 0;
	x = (d += w + 1.0) > 2.0;
	s = s + x;
	x = (e -= w * 2.0) < 50.0;
	s = s + x * 2;
	g((d += w + 1.0) > 4.0);
	x = ((e -= ++w) == 93.0) ? 8 : 16;
	s = s + x;
	x = (d += w + 1.0) >= 9.0;
	s = s + x * 32;
	x = (d -= ++w) != 0.0;
	s = s + x * 64;
	x = (e += w + w) <= 0.0;
	s = s + x * 128;
	x = (d += ++w) > 0.0;
	x = (e += w - 1.0) > 0.0;
	return s * 10 + (int)d + (int)e;
}
''', 1177, 'cc: Floating point stack overflow; simplify expression', None),
    ('C1-06', 'l <<= i, m >>= i, g <<= i and *p <<= i with i 0 and 2: local, file-scope, '
     'through a pointer',
     '''long g;
main()
{
	long l, m, *p;
	int i, r;

	l = 300;
	m = -300;
	g = 7;
	i = 0;
	l <<= i;
	m >>= i;
	g <<= i;
	p = &m;
	*p <<= i;
	r = (int)l + (int)m + (int)g;
	i = 2;
	l <<= i;
	m >>= i;
	*p <<= i;
	g >>= i;
	return r * 10 + (int)(l - 1200) + (int)(m + 300) + (int)(g - 1);
}
''', 70, 'with a count of 0 past 6 bytes of stores', None),
    ('C1-06', 'a count computed first ("pop cx"), through a pointer too',
     '''int k[2];
main()
{
	long l, *p;
	int i, j;

	l = 65537;
	k[0] = 0;
	k[1] = 3;
	i = 0;
	j = 1;
	l <<= k[i] * j;
	p = &l;
	*p >>= k[i] + i;
	l <<= k[j] - 1;
	return (int)(l >> 16) * 10 + (int)l;
}
''', 44, 'with a count of 0 past 6 bytes of stores', None),
    ('C1-02', '(u = 7, x) * 0, (v = 5) & 0 and w++ * 0 * x',
     '''int u, v, w, x, s;
main()
{
	u = 1;
	v = 1;
	w = 1;
	x = 3;
	s = (u = 7, x) * 0;
	s = s + ((v = 5) & 0);
	s = s + (w++ * 0 * x);
	return s * 1000 + u * 100 + v * 10 + w;
}
''', 752, 111, 111),
    ('C1-02', 'in a condition, as an argument and in a sum: (u = 2) & 0, f() * 0, u++ * 0 + 1',
     '''int u, n, c;
f()
{
	c++;
	return 5;
}
put(x)
{
	n = n + x;
}
main()
{
	u = 0;
	n = 0;
	c = 0;
	if ((u = 2) & 0)
		n = 100;
	put(f() * 0);
	put(u++ * 0 + 1);
	n = n + (c ? 0 : 1000);
	return n + u * 10 + c * 100;
}
''', 131, 1001, 1001 & 0xff),
    ('C1-02', 'into a char, an unsigned and a long, as an index, in a pointer sum, ?:, '
     'switch and an argument',
     '''int u, a[3], r;
char c;
unsigned x;
long l;
g(v)
{
	return v + 1;
}
main()
{
	int *p;

	c = (u = 3) * 0;
	r = u;
	x = (u = 2) & 0;
	r = r * 10 + u;
	a[(u = 1) * 0] = 5;
	r = r * 10 + u + a[0];
	p = a + (u = 1) * 0;
	r = r + *p + u;
	l = (u = 2) * 0;
	r = r + u + (int)l;
	r = r + ((u = 3) * 0 ? 100 : u);
	switch ((u = 2) & 0) {
	case 0:
		r = r + u;
	}
	r = r + g((u = 7) * 0) + u;
	return r;
}
''', 347, 11, 11),
    ('C1-01', 'if (~a || n++), z = (!y >= 0), if (x << k), if (x >> k): stale flags '
     'that are known',
     '''int a, n, y, z, x, k, r;
main()
{
	a = -1;
	n = 0;
	y = -5;
	x = 1;
	k = 0;
	r = 0;
	if (y == 0)
		r = 5;
	if (~a || n++)
		r = r + 100;
	z = (!y >= 0);
	if (k != 0)
		r = 7;
	if (x << k)
		r = r + 10;
	if (k != 0)
		r = 7;
	if (x >> k)
		r = r + 20;
	return r + n * 1000 + z * 200;
}
''', 1230, 100, (100, 44)),
    ('C1-01', '~(a + b), (x << k) && a, (x >> k) ? :, ~f(): the value in ax',
     '''int a, b, r, k, x;
f()
{
	return -1;
}
main()
{
	a = 3;
	b = -4;
	k = 0;
	x = 5;
	r = 0;
	if (a == 0)
		r = 1;
	if (~(a + b))
		r = r + 20;
	if (k != 0)
		r = 7;
	if ((x << k) && a)
		r = r + 40;
	if (k != 0)
		r = 7;
	r = r + ((x >> k) ? 100 : 200);
	if (~f())
		r = r + 10;
	return r;
}
''', 140, 'on flags the checker does not know', 230),
    ('C1-07', '0x12345678L >> 4, -0x12345678L >> 8, 0x12345678L << 0, 100000L >> 1, 1L << 40: '
     'long constants shifted by constants',
     '''long a, b, c, d, e;
main()
{
	a = 0x12345678L >> 4;
	b = -0x12345678L >> 8;
	c = 0x12345678L << 0;
	d = 100000L >> 1;
	e = 1L << 40;
	return (a == 0x01234567L) + (b == -0x123457L) * 2 + (c == 0x12345678L) * 4
	    + (d == 50000L) * 8 + (e == 0) * 16;
}
''', 31, 'cc: a long constant shifted right by a count below 65536', None),
    ('C1-07', 'in initializers, in a function\'s expression, converted to int',
     '''long t = 0x40000000L >> 30, u = 3L << 0;
long f(x)
long x;
{
	return x + (16L >> 2);
}
main()
{
	long v;
	int i;

	v = f(1L);
	i = (int)((0x7fff0000L >> 16) - 32760L);
	return (int)t + (int)u * 10 + (int)v * 100 + i * 1000;
}
''', 7531, 'cc: a long constant shifted right by a count below 65536', None),
    ('C1-08', 'l > ((l & m) ? m : 7L) in a condition, m < ((l & n) ? l : 2L) as a value, '
     '((l ^ m) ? l : m) == 6L: a long tested inside a long comparison',
     '''long l, m, n;
int x, y;
main()
{
	l = 5;
	m = 3;
	n = 0;
	if (l > ((l & m) ? m : 7L))
		x = 1;
	y = (m < ((l & n) ? l : 2L));
	if (((l ^ m) ? l : m) == 6L)
		x += 10;
	return x * 100 + y * 10 + ((l * m) ? 3 : 4);
}
''', 103, 'cc: xlongrel() reads outside lrtab[]', None),
    ('C1-08', 'a[i] >= ((a[i] & 1L) ? 5L : a[i] - 1) in a loop, g(l) > ((l & 3L) ? 4L : 8L) '
     'as a while condition',
     '''long a[3], l;
int i, k;
long g(v)
long v;
{
	return v + 1;
}
main()
{
	a[0] = 4;
	a[1] = 0;
	a[2] = 9;
	k = 0;
	for (i = 0; i < 3; i++)
		if (a[i] >= ((a[i] & 1L) ? 5L : a[i] - 1))
			k++;
	l = 6;
	while (g(l) > ((l & 3L) ? 4L : 8L))
		l--;
	return k * 100 + (int)l;
}
''', 304, 'cc: xlongrel() reads outside lrtab[]', None),
    ('C1-09', 'd = (d * e) + u: an unsigned converted to double after a floating product',
     '''double d, e;
unsigned u;
main()
{
	d = 2.0;
	e = 3.0;
	u = 40000;
	d = (d * e) + u;
	return (int)(d - 40000.0);
}
''', 6, 'cc: a register number outside regname[], -1', None),
    ('C1-09', 'as an argument, compared, in a difference, a product and d += u',
     '''double d, e, r;
unsigned u, v;
int x, s;
double half(a)
double a;
{
	return a / 2.0;
}
main()
{
	d = 2.0;
	e = 3.0;
	u = 40000;
	v = 7;
	s = 0;
	r = half(d * e + u);
	s = s + (int)(r - 20000.0);
	x = (d * e) > u;
	s = s + x * 10;
	r = (d * e) - (u + v);
	s = s + (int)(r + 40000.0);
	r = d * e * (v + 1);
	s = s + (int)r * 100;
	d += u;
	s = s + (int)(d - 40000.0) * 1000;
	return s;
}
''', 6802, 'cc: a register number outside regname[], -1', None),
    ('C1-09', '(long)(l ? r1 : r2) + m with two register variables: a long tested with AX '
     'alone',
     '''long l, m;
int x, y;
long f(a) int a;
{
	register int r1, r2;
	r1 = a;
	r2 = 3;
	return (long)(l ? r1 : r2) + m;
}
long g(a) int a;
{
	register int r1, r2;
	r1 = a;
	r2 = 3;
	return (long)(x * y ? (l != 0) : r2);
}
int h(a) int a;
{
	register int r1, r2;
	r1 = a;
	r2 = 3;
	return (x ? r1 * y : (l && m)) + r2;
}
main()
{
	long s;
	l = 0x10000L; m = 5L; x = 2; y = 7;
	s = f(4);
	l = 0L;
	s = s * 10 + f(4);
	l = 0x10000L;
	s = s * 10 + g(1);
	x = 0;
	s = s * 10 + h(1);
	return (int)s;
}
''', 9814, 'cc: a register number outside regname[], -1', None),
    ('C1-09', 'the second arm of ?: after a floating quotient, an unsigned ?: made a long, '
     'a long ?: as an argument',
     '''double d, e;
long l1, l2;
int c;
unsigned u, v;
long lg(x) long x; { return x + 1L; }
double q1()
{
	return c ? d / e : (double)(l1 - l2);
}
long q2()
{
	register int r1, r2;
	r1 = 1; r2 = 2;
	return (long)(unsigned)(l1 ? u : v) + r1 + r2;
}
long q3()
{
	register int r1, r2;
	r1 = 1; r2 = 2;
	return lg((long)(l1 ? r1 : r2));
}
main()
{
	long s;
	d = 6.0; e = 2.0; l1 = 70000L; l2 = 69990L; u = 40000; v = 7;
	c = 0;
	s = (long)q1();
	c = 1;
	s = s * 10 + (long)q1();
	s = s * 100000L + q2();
	l1 = 0L;
	s = s + q3() * 1000;
	return (int)(s % 30000L);
}
''', 23003, 'cc: a register number outside regname[], -1', None),
    ('C1-11', 's.b *= x, t[i].b /= 4, y = (p->d %= 4), q->c <<= 1, (s.c >>= 2), s.d <<= x: '
     'a field\'s *=, /=, %=, <<=, >>=',
     '''struct s { unsigned a:3; unsigned b:5; unsigned c:4; unsigned d:4; } s, t[3], *p;
int x, i, y;
main()
{
	register struct s *q;

	s.a = 5;
	s.b = 7;
	s.c = 9;
	s.d = 3;
	t[1].b = 30;
	t[1].c = 13;
	t[2].d = 11;
	p = &t[2];
	q = &t[1];
	x = 3;
	i = 1;
	s.b *= x;
	t[i].b /= 4;
	y = (p->d %= 4);
	q->c <<= 1;
	y = y * 10 + (s.c >>= 2);
	s.d <<= x;
	return y * 100 + s.b + (s.a == 5) * 1000 + (s.d == 8) * 2000
	    + (t[1].b == 7) * 4000 + (t[1].c == 10) * 8000;
}
''', 18221, 'cc: Unimplemented field operator', None),
    ('C1-11', 'p++->b *= x, ((++p)->d >>= 1), f(elt(1)->c %= 4), if (elt(3)->a /= 2), '
     'q++->b <<= 1 with q in DI: the address pinned',
     '''struct s { unsigned a:3; unsigned b:5; unsigned c:4; unsigned d:4; } t[4], *p;
int x, y;
struct s *elt(k)
{
	return &t[k];
}
f(v)
{
	return v;
}
g()
{
	register struct s *q;

	q = &t[3];
	q++->b <<= 1;
	return (q - 1)->b;
}
main()
{
	t[0].b = 7;
	t[1].c = 11;
	t[2].d = 9;
	t[3].a = 5;
	t[3].b = 6;
	p = t;
	x = 3;
	p++->b *= x;
	y = ((++p)->d >>= 1);
	y = y * 10 + f(elt(1)->c %= 4);
	if (elt(3)->a /= 2)
		y = y * 10 + 1;
	y = y * 10 + g();
	return y + (t[0].b == 21) * 10000 + (t[3].b == 12) * 20000;
}
''', -31214, 'cc: Unimplemented field operator', None),
    ('C1-12', 'x = ((int)100L <= 13), its test, (unsigned)70000L > (unsigned)40000L, '
     '(int)-70000L < (int)70000L, ((int)65536L == (y & 0)) == 1: relations of two int constants',
     '''int x, y, z, u, w;
main()
{
	x = ((int)100L <= 13);
	if (((int)100L <= 13) != x)
		return 5;
	y = 3;
	if ((y * 0) == 0)
		z = 1;
	u = ((unsigned)70000L > (unsigned)40000L);
	w = ((int)-70000L < (int)70000L) + (((int)65536L == (y & 0)) == 1) * 2;
	return x * 10000 + z * 1000 + u * 100 + w;
}
''', 1003, 'cc: C error: const', None),
    ('C1-12', 'if ((y * 0) == 0), f((y & 0) != 0), ((y * 0) < 1) ? :, '
     '(((int)70000L >= 4465) == 0): constants c1 makes, in a condition, an argument and ?:',
     '''int y, z, r;
f(v)
{
	return v;
}
main()
{
	y = 3;
	z = 0;
	if ((y * 0) == 0)
		z = 1;
	r = f((y & 0) != 0) * 10;
	r = r + (((y * 0) < 1) ? 100 : 200);
	r = r + (((int)70000L >= 4465) == 0) * 1000;
	return r + z;
}
''', 1101, 'cc: C error: const', None),
    ('C1-13', 'if (-70000L < 100L), 5 < -70000L, 70000L == 4464, 100000L - 99995L > 7, '
     '(-70000L >= 0) ? :, (65536L != 0) == 1: a long constant compared with an int one',
     '''int a, b, c, d, e, f;
main()
{
	if ((-70000L) < 100L)
		a = 1;
	b = (5 < -70000L);
	c = (70000L == 4464);
	d = (100000L - 99995L > 7);
	e = (-70000L >= 0) ? 3 : 4;
	f = ((65536L != 0) == 1);
	return a * 10000 + b * 1000 + c * 100 + d * 10 + e + f * 20000;
}
''', 30004, 'two immediates', None),
    ('C1-13', 'while (n < 3 && (-70000L < 100L)), f(1000L - 999L <= 1), (70000L > 1) ? :, '
     'and l < 3 beside them (left alone)',
     '''int n, r;
long l;
f(v)
{
	return v;
}
main()
{
	n = 0;
	while (n < 3 && (-70000L < 100L))
		n++;
	r = f(1000L - 999L <= 1) * 10;
	r = r + ((70000L > 1) ? 100 : 200);
	l = 2;
	r = r + (l < 3) * 1000;
	return r * 10 + n;
}
''', 11103, 'two immediates', None),
    ('C1-14', 't = ((u = 6) != 7) < 0 and t = (n-- == 3) >= 0: a relation folded to 0 or 1',
     '''int u, n, t;
main()
{
	u = 1;
	n = 3;
	t = ((u = 6) != 7) < 0;
	t = t * 10 + ((n-- == 3) >= 0);
	return u * 100 + n * 10 + t;
}
''', 621, 131, 131),
    ('C1-14', 'in a condition, as an argument, in ?:, into a long, in a loop: an assignment, '
     '++, a call, += in the inner relation',
     '''int u, n, c, s;
long l;
f()
{
	c++;
	return 5;
}
put(x)
{
	s = s + x;
}
main()
{
	u = 0;
	n = 0;
	c = 0;
	s = 0;
	if (((u = 2) == 2) < 0)
		s = 100;
	put(((n++ != 0) < 0));
	s = s + ((f() > 2) >= 0 ? 10 : 20);
	l = ((u += 3) < 9) >= 0;
	s = s + (int)l;
	while (((n += 2) > 100) < 0)
		s = 999;
	return s * 1000 + u * 100 + n * 10 + c;
}
''', 11531, 11000, 11000 & 0xff),
    ('C1-15', '(t >> 3) < 0, <= 0, > 0, >= 0, (t << 3) == 0 (left alone) and unsigned shifts: '
     'a signed branch after a shift by 3',
     '''int t, r;
unsigned u;
main()
{
	t = -24;
	u = 40;
	r = 0;
	if ((t >> 3) < 0)
		r = r + 1;
	if ((t >> 3) <= 0)
		r = r + 2;
	if ((t >> 3) > 0)
		r = r + 4;
	if ((t >> 3) >= 0)
		r = r + 8;
	if ((t << 3) == 0)
		r = r + 16;
	if ((u >> 3) > 0)
		r = r + 32;
	if ((u << 3) <= 0)
		r = r + 64;
	return r;
}
''', 35, 'on flags the checker does not know', None),
    ('C1-15', '0 > (t >> 3), a value, a count of 20, a register variable, a parameter and a '
     'loop condition',
     '''int t, r;
f(x)
register int x;
{
	return ((x >> 5) > 0) * 10 + ((x << 12) < 0);
}
main()
{
	register int k;

	t = -24;
	k = 100;
	r = 0;
	if (0 > (t >> 3))
		r = r + 1;
	r = r + ((t << 4) >= 0) * 4;
	r = r + ((k >> 20) <= 0) * 8;
	r = r + f(k) * 100;
	while ((k >> 3) > 0)
		k = k - 10;
	return r + k * 1000;
}
''', 1009, 'on flags the checker does not know', None),
    ('C1-16', 'x = ((n != 0) < 0) + 1, then a relation\'s value and the fold again; '
     'z = ((n != 0) >= 0) * 3, then w << 2: c1\'s 0 and 1 folded into',
     '''int a, b, n, w, x, y, z, v;
main()
{
	a = 5;
	b = 7;
	n = 0;
	w = 1;
	x = ((n != 0) < 0) + 1;
	y = (a > b) + ((n != 0) < 0) * 2;
	z = ((n != 0) >= 0) * 3;
	v = w << 2;
	return x * 1000 + y * 100 + z * 10 + v;
}
''', 1034, 1494, 1494 & 0xff),
    ('C1-16', 'after C1-14\'s comma, and ~ of the folded 0; a relation\'s value in a function '
     'after main()',
     '''int a, b, n, u, x, y, z;
main()
{
	a = 5;
	b = 7;
	n = 0;
	u = 0;
	x = (((u = 1) != 0) < 0) + 2;
	z = ~((n != 0) < 0);
	y = f();
	return x * 1000 + u * 100 + y * 10 + z;
}
f()
{
	return (a > b) * 10 + (a < b);
}
''', 2109, 1707, 1707 & 0xff),
    ('C1-17', '*gp <<= gi + gj, gp[gi] <<= gj + 1 (statements) and x = (gp[2] >>= gi + 0): '
     'the count read from a register nothing set',
     '''int a[3], *gp;
int gi, gj, x;
main()
{
	a[0] = 1;
	a[1] = 3;
	a[2] = 5;
	gp = a;
	gi = 1;
	gj = 1;
	*gp <<= gi + gj;
	gp[gi] <<= gj + 1;
	x = (gp[2] >>= gi + 0);
	return a[0] * 1000 + a[1] * 10 + x;
}
''', 4122, 1032, None),
    ('C1-17', 'v = (*lp >>= 1), w = (lp[1] <<= 1): a long shifted by 1 read back through (dx)',
     '''long l[2], *lp;
main()
{
	long v, w;
	lp = l;
	l[0] = 0x24680L;
	l[1] = 0x10001L;
	v = (*lp >>= 1);
	w = (lp[1] <<= 1);
	return (int)(v - 0x12340L) + (int)(w - 0x20002L) * 10
	    + (int)(l[0] == 0x12340L) * 100 + (int)(l[1] == 0x20002L) * 1000;
}
''', 1100, "x86sim: operand '(dx)'", None),
    # C1-18: & of op 89, which hardlongs() asks for - an element of an
    # external or static array at a computed index, an element at a
    # constant index and a long member through a pointer that is no
    # register variable
    ('C1-18', 'a[i] *= i, /=, %= on external and static long arrays', r'''
long a[4];
static long s[3];
int i;
main()
{
	long *q;

	i = 2;
	a[i] = 70000L;
	a[i] *= i;
	a[i + 1] = a[i] / 7;
	a[i] /= 3;
	a[i] %= 1000;
	s[i - 1] = 9;
	s[i - 1] *= s[i - 1];
	s[i] = -100000L;
	s[i] /= 7;
	q = &a[1];
	*q = 5;
	a[i - 1] %= 3;
	return (int)(a[2] + a[3] + s[1] + s[i] + a[1]);
}
''', 6464, 'cc: No code table for op: &', None),
    ('C1-18', 'lp[1] *= 3, sp->l *= 5, t[k].l *= 1000, /=, %=', r'''
struct s {
	int x;
	long l;
} *sp, sv, t[3];
long *lp, b[3];
int k;
main()
{
	lp = b;
	sp = &sv;
	k = 1;
	b[1] = 7;
	b[2] = 40000L;
	sv.l = 11;
	t[k].l = 300;
	lp[1] *= 3;
	lp[2] /= 7;
	sp->l *= 5;
	sp->l %= 7;
	t[k].l *= 1000;
	t[k].l /= 3;
	return (int)(b[1] + b[2] + sv.l + t[1].l);
}
''', -25331, 'cc: No code table for op: &', None),
    ('C1-19', 'add(c ? dh(i) : ++i, 1.0) with two register variables: the second arm in SI',
     '''double dh(n) int n; { return n * 1.5; }
double add(a, b) double a, b; { return a + b; }
int c, i;
main()
{
	register int r1, r2;
	double d;
	r1 = 100;
	r2 = 200;
	c = 0;
	i = 2;
	d = add(c ? dh(i) : ++i, 1.0);
	return (int)d * 1000 + r1 + r2;
}
''', 4300, 4103, None),
    ('C1-19', 'add(c ? half(d) : ++i, 1.0): the second arm with register 8',
     '''double half(a) double a; { return a / 2.0; }
double add(a, b) double a, b; { return a + b; }
int c, i;
main()
{
	double d;
	d = 10.0;
	c = 1;
	i = 2;
	d = add(c ? half(d) : ++i, 1.0);
	c = 0;
	d = add(c ? half(d) : ++i, d);
	return (int)d * 10 + i;
}
''', 93, 'cc: a register number outside regname[], 8', None),
    ('C1-20', '0 <= (i > t), 0 > (i > t), 0 < (i > t), 0 >= (i > t), and 0 <= ((u = 7) > t)',
     '''int i, t, u, a, b, c, d, e;
main()
{
	i = 5;
	t = 1;
	u = 0;
	a = (0 <= (i > t));
	b = (0 > (i > t));
	c = (0 < (i > t));
	d = (0 >= (i > t));
	e = (0 <= ((u = 7) > t));
	return a * 10000 + b * 1000 + c * 100 + d * 10 + e + u * 2;
}
''', 10115, 1024, None),
    ('C1-21', 's.b += 1 from 31, s.d++ at bit 15, y = (t[i].a -= 1) from 0, t[2].c++ from 15, '
     '--t[i].b: a field\'s carry into the bits above it',
     '''struct s { unsigned a:3; unsigned b:5; unsigned c:4; unsigned d:4; } s, t[3];
int x, i, y;
main()
{
	s.a = 1;
	s.b = 31;
	s.c = 0;
	s.d = 15;
	t[1].a = 0;
	t[1].b = 2;
	t[2].c = 15;
	t[2].d = 3;
	i = 1;
	x = 3;
	s.b += 1;
	s.d++;
	y = (t[i].a -= 1);
	y = y * 10 + t[2].c++;
	y = y * 10 + --t[i].b;
	return y + (s.a == 1 && s.b == 0 && s.c == 0) * 1000 + (s.d == 0) * 2000
	    + (t[1].b == 1 && t[2].c == 0 && t[2].d == 3) * 4000;
}
''', 7851, 2851, None),
    ('C1-21', 'p++->c += x, f(p++->b--), ++p->a from 7: the address pinned',
     '''struct s { unsigned a:3; unsigned b:5; unsigned c:4; unsigned d:4; } t[4], *p;
int x, y;
f(v)
{
	return v;
}
main()
{
	t[0].c = 15;
	t[0].d = 2;
	t[1].b = 0;
	t[1].c = 6;
	t[2].a = 7;
	t[2].b = 1;
	p = t;
	x = 3;
	p++->c += x;
	y = f(p++->b--);
	y = y * 10 + ++p->a;
	return y + (t[0].c == 2 && t[0].d == 2) * 1000 + (t[1].b == 31 && t[1].c == 6) * 2000
	    + (t[2].a == 0 && t[2].b == 1) * 4000;
}
''', 7000, 0, None),
    ('C1-22', 'x = ident(t[i].a = y + 1) and x * 10 + (p->b = y + r1) with two register '
     'variables: the value popped into the address\'s BX',
     '''struct s { unsigned a:3; unsigned b:5; unsigned c:4; } t[3], *p;
int x, y, i;
ident(v)
{
	return v;
}
main()
{
	register int r1, r2;

	r1 = 1;
	r2 = 2;
	i = 1;
	y = 5;
	p = &t[2];
	t[1].b = 3;
	t[2].c = 9;
	x = ident(t[i].a = y + 1);
	x = x * 10 + (p->b = y + r1);
	return t[1].a * 1000 + t[1].b * 100 + t[2].b * 10 + t[2].c
	    + (x == 66) * 10000 + r1 + r2 - 3;
}
''', 16369, 10309, None),
    ('C1-23', 's.a &= 6 beside three fields, y = (t[i].b &= x + 3), (p++->c &= 7): '
     'a field\'s &= clears the word',
     '''struct s { unsigned a:3; unsigned b:5; unsigned c:4; unsigned d:4; } s, t[3], *p;
int x, i, y;
main()
{
	s.a = 7;
	s.b = 9;
	s.c = 5;
	s.d = 12;
	t[1].a = 3;
	t[1].b = 17;
	t[2].c = 14;
	t[2].d = 1;
	i = 1;
	x = 6;
	p = &t[2];
	s.a &= 6;
	y = (t[i].b &= x + 3);
	y = y * 10 + (p++->c &= 7);
	return y * 10 + s.b + (s.a == 6) * 1000 + (s.c == 5 && s.d == 12) * 2000
	    + (t[1].a == 3) * 4000 + (t[2].d == 1) * 8000;
}
''', 15169, 9100, None),
    ('C1-24', 'y = (*p += 1), (sp->m |= 1), (a[i] ^= 3), f(*q &= 6): the address never '
     'computed',
     '''struct st { int k, m; } s, *sp;
int a[4], i, y, *p, *q;
f(v)
{
	return v;
}
main()
{
	a[1] = 2;
	a[2] = 5;
	a[3] = 7;
	i = 2;
	p = &a[1];
	q = &a[3];
	s.m = 4;
	sp = &s;
	y = (*p += 1);
	y = y * 10 + (sp->m |= 1);
	y = y * 10 + (a[i] ^= 3);
	y = y * 10 + f(*q &= 6);
	return y + (a[1] + s.m + a[2] + a[3] == 20) * 10000;
}
''', 13566, 6250, None),
    ('C1-24', 'y = (*p -= 1), (a[i] -= x), f(p[1] -= 2): the address never computed',
     '''int a[4], i, x, y, *p;
f(v)
{
	return v;
}
main()
{
	a[1] = 9;
	a[2] = 8;
	i = 2;
	x = 3;
	p = &a[1];
	y = (*p -= 1);
	y = y * 10 + (a[i] -= x);
	y = y * 10 + f(p[1] -= 2);
	return y + (a[1] * 10 + a[2] == 83) * 10000;
}
''', 10853, -132, None),
    ('L-01', 'd = 1001, double g = 777, f = 4097 (a float): ints c1 folds to doubles',
     '''double d, g = 777;
float f;
main()
{
	d = 1001;
	f = 4097;
	return (d == 1001.0) + (g == 777.0) * 2 + (f * 2 == 8194.0) * 4;
}
''', 7, 4, 4),
    ('L-03', 'int i = -32768.0, j = -32768.75, k = -32767.5: doubles c1 folds to ints',
     '''int i = -32768.0, j = -32768.75, k = -32767.5;
main()
{
	return (i == -32767 - 1) + (j == -32767 - 1) * 2 + (k == -32767) * 4;
}
''', 7, 'cc: dtoi of a magnitude of 2**15 or more', None),
    ('L-04', '99999L / 100000, 327680L / -3, 0x7fffffffL / 0177777, (-2147483647L - 1) % 32768 '
     'folded, in initializers and in statements',
     '''long a = 99999L / 100000, b = 327680L / -3;
main()
{
	long c, e;

	c = 0x7fffffffL / 0177777;
	e = (-2147483647L - 1) % 32768;
	return (a == 0) + (b == -109226L) * 2 + (c == -2147483647L) * 4 + (e == 0) * 8;
}
''', 15, 0, 0),
    ('L-05', 'double d = 4398046511105e4 (an exact double), p = 1.26765060022822940e+30 (2**100): '
     'texts c1 converts',
     '''double d = 4398046511105e4, p = 1.26765060022822940e+30;
main()
{
	double t;
	int i;

	t = 1.0;
	for (i = 0; i < 100; i++)
		t = t * 2.0;
	return (int)(d - 43980465111049000.) + (p == t) * 10000;
}
''', 11000, 984, 984 & 0xff),
    ('L-11', 'long l = 1.5e9, m = -2147483648.5, n = -1.25e9: doubles c1 folds to longs',
     '''long l = 1.5e9, m = -2147483648.5, n = -1.25e9;
main()
{
	return (l == 1500000000L) + (m == -2147483647L - 1) * 2 + (n == -1250000000L) * 4;
}
''', 7, 'cc: ftol overflows (SIGFPE)', None),
]


def compile_s(cc, d, src, opts, mode=None):
    """c1's code for src ("cc -S" in d): (exit status, messages, .s text)."""
    env = {k: v for k, v in os.environ.items() if k not in ('MUTOS_MODE', 'MUTOS_RULELOG')}
    if mode:
        env['MUTOS_MODE'] = mode
    with open(os.path.join(d, 'p.c'), 'w') as f:
        f.write(src)
    s = os.path.join(d, 'p.s')
    if os.path.exists(s):
        os.unlink(s)
    r = subprocess.run([cc] + opts + ['-S', 'p.c'], cwd=d, capture_output=True,
                       env=env)
    text = open(s).read() if os.path.exists(s) else ''
    return r.returncode, (r.stdout + r.stderr).decode('latin-1'), text


def simulate(text):
    """main()'s value under x86sim.py, or the message it stops with."""
    try:
        return x86sim.run(text).ret
    except x86sim.SimError as e:
        return 'x86sim: %s' % e


def matches(got, want):
    if isinstance(want, str) and want.startswith('cc: '):
        return isinstance(got, str) and got.startswith('cc: ') and want[4:] in got
    if isinstance(want, str):
        return isinstance(got, str) and want in got
    return got == want


def emulated(cc, d, src, opts):
    """The exit status of src linked by "cc <opts> -o p" and run under
    mutosemu.py, or a message."""
    with open(os.path.join(d, 'p.c'), 'w') as f:
        f.write(src)
    env = {k: v for k, v in os.environ.items() if k not in ('MUTOS_MODE', 'MUTOS_RULELOG')}
    env['MUTOS_MODE'] = modes.ORIGINAL	# -F on the command line counts
    r = subprocess.run([cc] + opts + ['-o', 'p', 'p.c'], cwd=d, capture_output=True,
                       env=env)
    if r.returncode != 0:
        return 'cc: exit status %d: %s' % (r.returncode, r.stderr.decode('latin-1')[-200:])
    r = subprocess.run([sys.executable, MUTOSEMU, '--cwd', d, os.path.join(d, 'p')],
                       capture_output=True)
    return r.returncode


def triggers(cc, realbin):
    problems, lines = [], []
    for rule, name, src, want_c, want_orig, want_emu in CASES:
        # "cc: ...": the original's program is refused with that message
        refuse = want_orig[4:] if isinstance(want_orig, str) and \
            want_orig.startswith('cc: ') else None
        with tempfile.TemporaryDirectory(prefix='corr') as d:
            runs = {}
            for tag, opts, mode in RUNS:
                st, msgs, text = compile_s(cc, d, src, opts, mode)
                if st != 0 and refuse is not None and \
                        (tag in ('original', '-H') or
                         tag == 'none' and DEFAULT_RUN == 'original') \
                        and refuse in msgs:
                    text = 'cc: ' + msgs.strip()
                elif st != 0:
                    problems.append('%s %s (%s): cc -S exit status %d: %s'
                                    % (rule, name, tag, st, msgs.strip()[-200:]))
                    text = None
                runs[tag] = text
            if None in runs.values():
                continue
            if runs['-H'] != runs['original']:
                problems.append('%s %s: -H and MUTOS_MODE=original differ' % (rule, name))
            if runs['corrected'] != runs['-F']:
                problems.append('%s %s: MUTOS_MODE=corrected and -F differ' % (rule, name))
            if runs['none'] != runs[DEFAULT_RUN]:
                problems.append('%s %s: without a switch not the default, the %s mode'
                                % (rule, name, modes.DEFAULT))
            if runs['-F'] == runs['original']:
                problems.append('%s %s: -F does not change the code' % (rule, name))
            got_orig = runs['original'] if runs['original'].startswith('cc: ') else \
                simulate(runs['original'])
            got_c = simulate(runs['-F'])
            if not matches(got_orig, want_orig):
                problems.append('%s %s: in the original mode %r, pinned %r'
                                % (rule, name, got_orig, want_orig))
            if not matches(got_c, want_c):
                problems.append('%s %s: with -F %r, C says %r' % (rule, name, got_c, want_c))
            line = '%s %s: original %s, -F %s' % (
                rule, name, 'refused' if refuse is not None else got_orig, got_c)
            if realbin:
                for opts in (['-F'], ['-F', '-O']):
                    got = emulated(cc, d, src, opts)
                    if got != want_c & 0xff:
                        problems.append('%s %s: cc %s, run under mutosemu.py: %r, C says %d'
                                        % (rule, name, ' '.join(opts), got, want_c & 0xff))
                if want_emu is not None:
                    pins = want_emu if isinstance(want_emu, tuple) else (want_emu, want_emu)
                    for opts, pin in zip(([], ['-O']), pins):
                        got = emulated(cc, d, src, opts)
                        if got != pin:
                            problems.append('%s %s: cc %s, run under mutosemu.py: %r, '
                                            'pinned %r' % (rule, name, ' '.join(opts) or
                                                           '(the original mode)', got, pin))
                line += '; linked and emulated, with and without c2'
            lines.append(line)
    return problems, lines


# ---- the corrections that change how a compilation ends -------------------
#
# Some corrections change what cc and its passes say and leave, not what a
# program computes (since step F6). Each trigger is a command line of mutos_cc in a
# scratch directory with its files; its end - (exit status, what cc and the
# passes wrote, stdout then stderr, {name: bytes} of the files it left) - is
# pinned for the original mode and for the corrected one. With stand-ins,
# every pass is a script that writes its name and arguments to a line of
# the root's file trace, whose lines of as and ld count among the files as
# "trace" (CC-01: the names they get; cc's temporary names without their
# process number); else the passes are the MUTOS root's. A twin source, where there
# is one, must give the corrected run's .s with -F (C1-10: every constant
# atof() cannot convert is 1.0, as the first one is).

STAND_IN = b'#!/bin/sh\nprintf "%s\\n" "${0##*/} $*" >> "${0%/*}/../trace"\nexit 0\n'


def cc_end(cc, args, files, stand_ins, opts, mode):
    """mutos_cc <opts> <args> in a scratch directory with files: ((exit
    status, stdout + stderr, {name: bytes} of the files left), the rule
    log)."""
    with tempfile.TemporaryDirectory(prefix='corrcc') as tmp:
        work = os.path.join(tmp, 'w')
        os.makedirs(work)
        for name, data in files.items():
            path = os.path.join(work, name)
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'wb') as f:
                f.write(data)
        env = {k: v for k, v in os.environ.items()
               if k not in ('MUTOS_MODE', 'MUTOS_RULELOG', 'MUTOS_ROOT')}
        env['MUTOS_RULELOG'] = os.path.join(tmp, 'log')
        if mode:
            env['MUTOS_MODE'] = mode
        if stand_ins:
            root = os.path.join(tmp, 'root')
            for d in ('lib', 'bin', 'tmp'):
                os.makedirs(os.path.join(root, d))
            for p in ('lib/cpp', 'lib/c0', 'lib/c1', 'lib/c2', 'bin/as', 'bin/ld'):
                with open(os.path.join(root, p), 'wb') as f:
                    f.write(STAND_IN)
                os.chmod(os.path.join(root, p), 0o755)
            env['MUTOS_ROOT'] = root
        r = subprocess.run([cc] + list(opts) + list(args), cwd=work, capture_output=True,
                           env=env)
        left = {}
        for dirpath, _, names in os.walk(work):
            for n in names:
                rel = os.path.relpath(os.path.join(dirpath, n), work)
                if rel not in files:
                    left[rel] = check_accounting.read(os.path.join(dirpath, n))
        if stand_ins and os.path.exists(os.path.join(root, 'trace')):
            trace = check_accounting.read(os.path.join(root, 'trace'))
            trace = re.sub(rb'/tmp/ctm(\d)\d+', rb'/tmp/ctm\1',
                           trace.replace(root.encode() + b'/', b'<root>/'))
            left['trace'] = b''.join(ln + b'\n' for ln in trace.split(b'\n')
                                     if ln.startswith((b'as ', b'ld ')))
        return ((r.returncode, r.stdout + r.stderr, left),
                check_accounting.readlog(os.path.join(tmp, 'log')))


def cc_same(end, want):
    """Whether the end is the pinned one; a file pinned True may have any
    bytes."""
    st, msgs, left = end
    wst, wmsgs, wleft = want
    return st == wst and msgs == wmsgs and set(left) == set(wleft) and \
        all(w is True or left[n] == w for n, w in wleft.items())


def compile_triggers_cases():
    """[(rule, name, args, files, stand-ins, the original's end, the
    corrected mode's end, the twin source or None)]."""
    cases = []
    # C1-10: from the second constant atof() cannot convert on (L-07: its
    # scale overflows), the original's c1 is killed; the corrected one says
    # so each time and writes its .s whole
    unconv = '1.00000000000000000e-38'
    c10a = ('double d1 = %s;\ndouble d2 = %s;\nmain()\n{\n\treturn 0;\n}\n'
            % (unconv, unconv))
    c10b = ('int a[10];\n'
            'f(n)\n{\n\tint i, s;\n\n\ts = 0;\n\tfor (i = 0; i < n; i++)\n'
            '\t\ts += a[i] * i + a[n - i];\n\treturn s;\n}\n'
            'g(n)\n{\n\tswitch (n) {\n\tcase 1: return a[1];\n\tcase 2: return a[2] + n;\n'
            '\tcase 7: return a[n] * a[3];\n\t}\n\treturn f(n) + f(n + 1);\n}\n'
            'double\nh(x)\ndouble x;\n{\n\treturn x * %s;\n}\n'
            'double\nk(x)\ndouble x;\n{\n\treturn x + %s;\n}\n'
            'main()\n{\n\treturn g(3);\n}\n' % (unconv, unconv))
    fpe = lambda *lines: b''.join(b'%d: floating point over or under flow\n\n' % n
                                  for n in lines)
    cases += [
        ('C1-10', 'two constants atof() cannot convert', ['-S', 'p.c'],
         {'p.c': c10a.encode()}, False,
         (1, fpe(0), {'p.s': b''}), (1, fpe(0, 1), {'p.s': True}),
         c10a.replace(unconv, '1.0')),
        ('C1-10', 'the second in a function, after 512 bytes of code', ['-S', 'p.c'],
         {'p.c': c10b.encode()}, False,
         (1, fpe(18), {'p.s': True}), (1, fpe(18, 24), {'p.s': True}),
         c10b.replace(unconv, '1.0')),
    ]
    # CC-01: a source's name that would run past ts[] or a block; the
    # passes stand-ins (cc names each source when there are several; as
    # gets each object's name, ld the objects)
    fill = ['p' * 95 + '/a.c'] * 9 + ['p' * 25 + '/a.c']
    cc01a = fill + ['p' * 65 + '/a.c', 'q' * 60 + '/b.c']
    cc01b = ['-c'] + ['p' * 95 + '/a%d.c' % i for i in range(40)]
    srcs = lambda names: {n: b'' for n in names if n.endswith('.c')}
    named = lambda names: b''.join(n.encode() + b':\n' for n in names if n.endswith('.c'))
    asl = lambda objs: b''.join(b'as -gC -o %s <root>/tmp/ctm3\n' % o.encode() for o in objs)
    refused = (b"cc: a read of 7070, memory the original has not allocated (beyond the "
               b"break, the frames below main()'s) - the original depends on state the "
               b"port does not model here; refused\n")
    cases += [
        ('CC-01', 'ts[] full at tsa + 1000, a name into av[]', cc01a, srcs(cc01a), True,
         (0, named(cc01a), {'trace': asl(['a.o'] * 11 + ['b.o']) +
                            b'ld -X <root>/lib/crt0.o a.o ! -lc\n'}),
         (0, named(cc01a), {'trace': asl(['a.o'] * 11 + ['b.o']) +
                            b'ld -X <root>/lib/crt0.o a.o b.o -lc\n'}), None),
        ('CC-01', 'malloc() blocks, one overrun (the original: refused)', cc01b,
         srcs(cc01b), True,
         (2, named(cc01b[:11]) + refused, {'trace': asl(['a%d.o' % i for i in range(9)])}),
         (0, named(cc01b), {'trace': asl(['a%d.o' % i for i in range(40)])}), None),
    ]
    # C0-09: a source given by a long path, which cpp writes into its line
    # marks
    q = 'int x;\nmain()\n{\n\tint y;\n\n\ty = 3;\n\treturn y;\n}\n'
    pz = 'int x;\nmain()\n{\n\tint y;\n\n\ty = 3;\n\treturn y + z;\n}\n'
    d73, d70 = 'd' * 73, 'd' * 70
    cases += [
        ('C0-09', 'a valid source by a path of 77 characters', ['-c', d73 + '/q.c'],
         {d73 + '/q.c': q.encode()}, False,
         (1, b'd' * 64 + b'x:1: Symbol table overflow\n', {}), (0, b'', {'q.o': True}),
         None),
        ('C0-09', 'a message after a path of 74 characters', ['-c', d70 + '/p.c'],
         {d70 + '/p.c': pz.encode()}, False,
         (1, b'd' * 64 + b'z:7: z undefined; func. main\n', {}),
         (1, b'd' * 63 + b':7: z undefined; func. main\n', {}), None),
    ]
    return cases


def compile_triggers(cc):
    problems, lines = [], []
    for rule, name, args, files, stand_ins, want_orig, want_corr, twin in \
            compile_triggers_cases():
        what = '%s %s' % (rule, name)
        runs, logs_of = {}, {}
        for tag, opts, mode in RUNS:
            runs[tag], logs_of[tag] = cc_end(cc, args, files, stand_ins, opts, mode)
        tool = rule.split('-')[0].lower()
        if (runs['none'], logs_of['none']) != (runs[DEFAULT_RUN], logs_of[DEFAULT_RUN]):
            problems.append('%s: without a switch not the default, the %s mode'
                            % (what, modes.DEFAULT))
        for tag, kind in (('original', 'met'), ('-F', 'applied')):
            if not any(x[0] == tool and x[1] == rule and x[2] == kind for x in logs_of[tag]):
                problems.append('%s, %s: the rule log lacks "%s %s"' % (what, tag, rule, kind))
        if any(x[2] == 'applied' for x in logs_of['original'] + logs_of['-H']):
            problems.append('%s: an applied rule in the original mode' % what)
        for tags, want, whose in ((('original', '-H'), want_orig, 'the original\'s pinned'),
                                  (('-F', 'corrected'), want_corr, 'pinned')):
            for tag in tags:
                if not cc_same(runs[tag], want):
                    st, msgs, left = runs[tag]
                    problems.append('%s, %s: (%d, %r, %r), %s (%d, %r, %r)'
                                    % (what, tag, st, msgs, sorted(left), whose,
                                       want[0], want[1], sorted(want[2])))
        if twin is not None:
            with tempfile.TemporaryDirectory(prefix='corrtwin') as d:
                st, msgs, text = compile_s(cc, d, twin, ['-F'])
            got = runs['-F'][2].get('p.s')
            if st != 0 or got is None or got.decode('latin-1') != text:
                problems.append('%s, -F: the .s is not the twin\'s (1.0 for each constant)'
                                % what)
        lines.append('%s: original exit %d, -F exit %d' % (what, want_orig[0], want_corr[0]))
    return problems, lines


# ---- ld's corrections ------------------------------------------------------
#
# A link ends right when its exit status is 0 exactly if every message is a
# warning ("... (warning)"), the output is made executable exactly then,
# and an executable is as long as its header says. Each trigger pins how
# the original's link ends - (exit status, executable, messages) - and how
# the corrected mode's does.

def ld_triggers_cases():
    """[(rule, name, argv, files, libt (the root's lib/libt.a, out of date,
    or None), the original's end, the corrected mode's end[, extra])] -
    extra: {'logs': True} where the rule is met and applied though the end
    is the same, {'bytes': True} where the correction changes the output's
    bytes (LD-10)."""
    w = lambda *v: struct.pack('<%dH' % len(v), *v)
    mk = check_accounting.mkobj
    main_o = mk(text=w(0xe8, 0, 0x90c3), syms=[('_main', 0x22, 0), ('_foo', 0x20, 0)])
    foo_o = mk(text=w(0x90c3), data=w(1, 2), syms=[('_foo', 0x22, 0)])
    nr_o = mk(text=w(0x90c3), syms=[('_nr', 0x22, 0)], flag=1)
    nr2_o = mk(text=w(0x90c3), syms=[('_nr2', 0x22, 0)], flag=1)
    files = {'main.o': main_o, 'foo.o': foo_o,
             'p.a': check_accounting.mkar([('nr.o', nr_o)]),
             'q.a': check_accounting.mkar([('nr2.o', nr2_o)])}
    libt = check_accounting.mkranlib([('foo.o', foo_o)])
    nr = b'p.a(nr.o): No relocation bits\n'
    nr2 = b'q.a(nr2.o): No relocation bits\n'
    ood = b'/lib/libt.a(__.SYMDEF): out of date (warning)\n'
    return [
        ('LD-06', 'an error, then a warning', ['main.o', 'foo.o', 'p.a', '-lt'],
         files, libt, (0, True, b'ld:' + nr + ood), (1, False, b'ld:' + nr + ood)),
        ('LD-06', 'an error, then the warning twice',
         ['main.o', 'foo.o', 'p.a', '-lt', '-lt'], files, libt,
         (0, True, b'ld:' + nr + ood + b'ld:' + ood), (1, False, b'ld:' + nr + ood + ood)),
        ('LD-06', 'an error, a warning, an error', ['main.o', 'foo.o', 'p.a', '-lt', 'q.a'],
         files, libt, (1, False, b'ld:' + nr + ood + b'ld:' + nr2),
         (1, False, b'ld:' + nr + ood + nr2)),
        ('LD-06', 'a warning, then an error (as the original)',
         ['main.o', 'foo.o', '-lt', 'p.a'], files, libt,
         (1, False, b'ld:' + ood + b'ld:' + nr), (1, False, b'ld:' + ood + b'ld:' + nr)),
        ('LD-06', 'a warning alone (as the original)', ['main.o', 'foo.o', '-lt'],
         files, libt, (0, True, b'ld:' + ood), (0, True, b'ld:' + ood)),
    ] + ld_text_cases(files, nr) + ld_part_cases()


def ld_text_cases(files, nr):
    """The triggers of LD-08 and LD-09: texts at 64K."""
    def text(n, name):
        return check_accounting.mkobj(text=b'\x90' * n, syms=[(name, 0x22, 0)])

    big = {'big.o': text(65530, '_big'), 'b28.o': text(65528, '_b28'),
           'a.o': text(30000, '_a'), 'b.o': text(30000, '_b'), 'c.o': text(5530, '_c'),
           'c68.o': text(5468, '_c68'), 'c66.o': text(5466, '_c66'), 'p.a': files['p.a']}
    ovf = b'text overflow\n'
    return [
        ('LD-08', 'a text of 65,530 bytes', ['big.o'], big, None,
         (0, True, b''), (1, False, b'ld:' + ovf)),
        ('LD-08', 'texts of 30,000, 30,000 and 5,530 bytes', ['a.o', 'b.o', 'c.o'], big, None,
         (0, True, b''), (1, False, b'ld:' + ovf)),
        ('LD-08', 'a text of 65,530 bytes with -i', ['-i', 'big.o'], big, None,
         (0, True, b''), (1, False, b'ld:' + ovf)),
        ('LD-08', 'a text of 65,530 bytes after an error', ['big.o', 'p.a'], big, None,
         (1, False, b'ld:' + nr), (1, False, b'ld:' + nr + ovf)),
        ('LD-08', 'a text of 65,528 bytes (as the original)', ['b28.o'], big, None,
         (0, True, b''), (0, True, b'')),
        ('LD-09', 'a text of 65,528 bytes with -i', ['-i', 'b28.o'], big, None,
         (0, True, b''), (1, False, b'ld:' + ovf)),
        ('LD-09', 'texts of 30,000, 30,000 and 5,468 bytes with -n', ['-n', 'a.o', 'b.o', 'c68.o'],
         big, None, (0, True, b''), (1, False, b'ld:' + ovf)),
        ('LD-09', 'texts of 30,000, 30,000 and 5,466 bytes with -i (as the original)',
         ['-i', 'a.o', 'b.o', 'c66.o'], big, None, (0, True, b''), (0, True, b'')),
    ]


def ld_part_cases():
    """The triggers of LD-10 (-D's pad) and LD-11 (an object that ends where
    one of its parts begins)."""
    w = lambda *v: struct.pack('<%dH' % len(v), *v)
    mk = check_accounting.mkobj
    m_o = mk(text=w(0x90c3), syms=[('_main', 0x22, 0)])
    d_o = mk(text=w(0x90c3), data=w(1, 2), syms=[('_d', 0x23, 2)])
    h = mk(text=w(0x90c3), data=w(5, 6), syms=[('_h', 0x22, 0)])
    files = {'m.o': m_o, 'd.o': d_o,
             'h.o': h[:16],  # its header alone
             'hs.o': h[:16 + 2 + 4 + 6],  # all but its symbols
             'hc.o': h[:-4],  # cut inside its symbols
             'x.a': check_accounting.mkar([('h.o', h[:16])])}
    eof = lambda n: b'ld:%s: Premature EOF\n' % n
    return [
        ('LD-10', '-D 40, then data with a symbol', ['-D', '40', 'd.o', 'm.o'], files, None,
         (1, False, b'_d: ld:d.o: Multiply defined\n'), (0, True, b''), {'bytes': True}),
        ('LD-10', '-D 4000 after the files: the output short', ['m.o', 'd.o', '-D', '4000'],
         files, None, (0, True, b''), (0, True, b''), {'logs': True, 'bytes': True}),
        ('LD-10', '-D 40 with -i (as the original)', ['-i', '-D', '40', 'd.o', 'm.o'], files,
         None, (0, True, b''), (0, True, b'')),
        ('LD-11', 'an object of its header alone', ['m.o', 'h.o'], files, None,
         (0, True, b''), (4, False, eof(b'h.o'))),
        ('LD-11', 'an object without its symbols', ['m.o', 'hs.o'], files, None,
         (0, True, b''), (4, False, eof(b'hs.o'))),
        ('LD-11', 'an archive member of its header alone, asked for',
         ['-u', '_h', 'm.o', 'x.a'], files, None,
         (1, False, b'Undefined:\n_h\n'), (4, False, eof(b'x.a(h.o)'))),
        ('LD-11', 'an object cut inside its symbols (as the original)', ['m.o', 'hc.o'],
         files, None, (4, False, eof(b'hc.o')), (4, False, eof(b'hc.o'))),
    ]


def ld_end(res):
    """(exit status, executable, messages) of check_accounting.ld_run()'s
    result."""
    st, out, err, data, mode = res
    return st, mode is not None and bool(mode & 0o111), out + err


def ld_ends_right(res):
    """Why the link does not end as a link must, or None."""
    st, out, err, data, mode = res
    lines = [ln for ln in out.split(b'\n') if ln]
    warnings_only = all(ln.endswith(b'(warning)') for ln in lines)
    executable = mode is not None and bool(mode & 0o111)
    if (st == 0) != warnings_only:
        return 'exit status %d with %s' % (st, 'warnings only' if warnings_only
                                           else 'an error message')
    if executable != (st == 0):
        return 'exit status %d, the output %sexecutable' % (st, '' if executable else 'not ')
    if st == 0 and data is not None and len(data) >= 16:
        magic, t, d, b, sz, e, u, rel = struct.unpack_from('<8H', data)
        want = 16 + t + d + (0 if rel & 1 else t + d) + sz
        if magic in (0o407, 0o410, 0o411) and len(data) != want:
            return 'an executable of %d bytes, its header says %d' % (len(data), want)
    return None


def ld_emulated(argv, files, libt):
    """The emulated original ld against mutos_ld in the original mode, on the
    trigger (ldcmp.py's compare()): its kind ('same' or another)."""
    sys.path.insert(0, os.path.join(REPO, 'tests', 'realbin'))
    import ldcmp
    with tempfile.TemporaryDirectory(prefix='corrld') as tmp:
        src = os.path.join(tmp, 'src')
        os.makedirs(src)
        for n, data in files.items():
            with open(os.path.join(src, n), 'wb') as f:
                f.write(data)
        extra = [] if libt is None else \
            [('lib/libt.a', libt, check_accounting.LIBC_SYMDEF_TIME + 9)]
        root = ldcmp.make_root(os.path.join(tmp, 'root'), extra)
        # (ldcmp.py runs mutos_ld in the original mode)
        kind, detail = ldcmp.compare(argv, src, root, LD)
        return kind if kind == 'same' else '%s: %s' % (kind, detail)


def ld_triggers(ld, realbin):
    problems, lines = [], []
    for case in ld_triggers_cases():
        rule, name, argv, files, libt, want_orig, want_corr = case[:7]
        extra = case[7] if len(case) > 7 else {}
        runs, logs = {}, {}
        for tag, opts, mode in RUNS:
            runs[tag], logs[tag] = check_accounting.ld_run(ld, files, libt, opts + argv, mode)
        what = '%s %s (ld %s)' % (rule, name, ' '.join(argv))
        # the rule log: a trigger the correction changes meets the rule in
        # the original mode and applies it with -F; the others do neither
        changes = want_orig != want_corr or extra.get('logs', False)
        if (runs['none'], logs['none']) != (runs[DEFAULT_RUN], logs[DEFAULT_RUN]):
            problems.append('%s: without a switch not the default, the %s mode'
                            % (what, modes.DEFAULT))
        for tag, kind in (('original', 'met'), ('-F', 'applied')):
            has = any(x[0] == 'ld' and x[1] == rule and x[2] == kind for x in logs[tag])
            if has != changes:
                problems.append('%s, %s: the rule log %s "%s %s"'
                                % (what, tag, 'lacks' if changes else 'has', rule, kind))
        for tag in ('original', '-H'):
            if ld_end(runs[tag]) != want_orig:
                problems.append('%s, %s: %r, the original\'s pinned %r'
                                % (what, tag, ld_end(runs[tag]), want_orig))
        for tag in ('-F', 'corrected'):
            if ld_end(runs[tag]) != want_corr:
                problems.append('%s, %s: %r, pinned %r' % (what, tag, ld_end(runs[tag]), want_corr))
            why = ld_ends_right(runs[tag])
            if why:
                problems.append('%s, %s: %s' % (what, tag, why))
        # the output's bytes: the same in all runs that leave one, but where
        # the correction moves them (LD-10)
        if extra.get('bytes'):
            groups = (('original', '-H'), ('-F', 'corrected'))
        else:
            groups = (tuple(t for t, _, _ in RUNS),)
        for group in groups:
            if len({runs[t][3] for t in group if runs[t][3] is not None}) > 1:
                problems.append('%s: the output\'s bytes depend on the mode' % what)
        line = '%s %s: original %r, -F %r' % (rule, name, want_orig[:2], want_corr[:2])
        if realbin:
            kind = ld_emulated(argv, files, libt)
            if kind != 'same':
                problems.append('%s: the emulated original against mutos_ld: %s' % (what, kind))
            line += '; the emulated original the same'
        lines.append(line)
    return problems, lines


# ---- as's corrections ------------------------------------------------------
#
# An assembly ends right when its exit status is 0 exactly if it reported no
# error, and the object is left exactly then (AS-17: no object after an
# error). Each trigger is a source assembled by mutos_as ("as -o x.o x.s")
# in the five ways of RUNS, and pins how the original's assembly ends -
# (exit status, the object's bytes in hex or None if none is left, the
# messages: stdout and stderr) - and how the corrected mode's does. The rule
# log: a trigger the correction changes meets the rule in the original mode
# and applies it with -F; one it does not change does neither - unless the
# case says so (a sixth element, True: the rule is met where the original's
# output happens to come out right). With --realbin the emulated original as
# assembles each trigger too, and must end as mutos_as does in the original
# mode (tests/realbin/ascmp.py's compare())
# - or not finish, or depend on state the port does not model, where
# mutos_as refuses.
#
# A rule of as named after a bug of libc.a (L-05) is checked where the
# copy's conversions are: tests/libc_runtime/foldcheck.py and
# tests/mutos_as/float_coverage/libcatof.py copy (make check-libcatof).

AS = os.path.join(REPO, 'src', 'mutos_as', 'mutos_as')
AS_ARGS = ['-o', 'x.o', 'x.s']


def hx(text):
    """Bytes from hex digits, blanks and newlines ignored."""
    return bytes.fromhex(''.join(text.split()))


def errs(*errors):
    """The messages of an assembly with the errors [(text, line)]: each on
    the standard output (the listing), then each on the standard error and
    their count."""
    e = b''.join(b'***ERROR*** %s, line %d\n' % (t, n) for t, n in errors)
    return e + e + b'x.s: %d errors.\n' % len(errors)


def as_triggers_cases():
    """[(rule, name, source, the original's end, the corrected mode's end
    [, logs])], an end (exit status, the object or None, the messages)."""
    LONG = b'Line too long (more than 126 characters)'
    Z = b'z' + b's' * 25
    SX = b'Value out of range for a byte constant *n (-128 to 127)'
    BYTE = b'Value out of range for a byte constant (-128 to 255)'
    INT = b'Value out of range for a byte constant (0 to 255)'

    REFUSED09 = (b'as: a division by zero (or of -32768 by -1) in an expression: the original '
                 b'dies (AS-09) - the original depends on state the port does not model here; '
                 b'refused\n')
    DIV0 = b'Division by zero in an expression'
    HIGH = b'Illegal character (0200 or more) in code'
    EMPTY = b'Empty character constant'
    FAR = b'Far jump or call without its segment (jmpi off,#seg)'
    REFUSED16 = (b"as: an empty character constant (the original's value is the stack's "
                 b"leftover) - the original depends on state the port does not model here; "
                 b"refused\n")
    REFUSED14 = (b"as: a system call through crt0's far pointer, written over - the original "
                 b"depends on state the port does not model here; refused\n")
    DIVOVF = b'Division overflow in an expression (-32768 by -1)'
    BC = b'bc would branch when the carry is clear (blo: when set, bhis: when clear)'
    BNC = b'bnc would branch when the carry is set (bhis: when clear, blo: when set)'

    def FPE(text, line):
        e = b'***ERROR*** floating point over/under flow- assembly aborted\n%s, line %d\n' % (
            text, line)
        return e + e
    return [
        ('AS-04', 'aam (and aad, right)',
         b'.text\n\taam\n\taad\n',
         (0, hx('07010400000000000000000000000000d60ad50a00000000'), b''),
         (0, hx('07010400000000000000000000000000d40ad50a00000000'), b'')),
        ('AS-04', 'aam between two nops',
         b'.text\n\tnop\n\taam\n\tnop\n',
         (0, hx('0701040000000000000000000000000090d60a9000000000'), b''),
         (0, hx('0701040000000000000000000000000090d40a9000000000'), b'')),
        ('AS-04', 'aad alone (as the original)',
         b'.text\n\taad\n',
         (0, hx('07010200000000000000000000000000d50a0000'), b''),
         (0, hx('07010200000000000000000000000000d50a0000'), b'')),
        ('AS-07', "an odd .data, then .bss: the data's pad and its relocation word",
         b'.data\n\t.byte 1\n.bss\n\t.blkb 4.\n',
         (0, hx('0701000002000400000000000000000001'), b''),
         (0, hx('0701000002000400000000000000000001000000'), b'')),
        ('AS-07', 'an odd .data, then .bss with a label: the symbols two bytes early',
         b'.data\n\t.byte 1\n.bss\nb:\t.blkb 4.\n',
         (0, hx('07010000020004000c000000000000000100620000000000000004000000'), b''),
         (0, hx('07010000020004000c0000000000000001000000620000000000000004000000'), b'')),
        ('AS-07', 'an odd .text alone, then .bss',
         b'.text\n\tnop\n.bss\n\t.blkb 2\n',
         (0, hx('0701020000000200000000000000000090'), b''),
         (0, hx('0701020000000200000000000000000090000000'), b'')),
        ('AS-07', 'three bytes of .data, .bss, .text, .data, .bss',
         b'.data\n\t.byte 1,2,3\n.bss\n\t.blkb 2\n.text\n\tnop\n.data\n.bss\n',
         (0, hx('0701020004000200000000000000000090000102030000000000'), b''),
         (0, hx('07010200040002000000000000000000900001020300000000000000'), b'')),
        ('AS-07', 'an odd .text, then .bss, a symbol after it (as the original)',
         b'.text\n\tnop\nL:\tnop\n\tnop\n.bss\n\t.blkb 2\n',
         (0, hx('''
            07010400000002000c0000000000000090909000000000004c00000000000000
            02000100'''), b''),
         (0, hx('''
            07010400000002000c0000000000000090909000000000004c00000000000000
            02000100'''), b'')),
        ('AS-07', 'an odd .data, then .text (as the original)',
         b'.data\n\t.byte 1\n.text\n\tnop\n',
         (0, hx('070102000200000000000000000000009000010000000000'), b''),
         (0, hx('070102000200000000000000000000009000010000000000'), b'')),
        ('AS-08', 'foo = bar, then bar = 5',
         b'foo = bar\nbar = 5\n.text\n\tmov ax,#foo\n',
         (0, hx('''
            07010400000000001800000000000000b800000008800000666f6f0000000000
            20006e76626172000000000001000500'''), b''),
         (0, hx('''
            07010400000000001800000000000000b805000000000000666f6f0000000000
            01000500626172000000000001000500'''), b'')),
        ('AS-08', 'foo = bar, then the label bar',
         b'foo = bar\n.text\n\tmov ax,#foo\nbar:\tnop\n',
         (0, hx('''
            07010400000000001800000000000000b800009008800000666f6f0000000000
            20006e76626172000000000002000300'''), b''),
         (0, hx('''
            07010400000000001800000000000000b803009002800000666f6f0000000000
            02000300626172000000000002000300'''), b'')),
        ('AS-08', 'foo = bar, bar never defined: a reference to bar',
         b'foo = bar\n.text\n\tmov ax,#foo\n',
         (0, hx('''
            07010400000000001800000000000000b800000008800000666f6f0000000000
            20006e76626172000000000020000000'''), b''),
         (0, hx('''
            07010400000000001800000000000000b800000018800000666f6f0000000000
            00000000626172000000000020000000'''), b'')),
        ('AS-08', '.globl foo, foo = bar, then the label bar',
         b'.globl foo\nfoo = bar\n.text\n\tmov ax,#foo\nbar:\tnop\n',
         (0, hx('''
            07010400000000001800000000000000b800009008800000666f6f0000000000
            20007078626172000000000002000300'''), b''),
         (0, hx('''
            07010400000000001800000000000000b803009002800000666f6f0000000000
            22000300626172000000000002000300'''), b'')),
        ('AS-08', 'bar = 5, then foo = bar (as the original)',
         b'bar = 5\nfoo = bar\n.text\n\tmov ax,#foo\n',
         (0, hx('''
            07010400000000001800000000000000b8050000000000006261720000000000
            01000500666f6f000000000001000500'''), b''),
         (0, hx('''
            07010400000000001800000000000000b8050000000000006261720000000000
            01000500666f6f000000000001000500'''), b'')),
        ('AS-10', '(bp) with an immediate after a displacement: the immediate as the displacement',
         b'.text\n\tmov ax,10(bx)\n\tsub (bp),#16.\n',
         (0, hx('070108000000000000000000000000008b470a816e1010000000000000000000'), b''),
         (0, hx('070108000000000000000000000000008b470a816e0010000000000000000000'), b'')),
        ('AS-10', '(bp) with an immediate twice: the second gets its immediate',
         b'.text\n\tsub (bp),#16.\n\tsub (bp),#17.\n',
         (0, hx('''
            07010a00000000000000000000000000816e001000816e111100000000000000
            00000000'''), b''),
         (0, hx('''
            07010a00000000000000000000000000816e001000816e001100000000000000
            00000000'''), b'')),
        ('AS-10', 'mov (bp) of an immediate after a displacement',
         b'.text\n\tmov ax,10(bx)\n\tmov (bp),#16.\n',
         (0, hx('070108000000000000000000000000008b470ac7461010000000000000000000'), b''),
         (0, hx('070108000000000000000000000000008b470ac7460010000000000000000000'), b'')),
        ('AS-10', '(bp) before any value, then a .float (AS-06: the original crashes)',
         b'.text\n\tmov ax,(bp)\n.data\n\t.float 1.5\n',
         (2, None, b"as: the stack grown through crt0's far pointer, written over by (bp) before any value (AS-06): the original jumps to its start - the original depends on state the port does not model here; refused\n"),
         (0, hx('070104000400000000000000000000008b460000000040810000000000000000'), b'')),
        ('AS-10', '(bp) with an immediate after a nop (as the original, the rule met)',
         b'.text\n\tnop\n\tsub (bp),#16.\n',
         (0, hx('0701060000000000000000000000000090816e001000000000000000'), b''),
         (0, hx('0701060000000000000000000000000090816e001000000000000000'), b''), True),
        ('AS-10', '0(bp) with an immediate after a displacement (as the original)',
         b'.text\n\tmov ax,10(bx)\n\tsub 0(bp),#16.\n',
         (0, hx('070108000000000000000000000000008b470a816e0010000000000000000000'), b''),
         (0, hx('070108000000000000000000000000008b470a816e0010000000000000000000'), b'')),
        ('AS-11', 'ble @cx',
         b'.text\n\tble @cx\n',
         (0, hx('070104000000000000000000000000007f02eae100000000'), b''),
         (0, hx('070104000000000000000000000000007f02ffe100000000'), b'')),
        ('AS-11', 'ble @(bx)',
         b'.text\n\tble @(bx)\n',
         (0, hx('070104000000000000000000000000007f02ea2700000000'), b''),
         (0, hx('070104000000000000000000000000007f02ff2700000000'), b'')),
        ('AS-11', 'ble @10(bx)',
         b'.text\n\tble @10(bx)\n',
         (0, hx('070106000000000000000000000000007f03ea670a00000000000000'), b''),
         (0, hx('070106000000000000000000000000007f03ff670a00000000000000'), b'')),
        ('AS-11', 'ble @x, x a label after it',
         b'.text\n\tble @x\nx:\tnop\n',
         (0, hx('''
            07010800000000000c000000000000007f04ea26060090000000000002000000
            780000000000000002000600'''), b''),
         (0, hx('''
            07010800000000000c000000000000007f04ff26060090000000000002000000
            780000000000000002000600'''), b'')),
        ('AS-11', 'bgt cx (rule 71)',
         b'.text\n\tbgt cx\n',
         (0, hx('070104000000000000000000000000007e02eae100000000'), b''),
         (0, hx('070104000000000000000000000000007e02ffe100000000'), b'')),
        ('AS-11', 'jmp @cx (as the original)',
         b'.text\n\tjmp @cx\n',
         (0, hx('07010200000000000000000000000000ffe10000'), b''),
         (0, hx('07010200000000000000000000000000ffe10000'), b'')),
        ('AS-11', 'beq to a label (as the original)',
         b'.text\n\tbeq x\nx:\tnop\n',
         (0, hx('''
            07010600000000000c000000000000007503e900009000000000000078000000
            0000000002000500'''), b''),
         (0, hx('''
            07010600000000000c000000000000007503e900009000000000000078000000
            0000000002000500'''), b'')),
        # the buffer holds 126 characters and the linefeed
        ('AS-13', 'a statement of 127 characters: the rest of the file dropped',
         b'.text\n\tmov ax,bx' + b' ' * 117 + b'\n\tnop\n',
         (2, hx('070100000000000000000000000000000000'), errs((b'syntax error', 2))),
         (2, None,
         errs((LONG, 2)))),
        ('AS-13', 'a comment of 128 characters: its last a name',
         b'.text\n|' + b'c' * 126 + b'T\n\tnop\n',
         (0, hx('''
            07010400000000000c0000000000000000009000080000005400000000000000
            20000000'''), b''),
         (2, None,
         errs((LONG, 2)))),
        ('AS-13', 'a statement and a comment of 130 characters: its tail an instruction',
         b'.text\n\tnop\t|' + b'c' * 121 + b'nop\n',
         (0, hx('0701020000000000000000000000000090900000'), b''),
         (2, None,
         errs((LONG, 2)))),
        ('AS-13', 'a comment of 127 characters: right, as two lines (the error a line late)',
         b'.text\n|' + b'c' * 126 + b'\n\tnop\n\tfoo bar\n',
         (2, hx('''
            070104000000000018000000000000009000000008800000666f6f0000000000
            20000000626172000000000020000000'''), errs((b'syntax error', 5))),
         (2, None,
         errs((LONG, 2), (b'syntax error', 4)))),
        ('AS-13', 'a statement of 126 characters (as the original)',
         b'.text\n\tmov ax,bx' + b' ' * 116 + b'\n\tnop\n',
         (0, hx('070104000000000000000000000000008bc3900000000000'), b''),
         (0, hx('070104000000000000000000000000008bc3900000000000'), b'')),
        # sums whose bucket below the table is a global of the original's:
        # -24 the line number, -25 the location counter, -2 the word of "."'s name
        ('AS-15', 'a name hashed onto the line number: a later message',
         b'.text\n\tnop\n' + Z + b':\tnop\n\tjmp\t' + Z + b'\n\tfoo bar\n',
         (2, hx('''
            070108000000000030000000000000009090e9fbff0000000000198028800000
            7a73737373737373020001007a7373737373737320000000666f6f0000000000
            20000000626172000000000020000000'''),
         errs((b'syntax error', 30857))),
         (2, None,
         errs((b'syntax error', 5)))),
        ('AS-15', 'a name hashed onto the location counter, in .bss',
         b'.bss\n\t.blkb 2\n_' + b't' * 27 + b':\t.blkb 2\n',
         (0, hx('07010000000060780c000000000000005f7474747474747404000200'), b''),
         (0, hx('07010000000004000c000000000000005f7474747474747404000200'), b'')),
        ('AS-15', 'a name hashed onto the word of "."s name (as the original, the rule met)',
         b'.text\n\tnop\na' + b'l' * 26 + b':\tnop\n\tjmp\ta' + b'l' * 26 + b'\n',
         (0, hx('''
            07010600000000000c000000000000009090e9fcff00000000000000616c6c6c
            6c6c6c6c02000100'''), b''),
         (0, hx('''
            07010600000000000c000000000000009090e9fcff00000000000000616c6c6c
            6c6c6c6c02000100'''), b''), True),
        ('AS-18', 'add bx,*200.: add bx,-56',
         b'.text\n\tadd bx,*200.\n',
         (0, hx('0701040000000000000000000000000083c3c80000000000'), b''),
         (2, None,
          errs((SX, 2)))),
        ('AS-18', 'add bx,*-129., cmp cx,*128.',
         b'.text\n\tadd bx,*-129.\n\tcmp cx,*128.\n',
         (0, hx('0701060000000000000000000000000083c37f83f980000000000000'), b''),
         (2, None,
          errs((SX, 2), (SX, 3)))),
        ('AS-18', 'mov al,*300.: mov al,44',
         b'.text\n\tmov al,*300.\n',
         (0, hx('07010200000000000000000000000000b02c0000'), b''),
         (2, None,
          errs((BYTE, 2)))),
        ('AS-18', 'int *300.: int 44',
         b'.text\n\tint *300.\n',
         (0, hx('07010200000000000000000000000000cd2c0000'), b''),
         (2, None,
          errs((INT, 2)))),
        ('AS-18', 'add bx,*N, N = 200. defined after it (pass 2)',
         b'.text\n\tadd bx,*N\nN = 200.\n',
         (0, hx('''
            07010400000000000c0000000000000083c3c800000000004e00000000000000
            0100c800'''), b''),
         (2, None,
          errs((SX, 2)))),
        ('AS-18', 'int *N, N = -1 defined after it (pass 2)',
         b'.text\n\tint *N\nN = -1\n',
         (0, hx('07010200000000000c00000000000000cdff00004e000000000000000100ffff'), b''),
         (2, None,
          errs((INT, 2)))),
        ('AS-18', 'movb (bx),*256. and *-129.; *255. and *-128. right',
         b'.text\n\tmovb (bx),*256.\n\tmovb (bx),*-129.\n\tmovb (bx),*255.\n\tmovb (bx),*-128.\n',
         (0, hx('''
            07010c00000000000000000000000000c60700c6077fc607ffc6078000000000
            0000000000000000'''), b''),
         (2, None,
          errs((BYTE, 2), (BYTE, 3)))),
        ('AS-18', 'the ends of each range (as the original)',
         b'.text\n\tadd bx,*127.\n\tadd bx,*-128.\n\tmov al,*255.\n\tandb al,*-128.\n\tint *255.\n\tint *0\n',
         (0, hx('''
            07010e0000000000000000000000000083c37f83c380b0ff2480cdffcd000000
            000000000000000000000000'''), b''),
         (0, hx('''
            07010e0000000000000000000000000083c37f83c380b0ff2480cdffcd000000
            000000000000000000000000'''), b'')),
        ('AS-18', 'a constant #n in a byte form, cut as C converts (as the original)',
         b'.text\n\torb *23.(bx),#16384.\n\tandb *7.(bx),#-129.\n\tmov al,#300.\n',
         (0, hx('''
            07010a00000000000000000000000000804f17008067077fb02c000000000000
            00000000'''), b''),
         (0, hx('''
            07010a00000000000000000000000000804f17008067077fb02c000000000000
            00000000'''), b'')),
        # onfpe()'s message, the second string atof()'s frame from the
        # overflowed operand on (the original) or empty (the correction)
        ('AS-03', '.float 1e300',
         b'.data\n\t.float 1e300\n',
         (4, None, FPE(b'\xb6p+\xa8\xad\xc5\x1d\xcb]\xea{\xce2~\x0f\xe7', 2)),
         (4, None, FPE(b'', 2))),
        ('AS-03', '.double 2e305 on a later line',
         b'.data\n\t.word 1\n\t.double 2e305\n',
         (4, None, FPE(b'\xb6p+\xa8\xad\xc5\x1d\xcb|\xd4QF\xf0\xf3Z\xf2', 3)),
         (4, None, FPE(b'', 3))),
        ('AS-03', '.double 1e40 (as the original: no overflow)',
         b'.data\n\t.double 1e40\n',
         (0, hx('0701000008000000000000000000000027e51a8e4f196b050000000000000000'), b''),
         (0, hx('0701000008000000000000000000000027e51a8e4f196b050000000000000000'), b'')),
        ('AS-09', '.word 7/0 (and a .word after it)',
         b'.data\n\t.word 7/0\n\t.word 3\n',
         (2, None, REFUSED09),
         (2, None,
          errs((DIV0, 2)))),
        ('AS-09', '.word 5^0: the remainder',
         b'.data\n\t.word 5^0\n',
         (2, None, REFUSED09),
         (2, None,
          errs((DIV0, 2)))),
        ('AS-09', '.word /8000/-1: the quotient out of range',
         b'.data\n\t.word /8000/-1\n',
         (2, None, REFUSED09),
         (2, None,
          errs((DIVOVF, 2)))),
        ('AS-09', '.word 7/N, N = 0 defined after it (pass 2)',
         b'.data\n\t.word 7/N\nN = 0\n',
         (2, b'', REFUSED09),
         (2, None,
          errs((DIV0, 2)))),
        ('AS-09', 'divisions that do not trap (as the original)',
         b'.data\n\t.word 7/2, 7^2, /8000/2\n',
         (0, hx('070100000600000000000000000000000300010000c0000000000000'), b''),
         (0, hx('070100000600000000000000000000000300010000c0000000000000'), b'')),
        ('AS-14', 'a byte 0200 alone: the end of the input, both nops gone',
         b'.text\n\tnop\n\t\x80\n\tnop\n',
         (0, hx('070100000000000000000000000000000000'), b''),
         (2, None,
          errs((HIGH, 3)))),
        ('AS-14', 'a byte 0377 before std',
         b'.text\n\tnop\n\t\xff\n\tstd\n',
         (0, hx('070100000000000000000000000000000000'), b''),
         (2, None,
          errs((HIGH, 3)))),
        ('AS-14', 'a byte 0351 alone (AS-15: the original crashes)',
         b'.text\n\tnop\n\t\xe9\n\tnop\n',
         (2, None,
          REFUSED14),
         (2, None,
          errs((HIGH, 3)))),
        ('AS-14', 'a byte 0341 in a label',
         b'a\xe1b:\tnop\n',
         (0, hx('07010200000000000c000000000000009000000061e162000000000002000000'), b''),
         (2, None,
          errs((HIGH, 1), (b'syntax error', 1)))),
        ('AS-14', 'a byte 0346 in a hexadecimal number',
         b'.data\n\t.word /1\xe6\n',
         (2, hx('07010000020000000c0000000000000001000000e60000000000000020000000'),
          errs((b'syntax error', 2))),
         (2, None,
          errs((HIGH, 2)))),
        ('AS-14', 'in a comment, a string and a character constant (as the original)',
         b".text\n\tnop\t| caf\xe9\n\t.asciz *caf\xe9*\n\t.word '\xe9'\n",
         (0, hx('0701080000000000000000000000000090636166e900e9ff0000000000000000'), b''),
         (0, hx('0701080000000000000000000000000090636166e900e9ff0000000000000000'), b'')),
        ('AS-16', ".word '' (the original's value is the stack's)",
         b".data\n\t.word ''\n\t.word 1\n",
         (2, None, REFUSED16),
         (2, None,
          errs((EMPTY, 2)))),
        ('AS-16', "mov al,*'' in code",
         b".text\n\tmov al,*''\n",
         (2, None, REFUSED16),
         (2, None,
          errs((EMPTY, 2)))),
        ('AS-16', ".word 'a' and 'ab' (as the original)",
         b".data\n\t.word 'a', 'ab'\n",
         (0, hx('070100000400000000000000000000006100626100000000'), b''),
         (0, hx('070100000400000000000000000000006100626100000000'), b'')),
        ('AS-17', 'a sum of two relocatable values in pass 2: the stale type 6752',
         b'.data\n\t.word _a+_b\n.text\n_a:\tnop\n_b:\tnop\n',
         (2, hx('''
            0701020002000000180000000000000090900100000052675f61000000000000
            020000005f6200000000000002000100'''),
          errs((b'Illegal relocatable expression', 2))),
         (2, None,
          errs((b'Illegal relocatable expression', 2)))),
        ('AS-17', 'a difference of two segments after a sum: its type',
         b'.data\nx:\t.word y+2\n\t.word y-x\n.text\ny:\tnop\n',
         (2, hx('''
            0701020004000000180000000000000090000200000000000200020078000000
            0000000003000000790000000000000002000000'''),
          errs((b'Illegal relocatable expression', 3))),
         (2, None,
          errs((b'Illegal relocatable expression', 3)))),
        ('AS-17', 'a syntax error',
         b'.text\n\tfoo bar\n\tnop\n',
         (2, hx('''
            070104000000000018000000000000000000900008000000666f6f0000000000
            20000000626172000000000020000000'''),
          errs((b'syntax error', 2))),
         (2, None,
          errs((b'syntax error', 2)))),
        ('AS-17', 'no error (as the original)',
         b'.text\n\tnop\n',
         (0, hx('0701020000000000000000000000000090000000'), b''),
         (0, hx('0701020000000000000000000000000090000000'), b'')),
        ('AS-05', 'hlt',
         b'.text\n\thlt\n',
         (0, hx('07010200000000000c0000000000000000000800686c74000000000020000000'), b''),
         (0, hx('07010200000000000000000000000000f4000000'), b'')),
        ('AS-05', 'hlt between two nops',
         b'.text\n\tnop\n\thlt\n\tnop\n',
         (0, hx('''
            07010400000000000c000000000000009000009008800000686c740000000000
            20000000'''), b''),
         (0, hx('0701040000000000000000000000000090f4900000000000'), b'')),
        ('AS-05', 'fcomsp of a word in memory',
         b'.text\n\tfcomsp (bx)\n',
         (2, hx('07010200000000000c000000000000000000080066636f6d7370000020000000'),
          errs((b'syntax error', 2))),
         (0, hx('07010200000000000000000000000000d81f0000'), b'')),
        ('AS-05', 'fstsp and fcoms, found by the original (as the original)',
         b'.text\n\tfstsp (bx)\n\tfcoms (bx)\n',
         (0, hx('07010400000000000000000000000000d91fd81700000000'), b''),
         (0, hx('07010400000000000000000000000000d91fd81700000000'), b'')),
        ('AS-05', '.byte /f4, as mch.s writes hlt (as the original)',
         b'.text\n\t.byte /f4\n',
         (0, hx('07010200000000000000000000000000f4000000'), b''),
         (0, hx('07010200000000000000000000000000f4000000'), b'')),
        ('AS-12', 'jmpi 5, then nop: the nop at byte 7',
         b'.text\n\tjmpi 5\n\tnop\n',
         (0, hx('07010800000000000000000000000000ea050000000000900000000000000000'), b''),
         (2, None,
          errs((FAR, 2)))),
        ('AS-12', 'calli _f, then nop: two zero bytes executed after the call',
         b'.text\n\tcalli _f\n\tnop\n',
         (0, hx('''
            07010800000000000c000000000000009a000000000000900880000000000000
            5f6600000000000020000000'''), b''),
         (2, None,
          errs((FAR, 2)))),
        ('AS-12', 'jmpi /20,#/fffb, the jump mch.s writes as five .bytes (as the original)',
         b'.text\n\tjmpi /20,#/fffb\n',
         (0, hx('07010600000000000000000000000000ea2000fbff00000000000000'), b''),
         (0, hx('07010600000000000000000000000000ea2000fbff00000000000000'), b'')),
        ('AS-12', 'calli _f,*0 (as the original)',
         b'.text\n\tcalli _f,*0\n\tnop\n',
         (0, hx('''
            07010600000000000c000000000000009a00000000900880000000005f660000
            0000000020000000'''), b''),
         (0, hx('''
            07010600000000000c000000000000009a00000000900880000000005f660000
            0000000020000000'''), b'')),
        # bc is 72 03 E9 (jc over the jmp: reaches L when the carry is
        # clear), bnc 73 03 E9 (when it is set) - bhis's and blo's bytes
        # AS-19: the intermediate file is removed on every way out. The ends
        # are pinned with the number of files left in the root's tmp/.
        ('AS-19', 'cannot open output file',
         b'.text\n\tnop\n',
         (4, None, b'cannot open output file nodir/x.o\n', 1),
         (4, None, b'cannot open output file nodir/x.o\n', 0),
         {'args': ['-o', 'nodir/x.o', 'x.s']}),
        ('AS-19', 'the standard input without -o',
         b'.text\n\tnop\n',
         (4, None, b'Warning input file (null) does not end in .s\ncannot open output file \n',
          1),
         (4, None, b'Warning input file (null) does not end in .s\ncannot open output file \n',
          0),
         {'args': [], 'stdin': b'.text\n\tnop\n'}),
        ('AS-20', 'bc and bnc to a label: on the carry clear and set',
         b'.text\n\tbc L\n\tbnc L\nL:\tnop\n',
         (0, hx('''
            07010c00000000000c000000000000007203e905007303e90000900000000000
            00000000000000004c0000000000000002000a00'''), b''),
         (2, None,
          errs((BC, 2), (BNC, 3)))),
        ('AS-20', 'bc @cx and bnc cx (rules 70 and 71; AS-11 not reached)',
         b'.text\n\tbc @cx\n\tbnc cx\n',
         (0, hx('070108000000000000000000000000007202eae17302eae10000000000000000'), b''),
         (2, None,
          errs((BC, 2), (BNC, 3)))),
        ('AS-20', 'bnc @(bx) and bc to an external (rules 69 and 68)',
         b'.text\n\tbnc @(bx)\n\tbc _f\n',
         (0, hx('''
            07010a00000000000c000000000000007302ea277203e9f7ff00000000000000
            098000005f6600000000000020000000'''), b''),
         (2, None,
          errs((BNC, 2), (BC, 3)))),
        ('AS-20', 'blo, bhis, jc and jnc (as the original)',
         b'.text\n\tblo L\n\tbhis L\nL:\tjc L\n\tjnc L\n',
         (0, hx('''
            07010e00000000000c000000000000007303e905007203e9000072fe73fc0000
            0000000000000000000000004c0000000000000002000a00'''), b''),
         (0, hx('''
            07010e00000000000c000000000000007303e905007203e9000072fe73fc0000
            0000000000000000000000004c0000000000000002000a00'''), b'')),
    ]


def as_run(as_, src, opts=(), mode=None, args=None, stdin=b''):
    """mutos_as <opts> -o x.o x.s (or <opts> <args>, the standard input
    stdin) in a scratch directory with its own MUTOS root: ((exit status,
    the object or None, stdout + stderr, the number of files left in the
    root's tmp/), the rule log)."""
    with tempfile.TemporaryDirectory(prefix='corras') as tmp:
        root = os.path.join(tmp, 'root')
        os.makedirs(os.path.join(root, 'tmp'))
        with open(os.path.join(tmp, 'x.s'), 'wb') as f:
            f.write(src)
        env = {k: v for k, v in os.environ.items()
               if k not in ('MUTOS_MODE', 'MUTOS_RULELOG')}
        env['MUTOS_ROOT'] = root
        env['MUTOS_RULELOG'] = os.path.join(tmp, 'log')
        if mode:
            env['MUTOS_MODE'] = mode
        r = subprocess.run([as_] + list(opts) + list(AS_ARGS if args is None else args),
                           cwd=tmp, capture_output=True, env=env, input=stdin)
        obj = check_accounting.read(os.path.join(tmp, 'x.o'))
        return ((r.returncode, obj, r.stdout + r.stderr,
                 len(os.listdir(os.path.join(root, 'tmp')))),
                check_accounting.readlog(os.path.join(tmp, 'log')))


def as_same(end, want):
    """Whether the run's end is the pinned one: a pin of three - (exit
    status, object, messages) - leaves the files in tmp/ out."""
    return end == want if len(want) == 4 else end[:3] == want


def as_ends_right(end, no_tmp=False):
    """Why the assembly does not end as an assembly must, or None; no_tmp
    (AS-19 active): nor may it leave its intermediate file."""
    st, obj, msgs, left = end
    if no_tmp and left:
        return 'its intermediate file left in tmp/'
    # an error: "***ERROR***", or a file the assembler cannot open
    bad = b'***ERROR***' in msgs or b'annot open' in msgs
    if (st == 0) != (not bad):
        return 'exit status %d with%s an error message' % (st, '' if bad else 'out')
    if (obj is not None) != (st == 0):
        return 'exit status %d, %s object left' % (st, 'an' if obj is not None else 'no')
    return None


def as_emulated(src, args=None, stdin=b''):
    """The emulated original as against mutos_as in the original mode, on the
    trigger: its kind ('same' or another, with the detail) - 'refused'
    where the port refuses because the original does not finish (it
    crashes or loops: AS-06, AS-09, AS-14's byte 0351) or its result
    depends on state the port does not model (AS-16's stack byte)."""
    sys.path.insert(0, os.path.join(REPO, 'tests', 'realbin'))
    import ascmp
    with tempfile.TemporaryDirectory(prefix='corras') as tmp:
        with open(os.path.join(tmp, 'x.s'), 'wb') as f:
            f.write(src)
        # (ascmp.py runs mutos_as in the original mode)
        res = ascmp.compare(AS_ARGS if args is None else args, tmp, port=AS,
                            stdin=stdin)
        kind, _ = ascmp.classify(res)
        if kind != 'same' and res.pst == 2 and \
                b'the original depends on state the port does not model here; refused' \
                in res.perr:
            return 'refused'
        return kind if kind == 'same' else '%s: %s' % (kind, ascmp.detail(res))


def show_end(end):
    st, obj, msgs = end[:3]
    return '(%d, %s, %r%s)' % (st, 'None' if obj is None else obj.hex(), msgs,
                               ', %d in tmp/' % end[3] if len(end) == 4 else '')


def as_triggers(as_, realbin):
    problems, lines = [], []
    ends_right = 'AS-17' in active_corrections('as')
    no_tmp = 'AS-19' in active_corrections('as')
    for case in as_triggers_cases():
        rule, name, src, want_orig, want_corr = case[:5]
        changes = want_orig != want_corr
        extra = case[5] if len(case) > 5 else {}
        if isinstance(extra, bool):
            extra = {'logs': extra}
        logs = extra.get('logs', changes)
        args, stdin = extra.get('args'), extra.get('stdin', b'')
        runs, logs_of = {}, {}
        for tag, opts, mode in RUNS:
            runs[tag], logs_of[tag] = as_run(as_, src, opts, mode, args, stdin)
        what = '%s %s' % (rule, name)
        if (runs['none'], logs_of['none']) != (runs[DEFAULT_RUN], logs_of[DEFAULT_RUN]):
            problems.append('%s: without a switch not the default, the %s mode'
                            % (what, modes.DEFAULT))
        for tag, kind in (('original', 'met'), ('-F', 'applied')):
            has = any(x[0] == 'as' and x[1] == rule and x[2] == kind for x in logs_of[tag])
            if has != logs:
                problems.append('%s, %s: the rule log %s "%s %s"'
                                % (what, tag, 'lacks' if logs else 'has', rule, kind))
        if any(x[2] == 'applied' for x in logs_of['original'] + logs_of['-H']):
            problems.append('%s: an applied rule in the original mode' % what)
        for tag in ('original', '-H'):
            if not as_same(runs[tag], want_orig):
                problems.append('%s, %s: %s, the original\'s pinned %s'
                                % (what, tag, show_end(runs[tag]), show_end(want_orig)))
        for tag in ('-F', 'corrected'):
            if not as_same(runs[tag], want_corr):
                problems.append('%s, %s: %s, pinned %s'
                                % (what, tag, show_end(runs[tag]), show_end(want_corr)))
            why = as_ends_right(runs[tag], no_tmp) if ends_right else None
            if why:
                problems.append('%s, %s: %s' % (what, tag, why))
        line = '%s %s: original exit %d, -F exit %d%s' % (
            rule, name, want_orig[0], want_corr[0],
            '' if changes else ' (as the original)')
        if realbin:
            kind = as_emulated(src, args, stdin)
            if kind not in ('same', 'refused'):
                problems.append('%s: the emulated original against mutos_as: %s' % (what, kind))
            line += '; the emulated original %s' % (
                'the same' if kind == 'same' else
                'crashes, loops or reads what is not modelled: the port refuses')
        lines.append(line)
    return problems, lines


# the tree's probes of a bug the corrected mode corrects: their ends may
# differ with -F where that rule applies (and only there)
AS_PROBES = {'tests/mutos_as/float_open/fltsig.s': {'AS-03'}}


def as_tree(as_):
    """Every assembler source of the tree (the tracked .s and .s.golden
    files: the kernel's, libc_recon, the compiler's goldens and outputs, the
    80186/V30 tests) assembled with -H and with -F, plain and with cc's -gC,
    with and without -1: the same exit status, object and messages but where
    the corrected mode's L-05 applies (the floating constants of the
    copy's runtime) and in a probe of a corrected bug (AS_PROBES) - and
    where an assembly reports an error, no object with -F (AS-17), and no
    intermediate file left in tmp/ with -F (AS-19, which changes nothing
    else). Returns (problems, lines, {rule: sources it applied in})."""
    problems, applied = [], {}
    no_tmp = 'AS-19' in active_corrections('as')
    names = subprocess.run(['git', 'ls-files'], cwd=REPO, capture_output=True,
                           text=True).stdout.split()
    srcs = [n for n in names if n.endswith('.s') or n.endswith('.s.golden')]
    runs = 0
    with tempfile.TemporaryDirectory(prefix='corrtree') as tmp:
        root = os.path.join(tmp, 'root')
        os.makedirs(os.path.join(root, 'tmp'))
        env = {k: v for k, v in os.environ.items()
               if k not in ('MUTOS_MODE', 'MUTOS_RULELOG')}
        env['MUTOS_ROOT'] = root
        obj, log = os.path.join(tmp, 'x.o'), os.path.join(tmp, 'log')
        for src in srcs:
            for opts in ([], ['-gC'], ['-1'], ['-gC', '-1']):
                ends = {}
                for mode in ('-H', '-F'):
                    for f in (obj, log):
                        if os.path.exists(f):
                            os.unlink(f)
                    e = dict(env, MUTOS_RULELOG=log)
                    r = subprocess.run([as_, mode] + opts + ['-o', obj, os.path.join(REPO, src)],
                                       capture_output=True, env=e)
                    ends[mode] = (r.returncode, check_accounting.read(obj), r.stdout, r.stderr)
                    rules = {x[1] for x in check_accounting.readlog(log)
                             if x[0] == 'as' and x[2] == 'applied'}
                    left = os.listdir(os.path.join(root, 'tmp'))
                    if left and mode == '-F' and no_tmp:
                        problems.append('the tree\'s %s (as -F %s): its intermediate file '
                                        'left in tmp/' % (src, ' '.join(opts)))
                    for n in left:
                        os.unlink(os.path.join(root, 'tmp', n))
                runs += 1
                for rule in rules:
                    applied.setdefault(rule, set()).add(src)
                if 'AS-17' in rules:
                    # no object after an error: the rest of the end the same
                    st, _, out, err = ends['-H']
                    ends['-H'] = (st, None, out, err)
                    rules = rules - {'AS-17'}
                rules = rules - {'AS-19'}  # no intermediate file left: checked above
                if ends['-H'] != ends['-F'] and \
                        not rules <= {'L-05'} | AS_PROBES.get(src, set()):
                    problems.append('the tree\'s %s (as %s): -F gives another end, '
                                    'applied: %s' % (src, ' '.join(opts) or '(no option)',
                                                     ', '.join(sorted(rules)) or 'none'))
    line = '%d assemblies of the tree\'s %d assembler sources with -H and -F: the same but ' \
        'where L-05 converts a constant, in the probes of corrected bugs and (AS-17) no ' \
        'object after an error, and with -F no intermediate file left (AS-19); applied: %s' % (
            runs, len(srcs), '; '.join('%s in %s' % (r, ', '.join(sorted(s)))
                                       for r, s in sorted(applied.items())) or 'none')
    return problems, [line], applied


def active_corrections(tool):
    """The rules of docs/RULES.md's register that are active corrections of
    tool (cc, c0, c1, ld, as)."""
    out = []
    with open(os.path.join(REPO, 'docs', 'RULES.md'), encoding='utf-8') as f:
        for line in f:
            cells = [c.strip().strip('`') for c in line.strip().strip('|').split('|')]
            if len(cells) >= 4 and re.fullmatch(r'[A-Z0-9]+-\d+', cells[0]) and \
                    cells[1] == tool and cells[2] == '-F' and cells[3] == 'active':
                out.append(cells[0])
    return out


def fuzz(n):
    problems, lines = [], []
    for extra in ([], ['--longs'], ['--longs', '--regs']):
        r = subprocess.run([sys.executable, os.path.join(FUZZ, 'fuzz_c.py'), '-n', str(n),
                            '-s', '1', '--mode', 'corrected'] + extra,
                           capture_output=True, text=True)
        out = [ln for ln in r.stdout.splitlines() if ln.strip()]
        lines += out[:3]
        if r.returncode != 0:
            problems.append('fuzz_c.py --mode corrected%s: exit status %d'
                            % (' ' + ' '.join(extra) if extra else '', r.returncode))
            lines += out[3:]
    return problems, lines


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--cc', default=CC)
    ap.add_argument('--ld', default=LD)
    ap.add_argument('--as', dest='as_', default=AS)
    ap.add_argument('--realbin', action='store_true',
                    help='also link the triggers and run them under mutosemu.py, '
                    'and run ld\'s and as\'s triggers through the emulated original '
                    'ld and as')
    ap.add_argument('--fuzz', type=int, default=1000, metavar='N',
                    help='programs per fuzz run (0: none)')
    ap.add_argument('-v', '--verbose', action='store_true')
    args = ap.parse_args()

    problems, lines = triggers(args.cc, args.realbin)
    p, ln = compile_triggers(os.path.abspath(args.cc))
    problems += p
    lines += ln
    p, ln = ld_triggers(os.path.abspath(args.ld), args.realbin)
    problems += p
    lines += ln
    p, ln = as_triggers(os.path.abspath(args.as_), args.realbin)
    problems += p
    lines += ln
    p, ln, tree = as_tree(os.path.abspath(args.as_))
    problems += p
    lines += ln
    rules = active_corrections('c1')
    cc_cases = compile_triggers_cases()
    for rule in rules:
        if not any(c[0] == rule for c in CASES) and \
                not any(c[0] == rule and c[5] != c[6] for c in cc_cases):
            problems.append('%s is active in docs/RULES.md but has no trigger here' % rule)
    for c in CASES:
        if c[0] not in rules:
            problems.append('%s has a trigger here but is no active correction of c1 in '
                            'docs/RULES.md' % c[0])
    cc_rules = active_corrections('cc') + active_corrections('c0') + \
        [r for r in rules if any(c[0] == r for c in cc_cases)]
    for rule in cc_rules:
        if not any(c[0] == rule and c[5] != c[6] for c in cc_cases):
            problems.append('%s is active in docs/RULES.md but has no trigger here that '
                            'changes how a compilation ends' % rule)
    for rule in sorted({c[0] for c in cc_cases}):
        if rule not in cc_rules:
            problems.append('%s has a compilation\'s trigger here but is no active '
                            'correction in docs/RULES.md' % rule)
    ld_rules = active_corrections('ld')
    ld_cases = ld_triggers_cases()
    for rule in ld_rules:
        if not any(c[0] == rule and c[5] != c[6] for c in ld_cases):
            problems.append('%s is active in docs/RULES.md but has no trigger here that '
                            'it changes' % rule)
    for rule in sorted({c[0] for c in ld_cases}):
        if rule not in ld_rules:
            problems.append('%s has a trigger here but is no active correction of ld in '
                            'docs/RULES.md' % rule)
    as_rules = [r for r in active_corrections('as') if not r.startswith('L-')]
    as_cases = as_triggers_cases()
    for rule in as_rules:
        if not any(c[0] == rule and c[3] != c[4] for c in as_cases):
            problems.append('%s is active in docs/RULES.md but has no trigger here that '
                            'it changes' % rule)
    for rule in sorted({c[0] for c in as_cases}):
        if rule not in as_rules:
            problems.append('%s has a trigger here but is no active correction of as in '
                            'docs/RULES.md' % rule)
    if args.fuzz:
        p, ln = fuzz(args.fuzz)
        problems += p
        lines += ln
    if args.verbose or problems:
        for ln in lines:
            print('  ' + ln)
    for p in problems:
        print('check_corrected: ' + p)
    if problems:
        return 1
    print('check_corrected: the default the %s mode; %d trigger(s) of %d correction(s) of c1 '
          '(%s): the original\'s values in the original mode, C\'s with -F%s; %d trigger(s) of '
          '%d of cc, c0 and c1 (%s): how the original\'s compilation ends in the original '
          'mode, the corrected one with -F; %d trigger(s) of '
          '%d of ld (%s): the original\'s end in the original mode, a link\'s with -F%s; %d '
          'trigger(s) of %d of as (%s): the original\'s object and messages in the original '
          'mode, the corrected ones with -F%s; fuzz_c.py --mode corrected: %s'
          % (modes.DEFAULT, len(CASES), len({c[0] for c in CASES}),
             ', '.join(sorted({c[0] for c in CASES})),
             ', linked and emulated with and without c2' if args.realbin else '',
             len(cc_cases), len(cc_rules), ', '.join(cc_rules),
             len(ld_cases), len(ld_rules), ', '.join(ld_rules),
             ', the emulated original\'s the same' if args.realbin else '',
             len(as_cases), len(as_rules), ', '.join(as_rules) or 'none',
             (', the emulated original\'s the same' if args.realbin else '') +
             '; the tree\'s assembler sources the same with -F but for L-05\'s constants, '
             'the probe of AS-03, the object after an error (AS-17) and the intermediate '
             'file (AS-19)',
             '%d + %d + %d programs (arrays, longs, longs and register variables), every '
             'failure a bug not corrected yet' % (args.fuzz, args.fuzz, args.fuzz)
             if args.fuzz else 'not run'))
    return 0


if __name__ == '__main__':
    sys.exit(main())
