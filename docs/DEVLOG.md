# MUTOS 1700 Cross-Compiler Toolchain — Development Log

This log is the durable, version-controlled home for the detailed technical
findings, debugging methodology and session-by-session history behind the
project - the "why" and "how we found out" for what `STATUS.md` and
`CLAUDE.md` state. `STATUS.md` is the authoritative *current-state*
tracker; when the two disagree, `STATUS.md` wins for the current state.
This log is a record: a part written at an earlier date says what was true
and known then, and is not re-verified every session.

Since 2026-10-20 the log is split into parts under [`docs/devlog/`](devlog/)
(the single file had grown past 9,000 lines). Every section kept its title,
so a reference elsewhere of the form "`docs/DEVLOG.md`'s *title*" - in code
comments, test sources or other documents - is found by searching this
index for the title. New findings go into the part they belong to, or into
a new part listed here.

---

## [Milestone 1 — `mutos_ld` (linker)](devlog/m1_ld.md)

The linker until its port (2026-10-22): archive support, the MUTOS deviations from the V7 `a.out`/`ld` format. The port: "The port of `ld`" in the part on the originals.

- Archive / `-l` implementation
- MUTOS-specific `a.out`/`ld` deviations from stock V7

## [Milestone 2 — `mutos_as` (cross-assembler)](devlog/m2_as.md)

The assembler: CPU reference (8086/80186/V30/80188), syntax, encodings, object format, implementation and bug-fix history, a difference from the original that real compiler output meets (`.comm` and a label of one name, 2026-11-30), CLI, debugging methodology.

- CPU reference (8086/80186/V30/80188)
- Assembly syntax
- Confirmed encoding facts
- Object file / relocation table format
- Implementation history
- Bug-fix history
- Found 2026-11-30, not changed: `.comm` and a definition of one name
- Opcode coverage audit
- CLI reference
- Auxiliary deliverables
- Debugging methodology (reusable)

## [Milestone 2 — `mutos_as`: floating constants (2026-09-27 to 2026-09-29)](devlog/m2_as_float.md)

The assembler's floating constants: `.float`/`.double`, the real conversion re-enacted and pinned by real-hardware probes.

- `mutos_as`: `.float`, `lea <reg>,<label>` - `08_float` assembles, links and runs (`mutos_as` extended and verified this session)
- Real-hardware confirmation: `-L` is a manual/binary mismatch, and the two open `.float`/`.double` gaps are closed (2026-09-28)
- `mutos_as`: zero `.float` and `.double` implemented (2026-09-28)
- `mutos_as`: the real conversion, re-enacted (2026-09-28)
- `mutos_as`: rounding pinned, zeros on both paths, and `libc.a`'s own `atof` as a second oracle (2026-09-29)
- `mutos_as`: the real product, zeros at exponent 0, and `libcatof.py` (2026-09-29)
- The overflow probes: `float_open/fltovf.s` and `fltsig.s` (2026-09-29)
- `mutos_as`: out of range - `ldexp` wraps, an overflow aborts (2026-09-29)

## [Milestone 3 — `mutos_cpp` (C preprocessor)](devlog/m3_cpp.md)

The preprocessor until its port (2026-10-22): golden generation command, the re-implementation's two bugs worth remembering, its output-line accounting rule. The port: "The port of `cpp`" in the part on the originals.

- The two bugs worth remembering
- Core output-line-accounting rule

## [Milestone 4 — `mutos_cc`/`mutos_c0`/`mutos_c1` (C compiler)](devlog/m4_foundations.md)

The compiler's groundwork: method, ABI headline findings, the `c0`/`c1` split, what building the corpus on real MUTOS 1700 hardware showed about its tools (`make`, `cc`, `find`).

- Method
- Headline findings (see `docs/MUTOS_C_ABI.md` for full derivation and citations)
- Open item
- `c0`/`c1` process split: decision and rationale
- MUTOS 1700 host-tooling findings

## [Milestone 4 — the hand-written `mutos_c0`/`mutos_c1` (history, until 2026-10-18)](devlog/m4_handwritten.md)

History until 2026-10-18: the hand-written `mutos_c0` (`c0_parser.c`) and `mutos_c1` (`c1_gen.c`), corpus category by category, with the byte-level derivation of the real compiler's output.

