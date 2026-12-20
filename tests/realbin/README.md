# `tests/realbin/` — the original MUTOS 1700 binaries as an oracle

`../../mutos/mutos_bin/` holds the original binaries brought from the
hardware (the toolchain `as`, `c0`, `c1`, `c2`, `cc`, `cpp`, `ld`, and
`make`, `ar`, `ranlib`, the other tools MUTOS makefiles use and the editors
`ed` and `em`, as base64 text, see its `README.md`). This
directory runs the toolchain on the modern host under an
8086 emulator and reads `c1`'s code tables out of its data segment. It
needs no hardware: the real compiler's answer for any input is one
emulator run away. It is also where `mutos_c1`, `mutos_c0`, `mutos_cpp`,
`mutos_ld`, `mutos_cc`, `mutos_c2`, `mutos_ar`, `mutos_ranlib`, `mutos_make`,
`mutos_nm`, `mutos_size`, `mutos_strip`, `mutos_tsort`, `mutos_lorder`, `mutos_ed`
and `mutos_em` - ports of the real `c1`, `c0`, `cpp`, `ld`, `cc`, `c2`, `ar`, `ranlib`, `make`, `nm`,
`size`, `strip`, `tsort`, `ed` and `em` and the real shell script `lorder`
(`src/mutos_cc/c1port/`, `c0port/`, `src/mutos_cpp/`, `src/mutos_ld/`,
`src/mutos_cc/ccport/`, `c2port/`, `src/mutos_ar/`, `src/mutos_ranlib/`,
`src/mutos_make/`, `src/mutos_nm/`, `src/mutos_size/`, `src/mutos_strip/`,
`src/mutos_tsort/`, `src/mutos_lorder/`, `src/mutos_ed/`, `src/mutos_em/`,
`docs/C1_PORT_PLAN.md`,
`docs/C0_PORT_PLAN.md`, `src/mutos_cpp/README.md`, `src/mutos_ld/README.md`,
`src/mutos_cc/README.md`, `src/mutos_ar/README.md`,
`src/mutos_ranlib/README.md`, `src/mutos_make/README.md`, `src/mutos_nm/README.md`,
`src/mutos_size/README.md`, `src/mutos_strip/README.md`,
`src/mutos_tsort/README.md`, `src/mutos_lorder/README.md`,
`src/mutos_ed/README.md` and `src/mutos_em/README.md`) - are
checked against the originals, on every golden and on random input.

Requirements: Python 3 and the module `unicorn` (`pip install unicorn`)
for running the binaries; `capstone` (`pip install capstone`) only for
`c1dis.py`, `c0dis.py`, `cppdis.py`, `lddis.py`, `ccdis.py`, `c2dis.py`,
`ardis.py`, `ranlibdis.py`, `makedis.py`, `sizedis.py`, `stripdis.py`, `nmdis.py`,
`tsortdis.py`, `eddis.py` and `emdis.py`; a C
compiler (`$CC`, default `cc`) for `ccstub.c` (`cccmp.py`, `ccfuzz.py`).

## Files

