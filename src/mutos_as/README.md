# mutos_as - the MUTOS 1700 assembler, ported from the original binary

`mutos_as` is the port of the original MUTOS 1700 `as`
(`mutos/mutos_bin/as.golden.base64.txt`: 0411, text 26,944 bytes, data
27,564, stripped).

The binary has no v7 counterpart - v7's `as` is the PDP-11's -, so the
binary is the specification and the original under the emulator
(`tests/realbin/mutosemu.py`) the oracle, as for the ports of `c0`, `c1`,
`c2` and `ld`. In the original mode (`-H`, `MUTOS_MODE=original`) the port
does what the original does, its bugs included (`docs/MUTOS_ORIGINAL_BUGS.md`,
AS-01 to AS-20), and refuses where the original's output depends on state it
does not model: exit status 2 and one line, `as: <what> - the original
depends on state the port does not model here; refused`. The corrected mode
is the default (below). The manual pages are `man/mutos_as.1` (the command)
and `man/mutos_as.7` (the language).

## The files

| File | What |
|---|---|
| `as.h` | The memory image and its accessors, every global's address, the structures' offsets, the tokens; the method (a 64K data segment `am[]` with an attribute per byte, 16-bit pointers and ints, signed chars). |
| `as1.c` | `yyparse()` - v7's yaccpar on the binary's tables - and the grammar's 150 actions (pass 1: the intermediate file). |
| `as2.c` | `main()`, the code (ModRM, bytes, values, relocations, strings, floating constants), the end of a statement, the expressions, pass 2 (the object), the symbol table. |
| `as3.c` | The lexer, the numbers and names, the keyword tables (directives, instructions, registers), the messages, the symbol lookup. |
| `aslib.c` | crt0's work, the system calls, `sbrk()`, and the old `libc.a` the binary was linked with - stdio with its buffers on the image, `_doprnt()`, `malloc()`, `mktemp()`, the string functions, `atof()` (through `fltconst.c`). |
| `asdata.c` | The binary's initialized data (generated: `tests/realbin/astables.py --c`). |
| `fltconst.c`, `fltconst.h` | `atof()` on the binary's floating-point runtime, re-enacted step by step - also used by `c1`; it also says which product overflowed and what `atof()`'s frame held (AS-03). |
| `fltconst_test.c` | `fltconst_test`: reads `f <text>`/`d <text>` lines and prints what `.float`/`.double` store, or why the text is refused (`SYNTAX`, `ROUNDING`, `RANGE`, `UNKNOWN`) - for `tests/mutos_as/float_coverage/fltmodel.py check` and `libcatof.py check`. |
| `asrules/` | The switches `-F`, `-H` (`MUTOS_MODE`) and `-1`, and the rules of the corrected mode (`docs/RULES.md`): L-05 and the corrections of the original's own bugs, AS-03 to AS-20 (`as_03.c` ... `as_20.c`; AS-06 with AS-10); `asrules.c` also has the check of pass 2 for a byte whose value only pass 2 knows, which `-1`'s `push` and `imul` and AS-18 share. |
| `v30/` | `-1`: the 80186/V30 instructions - an extension of the language, not a rule; `v30tab.c` the parser's tables with its forms (generated: `tests/realbin/astables.py --v30`). |

`tests/realbin/asmap.txt` maps every function of the binary to its text
offset and its file here; `tests/realbin/asdis.py` disassembles one.

## How the binary was read

What could be recognized was recognized first: crt0; `yyparse()`, v7's
yaccpar, by its shape - which also gave the tables' places in the data
(`yyexca`, `yyact`, `yypact`, ...) -, and from the tables, by simulating the
parser over every state, the grammar the binary was made from
(`astables.py --grammar`: 152 rules, 22 nonterminals); at the end of the text
an old `libc.a` - every function with `chkstk`, a stdio that `malloc()`s a
buffer for every file but stdout and stderr, an `fprintf()` without
`_stbuf()` -, matched against the tree's `libc.a` where it could be and read
where it differed. In between, 44 functions of `as`'s own. The grammar's 150
actions are inline in `yyparse()`; the port has them as `action()`.