- `temp1`/`temp2` wire format: byte-level derivation (`mutos_c0`/`mutos_c1` built and verified this session)
- Local variables: byte-level derivation (`01_expr/01_intarith` — `mutos_c0`/`mutos_c1` extended and verified this session)
- Bitwise operators and the `*`/`#` immediate marker: byte-level derivation (`01_expr/02_bitwise` — `mutos_c0`/`mutos_c1` extended and verified this session)
- Relational/equality/logical operators and short-circuit codegen: byte-level derivation (`01_expr/03_rellogic` — `mutos_c0`/`mutos_c1` extended and verified this session)
- Shift operators: byte-level derivation (`01_expr/04_shift` — `mutos_c0`/`mutos_c1` extended and verified this session)
- Increment/decrement, pointers and arrays: byte-level derivation (`01_expr/05_incdec` — `mutos_c0`/`mutos_c1` extended and verified this session)
- Compound assignment operators, and a real lexer bug: byte-level derivation (`01_expr/06_compasgn` — `mutos_c0`/`mutos_c1` extended and verified this session)
- The `?:` conditional and `,` comma operator, plus a confirmed `ASSIGN`-value-consumer: byte-level derivation (`01_expr/07_ternary` — `mutos_c0`/`mutos_c1` extended and verified this session)
- `char`/`long`, casts, `sizeof`, and a new MUTOS-specific opcode: byte-level derivation (`01_expr/08_castsize` — `mutos_c0`/`mutos_c1` extended and verified this session)
- `02_long/02_muldiv` — `long` `*`/`/`/`%` via runtime helpers
- `03_ctrlflow` (all 7 files) — a real recursive-descent statement dispatcher, plus `02_long/01_addsub` falls out for free
- `04_funcs` (6 of 7 files) — function parameters, calls, local `static` variables, and function pointers
- `02_long/03_retval` and `04_funcs/06_regclass` — `long` return values and real register-variable allocation: byte-level derivation (`mutos_c0`/`mutos_c1` extended and verified this session)
- `05_arrptr` (4 of 7 files) — pointer-degree chaining, array subscripting, and two real `c1` register-allocation surprises: byte-level derivation (`mutos_c0`/`mutos_c1` extended and verified this session)
- `c1_gen.c` review: emission layer, register-occupancy guard, and the `09_abiprobe` `SETSTK` threshold (`mutos_c1` changed and verified this session)
- `05_arrptr/02_array2d` — 2-D arrays, `distrib()`, and the real constant-shift threshold (`mutos_c0`/`mutos_c1` extended and verified this session)
- String literals (`05_arrptr/05_arrofptr`, `07_strlibc`), `09_abiprobe/01_argvmain`, and six older `mutos_c1` bugs found on the way (`mutos_c0`/`mutos_c1` extended and verified this session)
- Evaluation order - the plan for `10_integ/05_matmul`
- Evaluation order - implemented for `10_integ/05_matmul` (`mutos_c1` extended and verified this session)
- Constant left operands, and semantic fuzzing (`mutos_c0`/`mutos_c1` fixed, `tests/mutos_cc/fuzz/` added, verified this session)
- Conditional evaluation: `&&`, `||`, `?:`, `,` and postfix `++`/`--` in conditions (`mutos_c1` fixed and verified this session)
- `char` element access, call arguments right to left, and `02_bubsort`'s comparison shapes (`mutos_c0`/`mutos_c1` extended and verified this session)
- `07_scope` - file-scope variables and block scope (`mutos_c0`/`mutos_c1` extended and verified this session)
- `10_integ/01_wordcount` - a file-scope char array, character constants, a char compared with a constant (`mutos_c0`/`mutos_c1` extended and verified this session)
- `06_struct` and `10_integ/03_linklist` - structs, unions, bit-fields, enums, typedefs; more `char` (`mutos_c0`/`mutos_c1` extended and verified this session)
- Test corpus: `tests/mutos_cc/11_kernel` added — real kernel driver golden
- `08_float` — floating point through libc's software floating-point runtime (`mutos_c0`/`mutos_c1` extended and verified this session)

## [Milestone 4 — floating point beyond the corpus: `libc.a`'s compiled C and the `fltprobe` rounds](devlog/m4_fltprobe.md)

History: floating point beyond the corpus - `libc.a`'s compiled C and the `fltprobe` rounds 1 to 13 against the hand-written `mutos_c1`; the real assembler on `p19_open3.s`.

