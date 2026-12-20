# Project Guide, Architecture Map & Blueprint

**Repository**: `git@github.com:apollo630/mutos1700_c_cross_compiler.git`
(HTTPS: `https://github.com/apollo630/mutos1700_c_cross_compiler.git` — use this in
sandboxes without SSH keys configured, e.g. `git clone https://github.com/apollo630/mutos1700_c_cross_compiler.git`).

> **For the current, verified state of every tool** - what is built, how it is checked,
> what is open - see **[`STATUS.md`](./STATUS.md)**. This file (`CLAUDE.md`) describes the
> architecture, the rules and the method; `STATUS.md` takes precedence whenever the two
> disagree on *current state*. The owner's decisions and their reasons are in
> **[`docs/TOOLCHAIN_PLAN.md`](./docs/TOOLCHAIN_PLAN.md)**.

> **⚠️ Known-incorrect external claim — check before accepting any user-supplied CPU
> spec**: a plausible-looking "80186 vs 8086 register/opcode/flag reference" has been
> pasted into sessions more than once asserting that `PUSHF` pushes flag bits 12–15 as
> `0` on the 80186 vs. `1` on the 8086 — this is wrong; both push `1` in real mode
> (Intel's AP-186). `docs/CPU_REFERENCE.md` has the confirmed 8086/80186/V30 differences;
> check *any* such spec against it before treating it as a "binding reference basis,"
> including when it's framed as general expert-persona priming rather than an explicit
> MUTOS task (see "AI Collaboration Persona & Rules" below).

## 📂 Directory Structure & Context

### Core Toolchain for the MUTOS1700 Cross C Compiler (`/src`)
* `/src/h/`: Core header files (`.h`). Contains shared definitions and system structures:
  `mutos_aout.h` (the `a.out` format), `mutos_root.h` (the lookup of an absolute MUTOS
  path under the MUTOS root, `$MUTOS_ROOT` or the compiled-in default - for every tool),
  `mutos_mode.h` (the corrected mode - `-F`, `-H`, `MUTOS_MODE` - and the rule log,
  `MUTOS_RULELOG`, of `docs/RULES.md`) and `mutos_stdio.h` (the model of libc.a's stdio
  that several ports share).
* The rules directories (`docs/RULES.md`): `/src/mutos_cc/c1rules/`,
  `/src/mutos_cc/c2rules/`, `/src/mutos_cc/ccrules/`, `/src/mutos_cc/c0rules/`,
  `/src/mutos_ld/ldrules/` and `/src/mutos_as/asrules/` - one file per rule of the
  corrected mode or of `-1`, each reached through one hook line in the ported code
  (`c1port/`, `c2port/`, `ccport/`, `c0port/`, `ld.c`, `as1.c`/`as2.c`/`as3.c`/`aslib.c`),
  and a file of what the rules share (`c1rules.c`: the mode, `-1`, the rule log with its
  output ranges; `c2rules.c`: the rule log of `c2`, by node and by function; `ccrules.c`:
  the mode of `cc`, found before the original's `main()` reads the arguments;
  `ldrules.c`: the mode; `asrules.c`: the mode and the bytes checked in pass 2 that
  `-1` and AS-18 share; `c0` reads its mode in `c0lib.c`). Taking a rule out is deleting
  its file, its hook and its row in `docs/RULES.md`; `scripts/check_rules.py` checks that
  they agree.
* `/src/mutos_ld/`: the Mutos Linker - a port of the original MUTOS 1700 `ld` read from
  its binary (v7's `ld.c` with the MUTOS deltas), running on an image of its data segment
  (`ld.h`), with `-r`/`-d` as a documented extension; its `README.md` has the original's
  behaviour, its deltas from v7, the extension and what the port refuses.
* `/src/mutos_as/`: the Mutos Assembler - a port of the original `as` read from its
  binary (no v7 counterpart), on an image of its data segment, with `-1` (the 80186/V30
  instructions, `v30/`) as an extension; its `README.md` has how the binary was read,
  the original's language and encodings, and what the port refuses.
* `/src/mutos_cpp/`: the Mutos C Preprocessor - a port of the original `cpp` read from
  its binary, running on an image of its data segment (`cpp.h`); its `README.md` has the
  original's behaviour, its deltas from v7 and what the port refuses.
* `/src/mutos_cc/`: the Mutos C Compiler. The driver `mutos_cc` - a port of the original
  `cc` (`ccport/`, v7's `cc.c` with the MUTOS deltas), running on an image of its 64K
  segment, its passes found through the MUTOS root -, `mutos_c0` (front end, a port of
  the original `c0`, `c0port/`, see `docs/C0_PORT_PLAN.md`), `mutos_c1` (back end, a port
  of the original `c1`, `c1port/`, see `docs/C1_PORT_PLAN.md`) and the optimizer
  `mutos_c2` (a port of the original `c2`, `c2port/`, v7's `c2` rewritten for the 8086
  with new passes), each on an image of the original's data. `c0` and `c1` reproduce every
  golden of `tests/mutos_cc/` (62/62 of the construct corpus, the nine `11_kernel` files,
  the `fltprobe` probes), `c2` the optimized kernel sources of `tests/mutos_as/kernel_opt/`.
  `src/mutos_cc/README.md` has the `temp1`/`temp2` wire format and the ports. Also contains
  `dump_temp.py`, a standalone human-readable decoder for any `.1`/`.2` file (generated or
  golden) — see `src/mutos_cc/README.md`'s "Tooling" section, and Workflow Guideline 8
  below for the rule that keeps it in sync with the wire format.
* `/src/libc_fixed/`: the corrected copy of `libc.a` that the corrected mode links
  (`docs/TOOLCHAIN_PLAN.md`, decision 14) - `orig/`, the sources of the runtime members
  it corrects, reconstructed so that `mutos_as -C` gives the original members byte for
  byte; `fixed/`, those sources with their corrections, each change marked with its bug
  (`docs/RULES.md`, "The corrected copy of `libc.a`"); `fix_archive.py`, which replaces
  the members in place (the copy, built by `make` as the root's `lib/fixed/libc.a`, and
  the kernel's `arith.a`); `check_copy.py` (in `make test`). `ld -F` takes
  `lib/fixed/libX.a` for `-lX` (the rule LIBC-F). See its `README.md`.
* `/src/mutos_ar/` and `/src/mutos_ranlib/`: the Mutos Archiver and the Mutos Archive
  Indexer - ports of the original `ar` and `ranlib` (v7's `ar.c` and `ranlib.c` with the
  MUTOS representation: 26-byte archive headers, longs high word first, signed chars,
  libc.a's `perror`/`mktemp`/`ctime` and stdio slots); `mutos_ranlib` runs `bin/ar` of the
  MUTOS root as the original runs `ar` through the shell.
* `/src/mutos_make/`: the Mutos Make - a port of the original `make` (v7's `make` with
  the MUTOS representation: 16-bit `int`s, signed chars, libc.a's stdio, `NLEFTS` 300;
  `yyparse()` is yacc's skeleton on tables generated from the binary, `makedata.c`). It
  runs the commands of a makefile through the host's `/bin/sh` with `$MUTOS_ROOT/bin`
  first in the `PATH`, so that `cc`, `as`, `ld`, `ar`, `ranlib` and `make` in a recipe are
  the MUTOS tools of the root. Its README has why an absolute path in a recipe (`/lib/c0`)
  needs a macro on the command line.
* `/src/mutos_ed/` and `/src/mutos_em/`: the Mutos Text Editor and the Mutos Extended
  Text Editor - ports of the original `ed` (v7's `ed.c` with two MUTOS changes, which the
  project's own `cc -O -s` compiles to the original binary byte for byte) and of the
  original `em`'s line mode (the original `ed` with em's own `main()`, `commands()`,
  input reader, session log and commands; no source of it is known - it descends from
  George Coulouris's `em`, the "editor for mortals" -; its screen mode is refused), with
  the 8086's 16-bit addresses, line table and bss arrays kept. The MUTOS kernel's
  makefile runs both.
* `/src/mutos_nm/`, `/src/mutos_size/`, `/src/mutos_strip/`, `/src/mutos_tsort/` and
  `/src/mutos_lorder/`: the Mutos Name List, Segment Sizes, Symbol Stripper, Topological
  Sort and Library Orderer - ports of the original `nm`, `size`, `strip` and `tsort`
  (v7's sources with the MUTOS representation: 16-byte a.out headers, 12-byte symbols,
  16-bit `int`s, libc.a's stdio, `qsort()` and `malloc()` in the 64K segment) and the
  original shell script `lorder`, which the host's `sh` runs with `$MUTOS_ROOT/bin/nm`.
* Every port's `README.md` has the behaviour, the deltas from v7 and what the port
  refuses.
* `/mutos_root/` (generated by `make` through `scripts/mutos_root.sh`, removed by
  `make clean`, ignored by git): the MUTOS root - a directory that mirrors the MUTOS
  file system (`lib/crt0.o`, `lib/libc.a` at its `__.SYMDEF` time, `lib/fixed/libc.a` -
  the corrected copy -, the passes as symbolic links into `src/` - `lib/c0` .., `bin/as`,
  `bin/ld`, `bin/cc`, `bin/ar`, `bin/ranlib`, `bin/make`, `bin/nm`, `bin/size`,
  `bin/strip`, `bin/tsort`, `bin/lorder`, `bin/ed`, `bin/em` -, `usr/lib/`,
  `usr/include/` - the original headers, copied from `/mutos/mutos_include/usr/include/`
  -, `tmp/`); the tools look up every absolute MUTOS path under `$MUTOS_ROOT`, by default
  this directory (`docs/TOOLCHAIN_PLAN.md`, decisions 2 and 3; `src/h/mutos_root.h`).
* `/scripts/`: `mutos_root.sh` (fills the MUTOS root), `check_docs.py` (`make
  check-docs`, Workflow Guideline 6), `check_rules.py` (`make test`, `make check-docs`: the
  rules against `docs/RULES.md`), `kcmp.py`, which compares the objects and the kernel of
  a MUTOS kernel build with the real-hardware goldens of `/tests/mutos_as/kernel_opt/` or
  with another build (`docs/KERNEL_BUILD.md`), `rulelog_summary.py` (a rule log summed up
  by rule - which hooked bugs a build, the kernel's for one, meets), `v30report.py`, which
  sums the lines `as: -1: ...` of a build's log and with `--forms` compiles each source
  of the log again with `-S`: as many 80186/V30 instructions as its report, each a form
  the kit of `tests/rules/v30kit.py` ran on the V30 (`V30_LINE` and `PROBED` are here),
  and `install.sh` (`make install`, `make uninstall`; `docs/TOOLCHAIN_PLAN.md`, decision
  17): the commands `mutos_cc` .. `mutos_em` in `$(BINDIR)`, an installed MUTOS root in
  `$(ROOTDIR)` (the passes as programs in its `lib/`, `tmp` a link to `/tmp`), the pages
  of `man/` in `$(MANDIR)/manN/` - the tools built again, in a temporary copy of `src/`,
  with the installed root compiled in.

### 🧪 Test Suites & Golden Masters (`/tests`)
* `/tests/mutos1700_crt0/`: MUTOS1700 C runtime startup code (crt0), includes `crt0.o.base64.txt`.
* `/tests/mutos1700_libc/`: MUTOS1700 libc.a, including all `*.o.base64.txt` object files and `libc.a.base64.txt`.
* `/tests/mutos1700_arith/`: the MUTOS kernel's `conf/arith.a` (`arith.a.base64.txt`, from
  the project owner's kernel tree) and its seven members: `locking.o` and the long helpers
  `aldiv.o`, `almul.o`, `alrem.o`, `ldiv.o`, `lmul.o`, `lrem.o` - `libc.a`'s byte for
  byte; make builds its corrected copy `src/libc_fixed/arith.a`. See its `README.md`.
* `/tests/libc_runtime/`: `rtcheck.py` (`make check-runtime`, and in `make
  check-realbin`): the routines of `libc.a` that compiled code calls - the long helpers,
  `chkstk`, the conversions, the floating-point stack and its operations - each entry
  point called under `tests/realbin/mutosemu.py` against Python's arithmetic, every
  difference a model of a known bug (`docs/MUTOS_ORIGINAL_BUGS.md`, L-01 to L-05, L-08
  to L-14); `--copy` (and `--archive`/`--fixed`) for the corrected copy; `linkcheck.py`
  the copy on whole programs - the goldens linked with both archives run the same, and
  `triggers/*.c` (one program per correction) give the original's result with `cc` and
  C's with `cc -F`; `foldcheck.py` what `c1` folds against what the program computes at
  run time, with `cc` and `cc -F`; `hwkit.py` the kit for the check on the hardware -
  the triggers compiled by the original `cc`, linked by the original `ld` with the copy,
  every file predicted by the emulated originals (its run on the owner's A7100:
  `hwlog_2026-11-14.txt`). See its `README.md`.
* `/tests/mutos_as/kernel_nonopt/`: Golden Master test cases for the assembler (non-optimized builds), including `*.golden_base64.txt`. Also has `Makefile.mutos` (`noL`/`L` targets) — see `tests/mutos_as/README.md`.
* `/tests/mutos_as/kernel_opt/`: Golden Master test cases for the assembler (optimized builds, `cc -O` - the original `c2`'s output - plus hand-written kernel assembler such as `mch.s`), including `*.golden_base64.txt`. Also has `Makefile.mutos` (`noL`/`L` targets), same purpose.
* `/tests/mutos_as/README.md` + `/tests/mutos_as/Makefile`: the directory's goldens, why
  the kernel goldens have the compiler's `L` labels (assembled without the original's
  `-C`, which `cc` passes) and that the real `as` does not implement the manual's `-L`
  (`Unknown option L ignored`).
* `/tests/mutos_as/float_coverage/`: real-hardware goldens from eight hand-written `.float`/`.double` sources, which pin down the real assembler's conversion (v7 `atof()` on the 56-bit double, `.float` = its high half, truncated, `libc.a`'s inexact product, a zero keeping what `fac` held, `ldexp`'s wrapped exponent byte - see `src/mutos_as/fltconst.h`). All eight are byte-identical and part of `make test`, as is `fltmodel.py`, an independent Python model of the conversion; `libcatof.py` is a second oracle: `libc.a`'s own `atof` under an 8086 emulator (`make check-libcatof`). See that directory's `README.md`.
* `/tests/mutos_as/float_open/`: hand-written probes for the real `as` whose constants
  `mutos_as` refuses — deliberately **not** in `make test`. No open probe: `fltsig.s`
  stays as evidence without a golden (the real `as` aborts on it). Its `README.md` has the
  real output and how to add a probe.
* `/tests/mutos_as/libc_recon/`: real `libc.a` objects as assembler goldens, with
  sources **reconstructed** from their disassembly (`ldexp.s` → the real `ldexp.o`,
  byte for byte), plus `check_floatdat.sh`, which compares `.float` output with real
  `libc.a` constants. `tests/mutos_as/assemble_cc_goldens.sh` checks that every real
  compiler `.s` in `/tests/mutos_cc/` assembles - but those listed in
  `tests/mutos_cc/invalid_goldens.txt` (the real compiler's own invalid output),
  which `mutos_as` must refuse. See that directory's `README.md`.
* `/tests/mutos_as/v30_speculative/`: 80186/V30 opcode test cases (PUSHA/POPA, PUSH imm,
  INSB/OUTSB, ENTER/LEAVE, BOUND, IMUL-immediate, shift/rotate-with-immediate-count),
  assembled with `mutos_as -1`. **NOT Golden Master data** — no real MUTOS 1700 toolchain
  supports these opcodes (the original `as` has none of them), so these are cross-checked
  against an independent assembler (NASM) and disassembler (objdump) only. Do **not** name
  any file in here `*.o.golden` — that suffix is reserved project-wide for real
  hardware-linked references (see Workflow Guideline 2's `.o`-ambiguity caution below);
  use `*.o.crosschecked` instead if/when reference bytes are added. `v30_with_1.md5` and
  `../check_switches.sh` (in `make test`) pin that the seven sources give the recorded
  objects with `-1` and not without it. See this directory's own `README.md`.
* `/tests/mutos_cc/`: the K&R C construct-coverage corpus for `mutos_cc`/`mutos_c0`/
  `mutos_c1` - 62 small `.c` files across 11 numbered categories (`00_smoke/` …
  `10_integ/`) - with real-hardware goldens for every stage: `*.i.golden` (`cpp -P`),
  `*.1.golden`/`*.2.golden` (`c0`'s raw `temp1`/`temp2`, with base64 companions,
  captured directly via `/lib/cpp`+`/lib/c0`) and `*.s.golden` (`cc -S`). Beside it,
  directories with goldens of their own: `11_kernel/` (nine real, unmodified MUTOS 1700
  kernel driver sources and their headers), `fltprobe/` (61 floating-point probe
  programs), `libc_recon/` (the C sources of `libc.a`'s `atof.o` and `ecvt.o`, whose
  goldens are the members themselves) and `fuzz/` (host-only random-program fuzzing, no
  goldens: `make fuzz`). The corpus's "N/62" figure counts only the 62.
  `check_driver.py` (in `make test`) runs the driver `mutos_cc` with the ported passes
  against the goldens (`cc -S`, `cc -P`, and `cc -O -S` on `11_kernel` against
  `tests/mutos_as/kernel_opt/`), links the construct corpus (`cc -o`, `cc -O -o`), and
  compiles `libc_recon/` (v7's `ecvt.c`, and `atof.c` with MUTOS's changes) with `cc -O
  -c` into `libc.a`'s `ecvt.o` and `atof.o`, byte for byte. `invalid_goldens.txt` lists
  the goldens whose `.s` stops being valid assembly (the real compiler's own broken
  output, never edited), `c1_errors.txt` those for which the real `c1` printed messages.
  Three interchangeable ways generate the goldens on real MUTOS 1700 hardware: the
  GNU-make-only `Makefile`, one real-`make`-compatible `Makefile.mutos` per category
  (thirteen with those of `11_kernel/` and `fltprobe/`), and `gen_mutos.sh`. Every
  identifier and file name was checked against the real significant-character limits
  (see "Identifier length limits" below) and MUTOS 1700's `DIRSIZ`=14 (its `sys/dir.h`,
  `/mutos/mutos_include/`). Full detail: `tests/mutos_cc/README.md` and the READMEs of
  `fltprobe/`, `libc_recon/` and `fuzz/`.
* `/tests/mutos_cpp/c/`: Golden Master test cases for the preprocessor (5 real MUTOS kernel
  `.c` files with their `.i.golden` reference output) plus the full header tree they
  include, `/tests/mutos_cpp/h/` - file for file the original kernel headers
  `/mutos/mutos_include/sys/h/`. Run via `/tests/mutos_cpp/run_goldens.sh`.
* `/tests/realbin/`: The original MUTOS 1700 binaries (`/mutos/mutos_bin/`) run on the
  modern host under an 8086 emulator (`mutosemu.py`, Python + `unicorn`): the real `cpp`,
  `c0`, `c1` and `as` reproduce the project's goldens there (`check_real.py`, `make
  check-realbin`, not part of `make test`), which makes them an oracle for any input; `c2`
  gives `kernel_opt/`'s optimized kernel sources; `cc` and `make` run with
  `fork`/`exece`/`wait` faked - `cctrace.py` traces `cc`, or runs the whole original
  chain, and gives the goldens back through it (`cc -S`, `-P`, `-O -S`). For every
  original: its map (`<tool>map.txt`: every function, its text offset, its file in the
  port), an annotated disassembler (`<tool>dis.py`), the generator of the port's tables
  (`<tool>tables.py`), a comparator of the port against the emulated original
  (`<tool>cmp.py`; `c1trees.py` for `c1`, at four depths; `utilcmp.py` for `nm`, `size`,
  `strip`, `tsort`, `lorder`) and a differential fuzzer (`<tool>fuzz.py`); `ccstub.c` is
  the pass that logs what the port of `cc` runs; `asgram.py` makes the parser tables of
  `mutos_as -1`. The emulator shifts by CL, and faults on a quotient of -32768, as the
  8086 does, not as the 80386 Unicorn emulates. See its `README.md`,
  `docs/C1_PORT_PLAN.md` and `docs/C0_PORT_PLAN.md`.
* `/tests/mutos_ar/`: `check_libc.py` (in `make test`, no emulator): libc.a rebuilt from
  its 167 objects by `mutos_ar` and `mutos_ranlib` is the real archive byte for byte but
  for `__.SYMDEF`'s time, group and mode; `ar t`/`x`/`p`/`d`/`rb` on it, `ranlib` twice.
* `/tests/mutos_make/`: `check_corpus.py` (in `make test`, no emulator): the thirteen
  `tests/mutos_cc/*/Makefile.mutos` run through `mutos_make` and the ported tools of the
  MUTOS root, in scratch copies; every `.s`, `.i`, `.1` and `.2` they make is the
  real-hardware golden (the compiler's own invalid `.s` by their first lines), a second
  run does nothing, `clean` cleans. `check_pid.py` (in `make test`): a makefile through
  `mutos_make` where the host's process numbers are above 32767 (a pid namespace of its
  own) - the shell, `execvp()`, `cc`, failing commands.
* `/tests/mutos_binutils/`: `check_tools.py` (in `make test`, no emulator): `mutos_size`,
  `mutos_nm`, `mutos_strip`, `mutos_tsort` and `mutos_lorder` (through the MUTOS root's
  `bin/`) on `crt0.o`, `libc.a` and a program the ported `cc` makes - the sizes and symbol
  tables as an independent reading of the headers gives them, `libc.a`'s `__.SYMDEF` as the
  table `nm -g` shows, a stripped program, `lorder libc.a | tsort` giving each member once.
* `/tests/mutos_ed/`: `check_editors.py` (in `make test`, no emulator): the MUTOS kernel's
  makefile (`kernel/conf.Makefile`, `kernel/fakeawk`, as the project owner gave them; the
  spaces at the ends of lines such as `DRIVER = V30IDE V24 IFSS ` are the makefile's own,
  the `ed` scripts of its targets rely on them - a patch that touches the file must not be
  applied with `git apply --whitespace=fix`) run through `mutos_make` in a scratch kernel tree - the machine and option targets and
  `depend`, which edit it with `mutos_ed`, against an independent reading of their
  scripts, and the `mch` rule (`cc -P`, `mutos_em` with `fakeawk`, `cc -c`) against the
  real-hardware `mch.i`, `mch.s` and `mch.o`; the editors' shell commands. The whole
  kernel built with that makefile and the project owner's kernel tree (not in the
  repository) is `docs/KERNEL_BUILD.md`.
* `/tests/rules/`: the checks of the corrected mode and of `-1` (in `make test`):
  `check_accounting.py` (every byte that differs between the modes lies in an applied
  rule's logged range), `check_corrected.py` (each correction's triggers give the
  original's value in the original mode, C's with `-F`, the default mode's without a
  switch; `fuzz_c.py --mode corrected`), `check_v30.py` (the same values with `-1` as
  without), `check_kernel_mode.py` (kernel sources through the kernel's makefile in each
  mode, `scripts/kcmp.py -t -l` accounting for every difference), `check_v30report.py`
  (kernel sources built with `-1`, `scripts/v30report.py` on the log), `modes.py` (the
  default mode the checks expect); the kits for the hardware - `v30kit.py` (a probe of
  every form `-1` writes, a program per rule, timing programs), `v30time.py` (each form
  timed alone), `v30bus.py` (a model of the owner's bus) - and the logs of their runs on
  the owner's A7100 (`hwlog_*.txt`). See its `README.md`.
* `/tests/install/`: `check_install.py` (in `make test`) runs `scripts/install.sh` into a
  temporary prefix, staged with `DESTDIR` and moved into place: the files, the installed
  root compiled into the tools (and the build tree's nowhere), the installed tools -
  `MUTOS_ROOT` unset - giving the build tree's bytes, and `uninstall`, which leaves a
  library put into the root alone. See its `README.md`.
* `/tests/mutos_root/`: `check_root.py` (in `make test`) checks `mutos_root/` - its
  `crt0.o`/`libc.a` against the references, `libc.a`'s time, the links, the headers
  (and that a program with `<stdio.h>` compiles through them) -, the lookup of
  `src/h/mutos_root.h` (`rootpath_test.c`), and that `mutos_ld` (with `--realbin` also
  the emulated original `ld`) links through it without "out of date".
* `/tests/mutos_ld/`: `check_rflag.py` (in `make check-realbin`) checks `mutos_ld`'s
  extension `-r`/`-d`, which the original refuses: programs linked through a
  relocatable object must run as the same programs linked at once. The port of `ld` is
  checked against the emulated original (`/tests/realbin/`), and its `-i` output against
  a real-hardware link by the MUTOS kernel (`docs/KERNEL_BUILD.md`). See its `README.md`.

### 📜 Legacy & Reference (`/v7`, `/mutos` & Documentation)
* Licensing: `LICENSE` (MIT, the project's own work; its first lines point to
  `NOTICE.md`), `LICENSES/Caldera.txt` (UNIX V7), and `NOTICE.md`, which says which file
  is under which terms (Workflow Guideline 12).
* `/mutos/`: every original file from MUTOS 1700 - reference data under the Golden
  Master Integrity rule (Workflow Guideline 2): never regenerate, re-encode or alter it.
  See its `README.md` (also: the headers compared with v7's copies, the manual pages
  against the binaries).
  * `/mutos/mutos_bin/`: the original binaries from the hardware, as base64 text
    (`*.golden.base64.txt`): the toolchain (`as`, `c0`, `c1`, `c2`, `cc`, `cpp`, `ld`),
    `make`, `ar`, `ranlib`, `nm`, `size`, `strip`, `tsort`, the shell script `lorder`
    and the editors `ed`, `em`. See its `README.md`.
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
* `/v7/libc/gen/`: v7's `atof.c` and `ecvt.c`, the sources of `libc.a`'s `atof.o` (with
  MUTOS's changes) and `ecvt.o` (`tests/mutos_cc/libc_recon/`).
* `/v7/make/`, `/v7/ar/`, `/v7/ranlib/`, `/v7/nm/`, `/v7/size/`, `/v7/strip/`,
  `/v7/tsort/`, `/v7/ed/`: Reference source code of the Version 7 tools whose MUTOS
  binaries are in `/mutos/mutos_bin/` - the scaffolds for their ports. Their header
  copies are partly v7's, not MUTOS's (`a.out.h`, `types.h`, `errno.h`, `setjmp.h`,
  `sgtty.h` differ from `/mutos/mutos_include/usr/include/`; `mutos/README.md`, "The
  headers").
* `/docs/`: Architecture notes, specifications, and design documents.
  * **`docs/TOOLCHAIN_PLAN.md`**: the owner's decisions and their reasons - the ports, the
    MUTOS root, the `-1` switch, MUTOS makefiles (decisions 1 to 12), the corrected mode,
    the corrected copy of `libc.a`, 80186/V30 code behind `-1` (section 7, decisions 13
    to 16), `make install` and the manual pages (section 8, decisions 17 and 18), the last
    corrections (section 9, decision 19). Its decision and section numbers are referred
    to from the code.
  * **`docs/KERNEL_BUILD.md`**: building the MUTOS 1700 kernel with the cross toolchain
    and its original, unchanged makefile, step by step - the result is the original
    kernel byte for byte. **`docs/KERNEL_BUILD_V30.md`**: the same kernel with `-1`, for
    the NEC V30 - the build, its checks, the test medium, the boot (it boots and works on
    the owner's A7100). **`docs/KERNEL_BUILD_CORRECTED.md`**: the kernel in the corrected
    mode - built with the corrected `arith.a` and the rule log, every difference from the
    original build accounted for by `scripts/kcmp.py -t -l`, the boot (and the same with
    `-1`; both boot and work on the A7100). The original kernel is built with
    `MUTOS_MODE=original`.
  * **`docs/RULES.md`**: the register of the rules of the corrected mode and of `-1` -
    each rule's file, hook, state and bug -, the switches and variables, the rule log and
    the accounting.
  * **`docs/PROJECT_MEMORY.md`**: the working agreements with the project owner, his
    decisions with pointers to their records, and his local setup - read at session start
    (Session-Start Protocol), and kept in sync with Claude's conversation memory (Workflow
    Guideline 11).
  * **`docs/MUTOS_ORIGINAL_BUGS.md`**: Every bug found in the original MUTOS 1700
    binaries (`c0`, `c1`, `as`, `ld`, `cpp`, `cc`, `c2`, `ar`, `ranlib`, `make`, `nm`, `size`, `strip`, `tsort`, the script `lorder`, `libc.a`, `ed`, `em`)
    in one place - symptom, trigger, mechanism with its offset in
    the binary, evidence (golden, emulator run, or code reading only), what this
    project's tool does with it (reproduced / refused / modelled / corrected in the
    corrected mode) and a fix idea. Kept current by Workflow Guideline 9.
  * **`docs/MUTOS_C_ABI.md`**: The real MUTOS 1700 C function calling convention and
    C-runtime startup/cleanup behavior (stack frame layout, register save rules,
    `long`-splitting, `crt0`/`exit()` sequence), reverse-engineered byte-for-byte from
    real hardware-linked `crt0.o`/`libc.a`/kernel `.s` objects.
  * **`docs/CPU_REFERENCE.md`**: the 8086, the 80186 and the NEC V30 as the project uses
    them - where they compute differently, the forms `-1` writes, why `-1` does not use
    `enter`/`leave`, the V30's clocks from NEC's manual and as measured on the owner's
    machine.
  * **`docs/C1_PORT_PLAN.md`**, **`docs/C0_PORT_PLAN.md`**: how `c1` and `c0` were
    ported from their binaries - the method every port follows.
  * **`docs/MUTOS_ORIGIN.md`**: where MUTOS 1700 comes from - the V7 kernel with code of
    an early XENIX-86 and System III's `struct var`, the commands as V7 sources compiled
    with the MUTOS compiler (five rebuilt byte for byte), the compiler's XENIX-86 run-time
    conventions, why it is not Venix/86 - with its evidence and sources.
* `/man/`: Manual pages for the Linux Cross-Compiler toolchain components (Workflow
  Guideline 10; `docs/TOOLCHAIN_PLAN.md`, decision 18): a page per command in section 1
  (`mutos_cc.1` with the passes, .. `mutos_em.1`), `mutos_a.out.5`, `mutos_ar.5`,
  `mutos_as.7` (the assembly language) and `mutos_intro.7` (the MUTOS root, the modes,
  the C library); `make install` puts each `man/*.N` into `$(MANDIR)/manN/`
  (`docs/TOOLCHAIN_PLAN.md`, section 8.2).

---

## 🎯 Project Background & Goal
The objective is to develop a historically accurate Cross-Compiler Toolchain under modern Linux (x86_64) that generates executable binaries for the **MUTOS 1700** operating system.
* **Target System**: MUTOS 1700 ran on the East German Robotron A7100 and A7150 office computers.
* **Compatibility**: Based on **Version 7 Unix (V7)**, whose system call numbers and `a.out` object format it keeps, but running on an x86 16-bit architecture (Intel 8086 / NEC V30 Real Mode) instead of the PDP-11.
* **Codebase**: Built upon the original Unix V7 source codes by Dennis Ritchie (`cc`, `as`, `ld`) and upon the original MUTOS 1700 binaries themselves (`mutos/mutos_bin/`), read and re-enacted with the V7 sources as the scaffold.

---

## 🤖 AI Collaboration Persona & Rules
You act as an expert systems programmer, compiler architect, and operating system archaeologist specializing in x86-16 Real Mode and Unix V7.

* **Session-Start Protocol (mandatory, applies from message 1)**: At the start of any
  session on this project, read `CLAUDE.md`, `docs/PROJECT_MEMORY.md` (the working
  agreements with the project owner), `STATUS.md` and `docs/TOOLCHAIN_PLAN.md` - and the
  `README.md` of every part the task concerns (and `docs/RULES.md`,
  `docs/MUTOS_ORIGINAL_BUGS.md`, `docs/MUTOS_C_ABI.md` or `docs/CPU_REFERENCE.md` where
  it touches them) - before doing anything else — do not rely on conversation memory for
  technical depth. Compare Claude's conversation memory of the claude.ai project with
  `docs/PROJECT_MEMORY.md`; what the file lacks goes into this session's patch (Workflow
  Guideline 11).
* **External Spec Verification (mandatory, applies from message 1)**: Do not confirm
  or adopt a user-supplied CPU/encoding/ABI spec as a "reference basis" — even one
  presented as general expert-persona priming before any MUTOS task is named — without
  first checking it against `docs/CPU_REFERENCE.md` and `docs/MUTOS_C_ABI.md`. See the
  callout at the top of this file for a claim that has already slipped through this way.
* **Host Code**: Write clean, portable, and platform-independent host C code (**C99/C11**).
* **Type Safety & Size Constraints**: Encapsulate original 16-bit assumptions (e.g., pointers or `int` being 16-bit) on the 64-bit host system using explicit data types (`int16_t`, `uint16_t`).
* **No Skeletons**: Always generate complete, fully compilable code units during migration or modification. No placeholder code.
* **Code Documentation**: Comment all code strictly in **English**. Comments describe the code and the original it re-enacts, not the history of how it came about.
* **Target Executables**: The generated Linux binaries are named: `mutos_ld`, `mutos_as`, `mutos_cpp`, `mutos_cc`, `mutos_c0`, `mutos_c1`, `mutos_c2`, `mutos_make`, `mutos_ar`, `mutos_ranlib`, `mutos_nm`, `mutos_size`, `mutos_strip`, `mutos_tsort`, `mutos_lorder`, `mutos_ed` and `mutos_em`.
* **Documentation**: A man page for each of the commands `make install` installs
  (`mutos_cc` .. `mutos_em`; the passes `mutos_cpp`, `mutos_c0`, `mutos_c1`, `mutos_c2`
  are described in `mutos_cc(1)`) - see Workflow Guideline 10.

---

## 🛠️ Development & Non-Negotiable Rules

### 📋 Strict Core Requirements
1. **K&R Compatibility**: The C compiler frontend/backend must be 100% K&R compatible.
2. **Binary Format**: The object file and executable format must use the original MUTOS 1700 `a.out` layout.
3. **CLI Interface**: every tool takes the command-line arguments and switches of the
   original MUTOS 1700 binary it ports (which descend from their Unix V7 counterparts).
   Where the originals look for files by absolute path, the tools look under
   `$MUTOS_ROOT` instead (`docs/TOOLCHAIN_PLAN.md`, decision 2); that adds no option. The
   extensions: `ld`'s `-r`/`-d`, `as`'s and `cc`'s `-1` (80186/V30), and `-F`/`-H` in
   `cc`, `as` and `ld` (the corrected mode, `docs/RULES.md`). The corrected mode is the
   default; with `-H` or `MUTOS_MODE=original` every tool does what the original does, and
   the checks against the goldens and the originals run so. Points of the originals worth
   knowing:
   * **`as`'s options** are the binary's, not the manual's: `-o`, `-e`, `-g` (no effect),
     `-C` (leaves the defined, non-global symbols starting with a capital `L` - the
     compiler's `L<number>` labels - out of the symbol table; the original `cc` always
     passes `-gC`), `-l` (a listing `x.L`); the manual's `-L`, `-W`, `-D` and `-T` give
     "Unknown option X ignored." (AS-01). So every object made by `cc -c` - `libc.a`'s
     167 among them - has no `L` symbols, while the kernel goldens, assembled by a plain
     `as`, have them (`tests/mutos_as/README.md`). Known, deliberate exception: the
     kernel goldens keep their `L` symbols, which an object of `cc -c` would not have; they
     are the real hardware's objects and stay as they are.
   * **`cpp`'s `# N "file"` lines**: the original `cc` runs `cpp` *without* `-P` for every
     compile, and the original `c0` takes its messages' file name and line number from
     those lines; `mutos_cpp` writes them as the original does.
   * **`-P` and `-S`**: `cc.c`'s `-P` makes `cc` exit right after `cpp` (`if (pflag) {
     cflag++; continue; }`), before `-S`'s `sflag` is ever reached, so `cc -P -S foo.c`
     produces only `foo.i` - in either order, in the original MUTOS `cc` as in v7's
     (`tests/mutos_cc/README.md`, "Caveats"); `mutos_cc` reproduces it.
   * **`mutos_ld`'s `-r` and `-d`**: the original `ld` refuses both (`ld: -r and -d flags
     not supported`); `mutos_ld` keeps them as a documented extension - v7's meaning with
     MUTOS's object convention, marked "EXTENSION" in `src/mutos_ld/ld.c`, checked by
     `tests/mutos_ld/check_rflag.py`; without them the port is the original.
4. **Headers & Syscalls**: Provide full support for original MUTOS 1700 header files and system calls (mapping x86 software interrupts/traps instead of PDP-11 traps). The original headers are in `/mutos/mutos_include/`; `make` copies its `usr/include/` into the MUTOS root (`docs/TOOLCHAIN_PLAN.md`, decision 3).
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
   * **`long` variables inside C code compiled by `mutos_cc`**: confirmed via real
     hardware-linked `.o` disassembly, see `docs/MUTOS_C_ABI.md` sect. 1.6 — `long`
     locals, constants, parameters, return values and `+`/`-`/`*`/`/`/`%`, wherever the
     original compiler uses them (the ports of `c0` and `c1` reproduce it).
   * **`float`/`double` values do NOT follow it either**: MUTOS 1700's floating
     format keeps the whole value little-endian, the excess-128 exponent in the
     HIGHEST byte and the sign in the top bit of the byte below it (v7's
     "0.1xxx" mantissa otherwise) - read off real `libc.a` data bytes
     (`atof.o`'s `2**56` is `00 00 00 b9`, `ecvt.o`'s `10.0` is `00 00 20 84`),
     not PDP-11 word order. See `src/mutos_as/fltconst.h`.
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
     `static` or not. `mutos_c1` reproduces this truncation-after-underscore
     behavior exactly to stay byte-for-byte compatible with real MUTOS 1700 object
     output.
   * See `tests/mutos_cc/README.md` for the derivation in full and two identifiers
     the test corpus itself had to be renamed for after violating the 7-char limit.

### 📋 Workflow Guidelines
1. **Context Alignment**: Before modifying code in `/src/mutos_<tool>/`, always check the corresponding test suite in `/tests/mutos_<tool>/` to understand the expected behavior and existing edge cases.
2. **Golden Master Integrity**: Do not alter files in `/tests/.../kernel_opt/` or `kernel_nonopt/` unless explicitly instructed. These serve as our regression baseline.
   * The same holds for everything under `/mutos/` - the original binaries, headers and
     manual pages: never regenerated, re-encoded, reformatted or altered (see its
     `README.md`) -, and for the sources of real-hardware goldens elsewhere (the corpus's
     `.c` files, the `.s` probes of `float_coverage/`): a changed comment changes the
     source that was run on the hardware.
   * **Caution — `.o` is ambiguous in this repo**: every `*.o.golden` under `tests/mutos_as/` is precious real hardware-linked **reference data**, not a regenerable build byproduct, even though it shares the `.o` extension with actual build artifacts (e.g. `src/mutos_as/*.o`). A blanket `find . -name "*.o" -delete` or `make clean`-style cleanup run from the repo root will destroy those. `tests/mutos1700_libc/*.o.base64.txt`, `tests/mutos1700_libc/libc.a.base64.txt`, `tests/mutos1700_arith/*.base64.txt` and `tests/mutos1700_crt0/crt0.o.base64.txt` are the same kind of precious real hardware-linked reference data — stored as base64 *text* specifically so a `.o`-glob cleanup can't catch them by accident, but they must never be regenerated, re-encoded, or otherwise altered either. Always scope any build-artifact cleanup to the specific `src/mutos_<tool>/` build directory being cleaned, never to `/tests/`.
     Extend the same care to `tests/mutos_as/v30_speculative/`'s `*.o.crosschecked` files
     (if/when present) — do not delete them in a cleanup sweep either, but also never
     treat them as equivalent to a real `*.o.golden`: they are cross-checked against
     third-party tooling only, not hardware-confirmed (see that directory's own
     `README.md`).
3. **Reference Material**: Use the `/v7/` directory strictly as historical reference. Do not mix V7 logic directly into `mutos` unless explicitly migrating or fixing compatibility bugs.
4. **Header Files**: When changing structs or definitions in `/src/h/`, verify the impacts across `as`, `cc`, and `ld` simultaneously.
5. **Build Requirement**: One top-level `Makefile` builds every tool (`make`/`make test` — see `STATUS.md`'s "Build and checks"), the corrected copy of `libc.a` and the MUTOS root `mutos_root/`; every new tool joins it. `make clean` never touches `tests/` or `mutos/` (Guideline 2).
6. **Documents in step with the code (mandatory)**: a change is only "done" once the
   documents describe the state it leaves - rebuilt and diffed against the real golden
   files first (this project's core verification rule), so that no document states an
   unverified claim as fact. The documents describe the current state and the findings,
   not how they were reached: no session records, no step or round narratives, no dated
   verification runs, no "since"/"until" - the git history keeps the chronology. Where a
   finding goes:
   * `STATUS.md`: each tool's state, its checks, its limits, the open questions - short.
     If a check cannot be re-run (a golden is missing), it says so rather than repeating
     the old claim.
   * The tool's or test directory's `README.md`: the original's behaviour, what the port
     does and refuses, how it is checked.
   * `docs/MUTOS_ORIGINAL_BUGS.md` (Guideline 9), `docs/RULES.md` (a rule), `docs/MUTOS_C_ABI.md`
     (the calling convention, the runtime), `docs/CPU_REFERENCE.md` (the processors),
     `docs/TOOLCHAIN_PLAN.md` (a decision of the owner's and its reasons),
     `docs/PROJECT_MEMORY.md` (an agreement, the owner's setup), a `KERNEL_BUILD` guide
     (the kernel), `tests/rules/README.md` (a run on the hardware).
   * This applies regardless of who or what makes the change — human contributor or AI
     assistant.
   * **Automated backstop**: `make check-docs` (`scripts/check_docs.py`) mechanically
     catches the part of this that's easy to miss by hand — a number restated in more
     than one file that fell out of sync, a stale/renamed filename still quoted
     somewhere, a broken internal link, or a "Last updated" stamp that doesn't match
     the file's actual last commit (for a file with uncommitted changes: today's date,
     the date the pending commit will carry). It runs in CI on every push/PR touching a `.md`
     file (`.github/workflows/docs-consistency.yml`), and — after a one-time
     `make install-hooks` per clone — automatically before every local commit too
     (`.githooks/pre-commit`, blocks the commit on failure; bypass with
     `git commit --no-verify` if genuinely needed). It reads the files `git ls-files`
     lists, so a new file is added to the index (`git add -N`) before it is run on a
     patch. It is a mechanical backstop, not a substitute for the discipline above — it
     only catches drift shaped like its existing checks, not a claim that's internally
     self-consistent but wrong.
7. **Download Delivery Format (mandatory)**: When providing repository file updates,
   default to a **git patch** (a plain `git diff`-format file, applied with `git apply
   patch.file` or `patch -p1 < patch.file` from the repo root), not a zip. Generate it
   from a local clone synced to the person's actual current `HEAD` (fetch/merge
   first — don't assume the sandbox's clone is still current) and verify with
   `git apply --check` (ideally against a fresh clone) before handing it over, so it's
   known to apply cleanly rather than just plausible-looking. State explicitly which
   files the patch touches and why (new vs. modified). A patch applies (or cleanly
   fails) as one atomic unit; with a zip, new (untracked) files are easy to miss when
   copying by hand. Fall back to a zip only when a patch genuinely isn't the right tool
   — e.g. the person explicitly asks for a zip, or the delivery is brand-new binary
   content that isn't already routed through this project's base64-text convention (see
   the `.o`/`.a` golden files above) and so has nothing meaningful to diff.
8. **`dump_temp.py` sync (mandatory)**: `src/mutos_cc/dump_temp.py` (a standalone
   human-readable decoder for any `temp1`/`temp2` — i.e. `.1`/`.2` — file, generated or
   golden) decodes each opcode's argument list from a hardcoded table (`OPCODES`),
   transcribed directly from the `outcode()` call sites of `mutos_c0` - the port of
   the real `c0`, `src/mutos_cc/c0port/`, whose call sites are the original's —
   it does not infer shapes from the byte stream itself. This table goes stale
   silently otherwise, so: any change that adds a new opcode `mutos_c0` emits, changes
   an existing opcode's argument count/order, or adds a new `TY_*`/`SC_*` constant
   (`decode_type()`/`decode_sc()`/`SC_NAMES` in the same file) must update
   `dump_temp.py` in the same change. Verify the update by re-running it against every
   affected `*.1.golden`/`*.2.golden` (`tests/mutos_cc/**/*.1.golden` covers the full
   corpus) and confirm no new opcode stops the dump with a "no confirmed argument shape"
   message that should now be decodable. As `mutos_c0` is the port, `dump_temp.py` has an entry
   for every opcode the original `c0` can write; an opcode without one stops the
   dump cleanly, per its own header comment, rather than guessing.
9. **Bugs of the MUTOS originals (mandatory)**: every bug found in an original MUTOS
   1700 tool - `c0`, `c1`, `as`, `ld`, `cpp`, `cc`, `c2`, `libc.a`, `make`, `ar`,
   `ranlib`, `nm`, `size`, `strip`, `tsort`, `lorder`, `ed`, `em` -
   goes into `docs/MUTOS_ORIGINAL_BUGS.md` in the same change that finds it: an ID, the
   symptom with a minimal trigger where one is known, the mechanism (text or data offset
   in the binary), the evidence (golden, emulator run, or code reading only), what this
   project's tool does with it (reproduces it, refuses there, models it, or corrects it
   in the corrected mode with its rule), and a fix idea. In the original mode the tools
   stay faithful to the original - bugs included; a correction is a rule of the
   corrected mode (`docs/RULES.md`), decided by the owner. A bug found by a test
   (`fuzz_c.py`, a refusal of a port, a real-hardware run) is not done until its entry is
   there.
10. **Man pages**: the pages in `man/` are **English**; **no development details** (no
    history, no plans, no references to this repository's development documents or test
    files - but for the one the owner chose: `mutos_intro(7)` names
    `docs/MUTOS_ORIGINAL_BUGS.md` as the place of the bugs' details, which the pages
    name by their identifiers); **references to the other tools** (`SEE ALSO`, and
    wherever one tool hands work to another); **consistent wording and structure**
    across all pages. The owner's choices (`docs/TOOLCHAIN_PLAN.md`, decision 18): in the
    manner of the MUTOS 1700 pages (their sections, ENVIRONMENT and the modes' added),
    every switch described, the original mode, the corrected mode and `-1` in sections of
    their own (`MODES` in the pages of the commands that have the original mode only),
    every known bug of an original by its identifier and effect - the corrected ones
    under `CORRECTED MODE`, the others under `BUGS`. A change to a tool's behaviour, a
    switch or a bug's state changes its page in the same change. One page per installed
    command, named as the command, in section 1 (`man/mutos_cc.1`); the passes in
    `mutos_cc(1)`, not in pages of their own; the installed root in a page's text through
    the string `Mr` (`.ds Mr /usr/local/lib/mutos_root`, `\*(Mr`), which `make install`
    sets; a page dropped goes into `RETIRED_MAN` of `scripts/install.sh`
    (`docs/TOOLCHAIN_PLAN.md`, sections 8.1 and 8.2).
11. **Claude's memory synced into `docs/PROJECT_MEMORY.md` (mandatory)**: everything
    Claude keeps in its conversation memory of the claude.ai project is in
    `docs/PROJECT_MEMORY.md` too - a working agreement, a decision of the owner's, the
    owner's setup. What Claude files in that memory goes into the file (or into the
    document it belongs to, with a pointer from the file) in the same session, as part of
    the session's patch (Guideline 7) - a patch of the file alone when the session
    delivers no other. What the automatic memory pass files after a turn is caught at the
    next session start: Claude compares its memory with the file and puts what is missing
    into that session's patch. Where the two disagree, the repository wins and the memory
    is corrected.
12. **Licensing**: the project's own work is under the MIT License (`LICENSE`), V7's
    sources and the ports built on them under the Caldera license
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
    change. The Intel and NEC manuals are not in the repository and are not added
    back: what the project uses of them, or of another chip manufacturer's document,
    goes into `docs/CPU_REFERENCE.md` in its own words, with the document named.

### 📋 Lessons that apply to every task

Learned on this project, each the hard way:

* **Never trust a note claiming something is "fixed" without re-verifying it** against
  the current files - rebuild and diff against the goldens first (Guideline 6). And
  verify a comparison's freshness before concluding a fix "didn't work": stale output
  files re-read have looked like non-fixes.
* **Real output already in the repo is evidence.** `tests/mutos_as/kernel_nonopt/*.s`
  is thousands of lines of real non-optimized `c1` output, and `libc.a`'s objects are
  real compiler, assembler and hand-coded runtime output - their symbol tables name a
  runtime's entry points, their disassembly gives its calling convention, their data
  segments hold values in the target's formats. Grep them for an idiom before
  extrapolating from one or two goldens, or before calling a shape "waiting for a
  golden"; four of `libc.a`'s objects (`atof.o`, `ecvt.o`, `gcvt.o`, `fltpr.o`) are C
  compiled with `-O`, so take only what `c2` cannot have changed.
* **Evidence from a boundary case cannot tell two rules apart.** A rule inferred from a
  sample: ask which other rule the same sample also fits, and look for a sample that
  separates them. Optimized real output supports a rule only where it tells the rules
  apart. A model fitted to samples is only as good as its candidate set - run the real
  thing (the emulated original, `libc.a`'s own code) on the model's whole input space
  when you have it.
* **Don't assume an unknown vendor convention is unmatchable** - instrument and diff
  against ground truth: the symbol-table order and the relocation coverage turned out to
  be simple rules. Useful tools: a symbol diff (every TEXT/DATA symbol's address from the
  real object against one's own, sorted by address, the first divergence); a
  per-statement location-counter-delta against output growth where no symbol moves;
  AddressSanitizer for buffer-overflow-class bugs.
* **"Unknown, so ignored" is only safe for a directive that emits nothing.** A directive
  or opcode that reserves or writes bytes is implemented or refused, never dropped. Key
  a refusal on the rule it enforces, not on one operand kind.
* **A semantic check finds bugs the golden corpus structurally cannot**, and assembling
  generated output finds code the 8086 does not have - but neither alone catches legal
  code that computes the wrong thing. Run what you build, when you can: link and execute
  it under the emulator. When such a check flags a program, compare the previous build's
  output first: identical output means a pre-existing bug, not a regression. A baseline
  that "passes" can be right by luck - check intermediate state, and re-run with other
  initial values.
* **A label number off by one is evidence of something that writes nothing**: v7 hands
  out intermediate-code label numbers from one counter (`isn`) at places that leave no
  trace in the stream (the lexer numbers every string token).
* **The library is part of the program.** The original `c1`'s output passes through
  `libc.a` (`atof`, `printf`, `itod`, `aldiv`), and some of those are not what C
  computes; only running the original on inputs at the routine's own path boundaries
  shows it.
* **The oracle is a model too.** The emulator runs the originals on an 80386's
  semantics; where an emulated original and the hardware could differ, check the
  instruction against the hardware's documentation (`docs/CPU_REFERENCE.md`) and fix the
  oracle, rather than build the port around it. A difference at a resource limit is as
  likely the oracle's as the port's: look at what the host's call returned (the emulator
  once ignored a short `write()`).
* **A value of the host is not a value of the original.** Where a port takes something
  from the host - a process number, a descriptor, a size, a time - it keeps the host's
  type, and its check creates the host's range on purpose (`check_pid.py`).
* **An extension without an oracle needs a check of what it is for** (`ld -r`: well-formed
  objects, wrong programs, until a program linked through `-r` was run against the same
  program linked at once).
* **A golden set can arrive incomplete, and a harness that skips quietly hides it**:
  list what each recipe makes and what came back, and make a harness report what it
  skips. A check run on another machine prints its reasons into the log (`cmp` without
  `-s`), and a prediction of time starts by asking the machine's clock and memory.
* **A consistency check must agree with the moment it runs at** (`check_docs.py`'s
  stamp check expects today's date for a file with uncommitted changes), and a check
  that reads the tracked files sees nothing of a new one (Guideline 6).
* **A plan or status that says "done" is still a claim**: write a status only after the
  run that shows it.
* **A user-supplied technical spec framed as generic "expert persona priming"** can
  bypass the session-start protocol if that protocol is only triggered by requests that
  self-identify as MUTOS work: the protocol applies from message 1.

---

## 🗺️ Method & Current Focus
The project follows a strict **Bottom-Up** strategy. See **[`STATUS.md`](./STATUS.md)**
for the verified state of each tool.

**Method for every tool**: a port of the original MUTOS 1700 binary - the binary is the
specification, the v7 source the scaffold where there is one, and the original running
under the emulator (`tests/realbin/`) the oracle on every golden and on random input
(`docs/C0_PORT_PLAN.md`, `docs/C1_PORT_PLAN.md`; `docs/TOOLCHAIN_PLAN.md`, sections 2
and 3).

**The MUTOS root**: every absolute path an original tool has compiled in (`/lib/crt0.o`,
`/lib/c0`, `-lc` → `/lib/libc.a`, `/usr/include`) is looked up under `$MUTOS_ROOT` - an
environment variable, by default the build tree's `mutos_root/` (compiled in at build
time). No new command-line option; the host's own `/lib` and `/usr/lib` are never used.

**The corrected mode and `-1`** (`docs/TOOLCHAIN_PLAN.md`, section 7): the bugs of the
originals the owner chose are corrected in the corrected mode, the default; the
original's behaviour stays selectable (`-H`, `MUTOS_MODE=original`); the corrected mode
links a corrected copy of `libc.a`, the original archive untouched; `c1`/`c2` write
80186/V30 code behind `-1`. Every change is a rule of its own, in a file of its own with
one hook, listed in `docs/RULES.md`; in the original mode every tool does what the
original does.

### 📌 Active Goal
* Nothing planned; what comes next is the owner's to decide (`docs/TOOLCHAIN_PLAN.md`,
  section 9). `STATUS.md` has the open questions.
