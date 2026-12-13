# The rules of the corrected mode and of `-1`

Every change the corrected mode and the switch `-1` make to what the tools
write is a rule, and every rule is listed here (`docs/TOOLCHAIN_PLAN.md`,
section 7.2, decided 2026-11-08). The corrected mode corrects bugs of the
originals (`docs/MUTOS_ORIGINAL_BUGS.md`, decision 13); `-1` makes `c1` and
`c2` write 80186/V30 code (decision 15). Since step F5 of the plan
(2026-12-03) the corrected mode is the default; until then it was the
original's behaviour, which `-H` or `MUTOS_MODE=original` still chooses.

## Switches and environment

| What | How |
|---|---|
| The corrected mode (the default since step F5) | `-F` to `cc`, `as` or `ld`; or `MUTOS_MODE=corrected`; or neither switch nor variable |
| The original's behaviour | `-H` to `cc`, `as` or `ld`; or `MUTOS_MODE=original` |
| 80186/V30 code | `-1` to `cc` (which gives it to `c1`, `c2` and `as`), or to `as` alone |
| The rule log (a developer aid) | `MUTOS_RULELOG=<file>` |

A switch counts over the variable; of `-F` and `-H`, the last one given
counts (in `ld` wherever it stands). `MUTOS_MODE` unset or empty is the
default (`MUTOS_MODE_DEFAULT` in `src/h/mutos_mode.h`: the corrected mode
since step F5, the original's before); any value but `corrected` and
`original` is an error (exit status 1). `cc` puts the mode a switch chose into the environment of the passes it
runs, so that `c0`, `c1`, `as` and `ld` need no new argument; `-1` it gives
to `c1` (a last argument `-1`, whose characters the original ignores), `c2`
(a first argument `-1`, taken off before the original's `main()` runs) and
`as` (after `-gC`). The names were confirmed by the project owner on
2026-11-08. `src/h/mutos_mode.h` has the details.

**The checks and the default** (since step F5): every check that compares
the tools with the goldens or with the emulated originals runs them in the
original mode itself - `MUTOS_MODE=original` in their environment, or `-H` -
whatever the default; the checks of the modes run each mode by its switch
or variable, and compare a run with neither with the run of the default
mode, which `tests/rules/modes.py` names (`check_corrected.py`'s triggers of
`c1`, `ld` and `as`, `tests/mutos_root/check_root.py`'s `-lc`,
`tests/rules/check_kernel_mode.py`'s kernel sources). The records below of
the steps before F5 say "without a switch" for the original mode, then the
default.

## What a rule is

One correction (named by its bug: C1-03, LD-08, ...), one V30 rule
(V30-PUSH, V30-SHIFT, V30-IMUL) or LIBC-F, which makes `ld` take the
corrected copy of `libc.a` (below), is

- a source file of its own in its tool's rules directory, named after the
  rule (`src/mutos_cc/c1rules/c1_03.c`), with one function
  `rule_<name>()` (`rule_c1_03()`);
- reached through one line in the ported code, its hook, which names the
  rule in its comment (`/* EXTENSION: C1-03, docs/RULES.md */`);
- a row of the register below.

A correction of `libc.a`'s runtime that a tool re-enacts is a rule of
that tool named after the bug of `libc.a` (L-01 ...; "The tools follow
the copy" below) - one rule per tool, so that L-05 has a row, a file and a
hook in `c1` and in `as`.

Taking a rule out is deleting its file, its hook and its row; the
Makefiles compile every file of a rules directory. `scripts/check_rules.py`
(in `make test` and `make check-docs`) checks that the three agree and that
each correction's entry in `docs/MUTOS_ORIGINAL_BUGS.md` names this file.

A rule is in one of two states:

- **diagnostic** - its hook reports in the rule log when the original's
  wrong path is taken ("met"); what the tool writes is the original's in
  either mode. Step F0 put such hooks at the sites of the bugs that steps
  F1 and F2 correct, to learn which of them real code meets.
- **active** - in its mode (`-F`) or under its switch (`-1`) it changes
  what the tool writes ("applied"); otherwise it reports as a diagnostic
  one does.

## The register

| Rule | Tool | Switch | State | File | Hook | Record |
|---|---|---|---|---|---|---|
| CC-01 | cc | `-F` | active | `src/mutos_cc/ccrules/cc_01.c` | `src/mutos_cc/ccport/cc.c`, `copy()`: a name about to be copied into `ts[]` or a block - one that would run past it gets a new block first | [CC-01](MUTOS_ORIGINAL_BUGS.md) |
| C0-09 | c0 | `-F` | active | `src/mutos_cc/c0rules/c0_09.c` | `src/mutos_cc/c0port/c00.c`, `symbol()`'s `#` case: a character of a `# line`'s file name copied into `filename[64]` - from the 64th on dropped, where the name's 0 must go | [C0-09](MUTOS_ORIGINAL_BUGS.md) |
| C1-01 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_01.c` | `src/mutos_cc/c1port/c10.c`, `cexpr()`: the template of a row once matched | [C1-01](MUTOS_ORIGINAL_BUGS.md) |
| C1-02 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_02.c` | `src/mutos_cc/c1port/c12.c`, `acommute()`: a product or AND that folds to 0 | [C1-02](MUTOS_ORIGINAL_BUGS.md) |
| C1-03 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_03.c` | `src/mutos_cc/c1port/c10.c`, `delay()`: before the tree without its postfix `++`/`--` is compiled | [C1-03](MUTOS_ORIGINAL_BUGS.md) |
| C1-04 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_04.c` | `src/mutos_cc/c1port/c10.c`, `rcexpr()`: the second try of a tree, through `regtab`, before its value is put where the table wants it - a floating assignment operator pushed (`sptab`) | [C1-04](MUTOS_ORIGINAL_BUGS.md) |
| C1-05 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_05.c` | `src/mutos_cc/c1port/c10.c`, `sreorder()`: an assignment operator on a name hoisted, compiled for its effect | [C1-05](MUTOS_ORIGINAL_BUGS.md) |
| C1-06 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_06.c` | `src/mutos_cc/c1port/c10.c`, `cexpr()`: the template of a row once matched | [C1-06](MUTOS_ORIGINAL_BUGS.md) |
| C1-07 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_07.c` | `src/mutos_cc/c1port/c12.c`, `lconst()`: a long constant shifted by a constant, the count | [C1-07](MUTOS_ORIGINAL_BUGS.md) |
| C1-08 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_08.c` | `src/mutos_cc/c1port/c11.c`, `cbranch()`: its call of `longrel()` for a long value or a relation of longs | [C1-08](MUTOS_ORIGINAL_BUGS.md) |
| C1-09 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_09.c` | `src/mutos_cc/c1port/c10.c`, `rcexpr()`: on entry, the tree, its table and its register - compiled under an attempt ("Attempts" below) | [C1-09](MUTOS_ORIGINAL_BUGS.md) |
| C1-10 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_10.c` | `src/mutos_cc/c1port/c1lib.c`, `c1_atof()`: a floating constant's `atof()` overflowed after the first - `fpeintr()` re-armed, the message and the constant 1.0 again | [C1-10](MUTOS_ORIGINAL_BUGS.md) |
| C1-11 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_11.c` | `src/mutos_cc/c1port/c12.c`, `optim()`: a tree whose left operand is a bit-field, before it goes to `lvfield()` - the word's address pinned where it has a side effect ("Pins" below) | [C1-11](MUTOS_ORIGINAL_BUGS.md) |
| C1-12 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_12.c` | `src/mutos_cc/c1port/c12.c`, `optim()`: a relation of two int constants, before `const_()` folds it | [C1-12](MUTOS_ORIGINAL_BUGS.md) |
| C1-13 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_13.c` | `src/mutos_cc/c1port/c12.c`, `optim()`: a relation of a long constant and an int one, where the int constants are folded | [C1-13](MUTOS_ORIGINAL_BUGS.md) |
| C1-14 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_14.c` | `src/mutos_cc/c1port/c12.c`, `optim()`: a relation compared with 0 by `<` or `>=`, folded to 0 or 1 | [C1-14](MUTOS_ORIGINAL_BUGS.md) |
| C1-15 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_15.c` | `src/mutos_cc/c1port/c11.c`, `cbranch()`: a relation before it is compiled through `cctab` | [C1-15](MUTOS_ORIGINAL_BUGS.md) |
| C1-16 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_16.c` | `src/mutos_cc/c1port/c12.c`, `optim()`: the same fold, C1-14's result | [C1-16](MUTOS_ORIGINAL_BUGS.md) |
| C1-17 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_17.c` | `src/mutos_cc/c1port/c10.c`, `cexpr()`: the template of a row once matched | [C1-17](MUTOS_ORIGINAL_BUGS.md) |
| C1-18 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_18.c` | `src/mutos_cc/c1port/c12.c`, `unoptim()`'s `AMPER` case: `&` of op 89 (`STARC`), which `hardlongs()` makes for a long `*=`, `/=`, `%=` - the addition it was made of, typed as the address | [C1-18](MUTOS_ORIGINAL_BUGS.md) |
| C1-19 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_19.c` | `src/mutos_cc/c1port/c10.c`, `rcexpr()`: a call's floating value pushed, the register returned | [C1-19](MUTOS_ORIGINAL_BUGS.md) |
| C1-20 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_20.c` | `src/mutos_cc/c1port/c12.c`, `optim()`: the operator a relation compared with 0 is folded by | [C1-20](MUTOS_ORIGINAL_BUGS.md) |
| C1-21 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_21.c` | `src/mutos_cc/c1port/c12.c`, `lvfield()`: an assignment operator on a field made one on the field's word, before it is optimized - the word's address pinned where it has a side effect ("Pins" below) | [C1-21](MUTOS_ORIGINAL_BUGS.md) |
| C1-22 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_22.c` | `src/mutos_cc/c1port/c10.c`, `cexpr()`: the template of a row once matched | [C1-22](MUTOS_ORIGINAL_BUGS.md) |
| C1-23 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_23.c` | `src/mutos_cc/c1port/c12.c`, `lvfield()`: an assignment operator on a field made one on the field's word, before it is optimized | [C1-23](MUTOS_ORIGINAL_BUGS.md) |
| C1-24 | c1 | `-F` | active | `src/mutos_cc/c1rules/c1_24.c` | `src/mutos_cc/c1port/c10.c`, `cexpr()`: the template of a row once matched | [C1-24](MUTOS_ORIGINAL_BUGS.md) |
| L-01 | c1 | `-F` | active | `src/mutos_cc/c1rules/l_01.c` | `src/mutos_cc/c1port/c1lib.c`, `c1_itod()`: the double of an int constant made (`unoptim()`'s ITOF, `doinit()`) | [L-01](MUTOS_ORIGINAL_BUGS.md) |
| L-03 | c1 | `-F` | active | `src/mutos_cc/c1rules/l_03.c` | `src/mutos_cc/c1port/c1lib.c`, `c1_dtoi()`: a floating constant from 2\*\*15 to 2\*\*16 in magnitude converted (`doinit()`) | [L-03](MUTOS_ORIGINAL_BUGS.md) |
| L-04 | c1 | `-F` | active | `src/mutos_cc/c1rules/l_04.c` | `src/mutos_cc/c1port/c12.c`, `lconst()`: a long constant expression folded (`/`, `%`) | [L-04](MUTOS_ORIGINAL_BUGS.md) |
| L-05 | c1 | `-F` | active | `src/mutos_cc/c1rules/l_05.c` | `src/mutos_cc/c1port/c1lib.c`, `c1_atof()`: a floating constant's text converted (`getree()`) | [L-05](MUTOS_ORIGINAL_BUGS.md) |
| L-05 | as | `-F` | active | `src/mutos_as/asrules/l_05.c` | `src/mutos_as/aslib.c`, `c_atof()`: the text of a `.float` or `.double` converted (`do_float()`) | [L-05](MUTOS_ORIGINAL_BUGS.md) |
| AS-03 | as | `-F` | active | `src/mutos_as/asrules/as_03.c` | `src/mutos_as/aslib.c`, `c_atof()`: `atof()` of a `.float`'s or `.double`'s text overflowed - `onfpe()`'s message with an empty second string, not `atof()`'s frame | [AS-03](MUTOS_ORIGINAL_BUGS.md) |
| AS-04 | as | `-F` | active | `src/mutos_as/asrules/as_04.c` | `src/mutos_as/as1.c`, `action()`, rule 38 (a word without operands): the word's opcode written - `aam`'s `D4`, not the table's `D6` | [AS-04](MUTOS_ORIGINAL_BUGS.md) |
| AS-05 | as | `-F` | active | `src/mutos_as/asrules/as_05.c` | `src/mutos_as/as3.c`, `lookop()`: a word the search missed looked for in the whole table - `hlt` and `fcomsp`, whose entries stand out of order | [AS-05](MUTOS_ORIGINAL_BUGS.md) |
| AS-07 | as | `-F` | active | `src/mutos_as/asrules/as_07.c` | `src/mutos_as/as2.c`, `pass2()`: the odd text and data padded, with their relocation words, whatever segment came last | [AS-07](MUTOS_ORIGINAL_BUGS.md) |
| AS-08 | as | `-F` | active | `src/mutos_as/asrules/as_08.c` | `src/mutos_as/as1.c`, `assign()` (rules 7 and 8): a plain symbol not defined yet on the right of `name =` made `sym+0`, evaluated in pass 2 | [AS-08](MUTOS_ORIGINAL_BUGS.md) |
| AS-09 | as | `-F` | active | `src/mutos_as/asrules/as_09.c` | `src/mutos_as/as2.c`, `eval()`: `/` or `^` by 0, or -32768 by -1, which the 8086's `idiv` traps on - an error of the expression, the value 0 | [AS-09](MUTOS_ORIGINAL_BUGS.md) |
| AS-10 | as | `-F` | active | `src/mutos_as/asrules/as_10.c` | `src/mutos_as/as1.c`, `action()`, rule 117 (an operand of index registers alone): `(bp)`'s displacement 0 in a value of its own, not the last one made - which also ends AS-06 | [AS-10](MUTOS_ORIGINAL_BUGS.md) |
| AS-11 | as | `-F` | active | `src/mutos_as/asrules/as_11.c` | `src/mutos_as/as1.c`, `action()`, before its switch: rules 69 to 71, a branch to an indirect address - the `jmp` it skips to written `FF /4`, not `EA` | [AS-11](MUTOS_ORIGINAL_BUGS.md) |
| AS-12 | as | `-F` | active | `src/mutos_as/asrules/as_12.c` | `src/mutos_as/as1.c`, `action()`, rule 59 (`jmpi` or `calli` of a plain expression): an error, nothing written - the far jump with its segment is rule 58's `jmpi off,#seg` | [AS-12](MUTOS_ORIGINAL_BUGS.md) |
| AS-13 | as | `-F` | active | `src/mutos_as/asrules/as_13.c` | `src/mutos_as/as3.c`, `getch()`: a line read - one longer than the buffer holds (126 characters and the linefeed) an error, its rest dropped, the statement ended where the buffer ends | [AS-13](MUTOS_ORIGINAL_BUGS.md) |
| AS-14 | as | `-F` | active | `src/mutos_as/asrules/as_14.c` | `src/mutos_as/as3.c`, `yylex()`: a token's start - a byte of 0200 or more there, or in the name or number the token is, an error (skipped, or made a blank) | [AS-14](MUTOS_ORIGINAL_BUGS.md) |
| AS-15 | as | `-F` | active | `src/mutos_as/asrules/as_15.c` | `src/mutos_as/as3.c`, `lookup()`: a name's sum made its bucket - unsigned, so that no bucket is below the table | [AS-15](MUTOS_ORIGINAL_BUGS.md) |
| AS-16 | as | `-F` | active | `src/mutos_as/asrules/as_16.c` | `src/mutos_as/as3.c`, `yylex()`: a character constant with no character - an error, the value 0 | [AS-16](MUTOS_ORIGINAL_BUGS.md) |
| AS-17 | as | `-F` | active | `src/mutos_as/asrules/as_17.c` | `src/mutos_as/as2.c`, `main()`: an assembly with errors - its object removed, so that nothing takes it for current and no stale relocation type reaches a file | [AS-17](MUTOS_ORIGINAL_BUGS.md) |
| AS-18 | as | `-F` | active | `src/mutos_as/asrules/as_18.c` | `src/mutos_as/as1.c`, `imm8()`: a byte constant `*n` that rules 17, 21, 42, 44 and 72 write as a byte, checked against the form's range - in pass 1, or in pass 2 for a value known only then (the byte's record flagged, `asrules.c`'s `as_byte_check()`) | [AS-18](MUTOS_ORIGINAL_BUGS.md) |
| AS-19 | as | `-F` | active | `src/mutos_as/asrules/as_19.c` | `src/mutos_as/aslib.c`, `as_exit()`: every way out - an intermediate file still there (`pass2()` cannot open the output, `onfpe()`) closed and removed | [AS-19](MUTOS_ORIGINAL_BUGS.md) |
| AS-20 | as | `-F` | active | `src/mutos_as/asrules/as_20.c` | `src/mutos_as/as1.c`, `action()`, before its switch and before AS-11's hook: rules 68 to 71, a long conditional branch - `bc` or `bnc` an error, nothing written (the original branches on the carry clear and set: `blo` and `bhis` are the words for set and clear) | [AS-20](MUTOS_ORIGINAL_BUGS.md) |
| L-11 | c1 | `-F` | active | `src/mutos_cc/c1rules/l_11.c` | `src/mutos_cc/c1port/c1lib.c`, `c1_ftol()`: a floating constant from 2\*\*30 in magnitude converted (`doinit()`) | [L-11](MUTOS_ORIGINAL_BUGS.md) |
| LD-06 | ld | `-F` | active | `src/mutos_ld/ldrules/ld_06.c` | `src/mutos_ld/ld.c`, `error()`: the error level set | [LD-06](MUTOS_ORIGINAL_BUGS.md) |
| LD-08 | ld | `-F` | active | `src/mutos_ld/ldrules/ld_08.c` | `src/mutos_ld/ld.c`, `middle()`: the six bytes of `jmp $` added to the text | [LD-08](MUTOS_ORIGINAL_BUGS.md) |
| LD-09 | ld | `-F` | active | `src/mutos_ld/ldrules/ld_09.c` | `src/mutos_ld/ld.c`, `middle()`: the text rounded to 64 bytes for `-i` and `-n` | [LD-09](MUTOS_ORIGINAL_BUGS.md) |
| LD-10 | ld | `-F` | active | `src/mutos_ld/ldrules/ld_10.c` | `src/mutos_ld/ld.c`, `endload()`: pass 2's `-D`, where its zero words end - at the data's origin plus the number | [LD-10](MUTOS_ORIGINAL_BUGS.md) |
| LD-11 | ld | `-F` | active | `src/mutos_ld/ldrules/ld_11.c` | `src/mutos_ld/ld.c`, `readhdr()`: an object's header read - a part of it that starts at or past the file's end "Premature EOF" | [LD-11](MUTOS_ORIGINAL_BUGS.md) |
| V30-PUSH | c2 | `-1` | active | `src/mutos_cc/c2rules/v30_push.c` | `src/mutos_cc/c2port/c21.c`, `pushopt()`: the pair `mov r,`constant / `push r`, once `r` is seen not to be read again | [Section 7.4, step V1](TOOLCHAIN_PLAN.md) |
| V30-SHIFT | c1 | `-1` | active | `src/mutos_cc/c1rules/v30_shift.c` | `src/mutos_cc/c1port/c10.c`, `cexpr()`: the template of a row once matched | [Section 7.4, step V2](TOOLCHAIN_PLAN.md) |
| V30-IMUL | c1 | `-1` | active | `src/mutos_cc/c1rules/v30_imul.c` | `src/mutos_cc/c1port/c10.c`, `cexpr()`: the template of a row once matched | [Section 7.4, step V3](TOOLCHAIN_PLAN.md) |
| V30-IMUL | c2 | `-1` | active | `src/mutos_cc/c2rules/v30_imul.c` | `src/mutos_cc/c2port/c21.c`, `toofar()`: the length of an `imul` between a branch and its label | [Section 7.4, step V3](TOOLCHAIN_PLAN.md) |
| LIBC-F | ld | `-F` | active | `src/mutos_ld/ldrules/libc_f.c` | `src/mutos_ld/ld.c`, `getfile()`: `-lX`'s `/lib/libX.a` opened | [The corrected copy of `libc.a`](#the-corrected-copy-of-libca) |

The rules directories: `src/mutos_cc/c1rules/` (`c1rules.c`: the mode,
`-1` and the rule log of `c1`), `src/mutos_ld/ldrules/` (`ldrules.c`: the
mode of `ld`), `src/mutos_as/asrules/` (since step F3b; `asrules.c`: the
mode of `as` and its switches `-1`, `-F`, `-H`, which `main()`'s option
letters reach, `as2.c`; `-1` itself, an extension of the language and not
a rule, is `src/mutos_as/v30/`), `src/mutos_cc/c2rules/` (since
step V1; `c2rules.c`: the rule log of `c2`, which has `-1` - `c2_v30` -
and no mode), `src/mutos_cc/ccrules/` (since step F6; `ccrules.c`: the mode
of `cc`, found before the original's `main()` reads the arguments, so that
a rule can act while they are read), `src/mutos_cc/c0rules/` (since step
F6, with its first rule; `c0` reads the mode in `c0lib.c`, `c0_mode`).

## The V30 rules

Under `-1`, `c1` and `c2` write 80186/V30 instructions where a rule of the
closed list of three says so (`docs/TOOLCHAIN_PLAN.md`, section 7.4;
decision 15). Without `-1` a V30 rule changes nothing; its hook logs `met`
where `-1` would apply it.

- **V30-PUSH** (`c2`, step V1, since 2026-11-14): `mov r,`constant / `push
  r` becomes `push` constant. The original's `pushopt()` makes `mov r,x` /
  `push r` into `push x` already when `r` is not read before it is written
  again and is no register variable, but not for a constant `x` (`*n.` or
  `#...` without a register in parentheses), which the 8086 cannot push.
  The rule drops that one condition: the test that `r` is not read again
  is the original's own. A constant `*n.` is pushed only for `n` from -128
  to 127 (6A ib, sign-extended; `c1` writes no other), `#...` as a word (68
  iw; an address with its relocation). Neither form changes a flag.
  `mutos_as` takes both only with `-1`, and reports them (`as: -1: ...
  push n`).

- **V30-SHIFT** (`c1`, step V2, since 2026-11-14): `mov cx,*n.` / `sal
  r,cl` becomes `sal r,*n.` (and `sar`, `shr`). The rows of `c1`'s code
  tables for a shift by an addressable count load it into CX and shift by
  CL; for a count that is a constant from 3 to 15 (0 is folded, 1 has a
  row of its own, 2 is made two shifts by 1) and a shift of a register -
  the row's result register, or a register variable shifted in place -
  the rule uses the row without the load and with the count for `cl`
  (C1 /r ib). The result and the flags are those of the shift by CL with
  that count; CX is not loaded, and `c1` keeps no account of a register's
  contents. A shift in memory (`g <<= 3`) is left as it is: `c2` takes
  any shift for 4 bytes when it measures a branch, and `sal _g,*3.` has
  5 - a branch `c2` makes short might not reach (tried: it does not). The
  code tables are generated from the binary and stay untouched; the row
  is rewritten when it is matched, as C1-06 does. `mutos_as` takes the
  form only with `-1`, and reports it (`as: -1: ... shift n`); since step
  F4b its count must be known in pass 1 and 0 to 31, the counts on which
  the 80186, which masks the count to five bits, and the V30 agree.

- **V30-IMUL** (`c1`, with a half in `c2`; step V3, since 2026-11-15): `mov
  cx,*n.` / `imul cx` becomes `imul ax,*n.` (6B /r ib) or `imul ax,#n` (69
  /r iw). The rows of `c1`'s code tables for `*` and `=*` with a right
  operand that is a constant (or a register variable) load it into CX and
  multiply AX by CX; for a constant the rule uses the row without the load
  and with `ax` and the constant for `cx`. `c1` writes `*n.` for a
  constant from -128 to 127 and `#n` for any other, so the byte form keeps
  to the range `mutos_as` takes. AX gets the low word of the same product;
  CX is not loaded and DX not written, and `c1` reads neither after a
  product, nor its flags. A product by a variable, by a power of two (a
  shift), of longs (`lmul`) or with a byte instruction is left.
  In `c2` the form is an `imul` with the one operand `ax`, which is right
  for what it reads and changes - but 2 bytes long when `toofar()` measures
  a branch, where it has 3 or 4. The rule's half in `c2` adds the
  constant's bytes there under `-1` (`met` without `-1`, where `c2` counts
  as the original; `len=` the length counted). `mutos_as` takes the form
  only with `-1`, and reports it (`as: -1: ... imul n`).

Under every length `c2` counts lies a check of `mutos_as` (since
2026-11-15): a short jump that does not reach its target is refused, as
the original `as` refuses it - a length counted too small ends a
compilation with a message, not with a jump to somewhere else.

What a rule of `c2` changes is not only its node: `c2` improves a
function as a whole, and its passes run again after the rule. With one
node where there were two, a branch over it can become short, and the
passes that join common code and move blocks may decide otherwise
(measured for V30-PUSH: in 5 of 600 generated programs of calls another
block was moved and its branch turned around). So `c2` logs, besides an
entry for each node a rule changed (`out=` the node's line, `x=` the
constant), one entry `applied` for the function - `out=` all of its
output, `chunk=1`: within a function a rule was applied in, `c2`'s output
may differ anywhere, outside it nowhere.

## The corrected copy of `libc.a`

The runtime bugs of `libc.a` are not corrected by a rule in a tool but in a
copy of the library (decision 14, step F3b): the corrected mode links
`lib/fixed/libc.a` of the MUTOS root where the original mode links
`lib/libc.a`, which stays the original archive. The rule LIBC-F of `ld`
does it: in the corrected mode `-lX` looks for `/lib/fixed/libX.a` before
the original's `/lib/libX.a` and `/usr/lib/libX.a` (the place decided by
the project owner on 2026-11-09), and logs `applied` where it takes it -
which accounts for a linked program that differs; its messages still name
the library `/lib/libX.a`. The copy is the original with some members
replaced in place (`src/libc_fixed/`, its `README.md`):

- `src/libc_fixed/orig/<name>.s` is a source of the member `<name>.o`,
  reconstructed from the real object, that `mutos_as -C` assembles to the
  original member byte for byte (`src/libc_fixed/check_copy.py`, in `make
  test`);
- `src/libc_fixed/fixed/<name>.s` is that source with its corrections,
  each change marked by a comment that names its correction (`| L-03
  ...`): every line of `fixed/<name>.s` that differs from `orig/<name>.s`
  lies in a change with such a mark, and every mark names a row of the
  register below for that member;
- the copy (`src/libc_fixed/fix_archive.py`, run by `make`) has every
  member of the original in its order, each the original's but those of
  `fixed/` and `__.SYMDEF`; a corrected member keeps its interface - the
  same global symbols, no new external reference -, so that what the
  original compiler made, and the original `cc` and `ld` on the hardware,
  link with it.

Taking a correction out is undoing its marked changes in `fixed/` (and
deleting the file when nothing is left) and its row.
`scripts/check_rules.py` checks the marks against the register;
`tests/libc_runtime/rtcheck.py --copy` (`make check-runtime`) checks what they
compute - every entry point with the models of the bugs this register names
dropped -, and `tests/libc_runtime/linkcheck.py` (there too) checks the copy on
whole programs: the goldens linked with it run as with the original, and a
trigger program per correction gives C's result with `cc -F`.

| Correction | Member | Source | What it changes | Record |
|---|---|---|---|---|
| L-01 | `convert.o` | `src/libc_fixed/fixed/convert.s` | `itof`/`itod`: AX cleared before the store loop, so that bytes 0 to 3 of the double are 0 - every int converts exactly | [L-01](MUTOS_ORIGINAL_BUGS.md) |
| L-03 | `convert.o` | `src/libc_fixed/fixed/convert.s` | `ftoi`/`dtoi` from 2\*\*15 in magnitude: compares with the immediate 0x8000, not with the word at address 8000; -32768 to -32768.99... give -32768 (the original raised SIGFPE from -32768.5 on), the rest SIGFPE | [L-03](MUTOS_ORIGINAL_BUGS.md) |
| L-04 | `aldiv.o` | `src/libc_fixed/fixed/aldiv.s` | `aldiv` (`l /= m`): the short path only for a divisor of 0 to 32767; any other divisor below 2\*\*16 in magnitude two `div`s once both operands are positive, from 2\*\*16 the sixteen steps compared unsigned - C's quotient for every divisor | [L-04](MUTOS_ORIGINAL_BUGS.md) |
| L-04 | `ldiv.o` | `src/libc_fixed/fixed/ldiv.s` | `ldiv` (`l / m`): the short path only for a divisor of 0 to 32767; any other divisor below 2\*\*16 in magnitude two `div`s once both operands are positive, from 2\*\*16 the sixteen steps compared unsigned - C's quotient for every divisor | [L-04](MUTOS_ORIGINAL_BUGS.md) |
| L-04 | `alrem.o` | `src/libc_fixed/fixed/alrem.s` | `alrem` (`l %= m`): a divisor of 32768 to 65535 in magnitude two `div`s as well, from 2\*\*16 the sixteen steps compared unsigned - C's remainder for every divisor | [L-04](MUTOS_ORIGINAL_BUGS.md) |
| L-04 | `lrem.o` | `src/libc_fixed/fixed/lrem.s` | `lrem` (`l % m`): a divisor of 32768 to 65535 in magnitude two `div`s as well, from 2\*\*16 the sixteen steps compared unsigned - C's remainder for every divisor | [L-04](MUTOS_ORIGINAL_BUGS.md) |
| L-05 | `dmath.o` | `src/libc_fixed/fixed/dmath.s` | `pmuld` (`dmul`, and `fmul`, `fmuld`, `fmuls`, `atof` through it): the a0\*b2 partial product from b2's word, `4.(di)`, not b1's - every product correctly rounded | [L-05](MUTOS_ORIGINAL_BUGS.md) |
| L-08 | `alrem.o` | `src/libc_fixed/fixed/alrem.s` | `alrem` (`l %= m`): the long way leaves the remainder it stores in DX:AX too, where compiled code reads the value | [L-08](MUTOS_ORIGINAL_BUGS.md) |
| L-10 | `stkmath.o` | `src/libc_fixed/fixed/stkmath.s` | `fcmp` (every comparison of floating values): compares without subtracting - signs, then the words from the top, unsigned, reversed for negative values, every zero +0 - so that no comparison raises SIGFPE and different values never compare equal; the flags and AH as before | [L-10](MUTOS_ORIGINAL_BUGS.md) |
| L-11 | `lconvert.o` | `src/libc_fixed/fixed/lconvert.s` | `ftol` (`(long)d`, `(unsigned)d`): 2\*\*30 to 2\*\*31 in magnitude converted without a shift, not taken for an overflow; from 2\*\*31 SIGFPE but for -2\*\*31 to -2\*\*31-0.99... | [L-11](MUTOS_ORIGINAL_BUGS.md) |
| L-12 | `stacks.o` | `src/libc_fixed/fixed/stacks.s` | `incfpsp`, `decfpsp`: the floating-point stack's ends compared unsigned (`jae`, `jb`), so that a stack across address 0x8000 works | [L-12](MUTOS_ORIGINAL_BUGS.md) |
| L-14 | `dmath.o` | `src/libc_fixed/fixed/dmath.s` | `dadd`, `dsub` (and every addition and subtraction through them): an operand 57 binary orders below the other is aligned and rounded (`cmp ah,*/39`), dropped from 58 | [L-14](MUTOS_ORIGINAL_BUGS.md) |

### The tools follow the copy

`c1` folds constants with re-enactments of `libc.a`'s routines - its
library, where they leave their results in the output (`c1lib.c`) -, and
`c1` and `as` convert a floating constant's text with `libc.a`'s `atof()`
on `libc.a`'s floating-point runtime (`src/mutos_as/fltconst.c`). In the
corrected mode they re-enact the copy instead (decided by the project
owner on 2026-11-11), so that a folded constant is what the program
computes at run time with the copy: one rule per corrected bug and tool,
named after the bug, logged `applied` (in the original mode `met`) only
where the copy's result differs from the original's.

| Rule | Tool | Where | The corrected mode |
|---|---|---|---|
| L-01 | `c1` | `c1_itod()`: an int constant made a floating one | the exact double - a float constant now where the original made a double one |
| L-03 | `c1` | `c1_dtoi()`: an int initialized with a floating constant from 2\*\*15 in magnitude | -32768 for -32768 to -32768.99... (the original refuses: it compares with a word of `c1`'s data segment); every other value refused, as SIGFPE |
| L-04 | `c1` | `lconst()`: a long constant `/` or `%` | C's quotient and remainder; `-2**31 / -1` is -2\*\*31, as in the copy |
| L-05 | `c1`, `as` | the text of a floating constant converted | the exact product rounded: some doubles change in their last bits, a few float constants become exact |
| L-11 | `c1` | `c1_ftol()`: a long initialized with a floating constant from 2\*\*30 in magnitude | 2\*\*30 to 2\*\*31 in magnitude, and -2\*\*31 to -2\*\*31-0.99..., folded (the original refuses: SIGFPE); every other value refused |

What the copy does not correct stays as the original computes it in both
modes: `ldexp()`'s wrapped exponent (L-06) and the overflow of 5\*\*k
(L-07) in a constant's conversion, and how a zero constant gets its bytes
(`fltconst.h`: 5\*\*k's mantissa for a decimal exponent k - built by the
copy's product, so the zeros of k = 50 to 54 change -, the digit loop's
leftover for k = 0). The
other corrections of the copy concern no folding: `c1` calls no `alrem`
for its value (L-08), compares no constants with `fcmp` (L-10), and has no
floating-point stack (L-12); `atof()` adds two positive values only
(L-14). `c1`'s printing of a constant (`ecvt()`) is the same on the copy's
runtime (`tests/mutos_as/float_coverage/libcatof.py copy`).

Checked: `tests/libc_runtime/foldcheck.py` (`make check-runtime`) compiles
programs whose initializers `c1` folds - long `/` and `%`, int to double,
double to int and to long - and that compute the same from their operands
at run time: with `cc` against the original `libc.a` and with `cc -F`
against the copy, every folded value is the computed one;
`tests/mutos_as/float_coverage/libcatof.py copy` (`make check-libcatof`)
runs the copy's own `atof()` under the emulator against the corrected
conversion, and `fltmodel.py check --copy` (`make test`) an independent
model of it.

## The rule log

With `MUTOS_RULELOG=<file>` every hook a tool passes appends one line to
the file:

```
<tool> <rule> <what> [<key>=<value> ...]
c1 C1-03 met line=6 out=152-185 op=++
c1 C1-06 met line=7 out=264-384 stores=6
ld LD-06 applied from=1 to=0
ld LD-08 met tsize=65530
```

`met`: the original's path was taken; `applied`: the rule changed the
output. `line=` is the source line, as the tool's messages give it (`as`:
the line of its own source). `out=` (`c1`) are the bytes of the output
file - offsets, the end exclusive - that `c1` wrote for the
intermediate-code operations the rule was met in: those that read an
expression tree's leaves and operators and the one that compiles it, a
whole statement, so that every byte a rule changes lies in its range - a
floating constant is converted (L-05) when its leaf is read, and written
when the statement is compiled. `c1` notes an entry when the hook is
passed and writes it when the statement is done (`c1rules.c`), with the
statement's line, after asking the rule, if it gave a check,
whether the entry counts: a rule that must see the code it concerns (C1-06
counts the bytes of two stores) gets it back from the output file then, and
one that must see what compiling the statement did to a tree node (C1-03:
whether the name node left in the tree stopped being a long) gets the node
it named when its hook was passed. The rest of the keys are the rule's own;
two of them are the accounting's: `tail=1` on an `applied` entry of `c1`
(C1-16, since step F4) says that the rule's effect is not only in its
statement's bytes but in those after it - the original changed a node that
later statements use -, and its range runs to the end of the output;
`labels=1` (C1-13, since 2026-12-02) that the rule changed how many of
`c1`'s own labels its statement makes - `L10000` on, numbered by the
counter `isn` -, so that those of the statements after it are numbered
otherwise, and nothing else of them changes.

## Attempts (C1-09)

C1-09's correction is the one rule that takes back what `c1` has written
(since 2026-12-01). Its hook, on entry to `rcexpr()`, compiles the tree
under an attempt (`c1rules.c`, `c1rules.h`): `c1` notes where its output
stands (`stdout` is a file, `ftell()`), its counters (`isn`, `nstack`,
`fpdepth`, `fpkeep`, `nfloat`, `nerror`, the long relation's `xlab1`,
`xlab2`, `xop`, `xzero`, `totspace`, and since C1-11 `nreg`, which a pin
lowers), how many rule log entries are
pending, and every node of the tree with its contents (and `czero`,
`cone`, `sfuncr`) - the code generator rewrites nodes in place. When
`rname()` is about to print a register outside `regname[]`, the innermost
attempt gets control back (`longjmp()`): the output is cut back
(`ftruncate()`), the counters, the entries and the nodes are as they were,
and the rule compiles the tree another way; where it has none, the next
attempt out does. With no attempt left the port refuses, as the original
mode always does there. `error()` and `werror()` hold their messages while
an attempt is on (an attempt taken back takes them back too) and write
them when the outermost one ends, or when `c1` stops (`c1trap()`, and
`atexit()` for an exit). So the four lines that serve the attempts in the
ported code - in `rname()`, `error()`, `werror()` and `c1trap()` - change
nothing where no attempt is taken back, and attempts are made in the
corrected mode only.

## Pins (C1-11, C1-21)

C1-11's correction reads and writes a bit-field's word through two trees
(`s.f = s.f op x`), C1-21's through three (`w ^= ((w + D) ^ w) & mask`). Where the word's address has a side effect - `p++->f *=
2`, `f()->f /= 3` - it must be computed once, and `c1` has no place for a
value but a register. A pin (since 2026-12-01; `c1rules.c`, `c1rules.h`)
is that register: the rule builds, in `optim()`, `SEQNC(ASSIGN(P, a),
body)`, a comma whose first operand assigns the address `a` to a pin's
name `P` and whose body uses the address as other names of the pin -
register names (class `REG`) whose register, 8, is none. The register is
chosen when the tree is compiled: `rcexpr()`'s `SEQNC` case passes the
tree to `c1_pin()` (one line in the ported code, as the four of the
attempts), which takes SI or DI - DI if the tree does not name it (a
register variable), SI otherwise -, pushes it unless it is `rcexpr()`'s own
free register (it may be a register variable, or hold a value of the
expression around), makes the pin's names that register (a `*` of one is
then a base, as of a register variable), compiles `r = a` and the body
with the registers below it - `nreg` lowered below it meanwhile, so that
C1-09's attempts, which go up to `nreg`, leave it alone (an attempt's undo
puts `nreg` back) -, pops it, and puts the value where `rcexpr()` puts one
(pushed after the pop through `sptab`; the flags of `cctab` survive the
pop). SI and DI are kept by every function's prologue, so a call inside
the body does not touch the pin. A tree that names both - a function's two
register variables - leaves none: the rule does not pin there and keeps
the original's path. A name of a pin that reached the output unchanged
would be register 8, which `rname()` refuses, so a pin is never silently
wrong. The pins are built in the corrected mode only.

