# `tests/mutos_cc/fuzz/` - semantic and differential fuzzing

The golden corpus proves that `mutos_c0`/`mutos_c1` reproduce the real
compiler byte for byte on 62 programs. It cannot show that code outside
those programs *computes the right thing*: a whole construct can be
missing from the corpus (no corpus file has a constant left operand -
`mutos_c0` compiled `7 - x` as `x - 7` from its first commit,
2026-09-14, until 2026-09-24), and wrong code that
assembles looks just like right code. These two scripts check that
directly, on random programs:

- `fuzz_c.py` generates random K&R programs inside the subset `x86sim.py`
  executes (the grammar the old, hand-written `mutos_c0` accepted),
  computes what each one must do under C semantics on a 16-bit `int`,
  runs it through the real pipeline (`mutos_cpp -P`, `mutos_c0`,
  `mutos_c1`, `mutos_as`) and executes the result. By default each
  program also goes through the original `c0` and `c1` under
  `tests/realbin/mutosemu.py` (the oracle, since 2026-10-13, when
  `mutos_c1` became a port of the real `c1`; `mutos_c0` is the port of
  the real `c0` since 2026-10-18): `mutos_c0`'s `.1`/`.2` and
  `mutos_c1`'s `.s`, messages and exit status must be the original's
  byte for byte. `--oracle none` runs the semantic check alone (no
  `unicorn` needed).
