# Bugs of the original MUTOS 1700 tools

This file collects every bug found in the original MUTOS 1700 binaries
(`mutos/mutos_bin/`) - `c0`, `c1`, `as`, `ld`, `cpp`, `cc`, `c2` and
`libc.a`, and `make`, `ar`, `ranlib`, `nm`, `size`, `strip`, `tsort`,
`ed` and `em` as their ports read them
(`docs/TOOLCHAIN_PLAN.md`) - in one place, so that they can be corrected. The
corrections are planned (decided 2026-11-08, `docs/TOOLCHAIN_PLAN.md`, section 7.3):
a corrected mode, chosen by a switch while the corrections are made and the default
once they are done - since step F5, 2026-12-03 -, the original's behaviour still
selectable (`-H`, `MUTOS_MODE=original`); for the runtime bugs of `libc.a`, a
corrected copy of the archive in the corrected mode, the original archive unchanged.
In the original mode, and for a bug not corrected, the project's tools reproduce the
original's behaviour wherever it can be reproduced, bugs included, and refuse where it
cannot (see each entry). The entries written before step F5 say "without a switch" for
the original mode, then the default.
`CLAUDE.md`'s Workflow Guideline 9 makes keeping this file current part of
the change that finds a bug.

Each entry says what goes wrong (with a minimal trigger where one is
known), why (the mechanism, with the text or data offset in the binary as
`tests/realbin/c1map.txt` and `c1dis.py` give them for `c1`, `c0map.txt`
and `c0dis.py` for `c0`, `cppmap.txt` and `cppdis.py` for `cpp`,
`ldmap.txt` and `lddis.py` for `ld`, `ccmap.txt` and `ccdis.py` for `cc`,
`c2map.txt` and `c2dis.py` for `c2`, `armap.txt` and `ardis.py` for `ar`,
`ranlibmap.txt` and `ranlibdis.py` for `ranlib`, `makemap.txt` and
`makedis.py` for `make`, `sizemap.txt` and `sizedis.py` for `size`,
`stripmap.txt` and `stripdis.py` for `strip`, `nmmap.txt` and `nmdis.py` for
`nm`, `tsortmap.txt` and `tsortdis.py` for `tsort`, `edmap.txt` and
`eddis.py` for `ed`, `emmap.txt` and `emdis.py` for `em`), how it was
established, what this project's tool does with it, and an idea for a fix.
Evidence is one of: **golden** (real-hardware output in the tree),
**emulator** (the original run under `tests/realbin/mutosemu.py` -
reproducible with the commands in `tests/realbin/README.md`), **code
reading** (the disassembly, not observed in a run). "Reproduced" means the
project's tool gives the original's output byte for byte; "refused" that
it stops with a message and exit status 2 (`mutos_ar`, `mutos_ranlib`,
`mutos_make`, `mutos_nm`, `mutos_size`, `mutos_strip`, `mutos_tsort`,
`mutos_ed` and `mutos_em`: 125, the
message's last line ending in "refused") where the original's
output depends on state that is not modelled; "linked unchanged" (a
routine of `libc.a` that no tool of the project re-enacts) that every
program linked with `libc.a` gets the original routine, bug and all.

Last updated: 2026-12-13.

## Overview

| ID | Tool | Bug | Evidence | This project |
|---|---|---|---|---|
| C1-01 | `c1` | branches on stale flags after `not` / `mov` / a shift by `cl` (PDP-11 condition codes assumed) | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| C1-02 | `c1` | `e * 0`, `e & 0` drop `e`'s side effects | emulator | reproduced; corrected in the corrected mode (`-F`) |
| C1-03 | `c1` | `x = l++` (long `l`, int value) loses the carry | golden, emulator | reproduced; corrected in the corrected mode (`-F`) |
| C1-04 | `c1` | an assignment passed as a floating argument pops the floating-point stack twice | golden | reproduced, messages too; corrected in the corrected mode (`-F`) |
| C1-05 | `c1` | a hoisted `+=` under a comparison stored without a pop: values pile up on the floating-point stack | golden, emulator | reproduced, messages too; corrected in the corrected mode (`-F`) |
| C1-06 | `c1` | `l <<= i` / `l >>= i` on a local long (or through a pointer) jumps into an instruction when `i` is 0 | golden | reproduced; corrected in the corrected mode (`-F`) |
| C1-07 | `c1` | folding a long constant `>>` (any count) or `<<` (count 0) jumps into an instruction | emulator | refused; corrected in the corrected mode (`-F`) |
| C1-08 | `c1` | `longrel()` stores a label in the saved `xzero`; `xlongrel()` then reads past `lrtab[]` | code reading, fuzzing | refused; corrected in the corrected mode (`-F`) |
| C1-09 | `c1` | register "after" AX: `regname[-1]` prints 118 bytes of `_ctype_` as a register name | golden, emulator | refused; corrected in the corrected mode (`-F`) |
| C1-10 | `c1` | the SIGFPE handler is not re-armed: a second floating overflow kills `c1` | emulator | reproduced; corrected in the corrected mode (`-F`) |
| C1-11 | `c1` | bit-field `*=`, `/=`, `%=`, `<<=`, `>>=` rejected | emulator | reproduced; corrected in the corrected mode (`-F`) |
| C1-12 | `c1` | a relation of two constants, one a long constant cast to int (or a product or AND with 0): "C error: const", the relation replaced by its left constant | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| C1-13 | `c1` | a relation of two long constants: `cmp` of two immediates, which `as` rejects | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| C1-14 | `c1` | a relation compared with 0 by `<` or `>=` folds to 0 or 1 and drops the relation's side effects | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| C1-15 | `c1` | a signed comparison with 0 of a shift by a count other than 1 branches on the overflow flag, which the 8086 leaves undefined | code reading, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| C1-16 | `c1` | a relation folded to 0 or 1 by `< 0` or `>= 0` is `c1`'s one node of that constant: a later fold in the statement writes into it, and every 0 or 1 of the node is wrong for the rest of the file - a relation's value, a shift by 2 | emulator | reproduced; corrected in the corrected mode (`-F`) |
| C1-17 | `c1` | `*p <<= e` and `*p >>= e` (`e` computed), and a long `*lp <<= 1` or `>>= 1` as a value: the rows read the count, or the long back, through a register they never set | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| C1-18 | `c1` | a long `*=`, `/=`, `%=` on an element or member reached by an addition (`a[i] *= x` of an external array, `lp[1] *= x`, `sp->l *= x`): "No code table for op: &", a call without its first argument | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| C1-19 | `c1` | a call's floating value pushed: `rcexpr()` returns the arguments' byte count as its register - `c ? f(x) : e` as an argument compiles `e` with SI, a register variable's, or with register 8 | emulator, fuzzing | reproduced (register 8: refused); corrected in the corrected mode (`-F`) |
| C1-20 | `c1` | `0 <= (a > b)`, `0 > r`, `0 < r`, `0 >= r`: a relation compared with 0 from the left is folded by the operator before the operands were swapped | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| C1-21 | `c1` | a bit-field's `+=`, `-=`, `++`, `--` work on the whole word: where the field wraps, the carry or borrow goes on into the bits above it (`s.b = 31; s.b += 1` adds 1 to the next field) | emulator | reproduced; corrected in the corrected mode (`-F`) |
| C1-22 | `c1` | a value assigned to a bit-field through a computed address, the value used (`x = (t[i].f = y)`): the row pops the value into BX, the address's register, and or-s it into the word at the value's own address | emulator | reproduced; corrected in the corrected mode (`-F`) |
| C1-23 | `c1` | a bit-field's `&=` ands the whole word with the value shifted into place: every other field of the word is cleared (`s.a &= 6` is `and _s,*6.`) | emulator | reproduced; corrected in the corrected mode (`-F`) |
| C1-24 | `c1` | `+=`, `&=`, `\|=`, `^=` by a constant and `-=` by a constant or a name through a computed address, the value used (`y = (*p += 1)`, `y = (a[i] -= x)`): the row never computes the address - the operation goes through whatever its register holds | emulator | reproduced; corrected in the corrected mode (`-F`) |
| L-01 | `libc.a` `itod`, `itof` | int to double writes the low mantissa byte into bytes 1 and 3: `1001` becomes `1001.0000152...` - at run time too, `itof` being the same routine | emulator | modelled (`c1`); corrected in the copy (`-F`) |
| L-02 | `libc.a` `ltof` | `ltof(0)` leaves six bytes of the slot's last value (no value changes) | code reading, emulator | refused (`c1`); not corrected in the copy |
| L-03 | `libc.a` `dtoi`, `ftoi` | from 2\*\*15 compares with the word at address 8000 (an immediate was meant): `(int)-32768.0` raises SIGFPE | emulator | refused (`c1`); corrected in the copy (`-F`) |
| L-04 | `libc.a` `aldiv`/`ldiv`/`alrem`/`lrem` | long `/`, `/=` wrong for divisors 98304..131071 (`99999L / 100000` is 2), for -2\*\*31, and for a negative one-word divisor once the quotient reaches 65536 (±65535); `%`, `%=` for -2\*\*31 | emulator | modelled (`c1`); corrected in the copy (`-F`) |
| L-05 | `libc.a` `dmath.o` | `pmuld` takes one partial product from the wrong word: `dmul` not correctly rounded | golden, emulator | modelled (`as`); corrected in the copy (`-F`) |
| L-06 | `libc.a` `ldexp` | the exponent wraps silently | golden | modelled (`as`) |
| L-07 | `libc.a` `atof` | 5\*\*k overflows from k = 55: valid constants below about 1e-38 raise SIGFPE | golden | reproduced (`as`), modelled (`c1`) |
| L-08 | `libc.a` `alrem` | for a divisor outside -32768..32767 the value of `l %= m` (DX:AX, which compiled code reads) is not the remainder | emulator | linked unchanged; corrected in the copy (`-F`) |
| L-09 | `libc.a` `fsubrs` | subtracts the top of the floating-point stack from the eight bytes after its float operand (compiled code does not call it) | emulator | linked unchanged; not corrected in the copy (not called) |
| L-10 | `libc.a` `fcmp` | compares by subtracting: large values of opposite signs raise SIGFPE, different values below about 1e-22 can compare equal | emulator | linked unchanged; corrected in the copy (`-F`) |
| L-11 | `libc.a` `ftol` | raises SIGFPE from 2\*\*30 in magnitude, not 2\*\*31: `(long)1.5e9` | emulator | refused (`c1`); corrected in the copy (`-F`) |
| L-12 | `libc.a` `stacks.o` | the floating-point stack's ends are compared signed: placed across address 0x8000, the stack overflows at the first push or underflows at the first pop | emulator | linked unchanged; corrected in the copy (`-F`) |
| L-13 | `libc.a` `chkstk` | a frame larger than the stack pointer's offset wraps the check: no stack request, no SIGSEGV, the stack pointer high in the segment | emulator | linked unchanged; not corrected in the copy |
| L-14 | `libc.a` `dmath.o` | `dadd`/`dsub` drop an operand 57 binary orders below the other: a power of two minus such a value stays the power of two (`2 - 1.5e-17` is 2) | emulator | linked unchanged; corrected in the copy (`-F`) |
| AS-01 | `as` | `-L`, `-W`, `-D`, `-T` documented, not implemented ("Unknown option L ignored"); `-e`, `-g`, `-C`, `-l` undocumented | real hardware, emulator | reproduced (the port of `as`, since step AS) |
| AS-02 | `as` | an unknown mnemonic (`insw`, `pusha`, `enter`, ...) assembled silently as a word with an undefined external | emulator | reproduced; with `-1` the 80186 words and eight 8086 spellings are instructions (`mutos_as`'s extension) |
| AS-03 | `as` | the floating-overflow abort message prints garbage where a file name belongs: `atof()`'s frame from the overflowing operand on | real hardware, emulator | reproduced; refused where the text runs past `atof()`'s argument; corrected in the corrected mode (`-F`) |
| AS-04 | `as` | `aam` assembles to `D6 0A`; the 8086's AAM is `D4 0A` | emulator | reproduced; corrected in the corrected mode (`-F`) |
| AS-05 | `as` | `hlt` is in the keyword table but not found: it assembles as an undefined symbol (like AS-02) | emulator | reproduced; corrected in the corrected mode (`-F`) |
| AS-06 | `as` | an operand `(bp)` with no displacement before any value of the file, then the first `.float` or `.double`: the assembler jumps to its own start (crt0's far pointer zeroed) | emulator, fuzzing | refused; corrected in the corrected mode (`-F`, with AS-10) |
| AS-07 | `as` | an odd-sized `.data` followed by `.bss`: the object is shorter than its header says (the data's pad byte and part of the relocation table are not written), `ld` would read the symbol table too early | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| AS-08 | `as` | `name = sym` before `sym` is defined: `name` becomes an undefined external symbol with the value `0x7870` (`name = sym+0` is right) | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| AS-09 | `as` | a division or remainder by zero in an expression (`.word 7/0`, `5^0`), and `-32768/-1`, is a CPU divide error: the assembler dies, no message | emulator | refused; corrected in the corrected mode (`-F`) |
| AS-10 | `as` | an operand `(bp)` with no displacement writes its 0 into the last value made: after a statement with a value, an immediate in the same statement takes that slot, and the displacement byte is the immediate's low byte (`mov ax,10(bx)` / `sub (bp),#16.` is `[bp+16]`) | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| AS-11 | `as` | a conditional branch to an indirect address (`ble @cx`, `beq @(bx)`) writes `EA` where the `jmp` part needs `FF` (`7F 02 EA E1`, not `7F 02 FF E1`) | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| AS-12 | `as` | `jmpi X` and `calli X` with a plain expression (`jmpi 5`, `calli _f`) are seven bytes - the opcode, the word, four zero bytes - where the 8086's direct far jump has five (`EA off seg`) | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| AS-13 | `as` | a source line of 128 characters or more is cut after the 127th and the rest is read as a line of its own - also when the line is a comment, so that the tail of a long comment is assembled as a statement (a symbol, an instruction, a syntax error) | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| AS-14 | `as` | a byte of `0200` or more in code (outside a comment or a string) is read in a way that depends on its value: most are taken without a message and some make the assembler lose the code of the file, `0247`, `0356`, `0366` are a syntax error, `0351` jumps into unmapped memory (AS-15 writes over crt0's far pointer) | emulator | reproduced; refused for `0351`; corrected in the corrected mode (`-F`) |
| AS-15 | `as` | a name whose hash sum is negative (a long name: the sum of signed characters times their places wraps) indexes a word below the hash table: a word of the data taken for a symbol chain, the new symbol's address written over it | emulator, fuzzing | reproduced; corrected in the corrected mode (`-F`) |
| AS-16 | `as` | an empty character constant (`''`) has the value of a byte of the stack that an earlier call left | code reading | refused; corrected in the corrected mode (`-F`) |
| AS-17 | `as` | after an "Illegal relocatable expression" in pass 2 the bytes written for the statement carry the type of an earlier expression (`6752`, a stale return address, before the first) into the object the original still writes | code reading | reproduced; corrected in the corrected mode (`-F`) |
| AS-18 | `as` | a byte constant `*n` out of range is written without a message: its low byte - sign-extended into a word operand (`add bx,*200.` is `add bx,-56`), cut for a byte operand (`mov al,*300.` is `mov al,44`) and for `int` | emulator | reproduced; `-1`'s `push` and `imul` check it (an extension); corrected in the corrected mode (`-F`) |
| AS-19 | `as` | after "cannot open output file" (also for a source read from the standard input without `-o`) and after the floating overflow that aborts an assembly the temporary file `/tmp/ASXXXXXX` is left behind | emulator | reproduced; corrected in the corrected mode (`-F`) |
| AS-20 | `as` | `bc` and `bnc` branch on the opposite carry: `bc lab` reaches `lab` when the carry is clear (as `bhis`), `bnc lab` when it is set (as `blo`) | emulator, code reading | reproduced; an error in the corrected mode (`-F`) |
| C0-01 | `c0` | folding `-32768 / -1`, `-32768 / 1` (or `%`) faults (8086 divide error) | emulator | refused |
| C0-02 | `c0` | reads past the end of the file for ever: a name, a comment or a `#` line that runs into it | emulator, fuzzing | refused |
| C0-03 | `c0` | an initialized array of zero-length elements divides by 0 | emulator, fuzzing | refused |
| C0-04 | `c0` | a member redeclared with another type: its offset and the size come from an uninitialized word | emulator, fuzzing | refused |
| C0-05 | `c0` | structure holes are not counted against `mems[128]`: the list runs over `strdec()`'s frame | emulator | refused |
| C0-06 | `c0` | `goto <expression>` stores the tree through the `cp` of before `tree()` | emulator, fuzzing | reproduced; refused where it hits live data |
| C0-07 | `c0` | an input byte 0200..0377 outside strings indexes `ctab[]` past its end | emulator | reproduced; refused for 0210..0247 |
| C0-08 | `c0` | a number longer than 64 characters runs over `numbuf` | emulator | reproduced up to 94 characters, refused beyond |
| C0-09 | `c0` | a `# line` file name longer than 63 characters runs over `filename` into `symbuf`, `hshused` and `hshtab`: the messages name the file wrongly, and a source given to `cc` by a path of 64 characters or more can fail with "Symbol table overflow" | emulator | reproduced; corrected in the corrected mode (`-F`) |
| C0-10 | `c0` | `conexp()` after a syntax error returns the word at data 8 (the code segment) | emulator | reproduced (the emulator's segment) |
| C0-11 | `c0` | "undefined; func." before the first function prints bytes from data 000d | emulator | reproduced |
| C0-12 | `c0` | an enum's size is a stale register: whether a redefined enum tag is reported depends on the storage class | emulator | reproduced |
| CPP-01 | `cpp` | an octal character constant in `#if` (`'\101'`) is tested and converted at the wrong address (the compiled code reuses a register) | emulator, fuzzing | reproduced |
| CPP-02 | `cpp` | after "illegal macro name" nothing is written up to the next `#endif` or `#else` | emulator | reproduced |
| CPP-03 | `cpp` | eight `-I` options disable `-P` (the directory list's end mark lands on `pflag`); a 21st `-D` or `-U` lands on the next variable | emulator | reproduced |
| CPP-04 | `cpp` | the yacc stack: one state and value more than it holds (the caller's saved SI, `errno`); then "yacc stack overflow" | emulator, fuzzing | reproduced |
| CPP-05 | `cpp` | actuals longer than 512 bytes run over `subst()`'s frame before "actuals too long": a wrong expansion, a crash | emulator, fuzzing | reproduced up to the frame's saved BP, refused beyond |
| CPP-06 | `cpp` | `#include "name` without the closing quote: the name is not terminated | emulator, fuzzing | refused |
| CPP-07 | `cpp` | formals' names longer than 512 bytes run over `dodef()`'s frame | emulator | refused |
| CPP-08 | `cpp` | a `-D` option longer than about 510 bytes runs over `stsym()`'s frame (a crash) | emulator | refused |
| CPP-09 | `cpp` | the linefeeds of a macro call are pushed back without the buffer check: below the buffer, over `ptrtab` | emulator | reproduced; refused where it reads libc.a's state |
| CPP-10 | `cpp` | a comment's linefeeds inside a macro call's actuals are written twice: the output's line numbers run off | emulator, fuzzing | reproduced |
| CPP-11 | `cpp` | a macro with parameters named without `(` loses the next token and leaves a spurious "unterminated macro call" for the end of the input | emulator, fuzzing | reproduced |
| CPP-12 | `cpp` | an `#if` whose expression does not parse (empty, "syntax error") counts as true | emulator, fuzzing | reproduced |
| CPP-13 | `cpp` | the token after an object-like macro's name is dropped, whatever it is: `#define X+1` defines `X` as `1` | emulator | reproduced |
| CPP-14 | `cpp` | "Can't find include file" names the line after the `#include` | emulator | reproduced |
| LD-01 | `ld` | a `-l` name of 14 characters or more is written over the strings after `/usr/lib/libxxxxxxxxxxxxxxx`: the messages change | emulator | reproduced; refused where it reaches libc.a's data |
| LD-02 | `ld` | more than 256 archive entries (members loaded, end marks) run past `liblist[]` over `cursym` and `symtab[]` | emulator | reproduced |
| LD-03 | `ld` | `ldrand()` reads a symbol type through a null pointer (crt0's word 8) | code reading | reproduced |
| LD-04 | `ld` | an undefined external's word does not complete a byte-shifted word before it: the carry goes one word on | emulator | reproduced (completed under the extension `-r`) |
| LD-05 | `ld` | "Entry point not in text" leaves the last input's entry word in the header | emulator | reproduced |
| LD-06 | `ld` | a warning sets `errlev` back to 0: an earlier error no longer counts (exit status 0, executable) | emulator | reproduced; corrected in the corrected mode (`-F`) |
| LD-07 | `ld` | an object of 32K or more of text or data: its symbol table is looked for 64K too early | emulator, code reading | refused |
| LD-08 | `ld` | a text of 65,530 bytes or more: the six bytes of "jmp $" wrap the text size | emulator | reproduced; corrected in the corrected mode (`-F`) |
| LD-09 | `ld` | `-i` or `-n` and a text of 65,468 bytes or more: the rounding to 64 bytes wraps the text size | emulator | reproduced; corrected in the corrected mode (`-F`) |
| LD-10 | `ld` | `-D` without `-i` pads the data by the text's size too little: a data symbol after it is "Multiply defined", without one the output is short | emulator | reproduced; corrected in the corrected mode (`-F`) |
| LD-11 | `ld` | an object that ends where one of its parts begins is read as if that part were empty: no message, the output short | emulator | reproduced; corrected in the corrected mode (`-F`) |
| CC-01 | `cc` | a source's name of 50 characters or more runs past `ts[]` into `av[]`, or past its `malloc()` block into the next block's header | emulator | reproduced; refused where a pointer leads past the break; corrected in the corrected mode (`-F`) |
| CC-02 | `cc` | `-P` and `-E` fill `ptemp[]` without a check: the 101st overwrites `main()`'s `pv`, `cpp` gets words of the frame as arguments | emulator | reproduced; refused from about 150 `-P` (libc.a's buffers) |
| CC-03 | `cc` | a `-K` of 9 characters or more runs over the passes' paths (`Can't find `) | emulator | reproduced |
| CC-04 | `cc` | a `-B` prefix of more than 17 characters runs into the next pass's path | emulator | reproduced |
| CC-05 | `cc` | `-o` before an option, and no object after it: `ld` gets the string at address ffff as the output name | emulator | reproduced |
| CC-06 | `cc` | with `-P`, `tmp1` .. `tmp3` are copies of a null pointer (crt0's code) | code reading, emulator | reproduced |
| CC-07 | `cc` | a source's name whose last component has more than 14 characters is not a source: it goes to `ld` as an object (`Bad format`), and with `-c` nothing is done, exit status 0 | emulator, code reading | refused (in both modes) |
| C2-01 | `c2` | `dest()` clears the register of a matching constant, not the constant, and an empty entry stays empty: a destination equal to a constant or empty loops for ever | emulator, fuzzing | refused |
| C2-02 | `c2` | "mov/push converted to push" is never counted (the conversions count as redundant moves) | emulator | reproduced |
| C2-03 | `c2` | operands and the first token copied without a check into `regs[12]`/`regs[13]` (32 bytes), `tmpop[32]`, `rt1[50]`/`rt2[50]`: from 32 characters the destination is lost, further on the opcode hash table and the nodes are overwritten | emulator, fuzzing | reproduced; refused where the opcode lookup follows text past the break |
| C2-04 | `c2` | a `test` without a comma is removed as a redundant test (`ccloc` is never set) | emulator | reproduced |
| C2-05 | `c2` | `lea` into memory clears `regs[-1]`: the low byte of the "redundant jumps" counter | emulator | reproduced |
| C2-06 | `c2` | a branch to a label followed by a jump to an undefined label: `iterate()` increments the "node" at address 0 - `optab[0]`'s opcode: `br` becomes `beq` for the rest of the run | emulator | reproduced |
| C2-07 | `c2` | an empty line (after a label alone on its line) equals the list's head: `xjump()` jumps to a label put before the head, never written, or leaves the list in a circle | emulator | reproduced; refused where the deletion after a branch never ends |
| AR-01 | `ar` | a name longer than 14 characters never matches a member: `ar r` adds the file again each time, `ar d` says "not found" | emulator | refused (in both modes) |
| AR-02 | `ar` | a member cut short: "phase error on x" but the file is written whole, its tail the old bytes of the copy buffer, and the exit status is 0 | emulator | reproduced |
| AR-03 | `ar` | owner and group are signed chars: `ar tv` shows an owner of 200 as `-56` | emulator | reproduced |
| AR-04 | `ar` | a key given 256 times counts as not given (`flg[]` is a signed char) | emulator | reproduced |
| AR-05 | `ar` | `copyfil()` counts the short reads in a 16-bit int: a member whose size is 65536 blocks of 512 bytes past the archive's end (32 MB, or any multiple of it) is copied or skipped with no "phase error" | emulator, fuzzing | reproduced |
| RL-01 | `ranlib` | "nm: %s-- no name list" prints a 14-character member name on through the header behind it (date, owner, size, the a.out header) | emulator | reproduced; refused with no 0 in the 42 bytes |
| RL-02 | `ranlib` | a file that is no archive is not closed: the 18th such argument cannot be opened ("nm: cannot open") | emulator | reproduced |
| RL-03 | `ranlib` | `arp`, `exp` and `sym` are not reset: an empty file after an archive without members passes for an archive | emulator | reproduced; refused where the old `sym` is the stack's |
| RL-04 | `ranlib` | the command line for `ar` is built in `char buf[256]` without a check: names of about 230 characters in all smash the frame | emulator | refused |
| RL-05 | `ranlib` | `ar` is run through `/bin/sh -c`: an archive name with a blank or a shell character is taken apart or expanded | code reading | refused |
| RL-06 | `ranlib` | a negative member size sends the scan round the archive for ever | emulator | reproduced (an endless run); a seek to a negative offset refused |
| RL-07 | `ranlib` | `fixdate()` dates the first member whatever it is: with `ar` failing, the first object of the archive is five seconds in the future | code reading | reproduced |
| MK-01 | `make` | `$?` in a command of a target with nothing newer: `mkqlist()` returns the AX `setvar()` left - 0, or the address of the `@` block, which `$?` then expands as a string (`echo [<six bytes of pointers>]`) | emulator, code reading | refused for the block, reproduced for 0 |
| MK-02 | `make` | a `$` that ends a string (`echo cost 5$`): `subst()` copies the terminator as the character after the `$` and goes on reading past it | emulator, code reading | refused |
| MK-03 | `make` | the 301st name in a rule is stored over `nlefts`, which follows `lefts[300]`; the test `nlefts > NLEFTS` right after catches it (the address is above 300) by luck | emulator, code reading | reproduced ("Too many lefts") while the heap is below 32K |
| MK-04 | `make` | `-d` with a wildcard dependency: `expand()` sets the block's name to 0, `TIME(%s)` reads `depname->namep` through that null pointer (the word at data 2, the system gate) and prints `TIME()=0` | emulator | refused |
| MK-05 | `make` | `$*` is a pointer to `prefix[100]` in the frame of the `doname()` that set it: read after that call has returned, it is whatever the dead frame holds | emulator, code reading | refused |
| MK-06 | `make` | stack buffers filled without a check: `docom()`'s `string[2500]`, `doname()`'s `sourcename`/`prefix`/`temp[100]` and `concsuff[20]`, `subst()`'s `vname[100]`, `srchdir()`'s `temp`/`fullname[100]`, `fatal1()`'s `buf[100]`, `yyerror()`'s `buf[50]`, `doexec()`'s `argv[200]` | emulator (`string[]`: make dies), code reading | refused |
| MK-07 | `make` | a 14-character member name in "%s is not an object module" is printed on through the header behind it | emulator | refused with no 0 in the name |
| MK-08 | `make` | a member size that takes the archive position below zero: `fseek()` fails and `getarch()` reads on from where the file was | emulator | refused |
| MK-09 | `make` | an archive of one byte, 0x65: the high byte of the magic word is the stack's, not the file's | code reading | refused |
| MK-10 | `make` | `status >> 8` on a 16-bit int: a command that exits with 128 or more is "*** Error code -56" (exit 200), "-1" (255) | emulator | reproduced |
| MK-11 | `make` | a command that is blank after its `-`/`@` prefixes (`\t- ` followed by a blank) is not the empty string `docom1()` tests for: `doexec()` returns -1 and make stops with "*** Error code -1" | emulator | reproduced |
| MK-12 | `make` | a path component of more than 14 characters is another name to make and the same file to MUTOS (`DIRSIZ`) | code reading | refused |
| MK-13 | `make` | "Make: out of memory. Stop." on the hardware for a 19 KB makefile of 124 targets (`tests/mutos_cc/README.md`); under the emulator and in the port it runs - the limit on the hardware is lower than the 64K segment | real hardware | not reproduced |
| SZ-01 | `size` | the header buffer is not reset and `fread()`'s result not tested: an empty or short file after an object prints that object's sizes again | emulator | reproduced |
| SZ-02 | `size` | `main()` has no `exit()`: the status is what `fclose()` or `printf()` left in AX - 0 for a file that is missing, 255 once standard output has failed | emulator | reproduced |
| ST-01 | `strip` | the header `head` is global and not reset: a short file passes for the one before it, "already stripped" for a file that is a magic number and nothing more | emulator | reproduced |
| ST-02 | `strip` | the file is truncated (`creat()`) before the stripped copy is written back: a failing write leaves it cut, exit status 2 | code reading | reproduced |
| ST-03 | `strip` | the temporary name is built from the low 15 bits of the process number and `mktemp()` tries only `a` .. `y`: with those names taken, or no `/tmp`, "cannot create temp file" | emulator, code reading | reproduced |
| ST-04 | `strip` | an object with its relocation (a `.o`) is stripped as well: header, text and data are written, the relocation dropped, the file can no longer be linked - no message | emulator | reproduced |
| NM-01 | `nm` | the columns do not line up: an undefined symbol gets six blanks, every other symbol four hex digits and a blank (`FORMAT` was narrowed from six octal digits, the blank field not) | emulator | reproduced |
| NM-02 | `nm` | `arch_flg` is never reset: a file after an archive on the command line is read as an archive too (an a.out file as "an archive of one member") | emulator | reproduced |
| NM-03 | `nm` | a 14-character member name runs on through the header behind it in `\nname:\n`, the `-o` prefix and "-- no name list" | emulator | reproduced; refused with no 0 in the 42 bytes |
| NM-04 | `nm` | a file that is neither archive nor object is not closed: the 18th is opened in a `FILE` beyond libc.a's table - "out of memory", or "bad format" for ever | emulator | refused |
| NM-05 | `nm` | `arp`, `exp` and `sym` are not reset: an empty file after an object keeps its magic number, a table cut inside an entry gives the old bytes back | emulator | reproduced |
| NM-06 | `nm` | a negative member size sends the scan round the archive for ever, or seeks to a negative offset | emulator | reproduced (an endless run); the seek refused |
| NM-07 | `nm` | the names are compared as signed characters: a name with a byte of 0200 or more sorts before the others; equal elements come out in `qsort()`'s swap order | emulator | reproduced |
| NM-08 | `nm` | the symbols of one object are held in one `realloc()`ed block of the 64K heap: "out of memory" for a table of a few thousand symbols | code reading | refused beyond 2000 symbols |
| TS-01 | `tsort` | an item of 50 characters or more runs over `follows[50]` into `precedes[50]`, then `x`, `j` and the `FILE` pointer `input`: wrong items, from 54 characters a crash | emulator | reproduced up to 53 and 103 characters, refused beyond |
| TS-02 | `tsort` | a byte of 0200 or more indexes `__sctab` (128 entries) past its end: whether it separates items depends on the data behind the table | code reading | refused |
| TS-03 | `tsort` | `main()` has no `exit()`: the status is what `fscanf()` or the last `printf()` left in AX - 255 for empty input | emulator | reproduced |
| TS-04 | `tsort` | `malloc()` of a predecessor list is not tested: with the heap used up the pointer is 0 and the list is written to address 0 (no message); `index()` tests and says "too many items" | emulator, code reading | refused beyond 54K of blocks |
| TS-05 | `tsort` | the 64K segment holds about 2010 items of 8 characters (28 bytes each): more is "tsort: too many items" | emulator | refused beyond 54K of blocks |
| LO-01 | `lorder` | only `T` and `D` symbols are definitions: an object that defines a bss or absolute symbol (`B`, `A`) is a reference to it, and the pair is left out | code reading | reproduced (the script) |
| LO-02 | `lorder` | the working files `$$symref` and `$$symdef` are written to the current directory, not to `/tmp` | code reading | reproduced (the script) |
| LO-03 | `lorder` | object names must end in `.o` (the manual says so): a member of another name is dropped without a message; `$*` is not quoted, a name with a blank or a wildcard is split; a symbol name with a character below the blank breaks the sort order `join` needs | code reading | reproduced (the script) |
| ED-01 | `ed` | a file name of more than 63 characters runs over `file[64]` into `linebuf`, `rhsbuf`, `expbuf` (from 964 over the buffer's pointers); after a long `e` or `f` name a command without a name copies `savedfile` onto `file` without end | emulator | reproduced within the arrays, refused past them |
| ED-02 | `ed` | the name of the command line is copied into `savedfile[64]` with no bound | code reading | reproduced within the arrays, refused past them |
| ED-03 | `ed` | `-x` without a terminal: the error comes before `setjmp()` - a jump through a zeroed `jmp_buf`; a failed `x` leaves the flag set: the next `e` keys the new temporary file with the time and fails in the middle of `init()` | code reading, emulator | refused |
| ED-04 | `ed` | without `/usr/lib/makekey` (or `/lib/makekey`) no key can be made: `crinit()` reads back the 10 bytes it wrote itself, "?crypt: cannot generate key" | code reading | reproduced (the message); refused with a `makekey` in the root |
| ED-05 | `ed` | an empty `\(\)` repeated by `\1*` loops for ever | emulator | refused |
| ED-06 | `ed` | a NUL byte in a pattern matches the 0 at a line's end, and the match runs on into the stale rest of `linebuf` and beyond | code reading | reproduced within the arrays, refused past them |
| ED-07 | `ed` | the last line of a file without a newline is dropped, its characters counted all the same ("24" for two lines and 20 characters) | emulator | reproduced |
| ED-08 | `ed` | the numbers of an address wrap in 16 bits and the address around the 64K segment before the check: `1+65536p`, `65537p`, `1+32768p` are line 1 | emulator | reproduced |
| EM-01 | `em` | `!` with nothing behind it takes the next line as the command (the newline is stored, the reading goes on to the next one) | code reading | reproduced |
| EM-02 | `em` | the shell command's buffer (100 bytes) has no bound: `!!` appends to the last command every time, `%` copies the file's name - into `savedfile`, the log's name, `file` and on | code reading | reproduced within the arrays, refused past them |
| EM-03 | `em` | `\|cmd`: the command goes into 80 bytes of the stack with no bound - from the 81st character over `commands()`' own pointer and frame | code reading | refused |
| EM-04 | `em` | `h<name>`: `/usr/lib/emhelp/` and the name go into `genbuf` with no bound | code reading | refused past `genbuf` |
| EM-05 | `em` | "sure?" reads its answer with `read(0, buf, 128)`: from a file or a pipe it swallows up to 128 bytes of the script; at the end of the input it asks for ever (the buffer keeps the last answer, or the stack's garbage) | emulator | reproduced; the endless question refused |
| EM-06 | `em` | `z` reads its answers from the standard error: not readable, or at its end, the loop to the newline reads the end for ever | emulator | refused |
| EM-07 | `em` | the input's bytes come back signed: a byte 0377 is the end of the input | emulator | reproduced |
| EM-08 | `em` | 8-bit characters in the replacement text of `s` lose their top bit (`dosub()` takes 0200 for its escape mark): `s/Q/\337/` puts `_` | emulator | reproduced |
| EM-09 | `em` | at the end of a replayed log (`-r`) the first byte of the standard input is lost and the command loop sees the end of the input | code reading | reproduced |
| EM-10 | `em` | the "line break" (`b+`, `b-`, a name ending in `.n`, `-e`) sets a flag nothing reads: the feature is missing | code reading | reproduced (the flag) |
| EM-11 | `em` | the session log's first line number is computed from `dot` before the buffer is set up: "26231" at the start, the old buffer's line after `e` | code reading | reproduced |
| EM-12 | `em` | `>` and `<` restart the command loop without reading the rest of their line: the newline behind them prints the next line | emulator | reproduced |
| EM-13 | `em` | `\|` leaves SIGPIPE ignored and sets SIGINT and SIGHUP to em's handlers afterwards, also when they were ignored at the start; a child whose `execl()` fails goes on as a second editor | code reading | reproduced (the signals); not the failed exec (the port's child ends) |

## `c1`

### C1-01 Branches on stale flags after `not` and `mov`

- **Symptom.** `if (~a || n++) ;` with `a = -1` skips `n++` (C: `~a` is 0,
  so `n++` runs). `z = (!y >= 0);` with `y = -5` gives 0 (C: 1).
- **Mechanism.** `cctab`'s list for op 34 - used by `!`, unary `-`, `~`,
  `+`, `-`, `>>`, `<<`, `|`, `^` - is the single row `%n,n` / `H` (row
  40c2, `tests/realbin/c1_tables.txt`): compute the operand and branch on
  the flags its computation set. On the PDP-11 every instruction those
  templates end in sets the condition codes; on the 8086 `not` sets no
  flags, and neither does the `mov di,*0.` / `mov di,*1.` of a logical
  value. So `~e` as a condition is `... / not di / bne L`, branching on
  whatever instruction set the flags before (in a `fuzz_c.py` program,
  the `add` of an address computation; after an `imul` the flags are
  undefined), and `!y >= 0`, which `cbranch()` (text 2bba) sends to
  `cctab` as `!y` against 0, branches after the `mov` on the flags of the
  `cmp y,*0` before it.
- **Evidence.** Emulator: the two triggers above, run through the real
  `c0` and `c1` and executed with `tests/mutos_cc/fuzz/x86sim.py` (which
  models the 8086 flags). Most of `fuzz_c.py`'s "as the real compiler"
  programs (about 0.9% of all) are this.
- **This project.** `mutos_c1` reproduces it (it is the original's
  table); **corrected in the corrected mode** (`-F`; step F1, 2026-11-08):
  for `~`, `!` and a shift by a count that is not a constant, an int or
  char tree, the row ends in `or r,r` (`orb` for a char) on the register
  that holds the value - the row `HAorJ\311A,IA\n` -, the test `rcexpr()`
  appends when `cctab` has no row at all; the computation is the
  original's. The other six ops of the list end in an instruction that
  sets the zero and the sign flag (`neg`, `add`, `sub`, `or`, `xor`, a
  shift by a constant, folded when the constant is 0) and keep the row;
  the overflow flag after a shift by a constant other than 1 is C1-15.
- **Fix idea** (the one taken). End op 38's (`~`) row and the
  logical-value path with a flag-setting test (`or R,R`, as `rcexpr()`
  already appends when it falls back from `cctab` to `regtab`); check the
  other ops of the list for instructions that leave the flags (a shift by
  `cl` with a count of 0 does).
- **A third form** (found 2026-11-08 by the diagnostic hook of step F0):
  `<<` and `>>` by a count that is not a constant are in the same list;
  `if (x << n)` is `mov di,_x` / `mov cx,_n` / `sal di,cl` / `beq L`, and
  with `n` 0 the shift leaves the flags as they were.
- **Hook** (2026-11-08, [docs/RULES.md](RULES.md)): `rule_c1_01()`, given
  the template of a row once matched (until F1 at the template letter `H`,
  diagnostic): it reports each use of the row for `~`, `!` and a shift by
  a variable count - "met" in the original mode, and for a long or
  floating tree, which it leaves alone; in the corrected mode it returns
  the row with the test ("applied"). Met in the tree's real code: never -
  not in the construct corpus, the floating-point probes or the kernel
  sources of the tree; in the 3,000 `fuzz_c.py` programs of
  `tests/rules/check_accounting.py --fuzz 3000 --base-only` (seed 1, half
  of them with longs) 69 times, all `~`.
- **Checked** (`tests/rules/check_corrected.py`): two triggers - the
  symptom's `~a || n++` and `!y >= 0` with flags `x86sim.py` knows, and
  `x << k`, `x >> k` with `k` 0 after a comparison that set the zero flag
  (the original 100, C 1230); `~(a + b)`, `(x << k) && a`, `(x >> k) ?
  :` and `~f()`, whose value is in `ax` (C 140; `x86sim.py` refuses the
  original's code) - give C's values with `-F`, linked and run under
  `mutosemu.py` with and without `c2` too, where the original's code gives
  100 without `c2` and 44 with it (other instructions, other stale flags).

### C1-02 `e * 0` and `e & 0` drop `e`'s side effects

- **Symptom.** `s = (u = 7, x) * 0;` leaves `u` unchanged.
- **Mechanism.** `acommute()` (text 4f0a, v7's `c12.c` unchanged here)
  returns the constant 0 of a `*` or `&` chain without looking at the
  other operands. A v7 bug, not a MUTOS one.
- **Evidence.** Emulator (the trigger, `x86sim.py`); `fuzz_c.py`.
- **This project.** Reproduced; **corrected in the corrected mode** (`-F`;
  step F1, 2026-11-08): the operands with a side effect are kept, in their
  order, as a comma expression (`SEQNC`, as `c0` writes a comma) before the
  0 - `(u = 7, x) * 0` is `((u = 7, x), 0)` -, the others dropped as the
  original drops them all; a list without a side effect still folds to 0.
- **Fix idea** (the one taken). Return the constant only if no other
  operand has a side effect (an assignment, `++`/`--`, a call); otherwise
  keep the operands as a comma list before the 0.
- **Hook** (2026-11-08, [docs/RULES.md](RULES.md)): `rule_c1_02()` reports
  a 0 returned for a list with an operand that has a side effect ("met",
  until F1 a diagnostic hook), and in the corrected mode returns the comma
  expression ("applied"). Met in the tree's real code: never; in the
  3,000 programs of C1-01's count once.
- **Checked** (`tests/rules/check_corrected.py`): three triggers - the
  symptom's shape with `&` and `++` too; in a condition, as an argument
  (`f() * 0` calls `f`) and in a sum; into a char, an unsigned and a long,
  as an index, in a pointer sum, under `?:`, `switch` and as an argument -
  give the original's values without a switch and C's with `-F`, under
  `x86sim.py` and, linked, under `mutosemu.py` with and without `c2`.
  `((u = 4) * 0) == 0` compiles in the corrected mode; without it, it is
  C1-12 (below).

### C1-03 `x = l++` loses the carry

- **Symptom.** `long l; int x; l = 65535; x = l++;` leaves `l` 0, not
  65536.
- **Mechanism.** `delay()` (text 1bd0) takes the postfix `++` out of the
  tree with `sdelay()` (text 1c94), which puts its operand back as
  `ncopy()` (text 1cfe) gives it - a copy only of a register variable, so
  any other name's node is then in the tree and in the increment at once.
  Compiling `x = (int)l` with that node, `unoptim()`'s LTOI case (text
  4746) turns the node itself into the long's low word - its offset raised
  by 2, its type int -, and the increment that follows is an int increment
  of the low word: `mov di,2.+_l` / `inc 2.+_l`, the carry into the high
  word lost. (Read 2026-11-08 for the hook of step F0; until then this
  entry said `unoptim()` distributed the conversion into the `++`.) `x =
  l--` loses the borrow the same way (`dec 2.+_m`).
- **Evidence.** Golden `tests/mutos_cc/fltprobe/p31_long4.s.golden`
  (the code); emulator (the value, `x86sim.py`: returns 1 where C
  gives 11 for `(int)(l >> 16) * 10 + (x == -1)`).
- **This project.** Reproduced; **corrected in the corrected mode** (`-F`,
  `MUTOS_MODE=corrected`; step F1, 2026-11-08): the increment of a long
  gets a copy of its name node before the tree is compiled, so that what
  `unoptim()` does to the node left in the tree is not done to the
  increment's - `mov di,2.+_l` / `add 2.+_l,*1.` / `adc _l,*0`. A tree that
  leaves the node alone compiles as before.
- **Fix idea** (the one taken). Let `sdelay()` put a copy of a long's name
  node back into the tree (or `unoptim()` change a copy), so that the
  increment keeps the long.
- **Hook** (2026-11-08, [docs/RULES.md](RULES.md)): `rule_c1_03()`, in
  `delay()` before the tree is compiled; once the statement is compiled it
  reports an increment of a long whose name node in the tree is no longer
  a long - "met" in the original mode, "applied" (the copy kept the
  increment a long's) in the corrected mode; until step F1 it was a
  diagnostic hook after the compilation. **Met in the kernel**:
  `tests/mutos_cc/11_kernel/09_amx.c`, lines 1344 and 1427 -
  `setbyte(ds,(int)temp++,*src_off++)` and `x = getbyte(ds,(int)temp++)` on
  the local long `temp` (`inc *-16.(bp)`, its low word); also in the
  probes `fltprobe/p31_long4.c` and `p34_long5.c` (`--`); in the 3,000
  programs of C1-01's count 59 times (`fuzz_c.py --longs` writes `x =
  r++`). In the corrected mode the kernel's `amx.o` changes at both lines
  (`inc *-16.(bp)` becomes `add *-16.(bp),*1.` / `adc *-18.(bp),*0`).
- **Checked** (`tests/rules/check_corrected.py`): two triggers - `x = l++`
  and `x = m--` on file-scope longs, `y = a++` on a local, and the
  kernel's shape `f((int)t++)` - give the original's values without a
  switch and C's with `-F`, under `x86sim.py` and, linked and run under
  `mutosemu.py` with and without `c2`, as programs.

### C1-04 An assignment passed as a floating argument pops twice

- **Symptom.** `f = half(d = 3.0);` stores `d` with `fstdp` (store and
  pop) and then pushes the argument from the floating-point stack again -
  one value popped twice. `c1`'s own model of the stack notices and
  reports "floating point stack underflow" (exit status 1, the `.s`
  written whole).
- **Evidence.** Goldens `p21_fltexp`, `p28_fltstk`, `p37_fltstk3`,
  `p41_fltstk4`, `p45_fltstk5`, `p49_fltstk6`, `p53_fltstk7`,
  `p57_fltstk8` (`tests/mutos_cc/c1_errors.txt` lists their messages);
  `x86sim.py` stops on them with "'fstdp' with an empty floating-point
  stack".
- **Mechanism.** Every argument is pushed through `sptab` (`comarg()`).
  `rcexpr()` tries the table asked for first, with `fpkeep` - its nesting
  counter - raised; a floating assignment has no `sptab` row, so it is
  compiled a second time through `regtab` and the value pushed from the
  floating-point stack ("fixup": `sub sp,*8` / `mov ax,sp` / `call
  fstdp`). That second try runs with `fpkeep` as it is - 0 at the
  outermost level -, and the rows of `=`, `+=`, `-=`, `*=`, `/=` on a
  floating value end in the store `fstB1<R>`, which pops (`fstdp`,
  `fstsp`) while `fpkeep` is 0. Inside an enclosing evaluation (`x =
  half(d = 3.0)` through its conversion, an operand of `+`) `fpkeep` is
  raised and the code is right; `+=` and `-=` on a name are hoisted out
  (`sreorder()`) and the name pushed, right as well. The model's message
  comes where it goes below 0, not always at the store (`half(d = 3.0);`
  alone in a function has none) - wrong code without a message then.
- **Which forms** (2026-12-02): an `=`, `+=`, `-=`, `*=` or `/=` on a
  floating value - to a name, an element, through a pointer, a float
  converted - as a call's argument at a statement's outermost level:
  `f = half(d = 3.0)`, `half(t[i] += 1.0)`, `add(d = i, e = 2.0)`.
- **This project.** Reproduced, messages included; **corrected in the
  corrected mode** (`-F`; step F4, 2026-12-02): such a second try runs
  with `fpkeep` raised, as the first - the store keeps the value for the
  push (`fstd`), and the model counts it.
- **Fix idea** (the one taken). Store with `fstd` (no pop) when the
  assignment's value is used, as `x = half(d = 3.0)` already gets. A row
  without `R` does not depend on `fpkeep`, and every row with it ends in
  the store, so raising `fpkeep` for the second try changes exactly the
  popping store.
- **Hook** (2026-12-02, [docs/RULES.md](RULES.md)): `rule_c1_04()`, which
  makes `rcexpr()`'s second try through `regtab` - for `sptab`, a floating
  assignment operator and `fpkeep` 0 "met" in the original mode, "applied"
  in the corrected mode (`op=`).
- **Checked** (`tests/rules/check_corrected.py`): two triggers - `f =
  half(d = 3.0)`, `half(e = 5.0)`, `half(t[i] += 1.0)`, `half(*p *= 2.0)`,
  `half(g /= 0.5)` on a float (C 30253); `note(d = 3.0)` as a statement, `add(d
  = i, e = 2.0)` in a loop, `add(*q -= 1.0, e)` (C 5462) - the original
  refused ("floating point stack underflow"), under `x86sim.py` and,
  linked, under `mutosemu.py` with and without `c2`. The goldens
  (`p21_fltexp` ...) keep the original's code and messages without a
  switch.

### C1-05 Hoisted `+=` values left on the floating-point stack

- **Symptom.** `x = (d += ++w + ++y) > 2.0;` stores `d` with `fstd` (no
  pop): the value stays on the runtime's floating-point stack, used by
  nothing, without a message. Enough such statements in one file push
  `c1`'s model past its top: "Floating point stack overflow; simplify
  expression" (`p52_fltinf8`: twenty-two, `p56_fltinf9`: eighteen).
- **Mechanism.** `sreorder()` (v7's, text 1980) hoists an operand that is
  an assignment operator on a name - `d += ++w + ++y` - out of the
  expression: it is compiled for its effect (`efftab`) first, and the
  expression reads the name again. The code tables store a floating value
  computed on the stack with `fstB1<R>`, and `R` makes the store pop
  (`fstdp`) only while `fpkeep`, `rcexpr()`'s nesting counter (data
  000a), is 0. A relation whose value is taken is compiled from inside
  `cexpr()` (`cbranch()`, then `rcexpr()` again), with `fpkeep` raised,
  so the hoisted store there keeps its value (`fstd`), which nothing uses
  or pops: one slot of the runtime's eight (`stacks.o`) per execution, and
  one level of `c1`'s model of the stack per statement. A `+=` of an
  operand in memory (`d += w`) has a row that pops in any case; one whose
  operand is computed (`d += w + 1.0`, `d -= ++w`) does not. In a loop the
  runtime's stack overflows: SIGFPE at the ninth value.
- **Evidence.** Goldens `p48_fltinf7`, `p52_fltinf8`, `p56_fltinf9`
  (messages in `c1_errors.txt` and `fltprobe/round14.log`); emulator
  (2026-11-30): a loop of ten such statements, linked with `libc.a`, ends
  with SIGFPE (exit status 136 under `mutosemu.py`, with and without
  `c2`).
- **This project.** Reproduced, messages included; **corrected in the
  corrected mode** (`-F`; step F4, 2026-11-30): a floating `+=` or `-=`
  hoisted with `fpkeep` raised is compiled as a statement is, with
  `fpkeep` 0, so that its store pops; what its own operands keep for its
  computation is kept as before.
- **Fix idea** (the one taken). `fstdp` there: compile the hoisted
  statement with `fpkeep` 0; or pop the value after the comparison.
- **Hook** (2026-11-30, [docs/RULES.md](RULES.md)): `rule_c1_05()`, which
  compiles the hoist in `sreorder()` in place of its `rcexpr(optim(p),
  efftab, ~reg)`: for a floating `+=` or `-=` with `fpkeep` raised it
  reports "met" in the original mode where the compilation left levels on
  `c1`'s model (`model=`), and in the corrected mode compiles it with
  `fpkeep` 0 ("applied" - also where the row pops anyway and nothing
  changes: which row the store takes is decided inside). Met in real code:
  never (step F4's measurement; the V7 sources and the kernel's have no
  floating code of this shape).
- **Checked** (`tests/rules/check_corrected.py`): two triggers - the
  symptom's shape ten times in a loop, which fills the runtime's stack
  (`x86sim.py` models its eight slots since 2026-11-30: "onto a full
  floating-point stack"; linked and emulated: SIGFPE, 136) and gives C's
  value with `-F` (666); nine hoisted `+=` and `-=` under relations whose
  value is taken - a comparison assigned, an argument, `?:`, `==`, `!=`,
  `<=` -, which the original does not compile ("Floating point stack
  overflow; simplify expression", exit status 1) and `-F` does (C 1177);
  with `-F` linked and run under `mutosemu.py` with and without `c2`.

### C1-06 `l <<= i` on a local long jumps into an instruction for `i == 0`

- **Symptom.** With a count of 0, `l <<= i` / `l >>= i` on a local
  (`bp`-relative) long jumps two bytes into the instruction after the
  shift loop; through a pointer (`*p <<= i`) three bytes.
- **Mechanism.** The template skips the shift loop and the two stores
  with `jz .+16`, counting four bytes per store - right for a file-scope
  long (`mov _l,di` is `89 3E lo hi`), wrong for a local (`mov
  *-8.(bp),di` is `89 7E F8`, three bytes) and for a long through a
  pointer (`mov (bx),di` / `mov +2(bx),si`, two and three bytes). Twelve
  rows of `regtab` and `efftab` have it (`jz .+16` or `jz .+16.`).
- **Evidence.** Golden `fltprobe/p38_long6.s.golden`; `x86sim.py`
  refuses to run that path ("'jz .+16' with a count of 0 past 6 bytes of
  stores, not 8"; until 2026-11-08 it knew only the three-byte stores).
- **This project.** Reproduced (the code is the original's); **corrected
  in the corrected mode** (`-F`; step F1, 2026-11-08): the row's jump
  skips the loop only, `jz .+8` - the original's own form in its rows for
  the value of `l << i` -, whatever the stores are; with a count of 0 the
  stores then write back the two registers the row loaded from the place
  they store to. Every such row is changed, a file-scope long's too, where
  the original's jump was right: the stores' bytes cannot be foreseen
  before the row prints them, and two stores more with a count of 0 cost
  nothing in what the program computes.
- **Fix idea.** A label after the stores instead of `.+16`; taken
  instead: `jz .+8`, past the loop of three two-byte instructions (the
  distance the original's `loop .-4` relies on as well).
- **Hook** (2026-11-08, [docs/RULES.md](RULES.md)): `rule_c1_06()`, given
  the template of a row once matched: in the original mode it reports a
  row with `jz .+16` whose two stores, as printed, are not 8 bytes ("met",
  `stores=`; since F1 a `+2(bx)` counts as the three bytes `mutos_as`
  makes of it, not four); in the corrected mode it returns the row with
  `jz .+8` and reports it ("applied"). Met in the tree's real code: never
  - no kernel source has such a shift (the kernel's `c2` output of
  `tests/mutos_as/kernel_opt/` has no `jz .+16`); in the probes
  `fltprobe/p38_long6.c` (lines 33, 35) and `p42_long7.c` (43, 45), each
  with stores of 6 bytes; in the 3,000 programs of C1-01's count 237 times
  (`p <<= i` on a local long).
- **Checked** (`tests/rules/check_corrected.py`): two triggers - a local,
  a file-scope long and one through a pointer shifted by 0 and by 2, and a
  count computed first (the rows with `pop cx`) - `x86sim.py` refuses
  without a switch (the stores 6 bytes) and gives C's values with `-F`,
  linked and run under `mutosemu.py` with and without `c2` as well.

### C1-07 Folding a long constant shift jumps into an instruction

- **Symptom.** `l = 0x12345678L >> 4;` - any long constant shifted right
  by a constant count - makes `c1` crash, loop or write garbage (under the
  emulator: stopped at a wild address; `100000L >> 1` ended in "Missing
  temp file"; one fuzz program got a NUL in its `.s` and "Arg count").
  `l = 0x12345678L << 0;` the same.
- **Mechanism.** `lconst()` (text 5538) shifts a long `>>` by the count's
  HIGH word (text 5699: `mov cx,[bp-0xc]`) and `<<` by its LOW word; when
  that word is 0 its `test cx,cx` / `je` lands at text 56b4, one byte into
  the `jmp` before the switch's jump table (text 56b6), and the CPU runs
  the table as code. For `>>` the high word of any real count is 0.
- **Evidence.** Emulator (the triggers above); `c1fuzz.py`: 17 refusals
  and 15 runs of the original that did not finish in 6,000 programs.
- **This project.** Refused ("a long constant shifted right by a count
  below 65536 (lconst() jumps into an instruction)"); the fuzzer checks
  that the original wrote the same up to there - only what it had
  written out, since its unflushed stdio buffer may be changed - or did
  not finish.
- **Corrected in the corrected mode** (`-F`; step F4, 2026-11-30): both
  directions shift by the count's low word, a count of 0 leaves the
  constant; from 32 on every bit is shifted out, as the loop does (0 for
  `<<`, 0 or -1 for `>>`). Without a switch the port refuses as before.
- **Fix idea** (the one taken). Shift by the count's low word in both
  directions, and jump past the loop to the store (text 56ac/56fc), not
  into the `jmp`.
- **Hook** (2026-11-30, [docs/RULES.md](RULES.md)): `rule_c1_07()`, in
  `lconst()`, gives the count the fold shifts by: in the original mode the
  original's word, or -1 where it jumps (`lconst()` then refuses, "met",
  `n=` the low word - not written, as the port stops); in the corrected
  mode the low word ("applied" where it differs from the original's or the
  original jumps). Met in real code: never (step F4's measurement). Of
  `c1fuzz.py`'s programs through the ported passes (2,000, seed 1) 15 are
  refused here without a switch and none with `-F`.
- **Checked** (`tests/rules/check_corrected.py`): two triggers - `>>` by
  4, by 8 of a negative constant, by 1, `<<` by 0 and by 40 (C 31); in
  initializers, in a function's expression and converted to an int (C
  7531) - refused without a switch, C's values with `-F`, linked and run
  under `mutosemu.py` with and without `c2`.

### C1-08 `longrel()` overwrites the saved `xzero`

- **Symptom.** A later long comparison takes its branch from outside
  `lrtab[]`.
- **Mechanism.** When `longrel()` (text 2e6a) falls back to testing a
  register pair word by word ("test hi,hi / jne / test lo,lo"), it stores
  the label it makes in the variable that holds the saved `xzero` (text
  2f83), so `xzero` comes back as a label number. A later `xlongrel()`
  (text 2fc4) indexes `lrtab[xzero]` with it (or with an `xop` of 0) and
  reads whatever lies past the table.
- **Evidence.** Code reading; `c1fuzz.py`: 20 refusals in 6,000
  programs. Measured 2026-12-02 (`c1fuzz.py`'s generator, seeds 1 to 3,
  6,000 programs, the port alone): 20 refusals again, 19 of them a long
  value tested inside an enclosing long comparison, in the same statement -
  `if (l > ((l & m) ? m : 7L))`: the `?:`'s condition `l & m` has no row
  in `cctab`, so `longrel()` tests it word by word and leaves its label in
  `xzero`, and the outer comparison's row, whose operands are computed
  before its branches, then reads it. (The note here until then said that
  the stale value came from an earlier statement; `longrel()` sets
  `xzero` anew on entry, so only a comparison in progress reads it.) The
  20th is `xop` 0 - a long comparison of two constants as a value
  (C1-13), whose row is reached outside `longrel()`; C1-13's correction
  folds it.
- **This project.** Refused ("xlongrel() reads outside lrtab[] (a stale
  xzero or xop)"); **corrected in the corrected mode** (`-F`; step F4,
  2026-12-02): `xzero` restored after `longrel()` to what it was before
  the call - what `longrel()` restores itself when it makes no label, and
  what its saved copy held before the label overwrote it.
- **Fix idea** (taken in effect). A variable of its own for the label. The
  rule does it around the call (`cbranch()` is `longrel()`'s one caller),
  so that the ported `longrel()` stays the original's and the hook one
  line.
- **Hook** (2026-12-02, [docs/RULES.md](RULES.md)): `rule_c1_08()`, which
  makes `cbranch()`'s call of `longrel()`: a comparison compiled by a row
  while one inside it left a label in `xzero` - "met" in the original mode
  (seen only where the row has no branch of `xlongrel()` after it: the port
  refuses first otherwise), "applied" in the corrected mode (`label=`).
- **Checked** (`tests/rules/check_corrected.py`): two triggers - `l > ((l &
  m) ? m : 7L)` in a condition, `m < ((l & n) ? l : 2L)` as a value,
  `((l ^ m) ? l : m) == 6L` (C 103); `a[i] >= ((a[i] & 1L) ? 5L : a[i] -
  1)` in a loop, `g(l) > ((l & 3L) ? 4L : 8L)` as a loop's condition (C
  304) - the original refused, under `x86sim.py` and, linked, under
  `mutosemu.py` with and without `c2`. `c1fuzz.py`'s generator, seeds 1
  and 2, 4,000 programs: the corrected mode logs `applied` in 21, every
  program the original mode refuses at `lrtab[]` (16) and five it refuses
  earlier for another bug or (one) where nothing reads the label; none
  refused at `lrtab[]` any more.

### C1-09 The register "after" AX

- **Symptom.** `d = (d * e) + u;` (doubles `d`, `e`, an unsigned `u`) -
  an unsigned converted to floating after a computed operation - writes
  118 bytes of `libc.a`'s `_ctype_` table as a register name ("mov
  <garbage>,ax" / "sub ax,ax" / "push <garbage>" / "push ax" / "call
  ltof"). The real `as` rejects the lines ("***ERROR*** syntax error").
- **Mechanism.** The template builds a long in a register pair starting
  at the register it was given; registers are handed out downwards
  (`reg1 = reg - 1`), so the pair starting at AX (number 0) wants
  register -1, and `regname[-1]` is the word before the table (data
  001e), which points into `_ctype_`. Register 8 (`regname[8]`, data
  0030) prints `C=<A@?>EDCBJ` - seen once in fuzzing.
- **Evidence.** Golden `fltprobe/p19_open3.s.golden` (lines 229 on,
  `tests/mutos_cc/invalid_goldens.txt`), the real `as` on it
  (`fltprobe/p19_as.log`), emulator; the most common refusal of
  `c1fuzz.py` (634 of 6,000 programs).
- **More ways in** (measured 2026-11-30, for step F4: `c1fuzz.py`'s
  generator, 2,000 programs of seed 1 through the ported `cpp`, `c0` and
  `c1` alone): 196 refused at `regname[-1]` and 1 at `regname[8]`; of the
  same programs in the corrected mode of 2026-11-30, 118 and 1. Analysed
  2026-12-01: the rows are right, the registers they are given are not.
  `c1` hands out registers downwards - a template given R may use R down
  to AX; the ones above may hold the values of the expression around it,
  or are register variables (DI, SI: a function with two leaves DX and
  AX) - and a long is a pair, R and the register below it. Of the 118
  (the original refuses 117 of them at `regname[-1]` too; counted there),
  the register came down to AX in the operand of a conversion to a long
  in 78 (`F1d`, `F1!`: into the register below R, AX when R is DX), in
  the second arm of `?:` in 23 (the register the first arm's value came
  back in: AX after a product, a quotient, a call, a floating operation),
  and in a template that takes over the register its operand came back in
  and then names the one below it in 8; 86 were in a function with two
  register variables. What then needs the register below AX is in 60 a
  long tested for zero (`l ? a : b`, `l && x`: `cctab`'s row 3f04 loads it
  into R and the register below), in 23 a long loaded otherwise, in the
  rest a long computed, a char converted. 5 of the 118 were C1-17 (a row
  that names a register it did not set), and the one at `regname[8]` is
  C1-19.
- **This project.** Refused at the register name, the number in the
  message ("a register number outside regname[], -1"), after everything
  before it; `c1fuzz.py` checks the original wrote exactly the bytes
  `regname[r]` points at. **Corrected in the corrected mode** (`-F`; step
  F4, the unsigned-to-floating form 2026-11-30, every form 2026-12-01):
  where the original would print a register outside `regname[]`, the tree
  is compiled with a higher register instead, the registers between
  pushed before and popped after, its value moved down to the register it
  was given. `rcexpr()` compiles every tree under an attempt that can be
  taken back (`docs/RULES.md`, "Attempts"); when it reaches a register
  outside `regname[]`, the innermost attempt with a higher register to
  try - up to `nreg`, not through `cctab` (a long relation branches out
  of the tree), for a long only from DX on - compiles it again with it.
  The output differs from the original's only where the original prints
  such a register. Some of the saved registers hold nothing (the operand
  of a conversion to a long: DX is free there) - two instructions too
  many, not a wrong value; the form of 2026-11-30 is one of them (`push
  dx` / the conversion in DX:AX / `pop dx` - the row rewritten to DX:AX
  before had the same effect without the two). Measured: `c1fuzz.py`'s
  generator, seeds 1 to 3, 6,000 programs - no register outside
  `regname[]` left; `fuzz_c.py --longs --regs --mode corrected` (two
  register variables, longs tested for zero), seeds 11 and 12, 4,000
  programs - every one C's values, 15 of seed 11's refused without a
  switch at `regname[-1]`.
- **Fix idea** (the one taken). Not a row: where a template is given AX
  and needs more, compile its tree with a higher register, saving the
  registers between. Making the caller give a long a register above AX
  (or the stack) at each of the places above would change the original's
  code where it is right; trying the original's way first changes nothing
  there.
- **Hook** ([docs/RULES.md](RULES.md); 2026-11-30 a row's template in
  `cexpr()`, since 2026-12-01 `rcexpr()` on entry): `rule_c1_09()`, given
  the tree, its table and its register. In the corrected mode it compiles
  the tree under an attempt and logs `applied` where it compiled it with
  a higher register (`reg=`, `to=`); in the original mode nothing - the
  port refuses there. Met in real code: never (step F4's measurement: no
  program of the V7 sources or the kernel's is refused).
- **Checked** (`tests/rules/check_corrected.py`): four triggers - the
  symptom's `d = (d * e) + u` (C 6); the conversion in an argument, a
  comparison, a difference, a product and `d += u` (C 6802); `(long)(l ?
  r1 : r2) + m` with two register variables, a long `?:` of a product,
  `l && m` in a `?:` arm (C 9814); the second arm of `?:` after a
  floating quotient, an unsigned `?:` made a long, a long `?:` as an
  argument (C 23003) - refused without a switch, C's values with `-F`,
  linked and run under `mutosemu.py` with and without `c2` too; and
  `fuzz_c.py --longs --regs --mode corrected` there (one seed).

### C1-10 The SIGFPE handler is not re-armed

- **Symptom.** A second floating overflow in one compilation (an
  `atof` overflow, L-07) kills `c1`: no message, the `.s` cut to whole
  512-byte buffers, exit by the signal.
- **Mechanism.** `main()` (text 00d6) installs `fpeintr()` (text 00b6)
  once with `signal(8, fpeintr)`; v7's kernel resets a caught signal to
  its default, and `fpeintr()` does not call `signal()` again.
- **Evidence.** Emulator (`mutosemu.py` delivers signals as v7's kernel
  does).
- **This project.** Reproduced (`mutos_c1` truncates its `.s` the same way
  and exits with 128 + SIGFPE). **Corrected** in the corrected mode since
  step F6 (2026-12-13, decision 19; the rule C1-10, `docs/RULES.md`): every
  overflow is the message and the constant 1.0, as the first one is; `c1`
  writes its `.s` whole and ends with exit status 1.
- **Fix idea.** `signal(SIGFPE, fpeintr)` in `fpeintr()`.
- **Hook** (2026-12-13, [docs/RULES.md](RULES.md)): `rule_c1_10()` in
  `c1_atof()`, at an overflow after the first. `tests/rules/check_corrected.py`
  compiles two triggers in every mode: the messages, the `.s` cut (512
  bytes a buffer) in the original mode, whole with `-F` and the same as with
  1.0 written for each constant.

### C1-11 Bit-field `*=`, `/=`, `%=`, `<<=`, `>>=`

- **Symptom.** For a bit-field `s.f` (signed or unsigned), `s.f *= x`
  and `s.f <<= x` give "Unimplemented field operator" (twice) and "No
  code table for op: =*" / "=<<"; `s.f /= x` "No code table for op 118",
  `s.f %= x` "... op 120", `s.f >>= x` "No code table for op: >>" (by a
  power of 2, `/=` and `%=` give ">>" and "=&") - exit status 1. `+=`,
  `-=`, `&=`, `|=`, `^=`, `++`, `--` compile (wrongly where C1-21 and
  C1-23 meet them).
- **Mechanism.** v7's `lvfield()` (`c12.c`; text 4dd6) handles only some
  operators on a field - `=`, `+=`, `-=`, `&=`, `|=`, `^=`, `++`, `--` -,
  each as an operation on the field's word; for `*=` and `<<=` it
  reports the message, and `optim()` (text 3e3c) meets the tree a second
  time when it is compiled. `/=`, `%=` and `>>=` never reach it: `c0`
  types a field unsigned, `optim()` makes them `ASUDIV`, `ASUMOD`,
  `ASULSH`, and their `opdope[]` has no `LVALUE` flag - so they go to the
  code tables, which have no row for an operator on a field.
- **Evidence.** Emulator (the original `c1` gives the messages and the
  `.s` of `mutos_c1`).
- **This project.** Reproduced (messages, status, `.s`); **corrected in
  the corrected mode** (`-F`; step F4, 2026-12-01): `s.f op= x` is
  compiled as `s.f = s.f op x`, the field read as `c0` writes a field's
  value; the value is the field's new value. Where the word's address has
  a side effect (`p++->f *= 2`), it is computed once into SI or DI, a
  pin ([docs/RULES.md](RULES.md), "Pins"). In a function whose two
  register variables are both named in the statement there is no
  register for a pin, and the original's messages stay.
- **Fix idea** (the one taken). Rewrite them as `s.f = s.f op x` - before
  `lvfield()`, where all five are still the field's operator.
- **Hook** (2026-12-01, [docs/RULES.md](RULES.md)): `rule_c1_11()`, given
  `optim()`'s tree whose left operand is a field, before `lvfield()`:
  each of the five operators - "met" in the original mode (`op=`, `pin=1`
  where the address has a side effect), "applied" in the corrected mode;
  "met" with `pin=none` where no register is left for a pin.
- **Checked** (`tests/rules/check_corrected.py`): two triggers - the five
  operators on a field by name, by element `t[i]`, through a pointer in
  memory and a register pointer, as statements and as values (C 18221,
  refused without a switch); through `p++->`, `(++p)->`, a function's
  result, as an argument and a condition, and `q++->` with `q` a register
  variable - the pin in SI (C -31214, refused without a switch) - under
  `x86sim.py` and, linked, under `mutosemu.py` with and without `c2`.

### C1-12 A relation of a long constant cast to int: "C error: const"

- **Symptom.** `x = ((int)100L <= 13);` makes `c1` report `5: C error:
  const` (exit status 1, the `.s` written whole) and store 100 into `x`
  (`mov *-6.(bp),*100.`); `if (((int)100L <= 13) != x)` compares `x`
  with 100.
- **Mechanism.** `c0` folds a relation of two int constants, but not
  `(int)100L`, an LTOI of a long constant. `c1`'s `unoptim()` (text 4746,
  the LTOI case) makes that a constant; `optim()` (text 3e3c) then sends the
  relation, now of two constants, to `const_()` (text 5416), which has no
  case for a relation: it reports "C error: const" and leaves the left
  constant, which `optim()` returns in place of the relation. v7's `c0`
  folds every relation of constants, so v7's `c1` never meets one.
- **Evidence.** Emulator: the trigger above, the original `c0` and `c1`
  (the same `.s` and messages as `mutos_c1`'s); found 2026-11-08 by
  `fuzz_c.py --longs` with the oracle (once in 150 programs).
- **A second way in** (found 2026-11-08 with C1-02's triggers): any
  operand that only `c1` makes a constant. `if ((x * 0) == 0) y = 1;`:
  `c0` does not fold `x * 0`, `acommute()` does (C1-02's path), and the
  relation `0 == 0` goes to `const_()` - "5: C error: const", exit status
  1, and the code tests the 0 (`mov di,*0.` / `test di,di` / `beq`), so the
  branch is never taken. Emulator: the original `c0` and `c1` give the same
  `.s` and message as `mutos_c1`. With a side effect in the product
  (`((u = 4) * 0) == 0`) the corrected mode has no constant there any more
  (C1-02's correction) and compiles it; `(x * 0) == 0` still meets C1-12
  in either mode.
- **This project.** Reproduced, the message too; **corrected in the
  corrected mode** (`-F`; step F4, 2026-12-02): the relation folded as C
  computes it, to a node of its own with the int constant 1 or 0 - the
  operands compared as ints, as unsigned ones for the operators of
  unsigned values and pointers (`<p` ...).
- **Fix idea** (the one taken, at the place `optim()` calls `const_()`,
  so that the fold makes a node of its own rather than change the left
  operand in place, which may be one another tree uses - C1-16). Having
  `c0` fold an LTOI of a long constant first would not reach the second
  way in.
- **Hook** (2026-12-02, [docs/RULES.md](RULES.md)): `rule_c1_12()`, given
  the relation in `optim()` where both operands are int constants and
  `const_()` would fold it - "met" in the original mode, "applied" in the
  corrected mode (`op=`, `value=`).
- **Checked** (`tests/rules/check_corrected.py`): two triggers - `x =
  ((int)100L <= 13)` and its test, an unsigned relation
  (`(unsigned)70000L > (unsigned)40000L`, C says 0 where a signed one
  says 1), `(int)-70000L < (int)70000L`, `((int)65536L == (y & 0)) == 1`
  (C 1003); `(y * 0) == 0` in a condition, `(y & 0) != 0` as an argument,
  `(y * 0) < 1` before `?:`, a fold folded again (C 1101) - the original
  refused ("C error: const"), under `x86sim.py` and, linked, under
  `mutosemu.py` with and without `c2`.

### C1-13 A relation of two long constants: `cmp` of two immediates

- **Symptom.** `if ((-70000L) < 100L) x = 7;` compiles without a message
  to `cmp *-2.,*0` / `bgt L5` / `blt L10000` / `cmp #-4464.,*100.` / `bhis
  L5`: a comparison of two immediates, which the 8086 has not. The
  original `as` reports `***ERROR*** syntax error` for both lines (as
  `mutos_as` refuses them).
- **Mechanism.** Neither `c0` nor `c1` folds a relation of two long
  constants; `c1`'s long comparison compiles it half by half, high words
  first, and prints each half of each constant as an immediate operand.
- **Evidence.** Emulator: the original `c0`, `c1` and `as` on the trigger
  (`c1`'s `.s` is `mutos_c1`'s); found 2026-11-08 by `fuzz_c.py --longs`
  with the oracle (once in 150 programs).
- **Which forms.** The relation has the long constant (`LCON`) left and
  an int constant (`CON`) right: `optim()` drops the ITOL of a
  nonnegative constant on the right of a relation, and the long
  comparison takes both as operands it can address. A long constant on
  the right (a negative one, or one above 32767, is an `LCON`) or an
  ITOL of a constant on the left is loaded into registers first, and
  compiles right (`70000L == 70000L`: `mov si,#4464.` / `mov di,*1.`
  ...). The left operand may be a constant `c1` folds (`100000L - 99995L
  > 7`: `lconst()`), and `optim()`'s swap puts it there (`5 < -70000L` is
  `-70000L > 5`).
- **This project.** Reproduced (`mutos_c1`); `mutos_as` rejects the lines
  as the original `as` does, and `x86sim.py` since 2026-12-02 too;
  **corrected in the corrected mode** (`-F`; step F4, 2026-12-02): such a
  relation folded as C computes it, to a node of its own with the int
  constant 1 or 0 - the long values compared signed (unsigned for the
  operators of unsigned values, `<p` ...), the right one a long as
  `lconst()` takes a `CON`. The forms that compile right are left as
  they are.
- **Fix idea** (the one taken, in `optim()`, where a relation of two int
  constants is folded - C1-12's place; `lconst()` folds no relation:
  its value is an int). Folding in `c0` would not reach the constants
  `c1` makes.
- **Hook** (2026-12-02, [docs/RULES.md](RULES.md)): `rule_c1_13()`, given
  the relation in `optim()` before the int constants are folded: a long
  constant left and an int one right - "met" in the original mode,
  "applied" in the corrected mode (`op=`, `value=`). Until this hook
  `fuzz_c.py --mode` recognised the bug by the code's `cmp` of two
  immediates.
- **Checked** (`tests/rules/check_corrected.py`): two triggers - `-70000L
  < 100L` in a condition, `5 < -70000L`, `70000L == 4464`, `100000L -
  99995L > 7`, `-70000L >= 0` before `?:`, `(65536L != 0) == 1` (C
  30004); in a loop's condition with `&&`, `1000L - 999L <= 1` as an
  argument, `70000L > 1` before `?:`, and a long variable compared beside
  them, left alone (C 11103) - the original's code stopped by `x86sim.py`
  at its `cmp` of two immediates; under `x86sim.py` and, linked, under
  `mutosemu.py` with and without `c2`.

### C1-14 A relation compared with 0 by `<` or `>=` drops its side effects

- **Symptom.** `t = ((u = 6) != 7) < 0;` sets `t` to 0 and leaves `u`
  unchanged; `t = (n-- == 3) >= 0;` sets `t` to 1 and leaves `n`
  (`main()` returning `u * 100 + n * 10 + t` gives 151, C 641).
- **Mechanism.** `optim()` (text 3e3c; the port's `c12.c`, the RELAT case
  after the operands): a relation whose left operand is a relation and
  whose right is the constant 0 is replaced - `== 0` and `<= 0` by the
  inner relation reversed, `!= 0` and `> 0` by the inner relation, `< 0`
  by the constant 0 (`czero`), `>= 0` by 1 (`cone`) - without looking at
  the inner relation's operands. A relation's value is 0 or 1, so the
  constants are right, but an assignment, `++`/`--` or a call in the
  inner relation is lost, as in C1-02. `c0` writes the relations (`LESS`,
  `GREATEQ` in the `.1`); it folds only relations of two constants. v7's
  `c1` has the same lines.
- **Evidence.** Emulator: the trigger, the original `c0` and `c1` (the same
  `.s` as `mutos_c1`'s, `mov _t,*0.` and no store to `u`); found
  2026-11-08 by `fuzz_c.py --scope --mode corrected` (seed 4: two of 3,000
  programs, `((u = 6, a[i][i]) != 7) < 0` and `((n-- != a[k][k]) < (6 >>
  4))`), which put them down to no hooked bug.
- **This project.** Reproduced; **corrected in the corrected mode** (`-F`;
  step F4, 2026-11-30): a relation with a side effect is kept before the
  constant as a comma expression (`SEQNC`, as `c0` writes a comma) -
  `((u = 6) != 7) < 0` is `((u = 6) != 7, 0)` -, computed for its effects;
  a relation without one still folds to the constant.
- **Fix idea** (the one taken). Return the constant only when the inner
  relation has no side effect (C1-02's test), else a comma expression of
  the relation and the constant, as C1-02's correction does.
- **Hook** (2026-11-30, [docs/RULES.md](RULES.md)): `rule_c1_14()`, where
  `optim()` folds a relation compared with 0 by `<` or `>=`: for an inner
  relation with a side effect it reports the constant returned ("met") in
  the original mode, and in the corrected mode returns the comma
  expression ("applied"); `op=` the outer relation. Met in real code: never
  - not in the V7 sources of the tree (the ten tools and the compiler), not
  in its kernel sources (measured 2026-11-30, before F4's choice).
- **Checked** (`tests/rules/check_corrected.py`): two triggers - the
  symptom's two statements; the relation in a condition, as an argument,
  under `?:`, into a long and as a loop's condition, with an assignment,
  `++`, a call and `+=` in it - give the original's values without a
  switch and C's with `-F`, under `x86sim.py` and, linked, under
  `mutosemu.py` with and without `c2`. The triggers keep the folded
  constant out of any further folding: in the original that writes into
  `c1`'s one node of the constant (C1-16).

### C1-15 A signed comparison with 0 of a shift branches on an undefined flag

- **Symptom.** `return (t >> 3) <= 0;` compiles to `mov di,_t` / `mov
  cx,*3.` / `sar di,cl` / `ble L`: `ble` takes the zero flag or the sign
  flag against the overflow flag, and the 8086 leaves the overflow flag
  undefined after a shift by more than one bit (the V30 too, by NEC's
  manual: "V undefined").
- **Mechanism.** `cctab`'s row for a relation with 0 compiles the left
  operand through the row of C1-01 (list 40c2: compute, branch on the
  flags of the last instruction). For a shift that is right for `==` and
  `!=` (the zero flag) and for the sign alone, but `<`, `<=`, `>`, `>=`
  branch on the sign flag against the overflow flag, which only a shift by
  1 (`sal r,*1`) defines - `sal`/`sar`/`shr` by `cl` with a count of 2 or
  more leave it undefined.
- **Evidence.** Code reading; fuzzing - `fuzz_c.py --scope --mode
  corrected`, seed 4 (one of 3,000 programs, `((t >> 3) <= 0)`), where
  `x86sim.py` stops on the branch ("'ble' on flags the checker does not
  know"); the original `c0` and `c1` under the emulator write the same
  code. Whether the hardware's overflow flag makes the branch go wrong is
  not measured: the 8086 shifts a bit at a time, and after the last step of
  a `sar` the flag may be 0, which would be right; after `sal` it may be
  the last step's sign change, which would not.
- **This project.** Reproduced (the code is the original's); **corrected
  in the corrected mode** (`-F`; step F4, 2026-11-30): for `<`, `<=`, `>`
  and `>=` of an int shift by a constant count other than 1 with 0, the
  shift is computed as the row computes it (through `cregtab`) and tested
  with `or r,r`, the test `rcexpr()` appends where `cctab` has no row -
  the sign flag is the value's, the overflow flag 0; `==` and `!=` keep
  the original's code. A shift by a count that is not a constant gets the
  test from C1-01's correction already; one by 1 defines the flag, one by
  2 is two shifts by 1. Under `-1` the shift is V30-SHIFT's `sar r,*n.`,
  and the test follows it the same way.
- **Fix idea** (the one taken). Take the sign by `or r,r` before a signed
  branch; ending the row for a shift by a constant with `or r,r`
  everywhere (as C1-01 does for a variable count) would change `==` and
  `!=` as well, which are right.
- **Hook** (2026-11-30, [docs/RULES.md](RULES.md)): `rule_c1_15()`, in
  `cbranch()` before a relation is compiled through `cctab`: for such a
  relation it reports "met" in the original mode (`op=` the relation, `n=`
  the count), and in the corrected mode compiles the shift and the test
  itself ("applied"), `cbranch()` branching as before. Met in real code:
  never (step F4's measurement: no shift by a constant from 2 on followed
  by a signed branch in the V7 sources or the kernel's, with or without
  `c2` and `-1`).
- **Checked** (`tests/rules/check_corrected.py`): two triggers - the four
  signed relations of `t >> 3` with 0, `(t << 3) == 0` and two unsigned
  ones, which keep their code (C 35); `0 > (t >> 3)`, a relation's value,
  a count of 20, a register variable, a parameter and a loop's condition
  (C 1009) - stop `x86sim.py` without a switch ("on flags the checker does
  not know") and give C's values with `-F`, with and without `-1`, linked
  and run under `mutosemu.py` with and without `c2` too; `fuzz_c.py
  --scope --mode corrected`, seed 4, where C1-15 was found: 3,000 of
  3,000 correct.

### C1-16 A folded relation's 0 or 1 is `c1`'s one node of that constant

- **Symptom.** `x = ((n != 0) < 0) + 1;` stores 1 in `x`, which is right -
  but from that statement to the end of the file `c1`'s 0 is 1: `y = (a >
  b);` with `a` 5 and `b` 7 stores 1 (`bgt L10000` / `mov di,*1.` / `jmp
  L10001` / `L10000:mov di,*1.`), and so does `y = ((n != 0) < 0);`. In
  the same way `z = ((n != 0) >= 0) * 3;` makes `c1`'s 1 a 3: later `v = w
  << 2;` shifts `w` by 3 twice (`mov cx,*3.` / `sal di,cl`, two times).
  No message; the four statements in one `main()` return `x * 1000 + y *
  100 + z * 10 + v` as 1194 where C says 1034.
- **Mechanism.** `optim()` (text 3e3c) replaces a relation of a relation
  with 0 - `< 0` and `>= 0`, C1-14's lines - by the address of `c1`'s
  static constant nodes: `cone` (data 0036, text 4603) or `czero` (data
  0030, text 4609). The tree now holds the one node that the whole of
  `c1` uses for that constant, and the rest of the statement's
  optimization changes constant nodes in place: `const_()` (text 5416,
  called at text 4513) folds `c1 op c2` into the left constant's value
  (`const_(op, &tree->tr1->value, ...)`), and the conversions and `~` of
  a constant rewrite their node as well. `cexpr()` writes the value of a
  relation as `rcexpr(&czero)` / `rcexpr(&cone)` (`mov r,*0.`, `mov
  r,*1.`), and `optim()` makes a shift by 2 into two shifts by `&cone`;
  both use the changed node from then on, in every function after it
  too. v7's `c1` has the same static nodes and the same folding in place.
- **Evidence.** Emulator: the original `c0` and `c1` on the triggers give
  the `.s` of `mutos_c1` (found 2026-11-30 with C1-14's triggers, where a
  `put(((n++ != 0) < 0) + 1)` left `while (((n += 2) > 100) < 0)` a loop
  for ever: its condition had become the changed 1).
- **This project.** Reproduced (the port has the nodes, `c10.c`'s `czero`
  and `cone`, and folds in place as the original does); **corrected in the
  corrected mode** (`-F`; step F4, 2026-11-30): the fold gives the tree a
  node of its own with the constant - the constant itself, or the constant
  after C1-14's comma -, and `czero` and `cone` stay 0 and 1.
- **Fix idea** (the one taken). Return a new node with the constant, not
  the address of the static one.
- **Hook** (2026-11-30, [docs/RULES.md](RULES.md)): `rule_c1_16()`, given
  C1-14's result at the same fold. In the original mode "met" when, once
  the statement is compiled, the static node is no longer its constant
  (`now=` its value); in the corrected mode "applied" when the node of its
  own has been changed by then - the original's would have been -, and
  always after C1-14's comma (`comma=1`: the original folded the bare
  static node there). Its range runs to the end of `c1`'s output (`tail=1`,
  `docs/RULES.md`, "The accounting"): the original's changed node shows in
  the statements after it. Met in real code: never (C1-14's measurement:
  no such relation in the V7 sources or the kernel's).
- **Checked** (`tests/rules/check_corrected.py`): two triggers - the
  symptom's statements, the fold met again after the node changed (C 1034,
  the original 1494); C1-14's comma in front of the fold, `~` of the
  folded 0, and a relation's value in a function after `main()` (C 2109,
  the original 1707) - give the original's values without a switch and
  C's with `-F`, under `x86sim.py` and, linked, under `mutosemu.py` with
  and without `c2`.

### C1-17 Shift assignments through a pointer read a register they never set

- **Symptom.** `*gp <<= gi + gj;` (`int *gp`) compiles to `mov di,_gp` /
  `mov di,_gi` / `add di,_gj` / `mov cx,si` / `sal (di),cl`: the pointer
  is overwritten by the count, and the count comes from SI, which nothing
  set. No message; `*gp <<= gi + gj`, `gp[gi] <<= gj + 1` and `x =
  (gp[2] >>= gi + 0)` return 1032 where C says 4122. `v = (*lp >>= 1);`
  (`long *lp`) reads the long back through `(dx)` (`mov di,(dx)` / `mov
  si,+2(dx)`), which the original `as` refuses ("Invalid index
  register") - and `mutos_as` takes, as `(bx)` (it does not make the
  original's check, one of the leniencies `STATUS.md` lists); with R
  being DX the register is -1 (C1-09's refusal).
- **Mechanism.** Five rows of the shift assignments through a pointer
  use a register their own first lines did not compute into. The `%n*,e`
  rows of `=<<` and `=>>` in `regtab` (3b1c, 3bae) and in `efftab` and
  `cctab` (3e32, one list for both operators): `F*` (the address into
  R*), `S` (the count into R), `mov cx,R1` - the count is read from R1,
  and S has overwritten R, the base where that is SI or DI. The row before
  (3b16, `%n*,e*`) has `S*1` and `#2(R*1)`: `S1` is meant. The `%nl*,1`
  rows of `=<<` and `=>>` (3b40, 3bcc; a long by 1 through a pointer, as a
  value): `F*`, the shift on `#1(R*)`, then the long read back through
  `#1(R*1)` - R1 is not set either. The rows after them (3be4 on,
  `%nl*,c`) compute the address with `F*1` and use R*1 throughout - meant
  here too: with the address in R* the first load would overwrite it.
- **Evidence.** Emulator: the original `c0` and `c1` on the triggers give
  the `.s` of `mutos_c1`; the original `as` on the long form. Found
  2026-12-01 analysing C1-09's refusals (5 of the 118 were this row).
- **This project.** Reproduced; **corrected in the corrected mode**
  (`-F`; step F4, 2026-12-01): the rows with `S1` for `S`, and with `F*1`
  for `F*` and R*1 in the shift - the forms of their neighbours.
- **Fix idea** (the one taken). `S1` in the `%n*,e` rows, `F*1` in the
  `%nl*,1` rows.
- **Hook** (2026-12-01, [docs/RULES.md](RULES.md)): `rule_c1_17()`, given
  the tree and the template of a row once matched: every match of one of
  the five rows, recognised by their text - "met" in the original mode,
  "applied" in the corrected mode (`op=`, `row=`).
- **Checked** (`tests/rules/check_corrected.py`): two triggers - the
  symptom's word forms (C 4122, the original 1032); the long ones, `v =
  (*lp >>= 1)` and `w = (lp[1] <<= 1)` (C 1100; the original's code
  stops `x86sim.py` at `(dx)`) - under `x86sim.py` and, linked, under
  `mutosemu.py` with and without `c2`.

### C1-18 A long `*=`, `/=`, `%=` of an external array's element: no code table

- **Symptom.** `long a[4]; int i; ... a[i] *= i;` (also `/=`, `%=`, any
  computed index, in any function): "No code table for op: &" (exit
  status 1), and the code for the statement calls `almul` with its first
  argument missing. So do an element at a constant index and a long
  member through a pointer that is no register variable - `long *lp;
  lp[1] *= 3;`, `struct s { int x; long l; } *sp; sp->l *= 5;` (found
  2026-12-13 with the correction's triggers; the emulated original the
  same, `cctrace.py`). `*lp *= 3`, `a[1] *= 3` and `lp[i] *= 3` compile.
- **Mechanism.** A long `*=`, `/=`, `%=` is a call of `almul`, `aldiv`,
  `alrem` with the left operand's address: `hardlongs()` (text 5a68)
  wraps the operand in `&` and optimizes it again, which turns `&*p` into
  `p`. But `unoptim()` has made the element of an external array with a
  computed index, `*(i * 4 + &a)`, into op 89 (`STARC`, the addition node
  itself typed as the element: `#(R)` with the name as displacement) - and
  so an addition of a constant to a pointer that is no register variable,
  `*(lp + 4)`, `*(sp + 2)` -, and `&` of op 89 is neither folded nor in any
  code table.
- **Evidence.** Emulator (the original `c1` gives the message and the
  `.s` of `mutos_c1`). Found 2026-12-01 in `c1fuzz.py`'s programs (with
  `regname[-1]` before it in the same program, C1-09).
- **This project.** Reproduced. **Corrected** in the corrected mode since
  step F6 (2026-12-13, decision 19; the rule C1-18, `docs/RULES.md`) - valid
  C that `c1` refuses, step F4's group B, found after it was chosen: `&` of
  op 89 is the addition it was made of, typed as the address, which the
  code tables compute and push (`add di,#_a`, `push di`) before the call.
- **Fix idea.** `&` of op 89 is the addition with a pointer type: fold it
  where `&*p` is folded, or compute the address with `lea`.
- **Hook** (2026-12-13, [docs/RULES.md](RULES.md)): `rule_c1_18()` in
  `unoptim()`'s `AMPER` case. `tests/rules/check_corrected.py` runs two
  programs, refused in the original mode, C's values with `-F` (with
  `--realbin` linked and run under the emulator, with and without `c2`).

### C1-19 A call's floating value pushed: its register is the arguments' byte count

- **Symptom.** `d = add(c ? dh(i) : ++i, 1.0);` (`double dh(int)`, two
  register variables in the function) compiles the second arm as `inc
  _i` / `mov si,_i`: SI, the second register variable, is overwritten. No
  message; with `r2` 200 the program returns 4103 where C says 4300. With
  a double argument instead of the int (`c ? half(d) : ++i`) the second
  arm gets register 8, which the original prints as `C=<A@?>EDCBJ`, the
  bytes behind `regname[]` (C1-09's seen-once `regname[8]`).
- **Mechanism.** `rcexpr()` counts the bytes of a call's arguments in
  `r` (`comarg()`'s returns, for `popstk()`); a floating value wanted
  through `regtab` returns 0, but through `sptab` it goes to `fixup` -
  `sub sp,*8` / `mov ax,sp` / `call fstdp` - and returns `r`, still the
  byte count, as the register the value was in. Nearly every caller
  ignores what `sptab` returns; `?:` does not: its second arm is compiled
  with the register the first returned. 2 bytes is SI, 8 is past
  `regname[]`.
- **Evidence.** Emulator: the original `c0` and `c1` on the triggers give
  the `.s` of `mutos_c1` and, for register 8, the bytes of `regname[8]`.
  Found 2026-12-01 analysing C1-09's refusals.
- **This project.** Reproduced; register 8 refused (`rname()`, as
  C1-09's); **corrected in the corrected mode** (`-F`; step F4,
  2026-12-01): 0, as through `regtab`.
- **Fix idea** (the one taken). Return 0 for a floating value pushed.
- **Hook** (2026-12-01, [docs/RULES.md](RULES.md)): `rule_c1_19()`, given
  the byte count before `fixup`: a call with arguments - "met" in the
  original mode, "applied" in the corrected mode (`bytes=`). Most entries
  change nothing: the value matters only where a `?:` takes it, which the
  hook does not see.
- **Checked** (`tests/rules/check_corrected.py`): two triggers - the
  symptom's SI (C 4300, the original 4103) and register 8 (C 93, refused
  without a switch) - under `x86sim.py` and, linked, under `mutosemu.py`
  with and without `c2`.

### C1-20 A relation compared with 0 from the left is folded by the operator before the swap

- **Symptom.** `a = (0 <= (i > t));` stores `!(i > t)` - 0 with `i` 5
  and `t` 1, where C says 1; `b = (0 > (i > t))` stores `i > t` (C: 0),
  `c = (0 < (i > t))` 0 (C: `i > t`), `d = (0 >= (i > t))` 1 (C: `!(i >
  t)`). No message. `x / (0 <= (i > t))` divides by 0.
- **Mechanism.** `optim()` (text 3e3c) puts the operand of the higher
  degree left - the constant 0 goes right - and mirrors the operator in
  the tree (`maprel[]`: `0 <= r` is `r >= 0`), but keeps the operator it
  read before in its local `op`. The fold of a relation compared with 0
  (C1-14's lines) switches on `op`: `0 <= r` folds as `r <= 0`, the
  relation reversed; `0 > r` as `r > 0`, the relation; `0 < r` as `r <
  0`, to 0 (C1-14's fold), `0 >= r` as `r >= 0`, to 1. With the constant
  right, and for `==` and `!=`, the fold is right.
- **Evidence.** Emulator (the original `c1` gives the `.s` of
  `mutos_c1`). Found 2026-12-01 by `fuzz_c.py --longs --regs`, whose
  relations of a constant 0 and a relation (`(y & 0) <= ...`) the
  generator writes now.
- **This project.** Reproduced; **corrected in the corrected mode**
  (`-F`; step F4, 2026-12-01): the fold by the operator in the tree.
  C1-14's correction then keeps the side effects of `0 > r` and `0 <= r`
  as of `r < 0` and `r >= 0`.
- **Fix idea** (the one taken). Switch on `tree->op`, read before the
  inner relation is taken.
- **Hook** (2026-12-01, [docs/RULES.md](RULES.md)): `rule_c1_20()`, given
  both operators: where they differ - "met" in the original mode,
  "applied" in the corrected mode (`op=`, `folded=`).
- **Checked** (`tests/rules/check_corrected.py`): one trigger - the four
  relations and `0 <= ((u = 7) > t)` (C 10115, the original 1024) - under
  `x86sim.py` and, linked, under `mutosemu.py` with and without `c2`.

### C1-21 A bit-field's `+=`, `-=`, `++` and `--` carry into the bits above it

- **Symptom.** `struct { unsigned a:3; unsigned b:5; unsigned c:4; } s;`
  with `s.b` 31: `s.b += 1;` leaves `b` 0 and adds 1 to `c` - "add
  _s,*8." on the whole word. The same for `++`, and for `-=`, `--` from 0
  (a borrow from the bits above). No message. A field that ends at bit 15
  has nothing above it in its word: there the carry leaves the word and
  the code is right.
- **Mechanism.** `lvfield()` (text 4dd6) compiles `+=`, `-=`, `++`, `--`
  on a field into the operator on the field's word, with the value
  shifted into place (`FSELR`: `(x & m) << shift`, `m` the field's width
  in ones). That is right for the field's bits as long as the field does
  not wrap; when it does - an unsigned field wraps, and `c0` types every
  field unsigned - the carry (the borrow) of the word's addition goes on
  into the bit above the field. v7's `lvfield()` is the same; on the
  PDP-11 as here.
- **Evidence.** Emulator: the original `c0` and `c1` give the `.s` of
  `mutos_c1` (`s.b = 31; s.b += 1` with `s.a` 1: 101 where C says 100).
  Found 2026-12-01 with C1-11's triggers.
- **This project.** Reproduced; **corrected in the corrected mode**
  (`-F`; step F4, 2026-12-01) for a field below bit 15: the word changes
  only in the field's bits. Where the word's address has a side effect
  (`p++->f += 2`) it is computed once into SI or DI, a pin
  ([docs/RULES.md](RULES.md), "Pins"); in a function whose two register
  variables are both named in the statement there is no register for a
  pin, and the original's code stays.
- **Fix idea** (the one taken). Change only the field's bits: `w ^= ((w +
  D) ^ w) & mask` (`w - D` for `-=` and `--`), `D` the value shifted into
  place - no bit below the field changes, `D` having none there -, the
  value of `x++` and `x--` the field of the result less (more) `D`. Five
  instructions where the original has one ("add _s,*8."); `s.f++` as a
  statement computes its value too (two more), `lvfield()` not knowing
  that nothing uses it.
- **Hook** (2026-12-01, [docs/RULES.md](RULES.md)): `rule_c1_21()`, given
  `lvfield()`'s operator on the word and the field's width and shift:
  `+=`, `-=`, `++`, `--` on a field below bit 15 - "met" in the original
  mode (`op=`, `pin=1` where the address has a side effect), "applied" in
  the corrected mode; "met" with `pin=none` where no register is left for
  a pin.
- **Checked** (`tests/rules/check_corrected.py`): two triggers - `s.b +=
  1` from 31, `s.d++` at the top of the word, `y = (t[i].a -= 1)` from 0,
  `t[2].c++` from 15 and `--t[i].b` as values (C 7851, the original
  2851); through `p++->` as a statement, an argument `f(p++->b--)` and
  `++p->a` from 7 - the address pinned (C 7000, the original 0) - under
  `x86sim.py` and, linked, under `mutosemu.py` with and without `c2`.

### C1-22 A field assignment's value: the row pops the value into the address's register

- **Symptom.** `x = ident(t[i].a = y + 1);` in a function with register
  variables compiles the assignment to `push dx` (the value, shifted into
  place) / `mov dx,_i` / `sal dx,*1` / `mov bx,dx` / `and _t(bx),*/fff8`
  / `pop bx` / `or _t(bx),bx`: the value replaces the address in BX, and
  is or-ed into the word at the value's own address. No message; the
  field stays cleared, a word elsewhere changes. The trigger returns
  10309 where C says 16369.
- **Mechanism.** A value assigned to a field whose word is reached
  through a computed address (an element `t[i].f`, `p->f` with `p` in
  memory), the assignment's value used (`regtab`), matches row 35f4 of
  the field assignment (`FSELA`, list 35e8): `SS` (the value pushed),
  `F*` (the word's address into R*), `andB1 #1(R*),Z`, `pop bx`, `orB1
  #1(R*),bx`, `mov R,bx`. R* is BX unless R is SI or DI (`cexpr()` moves
  a base register there): then the pop overwrites the address. R is
  below SI in a function with register variables, and in any expression
  that needs registers before the assignment's value. The efftab row
  (3e40's `%n*,n`) pops into AX and is right.
- **Evidence.** Emulator: the original `c0` and `c1` on the trigger give
  the `.s` of `mutos_c1`, and the linked program its value. Found
  2026-12-01 with C1-11's triggers (`y = (t[i].a %= x + 1)` in a function
  with two register variables).
- **This project.** Reproduced; **corrected in the corrected mode**
  (`-F`; step F4, 2026-12-01): the row pops into AX, as the efftab row
  does - `pop ax` / `or #1(R*),ax` / `mov R,ax`.
- **Fix idea** (the one taken). Pop into AX: below R, or R itself when R*
  is BX.
- **Hook** (2026-12-01, [docs/RULES.md](RULES.md)): `rule_c1_22()`, given
  the tree and the template of a row once matched: every match of the
  row, recognised by its text - "met" in the original mode, "applied" in
  the corrected mode (`row=n*,n`; also where R* is SI or DI and the
  original's code was right).
- **Checked** (`tests/rules/check_corrected.py`): one trigger - the
  symptom's statement and `x = x * 10 + (p->b = y + r1)`, both in a
  function with two register variables (C 16369, the original 10309) -
  under `x86sim.py` and, linked, under `mutosemu.py` with and without
  `c2`.

### C1-23 A bit-field's `&=` clears the word's other fields

- **Symptom.** `s.a &= 6;` (`s.a` a field of 3 bits at bit 0) compiles
  to `and _s,*6.`: `a` is right, every other field of the word is 0. No
  message.
- **Mechanism.** `lvfield()` (text 4dd6) compiles an assignment operator
  on a field into the operator on the field's word, the value shifted
  into place (`FSELR`: `(x & m) << shift`) - the bits outside the field
  0. That is right for `|=` and `^=`, and it was right for v7's `&=`,
  which `c0` wrote as `=&~` (`ASANDN`, the PDP-11's `bic`) of the
  complement: `bic` clears the field's bits where `x` has a 0 and leaves
  the others. MUTOS's `c0` and `c1` have `=&` (`ASAND`) for it
  (`lvfield()`'s delta from v7) and keep the value as it is.
- **Evidence.** Emulator: the original `c0` and `c1` give the `.s` of
  `mutos_c1` (`s.a = 7; s.b = 9; s.a &= 6;` leaves `s.b` 0). Found
  2026-12-01 by a fuzzer of fields written for C1-11 (not kept).
- **This project.** Reproduced; **corrected in the corrected mode**
  (`-F`; step F4, 2026-12-01): the value with the bits outside the field
  set.
- **Fix idea** (the one taken). Set the bits outside the field in the
  value: `w &= ((x & m) << shift) | ~mask`, folded with a constant `x`
  (`s.a &= 6` is `and _s,*-2.`).
- **Hook** (2026-12-01, [docs/RULES.md](RULES.md)): `rule_c1_23()`, given
  `lvfield()`'s operator on the word and the field's width and shift:
  every `&=` on a field - "met" in the original mode, "applied" in the
  corrected mode (`mask=`).
- **Checked** (`tests/rules/check_corrected.py`): one trigger - `s.a &=
  6` beside three other fields, `y = (t[i].b &= x + 3)` and `(p++->c &=
  7)` as values (C 15169, the original 9100) - under `x86sim.py` and,
  linked, under `mutosemu.py` with and without `c2`. Its last value goes
  through `regtab`'s row of C1-24 (`=&` of a constant through a pointer):
  the correction needs C1-24's.

### C1-24 `y = (*p += 1)`: the row never computes the address

- **Symptom.** `y = (*p += 1);` (`int *p` in memory) compiles to `add
  (di),*1.` / `mov di,(di)`: `p` is never loaded, the addition goes
  through whatever DI holds. The same for `+=`, `&=`, `|=`, `^=` by a
  constant and `-=` by a constant or a name (`y = (a[i] -= x)`), on any
  lvalue reached through a computed address - `*p`, `p->m`, `a[i]`,
  `t[i].f` - whose value is used: an assignment's right side, an operand,
  an argument. No message. As a statement and as a condition the
  operators are right.
- **Mechanism.** The value of an assignment operator is compiled through
  `regtab`. There, `=+` (whose list, 3878, `=&`, `=|` and `=^` share) has
  for an indirect left operand and a constant the rows 38cc (`%nw*,c`)
  and 38d2 (`%nb*,c`), and `=-` (list 394c, no row for a constant) for an
  addressable right operand the rows 39a0, 39a6, 39ac, 39b2 (`%nw*,aw` and
  the byte forms). All six are one template: `IBE #1(R*),A2` / `movBE
  R,#1(R*)` - without the `F*` with which every other row of an indirect
  operand begins, the one that computes the address into R*. The next
  rows of `=+` (38d8 on) have it: `F*` / `movBE ax,A2` / `IBE
  #1(R*),ax` / `movBE R,#1(R*)`.
- **Evidence.** Emulator: the original `c0` and `c1` on the triggers
  give the `.s` of `mutos_c1` and the linked programs their values. Found
  2026-12-01 by the fuzzer of fields (`y = y * 3 + (t[i].a &= 6)`: `and
  _t(si),*6.` with SI never set); a scan of `c1`'s tables for a row of an
  indirect operand without `F*` finds these six and no other.
- **This project.** Reproduced; **corrected in the corrected mode**
  (`-F`; step F4, 2026-12-01): for `+=`, `&=`, `|=`, `^=` the template
  with `F*` before it; for `=-` the neighbouring row's form, the operand
  through AX - `F*` / `mov ax,A2` / `IBE #1(R*),ax` / `mov R,#1(R*)`.
- **Fix idea** (the one taken). `F*` in front of the template, and for
  `=-` the neighbour's form through AX (a name in memory has no
  memory-to-memory form).
- **Hook** (2026-12-01, [docs/RULES.md](RULES.md)): `rule_c1_24()`, given
  the tree and the template of a row once matched: every match of the
  template, recognised by its text - "met" in the original mode,
  "applied" in the corrected mode (`op=`, `row=n*,c` or `n*,a`).
- **Checked** (`tests/rules/check_corrected.py`): two triggers - `y = (*p
  += 1)`, `(sp->m |= 1)`, `(a[i] ^= 3)` and `f(*q &= 6)` (C 13566, the
  original 6250); `y = (*p -= 1)`, `(a[i] -= x)` and `f(p[1] -= 2)` (C
  10853, the original -132) - under `x86sim.py` and, linked, under
  `mutosemu.py` with and without `c2`. The byte forms (`y = (*cp += 1)`:
  `addb`) are not run - `x86sim.py` has no `addb`; their code is the
  words' with `b`.

## `libc.a`

These routines are linked into `c1` (and `as`), where their results end
up in the output, and into every MUTOS program. The text offsets are
`c1`'s where `c1` holds the routine, otherwise the member's own (`nm` of
the member names its labels). Since step F3 of the plan (2026-11-09)
`tests/libc_runtime/rtcheck.py` calls every routine compiled code calls -
the long helpers, `chkstk`, the conversions, the floating-point stack and
its operations - under the emulator, on edge values and on many random
ones, against Python's arithmetic; each bug here that it meets has a
model in it that predicts the original's wrong result exactly, its
`show` subcommand gives the triggers below, and its report how often
each bug meets "ordinary" values (moderate magnitudes; divisors and
integers of every length). L-08 to L-14 were found with it.

### L-01 `itod` writes the low mantissa byte twice more

- **Symptom.** `double d = 1001;` is written `.double
  1.00100001525902189e+03`; every int whose normalized magnitude has a
  nonzero low byte converts to a slightly wrong double (and, in `c1`,
  becomes an 8-byte constant where a 4-byte one would do). At run time
  too: `itof`, which compiled code calls for every int it converts to a
  floating value (`d = i`, `d * i`), is the same routine (`convert.o`
  text 0000 has both names) - `itof(1001)` is 1001.0000152590219. About a
  third of `rtcheck.py`'s ordinary ints convert wrongly (every one with
  more than eight significant bits that is not a multiple of a power of
  two of the same size: 257, 777, 1001, -3682 ...), by up to about
  2\*\*-24 of their value. A float is right: `fstsp` keeps the high four
  bytes.
- **Mechanism.** `itod` (text 7972) normalizes the magnitude in BX and
  stores the top word and byte 5 correctly; its store loop then writes
  AX - which still holds BL in its high byte - into the two words below:
  bytes 0 to 3 are 0, BL, 0, BL instead of 0.
- **Evidence.** Emulator: the trigger through the real `c0`/`c1`; the
  runtime's `itof` with `tests/libc_runtime/rtcheck.py` (`show itof
  1001`; every int of its cases is what the model predicts).
- **This project.** `mutos_c1` re-enacts it (`c1port/c1lib.c`'s
  `c1_itod()`); programs get the original `itof` in the original mode.
  Corrected in the copy of `libc.a` that the corrected mode links (step
  F3b; `docs/RULES.md`, "The corrected copy of `libc.a`"): `sub ax,ax`
  before the store loop (`src/libc_fixed/fixed/convert.s`) - each of the
  65,536 ints converts exactly. In the corrected mode `mutos_c1` folds as
  the copy converts (its rule L-01, `src/mutos_cc/c1rules/l_01.c`;
  `docs/RULES.md`, "The tools follow the copy"): `double d = 1001;` is
  `.double 1.00100000000000000e+03`, `d = 1001;` a `.float` constant.
  (In the original mode the folded constant is not itof's either: `c1`
  writes it as an 18-digit text, and the assembler reads 777's back one
  unit lower in the last place than `itof(777)` - measured by
  `tests/libc_runtime/foldcheck.py`, which compares that kind in the
  corrected mode only.)
- **Fix idea.** Clear AX before the store loop.

### L-02 `ltof(0)` leaves the slot's old bytes

- **Mechanism.** `ltof` (text 7a6b) clears only the top word (bytes 6 and
  7) of its floating-point stack slot for 0, leaving the other six bytes
  as the slot's last value left them. The value reads as zero (exponent
  byte 0), but the bytes differ - and `c1`'s float-or-double test of a
  constant looks at them.
- **Evidence.** Code reading; emulator (`rtcheck.py`: `ltof(0)` leaves
  bytes 0 to 5 of the slot). No value changes at run time: every routine
  measured there takes an exponent byte of 0 for zero, whatever the other
  bytes.
- **This project.** `mutos_c1` refuses an LTOF of a constant 0 ("ltof of
  0"; 22 of 6,000 fuzz programs). Not corrected in the copy of `libc.a`
  (decided by the project owner, 2026-11-09): no value changes. Its
  `lconvert.o` is replaced for L-11 and keeps this.
- **Fix idea.** Clear all eight bytes.

### L-03 `dtoi` compares with memory instead of a constant

- **Symptom.** `(int)-32768.0` raises SIGFPE unless the word at address
  8000 of the program's data segment happens to be 0x8000 (and
  `(int)-32768.5` always does); a value from 32768 to 65535 in magnitude
  whose top sixteen bits (sign included) equal that word converts to
  those bits - 32769 to 1, -32770 to -32766 - instead of raising SIGFPE.
  `ftoi`, which compiled code calls for `i = d`, is the same routine.
- **Mechanism.** From 2\*\*15 in magnitude, `dtoi` (text 79c9) compares
  the value's top sixteen bits with the word at address 8000 where an
  immediate 8000 was meant; the result depends on that word. (From
  2\*\*16 it raises SIGFPE, as intended.)
- **Evidence.** Code reading; emulator (`rtcheck.py`, with the word at
  8000 set to 0, to 0x8000 and to the value's top bits; `show ftoi
  -32768`).
- **This project.** `mutos_c1` refuses the conversion of such a
  constant. Corrected in the copy of `libc.a` that the corrected mode
  links (step F3b; `docs/RULES.md`, "The corrected copy of `libc.a`"):
  the immediate 0x8000, and the test of the first fraction bit that
  followed it left out, so that -32768 to -32768.99... truncate to
  -32768 and every other value from 2\*\*15 raises SIGFPE
  (`src/libc_fixed/fixed/convert.s`). The original mode links the
  original. In the corrected mode `mutos_c1` folds as the copy
  converts (its rule L-03, `src/mutos_cc/c1rules/l_03.c`): `int i =
  -32768.0;` is -32768; it refuses every other value from 2\*\*15, as
  the copy raises SIGFPE.
- **Fix idea.** The immediate operand (`cmp bx,#0x8000`, the same
  length) - and without the fraction bit's test, which made
  `(int)-32768.5` raise SIGFPE even then.

### L-04 `aldiv`, `ldiv`, `alrem` and `lrem` are not C's division

- **Symptom.** `0x7fffffffL / 0177777` (`/ -1`) folds to -65535 in `c1`;
  a MUTOS program's `l / m`, `l /= m`, `l % m` and `l %= m` get the same
  results at run time - `ldiv` and `lrem` (`l / m`, `l % m`) are the
  code of `aldiv` and `alrem` (`l /= m`, `l %= m`) with the dividend
  passed by value. The quotient is wrong for three kinds of divisor:
  from 98304 to 131071 (0x18000..0x1ffff) the dividend is divided by the
  divisor's low word alone (`99999L / 100000` is 2, `1000000L / 100000`
  is 29); for a negative divisor of one word (-1 to -32768) it is right
  while it is below 65536 in magnitude and ±65535 from there
  (`100000L / -1` is -65535, `327680L / -3` too); for -2\*\*31 it is
  ±65535 whatever the dividend. The remainder is wrong for the divisor
  -2\*\*31 (`0L % 0x80000000L` is -2\*\*31) and for `-2**31 % 32768`
  (-32768, not 0). Every other divisor gives C's result. In
  `rtcheck.py`'s ordinary cases (random dividends, divisors of random
  length and sign) 7 % of the quotients are wrong.
- **Mechanism.** `aldiv` (text 7cb4): its short path (two `div`s by one
  word) is taken when the divisor's high word equals the low word's sign
  extension - with the sign word -1 negated to 1 first, so a divisor
  from 0x18000 to 0x1ffff is divided by its low word alone, and a
  negative one-word divisor goes the long way. The long way
  (`hardldiv`) shifts and subtracts sixteen times, starting from the
  dividend's high word, and clears the quotient's high word: right while
  the quotient is below 65536, which a divisor of 32768 or more in
  magnitude guarantees - but not -2\*\*31, whose high word 0x8000 the
  long way's signed compare (`jg`/`jl`) takes for negative. `alrem`
  (text 7d9a) is exact on its short path (a divisor -32768..32767) and
  has the same sixteen-step long path: right but for -2\*\*31 and for
  `-2**31 % 32768`, the one remainder whose quotient (65536) does not fit.
  `ldiv` and `lrem` (text 7e4a/7ef0) are the same instructions on the
  arguments.
- **Evidence.** Emulator: `c1fuzz.py --gen lconst` (long constants at the
  edges of both paths) - a port with C's division differed on 232 of 300
  programs; `tests/libc_runtime/rtcheck.py` (2026-11-09: all four
  routines, every case what the model predicts; `show ldiv 99999
  100000`).
- **This project.** `mutos_c1` re-enacts `aldiv` and `alrem` on 16-bit
  words (`c1_aldiv()`, `c1_alrem()`) for its folding of long constants;
  `rtcheck.py`'s `model_div()` and `model_rem()` are the same. Programs
  get the original routines. `x86sim.py` computes C's quotient, so a
  compiled program's `l / m` at run time is not modelled there. The
  MUTOS kernel links its own `conf/arith.a`, whose long helpers give
  every result of `rtcheck.py --archive arith.a long` as `libc.a`'s do
  (measured by the project owner, 2026-11-09): the kernel has L-04 and
  L-08 too. Corrected in the copy of `libc.a` that the corrected mode
  links (step F3b; `docs/RULES.md`, "The corrected copy of `libc.a`";
  `src/libc_fixed/fixed/aldiv.s`, `ldiv.s`, `alrem.s`, `lrem.s`), and
  from the same sources in a copy of `arith.a` (`fix_archive.py`,
  decided 2026-11-09; `src/libc_fixed/arith.a` from the owner's
  `tests/mutos1700_arith/`, whose long helpers are `libc.a`'s byte for
  byte): the divisions' short path only for a divisor of
  0 to 32767; every other divisor below 2\*\*16 in magnitude - the
  remainders' too, from 32768 - takes two `div`s once both operands are
  positive; from 2\*\*16 the sixteen steps, whose quotient is then below
  2\*\*16, compared unsigned. `rtcheck.py`'s long group (seeds 1 to 3, up
  to 20,000 cases per entry point and set): every result of the copy C's.
  In the corrected mode `mutos_c1` folds a long constant `/` and `%` as
  the copy computes (its rule L-04, `src/mutos_cc/c1rules/l_04.c`,
  hooked in `lconst()`): C's quotient and remainder, `-2**31 / -1`
  -2\*\*31 as in the copy (`tests/libc_runtime/foldcheck.py`: the folded
  values those the program computes at run time, in both modes).
- **Fix idea.** Compare the high word with the sign extension itself
  (not negated), and do 32 steps on the long way with unsigned compares.
  (The copy keeps the sixteen steps for divisors from 2\*\*16 and takes
  every smaller one to the two `div`s instead.)

### L-05 `dmath.o`'s multiplication uses a wrong partial product

- **Symptom.** `dmul` misses the correctly rounded product for most wide
  mantissas (2,217 of 3,000 random pairs, by up to 403 units in the last
  place); `atof`'s results inherit it - `.float
  1.26765060022822940e+30` (2\*\*100) assembles one unit below its value.
  At run time every product goes through `dmul` (`fmul`, `fmuld`,
  `fmuls`): about three quarters of `rtcheck.py`'s ordinary products are wrong. A
  product is right when the operand `dmul` takes as `[si]` - the top of
  the floating-point stack for `fmul` and `fmuls`, the memory operand for
  `fmuld` - has a low word of 0, as a float has: `f * g` on floats is
  right, `d * f` (`flds f` / `fmuld d`) is not.
- **Mechanism.** `pmuld` (in `dmath.o`, text 0x2e4..0x425 of that object)
  forms sixteen 16-bit partial products; the a0\*b2 one loads its
  multiplier with `mov dx,2[di]` (b1) where `4[di]` (b2) was meant. The
  product is a\*b + (a0\*b1 - a0\*b2)\*2\*\*32, rounded to nearest-even.
- **Evidence.** Golden `tests/mutos_as/float_coverage/fltmul.o.golden`;
  emulator (`tests/mutos_as/float_coverage/libcatof.py`;
  `tests/libc_runtime/rtcheck.py`: every product of `dmul`, `fmul`,
  `fmuld` and `fmuls` is what the model predicts).
- **This project.** `mutos_as`'s `fltconst.c` (also in `mutos_c1`)
  re-enacts that product (`RM_LIBC_MUL`); programs get the original
  `dmul` in the original mode. Corrected in the copy of `libc.a` that the
  corrected mode links (step F3b; `docs/RULES.md`, "The corrected copy
  of `libc.a`"): `mov dx,4.(di)` (`src/libc_fixed/fixed/dmath.s`) -
  `rtcheck.py`'s products of `dmul`, `fmul`, `fmuld` and `fmuls` all
  correctly rounded. In the corrected mode `mutos_c1` and `mutos_as`
  convert a constant's text as the copy's `atof()` does (their rules
  L-05, `src/mutos_cc/c1rules/l_05.c`, `src/mutos_as/asrules/l_05.c`;
  `fltconst.c`'s `FLT_LIBC_FIXED`, the exact product rounded to nearest,
  ties even): `.float 1.26765060022822940e+30` is `00 00 00 e5`, 2\*\*100.
  749 of the 8,357 texts of `libcatof.py check` change; the copy's own
  `atof()` under the emulator gives the bytes of every one compared
  (`libcatof.py copy`).
- **Fix idea.** `mov dx,4[di]`.

### L-06 `ldexp` wraps the exponent

- **Symptom.** `.double 1.0e+39` assembles to exponent byte 2 (a tiny
  value), `1.0e-39` to 255; no diagnostic.
- **Mechanism.** `ldexp.o` adds the exponent to `fac`'s exponent byte in
  16 bits, checks only for signed 16-bit overflow (`jo`) and stores the
  low byte.
- **Evidence.** Golden `tests/mutos_as/float_coverage/fltovf.o.golden`
  (real hardware); `ldexp.o` reconstructed in
  `tests/mutos_as/libc_recon/ldexp.s`.
- **This project.** `mutos_as` reproduces the wrapped bytes. Not
  corrected in the copy of `libc.a` (not part of the runtime compiled code
  calls), so the corrected mode keeps it - and meets it where the
  original's inexact product (L-05) stayed in range: `.double
  1.70141183460469232e+38`, the text of 2\*\*127, was one unit below the
  largest double, and is 0 (exponent byte 256 wrapped) once the product is
  exact; the largest double's own text, `1.70141183460469229e+38`, is
  right in both modes.
- **Fix idea.** Range-check the sum against 1..255 and report.

### L-07 `atof` cannot convert small constants

- **Symptom.** `.float 1.00000000000000000e-38` - representable - aborts
  the real assembler ("floating point over/under flow- assembly
  aborted", exit status 4); in `c1` the same constant gives "floating
  point over or under flow" (and a second one kills it, C1-10).
- **Mechanism.** `atof` scales by `flexp` = 5\*\*k, which overflows from
  k = 55 on: `dmul`'s exponent overflow calls `__ovfl`, which raises
  SIGFPE.
- **Evidence.** Golden run `tests/mutos_as/float_open/fltsig.s` on real
  hardware.
- **This project.** `mutos_as` refuses such a constant with the reason;
  `mutos_c1` gives the original's message.
- **Fix idea.** Scale in two steps (or by powers of ten from a table).

### L-08 `alrem` leaves no result in DX:AX on its long way

- **Symptom.** `i = (l %= m);` - and every other use of the value of `l
  %= m` - gets a wrong value when `m` is outside -32768..32767; `l`
  itself is right. `alrem(&l, 70000)` with `l` 1000000 stores 20000 and
  leaves 65536 in DX:AX. In `rtcheck.py`'s ordinary cases 35 % of the
  values are wrong.
- **Mechanism.** `c1`'s template for `=*`, `=/` and `=%` on a long (ops
  86 to 88, `call Id`, `tests/realbin/c1_tables.txt`) takes the value
  from DX:AX after the call, where `almul` and `aldiv` leave it - and
  `alrem`'s short path. Its long way (`hardlrem`, `alrem.o` text 004a)
  stores the remainder from AX:DI and returns with DX the divisor's high
  word (made positive) and AX the remainder's high word. `lrem` moves its
  result to DX:AX.
- **Evidence.** Emulator (`rtcheck.py`, `show alrem 1000000 70000`);
  `cc -S` of `i = (l %= m);` gives `call alrem` / `add sp,*6.` / `mov
  _i,ax`. The kernel's `arith.a` has it too (see L-04).
- **This project.** The original mode links it unchanged. Corrected in
  the copy of `libc.a` that the corrected mode links (step F3b;
  `docs/RULES.md`, "The corrected copy of `libc.a`"): `mov dx,ax` / `mov
  ax,di` after the stores (`src/libc_fixed/fixed/alrem.s`).
- **Fix idea.** `mov dx,ax` / `mov ax,di` before the return, as `lrem`
  does.

### L-09 `fsubrs` takes the eight bytes after its operand

- **Symptom.** `fsubrs` (its float operand minus the top of the
  floating-point stack) computes the eight bytes behind the float, read
  as a double, minus the top. Compiled code does not call it: `c1`
  writes `f - d` as `flds f` / `fsubd d` and uses none of the reverse
  forms (`fsubrs`, `fsubrd`, `fdivrs`, `fdivrd`; the other three are
  right).
- **Mechanism.** `singles.o` text 0016: `ftod` copies the float into a
  double on the stack, returns its address in DI and leaves SI behind
  the float; `fsubrs` follows with `mov di,si` where `fdivrs` has `mov
  si,di`, and the next `mov di,fpsp` overwrites DI - `dsub` gets SI = the
  float's address + 4.
- **Evidence.** Emulator (`rtcheck.py`: every case what the model
  predicts).
- **This project.** Linked unchanged. Not corrected in the copy of
  `libc.a` (decided by the project owner, 2026-11-09): compiled code does
  not call it.
- **Fix idea.** `mov si,di` (the same length).

### L-10 `fcmp` compares by subtracting

- **Symptom.** A comparison of two doubles whose difference exceeds the
  largest double (about 1.7e38) - large values of opposite signs, `1e38
  > -1e38` - kills the program with SIGFPE; two different values whose
  difference is below the smallest double (2\*\*-128, about 2.9e-39)
  compare equal, which happens for values below about 1e-22 that differ
  only in their last bits.
- **Mechanism.** `fcmp` (`stkmath.o` text 007e) pops both operands, calls
  `dsub` and sets the flags from the sign and exponent byte of the
  difference; `dsub` raises SIGFPE when the difference overflows and
  gives 0 when it underflows. `ftest` (one operand) is right.
- **Evidence.** Emulator (`rtcheck.py`: in its edge cases; `show fcmp
  1e38 -1e38`).
- **This project.** The original mode links it unchanged. Corrected in
  the copy of `libc.a` that the corrected mode links (step F3b;
  `docs/RULES.md`, "The corrected copy of `libc.a`"): the fix idea below,
  the flags and AH set as before (`src/libc_fixed/fixed/stkmath.s`) -
  measured on `rtcheck.py`'s cases (seeds 1 to 3, up to 46,000 pairs) and
  on 120,032 pairs that differ in one bit, of both signs, and zeros of
  every form: every comparison right.
- **Fix idea.** Compare without subtracting: signs, then exponent bytes,
  then mantissas from the top, the order reversed for negative values,
  every zero equal to every other.

### L-11 `ftol` overflows from 2\*\*30

- **Symptom.** `(long)d` raises SIGFPE for 2\*\*30 <= |d| < 2\*\*31 -
  values a long holds, `(long)1.5e9` - and for -2\*\*31; so does
  `(unsigned)d`, which `c1` compiles as `ftol` too. It met 3 % of
  `rtcheck.py`'s ordinary cases (doubles below 2\*\*31 in magnitude, of
  every size alike).
- **Mechanism.** `ftol` (`lconvert.o` text 0000) shifts the 32-bit
  mantissa right by 31 - e (e the exponent byte - 128, so |d| < 2\*\*e)
  and takes a count of 0 - e = 31, [2\*\*30, 2\*\*31) - for an overflow
  (`add cx,0x1f` / `jle ftolov`, text 0034).
- **Evidence.** Emulator (`rtcheck.py`, `show ftol 1.5e9`).
- **This project.** `mutos_c1` refuses such a constant (`c1_ftol()`);
  programs get the original `ftol` in the original mode. Corrected in the
  copy of `libc.a` that the corrected mode links (step F3b;
  `docs/RULES.md`, "The corrected copy of `libc.a`"): no shift for a
  count of 0, an overflow from e = 32 but for -2\*\*31 to
  -2\*\*31-0.99... (`src/libc_fixed/fixed/lconvert.s`) - measured on
  20,072 doubles (exponents 1 to 40, and around 2\*\*29, 2\*\*30,
  2\*\*31 and 2\*\*32 of both signs), every result C's. In the
  corrected mode `mutos_c1` folds as the copy converts (its rule L-11,
  `src/mutos_cc/c1rules/l_11.c`): `long l = 1.5e9;` is 1500000000,
  `long m = -2147483648.5;` -2\*\*31; it refuses every other value from
  2\*\*31, as the copy raises SIGFPE.
- **Fix idea.** Skip the shift for a count of 0; overflow from e = 32,
  but for -2\*\*31.

### L-12 The floating-point stack's ends are compared signed

- **Symptom.** A program whose floating-point stack (`fpstk`, 64 bytes,
  a common symbol that `ld` places with the BSS) lies across address
  0x8000 of its data segment cannot compute in floating point: with
  `fpstk` from 0x7fc0 to 0x7ffe the first push raises SIGFPE (the
  stack's overflow), from 0x8000 to 0x8006 the first pop (its underflow),
  at 0x8008 a pop of an empty stack goes through. Which program it hits depends on
  the size of its data and BSS before `fpstk` - about 32K.
- **Mechanism.** `incfpsp` and `decfpsp` (`stacks.o` text 0093, 00a1)
  compare `fpsp` with `fpstk + 0x40` and `fpstk - 8` by `jge` and `jl` -
  signed: across 0x8000 the higher address is the smaller number.
- **Evidence.** Emulator (`rtcheck.py`'s layout group links the runtime
  with up to 36K of data before `fpstk`, placing it from 0x7e00 to
  0x9000: right below 0x7fc0 and from 0x8010).
- **This project.** The original mode links it unchanged. Corrected in
  the copy of `libc.a` that the corrected mode links (step F3b;
  `docs/RULES.md`, "The corrected copy of `libc.a`"): `jae` and `jb`
  (`src/libc_fixed/fixed/stacks.s`).
- **Fix idea.** `jae` and `jb` (the same lengths).

### L-13 `chkstk` wraps round the segment

- **Symptom.** A function whose frame (`c1` allocates one of 100 bytes
  or more through `chkstk`) is larger than the stack pointer's offset in
  the segment gets no stack from the kernel and no SIGSEGV: `chkstk` sets
  the stack pointer to `sp - size` modulo 65536, high in the segment,
  where the arguments, the environment and the callers' frames are. Only
  a stack already deep in its segment, or a frame of tens of kilobytes,
  meets it.
- **Mechanism.** `chkstk` (`chkstk.o` text 0000): `mov bx,sp` / `sub
  bx,ax` / `cmp bx,Stkbot` / `jb` - the borrow of the subtraction is not
  looked at.
- **Evidence.** Emulator (`rtcheck.py`, where `mutosemu.py` grants every
  stack request).
- **This project.** Linked unchanged. Not corrected in the copy of
  `libc.a` (decided by the project owner, 2026-11-09): a program that meets
  it is out of stack either way.
- **Fix idea.** A `jb` to the request after the `sub` as well.

### L-14 `dadd` and `dsub` drop an operand 57 binary orders below

- **Symptom.** `2.0 - 1.5e-17` is 2.0, not the double just below 2. An
  operand whose exponent is 57 or more below the other's is dropped and
  the other copied. That is right - the operand is below half a unit in
  the result's last place - except for an exponent difference of exactly
  57 when the larger operand is a power of two and the signs differ: the
  result then falls into the binade below, whose last place is half as
  large, and is one unit too large in magnitude. Every addition and
  subtraction of the runtime goes through `dadd`/`dsub`, `fcmp` too (its
  sign is not affected); `atof`'s, adding positive values, is not.
- **Mechanism.** `dadd`/`dsub` (`dmath.o` text 0014, 0000): `cmp
  ah,0x38` / `ja savdi` copies the larger operand when the exponent bytes
  differ by more than 56.
- **Evidence.** Emulator (`rtcheck.py`: found by its edge cases, whose
  pairs include powers of two and operands 55 to 59 binary orders below).
- **This project.** The original mode links it unchanged. Corrected in
  the copy of `libc.a` that the corrected mode links (step F3b;
  `docs/RULES.md`, "The corrected copy of `libc.a`"): `cmp ah,*/39`
  (`src/libc_fixed/fixed/dmath.s`). Measured: for exponent differences
  of 50 to 65, a larger operand a power of two or not, both signs and
  orders, 6,000 additions and subtractions each, every result of the
  copy correctly rounded (the original: 1,201 of the 6,000 at 57 one
  unit too large).
- **Fix idea.** Let a difference of 57 through to the alignment (`cmp
  ah,0x39`), whose sticky bit then rounds it.

## `as`

### AS-01 Documented options not implemented, others undocumented

- **Symptom.** `as -L ...` prints "Unknown option L ignored" and
  assembles as without it; `docs/MUTOS1700_Assembler_as.pdf` documents
  the option (`as [-LWDT] [-o <output>]`). So do the other three: `-W`
  (no error messages), `-D` and `-T` (debug and trace output) - each
  gives "Unknown option ... ignored." too. The manual page as(1)
  (`mutos/mutos_man/as.1.d`, 3/89) has `-L` and `-W` (`as [-LW] [-o
  output] file ...`). The binary instead knows `-e`, `-g`, `-C` and `-l`,
  none of them in either manual. Options are read letter by letter.
  What they do (measured 2026-10-25 on the 216 runs of the corpus
  and the compiler's goldens, `tests/realbin/ascmp.py options`):
  `-g` nothing - it is on from the start: its flag is a byte of the
  binary's data initialized to 1 (data 6066, read 2026-12-06 for the
  manual pages), and a letter `n` before `e`, `g` or `l` turns that option
  off; with `-ng` a name that is used and defined nowhere is the error
  "Undefined symbol" in pass 2; `-C` leaves out of the symbol table every symbol that is
  defined, not `.globl` and whose name starts with a capital `L` (the
  compiler's `L<number>` labels, an assignment `La = 5`, a label in
  `.data` or `.bss`) - undefined symbols, `.comm`s and `.globl`s stay,
  and the indices of the later ones move up (an `L` name that stays
  undefined is written after all the others; one made external by `.globl`
  or `.comm` takes its place at that directive); `-e` writes only the
  external symbols; `-l` writes a listing (line number, address, bytes,
  source line) to the output's name with its last character replaced by
  `L` (`x.s` -> `x.o` -> `x.L`; `-o y.o x.s` -> `y.L`).
- **Evidence.** Real hardware for `-L` (`docs/DEVLOG.md`, the `-L`
  experiment); emulator for the others (2026-10-20 and 2026-10-25,
  `docs/devlog/originals_and_ports.md`).
- **This project.** Reproduced since step AS (2026-12-02): `mutos_as` is
  the port of the original and reads the options as it does - `-e`, `-g`,
  `-C`, `-l`, and "Unknown option ... ignored." for every other letter -,
  but for its own three (`docs/TOOLCHAIN_PLAN.md`, section 7): `-1` (the
  80186/V30 instructions), `-F` and `-H` (the mode). Until then `mutos_as`,
  a re-implementation, had `-W` as the manual describes it and no `-e`
  or `-l`.
- **Fix idea.** Implement the manual's options, or correct the manual.
  **Not to be corrected** (the owner, 2026-12-02, `docs/TOOLCHAIN_PLAN.md`,
  step F4b): the manual pages, written at the end of the project, describe
  the binary's options - so `man/mutos_as.1` does since 2026-12-06.

### AS-02 Unknown mnemonics become undefined symbols

- **Symptom.** `insw` and `outsw` (80186) assemble, without a message,
  as one-word references to undefined external symbols `insw` and
  `outsw` - and so does every identifier the original does not know as an
  instruction at the start of a statement (`pusha`, `enter`, 2026-10-20):
  it is read as an expression. The link then fails with "Undefined".
  The same holds for the 8086 spellings the original's table lacks
  (`inb`, `outb`, `movsw`, `scas`, `scasb`, `repe`, `repne`, 2026-10-25;
  it has `scab`, `scaw`, `repz`, `repnz`).
- **Evidence.** Emulator (`tests/mutos_as/kernel_opt/mch_insw_outsw`,
  `check_real.py` lists it apart; the other mnemonics 2026-10-20 and
  2026-10-25, `tests/realbin/asfuzz.py --words`).
- **This project.** Reproduced (since step AS, the port of `as`): without
  `-1` every word above is an expression, the 80186 forms of `push`,
  `imul` and the shifts are the original's errors ("Value error" for a
  count other than 1 or `cl`). With `-1` - `mutos_as`'s extension,
  `src/mutos_as/v30/` - the 80186/V30 words are instructions and the forms
  assemble. The eight 8086 spellings of the re-implementation (`inb`,
  `outb`, `movsw`, `scas`, `scasb`, `repe`, `repne`, `bloss`) were
  instructions without `-1` until step AS and with it until step F4b
  (2026-12-03); since then they are names with `-1` too.
- **Fix idea.** Report an unknown mnemonic in operator position - but a
  name alone is a statement of the language: `c1` writes `_esc30` and
  `L10004` alone as data words (a table of functions, a switch's table), so
  an error would refuse the compiler's own output. **Not to be corrected**
  (the owner, 2026-12-02, `docs/TOOLCHAIN_PLAN.md`, step F4b).

### AS-03 Garbage in the floating-overflow message

- **Symptom.** The abort of L-07 prints two lines, `W` and `?h), line
  41`, where a file name is expected; under the emulator `.float 1e300`
  gives `\xb6p+\xa8\xad\xc5\x1d\xcb]\xea{\xce2~\x0f\xe7, line 2` - sixteen
  bytes of two doubles.
- **Why.** `onfpe()` (text 2056), the handler of SIGFPE, calls
  `error()` with one argument; `error()` prints two strings ("%s%s, line
  %d"), and the second is the word above the argument on the stack: the SI
  of the code the signal interrupted. The runtime raises SIGFPE in
  `__ovfl` (text 659a) from the multiplication of `atof()` (text 468e)
  that overflowed, and `fmuld` keeps its operand's address in SI - one
  of the doubles in `atof()`'s frame: `exp5` (-0x1c(bp), in `exp5 *=
  exp5`), `flexp` (-0x14, in `flexp *= exp5`) or `fl` (-0x0c, in `fl *=
  flexp`). So the text printed is the frame from that operand up to the
  first 0 byte: the operands as they were before the product, then
  `atof()`'s saved SI and DI (`do_float()`'s: its buffer and the place of
  the buffer's 0), the saved BP, the return into `do_float()` and the
  argument, and above them the part of `do_float()`'s frame below its
  double.
- **Evidence.** Real hardware (`fltsig.s`, transcript in
  `docs/DEVLOG.md`); emulator (2026-12-02): SI traced at `__ovfl`, the
  frame read; `ascmp.py cases` ("floating overflow: ...").
- **This project.** Reproduced since step AS: `fltconst.c`'s model of
  `atof()` says which multiplication overflowed and what the three doubles
  hold (`FltFault`), `src/mutos_as/aslib.c` (`atof_range()`) lays the
  frame out where the original's stands (always at the same depth below
  the argument words) and prints it. Refused where the text runs past
  `atof()`'s argument into `do_float()`'s frame, which holds what earlier
  calls left there (a constant whose doubles have no 0 byte: 17
  significant digits and more), and for an overflow anywhere else (none
  is known). Until step AS `mutos_as` printed its own message and exited
  with 1, not 4. **Corrected** in the corrected mode since step F4b
  (2026-12-03; the rule AS-03, `docs/RULES.md`): the message with an empty
  second string, as `error(msg, "")` prints it - the original's text, its
  linefeed, then `, line n` -, exit status 4 as before; nothing is refused.
- **Fix idea.** Pass the message alone (`error(msg, "")`).

### AS-04 `aam` assembles to `D6 0A`

- **Symptom.** `aam` gives the bytes `D6 0A`; the 8086's AAM is `D4 0A`
  (`D6` is not an 8086 instruction; the V30 reads it as SALC). `aad` is
  right (`D5 0A`).
- **Evidence.** Emulator (`asfuzz.py --words`, 2026-10-25: the one word
  of the 8086 set whose object differs from `mutos_as`'s, which writes
  `D4 0A`).
- **This project.** Reproduced since step AS (the table is the
  original's); nothing in the corpus uses `aam`. **Corrected** in the
  corrected mode since step F4b (2026-12-03; the rule AS-04,
  `docs/RULES.md`): `aam` is `D4 0A`; the table stays the original's, the
  opcode is changed where rule 38 writes it.
- **Fix idea.** Correct the table entry's opcode byte.

### AS-05 `hlt` is not found in the keyword table

- **Symptom.** `hlt` assembles, without a message, as a word referring to
  an undefined external `hlt` (like AS-02), although the word is in the
  table of instruction names. The 8087 word `fcomsp` is lost the same
  way.
- **Why.** `lookop()` (text 3eca) searches the table (data 455c, 0x112
  entries) by bisection, and the table is in alphabetical order but for
  three entries: `hlt` stands between `divb` and `f16add`, `fcomsp` before
  `fcoms`, `fstsp` before `fstpt`. A word that is out of place is not
  found where the bisection's path does not pass it: `hlt` and `fcomsp`
  are missed, `fstsp` and `fstpt` are found.
- **Evidence.** Emulator (`asfuzz.py --words`, 2026-10-25), the table read
  from the binary's data segment.
- **This project.** Reproduced since step AS (`lookop()` is the
  original's on its table); until then `mutos_as` wrote `F4`. **Corrected**
  in the corrected mode since step F4b (2026-12-03; the rule AS-05,
  `docs/RULES.md`): a word the search missed is looked for in the whole
  table, as if its entries stood in their places - `hlt` is `F4`, `fcomsp m`
  is `D8 /3`. The table stays the original's.
- **Fix idea.** Put the entries in their places.

### AS-06 `(bp)` followed by the first `.float` or `.double` crashes

- **Symptom.** The assembler stops with a fetch from unmapped memory (under the
  emulator; the hardware's message was not seen) on
  `.text` / `mov ax,(bp)` / `.data` / `.float 1.5`: an operand `(bp)` - no
  displacement written, which the 8086 can only express as `0(bp)`, mod 01
  with a displacement byte of 0 - before any value of the file (`mov ax,#1`
  before it, and nothing happens), and then the first `.float` or `.double`;
  the constant does not matter. Other statements around it make the run
  endless (a loop) or crash elsewhere.
- **Why.** `mkmodrm()` (text 2d44) writes the `(bp)`'s displacement 0 into
  the last value made (AS-10) - before the first value that pointer is
  still 0, so the zero goes over the data segment's words 0 and 2, crt0's
  far pointer through which `chkstk` grows the stack. The first `atof()`
  (`do_float()`, text 2abc) is the deepest frame `as` makes; its `chkstk`
  calls through the pointer and lands at the start of the program, which
  runs again on a stack in the middle of the old one.
- **Evidence.** Emulator: found by `asfuzz.py --gen prog` (2026-10-25) in a
  generated program, reduced to `sub (bp),cx` / `.float 1.0` and then to the
  two lines above; the mechanism read in the port (step AS, 2026-12-02) and
  checked with a value before the `(bp)`.
- **This project.** Refused since step AS: `mutos_as` stops at the first
  `atof()` when crt0's words 2 and 4 are not the pointer
  (`src/mutos_as/aslib.c`, `c_atof()`). Until then it assembled the
  source. Nothing in the corpus has `(bp)` without a displacement; the
  compiler writes `*n.(bp)`. **Corrected** in the corrected mode since step
  F4b (2026-12-03) with AS-10 (the rule AS-10, `docs/RULES.md`): `(bp)`'s
  displacement is a value of its own, nothing outside the pool is written,
  and the `.float` assembles.
- **Fix idea.** Give an operand without a displacement a value of its
  own instead of the last one made.

### AS-07 An odd `.data` followed by `.bss` gives a short object

- **Symptom.** `.data` / `.byte 1` / `.bss` / `.blkb 4.` gives a 17-byte file whose
  header says `a_data` 2, `a_bss` 4 and no symbols: 16 (header) + 1 byte of
  data, where the well-formed object has 16 + 2 (data, padded) + 2
  (relocation table of the data) = 20. With a label in the `.bss`
  (`b: .blkb 4.`) the file is 30 bytes and not 32: the symbol table starts
  2 bytes too early, at 18 instead of 20. Three bytes of data
  (`.byte 1`, `.byte 2`, `.byte 3`) before the `.bss`: 34 bytes and not 36. An even
  `.data`, an odd `.text` before `.bss`, an odd `.data` that is last or is
  followed by `.text`, and an odd `.data` made even by `.even` are written
  whole. The odd data followed by `.bss` is the trigger.
- **Why.** `pass2()` (text 2f88) pads an odd text and an odd data -
  a byte of the segment and a word of its relocation table - under the
  test its writes are under, that the segment pass 2 ended in is not
  `.bss`. After a `.bss` the four pads are missing: the text's byte and
  its relocation word become holes where something is written further on
  (each part of the object is written through a FILE of its own put at
  its offset), but the data's relocation word is missing from the FILE that
  writes the symbols after it, so they start two bytes early; with nothing
  written further on the object ends short. So an odd text with `.bss`
  last is short too when there is no data and no symbol (`nop` / `.bss`:
  17 bytes); an odd text before data or a symbol is written whole. (Read
  in the port, step F4b, 2026-12-03.)
- **Evidence.** Emulator: found by `asfuzz.py --gen prog` (2026-10-25),
  `ascmp.py cases` ("odd .data then .bss"). The compiler's output does not
  trigger it: the 1,284 programs of `asfuzz.py --gen cc` the original
  assembles give the same objects.
- **This project.** Reproduced since step AS (`ascmp.py cases`, "odd .data
  then .bss"); until then `mutos_as` wrote the padded data and the
  complete relocation table. **Corrected** in the corrected mode since
  step F4b (2026-12-03; the rule AS-07, `docs/RULES.md`): the pads are
  written whatever segment came last.
- **Fix idea.** Pad the data segment and its relocation table when the
  segments are closed whatever segment was opened last.

### AS-08 `name = sym` before `sym` is defined

- **Symptom.** A plain `name = sym` - no operator on the right - on a line before
  `sym` is defined (`foo = bar` / `bar = 5`, or `bar:` further down, or a
  `bar` that is never defined or is `.globl`) writes `name` as a symbol of
  type 0x20 (undefined, external) with the value `0x7870` - nothing the source
  gives -, and a use of `name` becomes a reference to an external `foo`. With
  an operator, `foo = bar+0` or `foo = bar+1`, the same lines give the right
  value (5, or the address of `bar` plus 1); and `bar = 5` / `foo = bar` in
  this order is right too. No message.
- **Evidence.** Emulator: found while measuring the assignments for
  `asfuzz.py` (2026-10-25); the value is the same in every run.
- **Why.** A plain name is a value of type 3 (undefined) whose value is
  the address of its symbol (rule 132), and `assign()` (rules 7 and 8)
  copies both into `name`: an undefined symbol with that address for a
  value, which pass 2 makes an external of `name`'s own. An expression -
  `bar+0` - is kept as a node and evaluated in pass 2. (Read in the port,
  step F4b; the value is the address of `bar`'s symbol on the heap.)
- **This project.** Reproduced since step AS. Until then `mutos_as`
  evaluated the assignment in both passes. **Corrected** in the corrected
  mode since step F4b (2026-12-03; the rule AS-08, `docs/RULES.md`): the
  plain symbol is made `sym+0` by the original's `expr()` and evaluated in
  pass 2 - `name` gets `sym`'s value and type, and for a `sym` that stays
  undefined a reference to `name` is one to `sym`'s external (as `foo =
  bar+0` gives).
- **Fix idea.** Evaluate a plain symbol on the right in the second pass like
  any other expression.

### AS-09 A division by zero in an expression kills the assembler

- **Symptom.** `.word 7/0`, `.word 5^0` (`^` is the remainder) and `.word /8000/-1`
  stop the emulated `as` with an unhandled divide exception (at `1000:3745` for
  the division, `1000:3798` for the remainder), without a message or an object
  file. The 8086's `idiv` is used on 16-bit operands, so a quotient that does
  not fit (`-32768 / -1`) is the same trap as a zero divisor. On the hardware
  this would be a signal (a `SIGFPE`) and no output.
- **Evidence.** Emulator: found by the expression probes of `asfuzz.py`
  (2026-10-25); the two addresses are in the routines of `/` and `^`.
- **This project.** Refused since step AS: `mutos_as` stops in `eval()`
  (`src/mutos_as/as2.c`) where the original's `idiv` faults, with exit
  status 2; until then it printed `division by zero in an expression (the
  original crashes)` and exited with 1. **Corrected** in the corrected mode
  since step F4b (2026-12-03; the rule AS-09, `docs/RULES.md`): an error of
  the expression, as an illegal relocatable one is - "Division by zero in
  an expression", "Division overflow in an expression (-32768 by -1)" -,
  the value 0: in pass 1 the statement is dropped, in pass 2 (a divisor
  defined later) the word written is 0.
- **Fix idea.** Test the divisor before the `idiv`.

### AS-10 `(bp)` with an immediate gets a stale displacement byte

- **Symptom.** The 8086 has no `[bp]` without a displacement, so `sub (bp),#16.`
  is `81 6E 00 10 00` (mod 01, displacement byte 0, then the immediate). The
  original writes that when nothing special came before it, and
  `81 6E 10 10 00` - the displacement byte is the low byte of the
  immediate, the instruction addresses `[bp+16]` - after some other statements:
  - `mov ax,10(bx)` / `sub (bp),#16.`: `8B 47 0A 81 6E 10 10 00` (wrong);
    `mov ax,20(bx)` first gives `.. 81 6E 10 10 00` as well - the 16 is the
    immediate, not the 10 or the 20;
  - `sub (bp),#16.` / `sub (bp),#17.`: the first is right, the second
    `81 6E 11 11 00`; `add (bp),#9.` / `#10.` / `#11.` gives `00`, `0A`, `0B`;
  - `mov ax,10(bx)` / `mov (bp),#16.`: `C7 46 10 10 00`;
  - right again after a `nop`, after `sub 10(bx),#3` (a displacement and an
    immediate in one instruction), after `mov ax,(bp)`; and `mov (bp),ax`,
    `sub (bp),ax`, `inc (bp)`, `(bp)(si)` are right wherever they stand.
  No message.
- **Why.** `mkmodrm()` (text 2d44) gives `(bp)` the displacement 0 by
  writing 0 into the last value made, not into a value of its own. The
  pool of values starts again with every statement, so in `sub (bp),#16.`
  the last value made is the first slot of the statement before - if it
  made one -, and the immediate `#16.`, the first value of this statement,
  is made in that slot: the displacement is the immediate. Before any
  value of the file the pointer is 0 (AS-06).
- **Evidence.** Emulator: found by `asfuzz.py --gen insn` (2026-10-25: `lds`,
  `xorb (bp),*189.`, `sub (bp),#16.` after a `call @*/a(bx)`), reduced by hand
  to the lines above.
- **This project.** Reproduced since step AS (`ascmp.py cases`, "(bp) after a
  displacement"); until then `mutos_as` wrote the 0. The compiler never
  writes `(bp)` without a displacement (`*n.(bp)`). **Corrected** in the
  corrected mode since step F4b (2026-12-03; the rule AS-10,
  `docs/RULES.md`, at rule 117): for `(bp)` alone the displacement 0 is put
  into a value of its own from the pool, as rule 129 makes one - which ends
  AS-06 too.
- **Fix idea.** Clear the displacement when an operand has none.

### AS-11 A conditional branch to an indirect address writes `EA` for `FF`

- **Symptom.** The branches `beq`, `bne`, `ble`, `bhis`, `bc`, ... are a short
  conditional jump over a `jmp` (the manual: `beq lab` is `jne *3; jmp lab`).
  With a direct target the `jmp` is `E9 rel16`, right. With an indirect target
  the original writes the `jmp` as `EA` plus the ModRM byte, where `jmp @cx`
  itself gives `FF E1`: `ble @cx` is `7F 02 EA E1`, `ble @(bx)` `7F 02 EA 27`,
  `ble @10(bx)` `7F 03 EA 67 0A`, `ble @x` `7F 04 EA 26 <address>` (with the
  relocation). The skip distance (the jump over the following bytes) is right.
  `EA` is the 8086's far jump to an immediate address, so the CPU takes the
  ModRM byte and the bytes after it for an offset and a segment.
- **Evidence.** Emulator: `asfuzz.py --gen insn` (2026-10-25: `ble @cx`,
  `bgt @*1000.(bx)`, `blo @cx`, `bhis @bx`), then by hand over the branch words.
- **This project.** Reproduced since step AS; until then `mutos_as` refused
  the form. Nothing in the corpus or in the compiler's output has one.
  **Corrected** in the corrected mode since step F4b (2026-12-03; the rule
  AS-11, `docs/RULES.md`): the three actions (rules 69 to 71: `@m`, `@reg`,
  `reg`) write the `jmp` as `FF` with its ModRM byte (`ble @cx` is `7F 02 FF
  E1`).
- **Fix idea.** Use the `jmp` encoder's `FF /4` for the indirect forms.

### AS-12 `jmpi X` and `calli X` are seven bytes

- **Symptom.** `jmpi` and `calli` of a plain expression (`jmpi 5`; `jmpi 5,6` and
  `jmpi 5:6` are syntax errors - but see below for `jmpi 5,#6`). It writes
  the opcode (`EA` for `jmpi`, `9A` for `calli`), the expression as a word, and four
  zero bytes: `jmpi 5` followed by `nop` is `EA 05 00 00 00 00 00 90`, the `nop` at byte
  7. For a symbol the word is relocated (`calli _f`: `9A`, the address, `00 00 00 00`).
  The 8086's `EA off seg` and `9A off seg` are five bytes; the following instruction
  would be read from byte 5, and after a `calli` the CPU, back from the call, would
  execute the two zero bytes `00 00` (`add [bx+si],al`) before the next instruction.
  (The segment word the CPU takes is the first two of the four zero bytes: 0.)
- **Evidence.** Emulator: `asfuzz.py --gen prog` (2026-10-25, `jmpi L2`), then by hand
  with a `nop` after the instruction to see where the next one starts;
  `ascmp_cases.txt` pins `jmpi of an address` and `calli of an address`.
- **The form with a segment.** The grammar has one more rule for `jmpi`
  and `calli` (rule 58, `JMPI e ',' imm`): the offset, then the segment
  as an immediate - `jmpi /20,#/fffb` is `EA 20 00 FB FF`, the jump to
  FFFB:0020 that Robotron's `mch.s` writes as five `.byte`s, and `calli
  _f,*0` is `9A`, the relocated address, `00 00`. Both are right: five
  bytes (measured under the emulator, step F4b, 2026-12-03). An earlier
  note here called the plain expression the only direct form.
- **This project.** Reproduced since step AS; until then `mutos_as` refused
  the form. Nothing in the corpus or in the compiler's output has it.
  **Corrected** in the corrected mode since step F4b (2026-12-03; the rule
  AS-12, `docs/RULES.md`): `jmpi` and `calli` of a plain expression are an
  error ("Far jump or call without its segment (jmpi off,#seg)"), nothing is
  written; the form with the segment, the original's own, is unchanged.
- **Fix idea.** If the form is ever wanted: emit `EA`/`9A`, the offset and a
  segment word of 0 (five bytes), and keep the relocation on the offset.
  (Not wanted, the owner, 2026-12-02: an error; and the far jump has its
  form, `jmpi off,#seg`.)

### AS-13 A line of 128 characters or more is cut, a comment too

- **Symptom.** The original reads a source line in pieces of 127 characters: what
  follows the 127th character is read as a line of its own. A statement that long is
  cut in the middle of an operand (nearly always a `syntax error` for the tail); a
  *comment* that long, or a short statement with a long comment (`nop | ...`), has the
  tail of the comment from the 128th character on assembled as code. `|` followed by
  125 `c` and a `T` (127 characters) is a comment; with one more `c` (128) the
  object has a symbol `T`, an undefined external, as a line `T` would give; a tail
  such as `and some words` is a syntax error, one that is an instruction word is
  assembled. A line of 127 characters or fewer is read as it is written (the character
  count is that of the line before its linefeed, a tab is one character).
- **Evidence.** Emulator: `asfuzz.py --gen cc --mutate 0.5 -s 21` (2026-10-25: a
  comment line of 213 characters whose tail made a symbol), then the lengths 124 to
  133 by hand, for a comment line and for a statement with a comment.
  `ascmp_cases.txt` pins `comment line of 128 characters` and `statement and comment of
  128 characters`. (An earlier note in this project's records said that a comment
  could be of any length; that was tried with tails that read as nothing.)
- **Why.** `getch()` (text 3fa0) reads the source with `fgets()` into a
  buffer of 128 characters (data 6e48): a longer line comes in pieces, and
  each piece is a line to the lexer. The buffer holds 127 characters and
  the 0, so a line keeps its linefeed only up to 126 characters: a piece
  without one ends in the 0, which the lexer returns as a token of its own
  - token 0, the end of the input. So a *statement* of 127 characters or
  more is a `syntax error` after which the parser gives up: the rest of the
  file is not assembled (the object has what came before). A *comment* of
  127 characters comes out right but counts as two lines (its linefeed is
  the next piece): the line numbers of later messages are one too high.
  (Measured in the port and under the emulator, step F4b, 2026-12-03.)
- **This project.** Reproduced since step AS; until then `mutos_as` read the
  whole line. Nothing in the corpus (no line of the kernel sources,
  `libc_recon` or the compiler's output has more than 125 characters) has
  the problem. **Corrected** in the corrected mode since step F4b
  (2026-12-03; the rule AS-13, `docs/RULES.md`): a line longer than the
  buffer holds - more than 126 characters, the comment of 127 too - is an
  error ("Line too long (more than 126 characters)"); its rest is read and
  dropped and the statement ends where the buffer ends, so that the next
  line is the file's next line. (The plan said "longer than 127"; the
  limit is the buffer's.)
- **Fix idea.** Read the rest of a long line and report it (or skip a
  comment's rest).

### AS-14 Bytes of 0200 and up in code

- **Symptom.** The source is read as characters; one with the high bit set is not
  an error in the original, and what happens depends on the value (all 128 tried, a
  line with that byte alone between two `nop`s): 124 are accepted with status 0, 3
  (`0247`, `0356`, `0366`) are a `syntax error`, and `0351` makes the assembler jump
  to unmapped memory (the emulator: `UC_ERR_FETCH_UNMAPPED` at `785e:79d4`; on the
  hardware presumably a crash). Taken without a message is not taken as written:
  after `0200` the object is empty - both `nop`s are gone, with status 0 -, and in
  `ab<0377>cd` the name ends at the byte (symbol `ab`, then a syntax error). In a
  comment (`| caf<0351>`) or a string (`.asciz *caf<0351>*`) the byte is an
  ordinary character (checked: the same object from `mutos_as`).
- **Evidence.** Emulator: `asfuzz.py --gen mix --mutate 0.5` (2026-10-25: `<0377>    std`
  accepted), then by hand over the 128 values. `ascmp_cases.txt` pins `byte 0200`,
  `byte 0247` and `byte 0351`. The mechanism was not analysed; a character
  table indexed with a signed `char` would explain a value-dependent result.
- **Why.** `yylex()` (text 3a1c) classes a character by its low seven
  bits (`cclass[c & 0177]`, data 4e8a), so a byte of 0200 or more is
  taken for the character 0200 below it, while the reading of a name or a
  number goes on with the signed `char` - in `ctype[]` (data 6ad7), below
  the table, and in the name's hash, which a negative character makes
  negative (AS-15). `0351` alone is the name of one character whose hash
  is -23: its bucket is `nsym` (data 604e), the count of symbols, two
  words below the table; the new symbol's address becomes the count, and
  appending the symbol to the list writes through `symtail`, still 0,
  into word 8 - crt0's far pointer, through which the system calls go.
- **This project.** Reproduced since step AS but for `0351`, which is
  refused at the first system call through the far pointer written over
  (`src/mutos_as/aslib.c`); until then `mutos_as` refused every such byte
  in code. Nothing in the corpus has one. (`0200` empties the object
  because its class is NUL's, whose token is 0, the end of the input: the
  parse stops in the middle of the file, before the size of `.text` is
  kept.) **Corrected** in the corrected mode since step F4b (2026-12-03;
  the rule AS-14, `docs/RULES.md`, where a token starts): such a byte where
  a token starts, or in the name or number the token is, is an error
  ("Illegal character (0200 or more) in code"), once for each run of them;
  where a token starts it is skipped, in a name or a number it is made a
  blank. Comments, strings and character constants keep their bytes.
- **Fix idea.** Class the upper half as an error (and AS-15's fix).

### AS-15 A name with a negative hash sum is hashed below the table

- **Symptom.** A long name - `di` and forty `x`, `n0` and thirty `y` -
  is looked up and entered in a chain that is not the hash table's:
  the bucket is a word below it, part of the data. What that word holds is
  taken for the first symbol of the chain (a symbol whose name is compared,
  whose next pointer is followed), and the new symbol's address is
  written over the word. No message; the objects come out right where the
  word is 0 or leads to memory that does not compare equal.
- **Why.** `lookup()` (text 4138) sums each signed character times its
  place in an `int`, which wraps for a long name, and takes the sum `%
  419` - negative for a negative sum, so `hashtab[h]` (data 607c) with `h`
  from -418 to -1 is one of the 418 words before the table. Some of them
  point below the original's deepest frame, where the segment holds
  zeros: an empty name, a next pointer of 0.
- **Evidence.** Emulator: `asfuzz.py --mutate` (2026-12-02, the port of
  `as`: names of 42 characters made by the mutator); `ascmp.py cases`
  ("a name hashed below the table", "names hashed below the table").
- **This project.** Reproduced: the port hashes as the original does and
  writes the word; the segment between the break and the port's own data
  below its frames is zero, as the original's (its stack goes 0x2b6 bytes
  below the argument words at most, `src/mutos_as/aslib.c`). Nothing in
  the corpus has a name that long. The words just below the table are the
  original's globals: a name hashed to -24 writes its symbol's address over
  the line number (`z` and 25 `s`: a later message says "line 30857"), -25
  over the location counter (`_` and 27 `t` in `.bss`: a `.bss` of 30,816
  bytes), -23 over the count of symbols (AS-14's crash); the word of -2,
  `.`'s name, does no harm (step F4b, 2026-12-03). **Corrected** in the
  corrected mode since step F4b (the rule AS-15, `docs/RULES.md`): the sum
  is taken unsigned, every bucket is one of the table's; a name whose sum
  is not negative keeps its bucket.
- **Fix idea.** Hash with an `unsigned` sum.

### AS-16 An empty character constant takes a byte of the stack

- **Symptom.** `.word ''` assembles without a message; the value is a
  byte the stack holds.
- **Why.** `yylex()` (text 3a1c) reads a character constant into a
  buffer of two bytes on its stack and makes its value from the first one
  - for `''`, a byte no character was written to, which the calls before
  left there.
- **Evidence.** Code reading (the port, step AS, 2026-12-02); `ascmp.py
  cases` ("character constant, empty") pins the refusal.
- **This project.** Refused: `mutos_as` does not model the stack's
  leftovers. **Corrected** in the corrected mode since step F4b
  (2026-12-03; the rule AS-16, `docs/RULES.md`): an error, "Empty character
  constant", and the value 0.
- **Fix idea.** Report an empty character constant.

### AS-17 After an error in an expression pass 2 writes a stale type

- **Symptom.** A sum or difference that is "Illegal relocatable
  expression" in pass 2 (two relocatable operands of a sum, a difference
  of two segments) still gets its bytes written into the object the
  original leaves behind (with exit status 2), relocated by the type of
  the expression evaluated before it - or, before the first, by `6752`,
  a return address of `chkstk`'s far call that the stack held where
  `pass2()`'s locals are (with `1000`, the code segment, for the value).
- **Why.** `eval()` (text 3640) writes the value and jumps to the error
  without writing the type: `pass2()`'s local keeps what it held.
- **Evidence.** Code reading (the port, step AS, 2026-12-02); the objects
  of such cases compared with the original's under the emulator.
- **This project.** Reproduced (`src/mutos_as/as2.c`, `pass2()`: the two
  words set as the stack held them). **Corrected** in the corrected mode
  since step F4b (2026-12-03; the rule AS-17, `docs/RULES.md`) the way the
  owner chose: no object is left after an error - the output is removed
  after pass 2 when an error was reported, so that nothing (`make`) takes
  it for current, and the stale type reaches no file. The listing of `-l`
  stays.
- **Fix idea.** Set the type to absolute with the error (or write no
  object after an error).

### AS-18 A byte constant out of range is cut without a message

- **Symptom.** `*n` - a byte constant - is not checked against the range of
  the form it stands in. In the forms that sign-extend it into a word
  operand (`83 /x ib`: `add`, `or`, `adc`, `sbb`, `and`, `sub`, `xor`,
  `cmp` with a word register or word in memory) a value outside -128..127
  changes the operation: `add bx,*200.` is `83 C3 C8`, `add bx,-56`;
  `add bx,*-129.` is `add bx,127`; `cmp cx,*128.` is `cmp cx,-128`. With a
  byte operand the value is cut to its low byte (`mov al,*300.` is `B0 2C`,
  `mov al,44`), and so is `int`'s (`int *300.` is `int 44`). A symbol
  defined further down gives the same (`add bx,*N` / `N = 200.`). No
  message, exit status 0.
- **Why.** `emit_vbyte()` (text 25b4) writes the low byte of an absolute
  value - or, for a value known only in pass 2, pass 2 does - without a
  check.
- **Evidence.** Emulator (2026-12-02, while choosing what `-1` should do with
  a constant out of range). Nothing in the tree meets it with `*n`: the
  values of `*n` outside -128..127 in the kernel's and the compiler's
  sources are displacements (whose size `as` chooses by the value) or bytes
  of a byte register (`movb al,*/84`). A constant `#n` in a byte form is cut
  the same way, and there the compiler relies on it (step F4b, 2026-12-03,
  every source of the tree assembled with the correction): `c1` writes the
  int value of a C expression assigned to a char, and the low byte is what
  C's conversion gives - `parm |= 040000` of the char `parm` in the
  kernel's `amx.c` is `orb *23.(bx),#16384.` (the low byte 0: nothing
  happens, as in C), `&= ~0200` of a char in `dlock.c` and `slp.c` is
  `andb *7.(bx),#-129.` (the low byte `7F`).
- **This project.** Reproduced (the port of `as`). `-1`'s `push *n` and
  `imul ...,*n` - forms the original does not have - are checked since
  2026-11-14 ("Value out of range for a byte constant *n (-128 to 127)", an
  error). **Corrected** in the corrected mode since step F4b (2026-12-03;
  the rule AS-18, `docs/RULES.md`): a byte constant `*n` of the five forms
  that write an immediate as a byte (`mov` of a byte, rules 17 and 21; the
  arithmetic and `test`, rules 42 and 44; `int`, rule 72) is checked
  against the form's range - -128..127 where it is sign-extended into a
  word, -128..255 with a byte operand, 0..255 for `int` - in pass 1, or in
  pass 2 for a value known only then; out of range it is an error ("Value
  out of range for a byte constant *n (-128 to 127)", "... (-128 to 255)",
  "... (0 to 255)"). `#n` is not checked: it is the compiler's way to
  write C's conversion to a char. `.byte` and the port of `in` and `out`
  take an expression, not `*n`, and are cut as before.
- **Fix idea.** Check the value against the form's range - -128..127 where
  it is sign-extended into a word, -128..255 for a byte operand, 0..255 for
  `int` - and report it as an error (for `*n`; `#n` is C's conversion to a
  char in the compiler's output).

### AS-19 The temporary file is left when the assembly is abandoned

- **Symptom.** `as -o nodir/x.o x.s` (a directory that is not there) says
  "cannot open output file nodir/x.o" and ends with status 4; the
  intermediate file of pass 1, `/tmp/ASXXXXXX`, stays in `/tmp`. So it
  does for a source read from the standard input without `-o`: the
  output's name is then made from no name, and is empty. And so it does
  after a floating constant that `atof()` cannot convert (L-07, AS-03:
  `.float 1e300`, "floating point over/under flow- assembly aborted",
  status 4; found 2026-12-13, emulator: `ascmp.py`'s `tmp`).
- **Why.** `pass2()` (text 2f88) opens the output four times; when one of
  the first two fails it prints the message and calls `exit(4)` - unlike
  `onintr()` and `fatal()`, which close and remove the intermediate file
  first. `onfpe()` (text 2056) calls `exit(4)` after its message the same
  way.
- **Evidence.** Emulator (2026-12-06, writing the manual pages: a run left
  `tmp/AS010995` in the emulator's root); the port does the same.
- **This project.** Reproduced: `mutos_as` leaves the file in the MUTOS
  root's `tmp` (in an installed root, `/tmp`). **Corrected** in the
  corrected mode since step F6 (2026-12-13, decision 19; the rule AS-19,
  `docs/RULES.md`): on every way out an intermediate file that is still
  there is closed and removed. The assembler's object, messages and exit
  status do not change.
- **Fix idea.** Close and remove the intermediate file before `exit(4)`.
- **Hook** (2026-12-13, [docs/RULES.md](RULES.md)): `rule_as_19()` in
  `as_exit()` (`libc.a`'s `exit()`), which every way out passes.
  `tests/rules/check_corrected.py` assembles two triggers in every mode,
  pinning the files left in the root's `tmp/` (the overflow is the tree's
  `fltsig.s`), and checks that no corrected assembly leaves the file.

### AS-20 `bc` and `bnc` branch on the opposite carry

- **Symptom.** `bc lab` is `72 03 E9 ..`: `jc` over the `jmp lab`, so it
  reaches `lab` when the carry is clear; `bnc lab` is `73 03 E9 ..` and
  reaches `lab` when the carry is set. They are `bhis` and `blo` under
  other names - where the 8086's own names (`jc`, `jnc`: `jc` = `jb`, `jnc`
  = `jae`) make `bc` the branch on a set carry, `blo`'s, and `bnc` the one
  on a clear carry, `bhis`'s. No message: `add ax,bx` / `bc over` reaches
  `over` exactly when the addition did not carry.
- **Why.** A long conditional branch is a short jump on the opposite
  condition over a `jmp` (the manual, 8.2: `beq lab` is `jne *3; jmp lab`),
  and the word table (`optab`, data 455c) holds that short jump's opcode:
  `beq` `75` (`jne`), `blo` `73` (`jae`), `bhis` `72` (`jb`), and so for all
  twelve branch words but two. For `bc` it holds `72` and for `bnc` `73` -
  the opcodes of `jc` and `jnc` themselves, not of their opposites.
- **Evidence.** Code reading of the table (`tests/realbin/astables.py
  --optab`, found 2026-12-06 writing the manual pages), the bytes under the
  emulator (`tests/realbin/ascmp.py`'s case "bc and bnc"; the triggers of
  `tests/rules/check_corrected.py`). Whether it is meant is not known, and
  the manual cannot tell: its table of branches
  (`docs/MUTOS1700_Assembler_as.pdf`, Anlage B) has neither word, and gives
  `bhis`, `blo` and "bloss" the code 0x00 - an earlier state of the table.
  A slip is likelier than intent: the opcodes are those that fit the names
  if the inversion is forgotten, and the names follow the 8086's `jc` and
  `jnc`. Intent would make `bc` the PDP-11's `bcc` ("carry clear"), whose
  name it is not, and `bnc` its negation, which the PDP-11 does not have.
  Nothing of the tree has either word - the compiler writes neither, and
  no assembler source of the tree (the kernel's `mch.s` among them) uses
  one.
- **This project.** Reproduced: `mutos_as` is the port and has the table.
  **Corrected** in the corrected mode since 2026-12-13 (the owner's choice
  of that day; the rule AS-20, `docs/RULES.md`): `bc` and `bnc` are an
  error - "bc would branch when the carry is clear (blo: when set, bhis:
  when clear)", "bnc would branch when the carry is set (bhis: when clear,
  blo: when set)" -, nothing is written, and no object is left (AS-17).
  Not the other opcode: a source would then branch one way under
  `mutos_as` and the other way under the original `as` on the machine,
  whichever reading is right. As an error, every source the corrected mode
  takes branches as it does under the original. `blo` and `bhis` are the
  same bytes in either mode, `jc` and `jnc` the short jumps.
- **Fix idea.** `73` for `bc` and `72` for `bnc` in the table - if the words
  are ever wanted with the 8086's meaning (not wanted, the owner,
  2026-12-13: an error, `blo` and `bhis` are there).

## `c0`


### C0-01 Folding a division that overflows

- **Symptom.** `x = 0x8000 % 0xffff;` and `x = 0100000 / 0177777;`
  (-32768 % -1, -32768 / -1 in 16-bit ints) stop the real `c0` with an
  8086 divide error (under the emulator: a CPU exception at text 20fe
  and 20db), and so do `x = 0100000 / 1;` and `x = 0100000 % 1;`. On the
  hardware that is a SIGFPE, and v7's `c0` sets no handler - not run on
  the hardware.
- **Mechanism.** `fold()` (text 200a, v7's `c01.c`) checks only for a
  divisor of 0 before `cwd` / `idiv`. The 8086 faults whenever the
  quotient's absolute value exceeds 7FFFH (the AP-186 note), the V30
  below -32,767 (its manual) - so -32768 / 1 too, which the 80186 and the
  80386 allow (Unicorn, the emulator, did not fault there until
  `mutosemu.py` modelled it, 2026-10-18). On the PDP-11 an overflowing
  `div` sets the V bit and does not trap; on the 8086 it is interrupt 0.
- **Evidence.** Emulator (`c1fuzz.py --gen lconst`'s programs; the
  triggers above, -32768 / 1 with `mutosemu.py`'s 8086 division).
- **This project.** Refused since `mutos_c0` is the port (2026-10-18;
  the earlier front end folded it with 16-bit truncation).
- **Fix idea.** Do not fold a division of -32768 by -1 or 1 (or fold it
  by hand: -32768 / 1 is -32768, -32768 % +-1 is 0).

### C0-02 Reading past the end of the file for ever

- **Symptom.** `c0` never ends - it reads the end of its input again and
  again - on a file that ends in the middle of a name (`int x` without
  a newline), inside a comment (`/* no end`) or in a `#` line that is
  not `# <number> "<name>"` (`# 5 "a.c" junk` without a newline).
- **Mechanism.** EOF is -1 to `getc()` and `c0`'s tokens end at EOFC,
  0. The name loop (text 06e7) tests `ctab[c]` for LETTER or DIGIT, and
  `ctab[-1]` is the byte before the table, `cvntab[15]` - 123, LETTER.
  The comment loop (text 0680) runs until `spnextchar()` returns 0,
  never -1. The "Illegal #" skip loop (text 0493) runs until a newline or
  `eof`, which only `symbol()` sets. v7 has the same three loops.
- **Evidence.** Emulator (the triggers; `mutosemu.py`'s `eof_limit`
  stops the run after 1,000 reads of nothing); `c0fuzz.py --mutate`: 26
  of 2,000 programs.
- **This project.** Refused ("a name ends the file", "a comment ends the
  file", "a '#' line ends the file"), after everything before. Through
  `cc` none of the three is reached: `cpp` removes comments and its
  output ends with a newline.
- **Fix idea.** Test for -1 in the three loops (`eof++` and stop).

### C0-03 An initialized array of zero-length elements divides by 0

- **Symptom.** `int a[][0] = {1};` or `int a[2][0] = {1};` (after "0-length
  row") stops `c0` with an 8086 divide error (under the emulator: a CPU
  exception at text 264b).
- **Mechanism.** `cinit()` (text 2592) computes the number of elements
  as the array's size divided by the element's (`div word ptr
  [bp-0xc]`, v7's `ldiv(0, width, o)`) without testing the element's
  size for 0. On the PDP-11 a `div` by 0 sets the C bit and does not trap.
- **Evidence.** Emulator; `c0fuzz.py`: 5 + 9 of 4,000 programs.
- **This project.** Refused ("an array of 0-length elements initialized").
- **Fix idea.** Report "0-length row" for the element as well and skip
  the division.

### C0-04 A redeclared member's offset and the size come from an uninitialized word

- **Symptom.** `struct s { int a; char a; int b; };` reports "a
  redeclared" and then lays `b` out at an offset - and gives the
  structure a size - taken from a stack word (the emulated original makes
  `sizeof (struct s)` 6 here; it depends on what earlier calls left).
- **Mechanism.** `decl1()` (text 3882) on a redeclaration with another
  type calls `redec()` (text 3b3a) and returns `elsize` (text 3de8:
  `mov dx,[bp-0x14]`) before anything has set it. In a member list that
  value is added to the offset of what follows. A redeclared member with
  the same type is checked (`chkoff`) and not affected. v7 too.
- **Evidence.** Emulator (the trigger); `c0fuzz.py`: 13 of 4,000
  programs.
- **This project.** Refused inside a structure's, union's or enum's
  list; elsewhere (a block's declarations, the parameters) the value is
  dropped by the caller and the port reproduces the original.
- **Fix idea.** `elsize = 0` before the redeclaration test.

### C0-05 Structure holes are not counted against `mems[128]`

- **Symptom.** A structure of 63 `char a<n>; int b<n>;` pairs and one
  more `char` - 127 members, 63 alignment holes - makes the original
  report "Too many structure members" at its end, then " redeclared",
  "Illegal storage class" and "Arg count" (the message `main()` gives
  for too few arguments - control has left `strdec()` through its
  overwritten frame) and exit with status 1, no output.
- **Mechanism.** `strdec()` (text 3564) collects the members in
  `mems[NMEMS]` (256 bytes at `bp-0x110`) through `memlist`; `decl1()`
  puts `&structhole` into the list for every alignment gap but counts
  only the members against NMEMS ("Too many structure members" moves
  `memlist` back by NMEMS/2 when they reach it). With enough holes the
  list runs past `mems[]` over `strdec()`'s locals, the saved registers
  and its return address. v7 too.
- **Evidence.** Emulator (the trigger).
- **This project.** Refused at the first store past `mems[]` ("a member
  list past the end of strdec()'s mems[]").
- **Fix idea.** Count the holes, or test `memlist` against the end of
  `mems[]`.

### C0-06 `goto <expression>` stores its tree through a stale `cp`

- **Symptom.** `goto (;` (an expression with a syntax error after
  `goto`) gives "Expression syntax", then "Illegal indirection" and
  "Illegal type of operand" from a tree that was never parsed; a goto
  expression as the first statement of a function with register
  parameters (`f(p) register int *p; { goto *p; }`) stores its tree over
  a saved register.
- **Mechanism.** `dogoto()` (text 476c) is v7's `*cp++ = tree();`, and
  the binary pushes `cp` before calling `tree()` (text 4771: `push word
  ptr [0x3684]`, after the call `pop bx` / `mov [bx],ax`): the tree goes
  where `cp` pointed before - into the operand stack of the last
  `tree()`'s frame, mostly dead stack by then -, and `build(STAR)` then
  works on what `tree()` left at its own `cp`. After a syntax error
  `tree()` returns 0 and `build()` takes a dead frame's word; after
  `funchead()` `cp` points at a saved register of the frame above.
- **Evidence.** Emulator (the triggers); `c0fuzz.py --mutate`: 8 of
  2,000 programs.
- **This project.** Reproduced where the store lands in dead stack (the
  usual case: `goto *p;`, `goto p;` with `p` not a label); refused after
  a syntax error, right after `funchead()`, and for a goto nested five
  or more statements below the last expression (where the old frame may
  lie under live ones).
- **Fix idea.** `t = tree(); *cp++ = t;`.

### C0-07 Input bytes 0200..0377 index `ctab[]` past its end

- **Symptom.** A byte 0200..0377 outside a string, character constant or
  comment is not "Unknown character": 0200 acts as `+` (`\200 int y;` at
  file level is "External definition syntax"), 0205 as `-` (`x = 1 \205
  2;` compiles), a byte from 0250 on as EOFC - skipped at file level
  (`int x;\n\344int y;` compiles both declarations without a message),
  "Unexpected EOF" in a function -, and 0210..0247 as whatever the stdio
  buffers' state makes them.
- **Mechanism.** `symbol()` (text 035e) indexes the 128-byte `ctab[]`
  (data 0a0c) with the byte as it is (text 03d5: `mov al,[di+0xa0c]`):
  0200..0207 read `libc.a`'s "(null)" string after the table, 0210..0247
  the FILE structures of stdin, stdout, stderr and temp2 (their buffer
  pointers and counts), and from 0250 on unused FILE structures, zero -
  EOFC.
- **Evidence.** Emulator (the triggers).
- **This project.** Reproduced for 0200..0207 and 0250..0377; refused
  for 0210..0247 (the port does not model `libc.a`'s stdio state).
- **Fix idea.** `c & 0177`, or "Unknown character" for any byte from 0200
  on.

### C0-08 A number longer than 64 characters runs over `numbuf`

- **Symptom.** `int x = 0000...0001;` with 80 zeros compiles (the
  digits overwrite `c0`'s member-list state and block level); with 100
  the digits reach stdout's stdio buffer.
- **Mechanism.** `getnum()` (text 0852) stores every character of a
  number into `numbuf[64]` (data 3c5c) without a bound: after it lie
  `memlist`, `nmems`, `structhole`, `blklev` and `mossym`, then from data
  3cba `libc.a`'s buffer of stdout - the `.1` not yet written out. v7
  too.
- **Evidence.** Emulator (80 and 100 zeros).
- **This project.** Reproduced up to 94 characters (the image holds
  those variables); refused beyond, where the original overwrites its own
  pending output.
- **Fix idea.** Stop storing at `numbuf + 63` (only a floating constant
  needs the text).

### C0-09 A long `# line` file name runs over `filename`

- **Symptom.** `# 1 "<70 a's>"` makes every later message start with
  the 64 a's and the name `symbuf` holds at the time
  (`aaa...az:2: z undefined; func. y`). The line marks come from `cpp`,
  with the source's name as `cc` was given it - so a path of 64 characters
  or more, common on a host, is enough: `cc -c
  /tmp/ggg...g/01_floatbas.c` (60 `g`s, 79 characters; the corpus's
  `08_float/01_floatbas.c`, valid C) says `/tmp/ggg...gmain:9: Symbol table
  overflow` and exits with status 1, no object (2026-12-13).
- **Mechanism.** `symbol()`'s `#` case (text 0440) copies the name into
  `filename[64]` (data 0b40) without a bound; after it lie `symbuf`,
  `hshused` and the first entries of `hshtab`. v7 too.
- **Evidence.** Emulator (the trigger; and `cccmp.py files --run -c
  <the 79 characters>`, the emulated original passes run: `same`,
  2026-12-13). Found that day as a failure of `make test`:
  `tests/install/check_install.py` compiled `01_floatbas.c` by its whole
  path, which in a checkout under `/home/<user>/` has more than 63
  characters (since 2026-12-13 it compiles it by its short name).
- **This project.** Reproduced. **Corrected** in the corrected mode since
  step F6 (2026-12-13, decision 19; the rule C0-09, `docs/RULES.md`) - the
  first rule of `c0`: the name stops at its 63rd character, where its 0
  goes, the rest of it read and dropped; messages name the source by those
  63 characters.
- **Fix idea.** Stop at `filename + 63`.
- **Hook** (2026-12-13, [docs/RULES.md](RULES.md)): `rule_c0_09()` in the
  loop that copies the name (`c0rules/`, new with it).
  `tests/rules/check_corrected.py` compiles two triggers in every mode: a
  valid source by a path of 77 characters ("Symbol table overflow" in the
  original mode) and a message after a path of 74.

### C0-10 `conexp()` after a syntax error reads the null tree

- **Symptom.** `struct s { int a : (; };` gives "Expression syntax" and
  then "Field too long": the field's width after the syntax error is a
  value from nowhere.
- **Mechanism.** `conexp()` (text 21ce) returns `t->value` even when
  `tree()` returned 0 (text 21fb: `mov ax,[di+8]`, DI 0): the word at
  data 8, where `crt0` stored the code segment (the far pointers of
  `docs/MUTOS_C_ABI.md` 2.2). Under the emulator that is 0x1000; on the
  hardware wherever the kernel loaded the text. v7 reads address 8 too.
- **Evidence.** Emulator (the trigger).
- **This project.** Reproduced with the emulator's 0x1000 (`c0lib.c`'s
  `c0_init()`); after an error the exit status is 1 either way.
- **Fix idea.** Return 0 for a null tree.

### C0-11 "undefined; func." before the first function

- **Symptom.** `int a[y];` at the start of a file reports `y undefined;
  func. ÿ^A` (the bytes 0377, 001), then "(Warning only)" and "Constant
  required".
- **Mechanism.** `tree()` (text 0e9c..0eb5) prints the name of `funcsym`,
  13 bytes into it; before the first function definition `funcsym` is 0
  and the name is read from data 000d - the high byte of `peeksym` (-1)
  and `line`. v7 too.
- **Evidence.** Emulator (the trigger).
- **This project.** Reproduced.
- **Fix idea.** Print the function's name only when `funcsym` is set.

### C0-12 An enum's size is a stale register

- **Symptom.** `enum e { A }; enum e { B };` gives no message, `static
  enum e { A }; static enum e { B };` gives "e redeclared".
- **Mechanism.** `strdec()` (text 3564) sets `elsize` only from a
  structure's or union's member list; for an enum the register that holds
  it (DI) still has the caller's value, `getkeywords()`'s storage class,
  and that becomes the enum's `ssize` - 0 for none, 13 for `static`.
  "%.8s redeclared" tests `ssize` when the tag gets a second body. v7
  does not set `elsize` for an enum either.
- **Evidence.** Emulator (the triggers).
- **This project.** Reproduced (the port passes `getkeywords()`'s
  storage class in, as the register does).
- **Fix idea.** `elsize = 0` for an enum.

## `cpp`

Read in full on 2026-10-22 for its port (`src/mutos_cpp/`,
`tests/realbin/cppmap.txt`); every entry was run under the emulator with
the trigger given, and the port does the same. v7's `cpp` shares all but
CPP-01 (a fault of the MUTOS compiler's code, not of the source) and the
consequences of the MUTOS deltas in CPP-10 and CPP-11.

### CPP-01 An octal character constant in `#if` reads the wrong address

- **Symptom.** `#if '\101' == 65` is false; `#if '\0' == 0` is false and
  may say "Illegal number" with text from elsewhere in the buffer;
  `#if '\7'` is true. The escapes `\b \t \n \f \r \\` and a plain
  character are right.
- **Mechanism.** `yylex()` (text 215a..21a0): the source is v7's `if
  (inp[2]<='9' && inp[2]>='0') yylval=c=tobinary(inp+2,8);`. The compiled
  code holds `inp` in DX, loads `newp` into DX for the test of the
  closing quote (215a), then reloads only DL with `inp[2]` in the loop
  over the escape table (217e) - and at 218a takes DX as `inp` again. So
  the test `>= '0'` and the conversion read at `(newp & 0xff00) |
  inp[2]`, two bytes on: some byte of the 256-byte page `newp` is in.
- **Evidence.** Emulator (the triggers), fuzzing.
- **This project.** Reproduced (`cpy.c` computes that address).
- **Fix idea.** `tobinary(inp+2, 8)` and test `inp[2]`, as the source
  says.

### CPP-02 After "illegal macro name" nothing is written

- **Symptom.** `#define 1 x` warns "illegal macro name"; every line after
  it is dropped from the output up to the next `#endif` or `#else` (which
  are taken as closing a false conditional - no "If-less endif").
- **Mechanism.** `dodef()` raises `flslvl` to prevent expansion and
  returns from the illegal-name branch (text 0dc2) without lowering it
  again. v7 too.
- **Evidence.** Emulator (`#define 1 x` / `abc` / `#endif` / `def`: only
  `def` is written).
- **This project.** Reproduced.
- **Fix idea.** `--flslvl` before that return.

### CPP-03 Too many options run over their arrays

- **Symptom.** `cpp -P -Ia -Ib -Ic -Id -Ie -If -Ig -Ih x.c` writes `# 1
  "x.c"` lines - `-P` has no effect with eight `-I` options. A 21st `-D`
  is stored in the first `-U` slot, a 21st `-U` in `exfail` (which `main()`
  then clears; the 21st name is "removed" as the empty string at data 0).
- **Mechanism.** `main()` (text 1ce9) accepts an `-I` while `nd <= 8`, so
  `dirs[1..8]`; then `dirs[nd++]="/usr/include"; dirs[nd++]=0;` (text
  1e17) writes `dirs[9]` and `dirs[10]` - which is `pflag` (data 91ce).
  The `-D` and `-U` tests (text 1c7e, 1cc7) are `predef > prespc+NPREDEF`,
  one too late. v7 too.
- **Evidence.** Emulator (eight and seven `-I`).
- **This project.** Reproduced (the image has the variables where the
  original has them).
- **Fix idea.** `nd >= 8`, `>=` in the two tests.

### CPP-04 The yacc stack holds one more than it has

- **Symptom.** An `#if` expression 150 states deep (about 150 nested
  parentheses) works; one deeper gives "yacc stack overflow" - and the
  `#if` is taken as true (CPP-12).
- **Mechanism.** v7 yacc's `yyparse()` (text 2353) tests `++yyps >
  &yys[YYMAXDEPTH]`, so it stores `yys[150]` - the word above the array
  in its frame, the caller's saved SI, which `control()` does not use
  again - and `yyv[150]`, which is libc.a's `errno` (data a518); no
  failed system call comes between the store and its use.
- **Evidence.** Emulator (148 to 152 levels), fuzzing.
- **This project.** Reproduced (`errno` is in the image).
- **Fix idea.** `>=` in the test; a bigger `YYMAXDEPTH`.

### CPP-05 Long actuals run over `subst()`'s frame

- **Symptom.** `#define f(a) [a]` / `f(<520 x's>)` says "f: actuals too
  long" and writes `[xxxxxxxx]` (8 x's); 514 x's give `[xx]`; longer
  actuals crash `cpp`.
- **Mechanism.** `subst()` (text 18e5) copies each token of the actuals
  into `acttxt[512]` and only then compares (18eb): the text runs on over
  `actflg[]`, `actual[]`, `params` and `vp` (bp-0x66 .. bp-6), then the
  saved registers and the return address. The `[xx]`: the actual's end
  pointer is right (the push-back reads an actual from its end), but
  `actflg[0]`, which the text now fills from its 512th byte, is cleared
  after the copy - the push-back stops there. v7 too (without
  `actflg[]`).
- **Evidence.** Emulator (the triggers; a crash with a few hundred bytes
  more), fuzzing.
- **This project.** Reproduced while the text stays below the saved BP
  (the frame is in the image at the original's offsets and address - a
  pointer half overwritten keeps the stack's high byte); refused from
  there.
- **Fix idea.** Stop copying at `acttxt + BUFSIZ`.

### CPP-06 `#include "name` without the closing quote

- **Symptom.** The name is taken with whatever bytes follow it on the
  stack, up to a 0 - "Can't find include file name<garbage>", or a
  different file.
- **Mechanism.** `doincl()` (text 0b5d..0b80) copies the token after
  `"` into `filname[]` and puts the 0 only over a final `"`; the scanner
  ends an unterminated string at the linefeed, so there is none. v7 too.
- **Evidence.** Emulator (the original happened to find a 0 right after
  the name), fuzzing.
- **This project.** Refused (the stack's contents are not modelled).
- **Fix idea.** Terminate the name in either case.

### CPP-07 Long formal names run over `dodef()`'s frame

- **Symptom.** `#define f(<300 a's>,<300 b's>) x` says "(null) redefined"
  and does not define `f`.
- **Mechanism.** `dodef()` (text 0eef..0f17) copies each formal's name
  into `formtxt[512]` without a bound, over `formal[]` and its other
  locals (`np` among them). v7 too.
- **Evidence.** Emulator (the trigger).
- **This project.** Refused.
- **Fix idea.** Check the space left before each copy.

### CPP-08 A long `-D` option runs over `stsym()`'s frame

- **Symptom.** `cpp -DX=<600 y's> x.c` crashes.
- **Mechanism.** `stsym()` (text 1470) copies the option into `buf[512]`
  without a bound. v7 too.
- **Evidence.** Emulator (an invalid instruction after the return).
- **This project.** Refused.
- **Fix idea.** Bound the copy.

### CPP-09 A call's linefeeds pushed below the buffer

- **Symptom.** A macro call with several hundred linefeeds in a comment
  between its actuals, with the right length of body before it, writes
  linefeeds over the bytes below the scanning buffer - `ptrtab` among
  them; the scanner then classifies characters through libc.a's FILE
  structures.
- **Mechanism.** `subst()` pushes the linefeeds no actual took back in
  front of the expansion (text 1a4f..1a66, a MUTOS delta) without the
  `bob()` / `unfill()` check every other push makes; below `pbeg` lie 128
  bytes of `buffer[]`, then `ptrtab`, `slotab`, `fastab`.
- **Evidence.** Emulator (`#define f(a) <318 b's>` / `f(/*<700
  linefeeds>*/)`).
- **This project.** Reproduced as far as the image goes; refused where the
  scan reads libc.a's FILE structures.
- **Fix idea.** `if (bob(p)) {outp=inp=p; p=unfill(p);}` in that loop too.

### CPP-10 A comment's linefeeds in a macro call are written twice

- **Symptom.** After a macro call with a comment of n lines among its
  actuals, every output line is n lines late - `__LINE__` and the
  compiler's messages disagree with the output's lines from there on.
- **Mechanism.** The comment scan (`cotoken()`, text 04c5) writes each
  linefeed of a comment at once and counts it; `subst()` (text 1939)
  then pushes `lineno - maclin` linefeeds back, less those its actuals
  carried - the comment's again.
- **Evidence.** Emulator (`#define f(a) [a]` / `f(/*` / `` / `*/x)` /
  `__LINE__`: the comment's two linefeeds come out twice, and
  `__LINE__`, line 5 of the input, gives `5` on line 7 of the output),
  fuzzing.
- **This project.** Reproduced.
- **Fix idea.** Count only the linefeeds of the actuals' text, or write
  none in the comment while actuals are collected.

### CPP-11 A macro with parameters named without `(`

- **Symptom.** `#define F(a) <a>` / `F x` / `last` writes ` <>` (the `x`
  is lost), warns "F: argument mismatch" - and at the end of the input
  says "F: unterminated macro call" with the place of the last call that
  had `(` (line 0 and no file name if there was none); the exit status
  counts it.
- **Mechanism.** `subst()` sets `plvl = -1` (text 182d) before looking
  for the `(`, and only the `(` branch sets it again; the token read in
  its place is overwritten by the expansion. `refill()` at the end of the
  input (text 0258) takes `plvl != 0` for an open call, `maclin` and
  `macfil` from the last one. v7 too.
- **Evidence.** Emulator (the trigger), fuzzing.
- **This project.** Reproduced.
- **Fix idea.** `plvl = 0` when there is no `(`, and push the token back.

### CPP-12 An `#if` that does not parse is true

- **Symptom.** `#if` with nothing after it, `#if 1 +`, `#define W` /
  `#if W`: "syntax error", and the lines up to `#else` or `#endif` are
  written.
- **Mechanism.** yacc's `yyparse()` returns 1 on an error it cannot
  recover from (cpy.y has no error rules), and `control()` (text 12dc)
  takes 1 as true. v7 too.
- **Evidence.** Emulator (the triggers), fuzzing.
- **This project.** Reproduced.
- **Fix idea.** Take the error as false (`yynerrs`).

### CPP-13 The token after an object-like macro's name is dropped

- **Symptom.** `#define X+1` defines `X` as `1`, `#define Y"s"` as
  nothing.
- **Mechanism.** `dodef()` (text 0e22..0e3f) reads the token after the
  name to see whether it is `(` or a linefeed, and starts the body after
  it whatever it is - meant for the blank. v7 too.
- **Evidence.** Emulator (the triggers).
- **This project.** Reproduced.
- **Fix idea.** Start the body at that token unless it is a blank.

### CPP-14 A missing include file is reported one line late

- **Symptom.** `#include <nosuch.h>` on line 1 gives `a.c: 2: Can't
  find include file nosuch.h`; on line 3, `4:`.
- **Mechanism.** The `#include` line's linefeed is counted before
  `doincl()` looks for the file; when no directory has it, `doincl()`
  (text 0c99..0ca2, the call to `pperror()` at 0bd7) reports with
  `lineno[ifno]` as it is. v7's source steps it back for its other
  messages after a line (`missing )`, `redefined`). v7 too.
- **Evidence.** Emulator (both triggers; found 2026-10-25 while checking
  the headers in the MUTOS root).
- **This project.** Reproduced.
- **Fix idea.** `--lineno[ifno]` around the message, as `dodef()` does
  for `redefined`.

## `ld`

Read in full on 2026-10-22 for its port (`src/mutos_ld/`,
`tests/realbin/ldmap.txt`); every entry with a trigger was run under the
emulator - most are cases of `tests/realbin/ldcmp.py cases` -, and the
port does the same. All but LD-04 and LD-08 (the MUTOS deltas
`bytrel()` and the six bytes of "jmp $") are v7's own. LD-09 to LD-11
were found on 2026-11-09, with step F2 of the plan. Not bugs: `-r` and
`-d` refused ("-r and -d flags not supported", exit status 4) - a limit,
which `mutos_ld` lifts as an extension -, and `-n` making a 0411 output
like `-i`.

### LD-01 A long `-l` name runs over the strings after it

- **Symptom.** `ld x.o -lqqqqqqqqqqqqqq` (14 characters, no such library)
  says `ld:/usr/lib/libqqqqqqqqqqqqqq.a: ` and nothing more; with 30
  characters the message is `qqqqqqqqqqqqqq.a`, the tail of the name.
  Longer names reach the formats `error()` prints with (`%s`, `(%.14s)`,
  `: `, `%s\n`) and the later messages; from 124 characters libc.a's
  stdio structures. The strings stay changed for the rest of the run,
  also when the library is found.
- **Mechanism.** `getfile()` (text 1aad..1afe) writes `-lX`'s `X` into
  the 28-byte string `/usr/lib/libxxxxxxxxxxxxxxx` (data 0260) from its
  13th byte on, then `.a` and a 0 - no length check. With 14 characters
  the 0 lands on `cannot open` (data 027c), the message `error()` then
  prints.
- **Evidence.** Emulator (`ldcmp.py cases`: `-l of 12 characters` to
  `-l of 100 characters`, `-l overwriting the formats`).
- **This project.** Reproduced (the strings are in the image); a write
  into libc.a's data refused.
- **Fix idea.** A buffer of its own, or "name too long" past 13.

### LD-02 More than 256 archive entries run past `liblist[]`

- **Symptom.** A link that takes more than about 250 members from
  archives - or names `-lc` 300 times - stops with `ld:crt0.o: internal
  error: symbol not found` (exit status 4).
- **Mechanism.** Each member pass 1 loads and each archive's end mark
  takes one of `liblist[256]`'s entries (`step()`, text 0886..08a0 and
  08dc..08f1; `load1arg()`, 07ab), with no check; the 257th is written over
  `cursym` (data 2e3c), the next ones over `symtab[]` from its first
  entry - a symbol's name becomes 0xff bytes and pass 2 cannot find it.
- **Evidence.** Emulator (`ldcmp.py cases`: `300 members from a table`,
  `300 members by a scan`, `-lc 300 times`; 250 members link).
- **This project.** Reproduced (`liblist[]` and what follows are in the
  image).
- **Fix idea.** Check `libp` against `&liblist[NROUT]`.

### LD-03 `ldrand()` reads a type through a null pointer

- **Symptom.** None seen: for every table-of-contents name not in the
  symbol table, the "type" compared with EXTERN+UNDEF is the word at data
  0008 - `crt0`'s code segment of the system-call far pointer -, so the
  member is skipped as it should be unless the code segment is 0x0020.
- **Mechanism.** `ldrand()` (text 093a..0945): `slookup()` returns a hash
  slot, never 0, so v7's test `(pp = slookup(...)) == 0` never fires and
  `sp = *pp` is 0 for an unknown name; `sp->stype` is read at address 8.
- **Evidence.** Code reading (under the emulator the word is 0x1000).
- **This project.** Reproduced (the image's crt0 word 8 is the emulator's
  0x1000).
- **Fix idea.** `if (*pp == 0) continue;`.

### LD-04 An undefined external does not complete a byte-shifted word

- **Symptom.** For data `.byte 0` / `.word d` / `.word und` (`d` defined,
  `und` undefined - both words byte-shifted), the carry out of `d`'s low
  byte is not added to `d`'s high byte but to `und`'s: data words `ff00
  0000 0000` with relocation `8004 8008 0000` give `00 05 00 00 01 00`
  where `00 05 01 ...` is meant (`d` = data 6). Only with an undefined
  symbol, so the link fails anyway (`Undefined:`, exit status 1, the
  output not executable).
- **Mechanism.** `load2td()` (text 1478..14b2) sends every word through
  `bytrel()` but one with a relocation to an undefined external.
  `bytrel()` completes a byte-shifted word (its high byte is the next
  word's low byte) on its next call - here the word after.
- **Evidence.** Emulator (`ldcmp.py cases`: `byte-shifted before an
  undefined`).
- **This project.** Reproduced; under `-r` (the extension) the word goes
  through `bytrel()` and is completed.
- **Fix idea.** `t = bytrel(t, 0, r, creloc)` there too.

### LD-05 "Entry point not in text" leaves a stale entry word

- **Symptom.** `ld -e _fdat x.o` (`_fdat` a data symbol) says `ld:Entry
  point not in text` (exit status 1) and writes the header with the
  entry word of the last input's header (`x.o`'s 0x1234 in the case).
- **Mechanism.** `setupout()` (text 0f60..0f6e) reports and does not set
  `filhdr.entry`; the header is still the last one `readhdr()` read.
- **Evidence.** Emulator (`ldcmp.py cases`: `-e not text, an entry
  word`).
- **This project.** Reproduced.
- **Fix idea.** `filhdr.entry = 0` there.

### LD-06 A warning clears an earlier error

- **Symptom.** `ld x.o y.o p.a -lt`, with `p.a` holding a member without
  relocation bits and `libt.a` an out-of-date table of contents: `ld:p.a(nr.o):
  No relocation bits`, `/lib/libt.a(__.SYMDEF): out of date (warning)`,
  exit status 0 and the output made executable; without `-lt` exit
  status 1. Any level-1 error of pass 1 (an overflow, "No relocation
  bits") is cleared by a later warning; the warning is printed without
  the `ld:` an error after a warning gets again.
- **Mechanism.** `error()` (text 1ed1) ends with `errlev = n` - also for
  the warning's n = 0.
- **Evidence.** Emulator (`ldcmp.py cases`: `a warning clears an error`).
- **This project.** Reproduced; corrected in the corrected mode (`-F`,
  `MUTOS_MODE=corrected`; step F2, 2026-11-09): `errlev` is raised, never
  lowered - the case above ends with exit status 1 and the output not
  executable, its bytes the same. A message after such a warning no longer
  starts with `ld:` (`error()` writes it only while `errlev` is 0), as a
  message after an error never does.
- **Fix idea.** Raise `errlev`, never lower it.
- **Hook** (2026-11-08, [docs/RULES.md](RULES.md)): `rule_ld_06()`, at the
  level set; diagnostic with step F0, active since step F2.
  `tests/rules/check_accounting.py` links the case above in every mode,
  `tests/rules/check_corrected.py` five triggers.

### LD-07 Objects of 32K or more of text or data

- **Symptom.** An object whose text (or data) is 32,768 bytes or more
  cannot be linked: under the emulator `ld:big.o: Local symbol botch`
  (exit status 4) for a 32K text with one external reference.
- **Mechanism.** `load2()` (text 114e..1168) adds `tsize` and `dsize`
  sign-extended to the long position of the symbol table (`load1()` adds
  them as a 16-bit sum, zero-extended); from 0x8000 the position is 64K
  too small - negative for a file of its own -, and the data's relocation
  likewise (`loc + tsize + dsize/2`, text 12fd). What is read there
  depends on the kernel: v7's `seek()` takes a negative offset and the
  read after it fails; the emulator refuses the seek and reads on from
  where the file was.
- **Evidence.** Emulator (`ldcmp.py cases`: `text 32K`), code reading.
- **This project.** Refused (an `lseek()` to a negative offset).
- **Fix idea.** Unsigned sizes in `load2()`.

### LD-08 A text of 65,530 bytes or more wraps

- **Symptom.** An object of 65,530 bytes of text links without a message
  (exit status 0, the output executable) and the header says text 0;
  65,528 bytes give 65,534.
- **Mechanism.** `middle()` (text 0cdd) adds the six bytes of "jmp $"
  that `finishout()` writes to `tsize` without `add()`'s check.
- **Evidence.** Emulator (`ldcmp.py cases`: `text 65530 (6 bytes wrap)`).
- **This project.** Reproduced; corrected in the corrected mode (`-F`,
  `MUTOS_MODE=corrected`; step F2, 2026-11-09): the six bytes are added by
  `add()`, which says `ld:text overflow` at level 1 - the case above ends
  with exit status 1 and the output not executable, its bytes the same
  (the header still says the wrapped size, as after an overflow of pass
  1). With `-i` or `-n` a text of 65,468 to 65,529 bytes wraps in the
  rounding after it - LD-09, corrected with it.
- **Fix idea.** `tsize = add(tsize, 6, "text overflow")`.
- **Hook** (2026-11-08, [docs/RULES.md](RULES.md)): `rule_ld_08()`, where
  the six bytes are added; diagnostic with step F0, active since step F2
  (`middle()` hands it `add()`). `tests/rules/check_accounting.py` links
  the case above in every mode, `tests/rules/check_corrected.py` five
  triggers.

### LD-09 `-i` and `-n` round a text of 65,468 bytes or more to 0

- **Symptom.** `ld -i big.o` with 65,528 bytes of text, or `ld -n a.o b.o
  c.o` with 30,000, 30,000 and 5,468, links without a message (exit status
  0, the output executable), and the header says text 0: the text was
  rounded to 65,536. The text and its padding are written all the same.
  Without `-i` and `-n` the same links are right (65,534 and 65,474).
- **Mechanism.** `middle()` (text 0cf6..0d01, after LD-08's six bytes at
  0cdd) rounds `tsize` up to 64 bytes for `-i` and `-n` (`(tsize + 077) &
  ~077`; `-n` sets `iflag` too) without `add()`'s check; from 65,473
  (65,467 before the six bytes, 65,468 since the objects' texts are even)
  the sum passes 65,535. v7's own line (its `nflag` and `iflag`).
- **Evidence.** Emulator (`ldcmp.py cases`: `text 65528 -i (the rounding
  wraps)`, `texts of 65468 -n (the rounding wraps)`; found 2026-11-09 while
  measuring LD-08's limits: 65,466 bytes with `-i` give 65,472).
- **This project.** Reproduced; corrected in the corrected mode (`-F`,
  `MUTOS_MODE=corrected`; step F2, 2026-11-09): the 077 of the rounding is
  added by `add()`, which says `ld:text overflow` at level 1 - the two
  cases above end with exit status 1 and the output not executable, their
  bytes the same.
- **Fix idea.** `tsize = add(tsize, 077, "text overflow") & ~077`.
- **Hook** (2026-11-09, [docs/RULES.md](RULES.md)): `rule_ld_09()`, where
  the text is rounded (`middle()` hands it `add()`, as to LD-08's).
  `tests/rules/check_accounting.py` links `ld -i` with 65,528 bytes in
  every mode, `tests/rules/check_corrected.py` three triggers.

### LD-10 `-D` without `-i` pads the data by the text's size too little

- **Symptom.** `ld -D 40 foo.o main.o` (`foo.o` with 4 bytes of data and
  a data symbol `_fdat`) says `_fdat: ld:foo.o: Multiply defined` (exit
  status 1); `ld main.o foo.o -D 4000` links without a message (exit
  status 0, the output executable) and the output is 14 bytes - the
  text's size - shorter than its header says (data 4,000). With `-i` both
  are right.
- **Mechanism.** Pass 1 takes `-D`'s number as the size of the data so
  far (`main()`, text 031e..0344: `dsize = num`); pass 2 (`endload()`,
  text 0540..0568) pads with zero words while `dorigin < num` - but
  `dorigin` is the address of the next data byte, which starts at the end
  of the text without `-i` (`middle()`, text 0d05: `dorigin = tsize`). So
  pass 2 writes `tsize` bytes fewer than pass 1 counted; the data of the
  objects after `-D` is written that much early, and their data symbols,
  defined in pass 1 at the right place, no longer match what pass 2
  computes ("Multiply defined"). v7's own code; its manual and MUTOS's
  (`ld(1)`: the number "sets the size of the data segment") mean the
  size.
- **Evidence.** Emulator (`ldcmp.py cases`: `-D` - the original's
  "Multiply defined" -, `-D after the files`, `-D -i`); found 2026-11-09
  when step F2's test of how a link must end (an executable as long as its
  header says, `tests/rules/check_corrected.py`) was tried on `ldfuzz.py`'s
  links (`ld z.a -D 4000`).
- **This project.** Reproduced. **Corrected** in the corrected mode since
  step F6 (2026-12-13, decision 19; the rule LD-10, `docs/RULES.md`): pass
  2 pads until the data so far - `dorigin` less the data's origin, as
  `middle()` set it - reaches the number, compared unsigned; the data after
  `-D` and its symbols are where pass 1 put them, and the output is as long
  as its header says.
- **Fix idea.** Pad while `dorigin` is below the data's origin plus the
  number (`iflag ? 0 : tsize`, as `middle()` set it).
- **Hook** (2026-12-13, [docs/RULES.md](RULES.md)): `rule_ld_10()`, which
  gives `endload()` the end of the pad (in the original mode worked out the
  original's way). `tests/rules/check_corrected.py` links three triggers,
  `tests/rules/check_accounting.py` one; the rule log's `bytes=1` says that
  the output's bytes change.

### LD-11 An object that ends where one of its parts begins

- **Symptom.** `ld foo.o h.o`, `h.o` the 16 bytes of a header that names 2
  bytes of text, 4 of data and a symbol, links without a message (exit
  status 0, the output executable); `h.o` adds nothing but its sizes and
  its file name to the symbols - its 6 bytes of text and data, which the
  header counts, are missing from the output, and so is its symbol `_h`.
  Cut anywhere inside a part, the object gives `Premature EOF` (exit
  status 4; `ldcmp.py cases`: `short object`, `short symbols`) - but for a
  cut inside the part's first word: `dseek()` counts in words, and a last
  odd byte is not one.
- **Mechanism.** `dseek()` (text 188a) reads the block of the position
  asked for; when the file ends at or before that position the read gives
  no word for it, and `dseek()` sets the stream's size to 0 (`if
  ((sp->nibuf = p->nibuf - o) <= 0) sp->size = 0`) - the loops of `load1()`,
  `load2()` and `load2td()` then read nothing. `get()` says "Premature EOF"
  only when a stream runs out after it began. v7's own code.
- **Evidence.** Emulator (`ldcmp.py cases`: `an object of its header
  only`); found 2026-11-09 by the same test as LD-10, on a damaged
  object of `ldfuzz.py --mutate 0.5` (seed 3).
- **This project.** Reproduced. **Corrected** in the corrected mode since
  step F6 (2026-12-13, decision 19; the rule LD-11, `docs/RULES.md`):
  `readhdr()` compares where each part of a size other than 0 starts - at
  the places `load2()` reads them, the relocation only where the header
  does not say there is none - with the file's length in words; one that
  starts at or past the end is "Premature EOF", as a part cut short is
  (error level 2, exit status 4, no output left). So is an archive member
  of that kind at the archive's end, needed or not, as a member cut inside
  its symbols already was.
- **Fix idea.** Compare the sizes in the header with the file's length
  (`fstat()`) in `readhdr()`, or let `dseek()` report a part it cannot
  reach. (`dseek()` may not report it itself: `ld` finds the end of an
  archive, and a file without a word, that way.)
- **Hook** (2026-12-13, [docs/RULES.md](RULES.md)): `rule_ld_11()` in
  `readhdr()`, once the header is read. `tests/rules/check_corrected.py`
  links four triggers, `tests/rules/check_accounting.py` one.

## `cc`

Read in full on 2026-10-24 for its port (`src/mutos_cc/ccport/`,
`tests/realbin/ccmap.txt`); every entry was run under the emulator with
`fork` and `exece` faked - each is a case of `tests/realbin/cccmp.py
cases` -, and the port does the same. CC-01, CC-02, CC-04 and CC-06 are
v7's own (`v7/cc/cc.c` has the same code); CC-03 and CC-05 come with the
MUTOS deltas (`-K`, the new `-o`). CC-07 is v7's too, met only on a host.

Not a bug (decided 2026-12-13, out of "Suspect"): `-o` with a `.c` or `.o`
name, or with a name that starts with `-`. That is the MUTOS delta that
replaced v7's refusal ("Would overwrite", exit status 8): the name is read
again as an argument, and the program is named after the first object that
follows, without its suffix and directory - `cc -o hello.c` compiles
`hello.c` into the program `hello`, `cc -o hello.c x.o` links `-o hello
hello.o x.o`. It is Robotron's own code (`main()`, text 0145..01a3, and
0479..04af) and consistent; nothing is overwritten. `mutos_cc(1)` says
where it surprises: with `-c` (or `-S`, `-P`, `-E`) nothing is linked, so
such a name names no file - `cc -c -o obj/x.o x.c` writes `x.o` into the
current directory and ends with exit status 0 -, and `cc -o dir/p.o x.o`
links the program `p` in the current directory. Traced under the emulator
on 2026-10-20, read in the binary for the port on 2026-10-24; `mutos_cc`
does the same in both modes.

### CC-01 A source's name runs past `ts[]` or its `malloc()` block

- **Symptom.** Sources with long paths make `ld` get a wrong name: nine
  sources of 99 characters, one of 29, one of 69 (`pp...p/a.c`) and then
  `qq...q/b.c` (64 characters) link `ld -X /lib/crt0.o a.o ! -lc` - `!`
  where `b.o` belongs. With more of them `malloc()`'s list of blocks is
  broken; under the emulator `cc` then follows a pointer made of two
  characters of a name.
- **Mechanism.** `copy()` (text 0eb2) copies a name - `setsuf()` copies
  every source's whole path, once for the object list and once for each
  `as` call - to `tsp` and only then checks `tsa + 1000 < tsp`, for a
  buffer of 1050 bytes: `ts[]` (data 22e8) or a block from `malloc()`. A
  name of 50 characters or more that starts near the end runs past it -
  out of `ts[]` into `av[]` (2702, then `clist[]` at 2766), where the
  next pass's arguments overwrite it; out of a block into the header word
  of the block after it, which `malloc()` (text 189c) then follows.
- **Evidence.** Emulator (`cccmp.py cases`: `ts[] full at tsa + 1000, a
  name into av[]`, `ts[] full, a name into clist[] (refused)`, `malloc()
  blocks, one overrun (refused)`).
- **This project.** Reproduced in `ts[]`, `av[]` and the blocks; refused
  where a pointer leads past the break (memory the original has not
  allocated: what MUTOS has there is not known). **Corrected** in the
  corrected mode since step F6 (2026-12-13, decision 19; the rule CC-01,
  `docs/RULES.md`) - on a host, long paths are common: a name that would
  not fit into what is left of its buffer, its 0 included, gets a new block
  before the copy (1050 bytes as the original's, or the name's length if it
  is longer); the check after the copy stays the original's, so that `cc`
  takes its blocks as the original does wherever no name runs past one.
- **Fix idea.** Check before the copy (`if (tsp + strlen(as) + 1 > tsa +
  CHSPACE + 50)`), or `malloc()` each name.
- **Hook** (2026-12-13, [docs/RULES.md](RULES.md)): `rule_cc_01()` at the
  start of `copy()` - `cc`'s first rule, with `ccrules/` and its mode, found
  before the original's `main()` reads the arguments.
  `tests/rules/check_corrected.py` runs two triggers in every mode, the
  passes stand-ins that write the names they get.

### CC-02 `-P` and `-E` fill `ptemp[]` without a check

- **Symptom.** `cc` with 101 `-P` options runs `cpp a.c a.i` with 104
  arguments more - the `-P`s, then words of `main()`'s frame and of the
  arguments area as pointers: strings of crt0's code (`ëþëþ`), `a.o`,
  `g`. A 102nd `-P` is written into the arguments area.
- **Mechanism.** `main()` (text 01b4..01d1) stores `-P` and `-E` into
  `ptemp[100]` (bp-d4) without the check the `-D`, `-I`, `-U`, `-C` case
  has (`Too many DIUC options`, text 0248). The 101st store lands on
  `pv` itself (bp-0c, the word after `ptemp[]`), so `pv` becomes the
  argument's address plus 2 and the next ones go wherever that is. The
  loop that copies `ptemp[]` into `cpp`'s `av[]` (text 07bd) runs up to
  that `pv`: with 101 `-P` 221 words, past `av[]` over `clist[]` and
  into `llist[]`; from about 150 `-P` on over the flags after it into
  libc.a's stdout buffer.
- **Evidence.** Emulator (`cccmp.py cases`: `100 -P`, `101 -P`, `102
  -P`; `cccmp.py files` with 150 and 300).
- **This project.** Reproduced (`main()`'s frame and the arguments are
  in the image); refused where the copy reaches libc.a's buffers.
- **Fix idea.** The `-D` case's check for `-P` and `-E` too.

### CC-03 A long `-K` runs over the passes' paths

- **Symptom.** `cc -K123456789 a.c` runs `cpp`, then tries `c0` under the
  empty name and says `Can't find ` (exit status 1); `-Kxxxxxxxxxxxx`
  says `Can't find xxx`.
- **Mechanism.** `-K` (text 01d8) appends its argument to `kopt[10]`
  (data 1f68, `"s"`) with `strcat(kopt + 1, ...)` - no length check. The
  string's 0 lands on `pass0[]` (1f72) from 9 characters on; longer ones
  run on over `pass1[]`, `pass2[]`, `passp[]`, `passa[]` and the strings
  after them.
- **Evidence.** Emulator (`cccmp.py cases`: `-K into pass0`, `-K into
  pass1`, `-K over the strings`).
- **This project.** Reproduced.
- **Fix idea.** Refuse a `-K` of more than 8 characters.

### CC-04 A long `-B` prefix runs over the next path

- **Symptom.** `cc -B<25 characters> -t2 -O a.c` runs `cpp` as
  `bbbbbc2` - `Can't find bbbbbc2`, exit status 1 - although `-t2`
  replaces only `c2`.
- **Mechanism.** `main()`'s loop over `chpass` (text 04f4..05bb) builds
  each replaced pass with `strcpy(passN, npassname)` and `strcat(passN,
  "cN")` into arrays of 20 bytes (data 1f72, 1f86, 1f9a, 1fae, 1fc2): a
  prefix of more than 17 characters runs into the next array - `pass2[]`
  into `passp[]`, `passp[]` into the `as` path `passa[]`.
- **Evidence.** Emulator (`cccmp.py cases`: `-B long`, `-B into pass1`,
  `-B long -t1`).
- **This project.** Reproduced.
- **Fix idea.** Longer arrays, or "prefix too long".

### CC-05 `-o` before an option, and no object after it

- **Symptom.** `cc -o -x prog` (`prog` an object without the `.o`
  suffix) links `ld -X /lib/crt0.o -o "" -x prog -lc`: `ld:cannot create
  output`, exit status 4.
- **Mechanism.** `-o` (text 0145..01a3) reads its name again as an
  argument when it is a `.c` or `.o` name or starts with `-`, and sets
  `outfile` to -1 until an object comes (`x.o`, or `x.c`'s `x.o`); its
  name without the suffix becomes the output's (see this section's
  introduction). Without one `outfile` stays -1, and `ld` gets the
  string at address ffff - under the emulator a 0 above the argument
  strings; on the hardware whatever the top byte of the segment is.
- **Evidence.** Emulator (`cccmp.py cases`: `-o -lm`, `-o never
  resolved, a library`).
- **This project.** Reproduced as under the emulator (the image has the
  emulator's layout of the arguments).
- **Fix idea.** A usage message when no object follows (a `.c` or `.o`
  name itself is meant: this section's introduction).

### CC-06 With `-P`, copies of a null pointer

- **Symptom.** None visible: `cc -P a.c` makes the temporary names
  `tmp1`, `tmp2`, `tmp3` (and `tmp5` with `-O`) from the bytes at
  address 0 - crt0's first instruction, `e9 7d` - and writes their `'1'`,
  `'2'`, ... six bytes after each such string's end, into `ts[]`. None
  of them is used.
- **Mechanism.** `tmp0` is made only without `-P` (text 05d8), but
  `copy(tmp0)` (text 067c..06b1) runs in any case.
- **Evidence.** Code reading; emulator (`cccmp.py cases`: `-P a.c`, the
  same names in `ts[]`).
- **This project.** Reproduced (the text is in the image, read only).
- **Fix idea.** Make the copies only when `tmp0` is set.

### CC-07 A source's name of more than 14 characters is not a source

- **Symptom.** `cc -c a_rather_long_name.c` does nothing and ends with exit
  status 0; `cc a_rather_long_name.c` passes the file to `ld` as an object:
  `ld:a_rather_long_name.c: Bad format`, exit status 4. So for a `.s` name
  (a `.o` name goes to `ld` either way). A directory part of any length does
  not count.
- **Mechanism.** `getsuf()` (text 0d54) gives a suffix only for a last
  component of 3 to 14 characters - `DIRSIZ`, the longest MUTOS file name;
  every other argument is passed on to `ld`. v7's own code (`v7/cc/cc.c`,
  `getsuf()`). On MUTOS the kernel cuts a longer name to 14 characters when
  it is opened, so the case arises on a host, whose file system keeps the
  whole name.
- **Evidence.** Emulator (`cccmp.py files -c a_rather_long_name.c`: no
  pass run, exit status 0; `cccmp.py files a_rather_long_name.c`: the name
  given to `ld`, the port the same - 2026-12-13); code reading.
- **This project.** Reproduced until 2026-12-13; since step F6 (decision
  19) refused in both modes, as `mutos_make` refuses a path component of
  more than 14 characters (MK-12): a name that ends in `.c` or `.s` with
  more than 14 characters after its last `/` - one that would be a source
  if it were shorter - ends `mutos_cc` in `getsuf()` (exit status 2, "a
  source's name of more than 14 characters after its last '/' (MUTOS cuts
  it: CC-07)"), wherever it stands: a source, `-o`'s name. Other long names
  - an object, a library, a program's name - are passed on as before.
- **Fix idea.** Say that the name is too long, or cut its last component
  at 14 characters before `getsuf()`, as the kernel does.

## `c2`

Read in full on 2026-10-25 for its port (`src/mutos_cc/c2port/`,
`tests/realbin/c2map.txt`, `c2dis.py`); every entry was run under the
emulator - each is a case of `tests/realbin/c2cmp.py cases` -, and the
port does the same. None needs input that `c1` writes: `c1` puts no label
alone on a line, no `test` without a comma, no `lea` into memory, no
operand of 32 characters (C2-03 needs a long name, C2-06 a jump to a label
that is not defined). C2-03, C2-06, C2-07 and the empty destination of
C2-01 are v7's own (`v7/cc/c20.c`, `c21.c` have the same code; what C2-06
hits is the MUTOS layout's); C2-01's constants, C2-02, C2-04 and C2-05
come with the MUTOS deltas.

### C2-01 A destination equal to a constant, or empty, loops for ever

- **Symptom.** `mov ax,*5.` / `mov *5.,bx` - an immediate as a
  destination -, or an instruction without operands (`mov` alone on its
  line) where a register's entry is empty, and `c2` never ends. A source
  operand of exactly 32 characters gets there too (C2-03).
- **Mechanism.** `dest()` (text 1b96) forgets every register that holds
  the destination: as long as `findrand()` (text 1cb2) finds the
  destination among `regs[]`, it clears the entry found. v7's
  `findrand()` searched the six registers' entries and returned the
  index; the MUTOS one searches all twelve - the registers' contents and,
  in `regs[6..11]`, their constants - and returns the index modulo 6, the
  register's number (what `repladdr()` wants). So a match on a constant
  clears the register's other entry, never the matching one, and the loop
  finds it again. An empty destination matches an empty entry, and
  clearing an empty entry leaves it empty - v7's loop does the same.
- **Evidence.** Emulator (`c2cmp.py cases`: `C2-01: a destination equal
  to a register's constant`, `C2-01: an instruction without operands`,
  `C2-03: a source operand of 32 characters`, `an operand of 32
  characters`); the emulator stops the original inside the loop.
  Differential fuzzing: 24 of 500 damaged cases (seed 3) ran into it.
- **This project.** Refused: the port stops when the entry it just
  cleared still matches.
- **Fix idea.** Clear `regs[j]` itself, the entry that matched, and skip
  an empty destination.

### C2-02 "mov/push converted to push" is never counted

- **Symptom.** `c2 -` reports `0 mov/push converted to push` whatever it
  converted: on `mov ax,*4.(bp)` / `mov dx,ax` / `push dx`, which becomes
  `push *4.(bp)`, it says `2 redundant moves` and `0 mov/push converted to
  push`.
- **Mechanism.** `pushopt()` (text 2362) turns `mov r,x` / `push r` into
  `push x` and increments `redunm` (data 07dc), the counter of redundant
  moves; `npush` (07f8), the counter `main()` prints for the conversion,
  is never incremented.
- **Evidence.** Emulator (`c2cmp.py cases`: `C2-02: mov/push not
  counted`).
- **This project.** Reproduced.
- **Fix idea.** Increment `npush` there.

### C2-03 Fixed buffers filled without a check

- **Symptom.** With a source operand of 31 characters, `mov ax,_zz...z` /
  `mov bx,ax` / `mov cx,_zz...z` / `add dx,cx` / `mov si,ax` is
  optimized to three lines; with 33 or more nothing changes. At exactly 32
  `c2` never ends (C2-01). Longer operands overwrite the opcode hash
  table - a destination from 160 characters on, a source from 192 - and,
  through `repladdr()`, from about 220 characters the first nodes: later
  lines are read as other instructions or through pointers made of
  characters, or `oplook()` goes round the table for ever.
- **Mechanism.** `dualop()` (text 1c6a) copies the destination into
  `regs[13]` (data 09ac) and then the source into `regs[12]` (098c), 32
  bytes each, without a check: a source of 32 characters puts its 0 on
  `regs[13][0]` - an empty destination -, a longer one its tail, so that
  the destination looks like a name and nothing about the register is
  kept. A destination runs over the 32 unused bytes at 09cc, `conloc`,
  `conval`, `ccloc` and into `ophash[]` at 0a4c; `oplook()` (text 081a)
  then follows those words as pointers to the opcode table. `oplook()`
  copies the first token into `tmpop[32]` (0eee), over `labhash[]`
  (0f0e), which `refcount()` fills anew before it is read; `repladdr()`
  (text 1dee) copies the operands into `rt1[50]` (100c) and `rt2[50]`
  (103e), over libc.a's one-byte buffers (1070), `_doprnt()`'s work area
  (1084) and, from 1120, the heap - the nodes.
- **Evidence.** Emulator (`c2cmp.py cases`: `a first token of 30 .. 40
  characters`, `an operand of 31 .. 100 characters`); differential
  fuzzing with operands of up to 480 characters (500 damaged cases, seed
  3: 49 refused by the port, 26 where the original never ends).
- **This project.** Reproduced - the whole data segment and the heap are
  in the image; refused where `oplook()` follows a pointer made of text
  past the break (what MUTOS has there is not known; the emulator gives
  zeros).
- **Fix idea.** Bounded copies, and "operand too long" for the rest.

### C2-04 A `test` without a comma is removed

- **Symptom.** `mov ax,bx` / `test ax` / `beq L1` becomes `mov ax,bx` /
  `je L1` - the branch then tests the flags of whatever came before -,
  and `c2 -` counts `1 redundant tst's`.
- **Mechanism.** `rmove()`'s `test` case (text 0fb8, jump table 1441)
  removes a `test` whose operand equals `ccloc`, the place the flags were
  last set from. v7's `setcc()` filled `ccloc`; the MUTOS `c2` has no
  `setcc()`, `ccloc` (0a2c) is only ever cleared, so only an empty operand
  matches - and `dualop()` leaves the second operand of `test ax` empty.
- **Evidence.** Emulator (`c2cmp.py cases`: `C2-04: test without a
  comma`).
- **This project.** Reproduced.
- **Fix idea.** Leave a `test` with an empty operand alone (or set
  `ccloc` as v7 did).

### C2-05 `lea` into memory clears `regs[-1]`

- **Symptom.** `c2 -` on `mov ax,*1.` / `jmp L1` / `L3:inc bx` /
  `L1:cmp ax,*1.` / `beq L9` / `lea _x,(si)` / `L9:inc cx` / `jmp L3`
  reports `0 redundant jumps`; with `lea bx,(si)` it reports 1 - the
  same jump was redirected in both. `lea _x,(si)` itself becomes `mov
  _x,si`.
- **Mechanism.** `rmove()` turns `lea d,(r)` (`r` one of di, si, bp, bx)
  into `mov d,r` and then forgets the destination register:
  `regs[isreg(d)][0] = 0` and the same for `regs[isreg(d) + 6]`. For a
  destination that is no register `isreg()` is -1: `regs[-1]` is data
  07ec, the low byte of `nredunj`, the "redundant jumps" counter; and
  `regs[5]`, cx, is forgotten.
- **Evidence.** Emulator (`c2cmp.py cases`: `C2-05: lea into memory`,
  `C2-05: lea into a register`).
- **This project.** Reproduced.
- **Fix idea.** Forget a register only when `isreg()` found one.

### C2-06 A jump to an undefined label changes `br`

- **Symptom.** `br L5` / `inc ax` / `L5:br L99` (no `L99:`), then after a
  `.globl` `br L5` / `inc ax` / `L5:` - the second `br L5` is written `je
  L5`, a conditional branch; every `br` read after that point is one.
- **Mechanism.** A branch to a label that is not defined keeps a null
  `ref`. `iterate()` (text 0a7a) redirects a branch whose label is
  followed by a `br` to that `br`'s target and increments the target
  label's `refc` - for an undefined target the `refc` of the "node" at
  address 0, the word at data 000c: `optab[0]`'s opcode, `br`'s JBR (1),
  which becomes CBR (2) - each further such redirection adds one.
  `oplook()` reads the opcode from `optab[]` at each line, so from then
  on `br` is CBR with condition 0, `beq` (`shortbr()` writes `je` for a
  short one). v7's `iterate()` has the same increment; on the PDP-11 it
  hit whatever v7's `c2` had at address 0. The other use of a null `ref`
  only reads: for a conditional branch before a `br`, `iterate()` goes
  back from it through crt0's word 4.
- **Evidence.** Emulator (`c2cmp.py cases`: `C2-06: a jump to an
  undefined label`, `C2-06: an empty line between`, `C2-06: a branch to
  code`).
- **This project.** Reproduced: the image holds crt0's words and
  `optab[]` at their addresses.
- **Fix idea.** Test `rp->ref` before the increment.

### C2-07 An empty line is taken for the list's head

- **Symptom.** `L13:` alone on a line, then `jmp L13`, gives `j L20000`
  and no label `L20000` - the assembler or `ld` then fails. With two
  such labels (`L10:` / `L13:` / `jmp L13`) `c2` never ends.
- **Mechanism.** `getline()` (text 04e6) returns a label at its `:`; the
  rest of the line, here only the linefeed, is read as a line of its own
  - an empty line, a node with op 0 and no code, as the list's head
  `first` (data 07c6) has. (The MUTOS `getline()` drops an empty line
  after a line, not after a label.) `xjump()` (text 0c3c) goes back from
  a jump and from its target as long as `equop()` (text 19d2) finds the
  nodes equal: the empty line before `jmp L13` equals `first` before
  `L13:`. So `insertl()` puts a new label `L20000` before `first` - its
  links into crt0's words at address 0 - and the empty line becomes `br
  L20000`; `output()` starts after `first` and never writes the label.
  With two labels the steps leave the list in a circle, and `iterate()`
  deletes the code after a branch for ever.
- **Evidence.** Emulator (`c2cmp.py cases`: `C2-07: an empty line taken
  for the head`, `C2-07: endless`).
- **This project.** Reproduced; refused where `iterate()` would delete
  for ever - once it has deleted more nodes after one branch than the
  data segment can hold.
- **Fix idea.** Drop the empty line after a label too, or stop
  `xjump()` at `first`.

## `ar`

Read in full on 2026-10-26 for its port (`src/mutos_ar/`,
`tests/realbin/armap.txt`): none of the 33 functions of `ar.o` differs
from v7's `ar.c` in what it does, so these are v7's own. Every entry with a
trigger was run under the emulator - most are cases of
`tests/realbin/arcmp.py cases` -, and the port does the same. Not bugs:
`usage` goes to the standard output; the exit status of a run is the number
of names not found (`done(notfound())`); `ar x` makes the files with the
time of the extraction.

### AR-01 A name longer than 14 characters never matches

- **Symptom.** `ar rc x.a a_name_longer_than_14` twice puts the file in
  twice - both members are named `a_name_longer_` -, and `ar d x.a
  a_name_longer_than_14` says `ar: a_name_longer_than_14 not found` and
  exits 1. `x`, `p`, `m` and the position names of `ra`/`rb` do likewise.
  The name cut to 14 characters matches.
- **Mechanism.** `getdir()` (text 0c80) copies the 14 characters of the
  header's name into `name[16]`; `match()` (text 0cd8) and `bamatch()`
  (text 0d3c) compare it with the command line's name whole, which `trim()`
  (text 0e1e) cut only of its trailing slashes. The member a file is
  stored under is the last component cut at 14 characters (`DIRSIZ`).
- **Evidence.** Emulator (`arcmp.py cases`: `long names added twice`, `d a
  long name`, `ra with a long position name`).
- **This project.** Reproduced until 2026-12-13; since step F6 (decision
  19) refused - in both modes, though `mutos_ar` has only the original one
  -, as `mutos_make` refuses a path component that long (MK-12): on MUTOS
  the kernel cuts such a name to 14 characters, the host's file system does
  not. A name of more than 14 characters after its last `/` (trailing
  slashes left out) - a file to put in, a member to look for, the position
  name of `a`, `b` or `i` - ends `mutos_ar` before the command runs (exit
  status 125, "a file name of more than 14 characters after its last '/'
  (MUTOS cuts it: AR-01)"). The archive's own name is a host path and is
  not looked at.
- **Fix idea.** Compare at most 14 characters (`strncmp(a, b, 14)`) in
  `match()` and `bamatch()`.

### AR-02 A member cut short is copied whole, with the old bytes

- **Symptom.** An archive cut inside a member (`m1` with 100 bytes, `m2`
  cut after 40 of its 100): `ar x x.a` says `ar: phase error on m2`,
  exits 0 and makes `m2` of 100 bytes - the 40 real ones, then the 60 bytes
  the buffer held from `m1`. `ar t` prints the message as well, `ar p`
  prints the old bytes.
- **Mechanism.** `copyfil()` (text 0bc0) counts a read that returns less
  than it asked (`pe++`) and writes the block all the same, with the end of
  the 512-byte buffer as it was; `phserr()` (text 0dd6) only prints.
- **Evidence.** Emulator (`arcmp.py cases`: `truncated in a header`, `in
  data`, `in the pad byte`).
- **This project.** Reproduced (the buffer is kept between the calls).
- **Fix idea.** Write only what was read, and end with status 1 after
  `phserr()`.

### AR-03 Owner and group are signed chars

- **Symptom.** A file of owner 200 and group 255: `ar tv` shows
  `rw-r--r---56/-1` (the mode, then `-56/-1`). The header holds `char ar_uid, ar_gid`; an owner
  above 255 is cut to 8 bits when the member is made.
- **Mechanism.** `longt()` (text 0e58) prints the two chars with
  `%3d/%1d` after the sign extension of the 8086's `cbw`.
- **Evidence.** Emulator (`arcmp.py cases`: `modes and owners in an
  archive`, `modes and owners`; the fuzzer's owners above 127).
- **This project.** Reproduced.
- **Fix idea.** `(unsigned char)` in the call.

### AR-04 A key given 256 times counts as not given

- **Symptom.** `ar r` + 256 times `v` + `x.a f` is silent where 255 times
  `v` print `a - f`; 256 times `c` print "ar: creating x.a" again.
- **Mechanism.** `main()` (text 00b6) counts the keys in `flg[26]`, signed
  chars (`flg[*cp - 'a']++`): 256 steps are 0 again.
- **Evidence.** Emulator (`arcmp.py cases`: `AR-04: a key 256 times`).
- **This project.** Reproduced (`flg` is a `signed char` array).
- **Fix idea.** `flg[...] = 1`.

### AR-05 65536 short reads are no phase error

- **Symptom.** An archive that ends after the header of a member whose size
  is 65536 x 512 = 33554432 bytes: `ar t` lists the member and says nothing.
  With 65535 or 65537 x 512 it says `ar: phase error on w.txt`. The same
  for a header cut off 128 MB and 510 bytes short of its data (the fuzzer's
  case: a damaged byte in the size).
- **Mechanism.** `copyfil()` (text 0bc0) counts the reads that return less
  than asked in `pe`, a 16-bit int in the frame (`inc word ptr [bp-6]`), once
  per block of 512 bytes the archive lacks; `phserr()` is called only when
  `pe` is not 0 at the end - and after a multiple of 65536 it is 0 again.
- **Evidence.** Emulator (`arcmp.py cases`: `AR-05: 65536 phase errors`; the
  fuzzer's case 3000445, seed 3 with `--mutate 0.12`).
- **This project.** Reproduced (`pe` is a `uint16_t`).
- **Fix idea.** `pe = 1` instead of `pe++`.

## `ranlib`

Read in full on 2026-10-26 for its port (`src/mutos_ranlib/`,
`tests/realbin/ranlibmap.txt`): none of the five functions of `ranlib.o`
differs from v7's `ranlib.c` in what it does, so these are v7's own (that
file is `nm`'s code; its messages begin with `nm:`). Every entry with a
trigger was run under the emulator - most are cases of
`tests/realbin/ranlibcmp.py cases` -, and the port does the same.

### RL-01 A 14-character member name runs on through the header

- **Symptom.** A member `abcdefghijklmn` (14 characters) whose object has no
  symbols: `ranlib x.a` says `nm: abcdefghijklmn` followed by the bytes of
  the date, owner and mode (here `\xc4!`, `[`, `\xee`, `\x07`, `\t`,
  `\xa4\x81`) and `-- no name list`.
- **Mechanism.** `main()` (text 00b6) prints `arp.ar_name` with `%s`; the
  name has no 0 at 14 characters, and `exp` lies behind `arp` in the BSS
  (`arp` at data 1c34, `exp` at 1c4e), so the string goes on through the
  header and the a.out header up to the first 0 byte.
- **Evidence.** Emulator (`ranlibcmp.py cases`: `no name list, a long
  name`, `named 14 or 15`).
- **This project.** Reproduced (`arp` and `exp` are one 42-byte array);
  refused when no 0 is among the 42 bytes.
- **Fix idea.** `%.14s`.

### RL-02 A file that is no archive keeps its stdio slot

- **Symptom.** `ranlib t t t ...` with the file `t` 18 times (a file that is
  no archive): 17 times `not archive: t`, then `nm: cannot open t`.
- **Mechanism.** `main()` (text 00b6) prints "not archive" and `continue`s
  without `fclose(fi)`; libc.a's stdio has 20 slots, three of them the
  standard streams.
- **Evidence.** Emulator (`ranlibcmp.py cases`: `17 files that are no
  archives`, `17 non archives and a good one`).
- **This project.** Reproduced (`rl_fopen()` counts the slots).
- **Fix idea.** `fclose(fi)` before `continue`.

### RL-03 The headers are not reset

- **Symptom.** `ranlib m.a empty` with `m.a` the two bytes `65 ff` (an
  archive without members) and `empty` an empty file: no message for
  `empty`; alone it says `not archive: empty`. In the same way a symbol
  table cut inside an entry gives the entry's old bytes back.
- **Mechanism.** `exp` (data 1c4e) and the symbol `sym` (a local of
  `main()`) are not cleared; a read that returns less leaves what was
  there. The magic number of the empty file is the archive's left in `exp`.
- **Evidence.** Emulator (`ranlibcmp.py cases`: `an empty file after an
  archive`, `empty archive`).
- **This project.** Reproduced; refused where the old `sym` would be the
  stack's bytes (a table cut inside its first entry).
- **Fix idea.** Clear `exp` before the read, and `sym` before each member.

### RL-04 The command line for `ar` is built in a buffer of 256 bytes

- **Symptom.** An archive named with 230 characters or more (`d/d/d/.../x.a`,
  243 characters): `ranlib` goes on to take words behind its arguments as
  file names (`nm: cannot open (null)`, ten times) - the frame is smashed.
- **Mechanism.** `main()` (text 00b6) calls `sprintf(buf, "ar rlb %s %s %s\n",
  ...)` (libc.a `sprintf`, text 0928) with `char buf[256]` in its frame, no
  length check.
- **Evidence.** Emulator (`ranlibcmp.py cases`: `a name past the buffer`).
- **This project.** Refused (a command line of 256 characters or more).
- **Fix idea.** `snprintf`, or a longer buffer.

### RL-05 `ar` is run through the shell

- **Symptom.** An archive name with a blank, `;`, `*` or `$` is taken apart
  or expanded by `/bin/sh -c "ar rl <name> __.SYMDEF"` - the table of one
  archive may be put in another, or any command run.
- **Mechanism.** `system()` (libc.a, text 083c) is `fork` + `execl("/bin/sh",
  "sh", "-c", cmd)`; the names are not quoted.
- **Evidence.** Code reading (the emulator's `exece` stands in for the shell
  with a split at blanks only: `ranlibcmp.py cases`, `names the shell
  would split`).
- **This project.** Refused (a name the shell would take apart or expand,
  or an empty one).
- **Fix idea.** `execv` of `ar` without a shell.

### RL-06 A negative member size sends the scan round for ever

- **Symptom.** An archive whose last member header has the size -2:
  `ranlib` does not end.
- **Mechanism.** `nextel()` (text 0346) sets `off` to the position after the
  header plus the size, an odd size rounded up; a negative size puts it
  behind the header already read, so the same members are read again.
- **Evidence.** Emulator (`ranlibcmp.py cases`: `a negative member size`:
  the original stopped by the instruction budget, the port by the time
  limit - the class "endless").
- **This project.** Reproduced as an endless run; an `fseek` to a
  negative offset is refused.
- **Fix idea.** Stop at a negative size ("bad archive").

### RL-07 `fixdate()` dates the first member

- **Symptom.** None seen with a working `ar`: the first member is then
  `__.SYMDEF`. When `ar` fails to put the table in (a file system that is
  full, `ar` not found), the first object of the archive is dated five
  seconds into the future, and `ld` says "out of date" for no reason.
- **Mechanism.** `fixdate()` (text 04fc) opens the archive, `lseek`s to
  offset 16 (the date of the first header) and writes `time() + 5`; it does
  not look at the name, nor at the status of `ar`.
- **Evidence.** Code reading.
- **This project.** Reproduced; an `ar` that refused (status 125) or one
  missing from the root's `bin/` is refused first.
- **Fix idea.** Check the status of `system()` and the first member's name.

## `make`

Read in full on 2026-11-02 for its port (`src/mutos_make/`,
`tests/realbin/makemap.txt`): 49 of the 50 functions of `make.o` are v7's
(they compile with this project's own `cc -O -Dunix` to the original's bytes,
given the three header differences listed in `src/mutos_make/make.h`), the
fiftieth, `yyparse()`, is yacc's skeleton; so these are v7's own bugs as
the MUTOS representation (16-bit `int`, signed `char`, a 64K segment with the
stack in it) gives them. Every entry with a trigger was run under the
emulator - most are cases of `tests/realbin/makecmp.py cases` -, and the port
does the same where it can; where the original's output depends on the
memory it cannot know (the heap's layout, the stack below a returned call) it
refuses (`mutos_make`: exit status 125, the last line of the messages ends in
"refused").

### MK-01 `$?` of a command with nothing newer

- **Symptom.** `all:` / `<tab>echo [$?]` prints `echo [` followed by six
  bytes that are not text - the three pointers of a variable block - and a
  `]`; the shell then fails on them. When a command has run before that used
  `$@`, the same line prints `echo []`.
- **Mechanism.** `doname()` (text 0790) calls `setvar("@", name)` and then
  `setvar("?", mkqlist(chain))`. `mkqlist()` (text 151a) returns the
  address of its buffer only when the chain has an element; with none it
  falls off its end and returns the AX the call before it left, and
  `setvar()` (text 1302) has no `return`: its last statement is the test of
  the `used` flag of the block, and what stays in AX is that block's address
  (the block of `@`) or 0. `$?` is then a pointer into the heap, not a
  string, or undefined.
- **Evidence.** Emulator (`makecmp.py cases`: `$? no deps`, `$@ not yet
  defined`, `$? no deps after $@`, `double colon with $?`).
- **This project.** Reproduced for the value 0; refused when the block's
  bytes would be read - they are heap addresses of the original.
- **Fix idea.** `mkqlist()` returns "" for an empty chain.

### MK-02 A `$` at the end of a string

- **Symptom.** `echo cost 5$` is echoed as `echo cost 5` and run so: the
  `$` was replaced by the terminator, and whatever followed the string in
  the heap was read as the rest of the command.
- **Mechanism.** `subst()` (text 1202) tests `*++a == '\0' || *a == '$'` and
  copies that character - the NUL - to the output, then reads on with `a`
  past the terminator, up to the next NUL.
- **Evidence.** Emulator (`makecmp.py cases`: `$ at the end of a line`; the
  byte after the string was a pad byte, 0); code reading.
- **This project.** Refused.
- **Fix idea.** Copy the `$` and stop at the terminator.

### MK-03 The 301st name of a rule overruns `lefts[]`

- **Symptom.** `t0 t1 ... t300:` ends with "Make: Too many lefts.  Stop."
  (the intended message) - but the store of the name has already run one
  word past `lefts[300]`.
- **Mechanism.** The action of `namelist: namelist NAME` (text 27ac region)
  is `lefts[nlefts++] = $2; if (nlefts > NLEFTS) fatal("Too many lefts");`
  - v7's: the test comes after the store. In the MUTOS build NLEFTS is 300
  (v7's defs say 40) and `nlefts` follows `lefts[]` in the BSS, so the
  301st store overwrites `nlefts` with the name block's address; that is
  above 300, and the test fires by luck. With the heap above 32K the address
  would be a negative `int` and the test would not.
- **Evidence.** Emulator (`makecmp.py cases`: `300 targets`, `301 targets`,
  `302 targets`, `299 targets and run`); the BSS order from the
  disassembly.
- **This project.** Reproduced; refused with the heap at or above 32K.
- **Fix idea.** Test before the store (`nlefts >= NLEFTS`).

### MK-04 A name `expand()` replaced is read through a null pointer

- **Symptom.** `-d` with `all: *.c` prints `TIME()=0` where the line for
  the pattern's block should name it; `appendq()` and the `.PRECIOUS` test
  read the same pointer.
- **Mechanism.** `expand()` (text 0f66) puts the matches behind the block and
  sets the block's `depname` to 0; `doname()` (text 0790) skips it, but its
  `-d` line and `appendq(qchain, q->depname->namep)` do not (the name block
  has `namep` at offset 2: the word at address 2 of the data segment, which
  is the system gate of libc.a's calls, is taken for a string).
- **Evidence.** Emulator (`makecmp.py cases`: `wildcard -d`, `wildcard
  after dir cut`). `printdesc()` tests the pointer and is right.
- **This project.** Refused (the gate's value is the kernel's).
- **Fix idea.** Skip a block with `depname == 0` everywhere.

### MK-05 `$*` outlives the `doname()` that set it

- **Symptom.** In `a.o: b.o` / `<tab>echo $*` with the suffix rule `.c.o`
  made for `b.o`, `$*` is `a` - but a command run after that call
  has returned, with `$*` still set (a target without a suffix rule that
  uses `$*`), prints the prefix of the earlier target as long as nothing
  has overwritten the frame, and garbage after.
- **Mechanism.** `doname()` calls `setvar("*", prefix)` with `prefix` an
  array of its own frame (`char prefix[100]`, text 0790); `setvar()` stores
  the pointer. The frame is dead when the call returns.
- **Evidence.** Emulator (`makecmp.py cases`: `suffix $* dangling` - the
  old bytes were still there), code reading.
- **This project.** Refused when `$*` is read after its frame has gone
  (the port keeps the serial number of the `doname()` that set it).
- **Fix idea.** `setvar("*", copys(prefix))`.

### MK-06 Buffers of the stack frames are filled without a check

- **Symptom.** A command that is longer than 2,500 characters after
  expansion (`A` of 1,400 characters, `echo $(A)$(A)$(A)`) runs over
  `docom()`'s `string[2500]`: make dies (the emulator ends at address 0
  without an exit). The other buffers are the same in kind.
- **Mechanism.** `docom()` (text 0dd0) `subst(q->shbp, string)`; `subst()`
  (text 1202) copies into `string[2500]` and `vname[100]` without a limit;
  `doname()` fills `sourcename[100]`, `prefix[100]`, `temp[100]` and
  `concsuff[20]` with `concat()` and `suffix()` (text 1132, 116c) of names
  of any length; `srchdir()` (text 15de) `temp[100]` and `fullname[100]`;
  `fatal1()` (text 145a) `sprintf(buf[100])`, `yyerror()` (text 14ba)
  `buf[50]`; `doexec()` (text 1dc6) `argv[200]` takes a 200th word and more.
  `nextlin()` checks (line too long, 1,500).
- **Evidence.** Emulator for `string[]` (`makecmp.py cases`: `command
  overflow expanded`, `command 2499 expanded`, the original does not
  finish); code reading for the rest.
- **This project.** Refused where a buffer would overflow.
- **Fix idea.** Check each against its size, as `nextlin()` does.

### MK-07 A 14-character member name runs on through the header

- **Symptom.** `l.a((_foo))` with a member of a name of 14 characters and a
  header that is no object prints "Make: abcdefghijklmn" followed by the
  bytes of the member's date, owner and size, then " is not an object
  module."
- **Mechanism.** `getobj()` (text 1bf8) prints `arhead.ar_name` with `%s`;
  the field has 14 bytes and no terminator (`ranlib`'s RL-01 is the same).
- **Evidence.** Emulator (`makecmp.py cases`: `archive entry bad magic
  names`).
- **This project.** Refused with no 0 in the name.
- **Fix idea.** Copy the name into a 15-byte buffer first.

### MK-08 A member size that takes the position below zero

- **Symptom.** An archive whose member has the size 0x7ffffff0: the sum
  `arpos + 26 + size` wraps negative; `fseek()` fails and `getarch()`
  reads the next header from the file's present position, the middle of the
  member.
- **Mechanism.** `getarch()` (text 1b7c) adds in 32-bit longs, tests `arpos
  >= arlen` (false for a negative `arpos`) and does not look at `fseek()`'s
  result.
- **Evidence.** Emulator (`makecmp.py cases`: `archive huge size`, `archive
  size wraps`).
- **This project.** Refused (what MUTOS's `lseek` does to a negative offset
  is not measured).
- **Fix idea.** Stop at a negative or too large size.

### MK-09 An archive of one byte

- **Symptom.** An archive file of the single byte 0x65 is "not an archive"
  when the stack's old byte next to it is not 0xff, an archive of no
  members when it is.
- **Mechanism.** `openarch()` (text 1af2) reads the magic word with
  `fread(&mag, 2, 1, f)`, a short read of one byte, and compares the whole
  word.
- **Evidence.** Code reading; the emulator run (`archive one byte`) shows
  the first case.
- **This project.** Refused.
- **Fix idea.** Test the count `fread()` returns.

### MK-10 The status is shifted as a signed 16-bit int

- **Symptom.** `sh -c "exit 200"` as a command: "*** Error code -56", exit
  255: "-1", exit 128: "-128".
- **Mechanism.** `docom1()` (text 0eba) prints `status >> 8`, `status` an
  `int` of 16 bits holding the status word of `wait()`.
- **Evidence.** Emulator (`makecmp.py cases`: `exit code 200`, `255`, `128`).
- **This project.** Reproduced.
- **Fix idea.** `(status >> 8) & 0377`.

### MK-11 A blank command is an error

- **Symptom.** A recipe line that is only `-` and a blank, or `@` and a
  blank, prints a blank line (without `@`), "*** Error code -1" and - with
  no `-i` or leading `-` - stops make.
- **Mechanism.** `docom1()` (text 0eba) returns 0 only for the empty string;
  a blank is not, `dosys()` finds no shell character and `doexec()` (text
  1dc6) returns -1 for a command with no word.
- **Evidence.** Emulator (`makecmp.py cases`: `blank command`, `prefix
  then space`).
- **This project.** Reproduced.
- **Fix idea.** Skip blanks in `docom1()` before the test.

### MK-12 Names of more than 14 characters in a path

- **Symptom.** The targets `fifteen_chars15` and `fifteen_chars16` are
  two names to make and the same file, `fifteen_chars1`, to the file
  system; a pattern gives the cut names of the directory.
- **Mechanism.** The kernel cuts each component at `DIRSIZ`, 14; `make`
  compares and hashes the whole name.
- **Evidence.** Code reading (the emulator runs on the host's file system,
  which does not cut).
- **This project.** Refused for a component of more than 14 characters in
  `exists()`, `srchdir()`, `openarch()` and `touch()`.
- **Fix idea.** Cut the name in `makename()`.

### MK-13 "out of memory" below the segment's size

- **Symptom.** `Make: out of memory. Stop.` on the hardware, running a
  makefile of 124 explicit targets (19 KB, `tests/mutos_cc/README.md`, B);
  the same file under the emulator and in the port runs through.
- **Mechanism.** Not read: `ckalloc()` (text 11d8) fails when `calloc()` does,
  so `sbrk()` was refused below the 64K the emulator gives; the limit
  (memory of the machine, the user's, or the kernel's rule for a data
  segment) is not known.
- **Evidence.** Real hardware (the record in `tests/mutos_cc/README.md`);
  emulator and port without the failure (a copy of that file ran with
  `-n`, `-nk` and `-pn`, the same output).
- **This project.** Not reproduced. The port counts the heap and the stack
  against 0xF000 bytes and refuses beyond; the true limit is open.
- **Fix idea.** None for make; the makefiles are split per category.

## `size`

Read in full on 2026-11-02 for its port (`src/mutos_size/`,
`tests/realbin/sizemap.txt`): its one function, `main()` (text 00b6), does
what v7's `size.c` does. Both entries were run under the emulator - cases of
`tests/realbin/utilcmp.py cases size` - and the port does the same.

### SZ-01 The header buffer is not reset

- **Symptom.** `size x.o e` (`e` an empty file): the second line gives `e`
  the sizes of `x.o` again; `e` alone is "not an object file". A file of 10
  bytes replaces the first 10 bytes of the header, the last 6 stay those of
  the file before.
- **Mechanism.** The header is `struct exec buf` in `main()`'s frame (text
  00b6), read by `fread(&buf, 1, 16, f)` whose result is not tested; a short
  read leaves the bytes of the file before it, and the first file finds
  zeros.
- **Evidence.** Emulator (`size/stale`, `size/short`).
- **This project.** Reproduced (`buf` is static: the frame keeps its bytes).
- **Fix idea.** Test `fread()`'s result (one element of 16 bytes) and say
  "not an object file" otherwise.

### SZ-02 `main()` has no `exit()`

- **Symptom.** `size nothere` ends with status 0: a missing file is no
  error. With standard output full (`> /dev/full`) the status is 255 after
  a missing file and 0 after an object.
- **Mechanism.** `main()` ends in `return`: the value in AX goes to `exit()`
  (crt0). After a file that was read it is `fclose()`'s 0; after "not found"
  it is `printf()`'s, 0 or -1 once libc.a's stdio has flagged an error on
  standard output.
- **Evidence.** Emulator (`size/missing`, `size/full`).
- **This project.** Reproduced (`mu_exit(ax)`).
- **Fix idea.** `exit(errors)`.

## `strip`

Read in full on 2026-11-02 for its port (`src/mutos_strip/`,
`tests/realbin/stripmap.txt`): none of the three functions differs from v7's
`strip.c` in what it does. Every entry with a trigger was run under the
emulator - cases of `tests/realbin/utilcmp.py cases strip` - and the port does
the same.

### ST-01 The header is not reset

- **Symptom.** `strip x y` with `x` a program with symbols and `y` a file of
  two bytes holding the magic number 0407: `y already stripped` (the header
  of the file stripped before has a_syms 0 and the flag set). A short file
  after another gets the rest of its header from the one before.
- **Mechanism.** `head` is a global (data 137e, 16 bytes), read in
  `strip()` (text 016e) by `read(f, &head, 16)` whose result is not tested;
  after a stripped file it holds a_syms 0 and the flag set.
- **Evidence.** Emulator (`strip/stale%d`, `strip/stale-magic`,
  `strip/stale-text`).
- **This project.** Reproduced (`head` is global).
- **Fix idea.** Test the count `read()` returns.

### ST-02 The file is truncated before the copy is written back

- **Symptom.** When writing the stripped copy back fails (file system full,
  quota), the file is left cut: `x unexpected write eof`, status 2; the
  stripped copy is in the temporary file and is removed at the end of the
  run.
- **Mechanism.** `strip()` (text 016e) writes the header and the text and
  data to the temporary file, then `creat(name, 0666)` (text 0277) - which
  truncates - and `copy()` (text 02ce) writes the temporary file back.
- **Evidence.** Code reading.
- **This project.** Reproduced (the same sequence of calls).
- **Fix idea.** Write the new file under a temporary name and rename it
  over the old one.

### ST-03 The temporary name

- **Symptom.** With no `/tmp` (or none writable), or with the name
  `/tmp/sNNNNN` and its 24 variants all there: `cannot create temp file`,
  status 2. The name is the process number's low 15 bits in five digits, so
  it can be guessed, and the file is made with `creat()` after a test with
  `access()`: another process that makes the name in between has its file
  truncated.
- **Mechanism.** `mktemp()` (libc.a, text 0e2a) replaces the X with the pid
  and, while `access()` finds the name, the first digit with `a`, `b` ..
  `y` - at `z` it returns `/`; `main()` (text 00b6) makes the file with
  `creat(tname, 0600)` and opens it, one for the whole run.
- **Evidence.** Emulator (`strip/notmp`), code reading (the rest).
- **This project.** Reproduced (`st_mktemp()`).
- **Fix idea.** `mkstemp()`, or `open()` with `O_EXCL`.

### ST-04 An object file loses its relocation

- **Symptom.** `strip x.o` on an object with relocation (flag bit 1 clear)
  writes header (a_syms 0, flag 1), text and data - and no relocation: the
  file can no longer be linked, with no message.
- **Mechanism.** `strip()` (text 016e) sets `head.a_flag |= 1` and copies
  `a_text + a_data` bytes; v7's `strip` is for linked programs.
- **Evidence.** Emulator (`strip/reloc`).
- **This project.** Reproduced.
- **Fix idea.** Refuse a file whose relocation is present, or copy it.

## `nm`

Read in full on 2026-11-02 for its port (`src/mutos_nm/`,
`tests/realbin/nmmap.txt`): none of the three functions of `nm.o` differs
from v7's `nm.c` in what it does (it is the code of `ranlib` with another
`main()`, whose RL-01 .. RL-03 and RL-06 come again here). Every entry with
a trigger was run under the emulator - cases of
`tests/realbin/utilcmp.py cases nm` - and the port does the same.

### NM-01 The columns do not line up

- **Symptom.** `nm printf.o`:

      0000 T _printf
           U __doprnt

  The type letter of an undefined symbol comes two columns to the right.
- **Mechanism.** `main()` (text 00b6) prints an undefined symbol's value
  as six blanks (text 04f5, data 1b53) and the others with `FORMAT`, now
  `"%04x"` (text 0510, data 1b5a), followed by `" %c "`: v7's six octal
  digits became four hex digits, the blanks did not follow.
- **Evidence.** Emulator (every case with undefined symbols).
- **This project.** Reproduced.
- **Fix idea.** Four blanks.

### NM-02 `arch_flg` is never reset

- **Symptom.** `nm libc.a crt0.o`: `crt0.o` is read as an archive too - an
  a.out file as "an archive of one member", from offset 2 on, its name not
  printed - and what `nm` lists is wrong.
- **Mechanism.** `arch_flg` (data 1c24) is set for an archive and tested
  for every later file; v7 resets it nowhere.
- **Evidence.** Emulator (`nm/arch-then-obj`, `nm/two-archives`).
- **This project.** Reproduced.
- **Fix idea.** `arch_flg = 0` at the top of the file loop.

### NM-03 A 14-character member name runs on through the header

- **Symptom.** A member `abcdefghijklmn`: `nm x.a` prints `\nabcdefghijklmn`
  followed by the bytes of the date, owner and mode, and `:`; the same for `-o`
  and "-- no name list" (RL-01).
- **Mechanism.** `arp.ar_name` (data 1c28, 14 bytes) is printed with `%s`;
  `exp` lies behind `arp` (data 1c42).
- **Evidence.** Emulator (`nm/arch-names`).
- **This project.** Reproduced; refused with no 0 in the 42 bytes.
- **Fix idea.** `%.14s`.

### NM-04 A file that is neither archive nor object keeps its slot

- **Symptom.** `nm f f f ...` with a text file `f` 18 times: 17 times
  `nm: f-- bad format`, then the 18th is read from a `FILE` that is not one
  (measured: `nm: out of memory on f`, status 2, or `bad format` for
  ever).
- **Mechanism.** `main()` (text 00b6) prints "bad format" and `continue`s
  without `fclose()`; libc.a has 20 `FILE` slots of 8 bytes at data 1c70
  (`_iob`), three taken; `fopen()` (text 0934) finds the slot 21 by its
  address, 1d10, in the stdin buffer.
- **Evidence.** Emulator (`nm/slots17` .. `nm/slots25`).
- **This project.** Refused from the 18th file open.
- **Fix idea.** `fclose(fi)` before `continue` (as RL-02).

### NM-05 The headers are not reset

- **Symptom.** `nm x.o empty`: `empty` is listed as `x.o`'s symbols; a table
  that ends inside an entry gives the old bytes of the entry (RL-03).
- **Mechanism.** `exp` (data 1c42), `arp` and the local `sym` are not cleared;
  a read that returns less leaves what was there.
- **Evidence.** Emulator (`nm/header-short`, `nm/partial-sym`,
  `nm/arch-stale`).
- **This project.** Reproduced.
- **Fix idea.** Clear them before each read, test the counts.

### NM-06 A negative member size

- **Symptom.** An archive whose last header says the size -2: `nm` lists the
  same members for ever, or `fseek()` fails and the stream goes on from
  where it was (RL-06).
- **Mechanism.** `nextel()` (text 05f6) sets `off` from the size; libc.a's
  `fseek()` (text 0678) does not test `lseek()`.
- **Evidence.** Emulator (`nm/arch-size%x`).
- **This project.** Reproduced as an endless run; a seek to a negative
  offset is refused.
- **Fix idea.** Stop at a negative size ("bad format").

### NM-07 Names are compared as signed characters

- **Symptom.** A symbol whose name has a byte of 0200 or more is listed
  before `_a`. Symbols with the same name (and value) come out in the order
  of `qsort()`'s swaps, not the table's.
- **Mechanism.** `compare()` (text 058e) compares the 8 bytes as `char`;
  `qsort()` (libc.a, text 1660) is V7's, not stable.
- **Evidence.** Emulator (`nm/names`, `nm/dups%d`, `nm/same%d`).
- **This project.** Reproduced (the same algorithm in the same 16-bit
  arithmetic).
- **Fix idea.** `unsigned char`; a stable sort.

### NM-08 The symbols of an object are held in memory

- **Symptom.** An object with a few thousand symbols: `nm: out of memory on
  x` and status 2 (code reading; 1000 and 2000 symbols work).
- **Mechanism.** `main()` (text 00b6) keeps the table in one block grown by
  `realloc()` (libc.a text 158a) in the 64K segment, 12 bytes a symbol.
- **Evidence.** Code reading; emulator for 1000 and 2000 symbols
  (`nm/big%d`).
- **This project.** Refused beyond `NM_MAXSYM` (2000) symbols.
- **Fix idea.** List the table as it is read when not sorting; sort on disk.

## `tsort`

Read in full on 2026-11-02 for its port (`src/mutos_tsort/`,
`tests/realbin/tsortmap.txt`): none of the eight functions differs from v7's
`tsort.c` in what it does. Every entry with a trigger was run under the
emulator - cases of `tests/realbin/utilcmp.py cases tsort` - and the port
does the same.

### TS-01 Items of 50 characters or more

- **Symptom.** An item of 50 to 53 characters overwrites the first bytes of
  the other item; the output is wrong. Longer, the low word of `x`, the
  word `j` and the `FILE` pointer `input` are overwritten: a crash.
- **Mechanism.** `main()` (text 00b6) reads with `fscanf(input, "%s%s",
  precedes, follows)` into `char precedes[50], follows[50]` - `follows` first
  in the frame, then `precedes`, `x`, `j`, `input` - and libc.a's `%s`
  (`_instr`, text 096c) has no limit.
- **Evidence.** Emulator (`tsort/long%d`, `tsort/long-stale`).
- **This project.** Reproduced for an item of up to 53 characters (first)
  or 103 (second); refused beyond.
- **Fix idea.** `%49s`.

### TS-02 A byte of 0200 or more

- **Symptom.** The input bytes 0200 .. 0377 are looked up in libc.a's
  `__sctab`, which has 128 entries; the data behind it (the string
  `(null)` and the stdio tables) decides whether the byte separates items.
- **Mechanism.** `_doscan()` (text 0452) indexes `__sctab` (data 1be7, entry
  c at 1be8 + c) with the byte as a signed `char`.
- **Evidence.** Code reading; emulator (`tsort/highbyte`).
- **This project.** Refused.
- **Fix idea.** `(unsigned char)` and a table of 256 entries.

### TS-03 The exit status

- **Symptom.** `tsort < /dev/null` ends with status 255; with graphs the
  status is 0, or 255 after a failed write.
- **Mechanism.** `main()` has no `exit()`: AX holds `fscanf()`'s -1 (EOF)
  or `printf()`'s return.
- **Evidence.** Emulator (`tsort/empty`, `tsort/full`).
- **This project.** Reproduced.
- **Fix idea.** `exit(0)`.

### TS-04 `malloc()` of a predecessor list is not tested

- **Symptom.** With the heap used up the list is written through the null
  pointer (address 0, the first bytes of crt0's code) and the edge is lost
  without a message; `index()` tests its `malloc()` and says `tsort: too
  many items`.
- **Mechanism.** `main()` (text 00b6) stores `p->nextpred` and `p->pred`
  without looking at `p`.
- **Evidence.** Code reading (`index()` at text 0210 tests; `main()`
  does not).
- **This project.** Refused beyond 54K of blocks.
- **Fix idea.** Test `p`, as `index()` does.

### TS-05 The 64K segment

- **Symptom.** A chain of 2011 pairs of items of 8 characters is `tsort: too
  many items` (status 1), one of 2010 is sorted.
- **Mechanism.** Every item costs 12 bytes (name) + 10 (node) + 6 (the
  predecessor) in libc.a's V7 `malloc()`; the break starts at 0x2280 and
  `sbrk()` fails at the end of the segment.
- **Evidence.** Emulator (measured: `tsort/chain2010` is sorted,
  `tsort/chain2011` is not).
- **This project.** Refused beyond 54K of blocks (`TS_HEAP`, 1K short of
  what was measured).
- **Fix idea.** None short of another memory model.

## `lorder`

The script (`mutos/mutos_bin/lorder.golden.base64.txt`) read on 2026-11-02
for `src/mutos_lorder/`; the project runs it, so every entry is the
script's, reproduced.

### LO-01 Only `T` and `D` are definitions

- **Symptom.** An object that defines a bss or absolute symbol (`B`, `A`; a
  common is `C`) is not ordered before the objects that use it: the
  pair is left out.
- **Mechanism.** The `sed` script sends lines with `[TD] ` to `symdef` and all
  others (`U`, `B`, `A`, `C`) to `symref`.
- **Evidence.** Code reading; the comparison `tests/mutos_binutils/check_tools.py`
  makes of `lorder libc.a` with an independent reading.
- **This project.** Reproduced (the script).
- **Fix idea.** `[TDBAC] `.

### LO-02 The working files are in the current directory

- **Symptom.** In a directory with no write permission `lorder` cannot
  write `<pid>symref` and `<pid>symdef`.
- **Mechanism.** The script names them `$$symref`, `$$symdef` with no
  directory (the manual lists them as `*symref`, `*symdef`).
- **Evidence.** Code reading.
- **This project.** Reproduced.
- **Fix idea.** `/tmp/$$...`.

### LO-03 Names must end in `.o`; `$*` is not quoted; the sort order

- **Symptom.** A member whose name does not end in `.o` is dropped without a
  message, as the manual says ("Andernfalls entsteht Unsinn"); a file name
  with a blank or a wildcard is split or expanded. The two lists are sorted
  by whole lines but joined on the first field: a symbol name with a
  character below the blank (a damaged table gives such names) makes `join`
  say "input is not in sorted order" and the pairs after it are lost.
- **Mechanism.** `/\.o:/!d` in the `sed` script; `nm -g $*`; `sort $$symdef
  -o $$symdef` and `join $$symref $$symdef`.
- **Evidence.** Code reading; the manual.
- **This project.** Reproduced.
- **Fix idea.** Quote `"$@"`; accept other names.

## `ed`

The binary (`mutos/mutos_bin/ed.golden.base64.txt`) read on 2026-11-02 for
`src/mutos_ed/`: v7's `ed.c` with two changes (`j` with one address, `m`
onto itself), rebuilt byte for byte by this project's `cc -O -s`; the
offsets are `tests/realbin/edmap.txt`'s. The bugs are v7's - the two
changes add none.

### ED-01 A file name of more than 63 characters runs over `file[64]`

- **Symptom.** `w <name>` with a name of 64 characters or more writes past
  `file` into `linebuf`, `rhsbuf` and `expbuf`; from 964 characters over
  `circfl`, `zero`, `dot`, `dol`, `addr1` and `addr2` (a crash). An `e` or
  `f` name of 65 characters or more is copied into `savedfile` on into
  `file`; a later command without a name copies `savedfile` onto `file`, 64
  bytes ahead of it - the 0 is overwritten before it is read, and the copy
  runs through the segment.
- **Mechanism.** `filename()` (text 0976) stores the name without a bound;
  the copies `while (*p1++ = *p2++)` between `savedfile` (2df2) and `file`
  (2e32) overlap.
- **Evidence.** Emulator (`tests/realbin/edcmp.py`, `filename-long` - 70
  characters, `filename-overflow` - 1200).
- **This project.** Reproduced within `savedfile` .. `expbuf` (one array in
  the port, 2df2 .. 31f6), refused past it.
- **Fix idea.** Stop at `FNSIZE-1` ("?" for a longer name).

### ED-02 The name of the command line runs over `savedfile`

- **Symptom.** `ed <name>` with a name of 64 characters or more: as ED-01.
- **Mechanism.** `main()` (text 00b6) copies `argv[1]` into `savedfile` with
  `while (*p2++ = *p1++)`.
- **Evidence.** Code reading.
- **This project.** As ED-01.
- **Fix idea.** As ED-01.

### ED-03 The encryption's errors

- **Symptom.** `ed -x` with a standard input that is not a terminal (or
  with a key, see ED-04): the error's `longjmp()` goes through a `jmp_buf`
  that `setjmp()` has not set yet - a crash. `x` that fails ("?Input not
  tty") leaves the encryption on: the next `e` or `E` keys the new temporary
  file with the time, which fails in the middle of `init()` - the file is
  new, `dot` and `dol` still the old buffer's.
- **Mechanism.** `main()` calls `getkey()` and `crinit()` before
  `setjmp(savej)`; `x` sets `xflag` before `getkey()` (text 0200..);
  `init()` (text 1394) calls `makekey()` when `xflag` is set.
- **Evidence.** Code reading; emulator (`encrypt`: "?Input not tty").
- **This project.** Refused (`-x`, and `e` after `x`).
- **Fix idea.** `setjmp()` first; set `xflag` once the key is made.

### ED-04 No key without `/usr/lib/makekey`

- **Symptom.** With a terminal and a key: "?crypt: cannot generate key".
- **Mechanism.** `crinit()` (text 224e) writes the key into a pipe for
  `/usr/lib/makekey` (or `/lib/makekey`); when the child cannot run it and
  exits, the parent reads back its own 10 bytes - not 13.
- **Evidence.** Code reading (the emulator has no `pipe()`).
- **This project.** The message reproduced; a `makekey` in the MUTOS root (a
  MUTOS program) refused.
- **Fix idea.** Close the write end before reading; say that makekey is
  missing.

### ED-05 An empty `\(\)` repeated by `\1*` loops for ever

- **Symptom.** `/\(\)\1*x/` hangs.
- **Mechanism.** `advance()`'s `CBACK|STAR` (text 1d82..) steps by the
  group's length, 0: `while (backref(i, lp)) lp += 0;`, and in the other
  loop `lp -= 0`.
- **Evidence.** Emulator (`pattern-empty-group`: the original runs out of
  instructions).
- **This project.** Refused.
- **Fix idea.** Treat an empty group's `*` as matching once.

### ED-06 A NUL byte in a pattern matches past a line's end

- **Symptom.** A pattern with a NUL byte (not its first character - that is
  lost as `peekc`) can match the 0 at a line's end, and the rest of the
  match is tried on the stale bytes of `linebuf` behind it, then on
  `rhsbuf` and `expbuf`.
- **Mechanism.** `getchr()` returns the NUL; `compile()` makes it a `CCHR
  0`, which `advance()` compares like any other character.
- **Evidence.** Code reading.
- **This project.** Reproduced within the arrays, refused past `expbuf`.
- **Fix idea.** Drop NUL bytes in `getchr()`, as `gettty()` does.

### ED-07 The last line without a newline is dropped but counted

- **Symptom.** A file "a\nb\nlast without newline": "24", and `$=` is 2.
- **Mechanism.** `getfile()` (text 0c80) counts every character it stores;
  at the end of the file it returns EOF without making a line of them.
- **Evidence.** Emulator (`no-newline-at-end`).
- **This project.** Reproduced.
- **Fix idea.** Keep the line (or leave its characters out of the count, as
  the manual's "removes all characters after the last newline" suggests).

### ED-08 The numbers of an address wrap

- **Symptom.** `1+65536p`, `65537p` and `1+32768p` print line 1; `.+65535p`
  is the line before the current one.
- **Mechanism.** `address()` (text 06ba) computes `n *= 10` in 16 bits and
  `a1 += n` - two bytes a line - around the 64K segment, and checks the
  result only against `zero` and `dol`.
- **Evidence.** Emulator (`address-wrap`).
- **This project.** Reproduced.
- **Fix idea.** Check the number against `dol - zero`.

## `em`

The binary (`mutos/mutos_bin/em.golden.base64.txt`), for which no source
is known, read on 2026-11-02 for `src/mutos_em/`: the original ed with a new
`main()` and `commands()` and functions of its own
(`tests/realbin/emmap.txt`). Its commands are those of George Coulouris's
`em`, the "editor for mortals" of Queen Mary College, London (1975-76),
from which MUTOS's evidently descends (`src/mutos_em/README.md`, "Where
`em` comes from"). It has ed's bugs (ED-01, ED-03 .. ED-08; for ED-01 the
arrays are em's) and these.

### EM-01 `!` with nothing behind it takes the next line

- **Symptom.** `!` alone on a line runs the next line as a shell command.
- **Mechanism.** `callunix()` (text 169e) stores the first character - here
  the newline - before it tests for the newline, and reads on to the next
  one.
- **Evidence.** Code reading (the emulator has no `fork()`).
- **This project.** Reproduced.
- **Fix idea.** Test the first character.

### EM-02 The shell command's buffer has no bound

- **Symptom.** `!!` again and again, or `%` with a long file name: the
  command runs on into `savedfile`, the log's name, `file` and further.
- **Mechanism.** The buffer (bss 0840, 100 bytes) is filled by
  `callunix()` without a bound; `!!` appends the rest of the line to the
  last command, `%` copies `savedfile`.
- **Evidence.** Code reading.
- **This project.** Reproduced within the arrays (0840 .. 0ce8), refused
  past them.
- **Fix idea.** A bound.

### EM-03 `|cmd` overruns the stack

- **Symptom.** A `|` command of more than 80 characters overwrites
  `commands()`' locals and frame.
- **Mechanism.** `commands()` (text 08fd) reads the command into 80 bytes at
  `[bp-5c]`; the pointer it writes with is at `[bp-0c]`, right behind them.
- **Evidence.** Code reading.
- **This project.** Refused from the 81st character.
- **Fix idea.** A bound.

### EM-04 `h<name>` has no bound

- **Symptom.** A long name after `h` writes past `genbuf` over `count`,
  `nextip`, ...
- **Mechanism.** `commands()` (text 046c) copies "/usr/lib/emhelp/" and the
  name into `genbuf` (512 bytes).
- **Evidence.** Code reading.
- **This project.** Refused past `genbuf`.
- **Fix idea.** A bound.

### EM-05 "sure?" reads the script

- **Symptom.** `q` (or `e`) with changes not written asks "sure? " and reads
  the answer with `read(0, buf, 128)`: from a file or a pipe the read takes
  up to 128 bytes of the script - the rest of the command's line first -
  and only the first byte counts; neither `y` nor `n`: "answer y or n - "
  and another read; at the end of the input `read()` gives nothing, the
  buffer keeps the last answer (or, at the first read, the stack's
  garbage), and em asks for ever.
- **Mechanism.** `ask()` (text 3074) does not use em's input reader and
  does not test `read()`'s result.
- **Evidence.** Emulator (`sure-y`, `sure-n`, `sure-other`, `sure-eof`,
  `edit-changed`, `quit-changed`; the endless ones run out of instructions).
- **This project.** Reproduced; the endless question refused.
- **Fix idea.** Read the answer through `getchr()`; "no" at the end of the
  input.

### EM-06 `z` reads its answers from the standard error

- **Symptom.** `z/re/text/` with a standard error that cannot be read (a
  file, a pipe) hangs at the first match.
- **Mechanism.** `confirm()` (text 205c) reads through `rdchr(2)` (text 125e,
  1270); at the end it skips to the newline, which never comes.
- **Evidence.** Emulator (`zsubst-match`: the original runs out of
  instructions).
- **This project.** Refused.
- **Fix idea.** Treat the end as "no", and stop.

### EM-07 A byte 0377 is the end of the input

- **Symptom.** A script with a byte 0377 ends there.
- **Mechanism.** `rdchr()` (text 1270) returns the byte sign-extended
  (`cwde`): 0377 is -1, EOF.
- **Evidence.** Emulator (`eof-byte`).
- **This project.** Reproduced.
- **Fix idea.** Return the byte as `& 0377`.

### EM-08 8-bit replacement text loses its top bit

- **Symptom.** `s/Q/\337/` puts `_` (0137) into the line; `s/x/\344/` a
  `d`.
- **Mechanism.** `compsub()` marks an escaped character with 0200, and
  `dosub()` (text 2288, ed's) takes every byte with 0200 for one and writes
  `c & 0177`.
- **Evidence.** Emulator (`eight-bit-commands`).
- **This project.** Reproduced.
- **Fix idea.** Another mark for the escapes (a separate flag array).

### EM-09 The first byte after a replayed log is lost

- **Symptom.** `em -r log`: when the log is at its end, the first byte read
  from the standard input is dropped and the command loop sees the end of
  the input (from a terminal it goes on).
- **Mechanism.** `rdchr()` (text 1270) keeps its `eof` flag set when it goes
  over from the log to the standard input (`goto` back to the read).
- **Evidence.** Code reading (the emulator's runs show the end of the log).
- **This project.** Reproduced.
- **Fix idea.** Clear the flag.

### EM-10 The line break does nothing

- **Symptom.** `b+` (the manual: a newline inserted into a line longer than
  a set length) changes nothing.
- **Mechanism.** `b`, `dotn()` (text 104e - a name ending in `.n`, or `-e`)
  set the word at data 01f2; nothing in the text reads it.
- **Evidence.** Code reading.
- **This project.** Reproduced (the flag is kept).
- **Fix idea.** Implement it in `gettty()`.

### EM-11 The log's first line number

- **Symptom.** The session log of a file begins "r <file>" and "26231" -
  replayed, a "?" -; after `e` the line number is the old buffer's.
- **Mechanism.** `init()` calls `makelog()` (text 1bfc), which writes
  `(dot - zero) & 077777`, before it sets `dot`: at the start `dot` is 0.
- **Evidence.** Code reading (the log needs a terminal).
- **This project.** Reproduced.
- **Fix idea.** Write the number after the file is read.

### EM-12 `<` and `>` leave their line

- **Symptom.** `1p`, `>`: line 2 is printed as well.
- **Mechanism.** `commands()` (text 08d5, 08e9) sets `vflag` and calls
  `longjmp()` back into `main()`, which calls `commands()` anew; the newline
  behind the command is read as a command of its own.
- **Evidence.** Emulator (`prompt-toggle`).
- **This project.** Reproduced.
- **Fix idea.** `newline()` first.

### EM-13 `|`'s signals and its failed child

- **Symptom.** After a `|` command SIGPIPE stays ignored, and SIGINT and
  SIGHUP are em's handlers also when em was started with them ignored (in
  the background); a child that cannot run `/bin/sh` goes on as a second
  editor on the same input.
- **Mechanism.** `commands()` (text 09b2..0a41) sets the handlers without
  looking at what was there; the child calls `error()` after `execl()`.
- **Evidence.** Code reading.
- **This project.** The signals reproduced; the child that cannot run the
  shell exits (the host has `/bin/sh`).
- **Fix idea.** Restore what was there; `exit()` in the child.

## Suspect, no wrong output found

- **`c1`, `cexpr()`'s `T` for an ITOC** tests the type of the node at
  address 0 (DX, the hashed switch's remainder, is 0 there) - `crt0`'s
  data word 4, never INT - so the `cbw` it was written for never comes
  from there. The char conversions tried get their `cbw` elsewhere.
- **`c1`, an int division that overflows in `const()`** (-32768 / -1 or
  / 1, should `c1` itself fold one - text 5492: `cwd` / `idiv di`): the
  8086 divide error would be a SIGFPE, which `fpeintr()` reports as
  "floating point over or under flow" before its `longjmp()` into
  `getree()`. Code reading; `mutos_c1` refuses.
- **`c1`, a STRASG's degree** is never set by `getree()`: the `a`/`b`
  traces print a leftover word. Only in the traces.
- **`tsort`, `findloop()`'s "error 1" and "error 2"** cannot happen when the
  lists are what `index()` makes of them; v7's call for "error 2" passes one
  argument where `error()` takes two (code reading, 2026-11-02;
  `mutos_tsort` refuses the case).