| File | What it is |
|---|---|
| `mutosemu.py` | The emulator: loads a MUTOS `a.out` (0411 or 0407) into Unicorn, builds `crt0`'s argument stack and serves the system calls behind `crt0`'s two far-call trampolines (`Iscadr` → CS:0002, `Isgadr` → CS:0004, see `docs/MUTOS_C_ABI.md` §2.2) - `fork`/`exece`/`wait` faked, so that `cc` runs (see "Limits of the emulator"). Shifts and rotates by CL as the 8086 does them. Usable from the command line and as a module (with hooks on text offsets; `eof_limit` stops a program that reads the end of a file again and again; `on_exec` decides what an `exece` does). |
| `cctrace.py` | The original `cc`, traced: every `exece` with its `argv`, in order with what is written to stdout and stderr, and the exit status - the oracle for the port of `cc`. Traced, no pass runs (an existing file "exits 0"); with `--run` the original passes run too, as emulated a.outs from a MUTOS root of the originals (`--make-root` writes one), so the whole chain `cpp`, `c0`, `c1`, `c2`, `as`, `ld` runs. `goldens`: `cc -S`, `cc -P` and `cc -O -S` against the goldens they made on the hardware. |
| `check_real.py` | `goldens`: the real `cpp`, `c0`, `c1` and `as` against every golden; `coverage`: which rows of `c1`'s code tables the goldens use. |
| `c1tables.py` | Reads `c1`'s code tables (`regtab`, `efftab`, `cctab`, `sptab`) and `opdope[]`, `opntab[]`, `instab`, `branchtab` from the binary and writes them in `v7/cc/table.s` notation - the inverse of `v7/cc/cvopt.c`. |
| `c1_tables.txt` | Its output, kept in the tree as the readable reference (generated - `make check-realbin` checks it is current). |
| `c1map.txt` | A map of the stripped `c1`: every function's text offset, its `v7/cc` counterpart and how far it has been compared (`same`, `delta`, `x86`, `new`, `unread`), and the data offsets of the tables and globals. |
| `c1dis.py` | An annotated disassembly of `c1` - by function name from `c1map.txt` or by text range - naming calls, data and strings; the `libc.a` functions it names by matching `libc.a`'s objects against the text. |
| `c1tables.py --c` | The same tables as C for the port: `src/mutos_cc/c1port/c1tab.c` (generated, checked in; `--check-c` checks it is current). |
| `c1trees.py` | `mutos_c1` against the original on `.1`/`.2` pairs (default: every golden) at four depths: 1 the expression trees as read, 2 also after `optim()` (both taken out of the emulated memory and the port's `C1PORT_TREES` dump), 3 the `.s` with all of the original's traces on (`rcdab`), 4 the `.s`, the messages and the exit status. A refusal `invalid_goldens.txt` specifies counts apart. |
| `c0map.txt` | A map of the stripped `c0`: its 73 functions (v7's `c00.c`..`c04.c` in source order, then `libc.a` from text 4a1e) with their text offsets, how each compares with v7 (`same`, `delta`, `new`) and what the binary does differently, and the data offsets of the tables and globals - the port's memory image follows them. |
| `c0dis.py` | `c1dis.py` switched to `c0` (`c1dis.use('c0')`): the annotated disassembly by function name from `c0map.txt`. |
| `c0tables.py` | `--c`: the original `c0`'s initialized data segment as C - `src/mutos_cc/c0port/c0data.c` (generated, checked in; `--check-c` checks it is current); `--tables`: its keyword table, `opdope[]`, `cvtab[]`, `cvntab[]` and `ctab[]` in readable form. |
| `c0cmp.py` | `mutos_c0` against the original: the same `.i` to both, their `.1`, `.2`, messages and exit status compared byte for byte - `goldens` (all 137 `.i` goldens) or `files`. A refusal of the port counts apart: it must have written a prefix of the original's output, and where the original does not finish (it reads past the end of a file for ever, or a CPU fault stops it) the port must have refused. |
| `cppmap.txt` | A map of `cpp` - which kept its symbol table, so the names are the binary's: its functions (v7's `cpp.c`, `yylex.c` and `cpy.y` in source order, one new, then `libc.a` from text 26c6) with their text offsets, how each compares with v7 and what the binary does differently, and its data symbols - the port's memory image follows them. |
| `cppdis.py` | `c1dis.py` switched to `cpp` (`c1dis.use('cpp')`): the annotated disassembly by function name from `cppmap.txt`. |
| `cpptables.py` | `--c`: the original `cpp`'s initialized data segment as C - `src/mutos_cpp/cppdata.c` (generated, checked in; `--check-c` checks it is current); `--symbols`: its symbol table; `--tables`: its strings, `yylex()`'s tables and yacc's tables. |
| `cppcmp.py` | `mutos_cpp` against the original: the same command line in the same directory, the output (stdout or a file named on the command line), messages and exit status compared byte for byte - `goldens` (the source of each of the 137 `.i` goldens with `-P`, also against the golden, without `-P`, and into an output file) or `files`. A refusal of the port must have written a prefix of the original's output, also where the original does not finish (a CPU fault), and there the port must have refused; where both run into the limits (an endless expansion: 1 MB of output or 40M instructions; the port 5 s of CPU) their outputs must agree as far as the shorter goes (`endless`). |
| `cppfuzz.py` | Differential fuzzing of `mutos_cpp` with `cppcmp.py`'s comparison: random programs for every part of the preprocessor (macros with and without parameters, calls across lines with comments and strings in the actuals, conditionals and `#if` expressions with every operator and number base, character constants, includes with `" "` and `< >`, `-I` and a MUTOS root, `#line`, `__LINE__`, `__FILE__`, comments, backslash-newlines, odd bytes), random options (`-P`, `-C`, `-R`, `-D`, `-U`, `-I`, an output file, stdin), programs at cpp's limits (its string space, symbol table, pushback, the yacc stack, long tokens); `--mutate P` for the error paths. |
| `ldmap.txt` | A map of the stripped `ld`: its functions (v7's `ld.c` in source order, `bytrel()` new after `load2td()`, then `libc.a` from text 20c0) with their text offsets, how each compares with v7 (`same`, `delta`, `new`) and what the binary does differently, and the data offsets of its globals - the port's memory image follows them. |
| `lddis.py` | `c1dis.py` switched to `ld` (`c1dis.use('ld')`): the annotated disassembly by function name from `ldmap.txt`. |
| `ldtables.py` | `--c`: the original `ld`'s initialized data segment as C - `src/mutos_ld/lddata.c` (generated, checked in; `--check-c` checks it is current); `--strings`: its strings. |
| `ldcmp.py` | `mutos_ld` against the original: the same command line in two copies of the same directory with the same MUTOS root (`crt0.o`, `libc.a` at its `__.SYMDEF` time, `tmp/`, a case's own libraries); the messages, the exit status and every file left in the directory (bytes and mode; the temporary output name counted as one) compared - `goldens` (every assemblable `.s` golden of `tests/mutos_cc`, assembled by `mutos_as`, linked with twelve command lines), `cases` (hand-written: the messages, the options, `-l` names, archives, bad files, the tables' limits, the original's bugs) or `files`. A refusal of the port must have written a prefix of the original's messages, and where the original does not finish the port must have refused. `-r` and `-d` (the port's extension) are not compared; `tests/mutos_ld/check_rflag.py` checks them. `--mode corrected` runs the port in the corrected mode (`docs/RULES.md`): a difference is then allowed in the exit status, the messages and the files' modes - in the output's bytes where the log entry says `bytes=1` (LD-10), and no output where a correction ends the link with "Premature EOF" (LD-11) -, and only where the port's rule log has an applied rule of `ld` ("corrected"). |
| `ccmap.txt` | A map of the stripped `cc` (0407: text and data in one segment): its functions (v7's `cc.c` in source order, then `libc.a` from text 0fc6) with their text offsets, how each compares with v7 and what the binary does differently, and the addresses of its globals in the segment - the port's memory image follows them. |
| `ccdis.py` | `c1dis.py` switched to `cc` (`c1dis.use('cc')`; for a 0407 binary the data is indexed by its address in the segment): the annotated disassembly by function name from `ccmap.txt`. |
| `cctables.py` | `--c`: the original `cc`'s initialized segment - its text and data - as C, `src/mutos_cc/ccport/ccdata.c` (generated, checked in; `--check-c` checks it is current); `--strings`: its strings. |
| `ccstub.c` | A pass for `cccmp.py`: copied to every pass's place in the port's MUTOS root, it logs its path and arguments, marks its place in `cc`'s stdout and stderr, ends with the status a case gives it - or hands itself to `cccmp.py --pass`, which runs the pass for real - and else leaves the files the pass would write. |
| `cccmp.py` | `mutos_cc` against the original: the same command line in two copies of one directory, each with a MUTOS root of its own; the passes run (their MUTOS paths and arguments), what `cc` and the passes wrote to stdout and stderr before, between and after them, the exit status and the files left (in the directory and the root's `tmp/`; `cc`'s temporary names counted as one) compared. The original under the emulator, its passes traced (`cases`, `files`) or run as emulated originals (`run`, `files --run`); the port with `ccstub.c` as every pass, traced likewise, or running the emulated originals (`run`), or the ported tools (`programs`: against the original chain; `goldens`: the ported chain against the real-hardware goldens, with `mutos_c2`). A refusal of the port must have run and written what the original had up to there. |
| `ccfuzz.py` | Differential fuzzing of `mutos_cc` with `cccmp.py`'s comparison, the passes traced: random command lines of every option the original knows and some it does not (not `-1`, `-F`, `-H`, the port's extensions, which the original hands to `ld`), names of every kind (sources, objects, archives, absent files, names of 14 and 15 characters, long paths to short sources, which `cc` copies whole), the limits (`-D`, `-P`, files, `av[]`, `ts[]` and `malloc()`, `-K`, `-B`) and passes that fail or are killed. |
| `c2map.txt` | A map of the stripped `c2`: its functions (v7's `c20.c` and `c21.c` in source order, `reducelit()`, `source()`, `setcc()` gone, twelve new, then `libc.a` from text 3484) with their text offsets, how each compares with v7 (`same`, `delta`, `x86`, `new`) and what the binary does differently, and the data offsets of its globals - the port's memory image follows them. |
| `c2dis.py` | `c1dis.py` switched to `c2` (`c1dis.use('c2')`): the annotated disassembly by function name from `c2map.txt`. |
| `c2tables.py` | `--c`: the original `c2`'s initialized data segment as C - `src/mutos_cc/c2port/c2data.c` (generated, checked in; `--check-c` checks it is current); `--strings`: its strings; `--optab`: its opcode table. |
| `c2cmp.py` | `mutos_c2` against the original: the same command line in two copies of one directory - `c2 in out`, `c2 - in out` (the statistics), `c2 <in >out`, the hand-written ones -, the output, the messages and the exit status compared byte for byte - `goldens` (every `.s` golden of `tests/mutos_cc` three ways; the nine `11_kernel` outputs also against `tests/mutos_as/kernel_opt/`), `cases` (hand-written: the command lines, the input's form, the line buffer's end, long tokens and operands over the fixed buffers, many chunks, a large function, the heap's end, label numbers, the original's bugs) or `files`. A refusal of the port must have written a prefix of the original's output, and where the original does not finish the port must have refused; where both run into the limits their outputs must agree as far as the shorter goes (`endless`). |
| `c2fuzz.py` | Differential fuzzing of `mutos_c2` with `c2cmp.py`'s comparison. Generators: the real compiler's output for `c1fuzz.py`'s programs (`--gen c1fuzz`) and `fuzz_c.py`'s (`--gen fuzz_c`), through the ported chain; assembly in `c1`'s style made to reach every pass of `c2` (`--gen asm`: register moves and renames, `push`/`pop`, index patterns, constants, branches near and far, jumps to jumps, unreachable code, `.data`/`.bss`, several functions); `--gen mix` all three; `--mutate P` damages the cases (long operands and first tokens, odd bytes, lines deleted, doubled, swapped or cut, branches to undefined labels or to code, empty lines, a missing last linefeed, a line past the buffer). |
| `asmap.txt` | A map of the stripped `as`: its functions (crt0, `yyparse()` with the grammar's actions inline, as's own functions in three groups, then an old `libc.a` from text 4288) with their text offsets, the file of `src/mutos_as/` each is ported in and what the binary does that is a bug, and the data offsets of its globals - the port's names (`as` has no v7 counterpart). |
| `asdis.py` | `c1dis.py` switched to `as` (`c1dis.use('as')`): the annotated disassembly by function name from `asmap.txt`. |
| `astables.py` | `--c`: the original `as`'s initialized data segment as C - `src/mutos_as/asdata.c` (generated, checked in; `--check-c` checks it is current); `--strings`: its strings; `--optab`: its instruction table; `--grammar`: the grammar its parser's tables give (read from the tables by simulation); `--v30`: the parser's tables of the grammar with `-1`'s forms - `src/mutos_as/v30/v30tab.c` (`--check-v30`), made by `asgram.py`, whose tables for the original grammar are first proved to be the binary's. |
| `asgram.py` | An LALR(1) table generator that makes v7 yacc's tables (default reductions, packing): the grammar, the LR(0) automaton, the lookaheads, the actions with v7's conflict rules; the equivalence of two parsers in lockstep, a one-to-one map of states, and a simulation relation for a grammar that only adds to another. Used by `astables.py --v30`. |
| `ascmp.py` | `mutos_as` against the original `as`: the same command line in two copies of one directory, each with a MUTOS root of its own, every run put into a class (`same`, `obj-same`, `both-reject`, `PORT-REJECTS`, `PORT-ACCEPTS`, `OBJ-DIFF`; the flags say what else differs: status, stdout, stderr, files, bytes, mode, and `tmp`, the files left in the root's `tmp/`) - `goldens` (every source with a real-hardware golden object, the seven `v30_speculative` sources and every compiler `.s` golden, with `cc`'s `-gC` and with `-o` only), `cases` (hand-written: the output name, stdin, several inputs, a missing input, the options, syntax errors, the original's limits and bugs, the 80186 forms), `options` (the original against itself: what `-g`, `-C`, `-l`, `-e` change) or `files`. `--write FILE` saves the classes of the runs that are not `same`, `--check FILE` compares with such a file (`ascmp_goldens.txt`, `ascmp_cases.txt`: `make check-realbin`; a new or a vanished difference fails). Only refusals and `-1`'s report are left. |
| `asfuzz.py` | Differential fuzzing of `mutos_as` with `ascmp.py`'s classes; every serious case (`OBJ-DIFF`, `PORT-ACCEPTS`, `PORT-REJECTS`) is reduced to a minimal source and clustered by what each tool says; a case the original does not finish and the port takes is counted apart (`unfinished`). Generators: `insn` (one to six instructions of every form), `prog` (programs with segments, labels, data, assignments, expressions), `corpus` (lines of the corpus recombined), `cc` (the real compiler's output for random C programs, through the ported chain), `mix`; `--mutate P` damages the cases. `--words`: every instruction word of the original and of `-1` with up to 30 operand shapes, as a table. `--strict`: exit status 1 on a serious difference. |
| `armap.txt` | A map of the stripped `ar`: its 33 functions (v7's `ar.c` in source order, then `libc.a` from text 0f32) with their text offsets, all `same` as v7's, and the data (the strings, `pmode()`'s tables, `sys_errlist`, the BSS variables). |
| `ardis.py` | `c1dis.py` switched to `ar` (`c1dis.use('ar')`): the annotated disassembly by function name from `armap.txt`. |
| `artables.py` | `--c`: libc.a's `sys_errlist[]` of the `ar` binary as C - `src/mutos_ar/ardata.c` (generated, checked in; `--check-c` checks it is current); `--table`: the 41 texts. |
| `arcmp.py` | `mutos_ar` against the original: sequences of `ar` command lines and changes of the files (written, removed, touched, cut, bytes changed) run in two copies of one directory, each with a MUTOS root of its own (`tmp/` for the temporary files); the messages, the exit status and both trees - names, bytes and modes - compared after every step, the temporary names counting as one. `cases` (hand-written: every command and key, positions, `u`, `l`, names of every length, paths, odd sizes, owners above 127, times past 2038, damaged archives, the original's quirks `AR-01` .. `AR-04`) or `run ARG...`. A refusal of the port (status 125, a last line ending in "refused") counts apart, and so do `limits` and `slow`. |
| `arfuzz.py` | Differential fuzzing of `mutos_ar` with `arcmp.py`'s comparison: pools of files (sizes around the block edges, names past `DIRSIZ`, set-id and sticky modes, owners above 127, times to 2038 and past it), random commands with random keys and positions, files that change between the steps; `--mutate P` cuts the archive or changes bytes of it. |
| `ranlibmap.txt` | A map of the stripped `ranlib`: its five functions (v7's `ranlib.c`, `nm`'s code, then `libc.a` from text 0580), all `same` as v7's, and the data (`arp` and `exp` one behind the other, `tab[700]`, the strings). |
| `ranlibdis.py` | `c1dis.py` switched to `ranlib`: the annotated disassembly by function name from `ranlibmap.txt`. |
| `ranlibcmp.py` | `mutos_ranlib` against the original, which starts the original `ar` through `/bin/sh -c`: the emulator's faked `exece` hands the command to the original `ar` in the same directory; the port starts `$MUTOS_ROOT/bin/ar`, a link to `mutos_ar`. The `arcmp.py` comparison, with the clock-derived dates (the table's five seconds past the clock) taken as the same within a window. `cases` (the members of every kind, every message, the stdio slot leak, 700 and 701 symbols, tables already there, damaged archives, names the shell would split), `libc` (libc.a rebuilt from its 167 objects: the same bytes as the original archive but for `__.SYMDEF`'s date, group and mode) or `run ARG...`. |
| `ranlibfuzz.py` | Differential fuzzing of `mutos_ranlib` with `ranlibcmp.py`'s comparison: members generated by the fuzzer itself (symbols of every type and length, the four magic numbers and some that are none, cut tables, bytes after them, files that are no objects), names of 1 to 14 characters, `ar` commands between the `ranlib` runs; `--mutate P` damages the archive. |
| `makemap.txt` | A map of the stripped `make`: its 50 functions (v7's `main.c`, `doname.c`, `misc.c`, `files.c`, `dosys.c` and `gram.y`'s `yylex`, `retsh`, `nextlin`, `yyparse`), all `same` as v7's but `yyparse` (yacc's skeleton), `libc.a` from text 27cc, and the data (the tables at 0982, `builtin[]` at 03b2, `funny[]` at 0cfc, `qbuf` at 16c4). |
| `makedis.py` | `c1dis.py` switched to `make`: the annotated disassembly by function name from `makemap.txt`. |
| `maketables.py` | Reads yacc's eight tables and `builtin[]` (67 strings) out of the binary: `--table` prints them, `--c` writes `src/mutos_make/makedata.c`, `--check-c FILE` checks that file is current (in `make check-realbin`). |
| `makecmp.py` | `mutos_make` against the original: sequences of `make` command lines and changes of the files (written, removed, touched, cut) run in two copies of one directory with a MUTOS root of its own (fake `cc`, `as`, `ld`, `f77`, `yacc`, `lex`, `cpp`, `c0` in `bin/`, `tmp/`); the emulator's faked `exece` runs the host's program with the original's standard output and error, the port's `PATH` is the same; the messages, the exit status and both trees - names, bytes and modes - compared after every step, the path of the copy counting as one name. `cases` (hand-written: the description file and `-f`, every flag, rules and special targets, `::`, macros and their forms, the line syntax, syntax errors, prefixes, exit statuses and signals, the built-in rules, wildcards, archives of every kind) or `corpus` (the thirteen `tests/mutos_cc/*/Makefile.mutos` with the sources only, the made files newer and older, eight command lines each) or `run ARG...`. A refusal of the port (status 125, a last line ending in "refused") counts apart, and so do `orig-fails`, `endless` and `limits`. |
| `makefuzz.py` | Differential fuzzing of `mutos_make` with `makecmp.py`'s comparison: random makefiles (macros, `.SUFFIXES`, suffix rules, explicit rules with `:` and `::`, wildcards, archive members and entry points, `.DEFAULT` and the special targets, commands with prefixes, `;`, continuation, comments, CR LF) over a pool of files whose times tie, command lines with random flags, macros and targets, files that change between the runs; `--mutate P` damages the makefile for the error paths. |
| `sizemap.txt`, `stripmap.txt`, `nmmap.txt`, `tsortmap.txt` | Maps of the stripped `size` (one function), `strip` (three), `nm` (three, then `libc.a` from text 0678 with `qsort()`) and `tsort` (eight, then `libc.a` from text 03cc with `fscanf`): v7's functions, all `same` as v7's, `libc.a`'s functions linked in, and the data (the header buffers, the flags, `arp` and `exp`, the frame of `tsort`'s `main()`, `__sctab`, the strings). |
| `sizedis.py`, `stripdis.py`, `nmdis.py`, `tsortdis.py` | `c1dis.py` switched to `size`, `strip`, `nm` and `tsort`: the annotated disassembly by function name from the map. |
| `utilcmp.py` | `mutos_size`, `mutos_strip`, `mutos_nm`, `mutos_tsort` and `mutos_lorder` against the originals: cases of files and steps (command lines, with a standard input where there is one, and changes of the files) run in two copies of one directory, each with a MUTOS root of its own (an empty `tmp/` for `strip`'s temporary file, `bin/` for `lorder`'s tools), the messages, the exit status and both trees - names, bytes and modes - compared after every step; `nm` and `tsort` run a second time with both output streams on one pipe, to compare the order of their messages. `lorder` is a shell script: the original script runs under the host's `sh` with the emulated original `nm` (a wrapper in the case's root), and `lorder ... \| tsort` runs the emulated `tsort` on its output. `cases` (every object and archive of the tree - 76 `.o` goldens, `crt0.o`, `libc.a`, its 167 objects, executables linked from them - with every option, headers of every shape, damaged files, archives of odd sizes, the stdio slot leak, full disks, directories, graphs of every kind for `tsort`) or `run [--stdin] TOOL ARG...`. A refusal of the port (status 125, a last line ending in "refused") counts apart: what it wrote must be a prefix of what the original wrote. |
| `edmap.txt`, `emmap.txt` | Maps of the stripped `ed` (v7's `ed.c` with the two MUTOS changes, rebuilt byte for byte: the rebuild's symbol table, the status `v7` or `mutos` of each function) and `em` (no source: every function found by matching the original `ed`'s - `ed`, `ed+` changed, `new`, `screen`, `libc` - and em's data: the flags, the input buffer, the bss arrays one behind the other). |
| `eddis.py`, `emdis.py` | `c1dis.py` switched to `ed` and `em`: the annotated disassembly by function name from the map. |
| `edcmp.py` | `mutos_ed` and `mutos_em` against the originals: a case is a directory, a command line and the script on the standard input - a file (the editors seek it to its end after an error), and again through a pipe, which that seek cannot skip -, run in two copies with a MUTOS root each (`tmp/` for `/tmp/eXXXXX`); the standard output and error, the exit status, both trees (names, bytes, modes) and the root (the temporary file's process number taken out) compared. `cases` (every command of ed and em, the error paths, the 16-bit addresses, overruns, NUL and 8-bit bytes, a full temporary file, 4,000 lines; the kernel makefile's eddep scripts; em's options, "sure?", `z`, the screenfuls, `<`, `>`, `h`, `-r`, `fakeawk` on the real `mch.i`) or `run TOOL ARG... < script`. A refusal of the port counts apart (a prefix of the original's output); the original running out of instructions with the port refusing is a loop for ever of the original. |
| `edfuzz.py` | Differential fuzzing of the two with `edcmp.py`'s comparison: random files (tabs, control characters, for em 8-bit bytes) and scripts of every command, address form, regular expression and replacement, most through a pipe; `--tool ed\|em`. |
| `utilfuzz.py` | Differential fuzzing of the five with `utilcmp.py`'s comparison: objects and archives generated by the fuzzer itself (symbols of every type, names of 1 to 14 characters, bytes of 0200 and more, equal names and values, the four magic numbers and some that are none, cut tables), command lines with random options, graphs for `tsort` (DAGs, cycles, self-loops, odd data, items of up to 49 characters), `lorder` into `tsort`; `--mutate P` cuts or changes the files between the runs. |
| `ldfuzz.py` | Differential fuzzing of `mutos_ld` with `ldcmp.py`'s comparison: random objects (text and data words with every relocation kind, the pc-relative and byte-shift bits; external definitions in every segment, absolutes, undefined, commons, locals, "L" locals, file names, shared names, a spare byte, an odd size, no relocation bits, another magic), real `crt0.o` and `libc.a` members, archives plain, current and out of date - by name or through `-l` from the root -, random options; `--mutate P` damages files for the error paths; `--mode corrected` as `ldcmp.py`'s. |
| `c0fuzz.py` | Differential fuzzing of `mutos_c0` with `c0cmp.py`'s comparison. Generators: its own, declaration-heavy (storage classes, typedefs, structures, unions, enums, bit-fields, initializers, K&R parameters, blocks, labels, switches, the old `=+` operators, `\/` and `/\`, escapes, comments, `# line` lines, SOH markers), `c1fuzz.py`'s (`--gen c1fuzz`) and `fuzz_c.py`'s (`--gen fuzz_c`); `--mutate P` deletes, duplicates, swaps or inserts tokens, for the error paths. |
| `c1fuzz.py` | Differential fuzzing: random programs through `mutos_cpp` and the emulated real `c0`, then the emulated original `c1` against `mutos_c1` (depth 4 by default, 1 and 2 too). Generators: its own (every type, a structure with bit-fields, registers, calls, switches), `fuzz_c.py`'s (`--gen fuzz_c`), and long constant arithmetic at the edges of `lconst()`'s library paths (`--gen lconst`). The port's refusals are checked too: what it wrote before must be the original's, and where the original does not finish, the port must have refused. |

## Running

```sh
make check-realbin            # from the repo root: tables, goldens, coverage,
                              # mutos_c1 at depths 2-4 and a fuzz run,
                              # mutos_c0 on the goldens and two fuzz runs,
                              # mutos_cpp on the goldens and two fuzz runs,
                              # the original cc traced (cctrace.py goldens),
                              # mutos_cc against it (cccmp.py cases, run,
                              # programs, goldens; a ccfuzz.py run),
                              # mutos_c2 on the goldens, the cases and
                              # four fuzz runs,
                              # the original ld through mutos_root/
                              # (tests/mutos_root/check_root.py --realbin)
python3 tests/realbin/check_real.py goldens
python3 tests/realbin/check_real.py coverage --unused
python3 tests/realbin/c1trees.py --depth 4 --show 1
python3 tests/realbin/c1fuzz.py -n 1000 -s 7 --keep /tmp/c1diff
python3 tests/realbin/c1fuzz.py --gen lconst -n 300
python3 tests/realbin/c0cmp.py goldens
python3 tests/realbin/c0fuzz.py -n 2000 -s 7 --mutate 0.7 --keep /tmp/c0diff
python3 tests/realbin/c0dis.py fold
python3 tests/realbin/cppcmp.py goldens
python3 tests/realbin/cppfuzz.py -n 2000 -s 7 --mutate 0.3 --show 20 --keep /tmp/cppdiff
python3 tests/realbin/cppdis.py _subst
python3 tests/realbin/ldcmp.py goldens
python3 tests/realbin/ldcmp.py cases --show 100
python3 tests/realbin/ldfuzz.py -n 2000 -s 7 --mutate 0.5 --keep /tmp/lddiff
python3 tests/realbin/ldcmp.py cases --mode corrected --show 100
python3 tests/realbin/lddis.py _bytrel
python3 tests/realbin/cccmp.py cases --show 20
python3 tests/realbin/cccmp.py files -c -O x.c y.o   # one line, traced
python3 tests/realbin/cccmp.py files --run -o x x.c  # one line, passes run
python3 tests/realbin/ccfuzz.py -n 5000 -s 7 --keep /tmp/ccdiff
python3 tests/realbin/ccdis.py _copy
python3 tests/realbin/c2cmp.py goldens
python3 tests/realbin/c2cmp.py cases --show 100
python3 tests/realbin/c2cmp.py files - x.s     # one file, "c2 - x.s out"
python3 tests/realbin/c2fuzz.py -n 500 -s 7 --gen asm --keep /tmp/c2diff
python3 tests/realbin/c2fuzz.py -n 500 -s 7 --gen mix --mutate 0.5
python3 tests/realbin/ascmp.py goldens --check tests/realbin/ascmp_goldens.txt
python3 tests/realbin/ascmp.py cases --show 100
python3 tests/realbin/ascmp.py options
python3 tests/realbin/ascmp.py files -C -o x.o x.s   # one line, both runs in full
python3 tests/realbin/asfuzz.py -n 500 -s 7 --gen prog --keep /tmp/asdiff
python3 tests/realbin/asfuzz.py -n 500 -s 7 --gen cc --strict
python3 tests/realbin/asfuzz.py --words
python3 tests/realbin/c2dis.py _pushopt
python3 tests/realbin/arcmp.py cases --show 100
python3 tests/realbin/arcmp.py run rv x.a a.txt   # one command line, in a copy of the current directory
python3 tests/realbin/arfuzz.py -n 500 -s 7 --mutate 0.12 --keep /tmp/ardiff
python3 tests/realbin/ranlibcmp.py cases --show 100
python3 tests/realbin/ranlibcmp.py libc
python3 tests/realbin/ranlibfuzz.py -n 500 -s 7 --mutate 0.15 --keep /tmp/rldiff
python3 tests/realbin/ardis.py _copyfil
python3 tests/realbin/makecmp.py cases --show 100
python3 tests/realbin/makecmp.py corpus
python3 tests/realbin/makecmp.py run -n -f Makefile.mutos   # one command line, in a copy of the current directory
python3 tests/realbin/makefuzz.py -n 500 -s 7 --mutate 0.5 --keep /tmp/mkdiff
python3 tests/realbin/maketables.py --check-c src/mutos_make/makedata.c
python3 tests/realbin/makedis.py _doname
python3 tests/realbin/utilcmp.py cases -j 2 --show 100
python3 tests/realbin/utilcmp.py cases nm tsort
python3 tests/realbin/utilcmp.py run nm -pn x.o   # one command line, in a copy of the current directory
python3 tests/realbin/utilfuzz.py -n 500 -s 7 --mutate 0.3 --tool nm --keep /tmp/utildiff
python3 tests/realbin/nmdis.py _compare
python3 tests/realbin/tsortdis.py _index
python3 tests/realbin/edcmp.py cases -j 2 --show 100
python3 tests/realbin/edcmp.py cases em
python3 tests/realbin/edcmp.py run em -s t < script   # one command line, in a copy of the current directory
python3 tests/realbin/edfuzz.py -n 1000 -s 7 --tool em --keep /tmp/eddiff
python3 tests/realbin/emdis.py _rdchr
```

The ported tools run in the original mode here (`MUTOS_MODE=original`), whatever
their default - the corrected mode: each script's runner of the port (`run_port()` and the like)
puts it into the port's environment; `--mode corrected` of `ldcmp.py` and
`ldfuzz.py` chooses the corrected mode.

The original `cc` (`cctrace.py`):

```sh
T=tests/realbin/cctrace.py
python3 $T -O -o x x.c               # the passes cc would run, none run
python3 $T --run -o x x.c            # the whole original chain: x is linked
python3 $T --run --cwd dir -S x.c    # x.s in dir, c1's messages and status
python3 $T goldens                   # cc -S, -P, -O -S against the goldens
python3 $T --make-root /tmp/oroot    # a MUTOS root of the originals, to keep
```

Its output: `exec PATH ARGV...` per pass, `1| ...` and `2| ...` for
stdout and stderr, `exit N`; the temporary names `/tmp/ctm<k>XXXXXX`
(`--raw`: as they are). By default a fresh MUTOS root of the originals is
made for the run; `--root DIR` takes another (`mutos_root/`, say).

The passes one by one, the way `cc` runs them:

```sh
E=tests/realbin/mutosemu.py
python3 $E cpp -P x.c > x.i          # headers: relative to the current directory
python3 $E c0 x.i x.1 x.2
python3 $E c1 x.1 x.2 x.s
python3 $E as -o x.o x.s
python3 $E --root R ld -X /lib/crt0.o x.o -lc   # R: a root with lib/crt0.o,
                                     # lib/libc.a and tmp/ (cctrace.py --make-root)
```

`--cwd DIR` resolves the program's relative file names against `DIR`,
`--root DIR` its absolute ones (`/usr/include/...`) under `DIR`.

`c1` takes options after its three file names: `a`, `b`, `c`, `d`, `r`
switch on its own debug traces, written into the `.s` file - `b`: each
expression tree as read from the intermediate file, `a`: the same tree
after `optim()`, `r`: every `rcexpr()` call with its tree, `c`: every
`cexpr()` call with its tree, each emitted line followed by its tree's
operator and type, and the register returned, `d`: every `delay()` call;
`s<n>` sets the frame size from which a function calls `chkstk`
(default 100). For example `python3 $E c1 x.1 x.2 x.s rcd`.

## What the originals give

- The real `cpp` gives all 137 `.i` goldens (132 in `tests/mutos_cc`, 5 in
  `tests/mutos_cpp/c`), the real `c0` all 132 `.1`/`.2` goldens, the real
  `c1` all 132 `.s` goldens - with its messages exactly as
  `c1_errors.txt` and the round logs have them, and exit status 1 where
  it printed any - and the real `as` 75 of the 76 `.o` goldens.
- The 76th, `kernel_opt/mch_insw_outsw`, is not the real `as`'s output
  for its source: it is `mch.s` with two `.byte /6d` / `.byte /6f`
  replaced by `insw` / `outsw`, its `.o.golden` the real `mch.o`. The
  real `as` does not know those 80186 mnemonics and assembles each as an
  undefined external word, silently. `check_real.py` lists it apart.
- `c1` is v7's `c1` ported to the 8086: the same functions in the same
  order, the same data structures, and code tables in v7's own `cvopt`
  encoding with MUTOS assembler text. The goldens use 160 of the tables'
  496 rows (`docs/C1_PORT_PLAN.md`).

## The port of `c1` against it

- Every golden `.1`/`.2` pair: depth 1, 2, 3 and 4 identical on 131 of
  132; `fltprobe/p19_open3` refused after its 228 valid lines, as
  `invalid_goldens.txt` specifies (the original writes bytes past
  `regname[]` there). At depth 3 a STRASG's degree is compared as `#`:
  `getree()` never sets it, so the original's trace shows a leftover
  word.
- Differential fuzzing at depth 4 (`c1fuzz.py`, with the final build):
  6,000 programs of its own generator (seeds 1 to 6: char to double,
  pointers, a structure with bit-fields, register variables, calls,
  switches) - 5,151 identical, none different, 694 refused by the port on
  purpose, each refusal checked against the original (634 the register
  "after" AX, `p19_open3`'s case; 22 `ltof` of 0; 20 `xlongrel()`; 17 a
  long constant shift; 1 `regname[8]`), 16 where the original does not
  finish and the port refused, 139 the real `c0` rejects (the generator's
  own errors); 1,500 programs of `fuzz_c.py`'s generator - all identical;
  1,000 of long constant arithmetic (`--gen lconst`) - 929 identical, the
  rest rejected by the real `c0` (its own divide checks). Every difference
  found on the way was fixed in the port (the last one a library routine,
  `libc.a`'s `aldiv`, which is not C's division -
  `src/mutos_cc/c1port/c1lib.c`).
- ASan/UBSan builds of the port: no report on any golden at any depth nor
  on 500 more fuzz programs (seed 7: 426 identical, 59 refused as above,
  none different).

## The port of `c0` against it

- Every `.i` golden (137): `.1`, `.2`, messages and exit status
  identical.
- Differential fuzzing (`c0fuzz.py`, with the final build and emulator):
  5,800 programs - 2,000 of its own declaration-heavy generator (seed 21),
  2,000 of them mutated at the token level (seed 22), 600 each of
  `c1fuzz.py`'s and `fuzz_c.py`'s generators (seeds 23, 24) and 600 of
  `c1fuzz.py`'s mutated (seed 25) - 5,723 identical (`.1`, `.2`, messages
  and exit status), none different, 22 refused by the port, each checked
  against what the original wrote up to there (12 a member redeclared in
  a structure's list, C0-04; 10 a `goto` after a syntax error, C0-06), and
  55 on which the original does not finish, all refused by the port (33
  reading past the end of the file, C0-02; 22 an initialized array of
  zero-length elements, C0-03). 11,800 more programs (seeds 100 to 500, 9
  and 10; the emulator's division then still the 80386's) and 1,000
  through an ASan/UBSan build - no difference either
  (`docs/C0_PORT_PLAN.md`, sections 4 and 5;
  `docs/MUTOS_ORIGINAL_BUGS.md`, C0-01 .. C0-12).

## The port of `cpp` against it

- The source of every `.i` golden (137), with `-P`, without `-P` and into an output
  file: 411/411 identical - output, messages, exit status (`cppcmp.py goldens`); the
  original's `-P` output is also each golden.
- Differential fuzzing (`cppfuzz.py`), with the final port: 2,000 programs - seed 20
  (1,000 generated) and seed 21 (1,000, `--mutate 0.5`) -, no difference: 1,802
  identical, 33 refused, 130 on which the original does not finish (each refused by the
  port, its output a prefix of the original's), 35 endless in both. `make
  check-realbin` runs 200 of each (seed 1).
- The port's refusals are each checked against the original's prefix; the categories
  (`cppfuzz.py --show`): a frame array run past or read unwritten, an `#include` of a
  directory, a `#if` division the 8086 faults on, a wild pointer into libc.a's state -
  `src/mutos_cpp/README.md` and `docs/MUTOS_ORIGINAL_BUGS.md` (CPP-01 ..).

## The port of `ld` against it

- Every assemblable `.s` golden (131), assembled by `mutos_as`, linked with twelve
  command lines (`ldcmp.py goldens`): 1,572/1,572 the same - messages, exit status,
  the files left in the directory, bytes and mode.
- The hand-written cases (`ldcmp.py cases`: 91, 89 the same, 2 refused) and
  differential fuzzing (`ldfuzz.py`, 2,000 cases with and without damaged files:
  1,955 the same, 45 refused) - no difference; the refusals (an input that is a directory, an `lseek()` to a negative
  offset - `docs/MUTOS_ORIGINAL_BUGS.md`, LD-07) each checked against the original's
  messages. `make check-realbin` runs the goldens, the cases and 300 fuzz cases of
  each kind (seed 1). An ASan/UBSan build of the port: 1,000 more (seeds 5 and 6:
  976 the same, 24 refused), the goldens, the cases and `check_rflag.py` - no
  report, no difference.
- The original's bugs the cases demonstrate: `docs/MUTOS_ORIGINAL_BUGS.md`, LD-01 ..
- 96 hand-written cases (LD-09 to LD-11 and `-D -i` among them), every one the
  same; with `--mode corrected` the corrections of `ld` against the original - a
  different end only where the port's rule log says a rule was applied
  (`docs/RULES.md`).

## The port of `cc` against it

- `cccmp.py cases`: 177 command lines, the passes traced - 175 the same
  (the passes with their arguments, stdout and stderr around them, the
  exit status, the files left), 2 refused (`docs/MUTOS_ORIGINAL_BUGS.md`,
  CC-01: a pointer past the break).
- `cccmp.py run`: the construct corpus's programs, two command lines each
  from a cycle of nine, every pass the emulated original in both: 124/124
  the same. `cccmp.py programs`: the port with the ported passes against
  the original chain, `cc x.c` and `cc -O -o x x.c`: 124/124 the same
  (the same `a.out`, the same messages).
- `cccmp.py goldens`: the ported chain - `cc -S` 132/132 (`c1`'s messages
  and exit status included; `p19_open3` refused as
  `invalid_goldens.txt` says), `cc -P` 132/132, `cc -O -S` 9/9 with the
  original `c2`.
- `ccfuzz.py`: 6,000 cases - 1,000 with seed 1 (985 the same, 15 refused)
  and 5,000 with seed 2 (4,949 the same, 51 refused) -, no difference;
  every refusal is CC-01. An ASan/UBSan build: the cases, `run` and 2,000
  more fuzz cases (seed 5: 1,981 the same, 19 refused) - no report, no
  difference. `make check-realbin` runs 1,000 cases (seed 1).
- Thirteen mutants of the port, each with one small fault, checked how
  much the comparison sees: every one that can change what `cc` does is
  found; the four it does not find cannot (`strcat(kopt, ...)` for
  `strcat(kopt + 1, ...)`, a removal `dexit()` repeats, two orders of
  evaluation that cannot meet, a `malloc()` arena that ends up the same).
- The original's bugs the cases demonstrate: `docs/MUTOS_ORIGINAL_BUGS.md`,
  CC-01 ..

## The port of `c2` against it

- `c2cmp.py goldens`: every `.s` golden, 132 files three ways - `c2 in
  out`, `c2 - in out`, `c2 <in >out` -: 396/396 the same (the output, the
  statistics, the exit status); the nine `11_kernel` outputs are
  `kernel_opt/`'s.
- `c2cmp.py cases`: 66 hand-written cases - 59 the same, 6 where the
  original never ends and the port refuses (C2-01, C2-07: `dest()`'s and
  `iterate()`'s endless loops), 1 refused (a directory as the input).
- `c2fuzz.py`, no difference: the real compiler's output for random
  programs, through the ported chain - `c1fuzz.py`'s, 1,000 with seed 2
  (886 the same, 114 the chain does not compile) and 100 with seed 1 (92
  the same, 8), `fuzz_c.py`'s, 500 with seed 2 and 100 with seed 1 (all the
  same) -; assembly made for `c2`'s passes, 2,000 with seed 2 (1,997 the
  same, 3 where the original never ends: C2-07) and 100 with seed 1 (99 the
  same, 1 C2-07); damaged input (`--mutate 0.5`), 500 with seed 3 (382 the
  same, 49 refused - memory past the break, C2-03 -, 50 where the original
  never ends: 24 C2-01, 26 a lookup in the overwritten opcode hash table,
  C2-03; 19 not compiled) and 100 with seed 1 (81 the same, 12 refused, 5
  where the original never ends, 2 not compiled). `make check-realbin`
  runs 100 cases of each generator and 100 damaged ones (seed 1). An
  ASan/UBSan build of the port over every golden and 2,400 generated cases
  (seeds 11 to 13, plain and damaged): no report.
- The original's bugs the cases demonstrate: `docs/MUTOS_ORIGINAL_BUGS.md`,
  C2-01 .. C2-07.

## The port of `as` against it

`ascmp.py` and `asfuzz.py` demand the same of the port; what is left is
pinned:

- `ascmp.py goldens`: 432 runs, all `same`; of the 76 golden objects the original
  gives 75 and the port 75 (the 76th, `mch_insw_outsw`, has an 80186 instruction:
  76/76 with `-1`, `make test`).
- `ascmp.py cases`: 202 runs, 198 `same`; pinned: `option -1` (`obj-same`: the
  report of `-1` on stderr), `byte 0351, the original crashes` (AS-14 through
  AS-15; the port refuses at the system call through the far pointer written
  over), `floating overflow: the text past the frame` (AS-03: the message's
  text runs into `do_float()`'s frame, which holds what earlier calls left -
  refused) and `character constant, empty` (AS-16, `PORT-REJECTS`: the value
  is a byte of the stack - refused).
- `asfuzz.py`: `mix` 1,000 (seed 11, `--mutate 0.5`), `prog`
  2,000 (seeds 6 and 12), `insn` 1,000 (seed 7), `corpus` 1,400 (seeds 8 and
  13), `cc` 900 (seeds 1 and 14), `--words` (5,582 cells): every case the
  original finishes is the same; the ones it does not (AS-06, AS-09, AS-14's
  `0351`, crashes in the middle of a run) the port refuses. `make
  check-realbin` runs 300 cases of `cc`, of `mix` and of `mix --mutate 0.5`
  (seed 1) with `--strict`.
- `astables.py --check-c` and `--check-v30`: the data segment and `-1`'s
  parser tables are the generated ones.
- The original's bugs the cases demonstrate: `docs/MUTOS_ORIGINAL_BUGS.md`,
  AS-01 .. AS-17.

## The ports of `ar` and `ranlib` against them

- `arcmp.py cases`: 366 runs (90 hand-written cases) - every command and key,
  `u`, `l`, positions (`a`, `b`, `i`) found and not found, names of every
  length and path, odd sizes and block edges, modes, owners above 127,
  times from 1970 to past 2038, damaged and foreign archives, a key given
  256 times (AR-04), 65536 short reads (AR-05) - 364 the same, 2 refused
  (an opened directory).
- `arfuzz.py`, no difference: 300 with seed 1 (all the same) and 1,500 with
  seed 2 (1,499 the same, 1 limits); damaged archives (`--mutate 0.12`), 300
  with seed 1 (all the same) and 600 with seed 3 (598 the same, 2 limits);
  `make check-realbin` runs the seed-1 runs. Three classes are counted apart: `refused`
  (the port's refusals), `limits` (a damaged header that makes `ar` copy a
  member of a gigabyte or print one: the port is stopped by the harness's
  16 MB file size limit, as the original is by the emulator's) and `slow` (the same
  member costs the emulated original more than the instruction budget
  where the port, on the host, finishes; what the original said by then is
  a prefix of the port's, and a rerun with a budget of three billion
  instructions finished with the same messages).
- `ranlibcmp.py cases`: 146 runs (57 cases) - 139 the same, 6
  refused, 1 endless (a negative member size: neither finishes);
  `ranlibcmp.py libc`: libc.a rebuilt from its 167 objects by `mutos_ar rc`
  and `mutos_ranlib` is the original archive byte for byte but for
  `__.SYMDEF`'s date (five seconds past the clock), group and mode.
- `ranlibfuzz.py`, no difference: 150 with seed 1 (all the same) and 400
  with seed 2 (396 the same, 4 refused); damaged (`--mutate 0.15`), 150 with
  seed 1 (148 the same, 2 refused) and 400 with seed 3 (385 the same, 14
  refused, 1 slow); `make check-realbin` runs the seed-1 runs.
- The emulator was extended for them: `time` and `ftime` (the host's clock
  or the run's `now`; `tz` and `dst`, UTC by default), a `write` error is
  an errno (EFBIG for a file past a limit) and a short write returns its
  count, `open`/`creat` are unbuffered (`ar q x.a x.a` reads what it has
  appended), a file name's bytes are the host's (`os.fsdecode`).
- The original's bugs the cases demonstrate:
  `docs/MUTOS_ORIGINAL_BUGS.md`, AR-01 .. AR-05 and RL-01 .. RL-07.

## The port of `make` against it

- `makecmp.py cases`: 457 runs (307 hand-written sequences) - 430 the same,
  25 refused, 2 where the original does not finish (a command that expands to
  more than `string[2500]`, MK-06). The refusals are the cases of
  `docs/MUTOS_ORIGINAL_BUGS.md` MK-01, MK-02, MK-04 to MK-09, MK-12, the
  bytes of 0x80 or more and the words of a command past 199; what the port
  wrote before is lines of the original's, in order.
- `makecmp.py corpus`: 312 runs (39 sequences: the thirteen
  `tests/mutos_cc/*/Makefile.mutos`, three timestamp conditions) - all the
  same, the fake `cc -S`, `cpp -P > x.i` and `c0 x.i x.1 x.2` making the
  files the makefiles name.
- `makefuzz.py`, no difference: plain, 1,500 cases with seed 11 (1,377 the
  same, 123 refused) and 600 with seed 13 and six steps each (528 the same,
  72 refused); damaged (`--mutate 0.5`), 1,500 with seed 12 (1,363 the
  same, 137 refused). `make check-realbin` runs 300 cases each of the plain
  and the damaged-makefile run (seed 1). The classes besides *same*:
  *refused*, *orig-fails*, *endless*, *limits*, *DIFFERENT* and
  *BAD-REFUSAL* (the port refused, but wrote what the original did not).
- What the port does because the comparison showed it: a null `%s` prints `(null)`
  (`-p`, `-d`), an empty path name is the current directory, the 301st name of
  a rule ends in "Too many lefts" (it overruns `lefts[]` first, MK-03), and the
  judge's own fault with an empty message. The longest fuzz run added one
  of the comparator: `-d` prints `TIME(name)=<clock>` for a target a step has
  made, and when the second ticked between the original's run and the
  port's the lines differed (two false BAD-REFUSALs in 3,600 cases) - so a
  time within an hour of the run counts as `<now>`. The runs of the old, all-in-one
  makefile of `tests/mutos_cc` (477 lines, which ran out of memory on the
  hardware, MK-13) are the same in both.
- The emulator was extended for them: with `Emu.read_dirs` set, which only
  `makecmp.py` does, an opened directory (mode 0, a directory) is read as
  `struct direct` entries, 16 bytes each - `.`, `..`, then the names in byte
  order, those of more than 14 characters left out - and read again after
  `lseek(0)`; otherwise the `open()` fails as it did, which the pins of the
  other comparators (`ascmp_cases.txt`, `arfuzz.py`, `ranlibfuzz.py`) were
  made with. `c1dis.py` resumes after bytes it cannot decode (a jump table).
- The signal handlers are not compared (`intrupt()`, `enbint()`: the
  emulator cannot signal the program from outside, and `make` ignores SIGINT
  and SIGQUIT while it waits for a command).

## The ports of `nm`, `size`, `strip`, `tsort` and `lorder` against them

- `utilcmp.py cases`: 1,118 cases (a case is a directory and a few steps), 3,872
  runs of a tool - 3,729 the same, 125 refused, 18 where the original does not
  finish, no difference. By tool: `size` 294 cases (313 the same, 3 refused: a
  directory named as a file); `strip` 311 (636, 1: the same); `nm` 410 (2,504, 30
  refused: 17 an `fseek()` to a negative offset - NM-06 -, 8 the eighteenth file left
  open - NM-04 -, 3 a directory, 2 more symbols than `NM_MAXSYM`); `tsort` 89 (226
  the same, 90 refused: 78 an item that runs on into the `FILE` pointer of `main()`'s
  frame - TS-01 -, 5 a byte of 0200 or more - TS-02 -, 5 more graph than the heap
  model (`TS_HEAP`) holds - TS-04, TS-05 -, 2 a directory; 18 where the original ends in an invalid
  instruction - an item that overwrites `main()`'s return address); `lorder` 14 (50,
  1 refused: the `nm` under it). Every object and archive of the tree is among them:
  the 76 `.o` goldens, `crt0.o`, `libc.a` and its 167 objects, executables linked from
  them, each with every option; `tsort` on the chains of 1900, 1974 and 1975 pairs (the
  port's limit) and 2010 and 2011 (the original's); `lorder libc.a | tsort`.
- `utilfuzz.py` (`make check-realbin`: 300 cases, seed 1, plain and with
  `--mutate 0.3`): no difference
  in seeds 1 to 3 - 1,500 cases each at seed 2 (plain: 1,382 the same, 117 refused,
  1 where the original does not finish) and seed 3 (`--mutate 0.3`: 1,411 the
  same, 89 refused).
- The emulator's `Emu` needed nothing new. A refusal is the port's exit status 125
  and a last line ending in "refused"; the judge requires what it wrote before to be
  a prefix of what the original wrote. `lorder` runs the original script under the
  host's `sh` with the emulated `nm`; the process number the host's `join` puts into
  one of its messages is normalised, which the first fuzz run showed (one false
  DIFFERENT, the judge's).
- The `tsort` heap limit: measured on the original, 2010 pairs pass and 2011
  end "too many items", so about 56K of blocks fit; the port's `TS_HEAP` is
  0xD800, 1K short (0xA000 would refuse a chain of 1500 pairs the original
  sorts). Nothing else differed.
- `../mutos_binutils/check_tools.py` is the check that needs no emulator (in `make
  test`): sizes, symbol tables, `__.SYMDEF`, a stripped program and `lorder | tsort`
  against an independent reading of the a.out files - 30 checks.

## The ports of `ed` and `em` against them

- `edcmp.py cases`: 244 cases - 225 the same, 7 refused, 12 where the original loops
  for ever (it runs out of instructions or reads past the end of its input 20,000
  times) and the port refuses, no difference. The refusals: 4 writes past the bss
  arrays (a file name of 1200 characters, in a file and through a pipe, for both), 2
  the encryption of the temporary file (an `e` after `x`, through a pipe), 1 em's `o`;
  the endless ones: 4 an empty `\(\)` repeated by `\1*` (ED-05), 7 em's "sure?" at the
  end of the script (EM-05), 1 em's `z` reading the standard error (EM-06).
- `edfuzz.py` (`make check-realbin`: 400 cases each for ed and em, seed 1): no
  difference; seeds 1000 to 3999 (3,000 cases, half ed, half em): 2,919 the same, 1
  refused, 80 where em asks "sure?" for ever.
- The emulator's `Emu` needed nothing new; `edcmp.py` gives it a standard input
  that cannot be sought (a `BytesIO` whose `seek()` raises: `lseek()` answers
  ESPIPE) for the pipe cases, and `eof_limit` for the endless reads.
- What the comparison showed: em's failed substitution is "??"; the temporary
  file's path must not be kept in `mutos_path()`'s static buffer, which `h`'s path
  overwrites (the temporary file would be left behind). Nothing else differed.
- Not answered by the emulator, and checked by reading: the terminal (em's prompt
  reads 128 bytes at a time from one, its log and `-r` need one, the screen mode;
  `ioctl()` is always "not a tty"), `pipe()` and `dup()` (`|`, the encryption's
  `makekey`), `fork()` running the child (`!`). `../mutos_ed/check_editors.py` checks
  `!` and `|` of the ports (in `make test`).

## The other originals as oracles

What the first runs of the other originals showed (`../../docs/TOOLCHAIN_PLAN.md`,
section 5):

- **`c2`** runs as it is (`mutosemu.py c2 in.s out.s`). On the nine
  `tests/mutos_cc/11_kernel` `.s` goldens it gives
  `tests/mutos_as/kernel_opt/`'s `delay.s`, `prim.s`, `mem.s`, `pipe.s`,
  `nami.s`, `fio.s`, `v24.s`, `tty.s` and `amx.s` byte for byte - the
  optimized kernel sources are its output, which makes it the oracle
  for a port of `c2`.
- **`ld`** links with the real `crt0.o` and `libc.a`: `-lc` is opened as
  `/lib/libc.a`, then `/usr/lib/libc.a` (under `--root`); `-r` and `-d`
  are refused. The emulator serves the `fstat`, `link`, `umask` and
  `chmod` it asks for, so its output - written to `/tmp/lda<pid>`, then
  linked to the output name - is left to compare. A port of v7's `ld.c`
  differs from it by the text's padding (the original appends 6 bytes of
  `eb fe`, "jmp $"; v7 rounds up to 8), which is why `mutos_ld` is a port
  of the MUTOS binary (`docs/TOOLCHAIN_PLAN.md`, decision 5). With
  `libc.a` newer than its `__.SYMDEF` time it warns `out of date`; at
  that time, as in `mutos_root/`, it does not.
- **`cc`** forks and execs its passes. The emulator fakes
  `fork`/`exece`/`wait` (below) and `cctrace.py` traces `cc` - or runs the whole original
  chain with `--run`. Against the goldens it made on the hardware
  (`cctrace.py goldens`): `cc -S` 132/132 `.s` with `c1`'s messages and
  exit status where the hardware's transcripts have them, `cc -P` 132/132
  `.i`, `cc -O -S` 9/9 of `kernel_opt/`'s optimized kernel sources. The
  port of `cc` is checked against these traces ("The port of `cc` against
  it" above).
- **`as`**: the options it knows (`-o`, `-e`, `-g`, `-C`, `-l`) and its
  mnemonic table (the 8087 set, no 80186 mnemonic) - the basis of the
  differential fuzzer for `mutos_as` ("The port of `as` against it"
  above).

## Limits of the emulator

- Unicorn executes x86 code as an 80386. Where that changes what these
  binaries compute, `mutosemu.py` does what the 8086 (and the V30) does:
  a shift or rotate by CL takes all of CL, not its low five bits (`1 <<
  40` folded by `c0` was 256, not 0) - every shift by CL in the text that
  may run with CL >= 32 gets a hook that shifts as the 8086 for a
  register operand (a memory operand with CL >= 32 stops the run, not
  modelled); and a signed division whose quotient is -32768 (-128) is a
  divide error, as on the 8086, which the 80186 and the 80386 allow
  (`-32768 / 1`) - the run stops there, as at Unicorn's own faults.
  Instructions that cannot reach those cases (a shift after `mov cx,<n>`
  with n < 32, `cwd` / `mov cx,<n>` / `idiv cx` with |n| >= 2) get no
  hook unless a jump can enter them. Other 80386 behaviour that differs
  from the 8086 (`push sp`, the opcodes the 8086 does not have) is not
  modelled: an instruction that depends on it runs as on the 80386.
- System calls served: `exit`, `fork`, `read`, `write`, `open`, `close`,
  `wait`, `creat`, `link`, `unlink`, `exece` (and `exec`), `chmod`,
  `break`, `stat`, `lseek`, `getpid`, `fstat`, `access`, `kill`,
  `signal`, `ioctl` (always "not a tty"), `umask`, `time` and `ftime`, and
  `times` (every time 0); anything else gets `EINVAL` and a warning. `stat`/`fstat` give v7's `struct stat` from the
  host's (the longs high word first); `umask` is the emulated process's,
  starting from the host's, and `creat` applies it to a new file's mode.
- `fork`/`exece`/`wait` are faked: one process at a time. `fork` saves
  the parent and goes on as the child; the child's `exece` asks the
  `on_exec` hook (default: ENOENT if the file does not exist, else "exited
  0"; `cctrace.py --run` runs the program), and then - or at the child's
  `exit` - the parent is restored and its `fork` returns. Right for a
  parent that waits at once, as `cc` does; a parent that goes on while
  its child runs (a pipeline, `&`) is not modelled. A signal is delivered when the
  program `kill()`s itself (libc.a raises SIGFPE that way): a caught one
  through its handler, which is then reset to the default, as v7's
  kernel does; a default one ends the program (status 128 + the
  signal). CPU exceptions (a divide fault) are not turned into signals:
  the run stops with an error.
- On the command line, a program that stops without `exit()` (or runs
  past `--max-insns`) gives status 125 and a `mutosemu:` message.
- What a program `write()`s to a file is in the file however the run
  ends, as with the kernel: the host files are unbuffered (`ar q x.a x.a`
  reads what it has just appended) and are closed at the end of every run
  - buffered, a fault would lose up to 8 KB of an output file, and the
  port's output would look longer than the crashed original's. A `write()` that reaches a file size limit is
  short, as under Unix, and one at the limit fails with EFBIG.
- `open()` of a directory fails (ENOENT): the host cannot read one as a
  file, where MUTOS hands out its entries. `mutos_cpp` refuses such an
  `#include` rather than follow either. `Emu.read_dirs` can
  be set (`makecmp.py` does, for `make`'s `srchdir()`): then the open gives the
  entries - `.`, `..`, then the names in byte order as 16-byte `struct direct`
  entries, the inode number a host's (16 bits); writing fails (EISDIR). The
  order of the disk is not the host's.
- `break` is accepted as asked; the memory is the 64K data segment.
- Only `0407` and `0411` files; the binaries in `mutos/mutos_bin/` are all
  one or the other (of the toolchain `cc` is `0407`, the rest `0411`;
  `lorder` there is a shell script, no binary).
