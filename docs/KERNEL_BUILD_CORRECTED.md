# Building the MUTOS 1700 kernel in the corrected mode

Since step F5 of `docs/TOOLCHAIN_PLAN.md` (2026-12-03) the corrected mode is
the default of `cc`, `as` and `ld`: without `-H` or `MUTOS_MODE=original` they
correct the bugs of the originals that `docs/RULES.md` lists. This guide
builds the MUTOS 1700 kernel that way - with its original, unchanged
`conf/Makefile`, as [`KERNEL_BUILD.md`](KERNEL_BUILD.md) does - accounts for
every difference from the original kernel, and boots it on the A7100 from a
test medium: the last part of step F5 - done on 2026-12-05, the kernel boots
and works ("The result on the A7100", at the end).

The kernel is 8086 code: it runs on the A7100's original 8086 and on the
owner's NEC V30. The same kernel with `-1`, for the V30, is step 9
(optional).

## What changes, and what does not

- **`c1`'s corrections**, where the kernel's code meets one. Of the
  repository's kernel sources (the nine of `tests/mutos_cc/11_kernel/`, the
  four of `tests/mutos_cpp/c/`) only the AMX driver does: its two
  `(int)temp++` of a long meet C1-03, so `amx.o` differs (its text 8 bytes
  longer). The 7100 configuration (`DRIVER = V30IDE V24 IFSS`) compiles
  `amx.c` but does not link `amx.o`. `c1` also folds long and floating
  constants as the corrected `libc.a` computes (L-01, L-03, L-04, L-05,
  L-11), where the original folded them with the original's bugs; none of
  the repository's kernel sources meets one. What the other sources of the
  owner's tree meet, the rule log of step 4 says.