The representation is the one of `c2`, `make` and `ed`: the 64K data
segment as an image with an attribute per byte, the original's globals at
their addresses, its heap from its break. The original runs past its
buffers - a statement of more than 100 bytes runs the listing buffer into the
line pointer, a third indexed operand runs the operand pool into the line, a
long name runs the name buffer into stdout's buffer -, and in the image that
happens as it happens in the original. The memory between the break and the
stack is zero in the image down to the port's own data: the original's stack
never goes deeper than 0x2b6 bytes below the argument words (measured with the
segment below them filled with a pattern, on every golden with and without
`-gCl`, every case and the fuzzers' cases; only crashing runs go further), and
it reads that band where a long name's negative hash sum puts its bucket below
the hash table (AS-15).

Further behaviour the port follows:

- The original needs a `/tmp` for its intermediate file; without one it writes
  through a null `FILE` and loops - the port refuses. `mutos_as` writes it into
  the MUTOS root's `tmp/`; the tools of `src/libc_fixed/`, which run before the
  build's root exists, give it a root of their own.
- A directory as input: the emulator's `open()` refuses it (for `as` it reads no
  directories), and the original then says it cannot open its input; the port
  refuses the open as the oracle does. (v7's kernel would open it and `as` read
  the entries as text - not measured on the hardware.)

`-1` needs forms the original grammar does not have (`push #n`, `imul
r,*n`, `enter`), and a yacc parser cannot learn a form without new tables.
`tests/realbin/asgram.py` makes them as v7 yacc does - the LALR(1)
lookaheads, the default reductions, the conflicts resolved as v7 resolves
them, the packing of `yyact` and the bases of `yypact`. For the original
grammar its tables are the binary's (`astables.py --check-v30` proves it on
every run by a one-to-one map of the states); the grammar with the twelve
rules of `-1` (rules 153 to 164) gives `v30/v30tab.c`, and a simulation
relation shows that it parses everything the original parses the original's
way - it differs only where the original reports a syntax error. Without `-1`
the binary's own tables are used.

## The original's behaviour

The port reproduces all of it; the manual pages describe it for the user.
What the original does beyond them, or what is easy to get wrong:

**Options and output.** The options are read letter by letter (`-gCe`):
`-o`, `-e` (only external symbols in the symbol table), `-g` (no effect),
`-C`, `-l` (a listing `x.L`); every other letter gives `Unknown option X
ignored.` and the run goes on - the manual's `-L`, `-W`, `-D` and `-T`
included (AS-01). `-C` leaves out every defined symbol that is not global and
starts with a capital `L` - the compiler's `L<number>` labels, a `La = 5`, a
label in `.data` or `.bss` - and writes an `L` name that stays undefined after
all the others, one made external by `.globl` or `.comm` at that directive;
the symbol numbers in the relocations follow. The original `cc` always runs
`as -gC`, so `libc.a`'s 167 objects have no `L` symbols, while the kernel's
goldens, assembled without `-C`, have them; the manual's `-L` (documented, not
implemented) seems to have been what `-C` is. `asf` is the 8087 assembler
`cc -f` runs. The default output is the input name with its last character
made `o` (`prog` gives `proo`); stdin and several inputs give `Warning input
file ... does not end in .s` and `More than one input, a.s used.` with status
4. Errors are `***ERROR*** syntax error, line N` on stdout and stderr, then
`x.s: N errors.`; the exit status is 2 for errors in the source and 4 for a
file it cannot open or the floating overflow's abort. It leaves a partial
object after an error (AS-17), creates the object with mode 0666 less the
umask, and writes nothing on success.

**Words.** The table has 273 words: the 8086's (`bc` and `bnc` among them,
AS-20; `scab`, `scaw`), the 113 of the 8087, no 80186 word. A word not in the
table assembles to a word referring to an undefined external of that name
(AS-02) - a name alone on a line is a data word, which the compiler uses for
jump tables (`_ttbl:_t0`, a lone `L10003`). `hlt` is in the table and not
found (AS-05), `aam` is `D6 0A` (AS-04).

**The language.**

- Numbers are decimal (`010` is 10, `.comm _canonb,256` is 0x100); a leading
  `/` is hexadecimal (`/C2`), a trailing `.` (which `c1` always writes) changes
  nothing. `*` marks a byte, `#` a word; both are also the infix operators
  multiply and divide (`mov ax,/01*4+2`). `/` after a number, `)`, a label
  reference or `.` divides; otherwise it starts a hexadecimal number.
- Expressions have no precedence - left to right - and the operators `+ - * /
  & ! ^ << >>` (`!` is or, `^` the remainder), one unary `-`, `+` or `~` before
  an operand, 16-bit signed arithmetic for all but `+` and `-`; a shift count
  of 16 or more saturates; parentheses and a single `<` or `>` are errors;
  `name = expr` takes any expression of the symbols it knows, a symbol further
  down included (`_e = .+2`), and the symbol gets the kind of its value.
  `.=.+N` reserves N zero bytes.
- Character constants `'a'`, `'ab'`, with `\n \t \b \f \r` and `\c` for any
  other `c`; `.asciz` and `.ascii` take the escapes `\n`, `\t`, octal `\012`,
  `\\` and `\*` (with quirks at odd digits); `.asciz *string*` uses `*` as its
  delimiter, strings in `"` exist too.
