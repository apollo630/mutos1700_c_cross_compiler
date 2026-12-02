# The original binaries and the ports of `c1`, `c0`, `cpp`, `ld`, `cc`, `c2`, `ar`, `ranlib`, `make`, `nm`, `size`, `strip`, `tsort`, `lorder`, `ed` and `em`

Part of the development log; the index of all parts is [`docs/DEVLOG.md`](../DEVLOG.md). From reading the original MUTOS 1700 binaries (2026-10-12) to the ports of `c1` (2026-10-13) and `c0` (2026-10-14, 2026-10-18), what the other originals showed (2026-10-20), the ports of `cpp` and `ld` (2026-10-22), `cc` (2026-10-24) and `c2` (2026-10-25), the measurement of `mutos_as` against the original `as` (2026-10-25), the ports of `ar` and `ranlib` (2026-10-26), the port of `make` (2026-11-02), the ports of `nm`, `size`, `strip`, `tsort` and `lorder` (2026-11-02), those of `ed` and `em` (2026-11-02), and the MUTOS kernel built with them all (2026-11-07).

---

## Plan after round 13: read the original `c1` (2026-10-10)

Asked whether `c1_gen.c` converges or circles, the honest answer was: both.
For the shapes probed, the output is byte-exact (111 files, 0 mismatches,
a 28,000-program differential fuzz without wrong code). But the shape
*space* does not close: the corrections per round were 7, 7, 3, 11 and 12,
round 13 refuted twelve of some sixty inferences, and each new rule widens
the neighbourhood the next round has to ask about. Round 13 also exposed a
silent wrong-code bug (a `long` variable passed as an argument pushed as its
high word alone) that neither the goldens nor the fuzzer had shown. And
`c1_gen.c` (~15k lines, one file) is a growing list of `is_*` predicates
(`is_sube`, `is_lspillx`, `is_callbitx`, ...), each describing a shape that
was seen, not the mechanism of v7's `optim()`/`acommute()`/`degree()`/
`rcexpr()` and its code tables; the rule "a handful or fewer corrections
ends the series" would not have been met.

What closes the space is the real compiler's own tables. v7's `c1` is small
C code plus tables (`efftab`, `regtab`, `cctab`, `sptab`, `instab`, whose
templates are plain text); the obstacle named earlier for a faithful port -
"the MUTOS tables are unknown" - disappears if the original `c1` binary is
read: the tables are data structures that can be extracted without
disassembling anything, and the few key functions can be compared with
`v7/cc/c10.c`..`c13.c`. Decisions taken:

1. **Round 14 is not run** (`p54`..`p57` stay in the tree, prepared). A
   hardware run later is a check of what the tables predict, not a data
   source.
2. **First the binary**: bring `c1` (and `c0`, `as`, `ld`) from the hardware;
   header and symbols; extract the tables; compare the key functions;
   test the tables against the existing goldens. Only then decide whether
   `c1_gen.c` becomes table-driven (step by step) or the tables serve as
   a reference to correct it by. Risks, to be seen only with the file: a
   stripped binary, another memory model or overlays, MUTOS-specific
   deviations from v7 (registers, `long`, floating point).
3. **Then `11_kernel`** (the project's purpose, and the best measure of
   which shapes matter), with int division by a constant. Measuring how far
   the nine kernel files get today needs no hardware and no binary.
4. **Independent of the outcome**: split `c1_gen.c` into modules and add
   tests for call arguments and `long` arguments.

## The original binaries (2026-10-12)

The binaries came from the hardware in commit `8ae4e58` -
`mutos/mutos_bin/<name>.golden.base64.txt` (at the top as `mutos_bin/`
until 2026-10-25) for `as`, `c0`, `c1`, `c2`, `cc`,
`cpp` and `ld` (headers in `mutos/mutos_bin/README.md`): all stripped of
relocation, all but `cpp` stripped of symbols, all 0411 (separate I&D)
but `cc` (0407). This section is what reading them showed; the tools are
in `tests/realbin/` (`make check-realbin`), the consequence is
`docs/C1_PORT_PLAN.md`.

### They run: an emulated oracle

`tests/realbin/mutosemu.py` loads a MUTOS `a.out` into Unicorn - text in
one 64K segment, data, BSS and stack in another for 0411 - lays out
`crt0`'s argument stack and serves the two far-call trampolines `crt0`
sets up: `Iscadr` is CS:0002, the system call (number in AX, arguments
in BX, CX, SI, DI as `sys123.o` and `lseek.o` load them, results in AX
and BX, carry set on error), `Isgadr` CS:0004, `chkstk`'s stack growth
(see `docs/MUTOS_C_ABI.md` 2.2 - `Iscadr`, data 0006, holds offset 2,
`Isgadr`, data 0002, offset 4; `crt0` fills in `cs` as their segment). Fourteen system calls are enough for
the compiler passes and the assembler; `cc` itself needs `fork`/`exec`
and does not run.

Against the project's goldens (`tests/realbin/check_real.py goldens`):

- the real `cpp`: 137/137 `.i` goldens (`tests/mutos_cc`'s 132 and
  `tests/mutos_cpp/c`'s five with `run_goldens.sh`'s defines);
- the real `c0`: 132/132 `.1`/`.2` goldens;
- the real `c1`: 132/132 `.s` goldens, with exactly the messages of
  `c1_errors.txt` and of `round14.log` (`p56_fltinf9`, `p57_fltstk8`:
  eighteen each) and exit status 1 where it printed any - `p19_open3`'s
  invalid lines included (bytes read past the end of a table, which the
  data segment, loaded from the file as the kernel loads it, reproduces);
- the real `as`: 75/76 `.o` goldens, the 76th a finding (below).

So any `.c`, `.i`, `.1`/`.2` or `.s` gets the real toolchain's answer in
a fraction of a second, without the hardware - including the whole
`cpp`, `c0`, `c1`, `as` pipeline on `11_kernel/09_amx.c`, byte-exact at
each stage.

### `c1` is v7's `c1`, ported to the 8086

Mapping the stripped text by the strings each function prints, the
calls it makes and its position (`tests/realbin/c1map.txt`;
`libc.a` matched against the text by its objects' code with relocated
words as wildcards - `tests/realbin/c1dis.py`): `crt0`, then 67
functions in exactly v7's source order (`c10.c`, `c11.c`, `c12.c`), then
`libc.a` from text 5b46. v7's `oddreg` (PDP-11 register pairs) and
`psoct` (octal numbers) are gone; new are a SIGFPE handler, the `%c%d.`
number printer and its `*`/`#` size test, a tree printer, the FCON→SFCON
test for the MUTOS floating format, a "register usable as a base"
(SI/DI/BP) test and `werror`.

The data structures are v7's: `struct tnode` (op, type, degree, tr1,
tr2), `opdope[]` and `opntab[]` (122 names; new ops 89 `*(x+c)`, 107/108
char<->long, 117..120 unsigned `/`, `/=`, `%`, `%=`, 121 char->int, and
122/123, a floating `*(x+c)` and indirection that `cexpr()` uses only
to look up a table), `instab`, `branchtab`, `maprel`/`notrel`, `isn` =
10000, `nreg` = 3. The register names are `ax dx si di cx bx bp sp`,
numbered 0..7 and handed out downwards (`reg1 = reg-1`): a long is in
DI:SI or DX:AX, a char forced into DX or AX (`reg` at most 1), an auto
variable becomes OFFS on register 6, BP.

Compared with v7 so far: `reorder()`, `sreorder()` - the hoist order
rounds 10..13 probed -, `sdelay()`, `ncopy()`, `max()`, `islong()`,
`isconstant()`, `hardlongs()`, `notcompat()` and `error()` do what v7's
do. With small, local changes: `match()` (op 89 counts as an indirection
for a table's `*`), `degree()` (`&x` is -2 only for an extern or static
`x`; an auto's address has degree 1 - round 3's "its `lea` counts as
computed"), `dcalc()` (constants 0, 1, -128..127, others: 4, 5, 7, 8;
`*p` addressable only through an SI/DI/BP register variable, else 24;
`&extern` like a constant; a strict `<` against the free registers),
`delay()` (nothing is delayed in a floating expression), `acommute()`
(no PDP-11 rule for `^`; `& -1` dropped like `* 1`; an `&` with a
constant up to 0377 makes its char operands op 121) and `optim()` (the
unsigned ops, ITOL dropped from a shift count). Rewritten for the 8086
and the floating-point runtime: `rcexpr()`, `cexpr()`, `pname()`,
`comarg()`, `doinit()`, `cbranch()`, `pswitch()`, `strasg()`. The rest
(`unoptim()`, `distrib()`, `lvfield()`, `const()`, `lconst()`,
`insert()`, `getree()`, ...) is placed but not compared yet.

### The code tables: v7's, in v7's encoding

`rcexpr()` compares its table argument with `cctab` and `efftab` and
hands `regtab` to RFORCE, `comarg()` pushes through `sptab`: data offsets
3e66, 3c9e, 334a and 40ca. Each is v7's `struct table` list (op, rows),
each row v7's `struct optab` (degree and type of each operand, template
pointer), the classes and type flags exactly `v7/cc/cvopt.c`'s numbers
(z 4, 1 5, c 8, r 9, a 16, e 20, n 63, `*` +0100; w 1, b 3, f 4, d 5,
l 8, u 9). The templates are `cvopt` output too: no leading tab, no
newline after `F`/`S`/`H`/`T`/`X`, 0200 for an inner tab, the macro
letters v7's (`A`/`B` addresses, `C`/`D` type suffixes, `G`/`K`/`H`
subtrees with `'A'`+flags, `I`/`J` registers, `M` instructions, `#`/`"`
offsets, `T`, `V`, `X`, `Z`, `L`, `P`). `tests/realbin/c1tables.py`
inverts that and gives back a `table.s` in v7's notation -
`tests/realbin/c1_tables.txt`: 496 rows, 292 templates, line for line
v7's table with Intel operand order, `(R*)` for a base register and calls
into the floating-point runtime. Two examples, both rules the probe
rounds needed a correction to find:

```
/ op 43 / (and % - the same list)       / op 40 + (and - - the same list)
%nw,nw                                  %nw,ew
	SS                                      F
	F                                       S1
	mov	ax,R                            I	R,R1
	T
	pop	cx
	I	cx
```

- every computed divisor pushed first (round 12), and `%n,e`: the left
operand into DI, the right one into SI (round 12).
`check_real.py coverage` hooks `match()`'s return over every golden
run: 12,926 matches use 160 of the 496 rows (`regtab` 99 of 345,
`efftab` 29 of 65, `cctab` 28 of 79, `sptab` 4 of 7). The other 336 rows
are code shapes no golden has shown, fixed all the same.

`cexpr()`'s interpreter (a hashed switch on the character, `c % 7`) has
v7's letters but `-` and `)` (PDP-11 auto-decrement and increment), and
these additions: `<U>` pushes the compile-time model of the
floating-point stack (counter at data 431a, "Floating point stack
overflow; simplify expression" past 7), `<Q>` pops it ("Floating point
stack underflow"), `<R>` pops it ("floating point stack underflow") and
prints `p` only while a nesting counter `rcexpr()` keeps (data 000a) is
0 - so a compound assignment's store, which uses `<Q>`, reports in upper
case and an assignment's, `<R>`, in lower case, as round 13 found -; a
literal `push`/`pop` in a template counts `nstack`; `R*` moves the
register to BX unless it is SI or DI; `F!` forces the register and `Fd`
puts a long result into DX:AX. Before matching, a floating STAR or op
89 is looked up as op 123 or 122.

### Options and traces

`main()` reads options after the three file names: `s<n>` sets the frame
size from which a function calls `chkstk` (data 04a6, default 100 - the
`(98,100]` threshold round 8 settled), and `a`, `b`, `c`, `d`, `r`
switch on debug traces written into the `.s`: `b` each expression tree
as read, `a` the same tree after `optim()`, `r` each `rcexpr()` call
with its tree, `c` each `cexpr()` call, the op and type after every line
it emits and the register it returns, `d` each `delay()` call. Run under
the emulator they show the real compiler's intermediate states - the
basis of the port's verification (`docs/C1_PORT_PLAN.md`, section 2).

### The real `as` and `insw`/`outsw`

`tests/mutos_as/kernel_opt/mch_insw_outsw.s` is `mch.s` with its two
`.byte /6d` and `.byte /6f` replaced by `insw` and `outsw`; its
`.o.golden` is the real `mch.o`, assembled from the `.byte`s. The real
`as` does not know those 80186 mnemonics: it assembles each, without a
message, as an undefined external word - two more text bytes and two
more symbols (`insw`, `outsw`) than the golden, exactly what `mutos_as`
did before its dispatch entries were added. So the encodings 0x6D/0x6F
are confirmed (by the real kernel's bytes and Intel's tables), but not
that the real assembler accepts the mnemonics; `mutos_as` accepting
them is an extension, like its other 80186 opcodes. `check_real.py`
lists the file apart.

### Round 14, through the binary

The round-14 goldens (commit `f47f704`) and `round14.log` (`a1f0942`)
came back while the binaries were being read. The emulated `c1` gives
all four `.s` and both message lists (`p56_fltinf9`, `p57_fltstk8`,
eighteen each) exactly. `mutos_c1` does not yet (`make test`: `p54`,
`p55`, `p57` refused, `p56` mismatched); they are left to the port,
which has to produce them like every other golden.

## The port of `c1` (2026-10-13)

`docs/C1_PORT_PLAN.md`'s five steps, in one session; `mutos_c1` is now
`src/mutos_cc/c1port/` and `c1_gen.c` is gone. The plan's section 8 is
the summary; this is how the steps went and what the binary held.

### Steps A to C: from the disassembly, checked by the traces

Every function was decompiled from `tests/realbin/c1dis.py`'s listing
with v7's source beside it, the binary winning where they differ (each
such place commented with its text offset). One host `struct tnode`
keeps the original's overlays - degree, then at byte offsets 4..15 the
value or class and register number, offset, name, an 8-byte floating
value, a bit-field mask, a long's two words - so that the code reads
like the original's while the tree pointers are host pointers. The
tables come from `c1tables.py --c`, never typed. The switch statements
of the binary are hashed (`op % N` into a jump table) or jump tables;
their cases were read off the tables, not guessed.

The four depths did what section 2 of the plan said: the `b` trees
checked the reader (depth 1, 132/132), the `a` trees the optimizer
(depth 2, 132/132), the `r`/`c`/`d` traces put each code-generation
difference at the function that made it (depth 3), and the `.s` with its
messages and exit status closed it (depth 4: 131/132, `p19_open3`
refused where it must be). What the binary does that v7 does not, and
the port keeps:

- `itod`'s store loop writes AX, which still holds BL, into the two
  words below the double's top: bytes 1 and 3 are the low mantissa
  byte, not 0 - so an int constant with more than eight significant
  bits converted to floating point is a double, not a float, constant.
- `longrel()`, when the table fails and it tests the register pair word
  by word, stores its new label in the variable holding the saved
  `xzero` (text 2f83): `xzero` comes back as a label number, which a
  later `xlongrel()` would use as an index into `lrtab[]` - refused when
  it would.
- `lconst()` shifts a long `>>` by the count's high word and `<<` by its
  low word, and with that word 0 both jump into the middle of an
  instruction - refused (the fuzzer found the original crashing or
  looping there).
- `cexpr()`'s `T` for an ITOC tests the type of the node at address 0,
  which is `crt0`'s data word 4 - never INT, so never a `cbw`.
- `printf`'s `%c` of 0 writes nothing (settled with a program built by
  the real toolchain under the emulator); a zero is printed unsigned.
- A STRASG's degree is never set by `getree()`: the original's trace
  shows whatever word the block held before. The only place
  uninitialized memory shows (plan question 5.3), and only in a trace.
- `fpeintr()` is installed once; v7's kernel resets a caught signal, so
  a second floating overflow kills `c1` and leaves its `.s` cut to whole
  512-byte buffers. `mutosemu.py` now delivers signals (`kill()` of the
  process itself, as `libc.a` raises SIGFPE), which settled it.

### Step D: breadth

`tests/realbin/c1fuzz.py` runs random programs through `mutos_cpp`, the
emulated real `c0` and then both `c1`s, at depth 4 by default. Its
findings, all fixed in the port: the `itod` bytes above; the `lconst()`
shifts and `xlongrel()`'s stale index (refusals); and last `libc.a`'s
`aldiv`, through which `lconst()` folds a long `/`. `0x7fffffffL /
0177777` folds to -65535 in the original: `aldiv`'s short path is
taken when the divisor's high word equals the low word's sign extension
- with the sign word -1 negated to 1 first, so a divisor of 0x18000 to
0x1ffff is divided by its low word alone and a negative one-word divisor
goes the long way -, and the long way does sixteen shift-and-subtract
steps (enough when the divisor has a high word) and clears the
quotient's high word. `alrem` has the same long way. Both are
re-enacted on 16-bit words in `c1lib.c`; `c1fuzz.py --gen lconst`
(long constants at the edges of those paths) found the old port
different on 232 of 300 programs, the new one on none.