- **`as`'s corrections**: none. Every assembler source of the repository -
  the 61 of the kernel among them (`tests/mutos_as/kernel_opt/`, the
  original compiler's output, and `mch.s`) - assembles to the same object in
  both modes (`tests/rules/check_corrected.py`).
- **`ld`'s corrections** (LD-06, LD-08, LD-09) change how a link ends after
  an error or with a text of 64K; the kernel's link has neither. `-lc` is
  not used: the makefile names `arith.a` by its path, so `ld`'s rule LIBC-F
  does not replace it.
- **`arith.a`**: the corrected copy (step F3b, `src/libc_fixed/arith.a`) is
  put in place by hand (step 3). Its `aldiv.o`, `ldiv.o`, `alrem.o` and
  `lrem.o` are the corrected `libc.a`'s, byte for byte; they ran on the
  owner's V30 in the trigger programs of 2026-11-14. The kernel links
  `aldiv.o`, `ldiv.o` and `lrem.o` (38 bytes longer together), and `ld -i`
  rounds the text up to a multiple of 64: 50,560 bytes instead of 50,496.
  The kernel's code divides only by numbers the original routines get
  right (`KERNEL_BUILD_V30.md`, step 8, with its one caveat, a K5170 word
  of 32768), so it computes what it computed before; the boot shows that
  the corrected routines work in the kernel.

So, from what the repository knows, the kernel differs from the original
by `arith.a` alone. The owner's tree has 45 C sources more; the rule log
lists every correction they meet, and `kcmp.py -l` checks that each object
that differs is explained by one.

## What it needs

- Everything [`KERNEL_BUILD.md`](KERNEL_BUILD.md) needs: the host, the
  repository under `~/mutos1700_c_cross_compiler`, the kernel tree under
  `~/sys`.
- **The reference build** in `~/sys_cross`: the original kernel, built in
  the original mode (`KERNEL_BUILD.md`, steps 1 to 6; `kcmp.py`: `same:
  61`). A build made there before step F5 is that build. A new one needs
  `MUTOS_MODE=original` since F5 (`KERNEL_BUILD.md`, step 5).
- **A test medium**, as for the V30 kernel: a copy of the boot medium MUTOS
  runs from, on which the new kernel replaces `/mutos`. The medium with the
  original kernel stays as it is.

## Step 1: the toolchain, up to date

```sh
cd ~/mutos1700_c_cross_compiler
make all
make test                # exit status 0
unset MUTOS_MODE MUTOS_RULELOG
M=~/mutos1700_c_cross_compiler/mutos_root/bin
```

`make test` builds five of the kernel's sources and `mch` through its
makefile in each mode and checks `kcmp.py -l` on them
(`tests/rules/check_kernel_mode.py`). `unset` leaves the default - the
corrected mode - and no rule log; `$M` holds for this terminal only.

## Step 2: a working copy

As in `KERNEL_BUILD.md`, step 3, beside the reference build:

```sh
cp -a ~/sys ~/sys_fix
cd ~/sys_fix
find . -name '*.o' -delete
rm -f conf/mutos
```

## Step 3: the corrected `arith.a`

```sh
cp ~/mutos1700_c_cross_compiler/src/libc_fixed/arith.a ~/sys_fix/conf/arith.a
cmp ~/sys_fix/conf/arith.a ~/mutos1700_c_cross_compiler/src/libc_fixed/arith.a && echo "the corrected copy"
```

`make` builds the copy from the owner's archive (`tests/mutos1700_arith/`):
the same members in the same order with the same dates. For another tree's
archive: `python3 ~/mutos1700_c_cross_compiler/src/libc_fixed/fix_archive.py
-o arith.a ~/sys/conf/arith.a` (it refuses if those members are not the
routines it corrects) - and then `kcmp.py -l` (step 6) reports `arith.a`
as not the corrected copy; that is expected for such an archive.

## Step 4: build with the rule log

```sh
cd ~/sys_fix/conf
rm -f /tmp/rules.log
MUTOS_RULELOG=/tmp/rules.log $M/make 2>&1 | tee ../build.log; echo "Exit: ${PIPESTATUS[0]}"
```

- No `MUTOS_MODE`, no switch: the default, the corrected mode. It reaches
  every `cc` of the makefile, also those of `c.c`, `symtab.c` and `mch`,
  which do not use `$(CFLAGS)`, and its `ld`.
- `MUTOS_RULELOG` makes `c1`, `c2`, `as` and `ld` append a line for each
  rule hook they pass (`docs/RULES.md`, "The rule log"); `cc` adds the
  source to it (`src=`).
- It ends with the `size` line and `Exit: 0`. When no linked object
  differs: `50560+8288+44600 = 103448b = 0312030b` - the text 64 bytes
  more than the original's 50,496 (`arith.a`), data and bss the same. A
  text longer still means that a linked object met a correction: step 6
  names it.

## Step 5: what the corrections met

```sh
grep -c '^+ cc' ../build.log                       # 62
python3 ~/mutos1700_c_cross_compiler/scripts/rulelog_summary.py /tmp/rules.log
```

The summary lists each rule by kind: `applied` - the rule changed the
output -, `met` - a hook passed on the original's path (in the corrected
mode the diagnostics of rules that are not corrections, such as the V30
rules without `-1`). Expected among the `applied` lines:

```
C1-03    c1  applied     2 time(s), 1 source(s)
    ../io/amx.c:...
```

with the line numbers of the two `(int)temp++` in the owner's `amx.c`.
Every other `applied` line is a correction that another source of the tree
meets: those are what this kernel tries on the hardware beyond `arith.a`.

## Step 6: every difference accounted for

```sh
python3 ~/mutos1700_c_cross_compiler/scripts/kcmp.py -t ~/sys_fix/conf ~/sys_cross/conf -l /tmp/rules.log
echo "Exit: $?"
```

`kcmp.py -t` compares each of the 61 objects and the kernel `mutos` with
the reference build; with `-l` an object that differs is accounted for when
the rule log has an `applied` entry of a correction of `c1` or `c2` for its
source, and the kernel when every object that differs is accounted for and
something differs - an object, or `conf/arith.a`, which must then be the
corrected copy. The entries of the V30 rules account for nothing: the
reference is built with the same flags, so with `-1` (step 9) it has them
too. Expected, from the repository's sources:

```
../io/amx.o              amx            header: text 7652 ...; accounted for: C1-03 2
...
mutos                    mutos          header: text 50560 ...; accounted for: 1 object(s), arith.a, the corrected copy

accounted for: 2, same: 60
Exit: 0
```