## The accounting

`tests/rules/check_accounting.py` (in `make test`) compiles the construct
corpus, the floating-point probes, the kernel's sources in the tree and
`fuzz_c.py`'s programs (longs included) with `mutos_cc` - `cc -S`, `cc -O
-S`, `cc -c`, `cc -O -c`, and a link of every program - once as the
original does (`MUTOS_MODE=original`; until step F5 without a switch) and
once each with `-H`, `-F`, `-H -1` (until step F5 `-1`) and `-F -1`, with the
rule log on, and requires:

- a byte of `c1`'s `.s` that differs lies in the `out=` range of an
  `applied` entry of `c1` from that run - the lines of the range, as the
  differences are lines (a statement's first line may start with the
  label an operation before it wrote: `_d:` before an initializer's
  value; so a label at a line's start is compared as an item of its own,
  since 2026-12-02 - the long comparison writes `L10000:` after its last
  branch, the next statement's instruction on its line), and ranges that
  meet joined; where `c1` refuses a program
  in the original mode that `-F` compiles (L-03, L-11: the original's
  constant depends on state the port does not model), the range of the
  statement it refused runs to the end of the file, and so does the range
  of an entry with `tail=1` (C1-16: from the statement where the original
  changed `c1`'s node of the constant 0 or 1, every later one may differ);
  from an entry with `labels=1` on (C1-13: a long comparison folded makes
  none of the labels the original's made), `c1`'s own labels are compared
  by place, not by number;
- `c2`'s output, an object or a linked program may differ only where the
  stage before it differed (and was accounted for), or where an `applied`
  entry of that tool says so; the messages and the exit status likewise
  (the stage before a link, `cc -o`, is `cc -c` - `c1`'s `.s` assembled,
  no `c2` -, or `cc -S` where `cc -c` is not run; until 2026-12-02 it was
  taken to be `cc -O -c`);
- `-H` changes nothing, and logs nothing `applied` (with `-1` nothing but
  the V30 rules);
- under `-1`, each assembly reports one line, and it names 80186/V30
  instructions only when a V30 rule was applied; `cc -S -1` reports none.

With no active rule (step F0) that is: every output is the original's in
every configuration. Since step F1 the corrections of `c1` are active;
under `-F` (and `-F -1`) their `applied` entries account for what they
change, `c2`'s output, the objects and the programs following from it.
`--report` prints which rules the code met. The sources include the
triggers of `tests/rules/check_corrected.py` (below), a program at least
for each active correction of `c1`, which the corpus alone does not give,
and, since step V1, the triggers of `tests/rules/check_v30.py` and 40
each of its generated programs of calls, of shifts and of products (`--calls N`), which
meet the V30 rules: under `-1` (and `-F -1`) `c1`'s output differs only in
the statements V30-SHIFT or V30-IMUL was applied in, `c2`'s only where `c1`'s did or
inside the functions a V30 rule of `c2` was applied in, and the objects
and programs follow from it.

The corpus's links never meet a rule of `ld`; the checker links cases
that do, one per rule (those of `tests/realbin/ldcmp.py cases`), in the
original mode, with `-H`, with `-F` before and after the files and with
`MUTOS_MODE=corrected`: in the original mode each meets its rule, `-H` links
and logs as it does, the three corrected runs agree, and they end
otherwise - the exit status, the messages, the output's mode - only with
an `applied` entry of `ld`. `ld`'s corrections change how a link ends,
never the bytes it writes: the output is the same in every mode. Since
step F2, `tests/realbin/ldcmp.py cases` and `ldfuzz.py` also run with
`--mode corrected` (in `make check-realbin`): the port in the corrected
mode against the emulated original, on the hand-written cases and on
random links - a difference is allowed only in the exit status, the
messages and the files' modes, and only with an `applied` entry of
`ld`.

## What a correction computes

The accounting shows that every change belongs to a rule, not that the
change is right. For that, C's semantics on a 16-bit `int` is the
reference (`docs/TOOLCHAIN_PLAN.md`, section 7.2):
`tests/rules/check_corrected.py` (in `make test`) compiles small programs
that meet each active correction ("triggers") with `cc -S` as the
original does (`MUTOS_MODE=original`), with `-H`, with `-F`, with
`MUTOS_MODE=corrected` and with neither, and runs `c1`'s code under
`tests/mutos_cc/fuzz/x86sim.py`: `main()`'s value must be the original's
as pinned there (a wrong value, the message `x86sim.py` stops with, or the
message with which `c1` refuses the program - L-03's and L-11's constants,
whose value the port does not know in the original mode) in the original
mode and with `-H`, and C's with `-F`; the run with neither switch nor
variable must be the default mode's;
every active correction of `c1` must have a trigger - those that follow
the copy of `libc.a` (L-01 ... L-11) one whose constants `c1` folds, C's
value with `-F` being what the copy computes. Then it runs
`fuzz_c.py --mode corrected` on two fixed seeds (one with longs): every
program must compute what C says unless it fails through a bug of the
original that the corrected mode does not correct yet - the rule log's
`met` entries say which. With `--realbin` (in `make
check-realbin`) the triggers are also linked against the MUTOS root's
`crt0.o` and `libc.a`, with and without `c2` (`cc -o`, `cc -O -o`), and
run under `tests/realbin/mutosemu.py`.

For `ld` (since step F2) the reference is how a link must end: with
exit status 0 exactly when every message is a warning, the output made
executable exactly then, and an executable as long as its header says.
`check_corrected.py` links triggers of each active correction of `ld` -
the links the correction changes, and links next to them it must leave
alone - in the same five ways: in the original mode and with `-H` each
ends as the original's link does (pinned: the exit status, whether the
output is executable, the messages), with `-F` as pinned for the corrected
mode and as a link must, with neither as the default mode's run; the
output's bytes are the same in all, and the rule log says `met` and
`applied` exactly for the links the correction changes. With `--realbin`
the emulated original `ld` links each trigger too and must end as
`mutos_ld` does in the original mode. `as`'s triggers (since step F4b) are
checked the same way.

## What `-1` computes

For a V30 rule the reference is the same program compiled without `-1`:
the V30 computes as the 8086 does, so both must give the same values
(`docs/TOOLCHAIN_PLAN.md`, section 7.2). `tests/rules/check_v30.py` (in
`make test`) checks it under `tests/mutos_cc/fuzz/x86sim.py`, which since
step V1 also runs `c2`'s output (its branch names, two registers in an
address):

- triggers, small programs for each active V30 rule: `main()`'s value is
  C's, pinned, with and without `-1`; with `-1` the code has the pinned
  number of 80186/V30 instructions, the rule log as many `applied` entries
  and `as`'s report that number; without `-1` none, and as many `met`;
  the `-1` code is no 8086 code (`x86sim.py` without `v30` stops on it,
  `mutos_as` without `-1` refuses it). Among them the cases where the rule
  must not apply: one constant for two arguments (`push di` twice: the
  register is read again), a long constant (`mov ax` / `cwd` / two
  pushes);
- generated programs of calls (300; `--calls N`, `--seed`) - functions
  called with constants of every kind (a byte, a word, an address, 0),
  variables and calls as arguments, in conditions, loops and both arms of
  an `if` -, of shifts (300; `--shifts N`; since step V2), of products
  (300; `--products N`; since step V3 - constants of every kind and
  variables as factors, `=*`, conditions, structures under an index) and
  programs of `fuzz_c.py` (300; `--fuzz N`): `main()`'s value
  and every file-scope variable, for `fuzz_c.py`'s programs its own
  judgement of every variable at every statement, are the same with `-1`
  as without;
- the lengths `c2` counts (`lengths()`, since step V3): `c1`'s `-1` code
  of a branch over ten products by a word goes through `c2 -1`, which
  keeps the branch long, and through `c2` without `-1`, which makes it
  short - and `mutos_as` refuses it;
- with `--realbin` (in `make check-realbin`) the triggers are linked with
  and without `-1` and run under `tests/realbin/mutosemu.py`: the exit
  status is C's value either way.

All of it in the original mode (`--mode`, `MUTOS_MODE=original`), whatever
the default; since step F5, which made `-1` build in the corrected mode
unless said otherwise, `make test` runs it in the corrected mode too, with
60 programs of each kind (`--mode corrected`; `make check-realbin` its
triggers linked and run).

It prints what `-1` gained in the generated programs (bytes of text, V30
clocks). Every active V30 rule must have a trigger there that it changes.

On the hardware (step V4; `tests/rules/v30kit.py`, since 2026-11-15) the
reference is neither the simulator nor the emulator: the kit's `probe.v`
runs every form the rules write - each push, each shift of each register
by each count, each `imul` - with edge values and prints result, defined
flags and what else changed, against the forms' definitions; a program
per rule prints its values as 8086 code and as V30 code, against the
source's arithmetic computed in Python. Every 80186/V30 instruction of
the kit's programs and of the kernel sources of the tree must be a probed
form, so a rule that came to write another form would fail the kit
(`v30kit.py --check`, in `make check-realbin`) until it is probed. On the
owner's V30 (2026-11-21) every form computed as defined, and set even the
flags it leaves undefined as its 8086 twin does (`STATUS.md`, "Step V4").