- Comments start with `|` (the compiler's `|NREG n`, `|RTYP n` are comments).
  A line holds at most 127 characters; a longer one is cut and its rest read as
  a line of its own (AS-13). At least 24 labels may stand before a statement
  (the original fails at 32). A name that starts with a dot is a symbol unless
  it is one of the 21 directives (`.blkw`, `.ascii`, `.end`, `.list`,
  `.nlist`, `.insrt "file"` - ten levels -, `.targref`, `.textref` among them;
  `.dlptr` is an error). Local labels are `n$:`, referred to as `n$`
  (`man/mutos_as.7`); the numeric labels `1:`, `1f`, `1b` of other assemblers
  are a syntax error.
- The symbol table is written in the order the symbols were made, and within
  an instruction in the order they are written (`sbb _tab,#_buf2` numbers
  `_tab` first). A number alone on a line goes into the current segment; an odd
  `.bss` size is rounded up to even; each segment is rounded to an even size
  at the end of the file, not at a switch of segments.
- `.comm` and a label of one name: a label after `.comm` is taken - the symbol
  becomes the label's, in its segment, external; the `.comm` is forgotten (the
  compiler writes this for `int x;` followed by a definition of `x`, as in
  `v7/cc/c00.c`'s `isn`). `.comm` after the label is "Illegal redeclaration of
  symbol", status 2 (the object is still written, the `.comm`'s size as the
  value); of two `.comm` the last size counts; two labels are "Multilply
  defined symbol" (sic), status 2.

**Operands and encodings** (standard 8086 ModRM throughout):

- A displacement's size: a number is taken as 16 bits first (`65535.(bx)` and
  `/ff80(bx)` are short, `65536.(bx)` is 0), a `.` makes it long with a
  relocation, an absolute value of symbols defined by then is short when it
  fits (`K = 5` / `mov ax,K(bx)` is `8B 47 05`); a label, an external symbol and
  a symbol defined further down are long. For an immediate the marker counts as
  written.
- `@reg` is a register as the target of `call`/`jmp`; `@(bx)` the word at
  `[bx]` (`FF 17`), `@x` the word at an address (`FF 16`), `@disp(reg)` and
  `@(bx)(si)` likewise; `call ax` takes the register; `call (bx)` without `@`,
  and an `@` on any other instruction, are refused.
- `mov`: `B8+r iw`, `B0+r ib` for a byte register; `C6`/`C7` by the mnemonic
  (`movb`) alone; `A0`-`A3` for AL/AX with a direct address only; `8E`/`8C` for
  a segment register; the byte forms are chosen by `movb` or by a byte register
  under `mov`.