(`header:` gives the sizes of the build and of the reference.) More
`accounted for` lines are the corrections of step 5. A line counted as
`DIFFERENT` - an object that differs without an applied rule for its
source, or `arith.a` that is not the corrected copy - is not expected: the
kernel does not go on the machine; bring back the line, `build.log` and
`/tmp/rules.log`. An object that differs by a rule of `as` alone would be
such a line too (`as` names no source in the log); none is expected (see
"What changes").

## Step 7: onto the test medium

As for the V30 kernel (`KERNEL_BUILD_V30.md`, step 6):

1. Make the test medium: a copy of the boot medium MUTOS runs from.
2. Copy `~/sys_fix/conf/mutos` onto it as `/mutos`, the way the kits came
   onto the machine (on Linux onto the v7-formatted CF card); keep the test
   medium's original kernel there as `/mutos.orig`.
3. Read `/mutos` back from the medium on Linux and compare it: `cmp` with
   `~/sys_fix/conf/mutos` must print nothing.

## Step 8: boot and try it

Boot the A7100 from the test medium. Then:

1. **The start**: the kernel's messages as with the original kernel - the
   memory message at the start is printed through the long helpers
   (`main`, `printn`) -, the login, `ls -l /`, `date`. A `panic:` line or a
   hang is the result to bring back, with the last message seen.
2. **What uses the long helpers**: every number the kernel prints, the IDE
   interface (`v30ide`: read and write files on the CF card), reading
   `/dev/mem` and `/dev/kmem` (`ps`), the console and the V24 line.
3. **Processes and files**: compile a few programs with the machine's own
   `cc`; run the kit of step V4 again (`sh v30check.sh >log 2>&1` in its
   directory) - on the V30 every value as before; it forks, executes, reads
   and writes for some minutes.
4. **Back**: `sync`, shut down as usual, boot the original medium and check
   the test medium's file system with the usual check.

Nothing on the original medium changes; to go back, boot it.

## Step 9 (optional): the corrected kernel with `-1`, for the V30

The kernel the owner's A7100 runs with `-1` (`KERNEL_BUILD_V30.md`) was built
in the original mode. Since step F5 `-1` builds in the corrected mode too,
unless `MUTOS_MODE=original` says otherwise. **Such a kernel runs on the NEC
V30 or an 80186 only.** Only once the kernel of step 8 boots and works:

```sh
cp -a ~/sys ~/sys_fixv30
cd ~/sys_fixv30
find . -name '*.o' -delete
rm -f conf/mutos
cp ~/mutos1700_c_cross_compiler/src/libc_fixed/arith.a conf/arith.a
cd conf
rm -f /tmp/rules_v30.log
MUTOS_RULELOG=/tmp/rules_v30.log $M/make CFLAGS="-c -O -K1024 -1" 2>&1 | tee ../build.log; echo "Exit: ${PIPESTATUS[0]}"
python3 ~/mutos1700_c_cross_compiler/scripts/v30report.py ../build.log --forms
python3 ~/mutos1700_c_cross_compiler/scripts/kcmp.py -t ~/sys_fixv30/conf ~/sys_v30/conf -l /tmp/rules_v30.log
echo "Exit: $?"
```

- `v30report.py --forms` compiles each source again in the mode of the
  build (it runs with the environment of the build: no `MUTOS_MODE`, the
  corrected mode) and must end as in `KERNEL_BUILD_V30.md`, step 5: each
  80186/V30 instruction a probed form, as many as the build's report.
- The build ends with the `size` line and `Exit: 0`. When no linked
  object differs: `49216+8288+44600 = 102104b = 0307330b` - the text of
  the V30 kernel of `KERNEL_BUILD_V30.md` (49,152 bytes) plus the 64 of
  `arith.a`, as in step 4.
- `kcmp.py -t ... -l` compares with the V30 build of
  `KERNEL_BUILD_V30.md` (`~/sys_v30`, the original mode, the tree's
  `arith.a`): the same V30 rules on both sides, which `kcmp.py` therefore
  counts for nothing, so what differs must be the corrections. Expected,
  from the repository's sources:

  ```
  ../io/amx.o              amx            header: text 7264 ...; accounted for: C1-03 2
  ...
  mutos                    mutos          header: text 49216 ...; accounted for: 1 object(s), arith.a, the corrected copy

  accounted for: 2, same: 60
  Exit: 0
  ```

  (Until 2026-12-05 `kcmp.py` also listed the V30 rules' entries for
  `amx.c` - `V30-IMUL 304, V30-PUSH 99, V30-SHIFT 2` - and would have taken
  them as accounting for an object that differed by something else.)