- Floating shapes from libc.a's compiled C (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-09-29)
- The fltprobe goldens (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-09-29)
- The round-2 fltprobe goldens (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-10-02)
- The round-3 fltprobe goldens (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-10-02)
- The round-4 fltprobe goldens (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-10-02)
- The round-5 fltprobe goldens (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-10-03)
- The round-6 fltprobe goldens (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-10-04)
- The round-7 fltprobe goldens (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-10-04)
- The round-8 fltprobe goldens (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-10-07)
- The real assembler on `p19_open3.s` (real-hardware finding, 2026-10-07)
- The round-9 fltprobe goldens (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-10-09)
- The round-10 fltprobe goldens (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-10-10)
- The round-11 fltprobe goldens (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-10-10)
- The round-12 fltprobe goldens (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-10-10)
- The round-13 fltprobe goldens (`mutos_c0`/`mutos_c1` extended and verified this session, 2026-10-10)

## [Milestone 5 — Optimizer (`c2`) & NEC V30 (`-1`)](devlog/m5_c2_v30.md)

The optimizer and the NEC V30: why code compiled with `-1` must keep the ABI, why not `PREPARE`/`DISPOSE`, and where the three rules of 2026-11-08 go and why (the port of `c2` itself: the part on the original binaries and the ports).

- Hard constraint (settled)
- Evidence: the NEC V20/V30 manual
- `PREPARE`/`DISPOSE` vs. the discrete instruction sequence — real numbers
- Recommendation
- The rules for `c1` and `c2` (2026-11-08)

## [The original binaries and the ports of `c1`, `c0`, `cpp`, `ld`, `cc`, `c2`, `ar`, `ranlib`, `make`, `nm`, `size`, `strip`, `tsort`, `lorder`, `ed`, `em` and `as`](devlog/originals_and_ports.md)

