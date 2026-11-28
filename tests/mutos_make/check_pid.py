#!/usr/bin/env python3
"""check_pid.py - mutos_make where the host's process numbers are above
32767 (part of "make test", no emulator).

mutos_make waits for the process a command runs in by its number. MUTOS's
process numbers fit the original's 16-bit int; the host's need not: Linux
gives numbers up to /proc/sys/kernel/pid_max - 4194304 on a 64-bit system
with systemd (Ubuntu's default), 32768 by the kernel's own default. Until
2026-11-28 the port kept the number in its 16-bit int: above 32767 it never
was the number wait() returned, and make stopped after the first command
with "Make: bad wait code.  Stop." - on the project owner's machine once
"make test" had used up the numbers below 32768, in
tests/rules/check_v30report.py.

The check runs a makefile through mutos_make in a pid namespace of its own
(unshare --user --map-root-user --pid --fork --mount-proc, which needs no
privilege where unprivileged user namespaces are allowed) whose next
process number is set (/proc/sys/kernel/ns_last_pid) to 40000 and to 70000:
cut to 16 bits the first is negative, the second a small positive number.
The makefile has a command for the shell and one for execvp() (doshell()
and doexec()), the built-in .c.o rule and a link through the MUTOS root's
cc (the driver, which waits for its passes, and ld), and two commands that
fail, one through each path:

  * the targets are made, the program is an a.out, and the shell's $$ was
    the number the namespace was set to give, above 32767;
  * a second run does nothing;
  * "false" (execvp()) and "(exit 3)" (the shell) end in "*** Error code 1"
    and "*** Error code 3", "Stop." and exit status 1 - not "bad wait code".

Where no such namespace can be made, the check runs once in the current
one if its process numbers are already above 32767, and else says that it
was skipped and why; where pid_max is 32768 or less, no process number
above 32767 can occur, and the check says so.

Usage: check_pid.py [--make PATH] [ROOT]   (default: $MUTOS_ROOT, else <tree>/mutos_root)
Python 3, standard library only. Exit status 1 on any failure.
"""
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..'))
MAKE = os.path.join(REPO, 'src', 'mutos_make', 'mutos_make')

STARTS = (40000, 70000)		# 16 bits: -25536 and 4464
MAKEFILE = ('all: one two x\n'
            'one:\n\techo $$$$ > one\n'	# the shell (a metacharacter); $$ its number
            'two: one\n\tcp one two\n'	# execvp()
            'x: x.o\n\tcc -o x x.o\n'	# x.o by the built-in .c.o rule
            'bad1:\n\tfalse\n'
            'bad2:\n\t(exit 3)\n')
SOURCE = 'main()\n{\n\treturn 0;\n}\n'
MAGICS = (0o407, 0o410, 0o411)

FAILED = []
CHECKS = 0


def check(ok, what):
    global CHECKS
    CHECKS += 1
    if not ok:
        FAILED.append(what)
        print('FAILED: ' + what)
    return ok


def pid_max():
    try:
        with open('/proc/sys/kernel/pid_max') as f:
            return int(f.read())
    except (OSError, ValueError):
        return 0


def in_namespace(start, argv):
    """argv run in a new user and pid namespace whose next process number
    is start + 1 (the shell that sets it is the namespace's 1)."""
    script = ('echo "$0" > /proc/sys/kernel/ns_last_pid || exit 97\n'
              '"$@"\nst=$?\nexit $st\n')
    return ['unshare', '--user', '--map-root-user', '--pid', '--fork', '--mount-proc',
            'sh', '-c', script, str(start)] + argv


def run(argv, cwd, env):
    try:
        r = subprocess.run(argv, cwd=cwd, env=env, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, timeout=300)
    except (OSError, subprocess.TimeoutExpired) as e:
        return -1, str(e)
    return r.returncode, r.stdout.decode('latin-1')


def namespace_works(env):
    """'' if a pid namespace with a chosen next number can be made here,
    else why not."""
    if shutil.which('unshare') is None:
        return 'no unshare'
    start = STARTS[0]
    st, out = run(in_namespace(start, ['sh', '-c', 'echo $$']), None, env)
    if st == 0 and out.strip() == str(start + 1):
        return ''
    return 'unshare: exit %d %r' % (st, out.strip()[-200:])