The port's refusals are checked too: what it wrote before refusing must
be what the original wrote, and where the original does not finish
(jumped into data, looping), the port must have refused - every such
case so far was a `lconst()` shift. One run showed that a jump into an
instruction can also change what the original still holds in its stdio
buffer (its first byte became a NUL, and the run ended in "Arg count"),
so after that refusal only what the original had written out is
compared.

The corpus at the end (2026-10-14, the final build, depth 4): 6,000
programs of `c1fuzz.py`'s own generator (seeds 1 to 6), 1,500 of
`fuzz_c.py`'s, 1,000 of long constants, 500 more through an ASan/UBSan
build - no difference; 694 + 59 refusals, each checked against what the
original wrote, and 16 programs on which the original does not finish
(all refused by the port). The ASan/UBSan build is clean on every golden
at every depth as well.

### The originals' bugs, collected

Everything above that is a bug of the original - in `c1`, in the
`libc.a` routines it and `as` link, and the earlier findings about `as`
and `c0` - is listed in `docs/MUTOS_ORIGINAL_BUGS.md` (2026-10-14, a rule
since: `CLAUDE.md`'s Workflow Guideline 9), each with a minimal trigger
where one is known. Writing the triggers made two of them sharper than the
fuzzer had: `lconst()`'s right shift takes the count's high word, so the
original `c1` cannot fold `L >> n` for any constant count (`0x12345678L
>> 4` stops it at a wild address, `100000L >> 1` ends in "Missing temp
file"), and `itod`'s stray bytes change values, not only constant sizes
(`double d = 1001;` is `.double 1.00100001525902189e+03`).

### Step E: the switch

`mutos_c1` is built from `c1port/` by `src/mutos_cc/Makefile`;
`c1_gen.c`, `c1_gen.h`, `c1_main.c`, `c1_stream.c`, `c1_stream.h` and
`c1port/Makefile` are deleted. `invalid_goldens.txt` gives `p19_open3`
228 lines (the port writes the statement's valid start - the product,
the unsigned loaded into AX - and refuses at the register name, where
`c1_gen.c` refused at the statement); `c1_errors.txt` has `round14.log`'s
messages for `p56_fltinf9` and `p57_fltstk8`. `run_goldens.sh` got a
category 10 - `mutos_c1` on the `.1`/`.2` goldens of a file `mutos_c0`
refuses: all eight remaining kernel files byte-exact.

`fuzz_c.py`'s default oracle is the emulated original: `mutos_c0`'s and
`mutos_c1`'s output must be the real `c0`'s and `c1`'s byte for byte,
and a program wrong or unexecutable exactly as the real compiler's
output is counted apart, not as a failure. Its first runs showed
`x86sim.py` stopping on 7 of 40 programs: the port branches on the flags
of `add`, `sar`, `test` (the real compiler's code), where `c1_gen.c`
always compared first. `x86sim.py` now models ZF, SF, OF and CF as the
8086 sets them (OF unknown after a shift by more than one, all flags
after `imul`/`idiv`/a call), with the same result as before on every
golden; the next 200 programs were all correct.

The larger runs then showed what the oracle is for. In 14 of 4,000
programs `mutos_c0`'s `.1` differed from the real `c0`'s: it folded `!`,
`&&` and `||` of constants, which v7's `fold()` (c01.c) does not - the
real `c0` writes `CON 1 / EXCLA` for `!(12 >> 3)` and `CON 4 / CON 0 /
LOGOR` for `4 || 0`, leaving them to `c1`'s `optim()`. Semantically the
same, so the semantic check alone had never noticed. Fixed; the next
5,000 programs had no `c0` difference.

And about 0.9% of the programs come out wrong - identically - from the
real compiler and from `mutos_c1`: the original's code tables keep
PDP-11 assumptions. On the PDP-11 `com` and `mov` set the condition
codes; on the 8086 `not` and `mov` set no flags. So `s = (~a[k][j] ||
n++);` is `... add di,si / mov di,(di) / not di / bne L`, the branch
taken on the flags of the `add` (`n++` lost), and `y = (!y >= 0);`
branches after `mov di,*1.` on the flags of the `cmp _y,*0` before it;
after an `imul` (flags undefined) the checker cannot even tell. Also
`(u = 4, x) * 0` drops the assignment (`acommute()` returns the 0 of
`e * 0` or `e & 0` without looking for side effects - v7's own code,
c12.c). `fuzz_c.py` counts such a program apart ("as the
real compiler"), since `mutos_c1` must reproduce it; `x86sim.py` finds
it because `not` and `mov` leave its flags alone, as on the 8086.

## The port of `c0` (2026-10-14, 2026-10-18)

`STATUS.md`'s "Next up" item 2 - `mutos_c0` refused eight of the nine
`11_kernel` files - by the method of the `c1` port (`docs/C1_PORT_PLAN.md`,
section 7). The port was written in one session (2026-10-14) and left
uncommitted, its plan already saying "done"; the next session (2026-10-18)
built it in, checked it, corrected one premise and switched to it.
`docs/C0_PORT_PLAN.md` is the summary; this is how it went and what the
binary held.

### `c0` is v7's `c0`

The stripped binary (`mutos/mutos_bin/c0.golden.base64.txt`, 0411, 23,168 bytes
of text) is `crt0`, then 73 functions in v7's source order - `c00.c` to
`c04.c`, v7's 72 and `werror()`, which nothing calls - then `libc.a` from
text 4a1e (`tests/realbin/c0map.txt`, `c0dis.py`). 60 functions do what
v7's do; the deltas are local: `build()`'s char rules (a relational with a
small constant against a char makes the constant a char; `+ - * / %`
convert a char operand with ITOC first; no `t==CHAR -> INT`), the
five-bit conversion codes of a 5x5 `cvtab[]` and two pseudo conversions
(char to floating and back, resolved by `convert()`), `lintyp()`'s five
classes, the function header (`PROG EVEN RLABEL`, `SETREG` first,
`regvar` 4, `STAUTO` -4, `RETRN` with the function's type), `goodreg()`
writing a `SETREG` per register and giving none to a char, and
`getype()`'s rule that a parameter list belongs only right after the
declarator's name. The data are v7's with `HSHSIZ` 500 and `opdope[]`'s
EXCLA taking LWORD.

### A memory image, not host structures

The `c1` port keeps host structures with the original's field offsets.
`c0` could not be ported that way: it lays its structures over one
another (a `struct hshtab` built for a cast is a tree node with op
ETYPE, the tree node `funcblk` is initialized as a symbol, a parameter
list is linked through the symbols' `hoffset`), and in its error paths it
reads fields of a null tree. So the port runs on an image of the
original's 64K data segment: the binary's initialized data at address 0
(`c0data.c`, generated by `c0tables.py --c`), every global at its
address, the heap from the original's break in the original's block
sizes, 16-bit pointers, and the locals whose address the original passes
on in a stack area at the top. What the image does not model -
`libc.a`'s stdio state - is refused when touched.

### Checked by plain comparison

`c0` has no traces and needs none: its output is two files, its messages
and its exit status. `c0cmp.py` compares them with the emulated
original's on every `.i` golden (137, all identical, also with an
ASan/UBSan build), `c0fuzz.py` on random programs - its own
declaration-heavy generator, `c1fuzz.py`'s and `fuzz_c.py`'s, each
optionally mutated at the token level for the error paths. A refusal
must have written a prefix of the original's output, and where the
original does not finish, the port must have refused. `mutosemu.py` got
an `eof_limit` for the second case: the original reads past the end of
its input for ever in three places (C0-02), one system call per read.

### The emulator was an 80386

The first port refused a constant shifted by a count of 32 or more, with
the reason "the 8086 and the V30 differ". They do not. The V20/V30
manual's page for every shift and rotate by CL says "temp <- CL, while
temp != 0": the V30 shifts by all of CL, as the 8086 does (the AP-186 note: the
80186 ANDs the count with 1FH, "the 8086 does not do this"). It was the
emulator that differed: Unicorn executes x86 code as an 80386, which
masks. So the original `c0` folded `1 << 40` to 256 under the emulator
and folds it to 0 on the hardware, and the port's refusal rested on the
oracle's error, not the hardware's behaviour.

`mutosemu.py` now does the 8086's shift: every D2/D3 opcode byte in the
text gets a code hook (one inside another instruction never fires),
except a shift right after `mov cx,<n>`/`mov cl,<n>` with n < 32 that no
relative jump or call targets and no word of the text or data equals
(a jump table) - which drops the hooks that fired some 20,000 times per
kernel file to about 3,300 calls. The hook does nothing below CL = 32;
from there it does the shift bit by bit for a register operand (and
stops the run, not modelled, for a memory operand). Checked against
closed forms for all seven operations, both widths and 3,000 random
cases, and by a run in which the instruction must not execute twice
(`rol` by 33); `check_real.py goldens` gives the same results as
before, and so do `c1trees.py --depth 4` and a 300-program `c1fuzz.py`
run. The port now folds as the 8086 does (`shl16()`, `shr16()`,
`sar16()` in `c01.c`, as `c1port/c1.h` already had), and the 56 programs
of the first 2,000 that it had refused are identical.

The same reading found a second difference. The 8086 (AP-186: "whenever
the absolute value of the quotient is greater than 7FFFH") and the V30
(its manual: the minimum negative quotient is -32,767) raise a divide
error for a quotient of -32768; the 80186 and the 80386 do not. So
`fold()` of `-32768 / 1` (and `% 1`) faults on the hardware and gave
-32768 under the emulator. `mutosemu.py` hooks the `idiv`s too (all but
`cwd` / `mov cx,<n>` / `idiv cx` with |n| >= 2, the hash's) and stops
the run with a divide error for that quotient; both ports refuse there
(C0-01, `c1port/c1.h`'s `div16()`/`rem16()`).

### The originals' bugs

Every refusal and every quirk the port keeps on purpose is a bug of the
original, now in `docs/MUTOS_ORIGINAL_BUGS.md` with a minimal trigger
each (C0-02 .. C0-12; C0-01 updated). Two were sharper than expected:
63 `char`/`int` pairs and a `char` in one structure (127 members, 63
alignment holes, which `decl1()` adds to the member list without counting
them) overrun `strdec()`'s `mems[]` and its frame - the original prints
"Too many structure members", then " redeclared", "Illegal storage
class" and `main()`'s "Arg count", and exits with status 1; and whether a
redefined enum tag is reported depends on the storage class of its first
declaration, because the enum's size is whatever the register holding
`elsize` kept from the caller.

### The switch

`src/mutos_cc/Makefile` builds `mutos_c0` from `c0port/`; `c0_lex.c`,
`c0_diag.c`, `c0_outcode.c`, `c0_sym.c`, `c0_parser.c`, `c0_main.c`, their
headers and `mutos_cc.h` - 8,189 lines - are deleted (the port: 4,954,
the generated `c0data.c` included). `run_goldens.sh` reports a
`mutos_c0` refusal (exit status 2) as category 3 and any other failure as
a mismatch, since the real `c0` wrote every golden; categories 3 and 10
are empty, `make test` has 121 files byte-exact at all four stages, all
nine kernel files among them. `make check-realbin` adds `c0data.c`'s
check, `c0cmp.py goldens` and two `c0fuzz.py` runs. `fuzz_c.py` accepts
the port's refusals and checks that it rejects only what the real `c0`
rejects. `dump_temp.py` already had a shape for every opcode the original
can write (all 264 golden files decode).

The final build against the final emulator: 5,800 `c0fuzz.py` programs
(all five generator settings) with 5,723 identical, 22 refusals and 55
runs of the original that do not finish - every refusal checked, no
difference -, 1,000 through an ASan/UBSan build, and 400 in `make
check-realbin`; `make fuzz` 500 programs, none wrong or bad. Before the
division hook the same campaign had run on 11,800 programs, also without
a difference; `c1fuzz.py --gen lconst` afterwards met the new divide
error once (its real `c0` folding `-32768 / 1`).

## The other originals as oracles (2026-10-20)

Planning the `mutos_cc` driver - where `crt0.o` and `libc.a` come from -
meant asking the original `cc` and `ld` first, and the answers changed
the plan (`docs/TOOLCHAIN_PLAN.md`). All of it was run under
`tests/realbin/mutosemu.py`; `cc` with a scratch harness (not yet in the
tree, step 0 of the plan) that fakes `fork`/`exece`/`wait`: at `fork`
the emulator snapshots the process and returns 0 (the child), at the
child's `exece` it records the path and `argv` and resumes the parent as
if the child had exited 0. Every pass `cc` would run is so listed with
its arguments; none actually runs.

### The original `cc` (0407, text 8,026 bytes)

It is v7's `cc` changed, not v7's `cc` (`v7/cc/cc.c`):

- **The link step** is always `/bin/ld -X <startup> [-o out] <files and
  -l options in command-line order> [-lf] -lc`. `cc` names no library
  by path - `-lc` is resolved by `ld`. Startup: `/lib/crt0.o`; `-p`
  `/lib/mcrt0.o`; `-2` `/lib/crt2.o`; `-20` `/lib/crt20.o` and `-l2`
  in place of `-lc`.
- **`-f`** keeps `crt0.o`, runs `/lib/c0f`, `/lib/c1f` and `/bin/asf`
  instead of `c0`, `c1`, `as`, and adds `-lf` before `-lc` (v7:
  `fcrt0.o`, `-lfpsim`). None of these files is in `mutos/mutos_bin/`, nor are
  `mcrt0.o`, `crt2.o`, `crt20.o`, `libf.a`, `lib2.a`.
- **`as` is called as `as -gC -o <name>.o <temp>`** (v7: `as -u`).
- `cpp <file> <temp>` without `-P` for a compile (so the real `cpp` writes
  `# N "file"` lines, see below); `cc -P` runs `cpp <file> <name>.i -P`
  and stops, also with `-S` in either order - the `-P`/`-S` question
  `CLAUDE.md` kept open has the original's answer. `cc -E` runs `cpp
  <file> - -E`. `-O` runs `/lib/c2 <temp5> <temp3>` between `c1` and
  `as`. Temporary files: `/tmp/ctm<n><pid>` from `mktemp`.
- Unknown options (`-i`, `-n`, `-s`, `-x`, `-d`, `-v`, ...) go to `ld` in
  their place, as in v7.
- **`-o` with a `.c` or `.o` name** is not refused (v7: "Would overwrite",
  exit status 8): the name is also taken as an input file, and the output
  is the name without suffix and directory - `cc -o hello.c x.o` compiles
  `hello.c` and links `ld -X /lib/crt0.o -o hello hello.o x.o -lc`; `cc
  -o dir/p.o x.o` links `-o p dir/p.o x.o`. Whether that is meant is open
  (`docs/MUTOS_ORIGINAL_BUGS.md`, "Suspect").
- Its data has messages v7's has not ("Executing cpp...", "Assembler %s
  ...", "Loader...", "Can't find %s", "Try again", "Fatal error in %s");
  what switches them on is to be read in the binary.

### The original `ld`

- **`-lc` is `/lib/libc.a`, then `/usr/lib/libc.a`** (v7's
  `/usr/lib/libxxx` name with `filname+4` tried first), never the
  current directory - checked with a real `libc.a` at all three places.
  `mutos_ld` looks in `./` first and never in `/lib`.
- **`-r` and `-d` are refused**: `ld: -r and -d flags not supported`,
  exit status 4. `mutos_ld` implements both (kept as an extension, see
  the plan).
- `libc.a`'s `__.SYMDEF` carries 1989-01-31 20:41:17 UTC (602282477). A
  `libc.a` decoded from its base64 text has a new modification time, so
  `mutos_ld` warns `out of date (warning)` on every link and scans the
  archive linearly; on 14 compiled goldens linked both ways the output
  was the same, only the warning differs. The planned `mutos_root/` sets
  the decoded file's time to the table's.

### The original `as`

- **Options**: it reads them letter by letter (`-gCe` is g, C, e). It
  knows `-o`, `-e` (only external symbols in the symbol table), `-g`,
  `-C` and `-l` (no visible effect on the probes); every other letter
  gives `Unknown option X ignored.` - the manual's `-L` (known since
  2026-09-28), and also its `-W`, `-D` and `-T`. `mutos_as` rejects
  `-gC` with its usage message, which makes the driver's first `as`
  call fail.
- **Its mnemonic table** (read from the data segment) has the 8086 set in
  this project's spelling and the whole 8087 set (`fadds`, `fsqrt`,
  `f16add`, ...), but not `esc`/`escb`, `lods`/`stos` (it has
  `lodb`/`lodw`/`stob`/`stow`), `scas`/`scasb` (`scab`/`scaw`), `movsw`,
  `inb`/`outb` (`in`/`inw`, `out`/`outw`) or `bloss`, and no 80186
  mnemonic. An identifier it does not know at the start of a statement
  is an expression: `pusha`, `enter`, `insw` each assemble, without a
  message, to a word referring to an undefined external of that name
  (AS-02, now for any such word).
- It has "insert" files (`cannot open insert file %s`) and a yacc parser
  (`yacc stack overflow`).

### The original `c2`

It runs under the emulator (`mutosemu.py c2 in.s out.s`), and on the
nine `tests/mutos_cc/11_kernel` `.s` goldens - the real `c1`'s output for
those kernel files - it gives `tests/mutos_as/kernel_opt/`'s `delay.s`,
`prim.s`, `mem.s`, `pipe.s`, `nami.s`, `fio.s`, `v24.s`, `tty.s` and
`amx.s` byte for byte: the kernel's optimized sources are its output,
which makes nine real-hardware goldens for a port. Its counters ("%d
mov/push converted to push", "%d ors -> tests", "%d long branches to
short", ...) are 8086 transformations; there is nothing for the 80186 or
the V30.

### The original `cpp`

`@(#)cpp.c 1.6 12/12/86` with `yylex.c 1.3`, Reiser's `cpp` (the
functions of `v7/cpp/cpp.c`, `yylex.c` and `cpy.y`, one more:
`savestr`), the only original with its symbol table (267 symbols).
Without `-P` it writes `# 1 "e.c"` / `# 1 "./inc.h"` / `# 2 "e.c"`, and
the real `c0` uses them: for a file with an `#include` before an error,
the original pipeline says `e.c:3: y undefined; func. main`, `mutos_cpp`
and `mutos_c0` say `4: y undefined; func. main` - a wrong line and no
file name. Its default include directory is `/usr/include`.

## Step 0 of the plan: the infrastructure (2026-10-20)

Step 0 of `docs/TOOLCHAIN_PLAN.md`: the emulator serves what the
original `ld` and `cc` ask for, the tracer for `cc` joins
`tests/realbin/`, the MUTOS root is built, `mutos_as` takes `-gC`.

### The system calls, from `libc.a`'s stubs

The registers each call uses were read from `libc.a`'s own stubs (the
originals call nothing else):

| Call | Number | Stub | In | Out |
|---|---|---|---|---|
| `fork` | 2 | `fork.o` | - | AX: the other process's number; BX: 0 in the child, else the parent (the stub returns 0 in the child and stores AX in `_par_uid`) |
| `wait` | 7 | `wait.o` | - | AX: the child; BX: its status word (exit status << 8, or the signal), stored through the argument if not NULL |
| `link` | 9 | `sys2a` | BX, CX: the names | - |
| `chmod` | 15 | `sys2a` | BX: name, CX: mode | - |
| `stat`, `fstat` | 18, 28 | `sys2a` | BX: name or fd, CX: buffer | v7's 30-byte `struct stat` (`tests/mutos_cpp/h/stat.h`), its longs high word first |
| `exece` | 59 | `execve.o` (`execv`, `execl` load the same) | BX: path, CX: argv, SI: envp | only on failure |
| `umask` | 60 | `sys1a` | BX: mask | AX: the old one |
| `time` | 13 | `time.o` | - | AX: high word, BX: low word (not served: nothing asked for it) |

`mutosemu.py` now serves them. `fork`/`exece`/`wait` are faked: one
process runs at a time - `fork` saves the parent (registers, the
segment it can change, its open files, `brk`, signals, `umask`) and goes
on as the child; at the child's `exece` an `on_exec` hook says what the
program would have done (by default only whether the file exists,
ENOENT if not), at its `exit` or after the `exece` the parent is
restored and its `fork` returns. A parent that waits at once - as `cc`
does - cannot tell. `stat`/`fstat` fill the structure from the host's.

### The original `cc`, traced

`tests/realbin/cctrace.py` runs `cc` and records each `exece` with its
`argv`, in order with what is written to stdout and stderr, and the exit
status. With `--run` every pass runs too, as an emulated a.out from a
MUTOS root of the originals (`oracle_root()`: the seven originals as
`lib/cpp` ... `bin/cc`, `crt0.o`, `libc.a` at its `__.SYMDEF` time,
`tmp/`), so the whole original chain runs on the host. Against the
goldens it made on the hardware (`cctrace.py goldens`):

- `cc -S x.c` from inside each corpus directory, as the corpus was made:
  132/132 `.s` goldens, and the messages: where `c1` printed some -
  `c1_errors.txt` and the round logs, which are the hardware's own
  transcripts of those `make` runs (`*** Error code 1`) - exactly those
  lines, on stderr, and exit status 1; elsewhere none and 0;
- `cc -P x.c`: 132/132 `.i` goldens, `cpp` the only pass;
- `cc -O -S x.c` on the nine `11_kernel` sources: 9/9 the optimized
  kernel sources of `tests/mutos_as/kernel_opt/`, `c2` the last pass.

What the traces show besides (the port of `cc`, step 3, is to show the
same):

- A pass that is not there: `cc -f -c x.c` runs `/lib/cpp`, then tries
  `/lib/c0f` and prints `Can't find /lib/c0f` on stdout, exit status 1.
- With several sources `cc` prints `x.c:` on stdout before each one's
  passes (`cc -c a.c b.c`).
- `cc -o wc wc.c` links and then removes `wc.o`, as v7's `cc` does for
  a single source.
- The temporary files are `/tmp/ctm<k>` and `mktemp`'s six digits of the
  process number (`ctm4` the `cpp` output, `ctm1`/`ctm2` `c0`'s, `ctm5`
  `c1`'s before `c2`, `ctm3` the assembler input).

### The original `ld`, to the end

With `fstat`, `link`, `chmod` and `umask` served, the original `ld`
leaves its output (written to `/tmp/lda<pid>`, then linked to the
output name). Fourteen compiled goldens (`10_integ`, `08_float`'s
`01_floatbas`/`02_dblconv`, `04_funcs`), assembled by `mutos_as` and
linked `-X` with `crt0.o` and `-lc`, against `mutos_ld` with the same
files:

- five byte for byte the same (the two `08_float` programs among them,
  with much of `libc.a`);
- nine not, all for one reason: **the original appends 6 bytes to the
  text - three `jmp $` (`eb fe`) - whatever its length; `mutos_ld`
  rounds the text up to a multiple of 8** (with the same filler). Where
  the text came to 2 mod 8 the two agree. Everything else differs only
  by the shift that follows: every data and BSS address in the text and
  in the symbol table moves by the difference (checked word by word).
  `mutos_ld`'s rule came from the `myhello` golden - 3,498 bytes of
  text, 3,504 in its header - which fits both rules; `idhello`'s, whose
  64-byte rounding left only 6 bytes of `eb fe` before the zeros, fits
  only the original's. Six bytes is the 8086's instruction queue, which
  may be why. For the port of `ld` (step 2).
- `libc.a`'s time: with the archive newer than the time in its
  `__.SYMDEF` the original says `ld:/lib/libc.a(__.SYMDEF): out of date
  (warning)` and links all the same (the same output here); at exactly
  that time (602282477) it says nothing; a second later it warns again.
  So `mutos_root/lib/libc.a` carries that time, and both `ld`s link
  through the root without the warning (`tests/mutos_root/check_root.py`).

### The MUTOS root

`scripts/mutos_root.sh` (run by `make`) fills `mutos_root/` as decision
3 lists it: `crt0.o` and `libc.a` decoded (the time set with `TZ=UTC0
touch -t 198901312041.17`, POSIX), the passes and tools as symbolic
links into `src/` - relative, so that they survive a move of the tree -,
`usr/lib/` and `usr/include/` empty. A link to a tool not built yet
(`mutos_c2`, `mutos_cc`) dangles; through it the driver would print
`Can't find`, as on a MUTOS system without the file. `src/h/mutos_root.h`
is the lookup (header only: `mutos_root()`, `mutos_path()`), its
default `MUTOS_ROOT_DEFAULT` passed by every Makefile; no tool uses it
yet - the ports of `cpp`, `ld` and `cc` will.

### `mutos_as -gC`

`mutos_as` takes `-g` and `-C`, alone or together (`-gC`, letter by
letter as the original reads them, with its own `-v` and `-W`), and
ignores them; the object is the same. Two more differences from the
original surfaced on the way, for the driver (step 3) and the fuzzer
(step 5): `mutos_as` writes a summary line (`x.s: text=... -> x.o`) to
stderr on every run, the original nothing; and it makes an object
without undefined symbols executable (mode 0755), where the original
leaves it as `creat` made it (0666 less the umask - checked under the
emulator, which now serves `chmod` and applies the umask).

## The port of `cpp` (2026-10-22)

Step 1 of `docs/TOOLCHAIN_PLAN.md`: `mutos_cpp`, until then a re-implementation
of the observable behaviour, becomes a port of the original `cpp`, by the
method of the `c0` and `c1` ports. `src/mutos_cpp/README.md` has the result;
this is how it went and what the binary held.

### `cpp` is v7's `cpp`, version 1.6

The binary (0411, text 14,080 bytes) is the only original that kept its
symbol table: 267 symbols name every function and every variable
(`tests/realbin/cpptables.py --symbols`). `cpp.o` is v7's `cpp.c` - its 23
functions in source order and one new, `savestr()` - and `cpy.o` is
`yylex()`, `tobinary()` and yacc's `yyparse()`, then `libc.a` from text
26c6, every function of it matched to `libc.a`'s objects. Its SCCS strings
say `cpp.c 1.6 12/12/86` and `yylex.c 1.3 12/12/86`; the `v7/cpp` in the
tree is close to it (it has `sayline()`, `ppsym()`, the predefined names'
table). `tests/realbin/cppmap.txt` lists every function, how it compares
with v7, and what the binary does differently.

Every function was read instruction by instruction beside v7's source.
15 of the 27 do what v7's do, 11 have local deltas, `savestr()` is new.
The parameters: `BUFSIZ` 512, a string space of
32000 bytes (v7: 12000), a symbol table of 1000 entries (v7: 400), the
scanning buffer 128 bytes into its array (v7: 8), a name significant to 128
characters (`slookup()`, v7: 8), `COFF` 0 - and the 8086 compiler's chars
are signed, so a byte 0200..0377 indexes the tables below their start. The
deltas: `$` is an identifier character; `mutos` the one predefined name;
"missing endif" at the end of the input; `subst()` keeps the line count of
a macro call across lines (lineno back to the call's line, the actuals'
linefeeds pushed back with the expansion - an actual's linefeeds where it
is pushed first, blanks for them where it is pushed again, the rest in
front); an escaped linefeed in a `#define` body writes a linefeed;
`#line` takes the quoted file name (`savestr()`); no expansion between `<`
and `>`; input from stdin has the directory `.`; `lookup()` enters a name
only for `enterf` 1; `yylex()` clears `passcom` while it reads;
`tobinary()` has the hexadecimal digits right; a long comment split under
`-C` writes its closing `*/` only outside a false `#if`.

### A bug of the compiler, in the binary

`yylex()`'s escaped character constant reads `inp[2]` for the test `<= '9'`
but a different pointer for `>= '0'` and for the octal conversion: the
compiled code had `inp` in DX, loaded `newp` into DX to look at the closing
quote, then reloaded DL alone with `inp[2]` in the loop over the escape
table, and took DX for `inp` again. So `'\101'` converts whatever stands
two bytes past `(newp & 0xff00) | '1'` - a byte of the scanning buffer's
page. Under the emulator `#if '\101' == 65` is false and `#if '\0' == 0`
says "Illegal number" with text from elsewhere in the buffer. Found by
reading - the disassembly did not match the source line by line -, then
run; the port computes the same address (CPP-01). It is a reminder that
the binary, not the v7 source, is the specification: a port that followed
the source here would differ.

### A memory image, with one frame in it

As for `c0` (`docs/C0_PORT_PLAN.md`, section 2), the port runs on an image
of the original's 64K data segment - the binary's data at address 0
(`cppdata.c`, generated), every global at its symbol's address, 16-bit
pointers and ints -, because `cpp` is all char pointers into its own
buffers and runs past its arrays into its neighbours: a ninth `-I`'s end
mark is `pflag` (CPP-03), `yyv[150]` is `errno` (CPP-04), the linefeeds of a
call pushed below the buffer land on `ptrtab` (CPP-09). libc.a's stdio
state, crt0's words and the stack are not modelled; an access there is
refused. The four local arrays whose addresses the original passes on
(`doincl()`'s `filname[]`, `dodef()`'s `formtxt[]`, `stsym()`'s `buf[]`,
`subst()`'s `acttxt[]`) live in a stack area of the image, undefined until
written: running past one, or reading a byte of it not written in that
activation, is refused - the original reads or overwrites its own frame
there.

The first runs showed that one of these is better modelled than refused:
`subst()` copies an actual into `acttxt[512]` and says "actuals too long"
only after the copy, and with a few bytes too many the original does not
crash - `f(<520 x's>)` with `#define f(a) [a]` gives `[xxxxxxxx]`: the text
fills `actflg[]`, the actual's first flag is cleared after the copy, and
the push-back stops at it. So `subst()`'s whole frame is in the image at
the original's offsets (`acttxt[]` at bp-0x266, `actflg[]`, `actual[]`,
`params`, `vp`, the caller's saved SI and DI - which `slookup()` does not
use again), every local read and written where the binary reads and
writes it; only reaching the saved BP is refused (CPP-05). A byte 0376 in
a macro body - the formal marker - then also needs no refusal: the byte
before it indexes `actual[]` and `actflg[]` wherever that lands in the
frame, as in the original.

Then a fuzz case showed that the frame's address matters too: an overrun
that ends in the middle of an `actual[]` pointer leaves the pointer's high
byte - the stack's, `0xfd71` under the emulator, pointing into `acttxt[]`
itself -, and the port, with its frame elsewhere, read other text. So the
port keeps the original's stack pointer: it starts below the argument
words, which `cpp_init()` lays out as `mutosemu.py` does (`argv[0]` is
`cpp`, as the original `cc` names it), and every ported function moves it
as the original's prologue does - the arguments, the return address, BP,
DI and SI, its locals (`sub sp,N`, or `chkstk`'s N+2). The four frames
with modelled arrays are where the original's are; the case and 25 more
through every path into `subst()` (text, a directive's name, `#include`,
`#if`, `#line`) with several command lines are identical. On the hardware
the stack depends on how the kernel lays out the arguments and the
environment, for the original as for the port.

### Checked by plain comparison

`cpp` has no traces and needs none: its output, its messages and its exit
status are everything. `tests/realbin/cppcmp.py` runs both on the same
command line in the same directory; `goldens` takes the source of every
one of the 137 `.i` goldens with `-P` (and the original's output against
the golden), without `-P`, and into an output file: 411/411 identical from
the first complete build. `tests/realbin/cppfuzz.py` generates programs for
every part of the preprocessor, with random options, a MUTOS root with
`/usr/include` for `<...>` and absolute names, mutated programs for the
error paths, and programs at the limits (the string space, the symbol
table, pushback, the yacc stack, long tokens).

Besides the frame's address, what the fuzzing found was in the port's
machine and in the tools, not in the reading of the binary: the default
directory was not marked as a MUTOS path, so `<sys/t.h>` was looked for
on the host (fixed in `cpp_init()`); and the emulator lost the end of an
output file when the original crashed - its host files are buffered and
were closed only after `exit()` -, so where the port refused, its output
looked longer than the original's (fixed in `mutosemu.py`, found once
`cppcmp.py` checked a refusal's prefix also where the original does not
finish). Two things it needed in the comparison: v7's documented
endless expansions (`#define a <b` / `#define b >a`) - both runs are
stopped by limits (1 MB of output, 40M instructions for the original,
5 s for the port) and must agree as far as the shorter one goes -, and
originals that are merely slow (a recursion that stops at `maclvl` 1000
after much output) - the original gets 25 times the instruction limit
before a difference is declared. With the final port and tools, 2,000
programs (1,000 generated, 1,000 more with half of them mutated) gave
no difference: 1,802 identical, 33 refused by the port, 130 on which the
original does not finish - its stack overwritten, an `idiv` fault - and
the port refused with the original's output up to there, 35 endless in
both.

### The switch

`src/mutos_cpp/` now holds `cpp.h`, `cpp.c`, `cpy.c`, `cpplib.c`,
`cppdata.c` (generated) and `main.c` - 3,393 lines, 248 of them the
generated data; the re-implementation's `util.c`, `source.c`, `macro.c`,
`ifexpr.c`, `directive.c`, `scan.c`, `main.c` and `mutos_cpp.h` (1,818
lines) are deleted. `make test` is unchanged line for line; `make
check-realbin` adds `cppdata.c`'s check, `cppcmp.py goldens` and two
`cppfuzz.py` runs. The paths: the default directory is looked up under
the MUTOS root, as decision 4 says; an absolute `#include` name in a source
is a MUTOS path too, and so is every file found through either; names
from the command line stay the host's.

## The port of `ld` (2026-10-22)

Step 2 of `docs/TOOLCHAIN_PLAN.md`: `mutos_ld`, until then a port of v7's `ld.c`
with the MUTOS deltas as they were known (`mutos_ld.c`), becomes a port of the
original `ld`, by the method of the `c0`, `c1` and `cpp` ports.
`src/mutos_ld/README.md` has the result; this is how it went and what the binary
held. The same session began with the project owner's confirmation of the path rule
the port of `cpp` had set: paths of the MUTOS file system under `$MUTOS_ROOT`, names
from the command line the host's.

### `ld` is v7's `ld`

The binary (0411, text 12,480 bytes) is stripped, so the map
(`tests/realbin/ldmap.txt`) came from the strings each function passes, the calls it
makes and its position: `crt0`, then `ld.o` - v7's `ld.c`, its 37 functions in
source order, and one new after `load2td()`, `bytrel()` -, then libc.a from text 20c0
(`printf`, `_doprnt`, `atoi`, `mktemp`, `ldiv`, stdio, the system calls). Its data
addresses were read off the code: v7's globals in v7's order, `rflag`, `arflag` and
`dflag` gone, `liblist[]` at 2a3c, `symtab[1103]` at 2e48, the five output buffers at
8310. Every function was read instruction by instruction beside v7's source; 21 do
what v7's do, 16 have local deltas, `bytrel()` is new. The deltas:

- **Relocation.** A relocation word's bit 15 marks a word that starts at the next
  byte of the file - an 8086 operand after an odd number of opcode bytes. v7's
  `t += ...` became `bytrel(t, rel, r, creloc)`: for such a word it adds `rel`'s low
  byte to `t`'s high byte, keeps `rel` and the carry in three statics (data 003a),
  and the next call adds `rel`'s high byte and the carry to the next word's low byte
  before it relocates that word itself. Bit 0 stays pc-relative (minus `creloc`).
- **Segment-local values.** `readhdr()` sets `cdrel` and `cbrel` to 0 where v7 set
  them to minus the preceding segments' sizes: a data or BSS symbol, and a data or
  BSS relocation's base, is an offset in its own segment.
- **Types as words.** Every test of a symbol's type (`== EXTERN+UNDEF`, the switch
  in `middle()` and `symreloc()`) compares the word of the type byte and the spare
  byte; `enter()` copies both. A spare byte other than 0 makes a symbol "default".
- **The text's end.** `middle()` adds 6 to the text size and `finishout()` writes
  three words 0xfeeb - `eb fe`, `jmp $`, three times - after the text, before `-i`'s
  64-byte rounding. That is the padding step 0 had found; `mutos_ld.c` had rounded
  to 8, a rule its `myhello` golden could not tell from this one.
- **No `-r` and `-d`.** Both are refused in `main()`'s option switch (exit status 4),
  and all of v7's code for them is gone - but `load2td()` still computes the
  relocation word a relocatable output would carry, bit 15 kept (`r & 0100001`), and
  throws it away.
- **Smaller ones.** `-n` sets the same flag as `-i` (a 0411 output); the entry point
  is the symbol's value (v7: `| 1`); `-lX` tries `/lib/libX.a` first; the output is
  written as `..ldtmp<pid>` in the current directory (`mktemp()` at the start of
  `main()`, `-o` replaces it by the output's own name) and linked to `a.out` at the
  end, after `unlink("a.out")`.

### A memory image, without frames

As for `cpp`, the port runs on an image of the original's data segment (`ld.h`):
the binary's initialized data at address 0 (`lddata.c`, generated by
`tests/realbin/ldtables.py --c`), every global at its address, 16-bit pointers, signed
chars, longs high word first. ld needs it for its overruns: `getfile()` writes a
`-l` name into the string `/usr/lib/libxxxxxxxxxxxxxxx` without a length check, over
the messages and printf formats after it (LD-01); `liblist[256]` has no check, so a
link of more than 256 archive entries writes over `cursym` and `symtab[]` (LD-02);
a 17th `-v` writes past `vnodes[16]` into the page buffers. And `ldrand()` reads a
symbol type through a null pointer - crt0's word 8 (LD-03). The one local whose
address ld passes on, `getfile()`'s `struct stat`, only `fstat()` fills, so unlike
`cpp` and `c0` no frame is in the image. libc.a is
re-enacted where ld uses it: `printf` with the formats read from the image (stdout
in 512-byte blocks, as stdio buffers it), `atoi`, `mktemp` (the host's process
number, as the emulator gives its own), `strncmp`, `ldiv`'s short path for the
table of contents' `asize / 12`.

The paths follow the rule the owner confirmed: the absolute paths the binary has
compiled in - `/lib/libX.a`, `/usr/lib/libX.a`, `/tmp/ldaXXXXXX` - are under the
MUTOS root, which got a `tmp/` for it (`scripts/mutos_root.sh`, decision 3's table);
`a.out`, `..ldtmp<pid>` and the command line's names are relative to the current
directory or the host's.

### Checked by plain comparison

ld has no traces and needs none: its output is the files it leaves, its messages
and its exit status. `tests/realbin/ldcmp.py` runs both on the same command line in
two copies of the same directory with the same MUTOS root and compares all of it -
every file's bytes and mode, the temporary name counted as one. On the 131
assemblable `.s` goldens, twelve command lines each, the port was the original's
from the first complete build: 1,572/1,572. The hand-written cases (91: every
message, the options and their missing arguments, `-l` names of every length,
archives plain, current and out of date, by name and through `-l`, bad and short
files, the tables' limits) and `tests/realbin/ldfuzz.py` (random objects with every
relocation kind and both flag bits, every kind of symbol, real `libc.a` members,
archives, random options, damaged files) found no difference either; what they
found is the original's bugs (LD-01 to LD-08), each turned into a case. An ASan/UBSan
build found one fault of the port's own: `lookup()`'s hash shifted a negative int
left (undefined in C; the 8086's `shl` is defined) - fixed with unsigned arithmetic.

The refusals: an input that is a directory, as for `cpp`; an `lseek()` to a negative
offset - v7's `seek()` takes one and the read after it fails, the emulator refuses
the seek and reads on from where the file was, so neither the hardware nor the
oracle is modelled. That case is not only for damaged archives: `load2()` adds the
text and data sizes sign-extended, so an object of 32K or more of either looks for
its symbol table 64K too early (LD-07) - the original under the emulator says
"Local symbol botch", the port refuses.

### The extension `-r` and `-d`

Decision 5 keeps them, so the port puts v7's code back where the original took it
out, on host flags outside the image, each place marked "EXTENSION". The first
version took v7's code as it is and was wrong: a program linked through `ld -r`
returned 0 where the same program linked at once returned 7, and with `libc.a`
inside the relocatable object it crashed. v7's `middle()` gives data and BSS symbols
addresses after the text, which v7's `readhdr()` takes off again when the object is
linked; MUTOS's `readhdr()` takes off nothing (segment-local values). So under `-r`
the data and BSS origins are 0 (the BSS after `-d`'s commons). A second point came
from v7's own code: a pc-relative reference to an undefined symbol must stay
relative to the object (`t -= creloc`), which in the binary would go through
`bytrel()` - and the original sends an undefined external's word past `bytrel()`
(LD-04). Under `-r` it goes through. With that, `tests/mutos_ld/check_rflag.py`: the
62 programs of the construct corpus linked four ways through a relocatable object
run as when linked at once, 248/248 - two of them by the rule of v7's `-d`, which
defines `_end` in the object, so that the program's second link reports "Multiply
defined" as v7's does. There is no original to compare `-r` with; running the
programs is the check.

## The port of `cc` (2026-10-24)

Step 3 of `docs/TOOLCHAIN_PLAN.md`: `mutos_cc`, missing until then, is a port of
the original `cc`, by the method of the earlier ports. `src/mutos_cc/README.md`
("The port of the real `cc`") has the result; this is how it went and what the
binary held. The same session began with the project owner's confirmation of four
points of the `ld` port: `tmp/` in `mutos_root/` (which `cc` needs too), the
semantics of the `-r` extension (MUTOS's object convention, checked by running
programs), the rename for host file systems without hard links, and the removal of
the unused `make_test_obj.py` and `make_test_archive.py`.

### `cc` is v7's `cc`

The binary (0407, text 8,026 bytes) is stripped and small: `crt0` (the 0407
variant: jumps at 0000 to 0010, the code at 0080), then `cc.o` - v7's `cc.c`, its
ten functions in source order -, then libc.a from text 0fc6, every function of it
matched to libc.a's objects (`fprintf`, `printf`, `setbuf`, `_doprnt`, stdio,
`malloc`, `mktemp`, `strcat`, `strcpy`, the system calls). 0407 is one segment, so
the data's addresses follow the text: `tsa` at 1f64, `kopt[]` at 1f68, the passes'
paths at 1f72, 1f86, 1f9a, 1fae and - new - `passa[]` at 1fc2 for `as`, the BSS
from 22d8 (`tmp0` .. `tmp5`, `outfile`, `ts[]`, `av[]`, `clist[]`, `llist[]`, the
flags), the heap from 2db0 (`tests/realbin/ccmap.txt`). Nine of the ten functions do
what v7's do; `main()` has the deltas:

- **Two new options.** `-a` sets a flag that prints `Executing cpp...`,
  `Executing c0...`, `Executing c1...`, `Executing Optimizer...`, `Assembler as
  ...` and `Loader...` before each pass - the messages the trace of 2026-10-20 had
  seen in the data without knowing what switches them on (an open question of the
  plan). `-K<n>` appends `n` to `kopt[10]` (`"s"`) and gives it to `c1` as its fourth
  argument: `c1`'s option `s<n>`, the frame size from which a function calls
  `chkstk`.
- **`-f`** only sets a flag; before each call `strcpy()` puts `/lib/c0f`,
  `/lib/c1f`, `/bin/asf` into the path arrays, `av[0]` becomes `c0f`, `c1f`, `asf`,
  and the link gets `-lf` before `-lc`. v7's `fcrt0.o`, `-lfpsim` and "-f overwrites
  earlier option" are gone.
- **`-o`**: v7 refuses a `.c` or `.o` name ("Would overwrite"). The binary reads
  such a name again as an argument (`i--`), and also a name starting with `-`, and
  sets `outfile` to -1; the next object put into `llist[]` - `x.o`, or `x.c`'s `x.o` -
  becomes the output's name: `setsuf(t, 0)`, then the `.` cut off. Without one
  `outfile` stays -1 and `ld` gets the string at address ffff (CC-05).
- **The temporary file**: `mktemp("/tmp/ctm0XXXXXX")` and one `creat(tmp0, 0400)`
  where v7 tries `/tmp/ctm0a`, `b`, ... .
- **The calls**: `as -gC -o x.o tmp3` (v7: `as -u`); a failed `c0` unlinks `tmp4`, a
  failed `c1` `tmp1` and `tmp2`; v7's `cunlink()` of `tmp1`, `tmp2`, `tmp4` before
  `as` is gone. A failed `c2` is passed over as in v7 - so `mutos_cc -O` works
  before `mutos_c2` exists, with `Can't find /lib/c2` and the unoptimized output.

`main()`'s option switch is hashed: `c % 5` into a jump table at 02ff, then `c / 5`
compared in each branch - with `div`, unsigned, so a letter 0200..0377 (negative as
a char) falls to the default.

### A memory image, with `main()`'s frame and the heap in it

As for `cpp` and `ld`, the port runs on an image of the original's segment, here
the whole 64K of one: the text at 0 (read only - the original reads it through a
null pointer, CC-06), the data, the BSS, the heap and the stack. `cc` needs it for
its overruns (CC-01 to CC-05): `-K` over the path arrays, `-B` from one into the
next, a long source path past `ts[]` into `av[]`, `ld`'s arguments past `av[]` into
`clist[]` and `llist[]`. Two of them reach beyond the static data:

- `-P` and `-E` store into `ptemp[100]`, `main()`'s local array, without a check;
  the 101st store lands on `pv` itself and the loop that copies `ptemp[]` into
  `cpp`'s arguments then runs up to wherever `pv` points - through `main()`'s
  frame, crt0's words and the argument strings. So `main()`'s frame is in the image
  where the original's is: crt0's words below the arguments, as `mutosemu.py` lays
  them out, the return address, BP, DI, SI, and the locals at BP-6 .. BP-e8 as the
  code addresses them. Every local is read and written in the image, in the
  binary's order where an overrun could make the order matter (`slot()`: the index
  read, the count incremented in memory, then the store).
- `copy()` takes a new block from `malloc()` once `ts[]` is full, and a long name
  runs past the block's end into the next block's header. libc.a's `malloc()` - a
  first-fit ring with its own arena rules, not v7's - is re-enacted on the image,
  every word at the binary's address, so that the original's broken ring is the
  port's (CC-01). Where it leads past the break, the port refuses: what MUTOS has
  there is not known (the emulator gives zeros).

libc.a's stdio is not in the image: `cc` makes stdout unbuffered, and `printf()`
lends it a buffer for the length of a call (`_stbuf()`/`_ftbuf()`), so the port's
printf writes one call's text at once, in blocks of 512, and `putc()` and stderr a
byte at a time - the FILE structures are back where they were after every call.

### Host paths and processes

The plan's path rule needed one addition. `cc` passes its MUTOS paths on: `cpp
x.c /tmp/ctm4...`, `ld -X /lib/crt0.o`. The passes take every name from their
command line as the host's, so `cc` must give them host paths - but `cc` also
passes names from its own command line, which may be absolute host paths (`cc
/home/u/x.c`), and builds paths from both (`-B/usr/new/` + `c0`). So the image marks
every byte that came from the command line, and `strcpy()`, `strcat()` and `copy()`
carry the mark: an absolute name is a MUTOS path - put under the root - when its
`/` is not marked. The passes run as real processes with `MUTOS_ROOT` set to `cc`'s
root. `callsys()` reads the path and the arguments from the image before `fork()`
(the child changes nothing before its `execv()`), so a name the port cannot read
is refused by `cc` itself.

### Checked against the traced original

`cc`'s output is what it runs, so the comparison needs the passes the port runs.
`tests/realbin/cccmp.py` gives the port a MUTOS root whose passes are all
`ccstub.c`: it logs its path and arguments, writes a marker into stdout and stderr
- so that `cc`'s own messages can be placed between the passes, as the emulator's
trace has them -, and ends as a case says (an exit status or a signal). The first
version of the stub left no files, and the mutants showed what that missed: a
port that removed `x.o` after a link of two objects looked like the original. So a
stub that "exits 0" leaves the files the pass would write, and so does the traced
original's `on_exec`. The stub can also hand itself to `cccmp.py --pass`, which
runs the emulated original pass (`run`: a difference is then the driver's) or the
ported tool (`programs`, `goldens`).

From the first complete build the port did what the original does: 172 hand-written
command lines, the corpus with the original passes, the ported chain against the
goldens (`09_amx`'s `cc -O -S` needed a longer CPU limit for the emulated `c2`) and
against the original chain, 5,500 fuzz cases. That was too clean to trust, so
thirteen mutants of the port, each with one small fault, measured the tools. Two
gaps showed. The traced passes left no files (above). And the fuzzer's "long
names" were long base names - more than 14 characters after the last `/` give
`getsuf()` no suffix, so `cc` never copies them: `ts[]` and `malloc()` were hardly
reached. Long paths to short sources reach them, and they found CC-01 - first as
refusals of the port: a name that runs past its `malloc()` block writes two of its
characters into the next block's header, and the next `malloc()` follows them. The
cases at the exact limit (`ts[]` filled to `tsa + 1000`, where the original takes no
new block) now tell the faithful port from a mutant comparing `<=`. Every mutant
that can change what `cc` does is found; the four that are not cannot.

## The port of `c2` (2026-10-25)

Step 4 of `docs/TOOLCHAIN_PLAN.md`: `mutos_c2`, missing until then, is a port of
the original `c2`, by the method of the earlier ports, for the 8086 only (decision
7). `src/mutos_cc/README.md` ("The port of the real `c2`") has the result; this is
how it went and what the binary held.

### `c2` is v7's `c2`, rewritten for the 8086

The binary (0411, text 17,792 bytes, data 1,476, BSS 2,908) is stripped. Its order
is v7's: crt0, then `c20.o` - v7's `c20.c` in source order, `reducelit()` gone -,
then `c21.o` - v7's `c21.c` in source order, with `toofar()` taking `ilen()` and
`adrlen()` in, `shortbr()` in `addsob()`'s place, `convreg()` and `bytereg()` new
after `isreg()`, `source()` and `setcc()` gone, and nine new functions after
`natural()` -, then libc.a from text 3484. Each function was found by the strings it
passes, the calls it makes and its place, and compared with v7's instruction by
instruction (`tests/realbin/c2map.txt`: every function's status - same, delta,
rewritten for the 8086, new - with its deltas; `c2dis.py` disassembles one by name).
The data hold the opcode table (64 entries in the MUTOS assembler's spelling, read
by `c2tables.py --optab`), `revbr[]`, the strings and libc.a's stdio; the BSS
`line[]`, the list's head, the counters, `regs[14][32]`, the opcode hash table, the
stdio buffers and the static buffers of `oplook()`, `refcount()` and `repladdr()`.

What is v7's and what is new:

- **c20.o** is v7's almost unchanged: the opcodes are the 8086's (`jmp` read as
  `br`, the short `j`, `je` .. `jae` read as `br` and the conditional branches,
  `loop` a branch), `ret` ends a block as `br` does, `.bss` stops the deletion of
  unreachable code, a branch redirected to another label takes its code (a target
  that is no `L` label) with its number, `getline()` drops an empty line after a
  line, and `main()`'s loop runs the new passes - `pushopt()` after `rmove()`,
  `indexopt()`, `simplify()` and `shortbr()` before `output()` - with `nreg` set to
  3 for each chunk and lowered by its `|NREG n` lines.
- **c21.o** keeps v7's frame and rewrites what knows the machine: `rmove()` (a jump
  table over the 60 ops), `dest()`, `savereg()`, `dualop()` in the MUTOS operand
  order `op dst,src` (the destination into `regs[13]`, the source into `regs[12]`),
  `findrand()` over all twelve entries, `isreg()` on two characters, `repladdr()`,
  `findcon()`/`compare()`/`setcon()` on `*n.` constants, `redunbr()`, `toofar()`
  measuring the distance in bytes from the instructions' text. `setcc()` is gone,
  so `ccloc` is only ever cleared (C2-04).
- **New**: `pushopt()` with `regmask()` (each node's registers read and written, two
  mask bytes that make the node 16 bytes, then carried back along the branches),
  `renback()`, `renfwd()`, `pinned()` and `renreg()` - a register renamed backwards
  or forwards to remove a `mov` between two, `mov r,x` / `push r` to `push x`,
  `push x` .. `pop r` to `mov r,x` -; `indexopt()` and `addindex()` (`add si,bx`
  before `(si)` gives `(si)(bx)`), `simplify()` (`mov r,*0.` to `sub r,r`, `cmp
  r,*0.` to `test r,r`, `and ax,#255.` to `subb ah,ah`) and `shortbr()`, the long
  branches whose label is near enough made short. With them come the four counters
  the oracle notes of 2026-10-20 had seen: "mov/push converted to push" (never
  incremented: C2-02), "pop/push converted to mov", "ors -> tests" (`rmove()`'s `or
  r,r`) and "long branches to short".

### A memory image, libc.a's stdio in it

As for the other ports, the port runs on an image of the original's data segment:
every global at its address, the nodes in the heap from the original's break (1120),
16-bit pointers, signed chars, little-endian words at any address. `c2` needs it:
`dualop()` copies operands into `regs[]` without a check, `oplook()` the first token
into `tmpop[32]`, `repladdr()` into `rt1[50]` and `rt2[50]` (C2-03) - a long
destination runs over the opcode hash table, `repladdr()`'s copies over libc.a's
buffers into the nodes. Unlike `cc`, whose stdout is unbuffered, `c2` writes through
libc.a's buffered stdio with its buffers in the BSS, so libc.a's stdio - `getc()`,
`ungetc()`, `_filbuf()`, `_flsbuf()`, `printf()` through `_doprnt()`, `fflush()`,
`fclose()`, `freopen()`, `exit()`'s `_cleanup()` - runs on the image as well, the
FILE structures and `_sibuf`/`_sobuf` at their addresses; only the system calls are
the host's.

The first fuzz cases showed one more piece of the segment the image needs: crt0's
words below the data. A node pointer that is null is the "node" at address 0, and
`decref()` of it unlinks that node - it writes the word at 4 (crt0's code segment,
0x1000 under the emulator) into the word at 8, the far pointer every system call
goes through. The first version refused any write there; but the value written is
the value already there, on the hardware as under the emulator, so crt0's words are
memory now, and a system call is refused only when its far pointer has really
changed (`check_farptr()`). The same null node is how C2-06 changes `optab[0]`'s
opcode and how C2-07 links a label before the list's head.

### Checked by plain comparison

The comparison is the earlier ports': `tests/realbin/c2cmp.py` runs both on the same
command line and compares the output, the messages and the exit status;
`c2fuzz.py` feeds them random input. From the first complete build the nine
`11_kernel` outputs were `kernel_opt/`'s, and all 132 `.s` goldens three ways
(`c2 in out`, `c2 - in out` with the statistics, `c2 <in >out`) 396/396 the
original's. The fuzzer has three generators - the real compiler's output for
`c1fuzz.py`'s and `fuzz_c.py`'s programs, through the ported chain, and assembly in
`c1`'s style written to reach every pass (register moves to rename, `push`/`pop`
pairs, `add si,bx` before `(si)`, constants compared, branches near and far, jumps
to jumps, unreachable code, several functions in one file) - and a mutator that
damages either (long operands and first tokens over the fixed buffers, odd bytes,
lines deleted or doubled, branches to undefined labels or to code, empty lines). A
coverage build of the port (gcov) over the goldens and generated cases ran 98 % of
`c20.c`'s lines and 97 % of `c21.c`'s; the assembly generator was extended for the
shapes it had missed (byte instructions, the index patterns, `xchg` with memory, `mov
sp`, shifts of indexed memory), and most of what stays unrun is code the binary has
but cannot reach (`check()`, which nothing calls, a `movb` case after `movb` has
cleared everything).

The damaged input found the original's endless loops. One single line, `mov` without
an operand, keeps the original busy for ever: the destination is empty, every
register's entry is empty at the start, and `dest()` clears the entry it found -
which stays empty and is found again (C2-01, together with the case the MUTOS
`findrand()` brought in: a destination equal to a register's constant clears the
register, not the constant). The port first looped as well, which the comparison
accepts (both stopped by the limits) but a user would not; it now refuses where the
entry it has just cleared still matches. The other loop, C2-07, came from the
hand-written cases: a label alone on its line leaves an empty line behind it - a
node with op 0 and no code, as the list's head has -, and `xjump()`, comparing
backwards from a jump and its target, takes the two for equal; the label it inserts
before the head is never written, and with two such labels the list becomes a circle
that `iterate()` deletes from for ever. The port refuses once it has deleted more
nodes after one branch than the data segment can hold. Two of the first bug cases
did not show their bug: the jump to an undefined label (C2-06) had an empty line
between its label and the `br` - the same empty-line node - so `nonlab()` never
found the `br`, and the `lea` into memory (C2-05) cleared the low byte of a counter
that was 0 anyway; both cases were rewritten until the original showed the effect
(`je` for a later `br`, `0 redundant jumps` for 1).

The numbers of 2026-10-25 (details in `STATUS.md`, Milestone 5): `goldens`
396/396 the same and `kernel_opt/` 9/9; `cases` 66 - 59 the same, 6 where the
original never ends and the port refuses, 1 refused (a directory as the input); the
fuzzer 1,100 cases of the real compiler's output for `c1fuzz.py`'s programs, 600 for
`fuzz_c.py`'s, 2,100 of generated assembly and 600 damaged ones, without a
difference. Most damaged cases the port refuses are C2-03's: an operand long enough
to write over the opcode hash table leaves the original looking up later lines
through pointers made of characters - into memory past its break, which the port
does not model, or round the table for ever. An ASan/UBSan build of the port ran the
goldens and 2,400 generated cases without a report. `make check-realbin` with the new
checks took 66 minutes on two cores, `c2`'s part about 12 of them.

With `mutos_c2` the whole chain is ported: `mutos_cc -O -S` gives `kernel_opt/`'s
nine sources from `11_kernel` (`tests/mutos_cc/check_driver.py`, in `make test`
since), and `tests/realbin/cccmp.py`'s `goldens` and `programs` run `mutos_c2` where
they ran the emulated original `c2` before.

## The originals of 2026-10-25

The project owner brought more of MUTOS 1700 from the hardware (commit
`2598701`) and moved every original file into one top-level directory,
`mutos/` (commit `d58f110`): the binaries `mutos/mutos_bin/` (until then
`mutos_bin/`), the header files `mutos/mutos_include/`, the manual pages
`mutos/mutos_man/`; v7's sources of the tools that came with them went
into `v7/`. What reading them showed, on the day:

- **The binaries.** `make`, `ar`, `ranlib`, `nm`, `size`, `strip`,
  `tsort` (the tools MUTOS makefiles need, `docs/TOOLCHAIN_PLAN.md`,
  decision 11) and the editors `ed` and `em`; headers in
  `mutos/mutos_bin/README.md`. Like the toolchain's, all are stripped of
  relocation and symbols; `ar`, `ed`, `nm`, `ranlib`, `size`, `strip`
  and `tsort` are 0407, `make` and `em` 0411. Each file is exactly
  header, text and data. `lorder` is no binary: a 400-byte shell script
  (`nm -g`, `sed`, `sort`, `join`), stored as base64 text like the
  rest. `em` ("erweiterter Texteditor", `ed.1.d`) has no v7 source.
- **`make`'s built-in rules.** The original's data segment holds v7's
  `builtin[]` (`v7/make/files.c`, the branch for other machines than the
  VAX: `AS=as -`) string for string - all 67, `.SUFFIXES` to the last
  rule. The rules file the `mutos_make` wrapper is to give the host's
  `make` (decision 10) is therefore v7's table; read from the strings
  only, the code is not read yet. (Decided later the same day: `make` is
  ported, not wrapped - decision 10 -, so the table is the port's
  `builtin[]`; and so are all the other binaries of the delivery.)
- **The headers.** `usr/include/` (26 files, `local/uparm.h`, and 46 in
  `sys/`) is what C programs include; `sys/h/` (43) is the kernel's.
  The two `sys` directories agree but for `k5170.h` (`sys/h/`'s has
  comments and a `HLT8` more) and the files only `usr/include/sys/`
  has (`kbd.h`, `times.h`, `mch.awk`, `mch.sed`) or only `sys/h/`
  (`v30ide.h`). `tests/mutos_cpp/h/` is `sys/h/` file for file. They
  confirm what the project had derived: `a.out.h` is the 16-byte header
  of eight words and the 12-byte `nlist` with `n_name[8]`
  (`src/h/mutos_aout.h`), its `FORMAT` is `"%04x"` (v7: `"%06o"`) with
  a new `FWIDTH`; `sys/dir.h` has `DIRSIZ` 14; `ar.h` is v7's (`ARMAG`
  0177545, `long` `ar_date` and `ar_size`). `sys/h/a.out.h` (and
  `usr/include/sys/a.out.h`) is not that header but the x.out one - the
  file `v7/ld/a.out.h` is a copy of.
- **v7's header copies are not MUTOS's.** The copies beside the new v7
  sources are partly v7's own: `a.out.h` (in `make/`, `nm/`, `ranlib/`,
  `size/`, `strip/`: the octal `FORMAT`), `types.h` (in `make/`, `ar/`:
  `label_t[6]`, MUTOS `label_t[16]`), `errno.h` (MUTOS adds `EUCLEAN`
  35), `setjmp.h` (`jmp_buf[3]`, MUTOS `jmp_buf[3+15]`), `sgtty.h` (MUTOS
  has delays and the screen size in `sgttyb`); `ctype.h` differs in white
  space only, the others are identical. A port follows the binary, so
  where a v7 tool prints with `FORMAT` the MUTOS one is expected to print
  hexadecimal.
- **The MUTOS root had no headers.** `scripts/mutos_root.sh` left
  `usr/include/` empty, so `mutos_cc -c` on a source with `#include
  <stdio.h>` stopped with `Can't find include file stdio.h`. Decided the
  same day: the script copies `mutos/mutos_include/usr/include/` into the
  root (`docs/TOOLCHAIN_PLAN.md`, decision 3). Since then a program with
  `<stdio.h>`, `<sys/types.h>` and `<sys/stat.h>` compiles, links and
  runs under the emulator (`hello, 512 30` - `BUFSIZ` and a 30-byte
  `struct stat`), and the original chain - the emulated `cc` with the
  original passes (`tests/realbin/cctrace.py --run`), the same headers
  in its root - gives the same `a.out`, byte for byte. The message
  without the header names the line after the `#include`, in the
  original as in the port: CPP-14.
- **The manual pages** (German, terminal format: `ESC G`/`ESC H` around
  highlighted text, `ESC 9`/`ESC 8` around subscripts, overstrikes with
  backspace - `a`, BS, `"` for `ä`, `p`, BS, `8` for `ß`, `_`, BS, a
  letter for underlining) set what the manuals promise beside what the
  binaries do. `as.1.d` documents `-L` and `-W` only
  (`docs/MUTOS1700_Assembler_as.pdf` also `-D`, `-T`; the binary none of
  the four, AS-01) and names `/lib/as`, `/lib/asf`, where the original
  `cc` runs `/bin/as`, `/bin/asf`. `ld.1.d` documents `-s`, `-u`, `-l`,
  `-x`, `-X`, `-n` (a message, then as `-i`), `-i`, `-o`, `-e`, `-O`,
  `-D` - no `-r`, no `-d`, which the binary refuses. `cc.1.d` has no
  `-a`, `-K`, `-2`, `-20`, and names `/usr/c/` for `-B`/`-t`, where the
  binary has `/usr/src/cmd/c/` (`src/mutos_cc/README.md`). The `make`
  page, which decision 11 asked for, was not among them; it followed the
  same day (`make.1.d`, commit `100d6fb`). It says what the corpus's
  makefiles were written against (`docs/devlog/m4_foundations.md`,
  "MUTOS 1700 host-tooling findings"): `=` macros and two-suffix rules
  only, each command line in a shell of its own, options `-f`, `-i`,
  `-k`, `-n`, `-t`, `-r`, `-s`. Its default suffix list, `.out .o .c .e
  .r .f .y .l .s`, is v7's manual's, not the binary's: the binary has
  v7's built-in `.out .o .c .f .e .r .y .yr .ye .l .s`.

## The `mutos_as` measurement (2026-10-25)

Step 5 of `docs/TOOLCHAIN_PLAN.md`. The assembler is the one tool that is not a port (decision 9), so
the earlier steps' question - "is the output the same, byte for byte?" - could not be the
whole question: `mutos_as` is a re-implementation written from the manual, the goldens and
the corpus, and the original accepts and refuses things it never saw. The step measured
how much differs and where, to give the project owner what the decision on a port needs.
`STATUS.md` (Milestone 2, "Step 5 of the plan") has the result; this is how it went.

### A comparator that does not demand "the same"

`tests/realbin/ascmp.py` runs the original (under the emulator) and `mutos_as` on the same
command line in two copies of one directory and puts each pair into a class. The
important change from `ldcmp.py` or `c2cmp.py`: a run is not "failed" when the two
differ, it is counted. `OBJ-DIFF` (both accept, the objects differ) and `PORT-REJECTS`
(the original accepts and `mutos_as` refuses) are the two that can matter for real
programs, `PORT-ACCEPTS` (the original refuses, `mutos_as` takes it) is leniency - it
makes no program fail that the original would assemble. Everything else is a
flag: the exit status, stdout, stderr, the set of files left behind, their bytes and
their mode. `--write` pins the lines that are not `same` in two files in `tests/realbin/`
so that `make check-realbin` fails on a new difference or a vanished one.

The first thing it showed was on the corpus itself: 76/76 real-hardware golden objects
are the same bytes from `mutos_as` - and 75/76 from the original. The 76th is
`mch_insw_outsw`, `mch.s` with the 80186 instruction `insw`, which the original does
not know (AS-02): it makes it a one-word reference to an undefined external `insw`.
That settled the shape of the switch `-1`: `mutos_as` without it must do the same, so that
the original is the reference for everything else.

### The fuzzer, and what it cannot be

`asfuzz.py` has five generators. A generator of random instructions (`insn`) hits the
parser with forms nobody writes (a byte instruction on `si`, `(dx)` as an index register),
which both tools refuse for different reasons; the first runs were 70% noise. So it has
a strict mode (forms the original accepts: byte registers for byte instructions, local
labels as jump targets, plain numbers as values) used for 70% of the cases. `prog`
builds whole programs with segments, labels and directives; `corpus` recombines lines
of the real sources position by position; `cc` takes the real compiler's output - the
programs of `c1fuzz.py` and `fuzz_c.py`, through `mutos_cc -S`, a third of them after `c2`.
(A generator that wrote assembly in `c1`'s style, as `c2fuzz.py` does, had `mutos_as`
refuse 149 of 150 - the style `c2` accepts is not the style `as` does - and was dropped.)

Every serious case is reduced - lines taken out while the class stays - and clustered by
what each tool says (a normalised first line of each message; for an `OBJ-DIFF` the
instruction words), so that 250 findings become 24 clusters. The reduction found its own
bug on the way: a mutation that cuts the last linefeed makes the original refuse the
source (`syntax error`), and the reducer, putting the linefeed back on every candidate,
turned the case into a `same` and crashed the report. It keeps the form of the end now.

`asfuzz.py --words` is the exhaustive version of `insn`: the original's table is in
its data segment (273 words from `aaa` to `xorb`), `mutos_as`'s is read from
`encode.c`, and each word is tried with up to 30 operand shapes. It showed the whole
difference in the instruction set in one table: 113 words of the 8087, `bc`, `bnc`,
`scab`, `scaw` and a few spellings only the original has, and seventeen words only
`mutos_as` has (the 80186 set, `bloss`, `inb`, `outb`, `movsw`, `scas`, `scasb`,
`repe`, `repne`).

### What the original does, read from the runs

- **Options** - letter by letter: `-o` takes the next argument, `-e`, `-g`, `-C`, `-l`;
  every other letter is `Unknown option X ignored.` and the run goes on. `-g` changes
  no object in the 216 sources (`ascmp.py options`). `-l` writes a listing (line
  number, address, bytes, source) to the input's name with its last character made
  `L`; `-e` keeps only the external symbols.
- **`-C`.** The object of the `kernel_opt` sources has the compiler's `L<number>`
  labels in its symbol table (`malloc.o` 14 of them), `libc.a`'s 167 objects have none.
  The 2026-09-28 experiment on the hardware had shown that `-L` is not in the binary,
  which ruled the flag out as the cause - the binary has `-C`. It leaves out every
  symbol that is defined, not `.globl` and starts with a capital `L`: also `La = 5`, a
  label in `.data`, a label in `.bss`. The fuzzer showed the rest of the rule: an
  `L` name that is only referenced is written, after all the others, in the order of its
  first mention; one named by `.globl` or `.comm` takes its place at that directive; and
  `.globl` after the label is an error (`Illegal redeclaration of symbol`). The original
  `cc` always runs `as -gC`, so everything `cc -c` made - `libc.a` - lacks the labels;
  the kernel's makefile used `cc -S` and plain `as`. That is still a reading, not
  a record: nothing in the tree says how `libc.a` was built.
- **Output name and input**: the input name with the last character made `o`, whatever it
  is (`x.s` gives `x.o`, `prog` gives `proo` after `Warning input file prog does not end
  in .s`); with `-o` the name given; no input is not stdin but an error; several
  inputs give `More than one input, a.s used.` (the first, and the rest ignored); exit
  status 2 for errors in the source, 4 when a file cannot be opened.
- **Messages**: `***ERROR*** syntax error, line N` on stdout and stderr, then `x.s: N errors.`;
  the partial object stays, with the mode `creat` gave.
- **Limits and quirks.** Labels in front of a statement: 24 and more are fine, 32 are
  not (the table has 32 entries); `.asciz` takes backslash escapes - `\n`, `\t`,
  `\\`, `\*`, octal up to three digits, a digit 8 or 9 ends the number, any other
  character after `\` is itself - and refuses text after the closing `*`; a line is read in
  pieces of 127 characters - what follows the 127th is read as a line of its own, a
  comment's tail too (AS-13; a first note here said a comment could be of any length: it
  had been tried with tails that read as nothing); `int *3.` is `CC`; a number or a sum alone on a line is a
  word in the current segment, in `.text` as in `.data`, and moves the counter in
  `.bss`; `incb bx` is accepted as `bl`, `incb si` is `Byte instruction cannot use si`;
  an odd `.bss` is made even.
- **The expression language** (asfuzz's expression probes, by hand): no precedence, left
  to right - `2+3*4` is 20 -; the operators `+ - * / & ! ^ << >>` with `!` for or and `^`
  for the remainder; one unary `-`, `+` or `~` before an operand and no more
  (`--1`, `-~1` are errors); `*`, `/`, `^`, `&`, `!`, `<<`, `>>` and `~` work on 16-bit
  signed numbers (`/8000*2` is 0), a shift count of 16 or more gives 0 (or -1 for a
  negative left side); `|` starts a comment, parentheses and a single `<` or `>` are
  errors; numbers are decimal (`010` is 10, a `.` at the end changes nothing) or, after
  a `/`, hexadecimal; a character constant is `'c'` or `'ab'` (`a*256+b`), with the
  escapes `\n \t \b \f \r` and `\c` for any other `c`, and `'abc'` or an unclosed one is
  an error. A sum needs one absolute side, a difference an
  absolute right side or two addresses of one segment (absolute); anything else is
  `Illegal relocatable expression`. `name = expr` takes any such expression, the
  symbol gets its kind (absolute, text, data, bss); `.end` stops reading; `.insrt "file"`
  goes ten levels deep.
- **The size of a displacement.** `disp(reg)` is a byte displacement when the value is
  absolute, made only of symbols that were defined above the statement, and fits in a
  signed byte; otherwise a word. `K = 5` and `mov ax,K(bx)` is `8B 47 05`; with `K = 5`
  below the statement, with `K` a label or an external symbol, `8B 87 ..`. The first
  rule the `kernel_opt` goldens could not show: they have only numbers and external
  names in displacements.
- **`call`, `jmp`, `calli`, `jmpi`** (FF /2, /4, /3, /5): `@reg` and a bare `reg` are the
  register (mod 11), `@(reg)` the word at `[reg]`, `@disp(reg)`, `@(reg)(reg)` and
  `@disp(reg)(reg)` the word in memory, `@expr` the word at an address (mod 00, rm 110,
  with a relocation); the forms without `@` are errors, and an `@` on any other
  instruction is a syntax error.
- **Order of symbols**: the order of the first mention, operands left to right.
- **Bugs of the original** (`docs/MUTOS_ORIGINAL_BUGS.md`, AS-04 to AS-14): `aam` gives `D6
  0A` instead of `D4 0A`; `hlt` is in the table but not found (the table is out of order
  there, which a bisection would not survive; `fcomsp` is lost the same way); `(bp)`
  and then the first `.float` crashes it; an odd `.data` followed by `.bss` gives a short
  object; `name = sym` before `sym` is defined makes `name` an undefined external with
  the value 0x7870; a division or remainder by zero kills it; `(bp)` with an
  immediate gets the immediate's low byte as its displacement after some statements;
  a conditional branch to an indirect address (`ble @cx`) writes `EA` where the `jmp`
  needs `FF`; `jmpi X`/`calli X` are seven bytes where the 8086's far jump has five;
  a line of 128 characters or more is cut, a comment's tail being assembled; and a
  byte of `0200` or more in code is read in a way that depends on its value, `0351` being
  a jump into unmapped memory. The last three came out of the confirmation run, from
  clusters that did not fit any known cause - the last two from the damaged cases (a
  lengthened line, a byte `0377` in front of a statement).

### What `mutos_as` was missing, found by the fuzzer and fixed

Those the original accepts and `mutos_as` refused or assembled differently, in the order
they were found:

- shifts and rotates of a global (`sarb _g,cl`);
- `test cx,_d`: the address was taken for an immediate (`F7 C1 imm`, the original `85 0E
  addr`), and `xchg al,bl` was the word form - two silent differences in the object;
- `.asciz` escapes, also silent: the characters of `\n` were written as they stand;
- more than four labels in front of a statement - the others were dropped, so that
  `08_tty`'s `L132:L131:L129:...` lost symbols (found by the golden, not the fuzzer);
- `int *3.`, `ret *n.`, `reti *n.`, `xchg`/`test` with a memory operand in either
  order, `pop` of memory, `lds`/`les` with an address, `incb`/`decb` of a register, the
  16-bit displacement, `.` in a displacement, a number alone on a line in `.text` (it went
  into the data while the text counter moved on: the one that changes a program's
  code), and the order of `L` symbols under `-C`;
- the directives the original has and `mutos_as` had not (`.blkw`, `.ascii`, `.end`,
  `.list`, `.nlist`, `.insrt`, `.targref`, `.textref`, `.dlptr` as an error), strings in
  `"`, a name starting with a dot as a symbol; the expression grammar (no precedence,
  the bit operators, the 16-bit arithmetic - `mutos_as` had the usual precedence and
  no `&`, `!`, `^`, shifts), `name = expr` for any expression, an odd `.bss` made
  even, and a number in `.bss` that went to the data;
- the last rounds, each of them a silent mismatch for code a person could write: the
  size of `K(bx)` for an assigned `K` (a byte in the original, a word here), `call
  @(bx)` (the word at `[bx]`, here the register), `@x`, `@(bx)(si)`, `call ax`, the
  numbering of symbols in `sbb _tab,#_buf2` (the immediate's symbol first), an
  expression of more than 16 tokens, which was cut after the 16th without a message
  (now 64, and an error beyond), character constants (`'a'` was read as 0), and a data
  operand `mutos_as` could not parse (`.word 5 6`, `.byte 1+(2)`), which became 0 and is
  an error now. The last three were found by the *classes* of the run, not by a single
  case: after a round that fixed several silent mismatches the question was which
  kinds of input the fuzzer had not yet varied, and each new dimension - a character,
  a long sum, a strange operand - found one.

The rest stayed, deliberately: the options `-e` and `-l`, the default output name, stdin,
several inputs, the exit statuses, the messages, the 8087 words, `bc`/`bnc`/`scab`/`scaw`,
`pop cs`, `push bl`, `mov.b`, the conditional branches and `jmpi`/`calli` to an address
that the original gets wrong (AS-11, AS-12), the cut at 127 characters (AS-13), the
64-token limit of an operand, an `L` name
written once more for every `.globl` of it under `-C`, and the leniency (a `Byte
instruction cannot use si` that `mutos_as` does not give). None of
them is in the compiler's output, none in the corpus; they are listed in `STATUS.md` with
the evidence in `tests/realbin/ascmp_cases.txt`.

### The result and the recommendation

The measured picture: the compiler's output is assembled to the same object in every case the
original accepts (1,284 of 1,284 test programs, the 132 compiler goldens, the 76 golden
objects 76/76 with `-1`); the rest of the difference is in what a person writes by hand and
in what the original does wrong or does more. Of about 5,500 generated cases of the final run
no cluster was unexplained: every `OBJ-DIFF` and `PORT-REJECTS` is on the list of kept
differences or is a bug of the original (AS-10 to AS-14). The numbers are in `STATUS.md`.

**The recommendation** (the decision is the project owner's): *not now*. A port would
change nothing for the compiler's output. What it would buy is the margin for hand-written
assembler - the place where each new dimension the fuzzer was taught found a silent
mismatch, more than a dozen in all, and where the confirmation run found none, which is
evidence, not proof - and the original's options, messages, exit statuses, 8087 words and
bugs. It costs about one session on top of the tools already in place (oracle,
comparator, pins), and nothing on the path to steps 6 and 7 depends on it. So: after
step 6, or earlier if hand-written assembler becomes a goal; `mutos_as` stays until then.

A footnote on method, because it recurs in this log: the two last findings, AS-13 and
AS-14, and the correction of an earlier note ("a comment may be of any length", measured with
tails that read as nothing) came from the *damaged* cases and from trying the same question with another tail. A claim about a limit holds for the inputs it was tried on.

## The ports of `ar` and `ranlib` (2026-10-26)

Step 6 of `docs/TOOLCHAIN_PLAN.md`, by the method of the others: the binary is the
specification, v7's source (`v7/ar/ar.c`, `v7/ranlib/ranlib.c`) the skeleton, the
emulated original (`tests/realbin/mutosemu.py`) the oracle. The results are in
`STATUS.md` (Milestone 6), the behaviour in `src/mutos_ar/README.md` and
`src/mutos_ranlib/README.md`, the bugs in `docs/MUTOS_ORIGINAL_BUGS.md` (AR-01 ..
AR-05, RL-01 .. RL-07). What is worth keeping here is how it went.

### Both are v7's, and small

`ar.o` is 33 functions, `ranlib.o` five, followed by libc.a (the linked-in objects
are found by `c1dis.py`'s matching of libc.a's members against the text: `fprintf`
from 0f32 in `ar`, `fseek` from 0580 in `ranlib`). Read beside v7's source, none of
them does anything different from v7 - every function is `same` in
`tests/realbin/armap.txt` and `ranlibmap.txt`. What the port had to get right is
therefore not logic but representation and environment:

- the headers as bytes - `struct ar_hdr` of 26 bytes with `char ar_uid, ar_gid`
  (signed: an owner of 200 is `-56` in `ar tv`) and two longs, high word first;
  `struct exec` of 16 bytes and `struct nlist` of 12, a symbol's type a *word*
  (the spare byte behind `n_type` counts in `ranlib`'s tests);
- libc.a under it: `perror()` with its 41 messages and the "Unknown error" beyond
  (the table is generated from the binary, `artables.py --c`, the way the other ports'
  data segments are), `mktemp()` with the process number and the `a` .. `z` loop,
  `ctime()` through `localtime()` with the zone from `ftime()`, the twenty stdio
  slots of which `ranlib` leaks one for every argument that is no archive.

No memory image of the whole data segment was needed, as `ld`, `cpp` and `c2`
needed: the one place where the original's layout matters is `ranlib`'s `arp` and
`exp`, adjacent in the BSS, so that `nm: %s-- no name list` reads a 14-character
name on through the header (RL-01). The port keeps those two in one 42-byte array
and refuses (exit status 125, "refused") when the string would not end in it.

### What was refused, and why that is different here

`ar` and `ranlib` act on the file system, so most of what the others refused
(a pointer out of the image) does not arise; what is refused is the *environment*:
an opened directory (MUTOS hands out its entries as bytes, the host does not; the
emulator answers ENOENT), a command line past `ranlib`'s `buf[256]`, names the shell
would take apart (the original runs `ar` through `/bin/sh -c`; the port runs
`$MUTOS_ROOT/bin/ar` directly and so must refuse what only the shell would treat
differently). `ranlib` calling `ar` is the new thing: the emulator's faked `exece`
hands `ar ...` to the original `ar` in the same directory, so the comparison of
`ranlib` is a comparison of the pair.

### The comparators

`arcmp.py` runs a sequence of steps - `ar` command lines, and changes of the files
between them - in two copies of one directory, each with a MUTOS root of its own,
and compares after *every* step the messages, the status and both trees (names,
bytes, modes). Two things needed care. First, time: a member's date is the file's
time, an extracted file is dated now, and `ranlib` writes `time() + 5` into the
table's header, so a run of the original and a run of the port seconds apart cannot
be byte-identical; `settle_times()` gives files made by a step a fixed time and
`ranlibcmp.py` zeroes any member date within the window the case has run (the
table's five seconds included), in *every* member, because `fixdate()` patches the
first member whatever it is (RL-07). Second, state that persists through the
harness itself: among the first hand-written cases the one that differed was an
archive appended to itself (`ar q x.a x.a`), which the emulator, buffering file
writes, did not feed back to `ar`'s own reads as a real kernel does - the emulator
now opens its files unbuffered.

Three classes beyond `same` and `refused` carry no difference: `limits` (a damaged
header whose size is a gigabyte makes `ar` copy or print a member of that size; the
harness caps files at 16 MB and the port is stopped there), `slow` (the same member costs
the emulated original more than the instruction budget while the port, on the host,
finishes; one such case was rerun with three billion instructions and finished with
the same messages), and `endless` (RL-06, a negative member size: neither finishes).

### The oracle had a bug too

The damaged-archive run showed ten `DIFFERENT`: `ar write error: File too large`
in the original, `ar write error: No such file or directory` in the port. Both hit
the 16 MB file limit; the host's `write()` is *short* at the limit (484 of 512 bytes)
and returns the count, which `ar` takes as an error and reports with `perror()` -
whose `errno` was then whatever an earlier call had left. The emulator, though,
ignored `write()`'s return value and said 512, so the next write failed outright
with EFBIG. The kernel's behaviour is the port's; the fix was the emulator's
(`write` returns the count). A difference at a resource limit is as likely the
oracle's as the port's, and the way to tell is to look at what the host's call
returned.

### What the second damaged-archive run still found

With the emulator mended, 600 damaged archives (seed 3) still gave four `DIFFERENT`,
and none of them was the oracle's.

- **`Not a typewriter`.** Two cases ended in `ar write error` after a short write at
  the file limit; the original said `Not a typewriter`, the port `No such file or
  directory`. A short write sets no `errno`, so `perror()` prints what the last failed
  call left - and in the original that was an `ioctl()`: v7's stdio asks `isatty()`
  when the first character goes to stdout, and on a file or a pipe it fails with
  ENOTTY. The port's stdout is the host's, which asks nothing of the kind. `ar_out()`
  now does it once, before the first output (it sits in front of each of the eight
  `printf()`/`putchar()` calls).
- **A phase error that was not one.** `ar t` on a member whose damaged header said
  134,218,238 bytes - 262,145 blocks of 512, one of them read in part - made the port
  say `phase error`; the original, after ten seconds of emulation, said nothing.
  `copyfil()`'s counter `pe` is an `int`, 16 bits on the 8086 (`inc word ptr
  [bp-6]`), and 1 + 262,143 short reads is exactly 4 x 65,536. The port's `pe` is a
  `uint16_t` now, AR-05 is written down, and `arcmp.py cases` has the clean form of
  it: a header that claims 65,535, 65,536 and 65,537 blocks and no data.
- **`ar p` of a gigabyte.** The harness cuts the original's output at 1 MB (it would
  never end otherwise) and the file limit cuts the port's at 16 MB - a write that
  crosses the limit comes back short, which is a `write error` and exit 1 - so the
  two disagreed about how a run ends. The judge counts it among `limits` when what both
  wrote is the same as far as the shorter goes.

### libc.a, rebuilt

The test the plan asked for: `ar rc libc2.a` of the 167 objects in libc.a's order,
then `ranlib`, gives libc.a byte for byte but for the table's header - its time
(five seconds past the clock; the original's is the 1989 time it was made), its
group and its mode (the original's are those of the file the hardware's `ranlib`
left, 1 and 0100664; the port's those of the file `ranlib` wrote here, made with the
user's umask and group). Every symbol table entry, every offset and the order of the
entries agree, which is the proof that `ranlib`'s `tab[]` and its `offdelta` are
right. `tests/mutos_ar/check_libc.py` does this without an emulator and is part of
`make test`; `ranlibcmp.py libc` does it against the emulated originals.

## The port of `make` (2026-11-02)

Step 7 of `docs/TOOLCHAIN_PLAN.md`, by the method of the others: the binary is the
specification, v7's source (`v7/make/`) the skeleton, the emulated original the
oracle. The results are in `STATUS.md` (Milestone 6), the behaviour in
`src/mutos_make/README.md`, the bugs in `docs/MUTOS_ORIGINAL_BUGS.md` (MK-01 ..
MK-13).

### 49 of 50 functions are v7's - found by compiling v7

`make.o` is 50 functions (the five source files of v7 and `gram.y`'s `yylex`, `retsh`,
`nextlin` and `yyparse`), followed by libc.a from text 27cc (`fseek`). Instead of
reading each function against its v7 source by eye, v7's `main.c`, `doname.c`,
`misc.c`, `files.c`, `dosys.c` and `gram.c` were compiled with this project's own
`mutos_cc -O -Dunix` - a port of the original `cc` and its passes - and the objects'
functions compared with the binary's text byte for byte. They are the same, with
three differences that are the headers': `METERFILE` is not defined, so no `meter()`
calls; `struct nlist` is MUTOS's (`char n_type; char n_other;` - the same 12 bytes
as v7's `int n_type`, but the compiler emits a byte test where v7's emits a word's);
and `NLEFTS` is 300 in the grammar's header where v7's `defs` says 40 - which only
`yyparse()`'s action for `namelist NAME` shows. `yyparse()` is yacc's skeleton
(v7's `yaccpar` without `yydebug`) on eight tables; they are data in the binary,
and `tests/realbin/maketables.py --c` writes them with `builtin[]` (67 strings and
a 0, string for string v7's `files.c`) as `src/mutos_make/makedata.c`, which
`make check-realbin` keeps current. So the port is v7's C with the 16-bit
representation and the environment made explicit - which is where the work was.

### What the frames and the heap are for

Every function of the binary begins with libc's `chkstk` (text 3d1a) with its frame
size in AX; if the stack would meet the break, `chkstk` asks the kernel (a system call
through the gate at data address 2) and the process dies with SIGSEGV when it refuses.
The emulator never refuses, so what happens at the limit is a model: the port counts
the heap blocks in the original's sizes (`nameblock` 12 bytes, `lineblock` 6, ... each
with malloc's header word) and the frames of the recursive functions (`doname` 386,
`docom` 2516, `subst` 118, `srchdir` 754, `yylex` 1508, `nextlin` 1520, ...), and refuses
at 0xF000 of the 64K. The hardware gives a data point that the model does not
reproduce: the single makefile of 124 explicit targets (19 KB) that `tests/mutos_cc`
had before it was split per category ended with "Make: out of memory. Stop." (MK-13);
the emulated original and the port both run it. Whatever the hardware's limit was, it
is lower than the segment.

### The AX that setvar() leaves, and the other things the stack keeps

Three of the thirteen bugs are the stack's (MK-01, MK-05, MK-06's family), and they
are the ones the port had to learn to refuse rather than model.

- `mkqlist()` with an empty chain has no `return`, and the call before it in
  `doname()` is `setvar("@", name)`, whose last act is the test of the used flag: what
  `$?` then is depends on AX. The emulator showed `echo [` + six non-text bytes +
  `]` for a first command without `$@`, and `echo []` after a `$@` had been used; the
  port reproduces the second and refuses the first.
- `$*` is a pointer into `doname()`'s `prefix[100]`. The port gives each `doname()` a
  serial number and each `$*` the serial of the frame it points into; reading it after
  that frame has returned is refused. (The emulator, reading it right after, found
  the old bytes still there.)
- `string[2500]` of `docom()`: a command that expands to more makes the emulated
  original end at address 0 without an exit.

### What the first runs found

`makecmp.py cases` on the first day: 422 of 456 runs the same, and the rest were three
causes. A null `%s` in `printdesc()` prints `(null)` - the port had assumed the empty
string (a macro whose value is cleared between two commands, `@`, shows in `-p` and
`-d`). An empty path name is the current directory - V7's `namei()` -, and the emulator
(which joins it onto the working directory) agrees: `all: /*` expands to the files of
`.`, each preceded by a slash, and `make ''` is up to date; the host refuses an empty
path, so the port maps it (`MKPATH`). The 301st name of a rule is stored over `nlefts`,
which follows `lefts[300]` in the BSS, and the test on the next line fires by luck
(MK-03) - the port had refused it; it now does what the original does while the heap
is below 32K (the address, as a signed 16-bit int, is above 300). And the judge itself:
for a refusal it demands that what the port wrote is a subsequence of the lines of
the original's output, and an empty output has no lines - `b''.split(b'\n')` is `[b'']`,
a line no output has. Twenty-one runs were wrongly called `BAD-REFUSAL` for that.
Two of the cases also had the shell's own `$$` in them: the process number, which
differs between the two runs.

### Commands, the shell and the PATH

The original hands a line with a shell character to `/bin/sh -c` (`-ce` without `-i`),
and every other line is split at blanks and given to `execvp()`. On the host the
shell is the host's, and the `PATH` the commands see has `$MUTOS_ROOT/bin` in front, so
`cc`, `as`, `ld`, `ar`, `ranlib` and `make` in a recipe are the MUTOS tools of the
root. An absolute path in a recipe (`/lib/c0`, `/lib/cpp` in the corpus's makefiles)
is the host's own and no `make` can redirect it - decision 10 of the plan has the
workaround, a macro on the command line. `tests/mutos_make/check_corpus.py` runs the
thirteen makefiles that way: in one second, 131 `.s`, 132 `.i`, `.1` and `.2`
equal to the real-hardware goldens, `p19_open3.s` refused as before, a second run that
does nothing, `clean` that cleans. The comparators run the same makefiles with fake
tools in a root of their own and compare with the original: the commands are the
host's in both, which is what makes the comparison of `make` itself possible.

### The directory read, and the pins it must not move

`srchdir()` opens a directory and reads its entries, which MUTOS lets a program do and the
host does not: the emulator's `open()` of a directory had always failed. The first version of
the fix (`DirFile`, the entries as 16-byte `struct direct`) was on for every comparator, and
the full `make check-realbin` then showed what else depended on the failure: the pinned
`ascmp.py cases` run "input is a directory" changed (the original `as` read the entries as
source text and said `syntax error, line 1` where it had said `Cannot open input d.s`), and
five of the 300 damaged-archive cases of `arfuzz.py --mutate 0.12` differed - the original
`ar` got a directory to read and ended in `phase error on ...`, because the host's size of a
directory is not the length of its entries. Neither is `make`'s concern, and the pins and
the results of the earlier steps are not to move with it: the read is switched on by
`Emu.read_dirs`, which only `makecmp.py` sets. (Whether `ar` should treat the entries of a
directory as MUTOS does is the port of `ar`'s question - it refuses an opened directory.)

### The clock in `-d`

`make -d` prints `TIME(name)=<clock>` for a target a step has made, and the comparator runs
the original and the port one after the other, a few milliseconds apart. In 3,600 fuzz cases
the second ticked between the two runs in two, and both were called `BAD-REFUSAL`: the port
had refused, and the lines it had written before were not the original's, by one second.
They were not a fault of the port; a time within an hour of the run counts as `<now>` in the
judge now.

### A note for later: the high bytes

A byte of 0x80 or more in a name or a command indexes `funny[]` below its start.
The first fifty or so of the 128 bytes before `funny[]` are the tail of libc's
`_ctype_` table (`01 .. 10 .. 42 .. 02 .. 10 20`) - static data the port could model,
which would let a German umlaut through - and then variables of libc.a that change in
a run (`curbrk` among them). For now the port refuses every such byte.

### Process numbers above 32767 (2026-11-28)

The owner's `make test` failed in `tests/rules/check_v30report.py`: `mutos_make` ran the
first command of the kernel's makefile and stopped with `Make: bad wait code.  Stop.`,
exit status 1 (10 of 46 checks). Nothing in the change of 2026-11-21 caused it, and in
the cloud sandbox the check passed. The message is `await()`'s: it waits until `wait()`
returns the number of the child it forked, v7's `waitpid`, and stops when `wait()`
returns -1. The port had made that variable the original's 16-bit `int`, like every
other `int` of make - and a host's process numbers are not MUTOS's: Linux gives them up
to `/proc/sys/kernel/pid_max`, 4194304 on a 64-bit system with systemd (Ubuntu's), while
the kernel's own default and the cloud sandbox's is 32768. Above 32767 the number cut to
16 bits (negative from 32768, a small positive one from 65536) never was the one `wait()`
returned; the loop went on until no child was left. On the owner's machine the numbers
had passed 32767 during the run - after `check_corpus.py` and `check_editors.py`, which
run `mutos_make` too and passed, and before `check_v30report.py`, the next to run it -,
so until the numbers wrap every run of `mutos_make` there would have failed.

Reproduced in the sandbox by raising `pid_max` to 4194304 and setting the next number
with `/proc/sys/kernel/ns_last_pid`: the same 10 failures of the same 46 checks. Fixed by
making `waitpid_` a `pid_t` (`make.h` says why it is not a `mint`). The other ports that
wait for a child - `cc` (`ex_child`), `ranlib`, `ed`, `em` - keep its number as a
`pid_t` already; those that put their process number into a temporary file's name
(`cc`, `ld`, `ar`, `strip`, `ed`, `em`) take its low 15 bits on purpose, as the
original's names have them. `tests/mutos_make/check_pid.py` (in `make test`) runs a
makefile in a pid namespace of its own whose numbers start at 40001 and at 70001 - for
that, `unshare --user --map-root-user --pid --fork --mount-proc` and a write to the
namespace's `ns_last_pid`, which needs no privilege where unprivileged user namespaces
are allowed: the `mutos_make` before the fix fails 18 of its 22 checks, each with "bad
wait code".

## The ports of `nm`, `size`, `strip`, `tsort` and `lorder` (2026-11-02)

Step 8 of `docs/TOOLCHAIN_PLAN.md`. Four small binaries - 1 to 8 functions each, all v7's -
and a shell script. The work was less in the functions than in what lies under them:
libc.a's stdio, `malloc()`, `qsort()` and `fscanf()` as the 8086 code shows them, which
the four tools see through their output, their exit status and their limits.

### One header for the stdio they share

`src/h/mutos_stdio.h` is what the four ports take from libc.a: standard output in 512-byte
blocks (written when the next character arrives, at `exit()`, a line at a time to a terminal,
`isatty(1)` at the first character), standard error with no buffer, `_IOERR` set by a short
`write()` and never cleared, `printf()` returning `ferror(stdout) ? -1 : 0`, and `exit()`
flushing where `_exit()` does not. It matters because `size` and `tsort` have a `main()` that
ends in `return`: crt0 hands whatever is left in AX to `exit()`, so the exit status of `size
nothere` is `printf()`'s 0 and that of `tsort < /dev/null` is `fscanf()`'s -1 - 255 (SZ-02,
TS-03). The comparators run a tool with standard output on `/dev/full` for that (`size/full`,
`tsort/full`).

`mu_trap()` is the refusal the other ports have: status 125 and a last line ending in
"refused", which the comparator counts apart (what the port wrote must be a prefix of what
the original wrote). All four use it for a directory named as a file - the original reads
the directory's entries, the host's `fopen()` of a directory succeeds and `fread()` fails.

### Where the limits are

- **`nm`'s slots.** A file that is neither archive nor object is not closed (NM-04), as in
  `ranlib` (RL-02) - but `nm` runs on, and the 18th such file goes to the 21st `FILE`, at
  data 1d10, which is on the stdin buffer behind libc.a's table of twenty. The original then
  ends "out of memory" (status 2) or says "bad format" for ever; the port refuses from the
  18th (`nm/slots17` .. `slots25` were the cases that showed it).
- **`nm`'s memory.** The table of an object is one block grown by `realloc()`; 1000 and
  2000 symbols pass (`nm/big1000`, `big2000`), and the port refuses beyond `NM_MAXSYM` = 2000
  rather than guess where the heap and the stack of the 64K segment meet.
- **`tsort`'s heap.** The accounting of `malloc()` is V7's: `(n + 3) >> 1` words with their
  header, so an item of 8 characters costs 12 + 10 + 6 = 28 bytes (name, node, predecessor).
  The first limits in the port were estimates (`TS_HEAP` 0x8000, then 0xA000, which
  refused a chain of 1500 pairs); the measurement on the original is a chain of 2010 pairs that
  sorts and one of 2011 that ends "too many items", so about 56K of blocks fit. The port stops
  at 54K (0xD800). The measurement
  could not be made with predecessors only: a failing `malloc()` of a predecessor list is
  not tested (TS-04) and the list is written to address 0, so a graph of 100 nodes and 9,121
  edges runs to the end with the same output - the failure is silent. Only `index()` says "too
  many items".
- **`tsort`'s scan table.** `__sctab` is indexed by the character; the table has 128 entries
  (data 1be8 .. 1c67) and its separators are 9, 10 and 32 (the entries with the bit 1; CR,
  VT and FF are none). A byte of 0200 or more reads whatever follows - the string `(null)` at
  1c68 and the stdio tables - so the port refuses such a byte (TS-02). `main()`'s frame is
  modelled byte for byte (`follows[50]`, `precedes[50]`, `x`, `j`, `input`), because an
  item of 50 characters or more runs on through all of it (TS-01): the port reproduces up to
  53 characters in the first place and 103 in the second, where the `FILE` pointer is
  overwritten, and refuses beyond.

### `lorder` is the original

The script is the original's text with three changes (`src/mutos_lorder/README.md`): `nm` is
`$MUTOS_ROOT/bin/nm`, the three tools of the pipeline are the host's `sed`, `sort` and `join`
in the C locale, and the exit status of `nm`, which a pipeline loses, goes through a file so
that a refusal of `mutos_nm` (125) ends `lorder` with 125 before it prints anything. The
comparator runs the original script in the same shell, with the emulated `nm` as a wrapper in
the root of its case.

One mistake of mine stood for a while in the README and in the script's comment: the pair
`a b` was described as "a defines a symbol that b uses". The manual says it the other way
(the first file contains external identifiers defined in the second), and so does the script:
`join $symref $symdef` prints `refmember defmember` after the symbol is cut off - the user
first, so that `ld` finds the member that defines what it needs after the one that needs it.
`tests/mutos_binutils/check_tools.py` caught it, because it derives the pairs from the symbol
tables itself.

### What the checks are

`utilcmp.py cases` runs 1,118 cases on the emulated originals and the ports (a case is a
directory and a few steps); `utilfuzz.py` makes its own objects and archives. `check_tools.py`
(in `make test`, no emulator) is the independent reading: it parses the a.out headers and
symbol tables of `crt0.o`, the 167 objects of libc.a and a program the ported `cc` makes, and
compares what `size` and `nm` print with what it computes (the type letters, the three sort
orders, `-g`, `-u`, `-o`), the `__.SYMDEF` of `libc.a` with the table `nm -g` gives (the
external symbols that are defined - ranlib leaves out the commons, which `nm` shows as `C`),
a stripped program (no symbols, the flag set, the file as long as header, text and data),
`tsort` on small graphs and `lorder libc.a | tsort` (each of the 167 objects once).

### Two notes on the working method

- A background command written as `( cmd1; cmd2 ) &` in the tool's shell ended with the shell:
  the log showed the first line only. The fix is to run the command itself in the background.
- The measurements that settled the limits (chains of 2010, 2011, 2025, 2040, 2060 pairs;
  edges 5,000 to 9,121) take 30 seconds each on the emulator; they were run two at a time and
  the results kept in the notes above, not in a test: `utilcmp.py cases tsort` has the chains of
  1900, 1974 and 1975 (the port's limit), 2010 and 2011 (the original's) as cases.

## The ports of `ed` and `em` (2026-11-02)

Step 9 of `docs/TOOLCHAIN_PLAN.md`. The project owner asked for the two editors with one hard
requirement: the MUTOS kernel's makefile must work with them - it configures itself with
`ed - Makefile <eddep` (the machine targets `7100`, `7150`, `1834`, 34 option targets,
`depend`) and post-processes the preprocessed `mch.c` with `em mch.i <fakeawk >/dev/null`
(`1`, `1,/\.globl/-1d`, `g-0x-s--/-gp`, `g-0X-s--/-gp`, `w`: the C preprocessor's hex constants
`0x..` into the assembler's `/..`). Both files are in `tests/mutos_ed/kernel/` as given.

### `ed` is v7's, with two changes - found by compiling v7

As for `make` (step 7), the first try was to compile v7's `ed.c` with the project's own
`cc -O -s` and to compare the result with the original binary. It differed in two places,
which an instruction diff (capstone, the addresses masked) showed as an insertion in
`command()` near `case 'j'` and one in `move()`. Variants of the two pieces of C were compiled
until the binary was byte for byte the original - the last two bytes of difference
(`cmp word ptr [addr1], 0` against `cmp dx, 0`) gave the exact form:

    case 'j':
        if (addr2==addr1) {
            if (addr1==0)
                addr1 = dot;
            addr2 = addr1+1;
        }

and in `move()`, before the marks are cleared, `if (adt==addr1) return; if (adt==addr1-1)
return;`. So the original is v7's `ed.c` with these two changes, nothing more; the symbol
table of the rebuild is `tests/realbin/edmap.txt`. The port is that source with the 8086's
representation made explicit: the line table's pointers as 16-bit addresses (`LA()`, `PD()` -
the compiler's pointer difference is `sub`, `sbb dx`, `idiv 2`: exact -, `LW()` checks that a
word is inside the table), the bss arrays `savedfile` .. `expbuf` as one array with checked
reads and writes, signed chars. `_zero` (0x4104) was measured under the emulator, before and
after the table grew: `realloc()` after `free()` keeps the block where it is, since nothing
else in `ed` calls `malloc()`.

### `em` has no source - found by matching ed

`em` (0411, 27K of text) was matched function by function against the rebuilt `ed`
(prologues `push bp; mov bp, sp` as starts, the instruction sequences with the addresses masked,
difflib's ratio): 33 functions at 1.00, ten between 0.8 and 0.99 - each diffed instruction by
instruction against ed's, with the data addresses mapped through the matched functions (the
same instruction in both naming `_zero` gives em's address of `_zero`) -, and the rest em's own:
`main()`, `commands()` (2,440 bytes, a switch hashed by `c % 10` with a table in the text),
an input reader with a buffer of its own (`rdchr()`: 128 bytes at a time from a terminal, one
otherwise, the log written, `-r`'s log read and echoed through stdio), `makelog()`, `ask()`
("sure? ", reading `read(0, buf, 128)` itself), `confirm()` and `mark()` for `z`, the help, and
the screen mode (from 30d8 on, half of the text: ANSI sequences, the A7100's function keys,
menus). `tests/realbin/emmap.txt` has all of it. The line mode is what the kernel's makefile
needs and what the port is; `o` is refused. With the real `mch.i`
(`tests/mutos_cpp/c/mch.i.golden`) the emulated `em` and the port both give
`tests/mutos_as/kernel_opt/mch.s` byte for byte - the real-hardware chain closes: `cc -P` with
the kernel's 7100 options (the very `-D` flags the cpp golden was made with) gives `mch.i`, em
gives `mch.s`, `as` gives `mch.o.golden` (through `cc -c`, which runs `as -gC`, without the
five local `L` symbols).

### What the emulator cannot answer

`ed` needs no terminal but for the encryption; `em` asks `gtty()` before every read of its
input, for its log and for its screens. The emulator's `ioctl()` is always "not a tty", it
has no `pipe()` or `dup()`, and its `fork()` does not run the child: `!` (both), `|`, `z`'s
answers from the standard error, the log and `-r` from a terminal were read in the binary, and
`!`, `|` are checked against that reading in `tests/mutos_ed/check_editors.py`. Two things of
the comparator matter: the script is a file for most cases, because the editors seek the
standard input to its end after an error (v7's `lseek(0, 0L, 2)`: a script ends at its first
error) - and a pipe as well (`edcmp.py`'s `|pipe` cases, most of `edfuzz.py`'s), which the
seek cannot skip, so that a random script goes on past its errors; the emulator's standard
input for that is a `BytesIO` that refuses `seek()`. And `eof_limit` stops the original's
endless reads (em's "sure?" and `z` at the end of their input) quickly.

### What the first runs found

The ports agreed with the originals at the first full run but for two things, both of the
port: em's failed substitution is "??" - `error("?")` where ed has `error(Q)`, not seen in the
first reading -, and the temporary file's host path was kept in the static buffer that
`mutos_path()` fills, which the help command's path overwrote: `quit()` unlinked the wrong
file and left `tmp/eXXXXX` behind (`strdup()` now, in both). The eight-bit cases showed
EM-08 on the emulator (`s/Q/\337/` puts `_`), the end-of-script cases EM-05 and EM-06.

### The kernel's makefile, without an emulator

`check_editors.py` builds a kernel tree (`conf/` with the makefile, `mdep/` with `mch.c` and
`fakeawk`, `h/` with the kernel headers of `tests/mutos_cpp/h/`, a small source with
`#ifdef <option>` for each option so that the targets' `touch` has files) and runs the targets
through `mutos_make`. Its expectations are an independent reading of the eddep scripts in
Python (`configure()`, `option()`, `depend()` - the `g/re/+,+4s/..` of the machine targets is
"the four lines behind the heading"; `s/ *$/ X/` after a `g` acts on the last line the `g`
matched). The recipes need the host's `/bin/sh` (`set -x`, `${X+..}`, `eval`) and, for
`depend`, `/bin/grep` and `sed`.

---

## The MUTOS kernel, cross-built (2026-11-07)

With steps 0 to 9 done, the project owner wanted to test the whole toolchain before
going on: build a MUTOS kernel on Linux with the kernel's original `conf/Makefile`,
unchanged, and his kernel tree (`~/sys` on his machine; not in the repository). The
makefile he attached was `tests/mutos_ed/kernel/conf.Makefile` with the dependency
lines of `make depend` appended - the first 306 lines the same, then 546 lines of
dependencies.

### Checked first with the repository's own material

Before the owner's run, a kernel tree was put together in the sandbox (Ubuntu 24.04,
`/bin/sh` dash, as on the owner's machine): the attached makefile, `tests/mutos_cpp/h/`
as `h/`, `mch.c` and `fakeawk`, the thirteen real kernel sources the tree has (the nine
of `tests/mutos_cc/11_kernel/`, their `#include "x.h"` made `"../h/x.h"`, and `main.c`,
`sys.c`, `tty.c`, `v30ide.c` of `tests/mutos_cpp/c/`), and a one-line stand-in for each
of the other 48. `mutos_root/bin/make` without a target, from a clean environment:

- 62 `cc` calls - `cc -c -O -K1024 -DM7100 -DASK -DIFSS -DV24 -DV30IDE` for 58
  sources, the same without `-O -K1024` for `c.c` and `symtab.c`, `cc -P`, `em` and `cc
  -c` for `mch` -, then `Make:  Don't know how to make arith.a.  Stop.`: the kernel's
  `conf/arith.a` is no source's product, and the repository has none.
- The goldens answered what it holds: over the 61 `kernel_opt/` objects (`nm -g`),
  the names referenced and defined by none are `lmul`, `ldiv`, `lrem`, `almul`,
  `aldiv` (in `libc.a`) and `_locking` (`sysx.o`'s system-call table), `_locked`
  (`sys2.o`), `_unlckf` (`fio.o`) - besides `_etext`/`_edata`, which `ld` defines,
  and `_copymem`, `_mon_go`, `_mon_jp`, `_montest` of objects the 7100
  configuration does not link (`ramfl.o`, `kdebug.o`). `fio.c` calls `unlckf()`
  without an `#ifdef`, so `arith.a` had to hold the three as well. With an `arith.a`
  of `libc.a`'s five members and a stand-in for the three, the link ran.
- The thirteen real sources, compiled by the makefile's recipes, gave the
  `kernel_opt/` objects (text, data, relocation; the symbols without the `L` ones) -
  `acct.o`'s golden is empty, `acct.c` being all `#ifdef SYSACCT`, so even its
  stand-in matched. That settles that `kernel_opt/` was compiled with this
  configuration.
- The 61 `kernel_opt/` objects copied over the built ones: `make` linked them
  (`ld -i`, 0411, `48256+8288+44600`), a second `make` said `` `mutos' is up to
  date.``, `touch ../h/v30ide.h` made the dependency rules touch `v30ide.c` and `mch.c`
  and rebuilt the two objects and the kernel. An empty `arith.a` ends the link with
  `ld:arith.a: Premature EOF`; a plain `make` (GNU) runs the host's `gcc`, which stops
  at `-K1024`.
- Bytes 0x80 and up in comments and strings compile.

`scripts/kcmp.py` was written for the comparison: header but the symbol table's size,
text and data, relocation with an external entry named by its symbol (the tables
differ by the `L` symbols), the symbol tables apart. The guide, `docs/KERNEL_BUILD.md`,
was then followed step by step on the owner's machine.

### The owner's run

- `arith.a` (1989): `locking.o` - `_locking`, `_locked`, `_unlckf`, `_deadloc`,
  `_lockadd`, `_lockall`, `_lockfre` - and `aldiv.o`, `almul.o`, `alrem.o`, `ldiv.o`,
  `lmul.o`, `lrem.o`, without `__.SYMDEF`. The guessed contents were right; `ld`
  reads an archive without a table member by member, and an `arith.a` built that way
  (`locking.o` first) linked in the sandbox without a message.
- The build: 62 `cc` calls, 55 sources touched by the dependency rules (the headers
  were newer than the sources), no message, exit status 0, 1.2 s; `size`:
  `50496+8288+44600 = 103384b`. Data and bss are those of the sandbox's link of the
  goldens; the text is 2,240 bytes longer, `locking.o`'s 2,264 for the stand-in's 24.
- `kcmp.py` against `kernel_opt/`: `same: 61`. `msdos.o` among them settles `-K1024`
  too: its 114-byte frame is a plain `sub sp`, where `c1`'s default threshold of 100
  calls `chkstk`.
- The kernel against the original build's `conf/mutos` (a second tree on the owner's
  machine): the same MD5 sum, `5f60bb499b26df4d4adb6c82dd928b2e`.

What that covers: `mutos_make` with the kernel's makefile as the hardware's `make` ran
it (the shell in `SETOPT`, `$*`, the dependency rules, the default target); `cc` with
`-K1024` and every pass on 61 sources, 48 of them never compiled in the repository
before; `em` on the real `mch.i`; `ld -i` on 61 objects and an archive without a table
of contents - the first 0411 output of `mutos_ld` compared with a link made on the
hardware (`STATUS.md`, open item 1); and the explanation of the `L` labels by `-C`
(open item 6): the original kernel build ran `cc -c`, as this one did.

A note on the working method: the guide said `cp -a ~/sys ~/sys_cross`; a `mv` instead
would have left no original to compare with, so the guide now says why the copy.

## The port of `as` (2026-12-02)

Step AS of `docs/TOOLCHAIN_PLAN.md`, decided by the project owner on 2026-12-01
(decision 9): the last re-implementation of the chain replaced by a port of its
original, `mutos_as`'s extensions kept - `-1`, `-F`, `-H`, L-05.

### Reading a binary without a v7 source

`as` (0411, text 26,944 bytes) has no counterpart in v7, whose `as` is the
PDP-11's. What could be recognized was recognized first: crt0; `yyparse()`, v7's
yaccpar, by its shape - which also gave the tables' places in the data
(`yyexca`, `yyact`, `yypact`, ...), and from the tables, by simulating the parser
over every state, the grammar the binary was made from (`astables.py
--grammar`: 152 rules, 22 nonterminals); at the end of the text an old
`libc.a` - every function with `chkstk`, a stdio that `malloc()`s a buffer for
every file but stdout and stderr, a `fprintf()` without `_stbuf()` -, matched
against the tree's `libc.a` where it could be and read where it differed. In
between, 44 functions of `as`'s own, named by what they do: `main()` and the
code, the lexer and the symbols (`tests/realbin/asmap.txt`). The grammar's
150 actions are inline in `yyparse()`; the port has them as `action()`.

The representation is the one of `c2`, `make` and `ed`: the 64K data segment as
an image with an attribute per byte, the original's globals at their addresses,
its heap from its break, 16-bit words, signed chars. It earned its keep at once:
the original runs past buffers - a statement of more than 100 bytes runs the
listing buffer into the line pointer, a third indexed operand runs the operand
pool into the line, a long name runs the name buffer into stdout's buffer -
and all of that simply happens in the image as it happens in the original.

### New forms in an old parser

`-1` needs forms the original grammar does not have (`push #n`, `imul r,*n`,
`enter`), and a yacc parser cannot learn a form without new tables. Rather than
write the tables by hand, `tests/realbin/asgram.py` makes them as v7 yacc does -
the LALR(1) lookaheads, the default reductions, the conflicts resolved as v7
resolves them, the packing of `yyact` and the bases of `yypact` - and the first
thing it is asked is the original grammar: its tables must be the binary's.
They were not, at first, in two places (the accept state's default, a goto into
a state numbered differently), and are now; `astables.py --check-v30` proves it
on every run by a one-to-one map of the states. The grammar with the twelve
rules of `-1` then gives `v30/v30tab.c`, and a simulation relation shows that
it parses everything the original parses the original's way - it differs only
where the original reports a syntax error. Without `-1` the binary's own tables
are used.

### What the comparison found

- **A directory as input.** The host's `open()` takes a directory for reading;
  the emulator's does not (for `as` it reads no directories, `read_dirs`), and the
  original then says it cannot open its input. The port refuses the open as the
  oracle does. (v7's kernel would open it, and `as` would read the entries as
  text - not measured, as nothing of the hardware's is at hand for it.)
- **The memory between the break and the stack.** The emulator maps the whole
  segment, zeros; the original reads there when a long name's hash sum is
  negative and the bucket is a word below the hash table (AS-15) - a word of its
  data, sometimes one that points into that free memory. The port first trapped
  there, then made the band zero memory - and, after measuring how deep the
  original's stack ever goes (0x2b6 bytes below the argument words: the segment
  below them filled with a pattern, every golden with and without `-gCl`, every
  case, the fuzzers' cases; only crashing runs go further), the band down to the
  port's own data below its frames.
- **Byte 0351.** The class table is indexed by the low seven bits, so `0351`
  starts a name; its hash is -23, its bucket `nsym`, two words below the table:
  the new symbol's address becomes the symbol count, and appending to the list
  through `symtail`, still 0, writes word 8 - crt0's far pointer, through which
  every system call goes. That is AS-14's crash, and AS-15's mechanism.
- **AS-06, read.** An operand `(bp)` gets its zero displacement written into the
  last value made, and before the first value that pointer is 0: words 0 and 2
  of the segment, crt0's far pointer for growing the stack. The first `atof()`
  is the deepest frame, its `chkstk` calls through the pointer, and the program
  starts again. The port refuses at that call.
- **Pass 2's stale type** (AS-17): an illegal relocatable expression leaves
  `pass2()`'s local for the type as the stack held it - `6752`, `chkstk`'s far
  return address, before the first expression.
- **The overflow message** (AS-03). First kept as a refusal; then SI traced at
  `__ovfl` under the emulator: it points at the operand of the `fmuld` that
  overflowed, in `atof()`'s frame, and the frame stands at a fixed depth below
  the argument words. `fltconst.c` already re-enacted `atof()` step by step; it
  now also says which product overflowed and what the three doubles held, and the
  port prints the frame as the original does - refusing only where the text runs
  past `atof()`'s argument into what earlier calls left.

### The tests that had spelled the re-implementation

Three tests had the re-implementation's words in them, and follow the
original's now: `check_switches.sh` (the range error of `-1`, the original's
"Short jump out of range"), `check_v30.py` (the same message), and
`check_accounting.py`, which compares runs with and without `-H`: `as` names its
input in its error count, and `cc`'s input is a temporary name with the process
number - the accounting now takes those names as one, as `cccmp.py` does.
`check_rules.py` flagged `-1`'s files in `asrules/` as rules without a row: `-1`
is an extension of the language, not a correction, and moved to
`src/mutos_as/v30/`. And the check on a fresh clone found what the working tree
hid: the original `as` needs `/tmp` for its intermediate file - without it it
writes through a null FILE and loops, the port refuses -, and the corrected
`libc.a` is built before the build's MUTOS root exists; its tools now give `as`
a root of their own.

### A note on the working method

The old assembler's `-1` objects had made the kernel that booted on the A7100,
so the port's `-1` output was compared with them on every C source of the tree
(488 compilations: the same objects, the same report). Against the original
there is nothing to compare `-1` with; against the evidence of the hardware
there is.