The original binaries read and run under an emulator; the ports of `c1` and `c0`; the original `cc`, `ld`, `as`, `c2` and `cpp` as oracles; step 0 of the plan - `fork`/`exece`/`wait` faked, the traced `cc`, the original `ld` against `mutos_ld`, the MUTOS root (2026-10-20); the ports of `cpp` and `ld` (2026-10-22); the port of `cc` (2026-10-24); the port of `c2` (2026-10-25); the originals brought on 2026-10-25 - `make`, `ar`, `ranlib` and the other tools, the headers, the manual pages - and what they showed. The measurement of `mutos_as` against the original `as` (2026-10-25): the comparator and the fuzzer, what they found, bugs AS-04 to AS-14, and the recommendation on a port. The ports of `ar` and `ranlib` (2026-10-26): both v7's, what the representation and libc.a changed, what is refused, the comparators and their classes, a bug of the oracle and two more details of the original (`isatty()`'s `errno`, a 16-bit counter) that the fuzzer found, libc.a rebuilt from its objects, bugs AR-01 to AR-05 and RL-01 to RL-07. The port of `make` (2026-11-02): 49 of its 50 functions are v7's - found by compiling v7 with the project's own `cc` - and `yyparse()` is yacc's skeleton on tables read from the binary, the frames and the heap counted for the 64K segment, what the stack keeps (`$?`, `$*`), what the first runs found (`(null)`, the empty path, `lefts[300]`, a fault of the judge), the directory read that must not move the earlier pins, the clock in `-d`, the shell, the PATH and the absolute paths, bugs MK-01 to MK-13; and (2026-11-28) the host's process numbers above 32767, which the port had cut to 16 bits ("bad wait code" on the owner's machine). The ports of `nm`, `size`, `strip`, `tsort` and `lorder` (2026-11-02): the one stdio header they share (512-byte blocks, `main()` without `exit()` and the status it leaves), where the limits are - `nm`'s 20 stdio slots, `tsort`'s heap measured on the original (2010 pairs pass, 2011 fail) and its scan table -, `lorder` as the original script and the direction of its pairs, the independent check without an emulator, bugs SZ-01 to LO-03. The ports of `ed` and `em` (2026-11-02): `ed` is v7's `ed.c` with two changes, found by compiling v7 and diffing the binaries; `em`, which has no source, matched function by function against the rebuilt `ed`; the real-hardware chain `mch.i` - `em` - `mch.s` - `as` - `mch.o`; what the emulator cannot answer (the terminal, `pipe()`, `fork()`) and the script through a pipe; the kernel's makefile through `mutos_make`; bugs ED-01 to EM-13. The MUTOS kernel, cross-built (2026-11-07): its original makefile, unchanged, through `mutos_make` and the ported tools - first in a tree of the repository's own sources and stand-ins, where the goldens told what `arith.a` must hold, then on the project owner's tree: all 61 objects the real-hardware goldens, the kernel the original build's byte for byte. The port of `as` (2026-12-02): a binary without a v7 source read - yaccpar, its tables and the grammar they encode, an old `libc.a` -, an LALR(1) generator that makes the binary's own tables before it makes `-1`'s, and what the comparison found: the free memory below the stack, byte 0351 and the negative hash (AS-14, AS-15), AS-06 and AS-03 explained, the stale type of pass 2 (AS-17).

- Plan after round 13: read the original `c1` (2026-10-10)
- The original binaries (2026-10-12)
- The port of `c1` (2026-10-13)
- The port of `c0` (2026-10-14, 2026-10-18)
- The other originals as oracles (2026-10-20)
- Step 0 of the plan: the infrastructure (2026-10-20)
- The port of `cpp` (2026-10-22)
- The port of `ld` (2026-10-22)
- The port of `cc` (2026-10-24)
- The port of `c2` (2026-10-25)
- The originals of 2026-10-25
- The `mutos_as` measurement (2026-10-25)
- The ports of `ar` and `ranlib` (2026-10-26)
- The port of `make` (2026-11-02)
- The ports of `nm`, `size`, `strip`, `tsort` and `lorder` (2026-11-02)
- The ports of `ed` and `em` (2026-11-02)
- The MUTOS kernel, cross-built (2026-11-07)
- The port of `as` (2026-12-02)

## [Milestone 7 — the corrected mode and `-1`: the rules](devlog/m7_rules.md)

The plan of 2026-11-08, section 7: the bugs of the originals corrected in a corrected mode, 80186/V30 code behind `-1`, every change a rule (`docs/RULES.md`). Step F0 (2026-11-08): the names, how the mode and `-1` reach the passes, a rule's shape, the rule log and the accounting, what the diagnostic hooks found (C1-03 in the kernel's `amx.c`), longs in `fuzz_c.py` and the two bugs they found (C1-12, C1-13), the V30 forms and clocks in `x86sim.py`. Step F1 (2026-11-08): the corrections of `c1` - C1-03 (a copy of the name node), C1-06 (`jz .+8`, the loop skipped), C1-02 (a comma before the 0; a second way into C1-12), C1-01 (the test the fallback appends) -, and how what a correction computes is checked (`check_corrected.py`, `fuzz_c.py --mode`); the two bugs the file-scope fuzz found then (C1-14, C1-15). Step F2 (2026-11-09): the corrections of `ld` - LD-06 (raise, never lower), LD-08 (the original's `add()`), LD-09 (the rounding, with LD-08) -, how a link is checked (the end of a right link, `--mode corrected` in `ldcmp.py` and `ldfuzz.py`), and three more bugs of `ld` (LD-09, LD-10, LD-11). Step F3 (2026-11-09): the runtime of `libc.a` that compiled code calls, measured by `tests/libc_runtime/rtcheck.py` - why a checker of its own, what was expected (L-01, L-04, L-05 at run time), what reading the callers found (L-08 to L-13), the one only the long runs found (L-14), what is right, what goes to F3b. Step F3b (2026-11-09, 2026-11-11): the corrected copy of `libc.a` - the reconstruction of its members (`objsrc.py`, `L` labels and `-C` because the original has no numeric labels and `mutos_as` gets them wrong), the copy and `ld`'s LIBC-F, the corrections one patch each, the copy on whole programs, `arith.a` -; then `c1` and `as` following the copy (a rule per tool and bug, the rule log's held entries, what adding the triggers to the accounting found, `foldcheck.py`, 2\*\*127 and L-06); the kit for the check on the hardware (`hwkit.py`, a table of contents out of date after the copy) and its run on the A7100 with the V30 (2026-11-14). Steps V1 to V3 (2026-11-14, 2026-11-15): the three V30 rules - V30-PUSH in `c2` (its rule log by function), V30-SHIFT in `c1` (and `mutos_as`'s length of the form in pass 1), V30-IMUL in `c1` with the length `c2` counts -, the short jumps `mutos_as` now refuses, and why a shift in memory stays. Steps V4 and V4b (2026-11-15, 2026-11-21): the kit for the hardware, its run on the A7100 (V30 at 15 MHz) and the bus model that explains the times; the timing kit, whose run showed the three-operand `imul` as slow with a byte as with a word. The kernel with `-1` (2026-11-21, 2026-11-28): its guide and the check of its forms, then its boot on the A7100 - it works -, and why the plan's counts of the places were low. Step F4 (2026-11-30): what real code meets of the candidates (none), the owner's choice, C1-14 (C1-02's comma, the helpers shared) and C1-16, which its trigger found (the one node of `c1`'s 0 and 1, folded into) and its correction (a node of its own; `tail=1`, a range to the end of the output); C1-15 (the hook in `cbranch()`, where the relation is still known; the V30 rules' `met` lines out of `fuzz_c.py`'s tally); C1-05 (the real condition, `fpkeep` at the hoist; eight slots in `x86sim.py`'s floating-point stack); C1-09's documented form (DX:AX for an unsigned's conversion) and what the rest of C1-09 is (a shortage of registers); C1-07 (one count for both directions). Step F5 (2026-12-03): every check against the goldens and the originals given its mode first - found with a build of the tools whose default logs every run without one -, the checks of the modes against `tests/rules/modes.py`, then the one line; `-1` in the corrected mode in `check_v30.py`; the kernel: what the repository's sources say (`arith.a` alone), `kcmp.py -t -l` and `check_kernel_mode.py`; its boot on the A7100 (2026-12-05) - the owner's tree as the repository's sources said -, and why `kcmp.py -l` no longer counts the V30 rules. AS-20 (2026-12-13): `bc` and `bnc`, which branch on the opposite carry, an error in the corrected mode - why an error and not the other opcode, and why the slip is likelier than intent. The last open points (2026-12-13): the remaining bugs sorted by who meets them (step F6), a host's long names (CC-07), `atof.o` and `ecvt.o` compiled from v7's sources byte for byte, and `em`'s descent from Coulouris's "editor for mortals".

- Step F0: the shared infrastructure (2026-11-08)
- Step F1: the corrections of `c1` (2026-11-08)
- Step F2: the corrections of `ld` (2026-11-09)
- Step F3: the runtime measured (2026-11-09)
- Step F3b: the corrected copy of `libc.a` (2026-11-09; part 2, `c1` and `as` follow the copy, 2026-11-11; the kit for the check on the hardware, 2026-11-11; the check passed on the A7100 with the V30, 2026-11-14)
- Step V1: V30-PUSH, the first rule of `-1` (2026-11-14)
- Step V2: V30-SHIFT, and the length of a shift in `mutos_as` (2026-11-14)
- A short jump that does not reach: refused by `mutos_as` (2026-11-15)
- Step V3: V30-IMUL, and the length `c2` counts (2026-11-15)
- After V3: the external target, and no shift in memory (2026-11-15)
- Step V4: the kit for the hardware (2026-11-15; its run on the A7100 with the V30 at 15 MHz, 2026-11-21; the kit's clock 15 MHz, 2026-11-28)
- Step V4b: each form timed alone (2026-11-21; its run on the A7100 the same day: the three-operand `imul` as slow with a byte as with a word)
- The kernel with `-1`: the guide, and the forms checked (2026-11-21)
- The kernel with `-1` on the A7100 (2026-11-28)
- Step F4: the corrections the owner chose (2026-11-30)
- Step F4b: the corrections of `as` (2026-12-03)
- Step F5: the corrected mode the default (2026-12-03)
- AS-20: `bc` and `bnc` (2026-12-13)
- The last open points (2026-12-13)

## [Milestone 8 — `make install` and the manual pages](devlog/m8_install.md)

The plan's section 8 (decided 2026-12-05). `make install` (2026-12-05): why the tools are built a second time with the installed root compiled in (and not wrappers, nor a root found at run time), why the recipe has no `+` (`make -n install`), the libraries' times, the string `Mr` that gives a page the installed root, `RETIRED_MAN`, what uninstall leaves, and a check that stages with `DESTDIR` and moves into place. The manual pages (2026-12-06): the owner's choices, how each switch was taken from the binary and run, the assembly language read from the grammar and the bytes where the manual differs, and two findings (`as`'s `-g` on from the start, `bc`/`bnc` - since 2026-12-13 AS-20, Milestone 7).

- `make install` (2026-12-05)
- The manual pages (2026-12-06)

## [Recurring process lessons](devlog/process_lessons.md)

Lessons that apply to every milestone.