def current_pid(env):
    st, out = run(['sh', '-c', 'echo $$'], None, env)
    try:
        return int(out) if st == 0 else 0
    except ValueError:
        return 0


def check_runs(make, wrap, label, lowest, env, tmp):
    d = tempfile.mkdtemp(prefix='run', dir=tmp)
    with open(os.path.join(d, 'makefile'), 'w') as f:
        f.write(MAKEFILE)
    with open(os.path.join(d, 'x.c'), 'w') as f:
        f.write(SOURCE)

    st, out = run(wrap([make]), d, env)
    check(st == 0 and 'bad wait code' not in out, '%s: make: exit %d %r' % (label, st, out[-300:]))
    for t in ('one', 'two', 'x.o', 'x'):
        check(os.path.isfile(os.path.join(d, t)), '%s: make: %s missing' % (label, t))
    try:
        with open(os.path.join(d, 'one')) as f:
            pid = int(f.read())
    except (OSError, ValueError):
        pid = 0
    check(pid >= lowest and pid > 32767,
          '%s: the shell ran as process %d, not above %d' % (label, pid, max(lowest - 1, 32767)))
    try:
        with open(os.path.join(d, 'one'), 'rb') as f1, open(os.path.join(d, 'two'), 'rb') as f2:
            same = f1.read() == f2.read()
        with open(os.path.join(d, 'x'), 'rb') as f:
            head = f.read(2)
    except OSError:
        same, head = False, b''
    check(same, '%s: two is not a copy of one' % label)
    check(len(head) == 2 and int.from_bytes(head, 'little') in MAGICS,
          '%s: x is not an a.out (%r)' % (label, head))

    st, out = run(wrap([make]), d, env)
    check(st == 0 and out == '', '%s: second make: exit %d %r' % (label, st, out[-300:]))

    for target, code in (('bad1', 1), ('bad2', 3)):
        st, out = run(wrap([make, target]), d, env)
        check(st == 1 and '*** Error code %d' % code in out and 'Stop.' in out
              and 'bad wait code' not in out,
              '%s: make %s: exit %d %r' % (label, target, st, out[-300:]))


def main(argv):
    make = MAKE
    if argv[:1] == ['--make']:
        make, argv = os.path.abspath(argv[1]), argv[2:]
    root = argv[0] if argv else os.environ.get('MUTOS_ROOT') or os.path.join(REPO, 'mutos_root')
    root = os.path.abspath(root)
    for p in (make, os.path.join(root, 'bin', 'cc')):
        if not os.path.exists(p):
            print('FAILED: %s missing (run make first)' % p)
            return 1
    env = dict(os.environ, MUTOS_ROOT=root)
    for k in ('MUTOS_MODE', 'MUTOS_RULELOG'):
        env.pop(k, None)

    limit = pid_max()
    starts = [s for s in STARTS if s + 1000 < limit]
    if not starts:
        print('check_pid: pid_max is %d here - no process number above 32767 can occur; '
              'nothing to check' % limit)
        return 0
    why = namespace_works(env)
    with tempfile.TemporaryDirectory(prefix='check_pid') as tmp:
        if not why:
            for s in starts:
                check_runs(make, lambda a, s=s: in_namespace(s, a),
                           'next process %d' % (s + 1), s + 1, env, tmp)
            how = 'in a pid namespace, from process %s on' % ' and '.join(
                str(s + 1) for s in starts)
        else:
            now = current_pid(env)
            if now <= 32767:
                print('check_pid: skipped - no pid namespace (%s), and this one gives '
                      'process numbers below 32768 (%d)' % (why, now))
                return 0
            check_runs(make, lambda a: a, 'this namespace', now, env, tmp)
            how = 'in this namespace, from process %d on (no pid namespace: %s)' % (now, why)
    print('check_pid: %d checks, %d failed (%s)' % (CHECKS, len(FAILED), how))
    return 1 if FAILED else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
