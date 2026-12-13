# Milestone 7 — the corrected mode and `-1`: the rules

The plan of 2026-11-08 (`docs/TOOLCHAIN_PLAN.md`, section 7) corrects the
bugs of the originals in a corrected mode and adds 80186/V30 code behind
`-1`, every change a rule of its own (`docs/RULES.md`). This part records
how the work was done and what it found; `STATUS.md` ("The corrected mode
and `-1`") has the current state.

## Step F0: the shared infrastructure (2026-11-08)

### The names

The plan left the names of the mode's switch and variable to a proposal
with F0. The letters had to be free in `cc`, `ld` and `as` - `cc` reads only
the letter after the `-` and hands an unknown one to `ld`; `ld` reads its
options letter by letter, `-xF` being `x` and `F` -, so a single letter
each way: `-F` ("fixed") for the corrected mode, `-H` ("historic") for the
original's behaviour, and `MUTOS_MODE=corrected|original`. The project
owner chose these from three pairs (the others: `-R`/`-V`, `-M`/`-N`) and
the variable from two (the other: `MUTOS_FIX=1|0`).

### How the mode reaches the passes

`c0` takes any fourth argument for `-p`'s profiling, so the mode cannot be
an argument of it without changing what the original's command line
means. The environment carries it instead: every tool reads `MUTOS_MODE`,
and `cc` sets it from its own `-F` or `-H` before the passes run. `-1`, which
only `c1`, `c2` and `as` need, goes as an argument: to `c1` after its
others (its options are the characters of its arguments after the third,
and the original ignores `-` and `1` - not as a character option `1`,
since `-K1024` gives `c1` the argument `s1024`, whose `1` would count), to
`c2` first (the original would take `-1` for `-`, its statistics; the
port takes it off before the original's `main()` runs), to `as` after
`-gC`. `cc`'s new options and what they do live outside its image
(`cclib.c`): the image is the original's 64K segment, and a command line
without them must do exactly what the original does - `cccmp.py` and
`ccfuzz.py` compare that. `ccfuzz.py` drew `1`, `F` and `H` among the
letters the original hands to `ld`; they are out of its list now.

### A rule's shape, and why

The owner's first concern was wrong code, or existing code broken little
by little by special cases. So a rule is one file, one function, one
hook line in the ported code, one row in the register, and
`scripts/check_rules.py` checks the four together. The Makefiles compile
every file of a rules directory (`$(wildcard ...)`), so deleting a rule's
file and its hook takes it out. The hooks of F0 are written so that the
correction of F1 can go into the rule's file: `rule_c1_02()` returns the
tree `acommute()` returns, `rule_ld_06()` the error level, `rule_ld_08()`
the text size.

Header names: `c0.h` and `ld.h` define macros for the globals of their
images (`line`, `errlev`, `tsize`), which reached a parameter named so in
a header included after them; `src/h/mutos_mode.h` names its locals
`mm_...`, and the rule prototypes avoid the names.

### The rule log and the accounting

The accounting (`docs/TOOLCHAIN_PLAN.md`, 7.2) asks that every byte that
differs belongs to a logged rule. For `c1`, whose output is a stream, the
range is the bytes written for the intermediate-code operation (one
statement) in which the hook was passed: `c1_rule()` notes the entry,
`c1_rule_mark()` - at the top of `getree()`'s loop and at its EOFC -
writes it with `out=<start>-<end>`, `ftell(stdout)` before and after. A
rule whose decision needs the code itself (C1-06 must count the bytes of
two stores) gets the operation's text back from the output file then:
`stdout` is flushed - its contents do not change - and the file read by
the name `c1` was given. That only happens with the log on.

`c1` knows line numbers but not the file; with the log on, `cc` puts
`cpp`'s input into `MUTOS_RULELOG_SRC` before the passes, and the entries
carry `src=`. Without the log, the passes' environment is as it was.

`tests/rules/check_accounting.py` attributes a difference stage by stage:
`c1`'s `.s` (`cc -S`) by the ranges; `c2`'s (`cc -O -S`), the object and the
linked program only where the stage before differed (a consequence, already
accounted) or where the stage's own tool logged an applied rule. It was
checked by a stand-in `cc` that appends a line under `-F`: six failures, as
there are six such runs. With no active rule the five configurations give
the same output for every source, which is V0.

### What the hooks found

- **C1-03 in the kernel.** `09_amx.c` (`11_kernel/`) copies to and from a
  board's memory with `setbyte(ds,(int)temp++,*src_off++)` and `x =
  getbyte(ds,(int)temp++)`, `temp` a local long: the increment is `inc
  *-16.(bp)`, its low word only. The real kernel has this code; a correction
  in F1 changes `amx.o` in the corrected mode.
- **C1-03's mechanism.** The entry said `unoptim()` distributed the
  conversion into the `++`. Reading `delay()` for the hook showed otherwise:
  `sdelay()` puts the operand back into the tree as `ncopy()` gives it, a
  copy only for a register variable; the node is in the tree and in the
  increment at once, and `unoptim()`'s LTOI case turns that very node into
  the low word. The hook checks the effect - an increment of a long whose
  operand is not a long any more - after `delay()` compiled the tree.
- **C1-01's third form.** The list 40c2 of `cctab` (the row `H`: branch on
  the flags of the computation) holds `<<` and `>>` too; by a count in CL
  that may be 0, `sal di,cl` leaves the flags as they were.
- **Counts.** In 3,000 programs of `fuzz_c.py` (`check_accounting.py --fuzz
  3000 --base-only --report`, seed 1, half of them with longs): C1-01 69
  times (all `~`; a `!` reaches the row only in shapes like `!y >= 0`, which
  the generator does not write), C1-02 once, C1-03 59 times, C1-06 237
  times (`p <<= i` with `i` a subscript).

### Longs in `fuzz_c.py`, and two new bugs

The generator gained long nodes beside its int ones, behind a parameter
(`generate(..., longs=True)`, `--longs`) that draws no random number when
it is off - `c0fuzz.py`, `c1fuzz.py`, `c2fuzz.py` and `check_accounting.py`
call `generate()` too, and their seeds must keep giving their programs
(checked on 1,200). Constants sit around the 16-bit borders (65535, 65536,
-32769 ...), where a lost carry shows; `r` is touched only by `++`/`--`, as
`n` is, so that no value depends on C's order of evaluation; no two
constants meet under one operator and no constant is shifted, since a
folded long constant shifted is C1-07, which the port refuses.

Run against the emulated original `c0` and `c1` (150 programs), the port
agreed everywhere; 12 programs were "as the real compiler": ten C1-06,
and two the generator found first -

- `x = ((int)100L <= 13)`: `c0` folds a relation of int constants but not
  an LTOI of a long constant; `c1` makes it a constant and `optim()` hands
  the relation to `const_()`, which has no case for it: "C error: const",
  and the relation becomes its left constant (C1-12);
- `if ((-70000L) < 100L)`: nobody folds it, and the long comparison prints
  `cmp *-2.,*0` and `cmp #-4464.,*100.`, which the original `as` rejects
  (C1-13).

Without the oracle, 1,500 programs (seed 3): every wrong or failing one
meets a hooked bug (the rule log of its compilation says which) or is
C1-13.

### `x86sim.py`: the V30 forms and clocks

The three forms of section 7.4 run only with `v30=True`; without it they
are errors, as `mutos_as` refuses them without `-1`. Their flags are the
NEC manual's (`docs/CPU_REFERENCE.md`; the manual's pages of `SHL
reg,imm8`, `SHR reg,imm8`, `SHRA reg,imm8` and `MUL reg16,reg16,imm8/16`):
for a shift by a constant CY is the last bit out, S and Z come from the
result, V and AC are undefined; for the multiplication CY and V say whether
the product passed 16 bits, S, Z, AC and P are undefined - and it writes
only its destination, so DX keeps its value (V3 must not rely on DX after
it). The clocks are the manual's uPD70116 figures at even addresses: on the
V30 an instruction's time does not depend on how its address is formed, so
one figure per form (register, memory, immediate; word or byte) is the
whole table (`v30_clocks()`); the dynamic ones - branches taken (14) or not
(4), `loop` (13/5), shifts (7 + n, 19 + n to memory), `cwd` (4 or 5) -
are counted where they run. A range "according to data" (`imul`, `idiv`) is
kept as a range. `check_x86sim_v30.py` pins twelve programs whose clocks were
summed by hand from the manual.

## Step F1: the corrections of `c1` (2026-11-08)

The four bugs of `c1` that make wrong code without a message, in the
order of the plan - the smallest change first -, each a patch of its own.

### C1-03: a copy of the name node

F0's hook sat after `delay()` had compiled the tree, where the damage is
done: the name node `sdelay()` put back is in the tree and in the
increment at once, and `unoptim()`'s LTOI case has already made it the
low word. A correction there would have to undo what `unoptim()` did -
`offset -= 2`, `type = LONG` -, which holds only as long as that case is
the only one that touches the node. The hook moved before the
compilation instead: in the corrected mode the increment of a long gets
a copy of its name node (`getblk()`, the whole node), so the tree may do
with its node what it does and the increment keeps the long. A tree that
leaves the node alone compiles exactly as before, and so does the
increment - the copy is the node, field for field.

Whether the copy mattered is known only once the statement is compiled.
The rule log's checks ran with the statement's text so far (C1-06's);
`c1_rule()` now also hands a check the pointer the rule named when its
hook was passed (`c1rules.h`), here the node left in the tree: it is
looked at in `c1_rule_mark()`, before `getree()` reads the next
expression into the same memory. In the original mode the node is the
increment's too, so "met" means what F0's diagnostic hook meant, and the
counts of F0 stayed (`check_accounting.py --report`: C1-03 four times,
`09_amx.c` twice, `p31_long4`, `p34_long5`).

### Checking what a correction computes

`check_accounting.py` proves that a difference belongs to a rule, not
that it is right. `tests/rules/check_corrected.py` adds the semantics:
triggers per correction, run by `x86sim.py` without a switch (the
original's value, pinned) and with `-F` (C's value), and with
`--realbin` linked and run under `mutosemu.py`, through `c2` too -
`x86sim.py` does not read `c2`'s output (`br`), the emulator runs the
program as MUTOS would. The first draft of the kernel-shaped trigger gave
0 in both modes: the second `x = (int)t--` brought the original's and
C's values together again. A trigger has to keep the two apart to the
end.

`fuzz_c.py --mode corrected` is the other half: the original `c0` and
`c1` cannot be the oracle of the corrected mode, so the semantic check
decides alone, and a failure is excused only by a bug of the original
the build met (its rule log) or by C1-13's code. Seed 3, 3,000 programs
with longs, before and after C1-03: 2,731 and 2,742 correct, C1-03 19
times and never; the 8 programs that met C1-03 and still fail meet
C1-06, C1-01 or C1-13 as well.

### C1-06: skip the loop, not the stores

The plan's fix idea was a label after the two stores. A template cannot
print one: its upper-case letters are directives (`L` among them), and
`c1`'s labels are `L<n>`. Computing the right distance - 8 and the
stores' bytes - would mean foreseeing what `pname()` prints for the
destination and what `mutos_as` makes of it, before the row is printed.
But a jump past the loop alone needs neither: the three instructions of
the loop - the shift and the rotate by 1, `loop .-4` - are two bytes each
whatever the operands (the original's `loop .-4` relies on it), and with
a count of 0 the two stores write back the registers the row loaded from
the place they store to. `jz .+8` is the original's own form in the rows
for the value of `l << i` (s1944 ...). In the corrected mode
`rule_c1_06()` returns the row's template with `jz\256+16` (or
`jz\256+16.`) made `jz\256+8`, a copy made once per row and kept, since
`cexpr()` may match an inner row of the same kind while it prints the
outer one. Every such row changes, the file-scope long's whose jump was
right too; no kernel source has one.

The second trigger found two things around the rows through a pointer
(`*p <<= i`: `mov (bx),di` / `mov +2(bx),si`): `x86sim.py` did not read the
operand `+2(bx)` (it does now), and it let `jz .+16` pass over those
stores - it checked only for the three-byte `*n.(bp)` form - though they
are 2 and 3 bytes; it counts the bytes now (`store_bytes()`), as the rule's
check does, which counted `+2(bx)` as four bytes (`mutos_as` gives a plain
number from -128 to 127 a byte). Run over the 132 `.s` goldens, the old and
the new `x86sim.py` give the same results. Seed 3, 3,000 programs with
longs in the corrected mode: 2,959 correct after C1-06 (2,742 before), no
C1-06 left.

### C1-02: a comma before the 0

`acommute()` has the operands of the flattened `*` or `&` list in
`llist[]`, optimized already (`insert()` calls `optim()` on each), and the
folded constant last. In the corrected mode `rule_c1_02()` keeps the
operands with a side effect - by the F0 hook's own test: an assignment,
`++`/`--`, a call, anywhere in the operand - in their order as `SEQNC`
nodes before the 0, the node `c0` writes for a comma and `rcexpr()`,
`cbranch()` and the argument code already take (the first operand for
its effect, the second for the value). The nodes get the degree
`optim()`'s last lines give a binary node, computed here rather than by
calling `optim()` on them, which would optimize the operands a second
time. The comma's type is the 0's, the type the original's result has.

A trigger meant to check a comparison, `((u = 4) * 0) == 0`, stopped the
original with "C error: const": the product folds to 0 in `c1`, not in
`c0`, and the relation of two constants is C1-12's - a second way into
it, confirmed under the emulator with `(x * 0) == 0` (no side effect, so
the corrected mode meets it too). The trigger keeps to shapes the original
compiles; the finding is in C1-12's entry. Seed 3, 3,000 programs with
longs in the corrected mode: 2,960 correct, no C1-02 left; the generator
writes `e * 0` with a side effect rarely, so the triggers carry the weight.

### C1-01: the test the fallback appends

The row 40c2 is `HA`: `H` compiles the tree through `cregtab` - a null
table pointer in the original, which `cexpr()` turns into `regtab`, so that
`rcexpr()`'s fallback from `cctab` with its `or r,r` is not taken - and the
branch reads the flags of the computation's last instruction. Two ways to
correct it were weighed. Returning -1 at `H` for the three ops would send
the tree to `rcexpr()`'s fallback, which appends the test; but the
fallback calls `cexpr()` directly, where `H` goes through `rcexpr()` with
its `reorder()`, so the computation itself could change. A template
`HAorJ\311A,IA\n` keeps the computation and only appends the test: `J`
prints `b` for a char tree (as the fallback's `orb`), `\311` is a tab and
`I`, `IA` the register `H` left the value in (`ax` after a call, `di`
mostly). The hook moved to where C1-06's is - the template of a row once
matched -, so both corrections of a template sit on two lines together,
and `H` is the original's again.

Triggers need flags that `x86sim.py` knows and that make the original
branch wrongly: a comparison before (`if (y == 0)`, `if (k != 0)`) sets
them. Under the emulator the original's code gives 100 without `c2` and
44 with it - `c2`'s code leaves other flags behind -, C 1230.

### Two more bugs, from the file-scope fuzz

With every hook of `c1` active, the corrected mode has no `met` line of
`c1` left to excuse a failure, so the semantic check sees everything
else. `fuzz_c.py --scope --mode corrected`, seed 4: three of 3,000
programs failed with no bug to put them down to (the original mode shows
the same three), and the emulated original `c0` and `c1` write the same
code - bugs of the original, not of the port:

- **C1-14**: `optim()` replaces a relation of a relation with 0 - `< 0` by
  0, `>= 0` by 1 - without a look at the inner relation's side effects,
  as C1-02 does for a product (`((u = 6, a[i][i]) != 7) < 0`,
  `((n-- != a[k][k]) < (6 >> 4))`).
- **C1-15**: `(t >> 3) <= 0` branches with `ble` on the flags of `sar
  di,cl`, whose overflow flag the 8086 leaves undefined for a count other
  than 1; `x86sim.py` stops there. What the hardware's flag is after the
  last step of a multi-bit shift is not measured.

Neither is hooked; both are listed for step F4. A fuzz run that meets
them in the corrected mode reports them as WRONG or BAD - `check_corrected.py`
runs no `--scope` programs, and its two seed-1 runs meet neither.

## Step F2: the corrections of `ld` (2026-11-09)

The two bugs of `ld` the plan names - LD-06 and LD-08 -, each a patch of
its own, and what checking them brought up.

### LD-06: raise, never lower

`error()` ends with `errlev = n`; the rule returns the higher of the two
in the corrected mode. The level steers two things: the exit status and
the `chmod()` that makes the output executable (`delexit()`, through
`delarg`), and whether `error()` writes `ld:` before its message (only at
level 0). The second comes along: in the original a warning after an
error brings the level back to 0, so the next message starts with `ld:`
again; corrected, it does not - as a message after an error never does.
That is the only change in the messages, and the bytes of the output are
the same, so the correction is a matter of how the link ends.

A warning is n 0 and comes only from pass 1 (`load1arg()`, an out-of-date
table of contents); so do the level-1 errors it can clear - an overflow,
"No relocation bits". Errors of pass 2, "Undefined:" (`middle()`'s
`errlev |= 01`) and level 2 (which exits at once) are never cleared.

### LD-08: the original's `add()`

The fix idea was `tsize = add(tsize, 6, "text overflow")`, and that is the
correction - with the original's own `add()`, which is static in `ld.c`:
the hook hands it to the rule (`rule_ld_08(tsize, add)`), so the rule
needs nothing of `ld.c` but the string's address (`S_TEXTOVF`, `ld.h`),
and no second copy of the check exists. `add()` returns the 16-bit sum
whether it reports or not, so the output is the original's byte for byte
- the header says the wrapped size, as after a "text overflow" of pass 1
- and only the end changes: `ld:text overflow` (no file name: `filname`
is 0 after pass 1, as for `middle()`'s own "bss overflow"), exit status 1,
not executable. After an earlier error the message has no `ld:` - the
level is 1 already.

### LD-09: the rounding, with LD-08

LD-08's correction alone would have left `-i` and `-n` links of 65,468 to
65,529 bytes of text wrapping without a message (LD-09, found while
measuring LD-08, below) - the very kind of link the kernel's makefile
makes, though the kernel is far from the size. The rounding is v7's line,
a bug of its own, so it is a rule of its own with the same shape: the
hook is the line of the rounding (`tsize = rule_ld_09(tsize, add)` under
`if (nflag || iflag)`), the rule adds the 077 with `add()` in the
corrected mode and masks as the original does. A text that LD-08 has
reported has wrapped to a small number already and rounds without a
second message.

### How a link is checked

For `c1` the reference of a correction is C's value. For `ld` it is how a
link must end: exit status 0 exactly when every message is a warning, the
output executable exactly then, and an executable as long as its header
says (16 bytes, text, data, their relocation unless `relflg`, symbols).
`check_corrected.py` gets triggers of `ld` with that test, pinned ends for
both modes (the original's measured under the emulator, and compared with
it again under `--realbin` through `ldcmp.py`'s `compare()`), the output's
bytes compared across the four runs and the rule log's `met`/`applied`
lines required exactly where the end changes. Two of LD-06's five
triggers are links next to the bug that must stay as they are - a warning
before the error, a warning alone.

The accounting needed only a change of what it allows: until F2 `ld`'s two
cases had to end the same in every mode; now a corrected run may end
otherwise with an `applied` entry, and never write other bytes.
`ldcmp.py` and `ldfuzz.py` got `--mode corrected`, the port in the
corrected mode against the emulated original: `_judge()`'s verdict stands
but where the difference is only in the exit status, stdout or the files'
modes and the port's rule log has an `applied` entry of `ld`
("corrected"). On the hand-written cases that is LD-06's case and nothing
else; on 300 + 300 fuzz cases (seed 1), one LD-06 among the plain ones;
on seeds 2 to 4, 1,500 cases each, plain and damaged, 5 to 8 LD-06 in
each run (41 of 9,000) and no other difference.

### Three more bugs, from the test of a right link

LD-08's limits, measured before correcting it: 65,528 bytes of text give
65,534 without `-i`, but 0 with it - `-i` and `-n` round the text to 64
bytes after the six bytes of "jmp $", with no check either. From 65,468
bytes (the objects' texts are even) a `-i` link wraps; that is **LD-09**,
v7's own line. LD-08's correction alone would leave it: a non-`-i` link
of 65,528 bytes is right, a `-i` link of the same text says 0.

The test of a right link was first part of `--mode corrected` in the
fuzzers too. On seed 1 it flagged `ld z.a -D 4000`: exit status 0, the
output 6 bytes shorter than its header says. `-D` takes a size in pass 1
(`dsize = num`) and pads to an address in pass 2 (`while (dorigin <
num)`), and without `-i` the data's addresses start after the text - so
the padding is `tsize` bytes short. With a data symbol after `-D` the two
passes disagree about its value and pass 2 says "Multiply defined": the
existing case `-D` of `ldcmp.py` has shown that message since the port,
taken then for the original's way. That is **LD-10**, v7's own code too.
On damaged files (`--mutate 0.5`, seed 3) it flagged an object cut right
after its header: `dseek()` sets a stream's size to 0 when the read gives
nothing at the position, and the loops then read nothing - no "Premature
EOF", which only a stream running out midway gets. That is **LD-11**.

The rest it flagged were objects with an odd text size (the generator
makes them; `mutos_as` never does): `readhdr()` rounds the size up, and
the rest of the file is read one byte out of step - garbage in, an
inconsistent output out, as in the original. Telling those apart from a
new bug would take a model of the file the test does not have, so the
test stays with `check_corrected.py`'s triggers, and the fuzzers check
the accounting. Each new bug has a case in `ldcmp.py cases` (and `-D -i`,
which is right), 96 in all, every one the same as the original.

## Step F3: the runtime measured (2026-11-09)

The fourteen members of `libc.a` that compiled code calls without naming
them, measured against Python's arithmetic - the list the corrected copy
of step F3b is made from. No tool's output changed.

### Why a checker of its own

`x86sim.py` checks the compiler, not the library: it stands in for the
runtime with C's semantics (its `aldiv` computes C's quotient), so a bug
of the runtime cannot show there. `libcatof.py` runs `libc.a`'s own
`atof` and, for `ops`, `dmul`, `ddiv` and `dadd` on positive operands -
the arithmetic the assembler's constants need. What compiled code calls
is more: the long helpers, the conversions, the floating-point stack and
the sixteen operations on it, the comparisons, `chkstk`.

`tests/libc_runtime/rtcheck.py` links those members with `crt0.o` and a
`main` of two HLTs (`mutos_ld -i`), lets `mutosemu.py` run `crt0` up to
`main`, and then calls each entry point as `c1`'s code does: AX holding
an address or an int, SI and DI for `dmath.o`'s core, a long's words on
the stack (high word next to the return address), the slots of the
floating-point stack and `fpsp` written directly. The second HLT is the
return address. A model per known bug predicts the original's exact
output; the run fails on any difference no model predicts. That makes
the report a measurement - every wrong result is counted for the bug that
explains it - and keeps a second bug in the same routine from hiding
behind the first: L-14 came out as `UNEXPLAINED` in the additions while
L-05's model covered every product.

Two things of the emulator needed handling. Unicorn keeps an exception
pending after the interrupt hook stops a divide error, and the next
start is a double fault (interrupt 8) - so a call that ends in a divide
error is followed by a fresh process (the image is kept, `crt0` run
again). And `ld` places the commons (`fpstk` among them) before the BSS
of the objects, so the layout group pads with data, in objects of 16K
(`mutos_ld` refuses one of 32K, LD-07).

### What was expected, and what the measurement says

- L-01: `itof` and `itod` are one routine (`convert.o` text 0000 has both
  names), so `d = i` has the bug `c1`'s folding was known for: a third of
  the ordinary ints. A float is right - `fstsp` drops the four bytes.
- L-04: `ldiv` and `lrem` are `aldiv` and `alrem` on the arguments, so `l
  / m` and `l % m` have it as well. The precise shape replaces the old
  description: the long way gives ±65535 once the quotient reaches 65536 -
  not its low sixteen bits - and fails for -2\*\*31 whatever the dividend
  (`hardldiv`'s compare is signed); the short path's set 0x18000..0x1ffff
  divides by the low word, `99999L / 100000` is 2. The remainder is right
  but for -2\*\*31 and `-2**31 % 32768`. `c1_aldiv()`'s comment said "the low
  sixteen bits"; corrected.
- L-05: every product goes through `dmul`; a product is right when the
  operand `dmul` takes as `[si]` has a low word of 0 - a float. So `f * g`
  on floats is right, `d * f` (`flds f` / `fmuld d`, `[si]` the double)
  is not.
- L-02 and L-03 were code reading; both are measured now. L-02 changes no
  value: every routine takes an exponent byte of 0 for zero.

### What reading the callers found

The interface of a routine is what its caller reads. `c1`'s template for
`=*`, `=/`, `=%` on longs ends `call Id` - the result taken from DX:AX.
`almul` and `aldiv` leave it there; `alrem` does on its short path, but
its long way returns with DX the divisor's high word and AX the
remainder's (**L-08**): `i = (l %= m)` is wrong for every divisor outside
one word, though `l` is right. `lrem` moves its result to DX:AX.

The other new ones came from reading each routine next to its siblings:
`fsubrs` has `mov di,si` where `fdivrs` has `mov si,di` (**L-09**; `c1`
uses no reverse form, so compiled code never meets it); `fcmp` compares
by `dsub` and so inherits its overflow and underflow (**L-10**); `ftol`
takes a shift count of 0 for an overflow, so 2\*\*30..2\*\*31 raise SIGFPE
(**L-11**; `c1_ftol()`'s comment said 2\*\*31); `incfpsp`/`decfpsp`
compare addresses with `jge`/`jl` (**L-12**: the layout group links the
runtime 16 times, `fpstk` from 0x7e00 to 0x9000, and every placement from
0x7fc0 to 0x8008 fails); `chkstk` subtracts without looking at the borrow
(**L-13**). Each was a reading first and a model second; the model had
to match every case before the bug was entered.

### The one only the long runs found

**L-14** appeared in the first runs of 20,000 cases per entry point: an
addition of a power of two and an operand of the other sign exactly 57
binary orders below gave the power of two. `dadd` copies the larger
operand when the exponent bytes differ by more than 56; with a power of
two the result lies in the binade below, whose last place is half as
large, and a difference of 57 still counts there. The edge set has had
such pairs since (a power of two and an operand 55 to 59 binary orders
below), and the model makes the copy for a difference above 56.

### What is right

`lmul` and `almul`, `ddiv` and every division on the stack, the additions
and subtractions but for L-14, the loads and stores, `fneg`, `ftest`, the
stack's ninth push and empty pop (SIGFPE, as designed), and in every
routine the registers it must keep, the stack pointer and the direction
flag. A float store truncates - the double's high four bytes -, which C
allows.

### For F3b

The members with a bug that computes wrongly in ordinary programs, the
copy's by decision 14: `convert.o` (L-01), `aldiv.o`, `ldiv.o`, `alrem.o`,
`lrem.o` (L-04, L-08), `dmath.o` (L-05), `lconvert.o` (L-11). The edge
bugs are the owner's to choose. `rtcheck.py --archive` takes the members
an archive has (the rest from the original), `--fixed` drops the models
of what it corrects - the check of the copy, and of the kernel's
`arith.a`, which was not in the tree yet (the owner added it the same day:
`tests/mutos1700_arith/`).

## Step F3b: the corrected copy of `libc.a` (2026-11-09)

The owner's choice after F3: the five bugs that compute wrongly in
ordinary programs (L-01, L-04, L-05, L-08, L-11) and four edge ones
(L-03, L-10, L-12, L-14); L-02, L-09 and L-13 stay. The copy is the
root's `lib/fixed/libc.a`, `ld -F` takes it for `-lc`, and the kernel's
`arith.a` gets a copy from the same sources.

### The reconstruction

The plan asks for a source per member that `mutos_as` assembles to the
original member byte for byte before anything is corrected - the proof
that the correction is a change of the original's code and nothing else.
`ldexp.s` (step 5) was written by hand. For nine members with 1,300
instructions a draft generator paid off: `src/libc_fixed/objsrc.py`
decodes the text with capstone, writes each instruction as the original
assembler reads it (the operand markers decided by the opcode - `83` and
`80` take `*`, `81` and the accumulator forms `#`; `xchg`'s register
field first; `b` after a mnemonic whose only byte operand is in memory),
the relocated fields as symbol and addend, the data as `.byte` runs, and
places `.globl` and `.comm` lines where the symbol table's order - the
order of first mention - needs them. Seven of the nine came out exact at
once; `stacks.o` needed its data in two parts (`fpsp` before the text,
the two messages after it) and `dmath.o` the local label where a target
has a global one too (`round` for `dround`'s address).

The jump targets the original reached without a symbol were first
written `.+N` - exact, but a correction that adds a byte breaks every such
jump across it. Numeric labels would have been the answer: `mutos_as`
takes `1:` and `1f` (its manual page says so) - and assembles `jns 1f` to
a jump onto itself and writes `1:` into the symbol table. The original
assembler has no numeric labels at all: "syntax error" under the
emulator. So the targets are `L1`, `L2` ... and the sources are
assembled with `-C`, which leaves defined local `L` symbols out of the
symbol table, as `cc -c`'s `as -gC` does: exact again, and safe to edit.
(The numeric labels are `STATUS.md`'s open item 8.)

Of the other members of `libc.a`, `objsrc.py` drafts 72 of 167 exactly;
the rest need equates and the like by hand - not needed now.

### The copy, and LIBC-F

`fix_archive.py` replaces members in place with `mutos_ar r` (the order
kept; the new member gets the old one's date, so that only its size and
contents change) and has `mutos_ranlib` make `__.SYMDEF` anew; the file
gets the table's date, so `ld` finds it up to date. It refuses a member
that is not the original's byte for byte - which makes it the tool for
the kernel's `arith.a` as well: it corrects the long helpers there if
they are `libc.a`'s, and stops otherwise. Its own MUTOS root, in a
temporary directory, gives `mutos_ar` its `tmp/` and `mutos_ranlib` its
`bin/ar`, so that it runs before the build tree's root exists.

The corrected mode reaches the copy through `ld`: the rule LIBC-F, a
hook in `getfile()` before the original opens `/lib/libX.a`. It is a rule
like the corrections - a file, a hook, a row - because the accounting
needs it: a program linked with `-F` differs from the original's when
the copy does, and `check_accounting.py` takes a difference of the link
stage only with an `applied` entry of `ld`. The copy's name is not in
the original's image, so the messages keep `/lib/libX.a`; the rule logs
the real one.

### The corrections, one patch each

Smallest first. Each is a change of `fixed/<name>.s` against `orig/`, every
changed line in a hunk with a `| L-nn` mark (`check_rules.py` now takes
every mark on a line, so that a header line can name two), a row of the
copy's register, and the bug's entry turned to "corrected in the copy".
Each was measured with `rtcheck.py --archive ... --fixed <the corrections
so far>` - a corrected bug's model dropped, so the original's behaviour
would have been `UNEXPLAINED` - and, where `rtcheck.py`'s cases are too few
for the place, by a measurement of its own:

- L-03: the fix idea (the immediate) alone was not enough - the test of
  the first fraction bit after it made `(int)-32768.5` raise SIGFPE even
  with the right constant; truncation toward zero wants -32768 for all of
  -32768.x, so the test went too.
- L-12: two jumps, unsigned. `rtcheck.py`'s layout group places the stack
  from 0x7e00 to 0x9000: every placement right.
- L-05: one displacement. Every product of `dmul` and the stack's
  multiplications correctly rounded.
- L-14: `cmp ah,*/39`. Whether the alignment rounds a difference of 57
  right was the open question: measured for differences 50 to 65, 6,000
  additions and subtractions each, powers of two among the larger
  operands - every result correctly rounded (the original: 1,201 wrong at
  57). With L-14 corrected, `fsubrs`'s model (L-09: `dsub` on the eight
  bytes after the float) had to use the corrected `dsub` too - a rare
  junk operand 57 orders below showed it in a full run.
- L-08: `mov dx,ax` / `mov ax,di` after the stores. `rtcheck.py`'s model
  of L-04's wrong remainders now leaves the stored value in DX:AX when
  L-08 is corrected.
- L-01: `sub ax,ax` before the jump to the store loop; all 65,536 ints
  convert exactly.
- L-11: `jl` to a new path for e > 31, `je` past the shift loop for e =
  31 (a count of 0 would have looped 65,536 times); e = 32 overflows but
  for a mantissa of exactly 0x80000000 with the sign set (-2\*\*31 to
  -2\*\*31-0.99...). 20,072 doubles around the limits: every result C's.
- L-04: not the fix idea (32 steps would need a 64-bit shift register the
  routine has no registers for) but the routines' own structure used
  right: the divisions' short path only for a divisor of 0 to 32767
  (`js hardldiv` instead of the negated sign word), and in the long way,
  once both operands are positive, a divisor below 2\*\*16 goes back to
  the two `div`s; from 2\*\*16 the sixteen steps are right - the quotient
  is below 2\*\*16 - once their compares are unsigned. The remainders the
  same: their short path (-32768..32767) was right; 32768 to 65535 in
  magnitude now take two `div`s in `hardlrem`. Three seeds, up to 20,000
  cases per entry point and set: every result C's.
- L-10: `fcmp` without `dsub`: every zero +0, signs that differ decide,
  then the top words and the words below, unsigned, reversed for negative
  values; AX then set as the difference's top word would be, so that the
  original's tail (`or ah,ah` / `or al,*/7f` / `lahf`) makes the flags and
  AH. 120,032 pairs differing in one bit, both signs, zeros of every form:
  every comparison right.

### The copy on whole programs

`linkcheck.py` links every assemblable golden (the real compiler's
output) with the original archive and with the copy: 73 of 122 get the
same image (no corrected member), the other 49 run to the same exit
status and output - the interface held. The goldens hardly meet the
corrected bugs, so `triggers/` has one program per correction, compiled
by the port's `cc` and `cc -F` in the root: the original's wrong value or
SIGFPE, then C's. Two needed care: L-05's product is wrong only when
`dmul`'s `[si]` - the memory operand of `fmuld`, the right operand of
`*` - has a nonzero low mantissa word (`b * a`, not `a * b`); L-12's
`fpstk` must lie across 0x8000 in both links, which `cc -i` gives (the
data segment its own; with 0407 the copy's longer text moved it).

### `arith.a`

The owner put his `arith.a` into `tests/mutos1700_arith/` the same day:
its six long helpers are `libc.a`'s byte for byte, so `fix_archive.py`
corrects it as it is; `make` builds `src/libc_fixed/arith.a`. Comparing
the copy's headers with the original's showed that `mutos_ar r` takes
owner, group and mode from the file it adds - `fix_archive.py` now puts
the old header's back, and `check_copy.py` checks every header. The
kernel's makefile names `arith.a` by its path, so the corrected kernel
takes the copy by hand (`docs/KERNEL_BUILD.md`, step 7), not by a rule.

### Part 2: `c1` and `as` follow the copy (2026-11-11)

`c1` folds with re-enactments of `libc.a`'s routines, and `c1` and `as`
convert a constant's text with a re-enactment of its `atof()`. With the
copy linked in the corrected mode, a folded constant would still be the
original's - `long q = 99999L / 100000;` 2, while `l / m` gives 0 at run
time. The owner chose, from Claude's proposal: a rule of the tool per
corrected bug, named after the bug of `libc.a` (`c1`: L-01, L-03, L-04,
L-05, L-11; `as`: L-05), `applied` only where the result differs from the
original's; what the copy does not correct (L-06, L-07, the bytes of a
zero) stays. The other corrections of the copy reach no folding: no
`alrem` value (L-08), no `fcmp` (L-10), no floating-point stack (L-12),
and `atof()` adds positive values only (L-14).

The rule names are no longer unique - L-05 is a rule of `c1` and one of
`as` - so `check_rules.py` keys a row, a file and a hook by tool and name;
each tool still has one hook per rule. Where a rule replaces a refusal
(L-03, L-11), the hook takes the place of the `c1trap()` and the rule
traps in the original mode, as LD-08's rule does the original's addition:
taking it out means putting the trap back. L-04's hook sits after
`lconst()`'s switch, where both the quotient and the remainder pass; the
dividend is read again from the left operand, which the switch leaves
alone. L-01's re-enactment of the copy is `dblint()` for 16 bits: the
exact double, bytes 0 to 4 zero - which `fconchk()` then makes a float
constant. L-11 needs the copy's two cases exactly: e = 31 without a
shift, and e = 32 only for a mantissa of 0x80000000 with the sign set.

`fltconst.c` got `flt_encode_with()` and an argument for the runtime: on
the copy's, `dmul` rounds the exact product (`RM_NEAR_EVEN` in place of
`RM_LIBC_MUL`). Nothing else of the conversion changes - and with the
zero rule (a zero is `flexp`'s mantissa for k >= 1) the zeros of k = 50
to 54 change with `flexp` itself, as they must on the copy. The rule of
`as` is the first of `as`: `asrules/` with `asrules.c` (the mode, moved
out of `assemble.c`) and the hook where `.float`/`.double` operands are
converted; it logs in Pass 2 only.

**The rule log.** `c1` reads a floating constant - and converts it - in
the operation that reads the leaf, before the statement is compiled; its
entry, written at the next mark, would have had the leaf's empty range
and the previous statement's line. `c1_rule_mark()` now takes whether a
tree is being built on `getree()`'s stack: while one is, the operations
count as one, so an entry waits for the statement, with its line.

**The accounting.** No source of the accounting met any of the new rules
(the corpus's constants are too simple), so `check_accounting.py` now
compiles the triggers of `check_corrected.py` too. That found three
things in the checker itself: the hunks are lines, and an initializer's
line starts with the label an earlier operation wrote (`_d:`), so a range
must count as whole lines; C1-02's triggers have a hunk across two
statements' adjacent ranges - not covered by either alone, an unaccounted
difference since F1 that no accounted source had shown -, so ranges that
meet are joined; and where the original refuses (L-03, L-11) its output
stops, so the range of the statement it stopped in runs to the end.

**What it computes.** The triggers (`check_corrected.py`) pin values
under `x86sim.py`, which now reads an int's and a long's initializer, and
take the original's refusal as a pinned outcome ("cc: ..."). For L-05
`x86sim.py`'s host doubles hide most differences - 2\*\*100 one unit off
in the 56-bit format is 2\*\*100 in 53 bits -, so the trigger uses an
exact double whose original product is 16 units low (4398046511105e4,
43,980,465,111,050,000 - 984 instead of 1000 above 43,980,465,111,049,000)
and keeps 2\*\*100 for the emulated run. Two checks against the copy
itself: `libcatof.py copy` links `atof()` with the copy's members and
compares it with `fltconst_test -F` on every text of `check` (7,588
compared, none differs), the copy's `dmul` with the exact product, and
the copy's `ecvt()` with the original's (the same - `c1`'s printing needs
no rule); `tests/libc_runtime/foldcheck.py` compiles programs whose
initializers `c1` folds and that compute the same at run time, with `cc`
and with `cc -F`: every folded value is the computed one, the original's
bugs included in the original mode. One kind only in the corrected mode:
an int-to-double constant goes through `c1`'s 18-digit text and the
assembler's `atof()`, and the original's 777.0000119209289... comes back
one unit below `itof(777)`.

**2\*\*127.** `fltmodel.py`'s edge texts showed one more consequence:
`.double 1.70141183460469232e+38`, the text of 2\*\*127, was the largest
double minus a unit with the original's product, and is 0 with the exact
one - the exponent byte 256 wraps (L-06, which the copy keeps). The
largest double's own text is right in both modes.

### The kit for the check on the hardware (2026-11-11)

The plan's last check of F3b is the hardware's: a program linked with the
copy by the original `ld` before the copy replaces anything - the promise
of decision 14 that the copy also works with the original `cc` and `ld`.
`tests/libc_runtime/hwkit.py` makes the kit for it: the nine triggers, the
copy as `fixlibc.a`, a script for the hardware's `sh` that compiles each
trigger with `cc -c` and links it twice with the original `ld` - as `cc`
links (`-lc`), and with `fixlibc.a` alone in its place, so that nothing
can come from `/lib/libc.a` unnoticed -, runs both and compares every file
with the kit's `expect/`. Comparing the files, not only the exit statuses,
makes the run on the hardware check the emulator too: the original `cc`'s
chain and `ld` under `mutosemu.py` made `expect/`, and the hardware's
`cc` and `ld` must make the same bytes.

The script is written for v7's Bourne shell: `:` for its comment lines
(with no character the shell would interpret), `case` instead of `test`,
no functions, `if cmp -s ...; then :; else` for a negation. It was run on
the host under `dash`, with `cc` and `ld` the ports and the programs run
by `mutosemu.py`: every line as predicted, and a changed file in
`expect/` reported.

One question the kit had to settle first: a copy to the hardware gives
`fixlibc.a` a file time after its `__.SYMDEF`'s, and the original `ld`
then warns "out of date" and reads the archive member by member instead
of through the table. Under the emulator it links the same image either
way, for all nine triggers - `libc.a`'s order (`lorder`, `tsort`)
resolves in one pass -, so the script does not run `ranlib`, and the
warning is expected. `mutos_cc -F` in the root - the corrected mode, the
copy taken by LIBC-F - makes exactly the image the hardware's `ld` is to
make with the copy by name.

### The check on the hardware: passed (2026-11-14)

The owner ran the kit on the A7100 - with the NEC V30, the machine's
8086 being no longer available - under MUTOS 1700 (`sh hwcheck.sh >log
2>&1`; the log is `tests/libc_runtime/hwlog_2026-11-14.txt`). Every line
is the predicted one: the nine status pairs, 136 and "Floating exception
- core dumped" for the four programs SIGFPE kills with `/lib/libc.a`
(the number the shell prints before the message is the process id - 45,
101, 115, 129, fourteen processes a trigger), `statuses: as expected`,
and `files: every .o, .H and .F as expected`. The last line is the
strong one: the hardware's `cc -c` and `ld` made the 27 files the
emulated originals made, so the copy links with the original `ld` as
decision 14 promised, and the emulator - an 8086 - is confirmed on these programs,
the V30 computing them alike.
`ld` printed no "out of date" warning - the archive evidently kept its file
time on the way - so the member-by-member reading stays measured under the
emulator only; the image is the same either way there. F3b is closed.

## Step V1: V30-PUSH, the first rule of `-1` (2026-11-14)

`c2`'s `pushopt()` already makes `mov r,x` / `push r` into `push x`; only a
constant `x` is left out, since the 8086 cannot push one. The plan had the
rule as "one condition dropped under `-1`". What it took beyond that:

- **Where the hook stands.** The original tests for the constant before it
  looks whether `r` is read again. A hook at that test would be passed for
  pairs the loop then rejects, so the log could not say `applied` (or
  `met`) truthfully. The port notes the constant (`konst`) and leaves the
  pair after the loop; the loop reads only, so without `-1` nothing
  changes (`c2cmp.py`, `c2fuzz.py` against the emulated original).
- **`*n.` is a byte for `push`, a word for `mov`.** `mutos_as` takes `mov
  ax,*200.` as B8 C8 00 and `push *200.` as 6A C8, which pushes -56. `c1`
  writes `*n.` only from -128 to 127 (no other in the kernel's and the
  corpus's code), but the rule does not rely on it: it pushes `*n.` only
  for a plain number in that range and leaves any other pair.
- **The rule log of `c2`.** `c2` knows no source line, and writes a
  function only when all passes are done. An entry is noted for the node
  and written when `output()` writes it, with the node's bytes (`c2_outpos`
  counts what `putc()` gives the standard output).
- **A rule of `c2` reaches beyond its node.** The first accounting run with
  generated programs of calls failed in 5 of 600: a block of three nodes
  (`push *7.` / `push *0.` / `call _hr`) had been moved behind another call
  and its branch turned around (`jl L30` became `jge L20004`), which `c2`
  does not do for the five nodes without `-1`. A first attempt logged the
  short branches over a changed node; that does not cover moved code. `c2`
  improves a function as a whole, so the honest range is the function:
  one entry `applied` with `chunk=1` per rule and function. The semantic
  check is what shows such code right.
- **No executor for `c2`'s code.** `fuzz_c.py` and `x86sim.py` ran `c1`'s
  output only, and `fuzz_c.py`'s programs call nothing, so they hardly meet
  the rule (76 of 1,500 change). `x86sim.py` learned `c2`'s branch names,
  two registers in an address, `#4.+_ga` and `c2`'s frame comments;
  `check_v30.py` generates programs of calls. Three of 1,500 `fuzz_c.py`
  programs compute otherwise through `c2` than through `c1` alone - all
  three C1-01 (a branch on the flags a `not` leaves), no bug of `c2`.
- **`sub di,di` / `push di`.** `simplify()` makes `mov r,*0.` into `sub
  r,r`, which sets the flags; with `-1` the pair is `push *0.` before
  `simplify()` runs, and no flag changes.

Measured: 1,500 programs of calls and 1,500 of `fuzz_c.py` (seed 2) the
same values with `-1`; in the programs of calls 88,847 pushes, the text
10.0% smaller, 2.7% fewer V30 clocks. On the kernel sources in the tree:
176 pushes in five files of `kernel_nonopt` (text 12,296 to 12,016 bytes),
321 in the 18 C sources (25,520 to 25,010).

Afterwards, the owner's decision of the same day: `mutos_as -1` refuses
`push *n` for an `n` outside -128 to 127 instead of encoding its low byte
(`encode.c`; the message names `#n`). The check is made in pass 2, where
the value is known; the length is two bytes either way. `push_imm_test.s`
had a `push */80` "same bit pattern as *-128." - the very case: it would
push FF80 - which is gone from it. `imul r,x,*n` had the same behaviour
(`imul cx,ax,*200.` multiplied by -56) and, by the owner's decision of the
same day, is refused in the same way (`encode_imul_imm()`); the `*200.`
case of `imul_imm_test.s`, written to record the truncation, is now
`*-128.`, and `check_switches.sh` has the refusals. Step V3's rule writes
this form and so must leave a multiplier outside the range to the word
form or to the original code.

## Step V2: V30-SHIFT, and the length of a shift in `mutos_as` (2026-11-14)

The plan had it as "a row of `c1`'s code tables, used only under `-1`; `c2`
counts the form as 4 bytes (it is 3)". Three things were otherwise:

- **No new row.** `c1tab.c` is generated from the binary (`c1tables.py
  --c`, checked by `make check-realbin`), so the rule does what C1-06 does:
  `cexpr()` hands it the matched row's template, and it returns the row
  without `movD\343x,B\n` and with `B` for `cl` - four rows have the
  load (one of a value, three of `=<<`/`=>>`), each rewritten once.
- **`c2` counts 4, and the form can be 5.** `toofar()` adds
  `onelen(regs[RT1])` for a shift - the count's text, "cl", "*1" or "*n.",
  which is no register and has no parenthesis: always 4. With a word of
  address the 8086's shift is 4 bytes and the constant form 5. Made by
  hand from `c1`'s output (27 times `sal _g,*7.` in an `if`): `c2` writes
  `je` over 135 bytes - and `mutos_as` assembles it: the original `as` ends
  with "Short jump out of range" (status 2, measured under the emulator),
  `mutos_as` has no such check and writes the low byte. That check is the
  net under every length `c2` counts, and is proposed to the owner. So the
  rule is for registers; whether a destination
  is one is seen from the row (`R`) or the tree (`A1` a `NAME` of class
  `REG`). The kernel loses nothing by it. The alternative - a hook in
  `toofar()`, a second rule file in `c2` - is what step V3 needs anyway
  for `imul`, and can take the shifts in memory then if they are wanted.
- **`mutos_as` put the labels wrong.** The triggers ran right under
  `x86sim.py`, which executes the text; the hand-made `je` above had the
  displacement 0x6C where 0x87 would not have fitted - 27 times 4. Pass 1
  sizes with `resolve` false, where `resolve_expr()` gives 0 for
  everything, and `encode_group2()` assumed a count of 1 then ("every real
  corpus sample is count==1 or cl anyway"). So the symbol values came out
  a byte low per shift, and pass 2 computed branches from them. The
  recorded objects of `v30_speculative/` have no label behind a shift, and
  NASM and objdump agree with bytes that are right one by one. Corrected
  before the rule (`const_value()`, which the one-byte `int 3` already
  uses in pass 1). A lesson for V3: a form whose length depends on a
  value needs a test with a label after it.

Also met: `x86sim.py` has no `salb` and no `2.+_t(di)` as a destination
(two triggers written around it); a constant shifted by a constant makes
`c1` say "C error: const" for some (the generator shifts no constant);
with `-1` `c2` may pick other registers, so a program `x86sim.py` cannot
run without `-1` (`subb dh,dh`) may run with it - counted, not compared.
While the large runs were in the background a `make test` beside them
failed on temporary files left in the root's `tmp/`: the checks share the
root and are to be run one after another.

Measured: 1,500 programs of shifts, 300 of calls and 1,500 of `fuzz_c.py`
(seed 2) the same values with `-1`; 79,098 shifts by a constant, the text
of the programs of shifts 9.0% smaller, 4.5% fewer V30 clocks. The 13
kernel C sources in the tree: 59 shifts, 25,010 to 24,888 bytes (the
"18" of step V1's note was a miscount; the bytes are the same set's).

## A short jump that does not reach: refused by `mutos_as` (2026-11-15)

The owner's decision of 2026-11-15, on the proposal of step V2.

- **What the original does** (under the emulator, `ascmp.py files`): `je`,
  `j`, `loop` and `jcxz` to a label 127 bytes ahead or 128 back are
  assembled; one byte further the original ends with status 2 -
  "Short jump out of range" for the label ahead, "Value out of range" for
  the label behind and for `j .+200.` (two places in the binary: a forward
  reference is patched when its label comes, a known target goes through
  the check of a byte value). It leaves its output file behind.
- **`mutos_as`** wrote `(unsigned char)rel` in three places
  (`encode_real_jcc()`, `encode_loop()`, the `j` in `encode_instruction()`).
  They share `encode_short_jump()` now, which refuses in pass 2 - pass 1
  has no addresses - through `g_reason`, as the refusals of `push *n.` and
  `imul` do: "short jump out of range", status 1, no object.
- **Left** at first: a short jump to a symbol that is not defined in the
  file (the original: "Short jump to external not allowed"; `mutos_as`
  wrote a byte and no relocation) - refused since later the same day,
  see below -, to a data label ("Illegal jump out of segment") or to a
  number ("Illegal intersegment jump"). Neither `c1` nor `c2` writes one;
  the last two stay on the list of checks `mutos_as` does not make
  (`STATUS.md`, Milestone 2, "Leniency").
- **Why it matters for `-1`**: `c2`'s `shortbr()` trusts `toofar()`, which
  counts bytes from the instructions' text and knows the 8086's forms
  only. Whatever a V30 rule gets wrong there now ends in a message, not
  in a jump into the middle of other code.
- `tests/realbin/ascmp.py cases` has 17 new cases ("short jump: ...");
  `ascmp_cases.txt` pins nine as `both-reject` and eight as `obj-same`.

## Step V3: V30-IMUL, and the length `c2` counts (2026-11-15)

The plan had it as "`imul ax,*n.` for `mov cx,*n.` / `imul cx`; first `c2`
must learn the form's length".

- **The rows.** Five templates of `c1`'s tables load CX before a
  multiplication: three of `*` (`movD\343x,B\nML\343x\n`: the left operand
  addressable, behind a pointer, or computed) and two of `=*`
  (`mov\343x,B\nM\343x\n`, then the store). The same load stands before
  `idiv cx` in the rows of `/` and `%` (with `T`, the sign extension, in
  front), so the rule looks at the tree's op - `TIMES` (42) or `ASTIMES`
  (72) - before it looks at the template. The class of the right operand
  in these rows (`r` in `c1_tables.txt`) takes a register variable and a
  constant alike (`mov cx,di` / `imul cx`); the rule asks the tree for a
  `CON`. The rewritten row is the original's without the load line and
  with `\341x,B` (a tab, `ax,`, A2) for `\343x`.
- **`*n.` and `#n` are `c1`'s own.** `A2` of a constant prints `*n.` from
  -128 to 127 and `#n` otherwise; `mutos_as` makes 6B ib of the first and
  69 iw of the second (and refuses a `*n.` outside the range since step
  V1). 142, the size of a structure in the kernel, is a word: 4 bytes.
- **A char.** `c * 3` loads the char, `cbw`, and uses the int row (the
  `mov ax,ax` of the original between them stays). The suffix `L` of the
  three `*` templates writes `imulb` when the left operand's type is
  char; the rule leaves such a row. `c *= 5` has no row at all ("No code
  table for op: =*", in the list of the originals' bugs).
- **What the product leaves.** The 8086's `imul cx` writes DX:AX, the
  form AX only; `x86sim.py` already had it so (step F0). `c1` takes the
  int product from AX; it tests it with `or ax,ax` (`if (x * 3)`), so the
  undefined S and Z of either form are never read.
- **`c2` and the form.** `singop()` gives `ax,*30.` as the one operand;
  `isreg()` reads `ax`. `rmove()` clears what it knows of AX, DX and the
  flags; `regmask()` has the node read AX and write AX and DX;
  `pinned()` keeps AX and DX from being renamed there; `repladdr()`
  finds no register holding `ax,*30.`. That DX is taken as written is
  safe: no code reads DX after a product for an earlier value, since the
  8086's product destroys it. What is lost: `c2` no longer finds 30 in CX
  for an `add ax,*30.` after the product.
- **The length.** `toofar()`: `onelen("ax,*30.")` is 2. With the word
  constant the form is 4. The statements `x = x * 301 + y;` are 13 bytes
  each with `-1` and counted as 11; ten of them in an `if` are 130 against
  110 - `c2` wrote `je`, and `mutos_as`, with its new check, refused it.
  (With the byte constant and a store through AX the count happens to
  hold: `c2` takes `mov ax,_g` for 4 bytes, one more than it has.) The
  hook is in the case of `neg`, `imul`, `idiv`, `not`, `div`, for `imul`
  only; `c2rules/v30_imul.c` counts opcode, mod r/m, a displacement and
  the constant, and returns what is missing from the original's count.
  It logs through `c2_rule()`, which keeps one entry for a node however
  often `shortbr()` measures.
- **The first trigger did not do it.** `x = (((x * 301 + 1) * 301 + 1)
  ...` in `if (n)` with `n = 0`: `c1` multiplies the constants out (six
  products left of thirty), and `c2` drops the `if` whose condition it
  knows. The trigger now alternates two variables and takes the
  condition from an argument.
- **`check_v30.py`.** The report of `as` named one kind; a V30-PUSH
  trigger with a product among its arguments now reports `push 4, imul 1`,
  so the report is built from the instructions counted in the `.s`.
  The check that a rule of `c2` leaves `c1`'s code alone allows what a
  rule of `c1` logged. Entries of the rule log are counted for the rule's
  own tool (V30-IMUL has `c2`'s besides).
- **`x86sim.py`** had no `28.+_a(bx)` (a member of an element of an array
  of structures) as an address; every program of products stored through
  one. Added to `_ea()`.
- **Numbers.** `--calls 300 --shifts 1500 --products 1500 --fuzz 1500
  --seed 2`: no difference. The 13 kernel C sources in the tree: 210
  products, 24,888 to 24,574 bytes (162 of them in `09_amx.c`). The
  Version 7 sources of the tools in `v7/` (28 that compile): 39 products
  by a constant, 34 shifts of a register by CL and 8 in memory - none of
  the 8 with a word of address.

## After V3: the external target, and no shift in memory (2026-11-15)

Two decisions of the owner on what step V3 left open.

- **A short jump to an external symbol is refused.** Measured first: the
  original says "Short jump to external not allowed" (status 2) for an
  undefined symbol with `-g` and without, for one that is `.globl`'d,
  for a `.comm` symbol and for `_ext+2`; a label in `.bss` is "Illegal
  jump out of segment" (not touched). `encode_short_jump()` asks
  `expr_has_external()`, which walks the expression for a symbol that is
  not found, not defined or a `.comm` one, before it looks at the
  distance - with address 0 for the symbol the distance was in range or
  not by where the jump stood. Ten cases more in `ascmp.py cases`, all
  `both-reject`.
- **No shift in memory under `-1`.** The optional patch (the rule in `c1`
  without its condition, `c2rules/v30_shift.c` in `toofar()`) had gone
  into the tree with the commit of step V3; it is reversed, so that
  V30-SHIFT, its trigger "a shift in memory is left" and `c2`'s hook are
  those of steps V2 and V3 again. The numbers that decided it: none in
  the kernel, 8 of 42 shifts by CL in the Version 7 tools.


## Step V4: the kit for the hardware (2026-11-15)

What the hardware can and cannot check, and how the kit is made
(`tests/rules/v30kit.py`; `STATUS.md`, "Step V4").

- **Everything is built on the host.** The A7100 has the original `cc`,
  `as` and `ld`; none knows `-1`, and the original `as` has no 80186
  instruction. So, unlike step F3b's kit (sources, compiled there), this
  one carries linked programs. What makes them trustworthy there: `crt0.o`
  and `libc.a` are the hardware's byte for byte, and `mutos_ld`'s images
  were the hardware's in F3b's run.
- **The reference is not the toolchain.** The plan asks for values
  "compared on the host, not by the compiler under test". The programs are
  generated together with what they print: `v30kit.py` writes each C
  statement and computes its value in Python beside it (16 bits, an
  arithmetic `>>` for ints, a logical one for unsigneds, a char
  sign-extended) - no simulator in between. The 8086 code and the V30 code
  of each program then print that text under `mutosemu.py` - three
  agreeing, two of them independent of `c1` and `c2`. For the probes the
  model is each form's definition (the last bit out for CY, the product
  not fitting in 16 bits for CY and V).
- **Which flags.** A line of the probe has only the flags the NEC manual
  defines for the form, so that it can be compared; `x86sim.py` uses the
  same sets. The others are not lost: each routine has a twin, the 8086
  sequence the rule replaces, and the driver counts where all six flags of
  the two differ. Unicorn gives both forms the same flags throughout. On
  the V30 a difference in an undefined flag would not be a fault of a
  rule, but it would matter for one thing: C1-15 (`(x << 3) < 0` branches
  on V after a shift by more than 1) - a program with that bug of the
  original could then behave otherwise with `-1` than without.
- **The flags before the form.** A routine sets the six arithmetic flags
  as its second argument says and keeps every other bit of the flag word
  as `pushf` gave it (`and ax,#/f72a`): the interrupt flag stays set, and
  the V30's mode flag, bit 15, is not touched.
- **LD-07 met.** The probes as one module are 36,900 bytes of text;
  `cc -o` ended with `mutos_ld`'s refusal ("an lseek() to a negative
  offset"), which is the original's LD-07: an object of 32K or more of
  text. They are five modules now (the pushes, one per shift, the
  products). The driver's table of routines is not a sixth with hundreds
  of global labels: each module's data is its part of the table, three
  words a probe, and `ld` puts the data of the objects one after another
  in the order of the command line - `_ptab` in the first, a 0 at the end
  of the last.
- **`-32768` is a long.** The first run of the push program differed from
  its model in three lines, all with `(-32768)` as an argument: 32768 does
  not fit an int, so the constant is a long and two words are pushed - C's
  rule, and what `c1` does. The generated calls have no such constant (the
  values table of the other programs keeps -32768: an initializer of an
  int is its low word).
- **The timing programs.** `time()` in the program, not a `time` command
  of the shell (whether MUTOS has one is not known here): a second's
  resolution, so the runs are 40 seconds by their clocks. The clocks of a
  turn come from `x86sim.py` on `work()` alone (`work(2)` less
  `work(1)`); `main()` with `time()` and `printf()` is not simulated. The
  sum does not depend on the number of turns (each turn starts at 0), so
  it stays the same when `--seconds` changes.
- **The script.** `v30check.sh` keeps to what F3b's `hwcheck.sh` used on
  the machine's `sh` (`:` comments, `case`, `if cmp -s`, no functions),
  plus `2>file` and a nested `for`. It was run on the host under `dash`
  with a shell script in the place of each program that runs the real one
  under `mutosemu.py`.
- **The kernel.** `CFLAGS` on `mutos_make`'s command line replaces the
  makefile's, so the kernel's makefile stays unchanged with `-1` too;
  tried with seven of the tree's kernel sources laid out as the kernel
  tree (their headers beside them, as the corpus has them). `as` reports
  once per `cc` command; `scripts/v30report.py` sums the lines and takes
  the source's name from the `+ cc` line `set -x` prints before each.

### The run on the A7100 (2026-11-21)

The owner unpacked the kit on Linux, copied it onto a v7-formatted CF card
and ran it on the A7100 (`time sh v30check.sh >log 2>&1`; the log, his
checks after it and the times are `tests/rules/hwlog_2026-11-21.txt`).

- **The log said `DIFFERENT` for everything, and nothing was.** Every
  comparison against `expect/` failed, the six-byte files included -
  while F3b's `hwcheck.sh` had compared against `expect/` with the same
  `cmp -s` on the same machine. The files the owner brought back were
  `expect/`'s byte for byte. `ls -l expect` there said `total 0`: the copy
  onto the card had left the subdirectory empty, and `cmp -s` had said
  nothing about "cannot open". The script runs `cmp` without `-s` since.
- **The values.** All 287 forms as defined, flags included; `probe.tw`
  without a single difference in 8,596 pairs, so the V30 sets the flags
  a form leaves undefined as its 8086 twin does. For C1-15 that means a
  program with the original's bug behaves alike with `-1` and without.
- **The times were half the prediction - and the prediction was of
  another machine.** All six runs took 1.7 to 2.7 times less than the
  manual's clocks allow at 4.9152 MHz; `bimul.8` needs at least 37.9 s by
  them and took 15. The owner's answer: the V30 runs at 15 MHz, and the
  memory has 3 or 4 wait states - 7 clocks a word at best. At 15 MHz the
  runs are 1.1 to 1.8 times slower than the manual's clocks, the more so
  the shorter the instructions: a bus model was needed.
- **The bus model** (`tests/rules/v30bus.py`). One turn of each timing
  program traced under `mutosemu.py` - `work(2)` less `work(1)`, every
  instruction executed with its bytes, data transfers and CL for a shift
  by CL -, decoded by capstone, counted with the manual's clocks, a 6-byte
  queue filled a word per bus cycle of 4 + w clocks, a data transfer of the
  EU taking the bus before the next fetch, the queue emptied by a taken
  branch. With w = 3 and nothing fitted: `bpush` 24.7/24.2 s (measured
  23.0/22.4), `bshift` 20.6/17.8 (21.1/18.0), `bimul.8` 15.1-16.5 (15.6),
  and the gains of push and shift, 2.2% and 13.4% (2.6%, 14.7%). The
  prediction's gain for shift held, the one for push too - but not for
  the reason the clocks gave: at 3.5 clocks a byte, a rule gains by the
  bytes it saves.
- **`bimul.v` is the exception.** 13.6 s against the model's 10.8-12.2:
  the three-operand `imul` must take about 9 to 12 clocks more than the
  manual's 28-34 for the model to agree (`--imul3 12`), while the 8086
  code's `imul cx` fits the manual's 41-47. The rule still gains 12.8% in
  a loop of products, half the 27.5% predicted. One program is not a
  measurement of a form; a kit timing each form alone would be.
- **`time()` was too coarse.** The kit timed with `time()` in whole
  seconds because whether MUTOS has a `time` command was not known; it has
  (user time in tenths of a second), and the owner ran each program under
  it. The script does so since.

### The kit's clock (2026-11-28)

The owner pointed out that `v30kit.py` still counted with 4.9152 MHz
(`HZ = 4915200`, "the A7100's processor clock"), though the V30 in his
A7100 runs at 15 MHz. The bus model and the timing kit of V4b had taken
15 MHz since the clock was known (2026-11-21); the kit itself, whose
README the owner reads on the machine, had kept the old figure - the
lesson of the run (`process_lessons.md`, "A check run on another machine
must ... know the machine") applied to the tools written after it, not
to the one that taught it. Now `MHZ = 15.0` (`--mhz` for another clock):
the timing programs run 3.05 times as many turns, so that their 8086 code
takes 40 seconds by the manual's clocks at the right clock; on the
machine, with its wait states, about 48 to 70 seconds each. Nothing else
in the kit changes - the probes, the programs and what they must print
are the run's of 2026-11-21 byte for byte.

## Step V4b: each form timed alone (2026-11-21)

The owner asked to understand why `bimul.v` was slower than the bus model
allows, with a timing kit if need be (`tests/rules/v30time.py`;
`STATUS.md`, "Step V4b").

- **Why not refine the model.** `--imul3 12` makes the model agree, but
  it was fitted to one number, and four explanations fit it as well: the
  three-operand form slower than the manual says; slower only when its
  source is its target, as `c1` writes it; slower with some data only;
  or as fast as printed and the loop slow for a reason the model lacks
  (the queue, an alignment). Only a measurement of each form alone tells
  them apart.
- **The difference of two blocks.** A loop of n turns of k copies costs
  n (k c + L), where L - the counter, the jump, the queue filled again
  after it - is not known and is not small (about 30 clocks at 7 clocks a
  bus cycle). Two runs, k = 8 and k = 72, give c = (T72 - T8) / 64 n with
  L gone, as long as the loop is the same in both: the routines start on
  an even address with the same prologue, and 8 and 72 copies of any unit
  have the same parity, so the loop's jump and its target sit alike.
- **The resolution.** `times()` counts ticks of 1/20 s; a run of 9 seconds
  for the 72 copies of a product makes a tick about 0.2 clocks of one,
  and either run's count is a tick off at most - enough to tell 28-34
  from 40. The emulator did not serve `times()`; it does now, returning
  0, which is what the check needs: the values, not the times.
- **The data stay put.** `imul ax,*n.` - the form `c1` writes - feeds its
  product back into AX, so after a few copies AX is 0 and every product
  after it is one with 0. The kit times `imul ax,bx,*n.` instead, the
  same opcode with BX as the source, whose data do not change; the form
  as `c1` writes it is timed with `mov ax,bx` before each copy, beside
  the 8086 code it replaces with the same `mov`.
- **A comment of the script is a command.** `sh` reads a line `: text` as
  the command `:` with arguments - and with redirections, if the text has
  any: `: Run it with sh v30time.sh >log 2>&1` would have opened `log`
  for writing and emptied it while the script wrote into it. `dash`
  refused `2>&1.` as a bad descriptor, which is how it was found.

### The run on the A7100 (2026-11-21)

The owner ran the kit (`sh v30time.sh >log 2>&1`, about 13 minutes); the
log is `tests/rules/hwlog_v4b_2026-11-21.txt`, `v30time.py --analyze` on
it gives the clocks (`STATUS.md`, "Step V4b", has them all).

- **Which of the four explanations: the first.** `imul ax,bx,*n.` takes
  40 clocks (44 with a negative product) for every byte n and every value
  - the form itself, not its source, not the data beyond the sign, not
  the loop. The word form `imul ax,bx,#n` takes the same 40/44, where the
  manual has 36-42; the byte form's 28-34 do not hold on this V30. In
  `bimul.v` four of the five products are by a byte; with 40/44 the model
  gives 13.3-14.2 s, measured 13.6. As `c1` writes it the form costs its
  `mov ax,bx` and nothing more, and the loop bodies cost what their units
  do: nothing is hidden in the loop.
- **The clock was taken from the wrong instruction.** The kit as built
  took the processor's clock from the shift by 15, 22 clocks by the
  manual, and gave 13.2 MHz. Two other measures say 15: the units that
  wait for the bus take 3.55 clocks a byte (3.5 at 3 wait states), and
  `aam` 15.1 (the manual: 15). It is the shift that is slower - 10 + n
  clocks, by CL as by an immediate, where the manual says 7 + n -, and
  `mul cx` too (32.6 against 29-30). `--analyze` now takes the clock from
  the bus and from `aam` and says what a shift and a product take.
- **The model with these clocks.** `v30bus.A7100` has the three figures;
  with `--measured` all six programs of V4 come out as measured, but
  `bpush` 7% above, and every unit of the kit within a clock of its
  range, but `push ax`/`pop ax` (27.2 against 26). V30-IMUL gains 8.0
  clocks a product by a byte (15%) and 3.7 by a word (7%); V30-SHIFT
  gains the `mov cx,*n.` it drops, since both shifts take 10 + n.

## The kernel with `-1`: the guide, and the forms checked (2026-11-21)

The owner asked for a guide to the open part of step V4, the kernel built
with `-1` and booted: `docs/KERNEL_BUILD_V30.md`.

- **One change at a time.** The guide builds in the original mode
  (`MUTOS_MODE` unset) and with the tree's own `arith.a` - its `cmp`
  against `tests/mutos1700_arith/` says so -, so the kernel differs from
  the original by `-1` alone. The corrected mode and the corrected copy of
  `arith.a` (step F3b) are a boot of their own (step F5).
- **What the kit proved, and for what.** Step V4's kit ran every form the
  rules write on the V30, and `v30kit.py --check` shows that the 13 kernel
  sources of the tree have no other form. The owner's tree has 58 sources
  compiled with `$(CFLAGS)`, 45 of them not in the repository. The rules
  write only those shapes by construction - V30-IMUL only `imul ax,`,
  V30-SHIFT a word register's shift by 3 to 15, a shift in memory left -,
  but nothing checked it for the 45. `scripts/v30report.py --forms` does,
  on the owner's machine: each `+ cc` line of the log with `-1` is run
  again in a scratch directory with `-S` for `-c` (the directory its
  recipe changed to is the last `+ cd` before it: every recipe of the
  makefile that passes `$(CFLAGS)` begins with one; a source not found
  there is an error, not a guess), and the text is checked against
  `PROBED`. A text check alone could miss an instruction written in
  another spelling (a count without its dot, say), so it also compares
  the count by kind with the build's report, which `mutos_as` makes from
  the bytes it wrote: an instruction the text check does not see makes
  the two differ.
- **No file in the tree.** `cc -S` writes `x.s` into its directory; in
  the kernel's `io/`, a `.s` newer than its `.o` would let the next `make`
  assemble it by the default rule `.s.o`. Hence the scratch directory: the
  quoted `#include "../h/..."` is looked up beside the source, not in the
  directory `cc` runs in, so the absolute source path is enough.
- `V30_LINE` and `PROBED` moved from `v30kit.py` to `v30report.py`
  (standard library only, which the owner's host needs), and `v30kit.py`
  takes them from there: one definition of what the hardware has run.
- **The corrected `arith.a`, a second boot.** Asked whether the kernel
  with `-1` should not be linked with the corrected `arith.a`: the guide
  keeps the tree's own for the first boot and has the copy as an optional
  step 8, once the first kernel works (it only links again: `arith.a` is a
  prerequisite of `mutos`). What the copy would change in this kernel was
  read off the compiler output of all its objects
  (`tests/mutos_as/kernel_opt/*.s`), the divisor being the long pushed
  first before each `call`: `ldiv` and `lrem` 14 times each, `aldiv` twice
  (`k5170`, `msdos`), `alrem` never; the divisors 2, 512 and 1024
  (`v30ide`), 1024 (`main`, `ramfl`), 7, 60 and 86400 (`msdos`: 86400 is
  `#20864.` with a high word of 1), 16 and 2048 (`amx`), 2048 (`mem`),
  `printn`'s base (8 or 10 from `printf`; `printn` makes its number
  positive first), and the K5170 driver's words, zero-extended (`sub
  dx,dx`). L-04 needs a divisor from 98304, a negative one or -2\*\*31 -
  or `-2**31 % 32768` -, L-08 `alrem`: no result of the kernel changes.
  In the scratch tree the 61 objects linked as 50,496 bytes of text, with
  the copy 50,560: `alrem.o` is not linked, the other three are 38 bytes
  longer, and `ld -i` rounds the text to 64 bytes.

## The kernel with `-1` on the A7100 (2026-11-28)

The owner built the kernel by the guide on his tree and booted it on his
A7100: it boots and works (`STATUS.md`, "The kernel with `-1`";
`tests/rules/hwlog_2026-11-28.txt`). Step 8, the second boot with the
corrected `arith.a`, he chose not to run. With it V4, and stage V, is done.

- **What came back.** The line of `v30report.py --forms` (58 of 58 sources,
  1,310 instructions, each a probed form), `kcmp.py -t` of the build
  against his original tree rather than against the reference build - so
  its "reference" column is the build with `-1` -, the log of the kit of
  2026-11-28 run under the new kernel, and his report: `ls -l`, `date`,
  `dmesg`, the machine's `cc`, the CF card's driver, the console, the V24
  terminal, `fsck` clean after the shutdown.
- **Checked here before writing it down.** The twelve objects whose
  sources the repository has, compiled with the makefile's flags without
  and with `-1`, have the text sizes of both of his columns. The ten
  output files sent with the log are the kit's `expect/` byte for byte.
  The kit's times are those of 2026-11-21 times its turns, within 0.5%.
- **The plan's counts were low.** The guide had taken over section 7.4's
  estimate - 478 pushes, 215 products - and said the pushes would come out
  fewer. They came out 856. The 478 counted `mov r,` a number / `push r`
  in `kernel_opt/` and left out the 303 pairs with an address (`#L12`, a
  string; `#156.+_u`), which V30-PUSH takes as well; and `c2`'s `sub
  r,r` / `push r` (91), which under `-1` is a `push *0.`, because
  `pushopt()` runs in `c2`'s loop and `simplify()` turns `mov r,*0.` into
  a `sub` only after it. The products: 215 had a `mov cx,` constant right
  before them, but `c2` keeps a constant in CX for the next product, and
  with V30-IMUL in `c1` there is no such load - 246 of the 247 `imul cx`.
  More instructions, but fewer bytes than the estimate's 1,705: a `push
  #...` saves one byte, and nine of the 45 changed objects (`amx` among
  them, 263 instructions) are not linked in his configuration. The
  measured numbers are in the guide now; the estimate stays in the plan
  with a note.
- **What the boot did not cover.** The nine objects not linked, the IFSS
  interface and the floppy drive (linked, not part of the report): their
  forms are checked by `--forms`, not run.

## Step F4: the corrections the owner chose (2026-11-30)

Step F4 of the plan is "as the owner chooses". Before he chose, the candidates
were measured against real code rather than against the probes that found them.

- **What real code meets.** Every C source of `v7/` (the compiler itself, `cpp`,
  `ld`, `make`, `ar`, `ranlib`, `nm`, `size`, `strip`, `tsort`, `ed`) and the
  kernel's sources in the tree (`11_kernel/`, `tests/mutos_cpp/c/`) through
  `mutos_cc -S`, `-O -S` and `-c`, every message collected; the `.s` searched for
  C1-15's shape (a shift by `cl` or by a constant from 2 on, then `blt`, `bge`,
  `bgt` or `ble`), with and without `c2` and `-1`. None of the candidates shows -
  no refusal, no message of `c1` that a candidate gives, no such branch. The
  only messages are those of sources that do not compile on their own (V7's
  `yylex.c` without `y.tab.h`, `mch.c` without its `em` step) and of the probes.
  The owner's kernel compiles byte for byte anyway (2026-11-07). So F4 changes
  nothing the kernel will be built from in F5: it is for code the tree does not
  have, and the order follows the harm - wrong code without a message (group A:
  C1-14, C1-15, C1-05) before a refusal (group B: C1-09 first, the most frequent
  refusal of `c1fuzz.py`, 634 in 6,000 programs; then C1-07, C1-11, C1-12 with
  C1-13, C1-04, C1-08). The owner took A and B; LD-10, LD-11, C1-10 and `c0`'s
  crashes stay.
- **Found on the way: `mutos_as` and `.comm`.** `cc -c` of `v7/cc/c00.c`,
  `c05.c`, `c10.c`, `c13.c` and `c20.c` fails in `mutos_as` - a `.comm` and then
  a label of one name, which the original takes (`docs/devlog/m2_as.md`, "Found
  2026-11-30"). Not a candidate of F4 and not changed: asked, and left open.

### C1-14

The original lines are v7's: `case GREATEQ: return &cone; case LESS: return
&czero;`. They became one hook, `rule_c1_14(tree, op == LESS ? &czero : &cone,
op)`, which returns the constant unless the inner relation has a side effect
and the mode is the corrected one; then the comma node, C1-02's
`SEQNC(relation, constant)`. C1-02's two helpers moved to `c1rules.c` as
`c1_sideeffect()` and `c1_seqnc()` rather than being copied - the same test
for "has a side effect" in both rules. `c1` compiles the comma as it compiles
one that `c0` writes: the relation computed into a register and dropped, then
the constant (`t = ((u = 6) != 7, 1);` written in C gives the same code).

### C1-16, from C1-14's second trigger

The first draft of the second trigger had `put(((n++ != 0) < 0) + 1)` and, two
statements on, `while (((n += 2) > 100) < 0)`. Without a switch the loop ran
for ever - not C1-14's error, which would make the condition 0. The `.s` had
`mov di,*1.` / `test di,di` / `beq`: the condition was 1. `optim()` returns
`&czero` itself, `PLUS` of two constants folds into the left one in place
(`const_(op, &tree->tr1->value, ...)`), and `c1`'s only 0-node was 1 from then
on. A relation's value is written from the same nodes (`cexpr()`:
`rcexpr(&czero)`, `rcexpr(&cone)`), and a shift by 2 is two shifts by `&cone`:
after `z = ((n != 0) >= 0) * 3;`, `w << 2` shifts by 3 twice. The emulated
original `c0` and `c1` write the same `.s`; v7's `c1` has the same code. It is
C1-16, recorded with C1-14 and corrected in a patch of its own. C1-14's
triggers keep the folded constant out of further folding, so that each shows
its own bug.

The correction is a node of its own - `getblk()` and a copy of the constant -
in the corrected mode. Its hook takes C1-14's result on the same line,
`rule_c1_16(rule_c1_14(...))`: after C1-14's comma the constant is the comma's
right operand and gets the node of its own there.

What the accounting needed: the original's error shows in the statements
*after* the one that changes the node - a relation's value in another
function, a shift by 2 ten lines on. An `applied` entry's range is its own
statement's bytes, so `c1`'s log entry got the key `tail=1`, and
`check_accounting.py`'s `ranges()` lets such a range run to the end of the
output - as it already did for the statement where the original refused. To
keep that wide range rare, the rule logs `applied` only where it matters:
when the node of its own has been changed by the end of its statement (the
original's static node would have been, by the same folds), and after C1-14's
comma, where the corrected tree no longer shows whether the original's bare
node was folded into. `met`, in the original mode, is the static node found
changed at the end of a statement. Both checks use the rule log's existing
check callback with the node and the value it was made with.

### C1-15

C1-01's correction was the model - `or r,r` after the computation - but not its
place. C1-01 rewrites `cctab`'s row 40c2 when `cexpr()` matches it, and there the
relation is already gone: for `x op 0` `rcexpr()` replaces the relation by its left
operand before `cexpr()` sees it, and the row is the same for `==` as for `<`. A
test after every shift by a constant would be right but would change `if ((x >> 3)
== 0)`, whose zero flag is defined. So the hook is one level up, in `cbranch()`, the
one place where the relation and the operand are both known: for `<`, `<=`, `>`,
`>=` with 0 of an int shift by a constant other than 1, the rule compiles the shift
as the row does - `rcexpr(shift, cregtab, reg)`, which is what the row's `HA` calls
(`cregtab` skips `delay()`, the register is the one the row would use) - and prints
`or r,r`; `cbranch()` then branches as before (`op + 200`). Counts of 2 never
arrive (`optim()` made them two shifts by 1, whose last defines the flag), counts
of 0 are folded, and a variable count is C1-01's.

Under `-1` the shift goes through `cregtab`'s rows like any other, so V30-SHIFT
rewrites it to `sar r,*n.` and the test follows: `-F -1` gives the same values.

The scope fuzz of seed 4, where C1-14 and C1-15 were found, came back clean in
the corrected mode. In the original mode it showed something about the tally
itself: C1-15's failure had been put down to "V30-SHIFT" - the V30 rules log
`met` without `-1` (where `-1` would apply them), and `originals_bug()` took any
`met` line for a bug. It skips the V30 rules now; with C1-15 hooked, the failure
is C1-15's.

### C1-05

The probes had shown the symptom (`p48`, `p52`, `p56`: `fstd` where `fstdp`
belongs) and the old entry gave a condition - "two or more hoists in its right
operand" - that the first trigger contradicted: `x = (d += ++w) > 2.0` leaks with
one. Instrumenting `cexpr()`'s letter `R` (the store's pop, "while fpkeep is 0")
and the hoist gave the real condition. `sreorder()` hoists any assignment operator
on a name and compiles it for its effect; the store pops if `fpkeep` is 0 when `R`
is reached. A relation whose value is taken goes `cexpr()` -> `cbranch()` ->
`rcexpr(..., cctab)` -> `reorder()` -> the hoist, with `fpkeep` raised by the
enclosing evaluation, so the hoisted store keeps its value; in an `if` the same
relation is compiled from the statement level and pops. And only rows ending in
`R` keep: `d += w`, the operand in memory, has a row that stores with a pop of its
own and never leaks, whatever `fpkeep` is.

The correction compiles the hoist with `fpkeep` 0, as a statement - the hoisted
value is never read: `sreorder()` puts the name back into the tree. Inner
evaluations raise `fpkeep` again, so what the hoisted statement's operands keep
for its own computation stays. The hook replaces the hoist's `rcexpr(optim(p),
efftab, ~reg)`. `met` is exact - the model's depth after the hoist minus before
-, `applied` is not: whether the store's row ends in `R` is decided by `cexpr()`
inside the compilation, after `fpkeep` has been set, and a second compilation to
find out would print twice. So `applied` covers every floating `+=`/`-=` hoisted
with `fpkeep` raised; where the row pops anyway the output is the same, which the
accounting allows.

`x86sim.py` could not see the leftover: its floating-point stack was a Python
list without an end. `stacks.o` has eight slots and raises SIGFPE at a ninth push,
so `x86sim.py` does the same now (`FP_SLOTS`); code `c1` compiles without an error
uses at most seven (its model's limit). The loop trigger then stops it in the
original's code, and `p56_fltinf9`'s golden too - which, linked with the real
`libc.a`, ends with SIGFPE under the emulator (exit status 136): the bound is the
runtime's.

### C1-09, and what it turned out to be

The entry described one form: an unsigned converted to floating after a floating
product, `d = (d * e) + u`. `unoptim()` makes the conversion LTOF of ITOL; the
ITOL of an unsigned is regtab's row 3c30, `F1!` / `sub R,R` - the operand into R1,
forced there, the high word cleared. A long is the pair R1:R with R1 = R - 1, and
the conversion gets R = AX, so R1 is register -1. The signed int's row next to it,
3c36, is `F1d` / `cwd`: the operand into DX:AX whatever R is. The correction gives
row 3c30 the same pair when R is AX - `F1d` / `sub R,R`, R being DX there -,
nothing else; the register discipline is the original's own for the same
conversion.

To see how much of C1-09 that is, `c1fuzz.py`'s generator was run through the
ported `cpp`, `c0` and `c1` alone (no emulator): 196 of 2,000 programs refused at
`regname[-1]`, one at `regname[8]`. With the correction 116 are left. An
instrumented `cexpr()` (not kept) printed the matched row whenever R1 was below 0:
in the programs still refused, the row that asked for register -1 was mostly the
load of a long (op 106, `mov R+,A+` / `mov R,A`) with R being AX, then a char
converted or loaded (`movb ?l,...` / `cbw`), and single ones. R1 below 0 is common
and harmless where a row does not use it (thousands of times in those programs);
it goes wrong where the caller has given a value that needs two registers -
a long, a byte register's name - nothing but AX. That is a question of how `c1`
assigns registers when they run out, and not of a row: left for later, and refused
in both modes as before. The one at `regname[8]` was not analysed.

### C1-07

`lconst()` had two cases, each with its own refusal; they became one, with the
count from `rule_c1_07()` - the original's word (the high one for `>>`, the low
one for `<<`) or -1 where the original jumps into its jump table, in the
corrected mode the low word for both - and one loop of one-bit shifts. The two
refusal messages are the port's as before, so that `c1fuzz.py`'s reasons stay
the same. A count of 32 or more is cut to 32: the original's loop would run up to
65,535 times for the same result. `applied` is logged only where the corrected
count is not the original's or the original jumps - not for `1L << 40`, which
both fold to 0.

### C1-09's other forms: the registers, not the rows (2026-12-01)

The 118 programs still refused (of 2,000 of `c1fuzz.py`'s seed 1) were taken
apart with an instrumented build (not kept): a stack of the active `rcexpr()` and
`cexpr()` calls - tree, table, register, matched row - printed at the refusal.
The rows were right. What was wrong was the register they were given, and the
places it came from were few: the operand of a conversion to a long (`F1d` puts
it into R1 = AX with R = DX, `F1!` into the register below R - 78 programs), the
second arm of `?:` (compiled with the register the first arm's value came back in:
AX after `*`, `/`, a call, any floating operation, where it means nothing - 23),
a template that takes over the register its operand came back in (`reg = rreg;
reg1 = rreg - 1`) and then names R1 (8); 86 of the programs were in functions with
two register variables, DX and AX for everything. What then needed a register
below AX was in 60 a long tested for zero: `cctab` has no row comparing an
addressable long with 0 in memory, so row 3f04 loads it - into R and the register
below. v7's `c1` hands registers out upwards and stops with "Register overflow:
simplify expression"; MUTOS's hands them out downwards, and the check went with
the direction.

Changing the places would change the original's code where it is right: the
operand of a conversion compiled with the higher register gives other code for
every conversion of a compound int. So the correction tries the original's way
first and only replaces what fails - a register outside `regname[]` is a precise
signal, and the code before it has already been written. Hence the attempts:
`rcexpr()` compiles under a checkpoint, and `rname()` jumps back to the innermost
one (`longjmp()`); what is restored is the output (`ftruncate()` - `c1lib.c` uses
it already for its stdout), the counters, the rule log entries pending, the tree's
nodes by value (the code generator rewrites them in place - `CALL` to `CALL2`, a
constant's value, `tr2` cleared; a node allocated during the attempt is garbage
after it), and the messages: `error()` holds its message while an attempt is on,
otherwise a refused attempt and its retry would print a message twice.

The alternative is the plainest that is always right: the registers between the
one given and the one used pushed and popped around the tree, the value moved
down into the register given. Pushing them costs two instructions where they were
free (the operand of a conversion: DX), and nothing is assumed about what the
enclosing template holds. Through `sptab` the value is pushed after the pops,
through `cctab` there is no attempt (a long relation's branches go to the labels
of the condition around it, past a pop), and a long needs DX at least for its
pair. The first attempt tried is the innermost, and a long at AX has no
alternative, so the failure travels out to the first tree that can be computed
higher - for the long tested in a `?:` condition, the `?:` itself: `push dx` /
the `?:` with DX:AX / `mov ax,dx` / `pop dx`. 2026-11-30's row rewrite (3c30 to
DX:AX) became one such case and went: one rule, one hook.

The values had no check of their own: `fuzz_c.py`'s programs never ran short of
registers. `--regs` makes `i` and `j` register variables (the subscripts, never
written), `x86sim.py` reads `| _i=di` and reports the register at each statement
marker, and with `--longs` a truth value is sometimes a long and a long's int
operand a compound expression. Its first runs found a slip of the generator (a
long was "tested" as a divisor) and two things of `x86sim.py` (a label, a tab, a
label: `L10005:\tL10002:mov`; a branch to an unknown label raised `KeyError`),
then C1-20 - the same fold site as C1-14, read with the operator from before the
swap. Seeds 11 and 12, 4,000 programs: every one C's value in the corrected mode.

The analysis turned up three more bugs. C1-17: of the five programs whose
template named R1 after taking over AX, all had the `%n*,e` row of a shift
assignment, which computes the count with `S` into R and reads it from R1 -
wrong code for any register, refused only at AX (`*gp <<= gi + gj` loads the count
over the pointer; the efftab twin is the statement form). The neighbouring rows
have `S1`; the long `%nl*,1` rows have the same slip with `F*` and `R*1`, and
there the original `as` saves the day ("Invalid index register" for `(dx)`) -
which `mutos_as` does not (it assembles `(bx)`), an argument for the decision
about `mutos_as` that is open. C1-19: the `regname[8]` program - a `?:` of a
call's floating value as an argument; `rcexpr()` returns the arguments' byte
count as the register, and with one int argument that is SI, which the second arm
overwrites under two register variables. C1-18 came up beside them in `c1fuzz.py`'s
programs: `a[i] *= x` for a long array is "No code table for op: &" - listed, not
chosen. Real code meets none of the four (the V7 sources and the kernel's, both
modes, with and without `-1`).

### C1-11's triggers, and four bugs of the original (2026-12-01)

C1-11 (a bit-field's `*=`, `/=`, `%=`, `<<=`, `>>=`) is compiled as `s.f = s.f
op x`, so its values go through the field assignment's rows, and checking them
meant running many. A fuzzer of fields was written for it (not kept; its cases
became the triggers): a structure of four unsigned fields filling a word, six
elements, the fields reached by name, by element `t[k]` and `t[i]`, through a
pointer `p->`, `p++->`, `(++p)->`, a function returning a pointer, and a register
pointer; the operators first C1-11's, then every assignment operator and `++`,
`--`; each as a statement, an operand, an argument, a condition and an arm of `?:`;
C's result computed beside it in Python, the program run by `x86sim.py` (which
learnt the unsigned `div` for it). Its first 300 programs had 43 wrong. All of
them were the original's.

C1-22 was the first: `y + ident(t[i].a %= x + 1) * 2` in a function with two
register variables stored 0 into the field. The rewrite was right; the field
assignment's `regtab` row 35f4 pops the value into BX after `F*` has put the
word's address there - BX being R* whenever R is not SI or DI, which is always
in a function with register variables. Plain `x = ident(t[i].a = y + 1)` does it
without C1-11. The efftab row of the same shape pops into AX; that is the
correction.

With every assignment operator in the fuzzer, three more came up. C1-21: `s.b +=
1` with `s.b` 31 adds 8 to the word, and the carry lands in the next field -
`lvfield()` puts a field's `+=` on the whole word, and a field wraps. C1-23: `s.a
&= 6` is `and _s,*6.` - the other fields cleared; v7 wrote `&=` as `bic` of the
complement, MUTOS turned it into `and` of the value without complementing. And
C1-24, the one that is not about fields at all: `y * 3 + (t[i].a &= 6)` compiled
to `and _t(si),*6.` with SI never set. The same with a plain `int *p`: `y = (*p
+= 1)` is `add (di),*1.` / `mov di,(di)`, `p` never loaded. Six rows of `regtab`
- `=+`'s (and so `=&`, `=|`, `=^`) for a constant through an indirection, `=-`'s
for an addressable operand - share a template that lacks the `F*` every other
indirect row begins with; a scan of all of `c1`'s rows of an indirect left
operand for a missing `F*` finds those six and nothing else. Statements and
conditions have rows of their own, which is why none of this shows in ordinary
code: none of the four - and none of C1-11's operators - is met by the C sources
of `v7/` or the kernel's in the tree.

C1-24's correction is the template with `F*` before it - for `=-` the next row's
form, which loads the operand into AX first, since `=-`'s rows are matched by a
name in memory as well (`sub (bx),_x` has no encoding). The template is shared
by the six rows and by nothing else, so the rule recognises it by its text and
the tree's operator decides the form.

C1-11 itself. The bug entry's fix idea was right - `s.f = s.f op x` - but not
its place: `lvfield()` sees only `*=` and `<<=`. `c0` types every field
unsigned, `optim()` turns `/=`, `%=`, `>>=` into their unsigned forms first, and
those have no `LVALUE` in `opdope[]`, so they bypass `lvfield()` and die at the
code tables ("No code table for op 118"). The hook went one line up, where
`optim()` hands an operator on a field to `lvfield()`, and takes all five there.

The rewrite reads the word that it writes. Where the word's address is a name
or a pointer expression without side effects, the read is a copy of the tree
(`c1_copy()`; `FSEL`'s `tr2`, the width and shift, is set on a unary node and
must be copied too - the first build crashed in `unoptim()` on a shared one).
Where the address has a side effect, `p++->f *= x` would step `p` twice. A
temporary in the frame is out of reach (`c1` learns the frame's size only at
the function's end), the stack cannot be addressed through SP, and BX is the
templates' scratch base and a call's victim; SI and DI are kept by every
function's prologue (`push di` / `push si`) and are base registers. So the
address goes into one of them for the length of the statement's part: a pin.
The tree is a comma, `SEQNC(ASSIGN(P, a), body)`, with the pin's names given a
register number no register has, and the register is chosen in `rcexpr()`'s
`SEQNC` case, where the register the tree may use is known: the free one if it
is SI or DI, otherwise DI (or SI where DI is a register variable the statement
names) saved by `push`/`pop`. The body is then compiled below it, and `nreg` is
lowered for the time, because C1-09's attempts climb up to `nreg` and would
otherwise take the pin's register for a value - an attempt's undo now restores
`nreg` too. Where both SI and DI are register variables named in the statement
(`q++->f *= r2`) there is nothing left, and the rule leaves the original's
message. The fuzzer of fields found 12 such programs in 800 and nothing else
refused; the delayed `++` of `sdelay()` would cover some of them, but only where
the template computes the value before the address, which `FSELA`'s `%n*,e` row
does not - so it stays a documented gap.

C1-23's correction sets the bits outside the field in the value - `| ~mask`
on `FSELR`'s shifted value, which `optim()` folds for a constant. Its hook sits
in `lvfield()` after the operator has become one on the word, where the width
and the shift are at hand; the operator is `ASAND` there and nothing else of
`lvfield()`'s changes. With a constant through a pointer, as a value, the `&=`
then meets C1-24's row: the patches go in that order.

C1-21's correction keeps the word's other bits by construction: `w ^= ((w + D)
^ w) & mask` takes the sum's bits where the field is and the word's elsewhere,
and the sum has no carry into the field from below, since `D` - the value
shifted into place - has no bits there. For `x++` and `x--`, whose value is the
old field, the value is the new word's field less (more) `D`; `lvfield()` cannot
tell whether anything uses the value, so `s.f++;` pays two instructions for it.
The regtab rows of `++` and `--` take only a constant, which ruled out keeping
`x++` as the operator with a corrected amount. A field that ends at bit 15 is
left alone: the carry leaves the word. The word is read twice, so a side effect
in its address takes C1-11's pin. With every operator in the fuzzer of fields,
`++` and `--` included - the five rules applied -, 600 programs each of seeds
5000, 7000 and 9000 (every third in a function with a register pointer and a
register variable): 1,789 C's values, 11 refused - each a statement with `q++->`
that names both register variables, the case without a register for a pin, which
the original's messages refuse.

### C1-12 and C1-13: two folds, and the labels they leave (2026-12-02)

Both bugs are relations of constants that `c0` never sees as constants. C1-12's
own fix idea - fold in `const_()` - would have worked, but `const_()` writes its
result into the left operand's node, and since C1-16 that is known to be risky:
the node may be one another tree holds. So the fold happens one level up, where
`optim()` calls `const_()`, and returns a node of its own. The operator is the
one in the tree: with two constants `optim()` never swaps (that needs a name or
a higher degree), but C1-20 taught that the operator read before the swap and
the one in the tree are not always the same, and C1-13 depends on the swap
(`5 < -70000L` arrives as `-70000L > 5`).

C1-13 needed a closer look at which forms are wrong. A probe of seventeen
shapes showed that the original compiles most relations of two long constants
correctly: an `LCON` on the right, or an ITOL of a constant on the left, is
loaded into SI:DI or DX:AX first. Only the form with an `LCON` on the left and
an int `CON` on the right - the right one's ITOL dropped by `optim()` because
it is nonnegative - takes both as addressable and prints two immediates. The
rule folds that form and leaves the others alone, so the output changes only
where the original's does not assemble.

The fold showed two gaps in `check_accounting.py`. First, the long comparison
writes its last label, `L10000:`, at the end of its output, and the next
statement's instruction follows on the same line; with the comparison gone, the
next statement's first line differs, outside every applied range. A label at a
line's start is now compared as an item of its own - the same situation as
`_d:` before an initializer, which the line widening had covered from the other
side. Second, every fold removes the labels the comparison would have numbered
from `isn`, so every later statement's labels are numbered otherwise. `tail=1`
would have covered that but turns the whole rest of the file into an applied
range; `labels=1` says exactly what changes, and the checker then compares the
rest with `c1`'s own label numbers masked (length kept, so the offsets stay).
Third, a link (`cc -o`) had `cc -O -c` as its stage before; under `-1` a
trigger the original `as` refuses gives other line numbers in `as`'s messages
without `c2` than with it, and the link's messages then differed with nothing to
account for them. `cc -o` assembles `c1`'s `.s`, so its stage before is now `cc
-c`, or `cc -S` when `cc -c` is not run.

`x86sim.py` had quietly executed `cmp *-2.,*0`; it now refuses it as the 8086
would, so the triggers pin the original's failure by that message. With a hook
in place, `fuzz_c.py --mode` no longer scans the code for the `cmp` of two
immediates: the `met` line names C1-13.

### C1-04: the second try (2026-12-02)

The fix idea - store with `fstd` when the value is used - was known since the
round-6 goldens; the question was where `c1` decides. The floating stores of the
code tables all end in `fstB1<R>`, and `R` pops while `fpkeep` is 0. `fpkeep` is
raised around `rcexpr()`'s first `cexpr()` call, the one with the table asked
for, and not around its second, through `regtab`, after which the value is put
where the table wants it - for `sptab`, pushed from the floating-point stack.
A floating assignment has no `sptab` row, so it always takes the second try; at a
statement's outermost level `fpkeep` is 0 there, and the store pops what the push
then takes. One level down - `x = half(d = 3.0)`, where the conversion to int
encloses the call - the counter is raised by the enclosing `rcexpr()` and the code
is right, which is why the bug entry could name a right twin.

The rule makes the second try itself, with `fpkeep` raised for a floating
assignment operator pushed through `sptab` - the mirror of C1-05, which lowers it
for a hoist compiled for its effect. Scanning the tables for `R` showed that every
row with it ends in the store, and nothing else in a row reads `fpkeep`, so the
only output that changes is the `p` of that store. `isfloat()` is not used for the
test: it sets `nfloat` as a side effect, which the original mode must not see
from a hook. A throwaway fuzzer (assignments of every operator to names,
elements, pointers and a float, as arguments of statements, assignments, sums,
conditions and two-argument calls; `c1` pushes the last argument first, so the
two arguments name different objects) gave C's values in 1,200 programs.

### C1-08: where the label is read (2026-12-02)

The bug list said that the stale `xzero` comes from an earlier statement, so
the first thing was to find out when it is read at all. `longrel()` sets
`xzero` on entry for its own comparison, so a value left by an earlier
statement is overwritten before any row of a later comparison reads it. Running
6,000 programs of `c1fuzz.py`'s generator through the port alone (the refusal
needs no emulator) gave the 20 refusals the list counted, and in every one but
one the label was left and read in the same statement: a long value tested
inside a long comparison - `?:`'s condition, `l & m`, which `cctab` has no row
for - whose label the outer comparison's row then reads in `xlongrel()`. The
20th was `xop` 0, a long comparison of constants as a value - C1-13, already
folded.

The fix idea is a variable of its own for the label. Done inside `longrel()`
it would change three lines of the port, and deleting the hook would not give
the original back. `cbranch()` is `longrel()`'s only caller, so the rule makes
that call and puts `xzero` back afterwards: the same as the fix, with the port
untouched. Logging was the harder part: a label is left in almost every second
program, and read in one of three hundred. The rule counts the labels
left and logs at the enclosing comparison - one that was compiled by a row
while a label was left inside it -, which matches the refusals but for one
program in 4,000, whose row (a long `^=` tested) has no branch through
`xlongrel()` after its operands. That costs nothing: the code is the same there.

The second trigger hit a gap of `x86sim.py`: `#_a +2(di)`, the second word of a
long element of an external array, which `c1` writes for `#1+2(IJ)` and
`mutos_as` assembles as `_a+2` indexed by DI. The simulator reads it now.

## Step F4b: the corrections of `as` (2026-12-03)

The owner's choice of 2026-12-02: the corrected mode corrects AS-03 to AS-18
but AS-01 and AS-02, and `-1` keeps only the 80186/V30's words and forms. A
patch for `-1`, then one for each correction, in the plan's order.

### `-1` first

The eight spellings were a line each in `v30.c`'s table; with them gone
`asfuzz.py --words`, which reads the table, counts nine words of the port's
own. The shift count needed one decision beyond the plan: what "known in pass
1" means for a relocatable value. Without `-1` rule 50 and rule 52 compare the
count's value with 1 whatever its type, so a text label whose address is 3 is
"Value error" there; `-1` now gives the same "Value error" for anything but an
absolute value - the original's message for a count it cannot take, and no
new one. A count out of range writes the instruction anyway and is not counted
in the report, as `push`'s byte constant out of range already did.
`shift_rotate_imm_count_test.s` had been written to show that the assembler
does not mask a count (`sal ax,*33.`); that line is now an error, so it went,
and the file's recorded object and report with it.

### The triggers of `as`

`check_corrected.py` had triggers for `c1` (programs run by `x86sim.py`) and
`ld` (links); `as` gets its own kind, modelled on `ld`'s: a source, the
original's end and the corrected mode's pinned as exit status, the object's
bytes and the messages, the rule log both ways, and with `--realbin` the
emulated original against the port without a switch. Once AS-17 is active
every corrected run must also end as an assembly must - status 0 exactly
without an error, an object exactly then. `as`'s L-05 has no trigger here: it
is a bug of `libc.a` that `as` re-enacts, checked with the copy's conversions.

### AS-04

The table entry stays the original's (`astables.py --check-c` compares the
image's data with the binary); the rule changes the byte where rule 38 writes
it, for the entry whose name is `aam` and whose opcode is `D6`.

### AS-07: holes and a shift

The bug list had not read the code. `pass2()` writes the four parts of the
object through four FILEs, each put at its offset, and pads the text and the
data under `if (seg != 6)` - the test that guards its writes in `.bss`, where
`seg` is wherever pass 2 ended. So a source that ends in `.bss` loses all four
pads; which of them shows depends on what follows. A pad in the middle of the
file is a hole, zero on the file system - but the data's relocation word is the
last write of the FILE `symout()` then writes the symbols through, so they move
up two bytes. That makes an odd text alone before `.bss` (`nop` / `.bss`) a short
object too, which the entry did not say. The rule logs exactly where the object
differs (`.bss` last and an odd data, or an odd text with nothing after it), and
returns `.text` as the segment the pads are decided under.

### AS-08: the original's own expression

`0x7870` turned out to be the address of `bar`'s symbol: rule 132 makes a value
of type 3 whose value is the symbol pointer, and `assign()` copies both. The fix
idea, "evaluate a plain symbol in pass 2 like any other expression", is in the
original already: `bar+0` is kept as a node by `expr()` and evaluated by `eval()`
in pass 2. So the rule calls `expr('+', val, 0)` on the value before `assign()`
copies it - the node is the original's, and so is everything pass 2 then does
with it, including "Reference loop in definition of symbol" for `foo = bar` /
`bar = foo`, which the original wrote as two externals.

### AS-10 and AS-06: one value

Both are the same line of `mkmodrm()`: the displacement 0 of `(bp)` written into
`LASTVAL`, the last value made. The rule gives rule 117 a value of its own for
`(bp)` alone, made from the pool as rule 129 makes one, so `mkmodrm()` itself is
untouched. Logging cannot be exact at the hook: whether the stale slot is made
again depends on how many values the rest of the statement makes. So the rule
logs every `(bp)` without a displacement (`null=1` before the first value, AS-06),
and `check_corrected.py` learned a case that is met without a difference (a
sixth element) - and to accept, with `--realbin`, a trigger whose original
crashes where the port refuses.

### AS-11: three actions, one hook

The `EA` is written in three actions (rules 69, 70, 71), and a rule has one hook.
So the hook sits before `action()`'s switch and the rule makes the three actions
itself in the corrected mode - the original's code with `FF` for `EA` - and
returns, or logs `met` and lets the original's run. The skip distance and the
ModRM byte (`/4`) were right already.

### AS-13: the limit is 126

The entry said that a line of 127 characters is read as written. For a comment
that is true but for the count of lines; a *statement* of 127 characters is not:
`fgets()` into the 128 bytes of `line[]` leaves its linefeed for the next piece,
the piece ends in the 0, and the 0 is a character of its own to the lexer -
token 0, the end of the input. The parser reports a syntax error and, in its
recovery, gives up at token 0: the rest of the file is not assembled. So the
correction's limit is the buffer's, 126 characters and the linefeed; a comment of
127, which the original took (as two lines), is an error in the corrected mode
too - nothing in the tree has a line of more than 125. The rest of a long line is
read with `getc()` and dropped, and the piece's last character becomes the
linefeed, so the lexer ends the statement and never reaches the 0.

### AS-15: what lies below the table

The two cases of `ascmp.py` that meet AS-15 give the same object in both modes:
the words their names land on are harmless there. To show the correction a
trigger has to land on something that matters, and the 418 words below `hash[]`
end in the original's globals - `nsym` at -23 (AS-14's crash), the line number at
-24, the location counter at -25. A search over names of one letter repeated
(the sum of each signed character times its place, wrapped to 16 bits, modulo
419 as C's `%` takes it) gave `z` and 25 `s` for -24 and `_` and 27 `t` for -25.
The rule logs every name hashed below the table, harmful or not.

### AS-18: what the compiler writes

The bug entry said that nothing in the tree meets AS-18, and for `*n` that is so.
The first version checked every immediate a byte form writes, `#n` too, and an
assembly of every `.s` of the tree with `-F` (now part of `check_corrected.py`)
found it in the kernel: `orb *23.(bx),#16384.` in `amx.c`'s output, `andb
*7.(bx),#-129.` in `dlock.c`'s and `slp.c`'s. `c1` compiles `c |= 040000` of a char
to a byte instruction with the int constant, and the low byte the assembler
takes is what C's conversion to a char gives - 0 for 040000, `7F` for `~0200`.
(That `parm |= 040000` does nothing is a bug of the Robotron source, not of the
tools.) So `#n` in a byte form is part of the compiler's language, and the rule
checks `*n` alone, as the entry's title says.

The ranges are given where the forms are: five actions wrote `emit_vbyte(rw(IMMED))`
for an immediate byte, and now call `imm8(lo, hi)`, which calls the rule and then
`emit_vbyte()`. For a value known only in pass 2 the check has to run there;
`-1` had that already for `push` and `imul` (`as_v30_range()`, the record flagged
0x40). That became a shared check in `asrules.c`: the flagged record written and
a check queued, pass 2 running the checks in turn - `-1`'s with its message, the
rule's with its log.

### AS-03

The hook sits where the port lays out `atof()`'s frame for the message
(`atof_range()`): in the corrected mode the rule calls `onfpe()` itself with an
empty string for the second `%s`, so the frame is never laid out and the refusal
for a text past it cannot happen. The message keeps the original's linefeed
before `, line n` - the fix idea is `error(msg, "")`, and the string is the
binary's.

### AS-09

`eval()` has one way to fail, the jump to "Illegal relocatable expression", which
writes the message and returns -1; its callers drop the statement in pass 1 and
write the value left in pass 2. The rule takes the same way with its own message
and the value 0, so nothing else had to learn a new failure.

### AS-14: where the lexer looks

A byte of 0200 or more is an ordinary character in a comment, a string and a
character constant, which the lexer never classes, so the check cannot be made
on the line as it is read. It is made where a token starts, in `yylex()`: the
byte there, and the run of characters `getname()` (or `decnum()`, `hexnum()`)
would take for the token, by the same class of the low seven bits. In the
corrected mode a byte at the start is skipped and one in the run becomes a blank
in the line buffer, so the name ends there and the lexer goes on as for any two
tokens. `0377` cannot be told from the end of the input by its value (-1, a
signed char), so the rule looks at the byte before the line pointer instead.
`0200`'s empty object, which the entry noted without a reason, is token 0: its
class is NUL's, and yyparse takes token 0 for the end of the input.

### AS-16

The port's refusal moved into the rule, which makes the original mode's path
(log `met`, refuse) and the corrected mode's (log `applied`, an error, the two
bytes of the buffer 0) one hook. With `--realbin` the trigger's original
finishes with a byte of its stack for a value, the port refuses - the same pin
`ascmp_cases.txt` has - so the trigger check now takes the port's refusal for
"the original depends on state the port does not model" as its answer, not
only where the original crashes.

### AS-17: no object

The owner chose the general correction over the narrow one (an absolute type
for the failed expression): after an error the object is removed, in `main()`
after pass 2, where the original counts the errors before its exit status 2.
That changes the corrected end of every trigger with an error, so this patch
also turns on `check_corrected.py`'s rule that a corrected assembly ends as an
assembly must, and sets the object of those pins to none; the tree's check
learned the one way AS-17 may change an assembly of the tree - the object of a
source with errors (the 80186 tests without `-1`, v7's PDP-11 `table.s`, ...).

### AS-05

The fix idea is to put the entries in their places, but the table is the
binary's data (`astables.py --check-c` compares the image with it). Sorting a
copy would change nothing else - the search only ever compares names - so the
rule gives the same result the simple way: when the search finds nothing, the
whole table is looked through, and only `hlt` and `fcomsp` can be found there.

### AS-12: the form was there

Before choosing the message, the grammar: rule 58 is `JMPI e ',' imm`, and its
action writes the opcode, the offset and the immediate as a word - the 8086's
five bytes. `jmpi 5,6` is a syntax error because the segment is an immediate,
`#6` or `*6`; nobody had tried that. `jmpi /20,#/fffb` assembles to exactly the
five `.byte`s of Robotron's `mch.s`. So the correction makes rule 59, the plain
expression, an error whose message names the form, and the bug entry, which
had called the plain expression the only direct form, says what the original
has.

### F4b, the end

Sixteen patches: `-1`, then fifteen rules for sixteen bugs. Three findings changed
what the plan said without changing what it wanted: the buffer's limit for
AS-13, `#n` for AS-18 and the far jump's form for AS-12. The check that mattered
most was the one added for AS-18 - every assembler source of the tree with `-H`
and `-F` -, which caught a correction that would have refused the kernel; it
stays in `check_corrected.py`, with the three ways a correction may change the
tree's assemblies listed: L-05's constants, the probe of AS-03, and no object
after an error.

The owner confirmed the three findings on 2026-12-03, after the patches were
pushed (`6cf3bce`): 126 for AS-13, `*n` alone for AS-18, and AS-12's message
naming `jmpi off,#seg`. Nothing changed with the confirmation.

## Step F5: the corrected mode the default (2026-12-03)

Decision 13 said one change; the change itself is one line of
`src/h/mutos_mode.h`. The work was everything that line would have turned
over.

### The checks first

Every check against the goldens and the emulated originals had run the
tools "without a switch", which meant the original mode. After the change
the same run means the corrected mode, and each such check would compare
the corrected output with the original's - failing where a correction
applies, and, worse, passing where none of its inputs happens to meet one,
so that a later change reaching the original mode would no longer be seen.
So the order was: first every check names its mode, with no change of
behaviour; then the line.

Reading the scripts for `env.pop('MUTOS_MODE')` and missing `env=` finds
most of them, not all: a script that inherits the environment shows
nothing. The way that finds all of them is a build of the tools whose
default logs: `mutos_mode_env()`, when `MUTOS_MODE` is unset, appended the
command line, its directory and the first ancestor that is a script to a
file (`/proc/<pid>/cmdline` and `/proc/<pid>/stat`, up the parent chain),
then went on with the old default. `make all` with it found the first one
at once - `src/libc_fixed/fix_archive.py`, which assembles the
reconstructed members of `libc.a`; in the corrected mode `as` would not
change them, but the sources are written for the original `as` and the
copy is what that `as` makes, so the build names the original mode too.
`make test` with it listed the rest of the test suite, a first, partial
`make check-realbin` the comparisons of `c0` and `c1`; the scripts that
run the other ported tools against their originals were read and pinned
the same way and then audited (below). Every runner of a port now puts
`MUTOS_MODE=original` into the port's environment - `ascmp.py`'s and
`ldcmp.py`'s `run_port()` among them, so that `check_corrected.py`'s
`--realbin` no longer needs to take `MUTOS_MODE` out of `os.environ` around
them; the shell scripts of the goldens export it.

`MUTOS_MODE=original` in the environment rather than `-H` on the command
line: it reaches every pass, also those a makefile starts (`check_corpus.py`,
`check_editors.py`, the kernel's makefile in `check_v30report.py`), and a
switch on a command line still wins, so the scripts that run `-F` runs
beside their original ones did not need to change those.

### The checks of the modes

Three checks test the modes themselves, and there the run without a switch
had been the original's reference. Each now runs the original mode by name
(`MUTOS_MODE=original`) as its reference, and the run with neither switch
nor variable once more, compared with the run of the default mode -
`tests/rules/modes.py` names it, so a default that changes without that
file fails them: `check_corrected.py`'s triggers of `c1`, `ld` and `as`
(five runs each instead of four), `check_root.py`'s `-lc` (lib/libc.a in
the original mode, lib/fixed/libc.a by LIBC-F in the corrected mode and,
now, without a switch). `check_accounting.py` keeps five configurations:
its base is the original mode by name, `-1` became `-H -1`, so that the
original mode with `-1` stays covered once `-1` alone means the corrected
mode, and with `-H -1` nothing but a V30 rule may be applied. With
`modes.DEFAULT` set to the corrected mode while the tools still had the
original default, `check_corrected.py` and `check_root.py` failed as they
must.

With that, the audit build's log after `make test` held the runs of these
three checks and nothing else: 234 of `check_corrected.py` (49 triggers of
`c1` through `cc`, `c0` and `c1`; 13 of `ld`; 74 of `as`), one of
`check_root.py`, and 23 of the new `check_kernel_mode.py`.

### The line

`MUTOS_MODE_DEFAULT` from `MUTOS_ORIGINAL` to `MUTOS_CORRECTED`, and
`modes.DEFAULT` with it. `make test` passed at the first run. That it
passed proves less than it seems - it would have passed with every check
still on the default where no correction happens to apply -, which is why
the audit came first.

`-1` without a switch now builds corrected 80186/V30 code, the combination
the owner's V30 kernel will be built in. `check_v30.py` had run in the
default mode, i.e. the original one; it takes `--mode` now, runs in the
original mode as before, and `make test` runs it a second time with
`--mode corrected` and 60 programs of each kind (`make check-realbin` its
triggers linked and run). At 60 programs of each kind the two modes give
the same summary but for the programs of shifts, whose code is 72 bytes
longer in the corrected mode (both with and without `-1`): corrections
the generator's programs meet.

Two checks had been broken since the port of `as` (step AS), both because
they ran the original mode and wrote a word the original `as` gets wrong,
and neither is in `make test`: `rtcheck.py`'s harness wrote `hlt`, which
the original `as` does not know (AS-05) - a data word naming an undefined
symbol `hlt`, so the link failed -, and `v30time.py`'s unit `aam`, for
which the original writes D6 0A (AS-04), so its loop decoded without its
jump. Both now write the bytes (`.byte /f4`, as the kernel's `mch.s` does,
and `.byte /d4,/0a`, the bytes the kit had when it ran on the A7100); the
audit's runs of them found them.

### The kernel

From what the repository holds: of its thirteen kernel sources only
`amx.c` applies a rule in the corrected mode, C1-03 twice, with and
without `-1`; no assembler source of the kernel assembles differently
(`check_corrected.py`'s tree check); the kernel's link has no error and no
64K text, so LD-06, LD-08 and LD-09 do not arise, and it names `arith.a` by
its path, so LIBC-F does not either. The 7100 configuration compiles
`amx.c` but does not link it. So the corrected kernel differs from the
original by the corrected `arith.a` alone - put in place by hand -, text
50,560 bytes instead of 50,496, as step 8 of `KERNEL_BUILD_V30.md` linked
it on 2026-11-21. The owner's tree has 45 C sources more; they decide the
rest.

"Its differences accounted for" needed a tool: `scripts/kcmp.py -t` said
which objects differ, `rulelog_summary.py` which rules applied where, and
a person had to join the two. `kcmp.py -t -l LOG` joins them: an object
that differs is accounted for by an `applied` entry of `c1` or `c2` whose
`src=` is its source (by the name, the name of the makefile's reference
in `kcmp.py`'s table - `cons_M7100.o`'s is the console driver of the
`NOBIOS` type it is compiled from -, or the name up to the configuration
suffix: `intr_AC.o` from `intr.c`);
the kernel by its objects and by `conf/arith.a` when that is the corrected
copy the repository builds. `as` and `ld` write no source into the log, so
an object that differed by one of their rules alone would stay
unaccounted, for a person to read; nothing in the kernel is expected to.
`tests/rules/check_kernel_mode.py` builds `main.c`, `sys.c`, `tty.c`,
`v30ide.c`, the AMX driver and `mch` through the kernel's makefile in
`check_editors.py`'s scratch tree in each mode - amx.c with its headers
beside it, as it includes them -, and checks the default's build, the
accounting (`amx.o`, C1-03 2; with the original build's log not
accounted), and the kernel's row with each `arith.a`. The guide for the
owner's tree is `docs/KERNEL_BUILD_CORRECTED.md`; the original kernel now
needs `MUTOS_MODE=original` (`KERNEL_BUILD.md`, step 5, and the V30 guide's
step 1).

### The boot (2026-12-05)

The owner built the corrected kernel on his tree by the guide and booted it
on the A7100. Every number was the one the repository's sources had
predicted: the `size` line `50560+8288+44600`, `amx.o` 8 bytes longer and
accounted for by C1-03, 60 objects the same, the kernel accounted for by
`amx.o` and the corrected `arith.a`. That was not certain beforehand: the
tree has 45 C sources the repository does not hold, and any of them could
have met a correction of `c1`. None did: in the owner's kernel the
corrections of F1 and F4 change the code of `amx.c` alone, which the 7100
configuration does not link. So the kernel that booted differs from the
original by three long routines of `arith.a` only (`aldiv.o`, `ldiv.o`,
`lrem.o`), and the boot showed them working in the kernel, which prints
its numbers through them: `dmesg`, `ls -l /`, a program compiled with the
machine's `cc`, the V4 kit with every value as expected, the file system
clean afterwards. With it F5 is done, and stage F.

Step 9, the same with `-1`, gave the same differences on top of the V30
build of 2026-11-28 (8 bytes in `amx.o`, 64 in the kernel) and the same
`v30report.py` line as then, and it boots too. The `size` line of the
first report was the V30 build's of 2026-11-28 (`49152+...`), not the new
kernel's, which `kcmp.py` had read as 49,216; asked, the owner sent the
new kernel's - `49216+8288+44600` - and `kcmp.py`'s output again, now
with `amx.o` accounted for by `C1-03 2` alone (the change below, on his
tree).

### `kcmp.py -l` and the V30 rules (2026-12-05)

The owner's step 9 - the corrected kernel with `-1`, compared with the V30
build of the original mode - passed, but its `amx.o` line read `accounted
for: C1-03 2, V30-IMUL 304, V30-PUSH 99, V30-SHIFT 2`. The accounting took
every `applied` entry of `c1` and `c2`, and the V30 rules write such
entries too: `c1`'s V30-IMUL one per product (162 in `amx.c`), `c2`'s one
per length it measures for a branch (142). Against a reference built with
`-1` as well those entries explain nothing - the reference has the same
instructions - and they made the check weaker than the guide said: an
object of the 45 with 80186/V30 code that differed by something else would
have been accounted for by its V30 entries. Without `-1` the V30 rules are
only `met`, so leaving them out changes nothing in step 6. `kcmp.py` now
counts the corrections' entries alone; `check_kernel_mode.py` builds its
tree with `-1` in both modes and checks `amx.o`'s line - `C1-03 2` and
nothing else - and that the `-1` build against the 8086 build, which
differs by the V30 rules alone, is not accounted for. Reproducing the
owner's line from the repository's `amx.c` gave the same three counts.

## AS-20: `bc` and `bnc` (2026-12-13)

Writing the manual pages (2026-12-06, `docs/devlog/m8_install.md`) found
that `bc` and `bnc` reach their label when the carry is clear and set, the
other way round from their names; it went into the bug list as "suspect",
since nothing of the tree uses them and the manual cannot say what was
meant. Asked to explain it, Claude weighed the two readings and three ways
to go; the owner chose the third on 2026-12-13.

**What the table says.** A long branch is a short jump on the opposite
condition over a `jmp`, and `optab` holds that short jump's opcode - for
ten of the twelve branch words: `beq` `75` (`jne`), `blo` `73`, `bhis`
`72`, `blos` `77`. `bc` has `72` and `bnc` `73`, the opcodes of `jc` and
`jnc` themselves. On the 8086 a set carry is "below" (`jc` = `jb` = `72`),
so `bc` with the 8086's meaning is `blo`, and the table makes it `bhis`.

**The two readings.** A slip: the two opcodes are what one writes when the
inversion is forgotten, the author having got it right for the ten others,
and the names follow the 8086's `jc` and `jnc`. Intent: the other long
branches have the PDP-11's names (`blo`, `blos`, `bhi`, `bhis`), and the
PDP-11's `bcc` is the branch on a clear carry - but its name is `bcc`, not
`bc`, and `bnc` would then be the branch on "not clear", which the PDP-11
does not have. The manual's Anlage B lists neither word and has `bhis`,
`blo` and "bloss" with the code 0x00, an earlier state of the table than the
binary's. The slip is likelier; neither can be shown.

**The three ways.** Leave it documented (what was there); give `bc` and
`bnc` the 8086's meaning in the corrected mode; or make them an error
there. The second would be the first correction of `as` that changes what
working output means: AS-04, AS-05, AS-10, AS-11 and AS-12 replaced bytes
that could not run as written, while `bc`'s bytes are a working branch. And
a source with `bc` would then branch one way under `mutos_as` and the other
way under the original `as` on the A7100, where the owner assembles too.
The error needs no answer to the question of intent: every source the
corrected mode takes means what it means under the original, and nothing
is lost - `blo` and `bhis` are the same bytes, `jc` and `jnc` the short
jumps. It is also how earlier questions of the kind were settled (`push
*n` and `imul ...,*n` out of range under `-1`, a short jump that does not
reach: an error rather than something written without a word).

**The rule.** `as_20.c`, hooked in `action()` before its switch and before
AS-11's hook - so that `bc @cx` is AS-20's error and not AS-11's `FF`. The
word is found from its table entry, the value of the BRANCH token (`V(2)`
for rules 68 and 71, `V(4)` for 69 and 70, as the actions read the opcode),
by its name. In the corrected mode: "bc would branch when the carry is
clear (blo: when set, bhis: when clear)" and the same for `bnc`, nothing
written, and with the error no object (AS-17); `-1` changes nothing. The
rule log has `met` in the original mode, `applied` in the corrected, with
the word and the rule.

**Checked** (2026-12-13). Four triggers in `check_corrected.py`: `bc` and
`bnc` to a label, `bc @cx` and `bnc cx` (rules 70 and 71), `bnc @(bx)` and
`bc` to an external (69 and 68), and `blo`, `bhis`, `jc`, `jnc` unchanged -
with `--realbin` the emulated original gives the pinned objects of the
original mode for all four. The 369 assembler sources of the tree are
unchanged with `-F`: none has either word.

## The last open points (2026-12-13)

With AS-20 committed the owner asked what was still open, and then for all of
it at once (`STATUS.md`, "The decisions of 2026-12-13"; the plan's section 9).
Three things in it needed more than a document.

**The bugs that remain, by who meets them.** The question for each was not
"is it a bug" - they all are - but whether a user of the cross toolchain can
meet it without being told. Sorted that way the long list is short: wrong
code from valid C without a message is left only in `cpp` (CPP-01's octal
character constant in `#if`, CPP-13's `#define X+1`), both spellings seldom
written; `c2`'s bugs that change code (C2-04 to C2-07) need input `c1` never
writes - a `test` without a comma, a label alone on a line, `lea` into memory;
valid C refused is C1-18 alone; a link that ends wrongly without a message is
LD-10 and LD-11, F2's kind; and C1-10, AS-19, CC-01 are small, each with its
fix in a line. Everything else needs invalid input (most of `c0`'s, which the
port already refuses with a message where the original crashes), limits or
absurd options (`cc`'s `-K` of nine characters, 101 `-P`), or is a statistic
(C2-02) or a message's line (CPP-14). F6 is what the first look left,
without `cpp`: a mode for `cpp` would be infrastructure for two rare cases.

**A host's long names (CC-07).** Looking at CC-01 - a source's path runs
past `ts[]` - raised the other question long host names put: `cc -c
a_rather_long_name.c` did nothing and ended with exit status 0. v7's
`getsuf()` gives a suffix only to a last component of 3 to 14 characters,
`DIRSIZ`; on MUTOS no name is longer (the kernel cuts it), on the host
nearly any can be. `cccmp.py files` with both command lines showed the
emulated original doing the same. `ar` meets such names as AR-01 (never
matched: `ar r` adds the file again), `make` refuses them (MK-12) - three
tools, three ways. F6 makes `cc` and `ar` refuse them as `make` does, in both
modes: it is not a correction of the original but the edge of what the port
can mean, as `make`'s refusal is.

**`atof.o` and `ecvt.o` from their sources.** They had waited since
2026-09-28 for an assembler source written from their disassembly (the
`libc_recon/` way of `ldexp.s`). They are compiled C, and `libc.a` is v7's
library for the most part - so v7's `atof.c` and `ecvt.c` (the V7
distribution's `usr/src/libc/gen/`) were compiled with `mutos_cc -O -c` in the
original mode and compared with the members. `ecvt.o` came out byte for byte.
`atof.o`'s text was 58 bytes longer than the compiled one; the disassemblies,
their addresses masked, differed in four places: an empty function in front
(`__fltu3`, eight bytes: `push bp` .. `jmp cret`), one `add` into memory
where v7's `exp = exp + eexp` makes three instructions (`exp += eexp`), a `cmp`
missing after `sar` (`if ((exp >>= 1) == 0)`, the branch on the shift's flags),
and a second function after `atof()`, `_fltrd`, which calls `_atof` and stores
its value through `**ptr` as a double or a float by its third argument. The
symbols said what the two are for: `stacks.o` - in every program that
computes in floating point - refers to `__fltu3`, `doscan.o` to `_fltrd`, and
`fkatof.o`, later in the archive, defines stubs of `_atof` and `_fltrd`; so a
program without floating point gets the stubs for `scanf`'s `%f`, one with it
the real conversion - linked by the port of `ld` with `libc.a`, a program
with `scanf("%d")` alone has `fkatof.o`'s `_atof` and `_fltrd`, one that also
computes with a double has `atof.o`'s, `__fltu3` first. Written so, the source compiles to the member byte for
byte, in both modes. `check_driver.py` holds it now; the two objects check the
whole chain, `as -gC` included, where `libc_recon/` checked `as` alone.

**`em`'s origin.** The owner pointed to `em`'s name, the "editor for
mortals". QMC `em`'s manual page lists the additions it made to `ed`, and
MUTOS's `em` has them nearly all: the prompt `>`, `<` and `>`, `o` with `o+`,
`o-`, `o;`, `"`, `&`, `%`, `b`, `h` with `/usr/lib/emhelp/`, the count `n`, `%`
and `!!` in `!`; QMC's interactive `x` is `z` on MUTOS, whose `x` is `ed`'s
encryption. So MUTOS's `em` evidently descends from Coulouris's; whether from
a version of the published source is not known, and the port stays a port of
the binary (`src/mutos_em/README.md`).

**C0-09, met by `make test`.** The patch's own `make test` failed once, in
`tests/install/check_install.py`: `floatbas: installed and tree the same,
status 0` - both had said `.../08_float/main:9: Symbol table overflow`. The
check compiled `01_floatbas.c` by its whole path, 77 characters in this
session's checkout; in the fresh clones of earlier sessions the path was
shorter. `cpp` writes the name as it was given into its line marks, and `c0`
copies it into `filename[64]` without a bound (C0-09): past 63 characters it
runs into `symbuf`, `hshused` and the first entries of `hshtab`, and the
count of used entries, written over, says the table is full. The emulated
original does the same (`cccmp.py files --run`), so the port was right and
the check wrong: it now compiles the file by its short name. But a path of
64 characters is nothing unusual on a host - `/home/<user>/` and a project's
directories reach it quickly -, so the owner added C0-09 to F6.

## Step F6: the last corrections (2026-12-13)

Decision 19 in the plan's order, a patch for each.

**AS-19.** The hook sits in `as_exit()`, the port's `exit()` of `libc.a`:
every way out passes it, so one hook covers the two the original forgets -
`pass2()`'s "cannot open output file" and, found while writing the triggers,
`onfpe()`'s abort after a floating overflow (`ascmp.py` counts the files left
in each root's `tmp/` and showed one for `fltsig.s` from the original too).
The rule asks whether the file is there - `TMPF` set and the name found on
the host, a question that leaves the image alone - and in the corrected mode
closes and removes it. The tree check had to learn that AS-19 changes
nothing of an assembly's end but the file: `fltsig.s` applies AS-03 and now
AS-19 too.

**C1-10.** `c1_atof()` counts the overflows as the original's `fpecount`
does and, from the second on, lets the signal kill `c1` - the port's model of
v7 resetting a caught signal. The hook asks the rule there; in the corrected
mode the answer is `fpeintr()`, as if it had called `signal()` again. In the
original mode the log entry must be written before `c1` goes, so the rule
writes it itself instead of noting it for `c1_rule_mark()`; its range runs
from the last whole buffer (`ftell()` rounded down to 512) to the end, which
is what the accounting needs where both runs fail: the first overflow's
message has already made the compilation an error. The checks of values
could not take it - no program computes anything here -, so the triggers
pin how `cc` ends, and the twin with `1.0` shows the corrected `.s` complete.

**LD-10.** The loop that writes `-D`'s zero words compares a signed
`dorigin` with the number; with the data's origin added, the end can pass
32K. So the rule computes the end - unsigned in the corrected mode, the
original's own way, word by word, in the original mode - and the hook's loop
runs until `dorigin` reaches it. It is the first rule of `ld` that changes
the output's bytes; the checks had assumed none would, and now read
`bytes=1` in the log.

**LD-11.** The fix idea's second way, `dseek()` reporting a part it cannot
reach, would have broken `ld`: `step()` finds the end of an archive by a
`dseek()` past it that leaves the size 0, and `getfile()` a file without a
word. So the rule sits in `readhdr()`, after the header: it works out where
`load2()` will read each part and compares that with the file's length,
asked of the host (`sys_fstat_size()`, a question of the port's). In words,
as `dseek()` counts - which is how a cut inside a part's first word turned
out to be LD-11 too.

**CC-01.** `cc` had no rules until now; its mode was only passed on, after
the options. A source's name is copied while the options are read, so the
rule needs the mode before them: `cc_mode_init()` looks for `-F` and `-H`
anywhere on the command line - a letter after a `-` decides, as in the
original's switch, so the scan cannot take anything else for one - and
else for `MUTOS_MODE`, as the passes will see it. The rule measures the
name in the image, gives it a block when it would not fit, and leaves the
original's own check after the copy alone: where no name runs past a block,
`cc` allocates as the original does, and its refusals of what it cannot
model are the original mode's alone now.

**C0-09.** The first rule of `c0`, so `c0rules/` came with it: a header and
the rule, no `c0rules.c` - `c0` has its mode already. The hook is the loop
that copies the name, the rule's answer whether to store the character:
from the 64th on the corrected mode drops it. One entry per name, written at
the first character that does not fit; the original mode's `met` there too.

**C1-18.** The `&` that `hardlongs()` puts around the left operand of a
long `*=` is optimized after the operand itself, and `unoptim()` folds
`&*p` only for a plain `*`. The operand had become op 89 by then - the very
addition node, retyped as the element -, so the rule gives it back its
operator and the address's type, and the code tables do the rest. Writing
the triggers showed the bug wider than the entry: any indirection through
an addition of a constant or a name, `lp[1]` and `sp->l` through a pointer
in memory too.

**CC-07.** No rule: a refusal of the port, in both modes, as `make`'s
MK-12. `getsuf()` already counts the characters after the last `/`; where
it gives up on a name longer than 14 that ends in `.c` or `.s`, the port now
stops. That narrows the decision's "a source's name" to what can be told
from the name - `-o x_long_program_name` and a long library stay as they
were, since the original handles them as a short one.

**AR-01.** A refusal as CC-07, in `main()` once the names are known:
every name after the archive's and the position name, measured after their
last `/` with trailing slashes left out, as `trim()` would. `arfuzz.py`
drew names past 14 characters so often that half its cases ended in the
refusal; it draws them seldom now. With that F6 is done: seven rules and two
refusals, a patch each.