- A register's name gives only its number; the size is the instruction's - a
  word ending in `b`, or a byte register as the first register of any word with a
  byte form (`add (bx),al`, `mov al,bx`). In a byte operation `ax`..`bx` are
  AL..BL (`c1`'s `movb ax,4(bp)`), `sp`..`di` "Byte instruction cannot use
  sp"; in a word operation `al`..`bl` are AX..BX (`add ax,cl` is `03 C1`, `push
  al` is `push ax`), `ah`..`bh` "Word instruction cannot use ah" - `chkreg()`
  (text 2476) refuses only register numbers above 3. The 80186 forms of `-1`
  have no byte form and follow the same rule (`imul al,*3` is `imul ax,*3`).
  `man/mutos_as.7`, "Bytes and words".
- `and`, `or`, `xor` have no sign-extended form: `80`/`81` always. `add`,
  `adc`, `sub`, `sbb`, `cmp` take `83 ib` for any immediate but a `#` word,
  `81 iw` for that; the accumulator's short forms come first; `test` has
  `A8`/`A9`.
- A shift or rotate by 1 is `D0`/`D1`; `inc`/`dec` `40+r`/`48+r` for a word
  register only (`dec bl` is `FE`); `xchg` with AX is `90+r`, `xchgb` `86`;
  `push` of an unmarked address pushes the word stored there (`FF /6`); `pop
  al` is `pop ax`; `movb` and `cmpb` without an operand are `A4` and `A6`.
- `j` is always the short `EB rel8`, `jmp` always `E9 rel16`, `br` is `jmp`;
  the branches `beq` ... `bhis`, `blo`, `blos` are always the negated short
  jump over a `jmp` (5 bytes), the conditional jumps (`je`, ...) 2 bytes;
  `reti` is `CB` (a far return), `iret` `CF`; `rep` and `seg es` .. `seg ds`
  are prefixes on a line of their own; `imul`/`imulb` is the one-operand form.
- A short jump reaches 127 bytes ahead and 128 back; beyond that "Short jump
  out of range" (ahead) or "Value out of range" (back, and for `.+n`), to a
  symbol the file does not define "Short jump to external not allowed", to a
  data or bss label or a number "Illegal jump out of segment" or "Illegal
  intersegment jump" - status 2 each.
- Further checks of the original: "Byte instruction cannot use R",
  "Relocatable values not allowed for bytes", "Illegal relocatable
  expression", "Invalid index register" (`c1`'s `(dx)`), "Value out of range".

## The extensions

- `-1`: nine words more - the 80186's `pusha`, `popa`, `leave`, `insb`,
  `insw`, `outsb`, `outsw`, `bound`, `enter` - and the forms `push` of a
  constant, `imul` by a constant (two and three operands), a shift or
  rotate by a constant other than 1, `enter n,m`. A byte constant `*n` of
  `push` and `imul` outside -128..127 is an error ("Value out of range for
  a byte constant *n (-128 to 127)", status 2), and so is a level of `enter`
  outside 0..255, however it is written ("Value out of range for the level
  of enter (0 to 255)") - each checked in pass 1 for a number, in pass 2 for
  a value known only then (`as_byte_check()`); a shift count must be an
  absolute value known in pass 1 (else "Value error", as without `-1`) and 0
  to 31, the counts on which the 80186 (which masks the count to five bits)
  and the V30 (which does not) agree ("Value out of range for a shift count
  (0 to 31)"). The original's instructions keep their own names with `-1`
  too (no `inb`, `outb`, `movsw`, `scas`, `scasb`, `repe`, `repne`, `bloss`).
  At the end one line on stderr reports the 80186/V30 instructions written
  (`as: -1: ...`, `docs/TOOLCHAIN_PLAN.md`, decision 16), leaving out those
  of a line with an error in either pass: each place that counts an error
  (`yyerror()`, `error()`, `warning()`, `symval()`'s undefined local
  symbol) marks its line through a hook (`as_v30_error()`), and the line
  number is the same in both passes (pass 1 advances it at the end of a
  statement, pass 2 at the statement's end mark). The forms, their
  encodings and errors as the user sees them: `man/mutos_as.7`, "80186/V30
  INSTRUCTIONS".
- `-F`, `-H`, `MUTOS_MODE`: the corrected and the original mode
  (`src/h/mutos_mode.h`; the corrected mode is the default). In the corrected
  mode L-05 converts floating constants on the corrected copy of `libc.a`'s
  runtime, and the original's own bugs are corrected but AS-01 and AS-02
  (the manual pages describe the binary's options; a name alone is the
  compiler's data word): `aam` is `D4 0A` (AS-04), `hlt` is found (AS-05),
  `(bp)` gets a displacement of its own (AS-10, and with it AS-06), an odd
  segment is padded after `.bss` (AS-07), `name = sym` is evaluated in pass 2
  (AS-08), a branch to `@m` is `FF /4` (AS-11), the hash is unsigned (AS-15);
  errors where the original wrote something else without a message, crashed or
  printed garbage - a byte constant `*n` out of its form's range (AS-18; `add
  bx,*200.` is `add bx,-56` in the original), a line of more than 126
  characters (AS-13; a statement and comment of 127 are an error), `jmpi`/
  `calli` without a segment (AS-12; `jmpi off,#seg` stays), a division by zero
  (AS-09), a byte of 0200 or more in code (AS-14), `''` (AS-16), the
  overflow's message alone (AS-03), `bc` and `bnc`, which branch on the
  opposite carry (AS-20; `blo` and `bhis` are the words for a set and a clear
  carry) -; no object is left after an error (AS-17), and no intermediate file
  in `/tmp` either (AS-19). Each is a rule of `docs/RULES.md` with its triggers
  in `tests/rules/check_corrected.py`.

## The checks

- `make test`: the golden objects (`tests/mutos_as/`: 75 of 76 as the
  original, 76 with `-1`), the switches (`tests/mutos_as/check_switches.sh`),
  the compiler's output, the kernel with and without `-1`, the rules and
  their accounting (`tests/rules/`) - each correction's triggers, and every
  assembler source of the tree with `-H` and `-F` (`check_corrected.py`).
- `make check-realbin`: `astables.py --check-c` and `--check-v30`,
  `ascmp.py goldens` and `cases` against `ascmp_*.txt`, `asfuzz.py`
  (`tests/realbin/README.md`, "`as`"). Every case the original finishes, the
  port finishes the same; the ones it does not (AS-06, AS-09, crashes) are
  refused. Pinned differences: `-1`'s report, the crash of byte `0351`, the text
  of an overflow past `atof()`'s frame, an empty character constant (AS-16).
- The port's `-1` objects are those of the assembler that built the kernel
  booted on the owner's A7100 (every C source of the tree with `-1`, `-O -1`
  and without: the same objects, the same report, 332 80186/V30 instructions).