Then steps 7 and 8 with `~/sys_fixv30/conf/mutos`.

## What to bring back

- the `size` line of step 4 and the `applied` lines of step 5;
- the summary line of `kcmp.py -t ... -l` and its exit status (step 6),
  and any `DIFFERENT` line;
- whether the kernel boots, what was tried in step 8 and how it went (the
  log of `v30check.sh`), any message of the kernel;
- with step 9: the line of `v30report.py --forms`, the summary line of its
  `kcmp.py`, and whether that kernel boots and works.

## How this was verified

- `tests/rules/check_kernel_mode.py` (in `make test`, since step F5): in a
  scratch kernel tree with the makefile and five real kernel sources
  (`main.c`, `sys.c`, `tty.c`, `v30ide.c`, the AMX driver `amx.c`) and
  `mch`, `mutos_make` with `MUTOS_MODE=original`, `=corrected` and unset -
  the build without it the default's byte for byte; `kcmp.py -t -l`: `amx.o`
  accounted for by C1-03, the others the same, exit status 0; with the
  original build's log not accounted for; the kernel's row with
  `conf/arith.a` the corrected copy accounted for, with another archive
  not. Since 2026-12-05 also with `CFLAGS="-c -O -K1024 -1"` in both
  modes, as in step 9: `amx.o` accounted for by `C1-03 2` alone, the
  others the same; the `-1` build against the 8086 build, whose objects
  differ by the V30 rules alone, not accounted for.
- `tests/rules/check_accounting.py` (in `make test`): the repository's 13
  kernel sources with `-F`, every byte that differs in an applied rule's
  range - C1-03 in `amx.c`, nothing else, with and without `-1`.
- `tests/rules/check_corrected.py` (in `make test`): every assembler source
  of the tree, the 61 of `tests/mutos_as/kernel_opt/` among them, the same
  object with `-H` and `-F`.
- The kernel linked with the corrected `arith.a`: `KERNEL_BUILD_V30.md`,
  "How this was verified" (step 8, 2026-11-21) - from the 61 objects of
  `kernel_opt/` and the owner's archive `50496+8288+44600`, with the copy
  `50560+8288+44600`.
- **On the owner's tree and A7100** (2026-12-05): steps 1 to 9, below.

## The result on the A7100 (2026-12-05)

What the host and the machine printed, and the owner's report, are
`tests/rules/hwlog_2026-12-05.txt`; the evidence in full is `STATUS.md`,
"Step F5".

- **The build** (steps 4 and 6): `50560+8288+44600 = 103448b = 0312030b`;
  `kcmp.py -t -l` against the reference build: `amx.o` accounted for by
  `C1-03 2`, the kernel by it and `arith.a, the corrected copy`,
  `accounted for: 2, same: 60`, `Exit: 0` - as expected above, line for
  line. In the owner's tree, too, the corrections changed the code of
  `amx.c` alone.
- **The boot** (step 8): the kernel boots; `dmesg`, `ls -l /`, a program
  compiled with the machine's `cc`, the kit of step V4 (`v30check.sh`:
  every value as expected); the file system check clean afterwards.
- **Step 9**, with `-1`: `v30report.py --forms` as on 2026-11-28 (58 of 58
  sources, 1,310 80186/V30 instructions, each a probed form); `kcmp.py -t
  -l` against the V30 build: `amx.o` (`C1-03 2`, and the V30 rules'
  entries the `kcmp.py` of then still listed) and the kernel (text 49,216
  against 49,152) accounted for, `same: 60`, `Exit: 0`; the `size` line
  `49216+8288+44600 = 102104b = 0307330b` (the first report had sent the
  reference's), and `kcmp.py` run again after its change of 2026-12-05:
  `amx.o` accounted for by `C1-03 2` alone - as expected above, line for
  line. The kernel boots with no issue.