- `x86sim.py` is the executor: an interpreter for the subset of 8086
  code `mutos_c1` emits and, since 2026-11-14, of what `mutos_c2` makes of
  it ("cc -O -S": `c2`'s branch names `br`, `j`, `je` .. `jae`, two
  registers in an address, `c2`'s spelling of the frame comments; used by
  `tests/rules/check_v30.py`) - `main()` plus calls of other functions in the
  same file (with the shared `cret` epilogue and the `chkstk` large-frame
  helper built in), `movb`/`cbw`/`cmpb`/`orb` byte operations, variables
  at a fixed address - a local or file-scope `static`'s `.blkb` block and
  a file-scope common block (`.comm _counter,2`), zero-initialized - and
  initialized bytes (a char array's `_text:.byte /74,...`, a string
  literal's `L4:.byte ...`, an element addressed `_text(bx)` or
  `#_text(bx)`) and, since 2026-11-11, initialized words (an int's
  `_i:/8000`, a long's `_l:	.word	/5968,/2f00` - what `doinit()` writes,
  for the triggers of the constants `c1` folds,
  `tests/rules/check_corrected.py`). It reports `main()`'s return value and every local's
  final value (found through `c1`'s own `| _name=-N.` frame comments).
  The flags a branch reads (ZF, SF, OF, CF) are modelled as the 8086
  sets them - by `cmp`/`sub`, `add`, `adc`/`sbb`, `inc`/`dec` (CF kept),
  `neg`, `and`/`or`/`xor`/`test`, `cmpb`/`orb` and the shifts (since
  2026-10-13: the port of the real `c1` branches on the flags of an
  arithmetic result, where `c1_gen.c` always compared first). Anything
  outside its subset - a libc or indirect call, a branch on a flag the
  8086 leaves undefined (OF after a shift by more than 1, anything after
  `imul`, `idiv`, `div` - the unsigned division, since 2026-12-01 for the
  bit-fields of C1-11 - or a call), an `adc`/`sbb` not right after the
  `add`/`sub` whose carry it takes - stops it with an error, never a
  guess.

`x86sim.py` is validated on real hardware-compiled code: every
`tests/mutos_cc` `.s.golden` it can execute (56 of the 62; the others
call libc, or use a jump table or a function's address) returns the
value its C source computes,
including `02_long/01_addsub` (11009) and `03_retval` (-31067) since
`adc`/`sbb` (2026-10-03), `02_long/02_muldiv` (24) since `libc.a`'s
`long` helpers `lmul`/`ldiv`/`lrem`/`almul` are modelled (2026-10-04 - `aldiv`/`alrem`
since 2026-10-08,
with `fdup`, `neg` and a long shifted through the carry - `rcl`/`rcr`),
both `08_float` files (7 and 3 - floating code runs against a model of
`libc.a`'s software floating-point runtime, see `x86sim.py`'s
`FP_RUNTIME`), and
all nine struct, union, bit-field, enum and typedef programs of
`06_struct` (`mutos_c1` has produced them byte-exact since 2026-09-27),
the six `09_abiprobe` frames (through `chkstk` from 128 bytes up),
`10_integ/02_bubsort` (91) and `01_wordcount` (55 - byte compares and an
initialized char array), and `04_funcs/05_staticvar` and all three
`07_scope` files (globals, a file-scope `static`, a shadowing block).
Every round-1 `fltprobe` golden runs too (`ltof`, `.double` data and
`16.+_ga`-style addresses were added for them) and returns its program's
value - `p2_arith` 16, the real compiler's `i *= e` being `i * (int)e` -
and so do 50 of the 57 `fltprobe` goldens of rounds 1 to 13 (round 7's
`p24` 174, `p25` 153, `p26` 238, `p27` 24 since `loop .-4` - a long shifted
by 3 or more - and the carry of `neg` - `sbb di,*0` after a long's
negation - are modelled, 2026-10-04; round 8's `p29` 50, `p30` 9, `p31`
140 - with `jz .+8`, a long shifted by a variable count that may be 0 -
`p32` 284 and `p33` 82, 2026-10-07; round 9's `p34` 248 - with `aldiv` -
`p35` 856 and `p36` 133, 2026-10-08; round 10's `p38` 525 - with a
compound shift's `jz .+16`, which with a count of 0 jumps into the middle
of a local's three-byte store and is refused then - `p39` 1141 and `p40`
143, 2026-10-09; round 11's `p42` 9554, `p43` 1100 and `p44` 120,
2026-10-10; round 12's `p46` 1682, `p47` 563 and `p48` 737 - with a value
`fstd` leaves on the floating-point stack that nothing pops -
2026-10-10; round 13's `p50` 1870, `p51` 434, `p52` 711 - six such values
- and `p53` 5, which pops its stack twice too, but only after another
function left a value there, 2026-10-10): `p19_open3`
is invalid assembly from line 229 on, and `p21_fltexp`, `p28_fltstk`,
`p37_fltstk3`, `p41_fltstk4`, `p45_fltstk5` and `p49_fltstk6` stop with "'fstdp' with an empty floating-point stack" where the real
compiler's own code pops its floating-point stack twice (`half(d = 3.0)` -
the compiler reported it too); with that one store corrected `p21`
returns 60. Since 2026-11-30 (C1-05, step F4) `x86sim.py` holds eight
values on the floating-point stack, as `stacks.o` does, and stops at a
ninth; `p56_fltinf9`'s golden, whose values pile up there, stops so
("onto a full floating-point stack") - linked with `libc.a` and run under
`mutosemu.py`, it ends with SIGFPE.
`fuzz_c.py` itself generates neither chars, calls, structs nor globals
(`--scope` adds file-scope ints); hand-written programs of that kind can
be run through the same pipeline and `x86sim.py` (see `docs/DEVLOG.md`'s
`char`, `07_scope`, `01_wordcount` and `06_struct` sections).

Nothing here is part of the corpus: the scripts write only to a
temporary directory, and `run_goldens.sh`, `gen_mutos.sh` and the
corpus Makefiles only ever look at `*.c` files.

## Usage

```
make fuzz                                    # from the repo root: 500 programs, seed 1
make fuzz FUZZ_ARGS="-n 2000 -s 7"
tests/mutos_cc/fuzz/fuzz_c.py -n 1000 -s 3 --reasons
tests/mutos_cc/fuzz/fuzz_c.py --baseline /tmp/base   # compare with an earlier build
```

| Option | Meaning |
|---|---|
| `-n N`, `-s SEED` | number of programs, random seed (same seed = same programs) |
| `-j JOBS` | parallel jobs (default: CPU count) |
| `--baseline DIR` | also run the `mutos_c0`/`mutos_c1` found in `DIR` (an earlier build) and compare |
| `--no-arrays` | scalars only |
| `--scope` | some of `x`/`y`/`s`/`t` become file-scope variables (plain, `static`, or `extern` before `main()` and defined after it), and some statements become nested blocks declaring a local that shadows one - checked at the globals' fixed addresses |
| `--longs` | `long` variables and expressions too (since 2026-11-08, see "Longs" below) |
| `--regs` | `i` and `j` register variables (DI, SI), which leaves DX and AX for the expressions; with `--longs`, longs tested for zero too (since 2026-12-01, see "Register variables" below) |
| `--reasons` | list every refusal reason (and every "as the real compiler" kind) with its count |
| `--oracle real\|none` | `real` (default): also through the emulated original `c0` and `c1`, whose output must be matched byte for byte (needs `unicorn`); `none`: the semantic check alone |
| `--keep DIR` | where to save problem programs (default: a new directory under `/tmp`) |

The tools are taken from `src/` (build first, `make`), or from
`$MUTOS_CPP`/`$MUTOS_C0`/`$MUTOS_C1`/`$MUTOS_AS` - e.g. sanitizer builds.

## What counts as a problem

Each program ends in one of: **correct**; **refused** - `mutos_c0` or
`mutos_c1` refused where the real `c0` or `c1` traps or reads state the
port does not model (exit status 2) - the compiler working as designed; **WRONG** - it
compiled, but some variable at some point, or the return value, differs
from C semantics; or **BAD** - a crash, a sanitizer report or an
`internal:` diagnostic, output `mutos_as` rejects, output `x86sim.py`
cannot execute, or (with the oracle) any byte of `.1`, `.2` or `.s`, a
message or the exit status different from the original's, or a refusal
whose output before it differs. With the oracle, a program whose code is
wrong, cannot be executed, or comes with `c1`'s own error messages
**exactly as the real compiler's** is counted apart ("as the real
compiler") and is not a failure: the port reproduces the original, bugs
included. About 0.9% of the programs are such (2026-10-14): the real
`c1`'s code tables keep PDP-11 assumptions - `com` and `mov` set the
condition codes there, the 8086's `not` and `mov` set no flags - so `~x
|| y` or `!y >= 0` branches on stale flags, and `e * 0` loses `e`'s side
effects (v7's `acommute()`); see `docs/devlog/originals_and_ports.md`'s "The port of
`c1`".

The check is not only on the final state: the generator puts a marker
statement `m = 101;`, `m = 102;`, ... before every top-level statement,
and `x86sim.py` snapshots all variables at each marker store, so a wrong
value that a later statement overwrites is still caught.

With `--baseline`, every program also runs through the earlier build,
and its outcome there is compared: "now correct (baseline wrong)" is a
fix, "regressed to refused/wrong" a regression. Exit status is 1 on any
WRONG, BAD or regression, 0 otherwise.

**Read a "regression" before believing it.** A baseline result can be
right by luck - most often a wrong value that is only truth-tested
(`if (7 - x)` is non-zero exactly when `x - 7` is) or that happens to
coincide (`0 - a` and `a - 0` when `a` is 0). When `mutos_c0` stopped
reversing constant left operands, 6000 programs showed 4 such
"regressions": three were exactly these masked wrong results, then
refused because `c1_gen.c` had no confirmed shape for `const - expression`,
and one was a constant `?:` condition, which `c0` then emitted as v7's real
`QUEST` tree and `c1_gen.c` refused (see `docs/DEVLOG.md`; both passes are
ports of the originals now and compile all of these).

## What is generated, and why it is shaped this way

`main()` with up to three 2-D `int` arrays (2 or 4 by 2 or 4), sometimes
a 1-D one, and scalars: `i`, `j`, `k` (0 or 1, never reassigned - the only
subscripts, so every access is in bounds); `x`, `y`, `s`, `t` (ordinary);
`u` (written only by a comma item `(u = e1, e2)`); `n` (touched only by
`++`/`--`); `m` (the statement marker). Statements are assignments to a
scalar or an array element and `if`/`else`; expressions use `+ - * / % &
| ^ << >> < <= > >= == != && || ! ~ ?:`, comma lists, `++`/`--`, and
products of two 2-D elements (the evaluation-order case). At most one side
effect (`u` or `n`) per statement, and neither variable is read
otherwise, so no expected value depends on C's unspecified operand order.
Side effects also occur where C may skip them - in a `?:` arm, an
`&&`/`||` right operand, an `if` condition - and must happen exactly when
C evaluates the operand. A program that would divide by zero is dropped;
a division C does not evaluate (in an untaken `?:` arm, a skipped
`&&`/`||` operand) is kept, since the compiled code must not execute it
either - on an 8086 that is a divide-error trap.

With `--scope` (the `07_scope` constructs), each of `x`, `y`, `s`, `t`
is a file-scope variable with probability 1/2 (at least one is): `int
y;`, `static int y;`, or `extern int y;` before `main()` with `int y;`
after it. A statement may then be a block `{ int y; y = 3; ... }` whose
one or two statements see a local that shadows the global; the global
keeps its value across the block. Globals are compared at their fixed
addresses at every statement marker; the block's local is out of scope
there and not compared.

Some choices were made to raise the share of programs `c1_gen.c`, the
generator `mutos_c1` was until 2026-10-13, accepted (a single refused
statement discarded the whole program): no constant in a truth context
(`if (4)`, `x && 3`), no constant divisor or constant multiplier of 0 or
a power of two, no `x = y;`, a right operand that is usually simple, and
frames of at most 80 bytes. The port refuses none of these; the shapes
the generator leaves out are covered by `tests/realbin/c1fuzz.py`'s own
generator, which has no such limits.

## Longs (`--longs`, since 2026-11-08)

Step F0 of `docs/TOOLCHAIN_PLAN.md` (section 7) asked for longs, for the
corrections of `c1`'s long bugs and of `libc.a`'s long helpers. With
`--longs` (`generate(..., longs=True)`) a program also has `long p, q, r;`:
`p` and `q` ordinary, `r` touched only by `++`/`--` (as `n`, so that no value
depends on C's order of evaluation), initialized from constants around the
16-bit borders (65535, 65536, -32769, ...). Long expressions use `+ - * / %
& | ^`, shifts by a constant 1 to 17, long constants, ints where a long is
expected and `r++` and the like; no two constants meet under one operator
and no constant is shifted (a folded long constant shifted is C1-07, which
the port refuses). Int expressions take `(int)(...)` of a long and
comparisons of longs; statements `p = e;`, `p op= e;`, `p <<= i;` (`i` a
subscript, 0 or 1: a count of 0 is C1-06's case) and `x = <long>` (`x =
r++`: C1-03's shape). The expected values follow C's 32-bit
two's-complement semantics; `x86sim.py` reads a long local as two words,
the high one first, as `c1` stores it. To keep the frame small the arrays
take at most 48 bytes. Without `--longs` the generator draws no random
number for them: `c0fuzz.py`, `c1fuzz.py`, `c2fuzz.py` and
`tests/rules/check_accounting.py`, which call `generate()`, get the programs
they got.

The first runs (2026-11-08): against the original `c0` and `c1`, 150
programs - 138 correct, 12 as the real compiler, no difference; two of
those are bugs of the original found here, C1-12 (`(int)100L <= 13`: "C
error: const") and C1-13 (a relation of two long constants: `cmp` of two
immediates) in `docs/MUTOS_ORIGINAL_BUGS.md`.

## Register variables (`--regs`, since 2026-12-01)

For C1-09 - `c1` short of registers, which the generator's programs never
were - `--regs` declares `register int i, j;`: the subscripts, which no
statement writes, in DI and SI, so that DX and AX are all the expressions
have. `x86sim.py` notes a register variable from `c1`'s comment (`| _i=di`)
and gives its value at each statement marker and at the end
(`Result.regvar()`), so that a register variable overwritten is a wrong
state. With `--longs` as well, an operand of `!`, `&&` or `||`, a `?:` or
`if` condition is sometimes a long expression tested for zero (`l ? a :
b`, `l && x` - not a constant), and a long expression's int operand
sometimes a compound one (`(long)(x ? y : s)`): the shapes in which `c1`
hands a long the register AX alone. Without `--regs` the generator draws
no random number for either. The first runs (2026-12-01): seeds 11 and 12,
2,000 programs each - 15 of seed 11's refused at `regname[-1]` in the
original mode, all correct in the corrected mode; they found C1-20 (`0 <=
(i > t)`) as well.

## The corrected mode: `--mode` (since 2026-11-08)

The corrections of step F1 (`docs/RULES.md`) cannot be checked against the
original `c0` and `c1` - they are meant to differ - so `fuzz_c.py --mode
corrected` runs `c0`, `c1` and `mutos_as` with `MUTOS_MODE=corrected` and
the semantic check alone (`--oracle none` is implied; `--oracle real` with
`--mode` is an error). Each build gets a rule log of its own
(`MUTOS_RULELOG`). A program that computes wrongly, or whose code does not
assemble or cannot be executed, is put down to a bug of the original when
it is one: when its rule log has a `met` line - the original's path taken
at a rule's hook, in the corrected mode a bug not corrected yet (C1-13's
comparison of two immediates was recognized in the code until it had a
hook, step F4, 2026-12-02; `x86sim.py` refuses such a `cmp` since). Those are
tallied by bug (the summary's "a bug of the original", then a line with
each bug and its count) and are not WRONG or BAD; anything else is. `--mode original` does the same in the
original mode, where every hooked bug shows. A hook that is met harmlessly
in a program that fails for another reason would hide that reason; once a
tool's hooks are all active, the corrected mode has none of its own left
to hide behind. The `met` lines of the V30 rules (since step V1: logged
where `-1` would apply them) are no bugs and excuse nothing (since
2026-11-30, step F4: a C1-15 failure had been put down to `V30-SHIFT`).
`tests/rules/check_corrected.py` (in `make test`) runs `--mode corrected`
on seed 1, once without `--longs`, once with it and once with `--longs
--regs`.

## The 80186/V30 forms and the V30 clocks of `x86sim.py` (since 2026-11-08)

For the rules of `-1` (`docs/RULES.md`) `x86sim.py` runs the three
80186/V30 forms - `push` of a constant, a shift by a constant count, `imul`
by a constant with two or three operands - with `run(text, v30=True)`
only, with the flags of the NEC V20/V30 manual (a shift: CY the last bit
out, S and Z of the result, V undefined; `imul`: the low word into its
destination, DX untouched, CY = V = the product past 16 bits, S and Z
undefined). Every run counts its V30 clocks (`Result.clocks`, the lowest and
the highest where the manual gives a range; the uPD70116 at even
addresses; a runtime call counted as the call alone, `Result.runtime_calls`).
`check_x86sim_v30.py` (in `make test`) pins twelve programs' values and
clocks, three undefined flags, and that `mutos_as -1` assembles them.
`x86sim.py --v30 --clocks file.s` from the command line. The clocks are
the manual's; the owner's V30 measured three of them otherwise (step V4b,
2026-11-21: `imul` with an immediate, a shift by n, `mul` of a word -
`docs/CPU_REFERENCE.md`), which `tests/rules/v30bus.py --measured` counts
and `x86sim.py` does not.

## Formerly known `mutos_c1` bugs

The first runs found two `mutos_c1` wrong-code bugs, which the generator
then avoided behind opt-in flags: side effects in an operand C does not
evaluate were executed anyway (`z = x ? y++ : 4;` always incremented
`y`), and a postfix `++`/`--` in an `if`/`while` condition happened only
on the true path. Both were fixed on 2026-09-24 (see `docs/devlog/m4_handwritten.md`'s
"Conditional evaluation" section); the flags are gone and the default
run generates both constructs.

## Typical use while changing the compiler

```
mkdir -p /tmp/base && cp src/mutos_cc/mutos_c0 src/mutos_cc/mutos_c1 /tmp/base/
# ... change the compiler, make ...
tests/mutos_cc/fuzz/fuzz_c.py -n 3000 -s 1 --baseline /tmp/base
```

Every difference is then classified by the semantic check - no
knowledge of the change is needed. `make test` stays the byte-exactness
check against real hardware; this is the complement for everything the
corpus does not contain.
