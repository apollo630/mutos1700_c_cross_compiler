# Project Guide, Architecture Map & Blueprint

**Repository**: `git@github.com:apollo630/mutos1700_c_cross_compiler.git`
(HTTPS: `https://github.com/apollo630/mutos1700_c_cross_compiler.git` — use this in
sandboxes without SSH keys configured, e.g. `git clone https://github.com/apollo630/mutos1700_c_cross_compiler.git`).

> **For current, verified implementation status** (what's actually built, tested, and
> byte-confirmed against real hardware right now — including per-opcode coverage for
> `mutos_as`), see **[`STATUS.md`](./STATUS.md)**. This file (`CLAUDE.md`) describes
> the stable architecture, rules, and roadmap; `STATUS.md` is the living, session-
> verified status tracker and takes precedence whenever the two disagree on *current
> state* (as opposed to *intended design*). The decisions of 2026-10-20, 2026-10-25 and
> 2026-11-08 and the order of the work ahead are in
> **[`docs/TOOLCHAIN_PLAN.md`](./docs/TOOLCHAIN_PLAN.md)**.

> **⚠️ Known-incorrect external claim — check before accepting any user-supplied CPU
> spec**: a plausible-looking "80186 vs 8086 register/opcode/flag reference" has been
> pasted into new sessions at least twice now (most recently 2026-09-16) asserting
> that `PUSHF` pushes flag bits 12–15 as `0` on the 80186 vs. `1` on the 8086 — this is
> wrong; both push `1` in real mode (verified against the AP-186 app note;
> `docs/CPU_REFERENCE.md` keeps what the project uses of it and of NEC's manual). See
> `docs/devlog/m2_as.md`'s "CPU reference (8086/80186/V30/80188)" section for the full,
> confirmed 8086-vs-80186 differences before treating *any* such spec as a "binding
> reference basis," including when it's framed as general expert-persona priming
> rather than an explicit MUTOS task (see "AI Collaboration Persona & Rules" below).

## 📂 Directory Structure & Context

### Core Toolchain for the MUTOS1700 Cross C Compiler (`/src`)
* `/src/h/`: Core header files (`.h`). Contains shared definitions and system structures:
  `mutos_aout.h` (the `a.out` format) and `mutos_root.h` (the lookup of an absolute MUTOS
  path under the MUTOS root, `$MUTOS_ROOT` or the compiled-in default - for every tool),
  and since 2026-11-08 `mutos_mode.h` (the corrected mode - `-F`, `-H`, `MUTOS_MODE` -
  and the rule log, `MUTOS_RULELOG`, of `docs/RULES.md`).
* The rules directories (since 2026-11-08, `docs/RULES.md`): `/src/mutos_cc/c1rules/`,
  `/src/mutos_ld/ldrules/`, (since 2026-11-11) `/src/mutos_as/asrules/` and (since
  2026-11-14, step V1) `/src/mutos_cc/c2rules/` - one file
  per rule of the corrected mode or of `-1`, each reached through one hook line in the
  ported code (`c1port/`, `ld.c`, `as1.c`/`as2.c`/`as3.c`/`aslib.c`, `c2port/`), and a
  file of what the rules share
  (`c1rules.c`: the mode, `-1`, the rule log with its output ranges; `ldrules.c`: the
  mode; `asrules.c`: the mode and, since step F4b, the bytes checked in pass 2 that
  `-1` and AS-18 share; `c2rules.c`: the rule log of `c2`, by node and by
  function). Taking a rule out is deleting its file, its hook and
  its row in `docs/RULES.md`; `scripts/check_rules.py` checks that they agree.
* `/src/mutos_ld/`: Source code for the Mutos Linker - since 2026-10-22 a port of the
  original MUTOS 1700 `ld` read from its binary (v7's `ld.c` with the MUTOS deltas),
  running on an image of its data segment (`ld.h`), with `-r`/`-d` as a documented
  extension; `src/mutos_ld/README.md` has the original's behaviour, its deltas from v7,
  the extension and what the port refuses.
* `/src/mutos_as/`: Source code for the Mutos Assembler.
* `/src/mutos_cpp/`: Source code for the Mutos C Preprocessor - since 2026-10-22 a port of
  the original MUTOS 1700 `cpp` read from its binary, running on an image of its data
  segment (`cpp.h`); `src/mutos_cpp/README.md` has the original's behaviour, its deltas
  from v7 and what the port refuses.
* `/src/mutos_cc/`: Source code for the Mutos C Compiler. Contains the driver `mutos_cc` -
  since 2026-10-24 a port of the original MUTOS 1700 `cc` read from its binary
  (`src/mutos_cc/ccport/`, v7's `cc.c` with the MUTOS deltas), running on an image of
  its 64K segment, its passes found through the MUTOS root -, `mutos_c0` (front end -
  since 2026-10-18 a port of the original MUTOS 1700 `c0` read from its binary,
  `src/mutos_cc/c0port/`, see `docs/C0_PORT_PLAN.md`) and `mutos_c1` (back end - since
  2026-10-13 a port of the original `c1`, `src/mutos_cc/c1port/`, see
  `docs/C1_PORT_PLAN.md`), both verified byte-exact end-to-end against every golden of
  `tests/mutos_cc/` (62/62 of the construct corpus, the nine `11_kernel` files, the
  `fltprobe` probes) and against the emulated originals - see `src/mutos_cc/README.md`
  for the `temp1`/`temp2` wire format and the two ports. Also contains `dump_temp.py`, a
  standalone human-readable decoder for any `.1`/`.2` file (generated or golden) — see
  `src/mutos_cc/README.md`'s "Tooling" section, and Workflow Guideline 8 below for the
  rule that keeps it in sync with the wire format. The optimizer `mutos_c2` is since
  2026-10-25 a port of the original MUTOS 1700 `c2` read from its binary
  (`src/mutos_cc/c2port/`, v7's `c2` rewritten for the 8086 with new passes), running on
  an image of its data segment, libc.a's stdio included; `src/mutos_cc/README.md` has
  the driver's and `c2`'s behaviour, their deltas from v7 and what the ports refuse.
* `/src/libc_fixed/` (since 2026-11-09, step F3b of `docs/TOOLCHAIN_PLAN.md`): the
  corrected copy of `libc.a` that the corrected mode links (decision 14) - `orig/`, the
  sources of the runtime members it corrects, reconstructed so that `mutos_as -C` gives
  the original members byte for byte; `fixed/`, those sources with their corrections,
  each change marked with its bug (`docs/RULES.md`, "The corrected copy of `libc.a`");
  `fix_archive.py`, which replaces the members in place (the copy, built by `make` as
  the root's `lib/fixed/libc.a`, and the kernel's `arith.a`); `check_copy.py` (in `make
  test`). `ld -F` takes `lib/fixed/libX.a` for `-lX` (the rule LIBC-F). See its
  `README.md`.
* `/src/mutos_ar/` and `/src/mutos_ranlib/` (since 2026-10-26): Source code for the Mutos
  Archiver and the Mutos Archive Indexer - ports of the original MUTOS 1700 `ar` and
  `ranlib` read from their binaries (v7's `ar.c` and `ranlib.c` with the MUTOS
  representation: 26-byte archive headers, longs high word first, signed chars, libc.a's
  `perror`/`mktemp`/`ctime` and stdio slots); `mutos_ranlib` runs `bin/ar` of the MUTOS
  root as the original runs `ar` through the shell. Their READMEs have the behaviour,
  the deltas from v7 and what the ports refuse.
* `/src/mutos_make/` (since 2026-11-02): Source code for the Mutos Make - a port of the
  original MUTOS 1700 `make` read from its binary (v7's `make` with the MUTOS
  representation: 16-bit `int`s, signed chars, libc.a's stdio, `NLEFTS` 300; `yyparse()`
  is yacc's skeleton on tables generated from the binary, `makedata.c`). It runs the
  commands of a makefile through the host's `/bin/sh` with `$MUTOS_ROOT/bin` first in the
  `PATH`, so that `cc`, `as`, `ld`, `ar`, `ranlib` and `make` in a recipe are the MUTOS
  tools of the root. Its README has the behaviour, the deltas from v7, what the port
  refuses and why an absolute path in a recipe (`/lib/c0`) needs a macro on the command
  line.
* `/src/mutos_ed/` and `/src/mutos_em/` (since 2026-11-02): Source code for the Mutos Text Editor
  and the Mutos Extended Text Editor - ports of the original MUTOS 1700 `ed` (v7's `ed.c` with two
  MUTOS changes, which the project's own `cc -O -s` compiles to the original binary byte for byte)
  and of the original `em`'s line mode (the original `ed` with em's own `main()`, `commands()`, input
  reader, session log and commands; no source of it is known - it descends from George
  Coulouris's `em`, the "editor for mortals" -; its screen mode is refused, not needed), with the 8086's
  16-bit addresses, line table and bss arrays kept. The MUTOS kernel's makefile runs both. Their
  READMEs have the behaviour, the changes against v7 and ed, and what the ports refuse.
* `/src/mutos_nm/`, `/src/mutos_size/`, `/src/mutos_strip/`, `/src/mutos_tsort/` and
  `/src/mutos_lorder/` (since 2026-11-02): Source code for the Mutos Name List, Segment
  Sizes, Symbol Stripper, Topological Sort and Library Orderer - ports of the original
  MUTOS 1700 `nm`, `size`, `strip` and `tsort` read from their binaries (v7's sources
  with the MUTOS representation: 16-byte a.out headers, 12-byte symbols, 16-bit `int`s,
  libc.a's stdio, `qsort()` and `malloc()` in the 64K segment; `src/h/mutos_stdio.h` is
  the shared model of libc.a's stdio) and the original shell script `lorder`, which the
  host's `sh` runs with `$MUTOS_ROOT/bin/nm`. Their READMEs have the behaviour, the
  deltas from v7 and what the ports refuse.
* `/mutos_root/` (generated by `make` through `scripts/mutos_root.sh`, removed by
  `make clean`, ignored by git): the MUTOS root - a directory that mirrors the MUTOS
  file system (`lib/crt0.o`, `lib/libc.a` at its `__.SYMDEF` time, since 2026-11-09
  `lib/fixed/libc.a` - the corrected copy the corrected mode links -, the passes as
  symbolic links into `src/` - `lib/c0` .., `bin/as`, `bin/ld`, `bin/cc`, `bin/ar`,
  `bin/ranlib`, `bin/make`, `bin/nm`, `bin/size`, `bin/strip`, `bin/tsort`,
  `bin/lorder`, `bin/ed`, `bin/em` -, `usr/lib/`, `usr/include/` - the original headers, copied
  from `/mutos/mutos_include/usr/include/` (since 2026-10-25) -, `tmp/`); the tools look up every
  absolute MUTOS path under `$MUTOS_ROOT`, by default this directory
  (`docs/TOOLCHAIN_PLAN.md`, decisions 2 and 3; `src/h/mutos_root.h`).
* `/scripts/`: `mutos_root.sh` (fills the MUTOS root), `check_docs.py` (`make
  check-docs`, Workflow Guideline 6) and, since 2026-11-07, `kcmp.py`, which compares
  the objects and the kernel of a MUTOS kernel build with the real-hardware goldens of
  `/tests/mutos_as/kernel_opt/` or with another build (`docs/KERNEL_BUILD.md`, step 6);
  since 2026-11-08 `check_rules.py` (`make test`, `make check-docs`: the rules against
  `docs/RULES.md`) and `rulelog_summary.py` (a rule log summed up by rule - which hooked
  bugs a build, the kernel's for one, meets); since 2026-11-15 `v30report.py`, which sums
  the lines `as: -1: ...` of a build's log (the kernel with `-1`,
  `docs/KERNEL_BUILD_V30.md`); since 2026-11-21 with `--forms`, each source of the log
  compiled again with `-S`: as many 80186/V30 instructions as its report, each a form
  the kit of `v30kit.py` ran on the V30 (whose `V30_LINE` and `PROBED` are here); since
  2026-12-05 `install.sh` (`make install`, `make uninstall`; `docs/TOOLCHAIN_PLAN.md`,
  decision 17): the commands `mutos_cc` .. `mutos_em` in `$(BINDIR)`, an installed MUTOS
  root in `$(ROOTDIR)` (the passes as programs in its `lib/`, `tmp` a link to `/tmp`),
  the pages of `man/` in `$(MANDIR)/manN/` - the tools built again, in a temporary copy
  of `src/`, with the installed root compiled in.

### 🧪 Test Suites & Golden Masters (`/tests`)
* `/tests/mutos1700_crt0/`: MUTOS1700 C runtime startup code (crt0), includes `crt0.o.base64.txt`.
* `/tests/mutos1700_libc/`: MUTOS1700 libc.a, including all `*.o.base64.txt` object files and `libc.a.base64.txt`.
* `/tests/mutos1700_arith/`: the MUTOS kernel's `conf/arith.a` (`arith.a.base64.txt`, added by the
  project owner 2026-11-09) and its seven members: `locking.o` and the long helpers `aldiv.o`,
  `almul.o`, `alrem.o`, `ldiv.o`, `lmul.o`, `lrem.o` - `libc.a`'s byte for byte; make builds its
  corrected copy `src/libc_fixed/arith.a` (step F3b). See its `README.md`.
* `/tests/libc_runtime/`: `rtcheck.py` (`make check-runtime`, and in `make check-realbin`;
  since 2026-11-09, step F3 of `docs/TOOLCHAIN_PLAN.md`): the routines of `libc.a` that
  compiled code calls - the long helpers, `chkstk`, the conversions, the floating-point
  stack and its operations - each entry point called under `tests/realbin/mutosemu.py`
  against Python's arithmetic, every difference a model of a known bug
  (`docs/MUTOS_ORIGINAL_BUGS.md`, L-01 to L-05, L-08 to L-14); `--copy` (and
  `--archive`/`--fixed`) for the corrected copy of step F3b; `linkcheck.py` the copy on
  whole programs - the goldens linked with both archives run the same, and
  `triggers/*.c` (one program per correction) give the original's result with `cc` and
  C's with `cc -F`; `foldcheck.py` (since 2026-11-11) what `c1` folds against what the
  program computes at run time, with `cc` and `cc -F`; `hwkit.py` (since 2026-11-11) the
  kit for the check on the hardware - the triggers compiled by the original `cc`, linked
  by the original `ld` with the copy, every file predicted by the emulated originals. See
  its `README.md`.
* `/tests/mutos_as/kernel_nonopt/`: Golden Master test cases for the assembler (non-optimized builds), including `*.golden_base64.txt`. Also has `Makefile.mutos` (`noL`/`L` targets), written for the real-hardware `-L` experiment described below — see that entry for the outcome.
* `/tests/mutos_as/kernel_opt/`: Golden Master test cases for the assembler (optimized builds, `cc -O` - the original `c2`'s output - plus hand-written kernel assembler such as `mch.s`), including `*.golden_base64.txt`. Also has `Makefile.mutos` (`noL`/`L` targets), same purpose.
* `/tests/mutos_as/README.md` + `/tests/mutos_as/Makefile`: the real-hardware "-L" experiment (see `kernel_opt`/`kernel_nonopt` above and Rule 3's "Known, deliberate exception") — **concluded 2026-09-28**: the real `as` does not implement `-L` at all (`Unknown option L ignored`), so no `.oL` goldens were generated. See `STATUS.md`'s open item 6.
* `/tests/mutos_as/float_coverage/`: real-hardware goldens from eight hand-written `.float`/`.double` sources, which pinned down the real assembler's conversion (v7 `atof()` on the 56-bit double, `.float` = its high half, truncated, `libc.a`'s inexact product, a zero keeping what `fac` held, `ldexp`'s wrapped exponent byte - see `src/mutos_as/fltconst.h`). All eight are byte-identical and part of `make test`, as is `fltmodel.py`, an independent Python model of the conversion; `libcatof.py` is a second oracle: `libc.a`'s own `atof` under an 8086 emulator (`make check-libcatof`). See that directory's `README.md` and `STATUS.md`'s open item 7.
* `/tests/mutos_as/float_open/`: hand-written probes for the real `as` whose constants
  `mutos_as` still refuses — deliberately **not** in `make test`. No open probe at
  present: `fltsig.s` stays as evidence without a golden (the real `as` aborts on it,
  as `mutos_as` refuses it). Its `README.md` has the real output and how to add a probe.
* `/tests/mutos_as/libc_recon/`: real `libc.a` objects as assembler goldens, with
  sources **reconstructed** from their disassembly (`ldexp.s` → the real `ldexp.o`,
  byte for byte), plus `check_floatdat.sh`, which compares `.float` output with real
  `libc.a` constants. `tests/mutos_as/assemble_cc_goldens.sh` checks that every real
  compiler `.s` in `/tests/mutos_cc/` assembles - but those listed in
  `tests/mutos_cc/invalid_goldens.txt` (the real compiler's own invalid output),
  which `mutos_as` must refuse. See that directory's `README.md`.
* `/tests/mutos_as/v30_speculative/`: Speculative 80186/V30 opcode test cases (PUSHA/POPA,
  PUSH imm, INSB/OUTSB, ENTER/LEAVE, BOUND, IMUL-immediate, shift/rotate-with-immediate-
  count) covering every opcode `STATUS.md` lists as "implemented, no real corpus sample".
  **NOT Golden Master data** — no real MUTOS 1700 toolchain supports these opcodes
  (the original `as` has none of them), so these are cross-checked against an
  independent assembler (NASM) and disassembler (objdump) only. Do **not** name any
  file in here `*.o.golden` — that suffix is reserved project-wide for real
  hardware-linked references (see Workflow Guideline 2's `.o`-ambiguity caution below);
  use `*.o.crosschecked` instead if/when reference bytes are added. Since 2026-10-25 the
  opcodes are behind `mutos_as -1`; `v30_with_1.md5` and `../check_switches.sh` (in
  `make test`) pin that the seven sources give the recorded objects with `-1` and not
  without it. See this directory's own `README.md`.
* `/tests/mutos_cc/`: the K&R C construct-coverage corpus for `mutos_cc`/`mutos_c0`/
  `mutos_c1` - 62 small `.c` files across 11 numbered categories (`00_smoke/` …
  `10_integ/`) - with real-hardware goldens for every stage: `*.i.golden` (`cpp -P`),
  `*.1.golden`/`*.2.golden` (`c0`'s raw `temp1`/`temp2`, with base64 companions,
  captured directly via `/lib/cpp`+`/lib/c0`) and `*.s.golden` (`cc -S`). Beside it,
  three further directories with goldens of their own: `11_kernel/` (nine real,
  unmodified MUTOS 1700 kernel driver sources and their headers), `fltprobe/`
  (floating-point probe programs, fourteen rounds) and `fuzz/` (host-only random-program
  fuzzing, no goldens: `make fuzz`). The corpus's "N/62" figure counts only the 62.
  `check_driver.py` (in `make test`) runs the driver `mutos_cc` with the ported passes
  against the goldens (`cc -S`, `cc -P`, and `cc -O -S` on `11_kernel` against
  `tests/mutos_as/kernel_opt/`), links the construct corpus (`cc -o`, `cc -O -o`), and
  since 2026-12-13 compiles `libc_recon/` (v7's `ecvt.c`, and `atof.c` with MUTOS's
  changes) with `cc -O -c` into `libc.a`'s `ecvt.o` and `atof.o`, byte for byte.
  `invalid_goldens.txt` lists the goldens whose `.s` stops being valid assembly (the
  real compiler's own broken output, never edited), `c1_errors.txt` those for which the
  real `c1` printed messages. Three interchangeable ways generate the goldens on real
  MUTOS 1700 hardware: the GNU-make-only `Makefile`, one real-`make`-compatible
  `Makefile.mutos` per category (thirteen with those of `11_kernel/` and `fltprobe/`),
  and `gen_mutos.sh`. Every identifier and file name
  was checked against the real significant-character limits (see "Identifier length
  limits" below) and MUTOS 1700's `DIRSIZ`=14 (its `sys/dir.h`, `/mutos/mutos_include/`). Full detail: `tests/mutos_cc/README.md`
  and the READMEs of `fltprobe/` and `fuzz/`.
* `/tests/mutos_cpp/c/`: Golden Master test cases for the preprocessor (5 real MUTOS kernel
  `.c` files with their `.i.golden` reference output) plus the full header tree they
  include, `/tests/mutos_cpp/h/` - file for file the original kernel headers
  `/mutos/mutos_include/sys/h/` (compared 2026-10-25). Run via
  `/tests/mutos_cpp/run_goldens.sh`.
* `/tests/realbin/`: The original MUTOS 1700 toolchain binaries (`/mutos/mutos_bin/`) run on the modern
  host under an 8086 emulator (`mutosemu.py`, Python + `unicorn`): the real `cpp`, `c0`,
  `c1` and `as` reproduce the project's goldens there (`check_real.py`, `make
  check-realbin`, not part of `make test`), which makes them an oracle for any input;
  since 2026-10-20 also `c2` (it gives `kernel_opt/`'s optimized kernel sources),
  `ld` (to its output), and
  `cc` with `fork`/`exece`/`wait` faked - `cctrace.py` traces it, or runs the whole
  original chain, and gives the goldens back through it (`cc -S`, `-P`, `-O -S`). Also `c1`'s and `c0`'s maps, tables and annotated
  disassemblers, and the checks of the two ports against the emulated originals
  (`c1trees.py`, `c1fuzz.py`, `c0cmp.py`, `c0fuzz.py`), and since 2026-10-22 the same for
  `cpp` (`cppmap.txt`, `cppdis.py`, `cpptables.py`, `cppcmp.py`, `cppfuzz.py`) and `ld`
  (`ldmap.txt`, `lddis.py`, `ldtables.py`, `ldcmp.py`, `ldfuzz.py`), since 2026-10-24 for
  `cc` (`ccmap.txt`, `ccdis.py`, `cctables.py`, `cccmp.py`, `ccfuzz.py`, and
  `ccstub.c`, the pass that logs what the port runs), since 2026-10-25 for `c2`
  (`c2map.txt`, `c2dis.py`, `c2tables.py`, `c2cmp.py`, `c2fuzz.py`), since 2026-10-26 for
  `ar` (`armap.txt`, `ardis.py`, `artables.py`, `arcmp.py`, `arfuzz.py`) and `ranlib`
  (`ranlibmap.txt`, `ranlibdis.py`, `ranlibcmp.py`, `ranlibfuzz.py`), since 2026-11-02 for
  `make` (`makemap.txt`, `makedis.py`, `maketables.py`, `makecmp.py`, `makefuzz.py`), since
  2026-11-02 for `nm`, `size`, `strip`, `tsort` and `lorder` (`nmmap.txt`, `sizemap.txt`,
  `stripmap.txt`, `tsortmap.txt`, the `*dis.py` of the four, `utilcmp.py`, `utilfuzz.py`), since
  2026-11-02 for `ed` and `em` (`edmap.txt`, `emmap.txt`, `eddis.py`, `emdis.py`, `edcmp.py`,
  `edfuzz.py`), and
  the same measurement for `mutos_as`, a re-implementation (`ascmp.py`, `asfuzz.py`, the pinned
  `ascmp_goldens.txt`/`ascmp_cases.txt`). The
  emulator shifts by CL, and
  faults on a quotient of -32768, as the 8086 does, not as the 80386 Unicorn emulates.
  See its `README.md`, `docs/C1_PORT_PLAN.md` and `docs/C0_PORT_PLAN.md`.
* `/tests/mutos_ar/`: `check_libc.py` (in `make test`, no emulator): libc.a rebuilt from
  its 167 objects by `mutos_ar` and `mutos_ranlib` is the real archive byte for byte but
  for `__.SYMDEF`'s time, group and mode; `ar t`/`x`/`p`/`d`/`rb` on it, `ranlib` twice.
* `/tests/mutos_make/`: `check_corpus.py` (in `make test`, no emulator): the thirteen
  `tests/mutos_cc/*/Makefile.mutos` run through `mutos_make` and the ported tools of the
  MUTOS root, in scratch copies; every `.s`, `.i`, `.1` and `.2` they make is the
  real-hardware golden (the compiler's own invalid `.s` by their first lines), a second run
  does nothing, `clean` cleans. `check_pid.py` (in `make test`, since 2026-11-28): a
  makefile through `mutos_make` where the host's process numbers are above 32767 (a pid
  namespace of its own) - the shell, `execvp()`, `cc`, failing commands.
* `/tests/mutos_binutils/`: `check_tools.py` (in `make test`, no emulator): `mutos_size`,
  `mutos_nm`, `mutos_strip`, `mutos_tsort` and `mutos_lorder` (through the MUTOS root's
  `bin/`) on `crt0.o`, `libc.a` and a program the ported `cc` makes - the sizes and symbol
  tables as an independent reading of the headers gives them, `libc.a`'s `__.SYMDEF` as the
  table `nm -g` shows, a stripped program, `lorder libc.a | tsort` giving each member once.
* `/tests/mutos_ed/`: `check_editors.py` (in `make test`, no emulator): the MUTOS kernel's
  makefile (`kernel/conf.Makefile`, `kernel/fakeawk`, as the project owner gave them) run through
  `mutos_make` in a scratch kernel tree - the machine and option targets and `depend`, which edit it
  with `mutos_ed`, against an independent reading of their scripts, and the `mch` rule (`cc -P`,
  `mutos_em` with `fakeawk`, `cc -c`) against the real-hardware `mch.i`, `mch.s` and `mch.o`; the
  editors' shell commands. The whole kernel built with that makefile and the project owner's
  kernel tree (not in the repository) is `docs/KERNEL_BUILD.md`.
* `/tests/rules/`: `check_accounting.py` (in `make test`, since 2026-11-08): the corpus,
  the probes, the kernel sources of the tree and `fuzz_c.py`'s programs compiled with
  and without `-F`, `-H` and `-1`, the rule log on - every byte that differs must lie in
  an applied rule's logged range (`docs/RULES.md`, "The accounting"); `--report` lists
  the bugs the code meets. `check_corrected.py` (in `make test`, since step F1): each
  active correction's triggers under `x86sim.py` - the original's value in the original
  mode, C's with `-F`, and without a switch the default mode's (`tests/rules/modes.py`,
  since step F5) - and `fuzz_c.py --mode corrected`, every failure a bug not yet
  corrected (`docs/RULES.md`, "What a correction computes"); with `--realbin` (in `make
  check-realbin`) the triggers linked and run under `mutosemu.py`. Since step F2 also
  `ld`'s corrections (and since F4b `as`'s): links that end as the original's do in the
  original mode (with
  `--realbin` checked against the emulated original `ld`) and as a right link must with
  `-F` - and `tests/realbin/ldcmp.py`/`ldfuzz.py` take `--mode corrected`.
  `check_v30.py` (in `make test`, since step V1): each active V30 rule's triggers and
  generated programs of calls, of shifts (since step V2), of products (since step V3) and of `fuzz_c.py`, `c1`'s and `c2`'s code under `x86sim.py` - the
  same values with `-1` as without (`docs/RULES.md`, "What `-1` computes"); with
  `--realbin` the triggers linked and run under `mutosemu.py`; in the original mode and,
  since step F5, with fewer programs in the corrected mode (`--mode corrected`).
  `check_kernel_mode.py` (in `make test`, since step F5): five real kernel sources and
  `mch` through the kernel's makefile in each mode, `scripts/kcmp.py -t -l` accounting for
  every difference by the rule log (`docs/KERNEL_BUILD_CORRECTED.md`); since 2026-12-05
  also with `-1` in both builds, where the V30 rules account for nothing; the owner's
  build and boot of the corrected kernel, 2026-12-05: `hwlog_2026-12-05.txt`. `modes.py`:
  the mode the checks expect as the default.
  `check_v30report.py` (in `make test`, since 2026-11-21): four real kernel sources
  built with `-1` through the kernel's makefile (`mutos_make CFLAGS=...`), and
  `scripts/v30report.py` on the log - its sum and `--forms`.
  `v30kit.py` (since 2026-11-15, step V4): the kit for the check of the 80186/V30 code
  on the hardware - a probe of every form the rules write, a program per rule as 8086
  code and as V30 code, timing programs, `v30check.sh`, every line predicted in Python
  and printed so under `mutosemu.py`; `--check` (in `make check-realbin`) is the
  prediction alone. Run on the owner's A7100 2026-11-21 (`hwlog_2026-11-21.txt`).
  Its timing programs are set by the V30's clocks at 15 MHz (`--mhz`; until
  2026-11-28 at the 4.9152 MHz of the A7100's original 8086); so run again on
  2026-11-28, under the kernel built with `-1` (`hwlog_2026-11-28.txt`: the kernel's
  build checks, the kit's log, the owner's report of the boot).
  `v30bus.py` (since 2026-11-21): the kit's timing programs under a model of the
  owner's bus (the V30 at 15 MHz, wait states, the queue), beside the measured times;
  `--measured` counts the clocks step V4b measured where the V30 differs from the NEC
  manual (`v30bus.A7100`; `docs/CPU_REFERENCE.md`).
  `v30time.py` (since 2026-11-21, step V4b): the timing kit - each form of `-1` and the
  8086 code it replaces timed alone on the hardware; `--analyze` turns the machine's
  log into clocks; `--check` (in `make check-realbin`) builds it and runs it under
  `mutosemu.py`. Run on the owner's A7100 2026-11-21 (`hwlog_v4b_2026-11-21.txt`).
* `/tests/install/` (since 2026-12-05): `check_install.py` (in `make test`) runs
  `scripts/install.sh` into a temporary prefix, staged with `DESTDIR` and moved into
  place: the files, the installed root compiled into the tools (and the build tree's
  nowhere), the installed tools - `MUTOS_ROOT` unset - giving the build tree's bytes,
  and `uninstall`, which leaves a library put into the root alone. See its `README.md`.
* `/tests/mutos_root/`: `check_root.py` (in `make test`) checks `mutos_root/` - its
  `crt0.o`/`libc.a` against the references, `libc.a`'s time, the links, the headers
  (and that a program with `<stdio.h>` compiles through them) -, the lookup of
  `src/h/mutos_root.h` (`rootpath_test.c`), and that `mutos_ld` (with `--realbin` also
  the emulated original `ld`) links through it without "out of date".
* `/tests/mutos_ld/`: `check_rflag.py` (in `make check-realbin`) checks `mutos_ld`'s
  extension `-r`/`-d`, which the original refuses: programs linked through a
  relocatable object must run as the same programs linked at once. The golden
  reference binaries (`myhello`/`idhello`) the earlier `mutos_ld`'s verification
  rested on are missing and will not come (the owner, 2026-12-13); the port of `ld`
  is checked against the emulated original
  instead (`/tests/realbin/`), and its `-i` output against a real-hardware link by the
  MUTOS kernel (2026-11-07, `docs/KERNEL_BUILD.md`). See its `README.md` and
  `STATUS.md`'s Open Items.

### 📜 Legacy & Reference (`/v7`, `/mutos` & Documentation)
* Licensing: `LICENSE` (MIT, the project's own work; its first lines point to
  `NOTICE.md`), `LICENSES/Caldera.txt` (UNIX V7), and `NOTICE.md`, which says which file
  is under which terms (Workflow Guideline 12).
* `/mutos/`: every original file from MUTOS 1700, in one directory since 2026-10-25 (until
  then `/mutos_bin/` at the top) - reference data under the Golden Master Integrity rule
  (Workflow Guideline 2): never regenerate, re-encode or alter it. See its `README.md`.
  * `/mutos/mutos_bin/`: the original binaries from the hardware, as base64 text
    (`*.golden.base64.txt`): the toolchain (`as`, `c0`, `c1`, `c2`, `cc`, `cpp`, `ld`),
    which `/tests/realbin/` runs, and since 2026-10-25 `make`, `ar`, `ranlib`, `nm`,
    `size`, `strip`, `tsort`, the shell script `lorder` and the editors `ed`, `em`. See
    its `README.md`.
  * `/mutos/mutos_include/`: the original header files - `usr/include/` (with `sys/` and
    `local/`), which `make` copies into the MUTOS root, and the kernel's `sys/h/`.
  * `/mutos/mutos_man/`: original manual pages (German): `as`, `cc`, `ld`, `make`, `ar`,
    `ranlib`, `lorder`, `tsort`, `nm`, `size`, `strip`, `ed` (section 1), `a.out`, `ar`,
    `types`, `filsys` (section 5).
* `/v7/cc/`: Reference source code from Research Unix Version 7 C compiler.
* `/v7/cpp/`: Reference source code for the fast V7 C preprocessor (John F. Reiser, 1978)
  - the original MUTOS `cpp` is a later version of it; the skeleton of `mutos_cpp`'s port.
* `/v7/ld/`: Reference source code from Research Unix Version 7 Linker, but in part with
  MUTOS 1700 headers (`a.out.h` is MUTOS's x.out header `sys/h/a.out.h`, `types.h`
  MUTOS's; v7's own `a.out.h` is `v7_a.out.h`).
* `/v7/libc/gen/` (since 2026-12-13): v7's `atof.c` and `ecvt.c`, the sources of
  `libc.a`'s `atof.o` (with MUTOS's changes) and `ecvt.o` (`tests/mutos_cc/libc_recon/`).
* `/v7/make/`, `/v7/ar/`, `/v7/ranlib/`, `/v7/nm/`, `/v7/size/`, `/v7/strip/`,
  `/v7/tsort/`, `/v7/ed/` (since 2026-10-25): Reference source code of the Version 7
  tools whose MUTOS binaries are in `/mutos/mutos_bin/` - the scaffolds for their ports
  (Milestone 6). Their header copies are partly v7's, not MUTOS's (`a.out.h`, `types.h`,
  `errno.h`, `setjmp.h`, `sgtty.h` differ from `/mutos/mutos_include/usr/include/`;
  `docs/devlog/originals_and_ports.md`, "The originals of 2026-10-25").
* `/docs/`: Architecture notes, specifications, and design documents.
  * **`docs/TOOLCHAIN_PLAN.md`**: the plan from the compiler passes to a complete cross
    toolchain - the decisions of 2026-10-20 (MUTOS root, ports of `cpp`, `ld`, `cc`,
    `c2`, `ar`, `ranlib`, the `-1` switch, MUTOS makefiles), of 2026-10-25 (the
    headers in the root; `make` and the other tools ported) and of 2026-11-08 (section
    7: the corrected mode, the corrected copy of `libc.a`, 80186/V30 code behind `-1` -
    stages F and V) and the order of work.
  * **`docs/KERNEL_BUILD.md`** (since 2026-11-07): building the MUTOS 1700 kernel with
    the cross toolchain and its original, unchanged makefile, step by step - the result
    is the original kernel byte for byte. **`docs/KERNEL_BUILD_V30.md`** (since
    2026-11-21): the same kernel with `-1`, for the NEC V30 - the build, its checks, the
    test medium, the boot and what to bring back (step V4); built and booted on the
    owner's A7100 on 2026-11-28 - it works. **`docs/KERNEL_BUILD_CORRECTED.md`** (since
    2026-12-03, step F5): the kernel in the corrected mode, the default since F5 - built
    with the corrected `arith.a` and the rule log, every difference from the original
    build accounted for by `scripts/kcmp.py -t -l`, the boot (and the same with `-1`);
    built and booted on the owner's A7100 on 2026-12-05 - it works.
    Since F5 the original kernel is built with `MUTOS_MODE=original`.
  * **`docs/RULES.md`** (since 2026-11-08): the register of the rules of the corrected
    mode and of `-1` (`docs/TOOLCHAIN_PLAN.md`, section 7) - each rule's file, hook,
    state and bug -, the switches and variables, the rule log and the accounting.
  * **`docs/PROJECT_MEMORY.md`** (since 2026-11-07): the working agreements with the
    project owner, the owner's local setup and the context that sessions used to keep in
    Claude's conversation memory - read at session start (Session-Start Protocol), and
    kept in sync with that memory (Workflow Guideline 11).
  * **`docs/DEVLOG.md`**: the index of the development log, whose parts are in
    `docs/devlog/` - the detailed technical reference and debugging history (CPU/encoding
    facts, bug-fix history, debugging methodology, recurring process lessons) for every
    milestone, the durable, version-controlled home for this kind of dense detail, since
    it doesn't fit well in Claude's conversation-memory system. `STATUS.md` remains the
    authoritative *current-state* tracker; the log is the *why/how-we-found-out* behind
    it and is not re-verified every session the way `STATUS.md` is.
  * **`docs/history/`**: session records moved out of `STATUS.md` and
    `src/mutos_cc/README.md` on 2026-10-20 (the hand-written compiler, the floating
    constants of `mutos_as`), unchanged - true when written.
  * **`docs/MUTOS_ORIGINAL_BUGS.md`**: Every bug found in the original MUTOS 1700
    binaries (`c0`, `c1`, `as`, `ld`, `cpp`, `cc`, `c2`, `ar`, `ranlib`, `make`, `nm`, `size`, `strip`, `tsort`, the script `lorder`, `libc.a`, `ed`, `em`)
    in one place - symptom, trigger, mechanism with its offset in
    the binary, evidence (golden, emulator run, or code reading only), what this
    project's tool does with it (reproduced / refused / modelled) and a fix idea - for
    fixing them later. Kept current by Workflow Guideline 9.
  * **`docs/MUTOS_C_ABI.md`**: The real MUTOS 1700 C function calling convention and
    C-runtime startup/cleanup behavior (stack frame layout, register save rules,
    `long`-splitting, `crt0`/`exit()` sequence), reverse-engineered byte-for-byte from
    real hardware-linked `crt0.o`/`libc.a`/kernel `.s` objects.
  * **`docs/C1_PORT_PLAN.md`**, **`docs/C0_PORT_PLAN.md`**: how `c1` and `c0` were
    ported from their binaries - the method the next ports follow.
  * **`docs/MUTOS_ORIGIN.md`** (since 2026-12-20): where MUTOS 1700 comes from - the
    V7 kernel with code of an early XENIX-86 and System III's `struct var`, the
    commands as V7 sources compiled with the MUTOS compiler (five rebuilt byte for
    byte), the compiler's XENIX-86 run-time conventions, why it is not Venix/86 -
    with its evidence and sources.
* `/man/`: Manual pages for the Linux Cross-Compiler toolchain components (written
  2026-12-06 - Workflow Guideline 10; `docs/TOOLCHAIN_PLAN.md`, decision 18): a page
  per command in section 1 (`mutos_cc.1` with the passes, .. `mutos_em.1`),
  `mutos_a.out.5`, `mutos_ar.5`, `mutos_as.7` (the assembly language) and
  `mutos_intro.7` (the MUTOS root, the modes, the C library); `make install` puts
  each `man/*.N` into `$(MANDIR)/manN/` (`docs/TOOLCHAIN_PLAN.md`, section 8.2).

---

## 🎯 Project Background & Goal
The objective is to develop a historically accurate Cross-Compiler Toolchain under modern Linux (x86_64) that generates executable binaries for the **MUTOS 1700** operating system.
* **Target System**: MUTOS 1700 ran on the East German Robotron A7100 and A7150 office computers.
* **Compatibility**: Based on **Version 7 Unix (V7)**, whose system call numbers and `a.out` object format it keeps, but running on an x86 16-bit architecture (Intel 8086 / NEC V30 Real Mode) instead of the PDP-11.
* **Codebase**: Built upon the original Unix V7 source codes by Dennis Ritchie (`cc`, `as`, `ld`) and, since the ports of `c1` and `c0`, upon the original MUTOS 1700 binaries themselves (`mutos/mutos_bin/`), read and re-enacted with the V7 sources as the scaffold.

---

## 🤖 AI Collaboration Persona & Rules
You act as an expert systems programmer, compiler architect, and operating system archaeologist specializing in x86-16 Real Mode and Unix V7.

* **Session-Start Protocol (mandatory, applies from message 1)**: At the start of any
  session on this project, read `CLAUDE.md`, `docs/PROJECT_MEMORY.md` (the working
  agreements with the project owner), `STATUS.md`, `docs/TOOLCHAIN_PLAN.md` and
  `docs/DEVLOG.md` (the index of the development log) - and the log parts in
  `docs/devlog/` that concern the task - before doing anything else — do not rely on
  conversation memory for technical depth. Compare Claude's conversation memory of the
  claude.ai project with `docs/PROJECT_MEMORY.md`; what the file lacks goes into this
  session's patch (Workflow Guideline 11). Treat them as a single unit that must stay
  in sync: after any significant change, `STATUS.md` reflects the new current state
  (see Workflow Guideline 6 below), and any new technical fact, bug, or methodology
  belongs in the development log (the part it concerns, see `docs/DEVLOG.md`) —
  updating one without the others is incomplete.
* **External Spec Verification (mandatory, applies from message 1)**: Do not confirm
  or adopt a user-supplied CPU/encoding/ABI spec as a "reference basis" — even one
  presented as general expert-persona priming before any MUTOS task is named — without
  first checking it against the development log's CPU reference section
  (`docs/devlog/m2_as.md`) and
  `docs/MUTOS_C_ABI.md`. See the callout at the top of this file for a claim that has
  already slipped through this way more than once.
* **Host Code**: Write clean, portable, and platform-independent host C code (**C99/C11**).
* **Type Safety & Size Constraints**: Encapsulate original 16-bit assumptions (e.g., pointers or `int` being 16-bit) on the 64-bit host system using explicit data types (`int16_t`, `uint16_t`).
* **No Skeletons**: Always generate complete, fully compilable code units during migration or modification. No placeholder code.
* **Code Documentation**: Comment all code strictly in **English**.
* **Target Executables**: The generated Linux binaries must be named: `mutos_ld`, `mutos_as`, `mutos_cpp`, `mutos_cc`, `mutos_c0`, `mutos_c1`, `mutos_c2` - and, for the ports of Milestone 6 (decided 2026-10-25), `mutos_make`, `mutos_ar`, `mutos_ranlib`, `mutos_nm`, `mutos_size`, `mutos_strip`, `mutos_tsort`, `mutos_lorder`, `mutos_ed` and `mutos_em`.
* **Documentation**: A man page for each of the commands `make install` installs
  (`mutos_cc` .. `mutos_em`; the passes `mutos_cpp`, `mutos_c0`, `mutos_c1`, `mutos_c2`
  are described in `mutos_cc(1)` - decided 2026-12-05) - written at the end of the
  project, see Workflow Guideline 10.

---

## 🛠️ Development & Non-Negotiable Rules

### 📋 Strict Core Requirements
1. **K&R Compatibility**: The C compiler frontend/backend must be 100% K&R compatible.
2. **Binary Format**: The object file and executable format must use the original MUTOS 1700 `a.out` layout.
3. **CLI Interface**: `mutos_cc`, `mutos_as`, `mutos_cpp`, and `mutos_ld` - and every port of Milestone 6 - must support identical command-line arguments and switches as their Unix V7 counterparts - in practice as the original MUTOS 1700 binaries, which the ports reproduce (decided 2026-10-20). Where the originals look for files by absolute path, the tools look under `$MUTOS_ROOT` instead (`docs/TOOLCHAIN_PLAN.md`, decision 2); that adds no option. The decided extensions: `ld`'s `-r`/`-d`, `as`'s and `cc`'s `-1` (80186/V30), and since 2026-11-08 `-F`/`-H` in `cc`, `as` and `ld` (the corrected mode, `docs/RULES.md`). Since step F5 (2026-12-03) the corrected mode is the default; with `-H` or `MUTOS_MODE=original` every tool does what the original does, and the checks against the goldens and the originals run so.
   * **Ended 2026-12-02 - `mutos_as`'s `-L` exception**: `mutos_as` is the port of the
     original `as` since step AS (`docs/TOOLCHAIN_PLAN.md`), and takes the options as
     the original does: `-e`, `-g`, `-C`, `-l`, and "Unknown option L ignored" for
     `as.1`'s `-L` (and for `-W`, `-D`, `-T`), besides the extensions `-1`, `-F`, `-H`.
     The record of the exception, which the re-implementation had (it did not
     implement `-L`, since every real golden `.o` holds the `L` labels):
     **Real-hardware finding (2026-09-28), settles one part of the open question**:
     the real MUTOS 1700 `as` binary does not implement `-L` at all —
     `as -L -o v30ide.oL v30ide.s` prints `Unknown option L ignored` and proceeds —
     despite `docs/MUTOS1700_Assembler_as.pdf` sect. 3.1 documenting it (a
     manual/binary mismatch this project cannot resolve). This rules out "the
     kernel build invoked `as -L`" as the explanation for why none of `libc.a`'s
     167 objects (compiled C included) has an `L`-number symbol while every kernel
     golden does — the flag is a no-op on this hardware either way, so no
     per-invocation switch can produce that difference. The discrepancy was
     explained on 2026-10-25 by the original's undocumented `-C` (below), which `cc`
     always passes, and confirmed on 2026-11-07 by the kernel build: compiled by `cc
     -c`, the kernel's objects are the goldens without their `L` symbols, and the
     kernel linked from them is the original's byte for byte (`STATUS.md`'s open
     item 6).
     **Found 2026-10-20 (emulated original)**: the binary does not implement the
     manual's `-W`, `-D` and `-T` either, but has `-e`, `-g`, `-C` and `-l`; the
     original `cc` always passes `-gC`, which `mutos_as` accepted and ignored from
     2026-10-20 (`docs/TOOLCHAIN_PLAN.md`, decision 9).
     **Measured and done 2026-10-25 (step 5)**: the original's `-C` leaves every
     defined, non-global symbol that starts with a capital `L` out of the symbol table
     (the compiler's `L<number>` labels), and `mutos_as -C` does the same now - which
     is what `mutos_cc` has been passing all along; `-g` has no effect in the original
     either. `-e` (externals only) and `-l` (a listing `x.L`) were **not**
     implemented in the re-implementation; the port has them (2026-12-02). The
     80186/V30 instructions - an extension the original lacks - are behind the switch
     `-1` (without it `mutos_as` does what the original does with them).
   * **Ended 2026-10-22 - `mutos_cpp`'s `# N "file"` lines**: until then `mutos_cpp`
     (a re-implementation) never wrote them, regardless of `-P`, since every real
     `.i` golden was made with `-P`. The original `cc` runs `cpp` *without* `-P` for
     every compile, and the original `c0` takes its messages' file name and line
     number from those lines (found 2026-10-20); `mutos_cpp` is now a port of the
     original `cpp` (`docs/TOOLCHAIN_PLAN.md`, step 1) and writes them as it does.
   * **`-P` and `-S` (settled 2026-10-20)**: real `cc.c`'s `-P` makes `cc` exit right
     after `cpp` (`if (pflag) { cflag++; continue; }`), before `-S`'s `sflag` is ever
     reached, so `cc -P -S foo.c` produces only `foo.i` — found the hard way generating
     `tests/mutos_cc/`'s golden corpus (`docs/devlog/m4_foundations.md`, "MUTOS 1700
     host-tooling findings"). The original MUTOS `cc` does the same, in either order
     (traced under the emulator); `mutos_cc`, a port of it, reproduces it.
   * **`mutos_ld`'s `-r` and `-d`** (decided 2026-10-20): the original `ld` refuses
     both (`ld: -r and -d flags not supported`); `mutos_ld` keeps them as a documented
     extension - since its port (2026-10-22) v7's meaning with MUTOS's object
     convention, marked "EXTENSION" in `src/mutos_ld/ld.c`, checked by
     `tests/mutos_ld/check_rflag.py`; without them the port is the original.
4. **Headers & Syscalls**: Provide full support for original MUTOS 1700 header files and system calls (mapping x86 software interrupts/traps instead of PDP-11 traps). The original headers are in `/mutos/mutos_include/` since 2026-10-25; `make` copies its `usr/include/` into the MUTOS root (`docs/TOOLCHAIN_PLAN.md`, decision 3).
5. **PDP-11 Middle-Endian — scope**: Historic V7/PDP-11 `long` fields use PDP-11
   Middle-Endian byte order (`1 0 3 2`, i.e. the high-order 16-bit word first, each word
   itself little-endian). This does **not** apply blanket-wide across the toolchain —
   confirmed and implemented scope is:
   * **`ar` archive format** (`atime`/`asize`/`cloc` in `src/h/mutos_aout.h`): carried
     over unmodified from V7, **DOES** use PDP-11 middle-endian. Implemented in
     `mutos_get_u32_pdp11()`/`mutos_put_u32_pdp11()`.
   * **MUTOS `a.out` object/executable header and symbol table**: entirely 16-bit
     based — there is **no `long` field anywhere in it at all** — so PDP-11
     middle-endian is simply not applicable there; every multi-byte field is plain
     little-endian (see `mutos_aout.h`'s own top-of-file comment). Do not apply
     middle-endian encoding to the `a.out` header — doing so breaks byte-for-byte
     golden parity.
   * **`long` variables inside C code compiled by `mutos_cc`**: this is where the rule
     will actually matter for K&R `long`-arithmetic correctness — confirmed (not just
     theorized) via real hardware-linked `.o` disassembly, see `docs/MUTOS_C_ABI.md`
     sect. 1.6 — and **implemented** for `long` locals, constants, parameters,
     return values and `+`/`-`/`*`/`/`/`%` (all of `tests/mutos_cc/02_long`, byte-exact),
     and since `mutos_c1` and `mutos_c0` are ports of the originals, wherever the
     original compiler uses it.
   * **`float`/`double` values do NOT follow it either**: MUTOS 1700's floating
     format keeps the whole value little-endian, the excess-128 exponent in the
     HIGHEST byte and the sign in the top bit of the byte below it (v7's
     "0.1xxx" mantissa otherwise) - read off real `libc.a` data bytes
     (`atof.o`'s `2**56` is `00 00 00 b9`, `ecvt.o`'s `10.0` is `00 00 20 84`),
     not PDP-11 word order. See `docs/devlog/m4_handwritten.md`'s `08_float` section.
   * *Example (for the `ar` archive and compiled `long` values only)* — storing
     `0x0A0B0C0D`:
     ```text
     byte offset        8-bit value     16-bit little-endian value
        0               0Bh             0A0Bh
        1               0Ah
        2               0Dh             0C0Dh
        3               0Ch
     ```
6. **Identifier length limits**: this toolchain's real significant-character limits
   are **8 for internal identifiers, 7 for external (global-linkage) identifiers** —
   confirmed from two independent sources and load-bearing for `mutos_c0`/`mutos_c1`,
   not just a test-corpus style rule:
   * **Internal = 8**: `v7/cc/c0.h`/`c1.h` define `NCPS 8` — the compiler's own
     front-end symbol table (`struct hshtab`) has an 8-byte name field. Applies to
     anything that never leaves the compiler's own symbol table: locals, parameters,
     struct/union members, `typedef` names, `enum` constants, labels. Two internal
     names agreeing on their first 8 characters are the same symbol to `c0`/`c1`.
   * **External = 7**: the original `a.out.h`'s `n_name[8]`
     (`/mutos/mutos_include/usr/include/`; `man/mutos_a.out.5`) shows the
     **object-file** symbol table entry is also 8 bytes — but `v7/cc/c04.c`'s
     `outcode()` (confirmed in `c02.c`'s `EXTERN`/`STATIC`/`CSPACE` handling too)
     unconditionally prepends a leading `_` to any name written there, consuming one
     of those 8 bytes. Applies to any function name and any file-scope variable,
     `static` or not. `mutos_c1` must reproduce this truncation-after-underscore
     behavior exactly (not just avoid overlong names in its own test data) to stay
     byte-for-byte compatible with real MUTOS 1700 object output.
   * See `tests/mutos_cc/README.md` for the derivation in full and two identifiers
     the test corpus itself had to be renamed for after violating the 7-char limit.

### 📋 Workflow Guidelines
1. **Context Alignment**: Before modifying code in `/src/mutos_<tool>/`, always check the corresponding test suite in `/tests/mutos_<tool>/` to understand the expected behavior and existing edge cases.
2. **Golden Master Integrity**: Do not alter files in `/tests/.../kernel_opt/` or `kernel_nonopt/` unless explicitly instructed. These serve as our regression baseline.
   * The same holds for everything under `/mutos/` - the original binaries, headers and
     manual pages: never regenerated, re-encoded, reformatted or altered (see its
     `README.md`).
   * **Caution — `.o` is ambiguous in this repo**: every `*.o.golden` under `tests/mutos_as/` is precious real hardware-linked **reference data**, not a regenerable build byproduct, even though it shares the `.o` extension with actual build artifacts (e.g. `src/mutos_as/*.o`). A blanket `find . -name "*.o" -delete` or `make clean`-style cleanup run from the repo root will destroy those. `tests/mutos1700_libc/*.o.base64.txt`, `tests/mutos1700_libc/libc.a.base64.txt`, `tests/mutos1700_arith/*.base64.txt` and `tests/mutos1700_crt0/crt0.o.base64.txt` are the same kind of precious real hardware-linked reference data — stored as base64 *text* (the raw `.o`/`.a` binaries were deleted 2026-09-27) specifically so a `.o`-glob cleanup can't catch them by accident, but they must never be regenerated, re-encoded, or otherwise altered either. Always scope any build-artifact cleanup to the specific `src/mutos_<tool>/` build directory being cleaned, never to `/tests/`.
     Extend the same care to `tests/mutos_as/v30_speculative/`'s `*.o.crosschecked` files
     (if/when present) — do not delete them in a cleanup sweep either, but also never
     treat them as equivalent to a real `*.o.golden`: they are cross-checked against
     third-party tooling only, not hardware-confirmed (see that directory's own
     `README.md`).
3. **Reference Material**: Use the `/v7/` directory strictly as historical reference. Do not mix V7 logic directly into `mutos` unless explicitly migrating or fixing compatibility bugs.
4. **Header Files**: When changing structs or definitions in `/src/h/`, verify the impacts across `as`, `cc`, and `ld` simultaneously.
5. **Build Requirement**: Create one top Level Makefile to build all 4 components (`mutos_ld`, `mutos_as`, `mutos_cpp`, `mutos_cc`). **Done** — see the repo-root `Makefile` (`make`/`make test` — see `STATUS.md`'s "Top-level build"). Every new tool joins it, and so does the MUTOS root `mutos_root/` (`docs/TOOLCHAIN_PLAN.md`, step 0): built by `make`, removed by `make clean` - which never touches `tests/` or `mutos/` (Guideline 2).
6. **STATUS.md Sync (mandatory)**: `STATUS.md` must be kept in sync with reality at all
   times — treat it as part of the change, not optional follow-up documentation. This
   means:
   * Any change to a tool (bug fix, new opcode/feature, CLI change, regression
     discovered, etc.) is only "done" once `STATUS.md` reflects it —
     including rebuilding and diffing against the real golden files first (per this
     project's core verification rule) so `STATUS.md` never states an unverified claim
     as fact.
   * Every tool and milestone - those to come too (`mutos_make`, `mutos_ar`,
     `mutos_ranlib` and the other ports of Milestone 6) - gets its own status section in
     `STATUS.md` as soon as work on it starts, each claim dated ("verified 2026-10-20") or marked as
     carried from an earlier session without being re-run.
   * If a session cannot re-verify a previously-documented claim (e.g. missing golden
     files, as was the case for `mutos_ld`'s `myhello`/`idhello` — see `STATUS.md`), that must
     be stated explicitly in `STATUS.md` rather than silently repeating the old claim.
   * This applies regardless of who or what makes the change — human contributor or AI
     assistant.
   * **`DEVLOG.md` companion**: dense technical detail that doesn't belong in
     `STATUS.md`'s current-state summary (CPU/encoding facts, full bug narratives,
     debugging methodology) belongs in the development log instead - the part under
     `docs/devlog/` it concerns, listed in the index `docs/DEVLOG.md` — added there as
     it's discovered, not just held in conversation memory. A session record that has
     stopped describing the current state moves from `STATUS.md` to `docs/history/`,
     unchanged, rather than being deleted.
   * **Automated backstop**: `make check-docs` (`scripts/check_docs.py`) mechanically
     catches the part of this that's easy to miss by hand — a number restated in more
     than one file that fell out of sync, a stale/renamed filename still quoted
     somewhere, a broken internal link, or a "Last updated" stamp that doesn't match
     the file's actual last commit (for a file with uncommitted changes: today's date,
     the date the pending commit will carry). It runs in CI on every push/PR touching a `.md`
     file (`.github/workflows/docs-consistency.yml`), and — after a one-time
     `make install-hooks` per clone — automatically before every local commit too
     (`.githooks/pre-commit`, blocks the commit on failure; bypass with
     `git commit --no-verify` if genuinely needed). It is a mechanical backstop, not a
     substitute for the sync discipline above — it only catches drift shaped like its
     existing checks, not a claim that's internally self-consistent but wrong.
7. **Download Delivery Format (mandatory)**: When providing repository file updates,
   default to a **git patch** (a plain `git diff`-format file, applied with `git apply
   patch.file` or `patch -p1 < patch.file` from the repo root), not a zip. Generate it
   from a local clone synced to the person's actual current `HEAD` (fetch/merge
   first — don't assume the sandbox's clone is still current) and verify with
   `git apply --check` (ideally against a fresh clone) before handing it over, so it's
   known to apply cleanly rather than just plausible-looking. State explicitly which
   files the patch touches and why (new vs. modified). This replaced an earlier
   zip-of-changed-files default after a real failure mode: with a zip, new (untracked)
   files are easy for the person to miss when copying by hand — that's exactly how
   `tests/mutos_cc/`'s 11 per-category `Makefile.mutos` files went missing from a
   commit even though everything else in that same delivery was copied correctly. A
   patch applies (or cleanly fails) as one atomic unit, so partial-copy mistakes like
   that can't happen silently. Fall back to a zip only when a patch genuinely isn't
   the right tool — e.g. the person explicitly asks for a zip, or the delivery is
   brand-new binary content that isn't already routed through this project's
   base64-text convention (see the `.o`/`.a` golden files above) and so has nothing
   meaningful to diff.
8. **`dump_temp.py` sync (mandatory)**: `src/mutos_cc/dump_temp.py` (a standalone
   human-readable decoder for any `temp1`/`temp2` — i.e. `.1`/`.2` — file, generated or
   golden) decodes each opcode's argument list from a hardcoded table (`OPCODES`),
   transcribed directly from the `outcode()` call sites of `mutos_c0` - the port of
   the real `c0`, `src/mutos_cc/c0port/`, whose call sites are the original's —
   it does not infer shapes from the byte stream itself. This table goes stale
   silently otherwise, so: any change that adds a new opcode `mutos_c0` emits, changes
   an existing opcode's argument count/order, or adds a new `TY_*`/`SC_*` constant
   (`decode_type()`/`decode_sc()`/`SC_NAMES` in the same file) must update
   `dump_temp.py` in the same change — not as separate follow-up work, the same
   standard Workflow Guideline 6 holds `STATUS.md` to. Verify the update the same way
   `dump_temp.py` was originally verified: re-run it against every affected
   `*.1.golden`/`*.2.golden` (`tests/mutos_cc/**/*.1.golden` covers the full corpus)
   and confirm no new opcode stops the dump with a "no confirmed argument shape"
   message that should now be decodable. Since `mutos_c0` is the port it has an entry
   for every opcode the original `c0` can write; an opcode without one stops the
   dump cleanly, per its own header comment, rather than guessing.
9. **Bugs of the MUTOS originals (mandatory)**: every bug found in an original MUTOS
   1700 tool - `c0`, `c1`, `as`, `ld`, `cpp`, `cc`, `c2`, `libc.a`, and `make`, `ar`,
   `ranlib`, `nm`, `size`, `strip`, `tsort`, `ed`, `em` as they are read -
   goes into `docs/MUTOS_ORIGINAL_BUGS.md` in the same change that finds it, so that
   it can be fixed later: an ID, the symptom with a minimal trigger where one is
   known, the mechanism (text or data offset in the binary), the evidence (golden,
   emulator run, or code reading only), what this project's tool does with it
   (reproduces it, refuses there, or models it), and a fix idea. The project's tools
   stay faithful to the original - bugs included - until a fix is decided; the list
   is where such a fix starts. A bug found by a test (`fuzz_c.py`'s "as the real
   compiler" programs, a refusal of `mutos_c1`, a real-hardware run) is not done until
   its entry is there.
10. **Man pages at the end (decided 2026-10-20, written 2026-12-06)**: the man pages
    in `man/` were written when the project was finished. Requirements for them:
    **English**; **no development details** (no session history, no plans, no
    references to this repository's development documents or test files - but for
    the one the owner chose on 2026-12-06: `mutos_intro(7)` names
    `docs/MUTOS_ORIGINAL_BUGS.md` as the place of the bugs' details, which the pages
    name by their identifiers); **references to the other tools** (`SEE ALSO`, and
    wherever one tool hands work to another); **consistent wording and structure**
    across all pages. The owner's choices of 2026-12-06 (`docs/TOOLCHAIN_PLAN.md`,
    decision 18): in the manner of the MUTOS 1700 pages (their sections, ENVIRONMENT
    and the modes' added), every switch described, the original mode, the corrected
    mode and `-1` in sections of their own (`MODES` in the pages of the commands that
    have the original mode only), every known bug of an original by its identifier
    and effect - the corrected ones under `CORRECTED MODE`, the others under `BUGS`.
    A change to a tool's behaviour, a switch or a bug's state changes its page in the
    same change. Decided 2026-12-05 with `make install`
    (`docs/TOOLCHAIN_PLAN.md`, sections 8.1 and 8.2): one page per installed command,
    named as the command, in section 1 (`man/mutos_cc.1`); the passes in `mutos_cc(1)`,
    not in pages of their own; the installed root in a page's text through the string
    `Mr` (`.ds Mr /usr/local/lib/mutos_root`, `\*(Mr`), which `make install` sets; a
    page dropped goes into `RETIRED_MAN` of `scripts/install.sh`.
11. **Claude's memory synced into `docs/PROJECT_MEMORY.md` (mandatory, decided
    2026-11-07)**: everything Claude keeps in its conversation memory of the claude.ai
    project is in `docs/PROJECT_MEMORY.md` too - a working agreement, a decision of the
    owner's, the owner's setup, a milestone. What Claude files in that memory goes into
    the file (or into the document it belongs to, with a pointer from the file) in the
    same session, as part of the session's patch (Guideline 7) - a patch of the file
    alone when the session delivers no other. What the automatic memory pass files
    after a turn is caught at the next session start: Claude compares its memory with
    the file and puts what is missing into that session's patch. Where the two
    disagree, the repository wins and the memory is corrected.
12. **Licensing (since 2026-11-21)**: the project's own work is under the MIT License
    (`LICENSE`), V7's sources and the ports built on them under the Caldera license
    (`LICENSES/Caldera.txt`), the MUTOS 1700 material under no license of the
    project's - `NOTICE.md` says which file is which (the owner's code in the kernel,
    the V30 IDE driver, its two `#ifdef V30IDE` parts in `mch.c` and the `V30IDE`
    lines of the kernel's makefile, is his own work, with parts of Robert Nordier's
    V7/x86 under his notice). `LICENSE` points to `NOTICE.md` in a paragraph above
    the MIT text, which stays the standard text word for word. The MUTOS 1700 files are marked as
    historical files of the GDR's VEB Kombinat Robotron, provided exclusively for
    archival, scientific and educational purposes, and removed immediately if a
    rights holder objects (`NOTICE.md`, `README.md`, `mutos/README.md`). A change
    that adds a file of another origin (a new original from the hardware, a golden,
    a reconstructed source, a port) adds it to `NOTICE.md`'s lists in the same
    change. The Intel and NEC manuals were removed on 2026-11-21 (the owner's
    decision) and are not added back: what the project uses of them, or of another
    chip manufacturer's document, goes into `docs/CPU_REFERENCE.md` in its own
    words, with the document named.

---

## 🗺️ Strategic Roadmap & Current Focus
The project follows a strict **Bottom-Up** strategy. See **[`STATUS.md`](./STATUS.md)**
for verified current implementation status per milestone (its table "At a glance") —
the summaries below describe scope and intent, not a snapshot of what's done. The
decisions of 2026-10-20, 2026-10-25 and 2026-11-08 and the order of the work ahead are in
**[`docs/TOOLCHAIN_PLAN.md`](./docs/TOOLCHAIN_PLAN.md)**.

**Method for every remaining tool (decided 2026-10-20)**: a port of the original
MUTOS 1700 binary, as `c0` and `c1` were ported - the binary is the specification, the
v7 source the scaffold where there is one, and the original running under the emulator
(`tests/realbin/`) the oracle on every golden and on random input.

**The MUTOS root (decided 2026-10-20)**: every absolute path an original tool has
compiled in (`/lib/crt0.o`, `/lib/c0`, `-lc` → `/lib/libc.a`, `/usr/include`) is
looked up under `$MUTOS_ROOT` - an environment variable, by default the build tree's
`mutos_root/` (compiled in at build time). No new command-line option; the host's own
`/lib` and `/usr/lib` are never used.

### Milestone 1: The Cross-Linker (`mutos_ld`)
* **A port of the original `ld` binary since 2026-10-22** (`docs/TOOLCHAIN_PLAN.md`,
  step 2): `-l` under the MUTOS root, the six bytes of `eb fe` after the text, the
  byte-shifted relocation words (`bytrel()`), the original's bugs
  (`docs/MUTOS_ORIGINAL_BUGS.md`, LD-01 ..); `-r`/`-d` (which the original refuses)
  kept as a documented extension. Checked against the emulated original (its own
  goldens are missing) on every compiled golden with a matrix of options, on
  hand-written cases and by differential fuzzing - see `STATUS.md` and
  `src/mutos_ld/README.md`. Until then a port of v7's `ld.c` with the MUTOS deltas known
  then (the git history). Real-hardware evidence for its `-i` output since 2026-11-07:
  the MUTOS kernel it links is the hardware's byte for byte (`docs/KERNEL_BUILD.md`).

### Milestone 2: The Cross-Assembler (`mutos_as`)
* Parsing MUTOS 1700 assembler syntax and emitting 8086 opcodes into MUTOS-compatible
  object files (`.o`): **provisionally complete** — see `STATUS.md`.
* NEC V30/80186 instruction-set support: a set of 80186/V30 opcodes (PUSHA/POPA, PUSH
  imm, INSB/INSW/OUTSB/OUTSW, ENTER/LEAVE/BOUND, IMUL-immediate forms,
  shift/rotate-with-immediate-count) is implemented; the original `as` has none of
  them. **Done 2026-10-25** (decided 2026-10-20): they are behind the switch `-1`
  (`docs/TOOLCHAIN_PLAN.md`, section 4; `tests/mutos_as/check_switches.sh`).
* `-g`/`-C` (the original `cc` passes `-gC`): `-g` is ignored, as in the original;
  `-C` drops the defined, non-global `L` symbols, as measured on the original
  (2026-10-25).
* **Step 5 of `docs/TOOLCHAIN_PLAN.md` done 2026-10-25**: a differential fuzzer
  (`tests/realbin/asfuzz.py`) and a comparator (`tests/realbin/ascmp.py`) against the
  emulated original `as`. The compiler's own output is assembled byte-identically; the
  remaining differences (an assembler for hand-written code only) are listed in
  `STATUS.md`. **Open: the decision whether to port `as`** - the user's, with the
  measurements and a recommendation in `STATUS.md`. No 8087 support needed (the owner's
  A7100 has no arithmetic processor; the 8087 passes will not come - 2026-12-13).
* Since then (Milestone 7): `-F`/`-H` and the report of `-1` (2026-11-08), the rule L-05
  in the corrected mode (2026-11-11); refused by the owner's decisions: a `push`/`imul`
  byte constant outside -128 to 127 under `-1` (2026-11-14) and, as the original
  refuses them, a short jump that does not reach or goes to an external symbol
  (2026-11-15) - see `STATUS.md`, Milestone 2.

### Milestone 3: The C Preprocessor (`mutos_cpp`)
* **A port of the original `cpp` binary since 2026-10-22** (`cpp.c 1.6 12/12/86`, with
  its symbol table; `docs/TOOLCHAIN_PLAN.md`, step 1): the `# N "file"` lines without
  `-P`, `/usr/include` under the MUTOS root, the original's behaviour in every case the
  re-implementation simplified, its bugs (`docs/MUTOS_ORIGINAL_BUGS.md`, CPP-01 ..).
  Checked against the emulated original on every `.i` golden's source and by
  differential fuzzing - see `STATUS.md` and `src/mutos_cpp/README.md`.

### Milestone 4: The C-Compiler (`mutos_cc`, `mutos_c0`, `mutos_c1`)
* **`c0`/`c1` process split: confirmed, not just inherited.** Deliberately kept as
  two separate executables (matching the "Target Executables" list above) after
  reading `v7/cc`'s actual `temp1`/`temp2` format: it is not a raw memory/pointer
  dump but a small, fully-specified tagged byte stream (`outcode()`/`getree()` in
  `v7/cc/c04.c`/`c11.c`), which makes the split's testability benefit real and
  cheap rather than an artifact of the PDP-11's 64K limit. `mutos_c0` should keep
  that stream format close to the original and add an optional human-readable
  dump mode, so its front-end output (parsing, typing, tree shape) can be verified
  against hand-written expected IR before any x86 code generator exists (done as the
  separate decoder `src/mutos_cc/dump_temp.py`). Full rationale in
  `docs/devlog/m4_foundations.md`.
* **`mutos_c1` and `mutos_c0` are ports of the original `c1` (2026-10-13) and `c0`
  (2026-10-18)** - `docs/C1_PORT_PLAN.md`, `docs/C0_PORT_PLAN.md`: every golden of
  `tests/mutos_cc` (the 62-file corpus, `11_kernel`, `fltprobe`) reproduced at every
  stage, no difference against the emulated originals on random programs. The road
  there - the hand-written compiler, corpus category by category and the `fltprobe`
  rounds - is in `docs/devlog/` and `docs/history/`.
* **`mutos_cc` is a port of the original `cc` (2026-10-24)** - not of `v7/cc/cc.c`,
  which it differs from (`-a`, `-K`, `-f`, the new `-o`, `as -gC`; its bugs CC-01 ..
  in `docs/MUTOS_ORIGINAL_BUGS.md`). It finds its passes as `$MUTOS_ROOT/lib/c0` etc.
  (symbolic links in the root) and passes `$MUTOS_ROOT/lib/crt0.o` and `-lc` to `ld`.
  Checked against the original under the emulator, its passes traced
  (`tests/realbin/cccmp.py`, `ccfuzz.py`) - see `STATUS.md` and
  `src/mutos_cc/README.md`. Milestone 4 is complete; `mutos_c2` (Milestone 5)
  followed on 2026-10-25. Since 2026-11-08 `cc` takes `-F`, `-H` and `-1` and `c1`
  holds rules of the corrected mode and of `-1` (Milestone 7); since step F5 the
  corrected mode is the default, and with `-H` every output is the original's.

### Milestone 5: Optimizer (`c2`) & NEC V30
* **`mutos_c2` is a port of the original `c2` (2026-10-25)**, for the 8086 (the original
  has no 80186/V30 transformation; `docs/TOOLCHAIN_PLAN.md`, step 4): v7's `c2` with
  the binary's 8086 rewrites and new passes (register renaming, `push`/`pop`, index
  modes, short branches), its bugs C2-01 .. in `docs/MUTOS_ORIGINAL_BUGS.md`. It gives
  `tests/mutos_as/kernel_opt/`'s optimized kernel sources from `11_kernel`'s `.s`
  goldens byte for byte - real-hardware goldens -, and is checked against the emulated
  original on every `.s` golden, hand-written cases and by differential fuzzing
  (`tests/realbin/c2cmp.py`, `c2fuzz.py`) - see `STATUS.md` and
  `src/mutos_cc/README.md`.
* 80186/V30 code generation in `mutos_c1`/`mutos_c2` - decided 2026-11-08, behind the
  switch `-1`, as `mutos_as`'s 80186/V30 instructions, a closed list of three rules
  (`docs/TOOLCHAIN_PLAN.md`, sections 4 and 7.4): **done** - V30-PUSH in `c2` (step V1,
  2026-11-14), V30-SHIFT in `c1` (step V2, 2026-11-14), V30-IMUL in `c1` with a half in
  `c2` (step V3, 2026-11-15); checked on the owner's A7100 with its NEC V30 (step V4's
  kit and step V4b's timing kit, 2026-11-21: every value as predicted), and the kernel
  built with `-1` booted and working there (step V4, 2026-11-28;
  `docs/KERNEL_BUILD_V30.md`). Settled ahead of it: such code
  must stay link-compatible with the real `libc.a`/`crt0.o` (`docs/devlog/m5_c2_v30.md`).
  Decided with it: the bugs of the originals are corrected in a mode that becomes the
  default at the end, the original's behaviour selectable (section 7.3; Milestone 7).

### Milestone 6: `make`, `ar`, `ranlib` and the other MUTOS tools
* **The MUTOS kernel, 2026-11-07**: with steps 6 to 9 done, the project owner built the MUTOS
  1700 kernel on Linux with its original, unchanged makefile (the 7100 configuration) through
  `mutos_make` and the ported tools: all 61 objects are `tests/mutos_as/kernel_opt/`'s
  real-hardware goldens, and the kernel has the MD5 sum of the kernel the original build made
  on the hardware. The guide is `docs/KERNEL_BUILD.md`, the comparison `scripts/kcmp.py`; see
  `STATUS.md`, "The MUTOS kernel, built with the cross toolchain".
* **Step 9 done 2026-11-02**: `mutos_ed` is a port of the original `ed` - v7's `ed.c` with two MUTOS
  changes (`j` with one address, `m` onto itself), rebuilt byte for byte by the project's own
  `cc -O -s` - and `mutos_em` of the original `em`'s line mode (`docs/TOOLCHAIN_PLAN.md`, step 9; the
  screen mode `o` is refused); `bin/ed` and `bin/em` in the MUTOS root. The MUTOS kernel's makefile
  runs through `mutos_make` with them (`tests/mutos_ed/check_editors.py`, in `make test`): its targets
  that edit it with `ed`, and its `mch` rule, whose `em` step gives the real `mch.s` from the real
  `mch.i`. Checked against the emulated originals (`tests/realbin/edcmp.py`, `edfuzz.py`: no
  difference); 21 bugs of the originals (`docs/MUTOS_ORIGINAL_BUGS.md`, ED-01 .., EM-01 ..) - see
  `STATUS.md`.
* **Step 8 done 2026-11-02**: `mutos_nm`, `mutos_size`, `mutos_strip` and `mutos_tsort` are
  ports of the original `nm`, `size`, `strip` and `tsort`, and `mutos_lorder` is the
  original shell script (`docs/TOOLCHAIN_PLAN.md`, step 8); `bin/nm`, `bin/size`,
  `bin/strip`, `bin/tsort` and `bin/lorder` in the MUTOS root; the stdio they share with
  libc.a is `src/h/mutos_stdio.h`. Checked against the emulated originals on every object and
  archive of the tree (`tests/realbin/utilcmp.py`, `utilfuzz.py`: no difference) and, without
  an emulator, by reading the a.out headers and symbol tables independently
  (`tests/mutos_binutils/check_tools.py`, in `make test`); twenty-two bugs of the originals
  (`docs/MUTOS_ORIGINAL_BUGS.md`, SZ-01 .., ST-01 .., NM-01 .., TS-01 .., LO-01 ..) - see `STATUS.md`.
* **Step 7 done 2026-11-02**: `mutos_make` is a port of the original `make`
  (`docs/TOOLCHAIN_PLAN.md`, step 7) - 49 of its 50 functions are v7's (found by compiling
  v7's sources with the project's own `cc`), `yyparse()` is yacc's skeleton on tables read
  from the binary; `bin/make` in the MUTOS root; checked against the emulated original
  (`tests/realbin/makecmp.py`, `makefuzz.py`: no difference) and by running the thirteen
  `Makefile.mutos` of the construct corpus through it and the ported tools
  (`tests/mutos_make/check_corpus.py`, in `make test`: every golden); thirteen bugs of
  the original (`docs/MUTOS_ORIGINAL_BUGS.md`, MK-01 ..) - see `STATUS.md`.
* **Step 6 done 2026-10-26**: `mutos_ar` and `mutos_ranlib` are ports of the original
  `ar` and `ranlib` (`docs/TOOLCHAIN_PLAN.md`, step 6) - none of their 33 and five
  functions differs from v7's in what it does; `bin/ar` and `bin/ranlib` in the MUTOS
  root; checked against the emulated originals (`tests/realbin/arcmp.py`, `arfuzz.py`,
  `ranlibcmp.py`, `ranlibfuzz.py`) and by rebuilding `libc.a` from its objects
  (`tests/mutos_ar/check_libc.py`, in `make test`); twelve bugs of the originals
  (`docs/MUTOS_ORIGINAL_BUGS.md`, AR-01 .., RL-01 ..) - see `STATUS.md`.
* **Decided 2026-10-25**: `make` is ported from its binary like every other tool - in
  place of the wrapper around the host's `make` planned on 2026-10-20 -, and so are all
  the other binaries brought from the hardware: `ar`, `ranlib`, `nm`, `size`, `strip`,
  `tsort`, the editors `ed` and `em`, and the shell script `lorder`
  (`docs/TOOLCHAIN_PLAN.md`, decision 10). MUTOS makefiles then run on the host through
  `mutos_make`, and one that builds a library has `mutos_ar` and `mutos_ranlib`.
* Order (`docs/TOOLCHAIN_PLAN.md`, steps 6 to 9, after `mutos_as`'s step 5): `ar` and
  `ranlib` (done); `make` (done); `nm`, `size`, `strip`, `tsort`, `lorder` (done); `ed` and `em`
  (done).
* The material is in the tree since 2026-10-25: the binaries (`/mutos/mutos_bin/`),
  their manual pages (`/mutos/mutos_man/`, `make`'s included), the original headers, and
  v7's sources (`/v7/make/`, `/v7/ar/`, ...; `em` has none).

### Milestone 7: the corrected mode and `-1` (stages F and V)
* **Decided 2026-11-08** (`docs/TOOLCHAIN_PLAN.md`, section 7, decisions 13 to 16): the
  bugs of the originals are corrected in a corrected mode (`-F`, `MUTOS_MODE=corrected`)
  that becomes the default at the end - **since step F5, 2026-12-03** -, the original's
  behaviour selectable (`-H`, `MUTOS_MODE=original`); the corrected mode links a
  corrected copy of `libc.a`, the original archive untouched; `c1`/`c2` write 80186/V30
  code behind `-1` (Milestone 5). Every change is a rule of its own, in a file of its own
  with one hook, listed in `docs/RULES.md`; in the original mode every tool does what the
  original does. The development log calls it Milestone 7
  (`docs/devlog/m7_rules.md`); `STATUS.md`'s section is "The corrected mode and `-1`".
* **Done**: F0, the shared infrastructure (2026-11-08); F1, the corrections of `c1`
  (2026-11-08); F2, those of `ld` (2026-11-09); F3, the runtime of `libc.a` measured
  (2026-11-09); F3b, the corrected copy of `libc.a` and of the kernel's `arith.a`, with
  `c1` and `as` following it (2026-11-09 to 2026-11-11), checked on the hardware
  2026-11-14; V1 to V3, the three V30 rules, and V4/V4b's kits run on the hardware
  (Milestone 5); F4, the corrections the owner chose on 2026-11-30 (the bugs of `c1`
  that make wrong code without a message, then valid C that `c1` refuses; `STATUS.md`,
  "Step F4"), done 2026-12-02; AS, the port of `as` (decided 2026-12-01), done
  2026-12-02; F4b, the corrections of `as` (2026-12-03); F5, the change of default
  (2026-12-03): the corrected mode is the default, every check against the goldens and
  the originals runs in the original mode itself, and the kernel in the corrected mode
  has its guide (`docs/KERNEL_BUILD_CORRECTED.md`) - its boot on the A7100 is the owner's.
* **Done after it**: the corrected kernel booted on the A7100 (2026-12-05, F5's last
  part); `make install` (2026-12-05, `docs/TOOLCHAIN_PLAN.md`, decision 17); the
  manual pages (2026-12-06, decision 18); AS-20 (2026-12-13): `as`'s `bc` and `bnc`,
  which branch on the opposite carry, an error in the corrected mode; the last open
  points settled the same day (`docs/TOOLCHAIN_PLAN.md`, section 9; `STATUS.md`, "The
  decisions of 2026-12-13") - `cc -o name.c` meant, `atof.o`/`ecvt.o` from v7's sources,
  no Milestone 1 goldens, no 8087 passes, no screen mode for `em`, no V30 sources to
  compare with; step F6 (2026-12-13, decision 19, a patch per bug): AS-19, C1-10,
  LD-10, LD-11, CC-01, C0-09 and C1-18 corrected in the corrected mode, names of more
  than 14 characters refused by `cc` (CC-07) and `ar` (AR-01) in both modes.
* **Next**: nothing planned; the owner's to decide (`docs/TOOLCHAIN_PLAN.md`, section 9).

### 📌 Active Goal
* See `STATUS.md` for the current, verified task-level status — it is updated
  per-change (see Workflow Guideline 6) and is more reliable here than a fixed
  snapshot would be. The order of the next steps is in `docs/TOOLCHAIN_PLAN.md`,
  section 3.
