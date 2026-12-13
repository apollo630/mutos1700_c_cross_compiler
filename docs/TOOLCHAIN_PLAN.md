# Toolchain plan — from the compiler passes to a complete cross toolchain

Written 2026-10-20, from the decisions taken that day with the project
owner. It continues where `docs/C1_PORT_PLAN.md` and `docs/C0_PORT_PLAN.md`
ended: the compiler passes are ports of the originals; the driver, the
optimizer, the archiver and support for MUTOS makefiles are missing, and
three of the existing tools (`mutos_cpp`, `mutos_ld`, `mutos_as`) are
re-implementations whose behaviour beyond the goldens was never compared
with the originals. Decisions taken later with the project owner are
dated where they stand (2026-10-25: the headers in the MUTOS root,
decision 3; the port of `make` and of the other tools brought from the
hardware, decision 10).

**Status (2026-11-02): steps 0 to 9 are done** (section 3). Step 5 -
the differential fuzzer for `mutos_as`, the switch `-1`, `-C` - measured the
re-implementation against the original; whether to port `mutos_as` is the
project owner's decision, with the measurements and a recommendation in
`STATUS.md` (Milestone 2). Step 6 - the ports of `ar` and `ranlib`, with
`bin/ar` and `bin/ranlib` in the root - was done on 2026-10-26. Step 7 - the
port of `make`, with `bin/make` in the root - was done on 2026-11-02, and so was
step 8, the ports of `nm`, `size`, `strip`, `tsort` and `lorder`, with `bin/nm`,
`bin/size`, `bin/strip`, `bin/tsort` and `bin/lorder` in the root, and step 9,
the ports of `ed` and of `em`'s line mode, with `bin/ed` and `bin/em` in the
root - the MUTOS kernel's makefile, which edits itself with `ed` and
post-processes `mch.s` with `em`, runs through `mutos_make` with them.

**What follows (decided 2026-11-08)**: the bugs of the originals are
corrected in a mode of their own, which becomes the default at the end, and
`c1`/`c2` generate 80186/V30 code behind `-1` - section 7 (decisions 13 to
16, stages F and V). The corrected mode links a corrected copy of `libc.a`,
in which only measured runtime bugs are corrected; the original stays.
`make install` and the manual pages come after; `STATUS.md`'s "Next up" follows this plan.

**Status (2026-12-05): F0 to F5 and V1 to V4 are done** (sections 7.3 and
7.4); F3b's check on the hardware passed on 2026-11-14, V4's kit and V4b's
timing kit ran on the owner's A7100 (NEC V30) on 2026-11-21, every value as
predicted, and on 2026-11-28 the kernel built with `-1` booted and worked
there (`docs/KERNEL_BUILD_V30.md`, "The result on the A7100"). Stage V is
done; F4, the corrections the owner chose, was finished on 2026-12-02, and
so was AS, the port of `as` (decided 2026-12-01): every tool of the chain
is now a port of its original. F4b, the corrections of `as` and `-1`'s
tidying (decided 2026-12-02), was done on 2026-12-03, and so was F5: the
corrected mode is the tools' default, every check against the goldens and
the originals runs in the original mode itself, and the kernel in the
corrected mode has its guide (`docs/KERNEL_BUILD_CORRECTED.md`); on
2026-12-05 that kernel booted and worked on the owner's A7100 ("The result
on the A7100" there), and so stage F is done too. `make install` was
decided and done on 2026-12-05 (section 8, decision 17), and the manual
pages were written on 2026-12-06 (section 8.4, decision 18): the plan is
done. The question the pages left, `as`'s `bc` and `bnc`, was decided on
2026-12-13 (section 6: AS-20).

**Status (2026-12-13)**: the owner settled what was still open the same
day (section 9): stage F gets a last step, F6 (decision 19) - seven bugs
corrected in the corrected mode, and names of more than 14 characters
refused by `cc` and `ar` -; `cc -o name.c` is meant, not a bug; `atof.o`
and `ecvt.o` are made byte for byte from v7's sources; the goldens of
Milestone 1, the 8087 passes and `em`'s screen mode will not come; and no
MUTOS source for the V30 exists to check `-1` against. **F6 done the
same day** (section 9.1), a patch per bug. Next: nothing planned; the
owner's to decide.

**The test of it all (2026-11-07)**: the project owner built the MUTOS 1700
kernel on Linux with its original, unchanged makefile, through `mutos_make` and
the ported tools - all 61 objects are the real-hardware goldens of
`tests/mutos_as/kernel_opt/`, and the kernel is the one the original build made
on the hardware, byte for byte (`docs/KERNEL_BUILD.md`; `STATUS.md`, "The MUTOS
kernel, built with the cross toolchain").

## 1. Where things stand

| Tool | Today | Checked against |
|---|---|---|
| `mutos_cpp` | port of the original `cpp` (2026-10-22; until then a re-implementation without `# N "file"` lines or a default include directory) | the emulated original: every `.i` golden's source with and without `-P`, differential fuzzing |
| `mutos_c0` | port of the original `c0` (2026-10-18) | the emulated original: every golden, differential fuzzing |
| `mutos_c1` | port of the original `c1` (2026-10-13) | the emulated original at four depths, differential fuzzing |
| `mutos_c2` | port of the original `c2` (2026-10-25) | the emulated original: every `.s` golden three ways (`c2 in out`, `c2 - in out`, `c2 <in >out`), hand-written cases, differential fuzzing; `tests/mutos_as/kernel_opt/`'s nine real-hardware sources, also through `mutos_cc -O -S` |
| `mutos_as` | port of the original `as` (2026-12-02, step AS; until then a re-implementation, measured against the original in step 5); `-1` (the 80186/V30 instructions), `-F`, `-H` and the rule L-05 its extensions | 76 `.o` goldens, the floating conversion against `libc.a`'s own `atof`; the emulated original: every golden and compiler `.s`, hand-written cases, differential fuzzing (`tests/realbin/ascmp.py`, `asfuzz.py`) |
| `mutos_ld` | port of the original `ld` (2026-10-22; until then a port of v7's `ld.c` with the MUTOS deltas known then), `-r`/`-d` an extension | the emulated original: every compiled golden linked with a matrix of options, hand-written cases, differential fuzzing (its own goldens `myhello`/`idhello` are missing from the tree); the extension by running programs linked through `-r`; its `-i` output against the MUTOS kernel linked on the hardware (2026-11-07: the same bytes) |
| `mutos_cc` | port of the original `cc` (2026-10-24) | the emulated original, its passes traced: a matrix of command lines, the corpus with the original passes run in both, the ported chain against the original chain and the goldens, differential fuzzing |
| `mutos_ar` | port of the original `ar` (2026-10-26) | the emulated original: hand-written command sequences, differential fuzzing (files and archives changed between the commands, damaged archives); libc.a rebuilt from its 167 objects |
| `mutos_ranlib` | port of the original `ranlib` (2026-10-26); runs `mutos_ar` through the root's `bin/ar` as the original runs `ar` through the shell | the emulated original `ranlib` and `ar`: hand-written cases, differential fuzzing; libc.a rebuilt from its 167 objects, `__.SYMDEF` included |
| `mutos_make` | port of the original `make` (2026-11-02); its commands run by the host's `/bin/sh` and the `PATH` with the root's `bin/` first | the emulated original (its `fork`/`exece`/`wait` faked, the commands the host's, fake tools in the root): hand-written cases, the corpus's `Makefile.mutos` files, differential fuzzing; the corpus's makefiles through `mutos_make` and the ported tools against the goldens |
| `mutos_nm`, `mutos_size`, `mutos_strip`, `mutos_tsort` | ports of the original `nm`, `size`, `strip` and `tsort` (2026-11-02); the stdio they share is `src/h/mutos_stdio.h` | the emulated originals: every object and archive of the tree (the compiled goldens, `crt0.o`, `libc.a`) with every option, hand-written cases, differential fuzzing; `tests/mutos_binutils/check_tools.py` without an emulator |
| `mutos_lorder` | the original shell script (2026-11-02), run by the host's `sh` with `$MUTOS_ROOT/bin/nm` and the host's `sed`, `sort` and `join` | the original script with the emulated `nm`: `libc.a`'s objects, hand-written cases, differential fuzzing; `lorder libc.a \| tsort` without an emulator |
| `mutos_ed` | port of the original `ed` (2026-11-02): v7's `ed.c` with two MUTOS changes, rebuilt byte for byte by the project's own `cc -O -s` | the emulated original: hand-written scripts (every command, the error paths, the 16-bit addresses, overruns, the kernel makefile's eddep scripts) from a file and through a pipe, differential fuzzing; the kernel's makefile through `mutos_make` without an emulator |
| `mutos_em` | port of the original `em`'s line mode (2026-11-02): the original `ed` with em's `main()`, `commands()`, input reader, session log and commands; the screen mode (`o`) refused | the emulated original: ed's scripts and em's own (options, "sure?", `z`, `"`, `&`, `%`, `<`, `>`, `h`, 8-bit text, `-r`), differential fuzzing; the kernel's `mch.i` with `fakeawk` gives the real `mch.s` |

The originals run under `tests/realbin/mutosemu.py`: `cpp`, `c0`, `c1`,
`as` since 2026-10-12, and on 2026-10-20 also `c2`, `ld` and - with
`fork`/`exece`/`wait` faked, first in a scratch harness, since step 0 by
the emulator and traced by `tests/realbin/cctrace.py` - `cc`. What they showed
is in `docs/devlog/originals_and_ports.md`, "The other originals as
oracles (2026-10-20)"; the points that shape this plan are in section 5.

## 2. Decisions (2026-10-20)

1. **Ports as `c0` and `c1` were ported**: from the binary, with the v7
   source as the scaffold where there is one, checked against the
   emulated original on every golden and on random input.
2. **A MUTOS root.** One directory mirrors the MUTOS file system; every
   absolute path an original tool has compiled in is looked up under it
   (`/lib/crt0.o` → `$MUTOS_ROOT/lib/crt0.o`). Its location: the
   environment variable `MUTOS_ROOT`, otherwise a default compiled in at
   build time - the absolute path of the build tree's `mutos_root/`
   (rebuild, or set `MUTOS_ROOT`, after moving the tree). No new
   command-line option, so the command lines stay those of the
   originals. The host's own `/lib` and `/usr/lib` are never used (on
   some distributions `/usr/lib/libc.a` is glibc's).
3. **`mutos_root/`** sits at the top of the repository, is ignored by git
   and removed by `make clean`; the build fills it:

   | Path | What |
   |---|---|
   | `lib/crt0.o` | decoded from `tests/mutos1700_crt0/crt0.o.base64.txt` |
   | `lib/libc.a` | decoded from `tests/mutos1700_libc/libc.a.base64.txt` as it is (not re-archived from the 167 objects), its modification time set to its `__.SYMDEF` time, 1989-01-31 20:41:17 UTC, so that `ld` uses the table without "out of date" |
   | `lib/cpp`, `lib/c0`, `lib/c1`, `lib/c2`, `bin/as`, `bin/ld`, `bin/cc` | symbolic links to `mutos_cpp`, `mutos_c0`, ... - the passes are found through the root, so the driver maps each of the original's paths one to one, and `-B`/`-t` keep their meaning |
   | `usr/lib/` | empty: for the user's own libraries |
   | `usr/include/` | the original headers: `mutos/mutos_include/usr/include/` copied as it is, `sys/` and `local/` included (decided 2026-10-25; until then empty) |
   | `tmp/` | the temporary files the originals name under `/tmp` (`ld`'s `/tmp/ldaXXXXXX`, `cc`'s `/tmp/ctm...`) - added with step 2 (2026-10-22) |

   `make install` comes later - **decided and done 2026-12-05** (decision
   17, section 8): an installed root of its own, which the installed tools
   have compiled in.
4. **`mutos_cpp` becomes a port** of the original `cpp` (Reiser's, SCCS
   `cpp.c 1.6 12/12/86`; the binary has its symbol table). That brings
   the `# N "file"` lines a compile without `-P` writes - the real `c0`
   takes its messages' file names and line numbers from them -, the
   default include directory (`/usr/include` → `$MUTOS_ROOT/usr/include`),
   and the four cases `mutos_cpp` simplifies. Settled with the port
   (2026-10-22): an absolute `#include` name in a source, and every file
   found through the default directory or such a name, is a MUTOS path too
   (under the root); names from the command line - the input, the output,
   `-I` - are the host's. The project owner confirmed this rule on
   2026-10-22: paths of the MUTOS file system are looked up under
   `$MUTOS_ROOT`; the port of `ld` follows it (decision 5).
5. **`mutos_ld` becomes a port** of the original `ld`. `-lX` is
   `$MUTOS_ROOT/lib/libX.a`, then `$MUTOS_ROOT/usr/lib/libX.a`, never the
   current directory (the original's order). `-r` and `-d`, which the
   original refuses, stay as a documented extension. Settled with the port
   (2026-10-22): its temporary file `/tmp/ldaXXXXXX` is under the root too
   (`tmp/`, decision 3); the output's own temporary name `..ldtmpXXXXXX`,
   `a.out` and the command line's names are relative to the current
   directory or the host's; the extension gives `-r` v7's meaning with
   MUTOS's object convention (data and BSS values offsets in their own
   segment, the byte-shifted relocation words kept).
6. **`mutos_cc` is a port of the original `cc`** (0407, text 8,026
   bytes), not of `v7/cc/cc.c`, which it differs from (section 5). It
   passes `$MUTOS_ROOT/lib/crt0.o` and `-lc` to `ld`, as the original
   passes `/lib/crt0.o` and `-lc`. Files the root does not have
   (`mcrt0.o` for `-p`, `crt2.o`/`crt20.o`/`lib2.a` for `-2`/`-20`, the
   `-f` passes and `libf.a`) fail as on a MUTOS system without them.
   Settled with the port (2026-10-24): the passes get host paths - `cc`
   passes its MUTOS paths on (`/tmp/ctm4...`, `/lib/crt0.o`) as the paths
   under the root, its command line's names as they are - and run with
   `MUTOS_ROOT` set to `cc`'s root; a name `cc` builds from both (`-B`'s
   prefix and `c0`) is a MUTOS path only if its leading `/` is not the
   command line's.
7. **`mutos_c2` is a port** of the original `c2`, for the 8086 only (the
   original has no 80186/V30 transformation).
8. **`mutos_c1` and `mutos_c2` stay without 80186/V30 code generation**
   until the 8086 toolchain works completely; whether and how it comes is
   decided then. **Decided 2026-11-08**: it comes, behind `-1`, as a closed
   list of three rules (decision 15, section 7).
9. **`mutos_as` is not ported now.** It takes `-g` and `-C` (which the
   original `cc` always passes): `-g` has no effect in the original and
   none here (it is on from the start, 2026-12-06: AS-01); `-C` leaves the defined, non-global symbols starting with `L`
   out of the symbol table - measured on the original, 2026-10-25, and done
   in `mutos_as`. No 8087 support is needed. A differential fuzzer against
   the emulated original measured the differences (step 5, done
   2026-10-25: `STATUS.md`, Milestone 2); the port itself is decided from
   them - the owner's decision, with a recommendation. The 80186/V30
   instructions are behind the switch `-1` (section 4). **Decided
   2026-12-01**: `as` is ported as well, from its binary as every other
   tool, in a step of its own after F4 and before F5 (section 7.5, "AS");
   what `mutos_as` has beyond the original is kept as an extension - `-1`
   with the 80186/V30 words and its refusals of `push`/`imul` constants out
   of range, the report of `-1` (decision 16), `-F`/`-H` and the rule L-05.
   The `.comm` difference (`STATUS.md`, Milestone 2) goes with the port;
   `mutos_as` is not changed for it before. **Done 2026-12-02** (step AS,
   section 7.3; `STATUS.md`, "Step AS"). **Decided 2026-12-02**, after the
   port (Claude's recommendations, step F4b): `-1` keeps the 80186/V30 words
   and forms and nothing else - the eight other spellings the re-implementation
   had (`inb`, `outb`, `movsw`, `scas`, `scasb`, `repe`, `repne`, `bloss`) go;
   the original has every one of those instructions under its own name, and
   nothing in the tree writes them -; a shift count of `-1` must be 0 to 31 and
   known in pass 1, as the original wants a count it takes (1) known then; a
   byte constant out of range is an error of `as`. In the corrected mode the
   bugs of `as` are corrected but AS-01 and AS-02 (section 7.3, F4b).
10. **`make` and the other tools are ported** (decided 2026-10-25). The
    plan of 2026-10-20 was a wrapper `mutos_make` around the host's `make`
    (its built-in rules off, the MUTOS `make`'s rules from a file,
    `$MUTOS_ROOT/bin` first in `PATH`) and a port of `make` decided
    later; it is replaced: `mutos_make` is a port of the original `make`,
    from its binary with `v7/make/` as the scaffold, as every other tool
    (decision 1). So are all the other binaries brought on 2026-10-25
    (decision 11): `ar`, `ranlib` - a makefile that builds a library needs
    them, and the host's `ar` writes a format `mutos_ld` cannot read -,
    `nm`, `size`, `strip`, `tsort`, the editors `ed` and `em` (`em` has no
    v7 source: the binary alone), and `lorder`, which is a shell script,
    not a binary. The executables: `mutos_make`, `mutos_ar`,
    `mutos_ranlib`, `mutos_nm`, `mutos_size`, `mutos_strip`, `mutos_tsort`,
    `mutos_lorder`, `mutos_ed`, `mutos_em`. A recipe with an absolute path
    (`/lib/c0`) is run by the host's shell and cannot be redirected by any
    `make`; such makefiles need the path as a macro (`make
    CC=$MUTOS_ROOT/bin/cc CPP=$MUTOS_ROOT/lib/cpp C0=$MUTOS_ROOT/lib/c0`).
    With the host's `make` that works for all thirteen
    `tests/mutos_cc/*/Makefile.mutos` since the driver exists: every `.s`,
    `.i`, `.1` and `.2` the golden but `fltprobe/p19_open3.s`, which
    `mutos_c1` refuses as `invalid_goldens.txt` says; `fltprobe`'s needs
    `-i`, because its ten probes in `c1_errors.txt` end with `c1`'s
    messages and exit status 1, as on the hardware (2026-10-25; on
    2026-10-24 the twelve others were run).
11. **Binaries and manual pages from the hardware**: the project owner
    brings `make`, `ar`, `ranlib` (and `lorder`, `tsort`, `nm`, `size`,
    `strip` as makefiles need them) into `mutos_bin/`, and the MUTOS `make`
    manual page as reference material. **Done 2026-10-25**: every
    original file is under `mutos/` since - the eight tools (`lorder` a
    shell script) with `ed` and `em` in `mutos/mutos_bin/`, the manual
    pages of all eight, `make`'s included (and `as`, `cc`, `ld`, `ed`,
    `a.out(5)`, `ar(5)`, `types(5)`, `filsys(5)`) in `mutos/mutos_man/`,
    the original headers in `mutos/mutos_include/`; v7's
    sources of `make`, `ar`, `ranlib`, `nm`, `size`, `strip`, `tsort` and
    `ed` in `v7/`. What they showed: `docs/devlog/originals_and_ports.md`,
    "The originals of 2026-10-25" - among it that the original `make`'s
    built-in rules and macros are v7's `builtin[]`, string for string.
12. **Manual pages** (`man/`) are written at the end of the project; the
    existing ones stay as they are until then, also where they no longer
    describe the tools. Requirements: English, no development details,
    references to the other tools, consistent wording and structure
    throughout.

## 3. Order of work

| Step | What | Checked by |
|---|---|---|
| 0 | Infrastructure: `mutosemu.py` serves `fork`/`exece`/`wait` (faked as above), `fstat`, `chmod`, `umask`, `link`, and a tracer for `cc` joins `tests/realbin/`; `mutos_root/` and the `MUTOS_ROOT` lookup (one header in `src/h/` for every tool); a `.gitignore` (the repository had none) for `mutos_root/` and the build products; `mutos_as` accepts `-g`/`-C` | the real `cc` and `ld` run as oracles; `make test` unchanged. **Done 2026-10-20**: `cctrace.py goldens` - the traced `cc`, running the original passes, gives 132/132 `.s` (`cc -S`, with `c1`'s messages and exit status), 132/132 `.i` (`cc -P`), 9/9 `kernel_opt/` sources (`cc -O -S`); the original `ld` leaves its output (against `mutos_ld`: section 5); `make test` as before, plus `tests/mutos_root/check_root.py` |
| 1 | Port of `cpp` | the emulated original on the 137 `.i` goldens with and without `-P`, differential fuzzing (macros, conditionals, includes, comments). **Done 2026-10-22**: `src/mutos_cpp/` is the original read from its binary, on an image of its data segment; `cppcmp.py goldens` 411/411 identical (with `-P`, without, into an output file), the differential fuzzing in `STATUS.md` (Milestone 3) without a difference; thirteen bugs of the original found (CPP-01 to CPP-13; a fourteenth, CPP-14, on 2026-10-25) |
| 2 | Port of `ld` | the emulated original: every compiled golden linked with `crt0.o` and `libc.a`, with `-i`, `-n`, `-s`, `-x`, `-X`, `-u`, `-e`, `-o`, archive search, messages and exit status; this replaces the missing `myhello`/`idhello` goldens. **Done 2026-10-22**: `src/mutos_ld/` is the original read from its binary, on an image of its data segment; `ldcmp.py goldens` 1,572/1,572 the same (131 goldens, twelve command lines each: messages, exit status, the files left), the hand-written cases and the differential fuzzing in `STATUS.md` (Milestone 1) without a difference; the extension `-r`/`-d` checked by running programs linked through it (`tests/mutos_ld/check_rflag.py`); eight bugs of the original found (LD-01 to LD-08) |
| 3 | Port of `cc` | the tracer: every pass's path and arguments, messages and exit status over a matrix of options, the original's against the port's; whole programs through the chain. **Done 2026-10-24**: `src/mutos_cc/ccport/` is the original read from its binary, on an image of its 64K segment (text, data, heap, `main()`'s frame); `cccmp.py` - the port's passes a stub that logs its arguments - 177 command lines traced (175 the same, 2 refused), the corpus with the original passes run in both 124/124, the ported chain against the original chain 124/124 (the same `a.out`) and against the goldens (`cc -S` 132/132, `cc -P` 132/132, `cc -O -S` 9/9 with the original `c2`), differential fuzzing in `STATUS.md` (Milestone 4) without a difference; six bugs of the original found (CC-01 to CC-06) |
| 4 | Port of `c2` | the emulated original on all 132 `.s` goldens and on `c1fuzz.py`'s programs; `tests/mutos_as/kernel_opt/`'s nine sources from `11_kernel` (the original gives them byte for byte). **Done 2026-10-25**: `src/mutos_cc/c2port/` is the original read from its binary, on an image of its data segment with libc.a's stdio in it; `c2cmp.py goldens` 396/396 the same (132 goldens three ways: into a file, with the statistics, through stdin and stdout), the nine `kernel_opt/` sources byte for byte - also through `mutos_cc -O -S` (`check_driver.py`, `cccmp.py goldens`) -, the hand-written cases and the differential fuzzing (the real compiler's output for `c1fuzz.py`'s and `fuzz_c.py`'s programs, assembly made for `c2`'s passes, both damaged) in `STATUS.md` (Milestone 5) without a difference; seven bugs of the original found (C2-01 to C2-07), two of them endless loops the port refuses |
| 5 | `mutos_as`: differential fuzzer, the `-1` switch | the emulated original; then the decision on a port. **Done 2026-10-25**: `tests/realbin/ascmp.py` (a comparator that sorts every run into a class) and `asfuzz.py` (differential fuzzing, five generators, reduced and clustered findings, the table of all 273 instruction words); `-1` and `-C` implemented (`tests/mutos_as/check_switches.sh`); the compiler's own output assembles to the same object as the original's in all 1,284 of the 1,409 compiled test programs the original accepts (the other 125 are the compiler's own invalid output) and in every `.s` of the tree it accepts; the fuzzer's findings that hand-written code could meet are fixed (list in `STATUS.md`), the rest measured and kept (the options `-e`/`-l`, the exit statuses, the messages, the 8087 words, leniency); eleven bugs of the original found (AS-04 to AS-14, besides AS-01 and AS-02 re-measured); the decision on a port is the project owner's - recommendation in `STATUS.md` ("Step 5 of the plan"): not now, after step 6 |
| 6 | Ports of `ar` and `ranlib`; `bin/` in the root for the new tools | the emulated original: archives made and changed with every key, `libc.a` rebuilt from its 167 objects against the original archive, `__.SYMDEF` included; differential fuzzing. **Done 2026-10-26**: `src/mutos_ar/` and `src/mutos_ranlib/` are the originals read from their binaries - none of the 33 functions of `ar.o` and the five of `ranlib.o` differs from v7's in what it does, the representation (26-byte headers, longs high word first, signed chars) and the libc.a underneath do (`perror`'s 41 texts, `mktemp`, `ctime`, the twenty stdio slots) -; `mutos_ranlib` starts `$MUTOS_ROOT/bin/ar`, the root's link to `mutos_ar`, where the original goes through `/bin/sh -c`; `bin/ar` and `bin/ranlib` in the root (`scripts/mutos_root.sh`, `check_root.py`); `arcmp.py cases` 366 runs (364 the same, 2 refused) and `ranlibcmp.py cases` 146 runs (139 the same, 6 refused, 1 endless), the differential fuzzing in `STATUS.md` (Milestone 6) without a difference; libc.a rebuilt from its 167 objects by `mutos_ar rc` and `mutos_ranlib` is the original archive byte for byte but for `__.SYMDEF`'s time (five seconds past the clock), group and mode - against the emulated originals (`ranlibcmp.py libc`) and in `make test` without an emulator (`tests/mutos_ar/check_libc.py`); twelve bugs of the original found (AR-01 to AR-05, RL-01 to RL-07) |
| 7 | Port of `make` | the emulated original, its `fork`/`exece`/`wait` faked as for `cc` and the commands it runs traced: the corpus's `Makefile.mutos` files, makefiles written for its rules, macros and options, differential fuzzing; then the corpus's makefiles through `mutos_make` and the ported tools against the goldens. **Done 2026-11-02**: `src/mutos_make/` is the original read from its binary - 49 of its 50 functions are v7's (they compile with the project's own `cc -O -Dunix` to the original's bytes, but for `METERFILE`, MUTOS's `struct nlist` and `NLEFTS` 300), `yyparse()` is yacc's skeleton on the eight tables and `builtin[]` the generator `tests/realbin/maketables.py --c` writes from the binary -, with the libc.a underneath modelled (16-bit `int`, signed `char`, 512-byte stdout blocks, `(null)`, the 64K segment counted, directories as MUTOS shows them); `bin/make` in the root; the commands run by the host's `/bin/sh`, with `$MUTOS_ROOT/bin` first in `PATH`. `makecmp.py cases` 457 runs (307 sequences) without a difference, `makecmp.py corpus` 312 runs of the thirteen `Makefile.mutos`, `makefuzz.py` in `STATUS.md` (Milestone 6); `tests/mutos_make/check_corpus.py` (in `make test`): the thirteen makefiles through `mutos_make` and the ported tools give 131 `.s` (and the refused `p19_open3`), 132 `.i`, `.1`, `.2` as the goldens; thirteen bugs of the original (MK-01 to MK-13) |
| 8 | Ports of `nm`, `size`, `strip`, `tsort`; `lorder` | the emulated original on every object and archive of the tree (the compiled goldens, `crt0.o`, `libc.a`) with each option; `lorder` and `tsort` on `libc.a`'s objects. **Done 2026-11-02** (`STATUS.md`, Milestone 6) |
| 9 | Ports of `ed` and `em` | the emulated original on scripted editing sessions. **Done 2026-11-02**: `src/mutos_ed/` is the original `ed` - v7's `ed.c` with two changes (`j` with one address joins it and the next, `m` onto itself does nothing), which the project's own `cc -O -s` compiles to the original binary byte for byte -, with the 8086's representation kept (16-bit addresses that wrap, the line table at 0x4104, the bss arrays one behind the other, the seek to the end of the input after an error); `src/mutos_em/` is the original `em`'s line mode - em has no source: 33 of ed's functions are in it unchanged, ten changed, the rest em's own (`tests/realbin/emmap.txt`) -, the screen mode `o` refused; `bin/ed` and `bin/em` in the root. `edcmp.py cases` and `edfuzz.py` against the emulated originals without a difference (`STATUS.md`); `tests/mutos_ed/check_editors.py` (in `make test`): the kernel's makefile through `mutos_make` - the machine and option targets and `depend`, which run `ed - Makefile <eddep`, and the `mch` rule (`cc -P`, `em mch.i <fakeawk`, `cc -c`), which gives the real `mch.s` and `mch.o`; 21 bugs of the originals (ED-01 to ED-08, EM-01 to EM-13) |

Steps 6 to 9 in this order were proposed on 2026-10-25 (the archiver
first, since `make`'s library makefiles need it; the editors last, since
no makefile does). After step 9: the corrections and the 80186/V30 code of
section 7 (decided 2026-11-08), then `make install` (done 2026-12-05,
section 8) and the manual pages.

## 4. The switch `-1` (decided 2026-10-20)

`mutos_as -1` accepts the 80186 instructions `mutos_as` implements
(`pusha`, `popa`, `push` with an immediate, `insb`/`insw`/`outsb`/`outsw`,
`enter`, `leave`, `bound`, `imul` with an immediate, shifts and rotates
by an immediate count) - the set the 80186, 80188, NEC V20 and V30 share;
no NEC-only instruction. The name: the original reads its options letter
by letter (`-mv30` would be four unknown options to it, and to a later
port), `-1` is free in `as`, `cc` and `ld`, `cc` already has digit
options (`-2`, `-20`), and the 1 stands for the 80186.

Without `-1`, `mutos_as` does what the original does with such a line:
an identifier it does not know as an instruction starts an expression,
which assembles to a word referring to an undefined external of that
name (AS-02 in `docs/MUTOS_ORIGINAL_BUGS.md`); the link then fails with
`Undefined: pusha` - a C program cannot define a name without the
leading `_`. That keeps the differential fuzzer exact. The tests that use
those instructions (`tests/mutos_as/kernel_opt/mch_insw_outsw.s`,
`tests/mutos_as/v30_speculative/`) get `-1`. **Implemented 2026-10-25**
(step 5): `tests/mutos_as/run_goldens.sh` passes `-1` for `mch_insw_outsw.s`
(76/76 byte for byte; without `-1` 75/76, like the original), and
`tests/mutos_as/check_switches.sh` (in `make test`) pins that the seven
`v30_speculative` sources give their recorded objects (`v30_with_1.md5`) with
`-1` and not without it. The `mutos_as` forms of `push` and `imul` with an
immediate and of the shifts by a count are refused without `-1`, as the
original refuses them; its 80186 words are the unknown words of AS-02.

**The compiler's switch is `-1` too** (confirmed by the owner 2026-11-07):
should 80186/V30 code generation in `c1`/`c2` come (decision 8), it is
behind `-1` as well - the reasons above hold for `cc`. It comes (decision
15, 2026-11-08): `cc -1` passes the switch to `c1`, `c2` and `as`, and every
assembly with `-1` reports the 80186/V30 instructions it produced (decision
16, section 7). `-mv30`, the
working name of the documents of Milestones 4 and 5 from before
2026-10-20, was replaced by `-1` in them on 2026-11-07; only the comment of
`tests/mutos_cc/01_expr/04_shift.c` keeps it, since that file is the
source of real-hardware goldens.

## 5. What the originals showed (2026-10-20)

Details and evidence: `docs/devlog/originals_and_ports.md`.

- **`cc`**: link step `/bin/ld -X /lib/crt0.o [-o out] <files> -lc`;
  `-p`, `-2`, `-20` and `-f` change the startup file and libraries as
  listed in decision 6; `-f` runs `c0f`, `c1f`, `asf`; `as` is called
  with `-gC`; a compile runs `cpp` without `-P`; `-P` stops after `cpp`,
  with or without `-S`; unknown options go to `ld`; `-o name.c` or `-o
  name.o` compiles or uses that file and writes `name` (no "Would
  overwrite").
- **`ld`**: `-l` searches `/lib`, then `/usr/lib`, never `./`; `-r` and
  `-d` refused. It appends **6 bytes** of `eb fe` (three `jmp $`) to the
  text, whatever its length - `mutos_ld` rounded the text up to a multiple
  of 8 instead, the one difference on fourteen compiled goldens linked
  both ways (found in step 0; the port takes the original's rule). An
  archive newer than its `__.SYMDEF` time draws `out of date (warning)`,
  as from `mutos_ld`. Read in full for its port (2026-10-22): v7's `ld`
  with local MUTOS deltas (`tests/realbin/ldmap.txt`) - a new `bytrel()`
  for the byte-shifted relocation words, symbol types compared as words,
  `-n` the same as `-i`, the output written under a temporary name in the
  current directory and linked to `a.out` -, and eight bugs
  (`docs/MUTOS_ORIGINAL_BUGS.md`, LD-01 to LD-08).
- **`cc`, traced** (step 0): `Can't find <path>` on stdout and exit
  status 1 for a pass that is not there (`-f`'s `/lib/c0f`); `x.c:`
  before each source's passes when there are several; the `.o` of a
  single source removed after the link. Read in full for its port
  (2026-10-24): v7's `cc` with local MUTOS deltas
  (`tests/realbin/ccmap.txt`) - `-a` switches on the "Executing ..."
  messages, `-K<n>` gives `c1` its option `s<n>`, `-f` swaps the paths of
  `c0`, `c1`, `as` and adds `-lf`, `-o`'s `.c`/`.o` name read again as an
  input, one `mktemp()` for the temporary files -, and six bugs
  (`docs/MUTOS_ORIGINAL_BUGS.md`, CC-01 to CC-06).
- **`as`**: options `-o`, `-e`, `-g`, `-C`, `-l`; the manual's `-L`,
  `-W`, `-D`, `-T` (`docs/MUTOS1700_Assembler_as.pdf`; the manual page
  `mutos/mutos_man/as.1.d` names `-L` and `-W`) unknown to the binary;
  the 8087 set in its table, no 80186 mnemonic; an unknown mnemonic
  assembles silently as a word with an undefined external.
- **`c2`**: gives `kernel_opt/`'s nine kernel sources from the
  `11_kernel` `.s` goldens byte for byte. Read in full for its port
  (2026-10-25): v7's `c2` (`tests/realbin/c2map.txt`) with `c21.c`'s
  machine-dependent half rewritten for the 8086 and the MUTOS operand order
  `op dst,src`, `setcc()` and `reducelit()` gone, and new passes - register
  renaming, `mov`/`push` and `push`/`pop` pairs, index modes, `mov r,*0.`
  and `cmp r,*0.` simplified, long branches made short -, and seven bugs
  (`docs/MUTOS_ORIGINAL_BUGS.md`, C2-01 to C2-07).
- **`cpp`**: writes `# N "file"` lines without `-P`; the real `c0`'s
  messages depend on them (`e.c:3:` where the chain with the
  re-implementation said `4:`). Read in full for its port (2026-10-22):
  v7's `cpp` with local MUTOS deltas (`tests/realbin/cppmap.txt`), and
  thirteen bugs (`docs/MUTOS_ORIGINAL_BUGS.md`, CPP-01 to CPP-13; CPP-14 was
  found on 2026-10-25).

## 6. Open questions

- ~~What `as`'s `-g`, `-C` and `-l` do~~: measured 2026-10-25 (step 5). `-g`
  no effect (on from the start - `-ng` turns it off, found 2026-12-06: AS-01); `-C` leaves the defined, non-global symbols starting with `L` out
  of the symbol table; `-l` writes a listing `x.L` beside the object; `-e`
  keeps only the external symbols (both in `mutos_as` since the port of
  `as`, step AS, 2026-12-02; not implemented in the re-implementation
  before it). (`cc`'s "Executing ..." messages: its option `-a`, read with
  step 3.)
- ~~Whether `cc -o name.o` writing `name` is meant~~ (listed as suspect
  in `docs/MUTOS_ORIGINAL_BUGS.md`): **decided 2026-12-13** - it is meant,
  Robotron's own code in place of v7's refusal; not a bug, documented in
  `mutos_cc(1)` with the case that surprises, `cc -c -o obj/x.o x.c`
  (section 9).
- ~~Whether `as`'s `bc` and `bnc` are meant~~ (found 2026-12-06: they reach
  their label when the carry is clear and set, the other way round from
  their names): **decided 2026-12-13** - AS-20, an error in the corrected
  mode; the original mode keeps the original's bytes (`docs/RULES.md`).
- ~~`c0f`, `c1f`, `asf` and `libf.a`~~: the compiler passes, the assembler
  and the library for 8087 (K 1810 WM 87) code, as `cc.1.d` and
  `as.1.d` in `mutos/mutos_man/` say (2026-10-25; until then only
  presumed). Not on hand - **closed 2026-12-13**: they will not come, the
  owner's A7100 has no arithmetic processor; `-f` keeps failing ("Can't
  find /lib/c0f"), and the cross toolchain makes no 8087 code (section 9).
- How `mutos_make` runs its recipes: the original hands each line to
  `/bin/sh -c`; on the host that can only be the host's shell, with
  `$MUTOS_ROOT/bin` first in `PATH` so that `cc`, `as`, `ld`, `ar` in a
  recipe are the MUTOS tools - **settled with step 7 (2026-11-02)**: so it
  is; `mk_setpath()` puts `$MUTOS_ROOT/bin` in front of the `PATH` of the
  commands. An absolute path in a recipe (`/lib/c0`) is the host's and cannot
  be redirected (decision 10).
- Where the new tools sit in the MUTOS file system (`/bin` or
  `/usr/bin`), and so in the root: to be read from the binaries that
  name them - settled for the editors with step 9: `bin/ed` and `bin/em`
  (the kernel's makefile calls them through the `PATH`; they name only
  `/bin/sh`, `/tmp/eXXXXX`, `/usr/lib/makekey`, `/lib/makekey` and em's
  `/usr/lib/emhelp/`). (`make` names `/bin/sh`, and libc's
  `execvp` in it the search path `:/bin:/usr/bin` for a `PATH` not set.)
  Settled for `ar` and `ranlib` with step 6: `bin/ar` and `bin/ranlib`, next
  to `as`, `ld` and `cc` - `ranlib` names only "ar" (`ar rlb %s %s %s`,
  `ar rl %s %s`, through `/bin/sh -c`, so the shell's search path finds it).
  Settled for `nm`, `size`, `strip`, `tsort` and `lorder` with step 8: `bin/`
  too - the originals are single files that name no other
  tool but `lorder`, which calls `nm`, `sed`, `sort` and `join` through the `PATH`.
- `lorder` is a shell script: its port is the script, run by the host's
  shell with the MUTOS `nm` - **settled with step 8 (2026-11-02)**: so it is;
  `src/mutos_lorder/mutos_lorder.in` is the original's text with `nm` named
  as `$MUTOS_ROOT/bin/nm`, and `sed`, `sort` and `join` the host's, in the C locale.
- ~~What `ed` and `em` need of the terminal (`sgtty`, `ioctl`) under the
  emulator~~ - **read with step 9 (2026-11-02)**: `ed` only for `-x`/`x`
  (`gtty()`, "?Input not tty" under the emulator); `em` asks `ioctl()` before
  every read of the input (128 bytes from a terminal, else one), for its
  log (only with a terminal), for the lines and columns of `"`, `&`, `%`
  (bytes 10 and 11 of MUTOS's `sgttyb`; 20 and 80 without a terminal) and for
  the screen mode, which the port refuses. The emulator's `ioctl()` is
  always "not a tty": the terminal's paths are checked by reading.
- ~~The names of the mode's switch and of its environment variable
  (decision 13)~~ - **confirmed by the project owner on 2026-11-08** (step
  F0): `-F` the corrected mode ("fixed"), `-H` the original's behaviour
  ("historic"), in `cc`, `as` and `ld`, the last one counting; the
  environment variable `MUTOS_MODE`, `corrected` or `original`. The
  letters are free in all three (`cc`'s options were S o O p a f E P c K 2
  D I U C t B, `ld`'s o u e v D l x X S r d s n i O t, `as`'s o g C v W 1);
  `c0` and `c1` take the mode from the environment, where `cc` puts it.
- Whether the kernel's `conf/arith.a` (from the owner's kernel tree; its
  long helpers are likely the code of `libc.a`'s) gets the corrections of
  decision 14 too: compare its members with `libc.a`'s after F3. Since F3
  (2026-11-09) `tests/libc_runtime/rtcheck.py --archive ~/sys/conf/arith.a
  long` measures them where the archive is (it was not in the tree then;
  the owner added it the same day, `tests/mutos1700_arith/`): the
  same report as `libc.a`'s means the same code - L-04 and L-08.
  **Settled 2026-11-09**: the owner's run gave `libc.a`'s report, and he
  decided that a corrected `arith.a` is made from the copy's sources
  (`src/libc_fixed/fix_archive.py`, for the kernel in the corrected mode;
  the old one stays for the original mode). His archive is in the tree
  since (`tests/mutos1700_arith/`): its six long helpers are `libc.a`'s
  byte for byte, and `make` builds the corrected copy
  `src/libc_fixed/arith.a` from it.

## 7. Corrections and 80186/V30 code (decided 2026-11-08)

With steps 0 to 9 done and the kernel built byte for byte (2026-11-07), the
project owner weighed two directions: correcting the known bugs of the
originals (`docs/MUTOS_ORIGINAL_BUGS.md`), and 80186/V30 code generation in
`c1`/`c2`. His first concern is code that is wrong, or existing code broken
little by little by special cases; the code base is to stay clean and
testable. Claude's analysis and recommendation of that day are the basis of
this section.

### 7.1 Decisions (2026-11-08)

13. **The bugs of the originals are corrected, in a corrected mode that
    becomes the default at the end.** While the corrections are made, the
    default stays the original's behaviour and a switch chooses the
    corrected mode. Once stage F is done (7.3), one change makes the
    corrected mode the default; the original's behaviour stays selectable.
    (Done: step F5, 2026-12-03.)
    Besides the switch, an environment variable chooses the mode, either way
    - for makefiles whose command lines cannot carry a switch: the corpus's
    `Makefile.mutos` files, and the kernel's makefile, whose `c.c`,
    `symtab.c` and `mch` rules do not use `$(CFLAGS)` and whose link runs
    `ld` itself. So the kernel can be built in the corrected mode before the
    change, and in the original mode after it. From the change on, the
    checks against the goldens and the emulated originals run in the
    original mode. The mode reaches `c0`, `c1`, `as` (its floating constants,
    decision 14) and `ld` (its own corrections, and which `libc.a` `-lc`
    means); `c2` has no correction planned and gets `-1` only. Names
    (confirmed 2026-11-08, section 6): `-F` and `-H`, `MUTOS_MODE`.
14. **The original `libc.a` stays; the corrected mode links a corrected
    copy** (decided 2026-11-08; the same day's first decision, `libc.a`
    unchanged, was revised after Claude's recommendation). The original
    archive stays untouched where it is (`tests/mutos1700_libc/`) and is
    the library of the original mode. The copy differs only in
    members whose routines are measured to compute wrongly in ordinary
    programs: the runtime that compiled code calls without the programmer
    naming it (step F3 lists its fourteen members) - L-04 (`aldiv`,
    `alrem`) and L-05 (`dmath.o`'s `dmul`) so far, and what F3 finds. No
    general revision of the library: its other members are not examined.
    Each corrected member keeps its interface exactly - its symbols, the
    private calling convention of `docs/MUTOS_C_ABI.md` (section 1.8 for the
    long helpers: `bx` saved as well, the result written through the
    pointer and left in DX:AX), the registers it preserves, no new external
    reference - so that the copy is an ordinary MUTOS archive for the
    original `cc` and `ld` on the hardware as well, and objects compiled by
    the original compiler link with it. It stays 8086 code (no `-1`): it
    must run on every A7100 and A7150. Where `c1` and `as` re-enact a
    routine of the library for a constant (`c1`'s `itod` and `aldiv`,
    `fltconst.c`'s `atof` with `dmul`, `ldexp`), the corrected mode re-enacts
    the corrected routine, checked against the corrected library under the
    emulator - so a program computes the same whether a constant is folded
    or computed at run time, in either mode. Limits: the original `c1` and
    `as` on the hardware carry their own copies of the old routines, so a
    program compiled there folds constants the old way; the kernel does
    not link `libc.a` but its own `conf/arith.a` (with `aldiv`, `alrem`,
    `ldiv` ...), which this decision does not touch.
15. **`c1` and `c2` generate 80186/V30 code behind `-1`** (replaces decision
    8). The target is the project owner's Robotron A7100, whose 8086 he has
    replaced by a NEC V30 (and to which he has added an IDE interface): the
    machine for the hardware checks of stage V. The goal is faster code. The
    rules are a closed list of three (7.4); nothing is added without a
    measured gain. The frame layout and the link compatibility with the
    original `libc.a` and `crt0.o` stay as `docs/devlog/m5_c2_v30.md` settled
    them.
16. **`-1` reports what it produced**: an assembly with `-1` prints one line
    to the standard error - how many 80186/V30 instructions the object holds,
    by kind (`push` of a constant, shift by a constant, `imul` by a
    constant, and any other form `-1` accepts). `mutos_as` counts them as it
    encodes them, so the count is the object's, whichever pass produced the
    instruction: `cc -1` prints a line for each source it assembles (after
    `cc`'s own `x.c:` line when there are several), hand-written assembler is
    counted too, and `cc -S -1`, which assembles nothing, prints none.

### 7.2 How the work is kept safe

- **The default stays the original until decision 13's change.** Every
  existing check - the goldens, the emulated originals, the fuzzers, the
  kernel built byte for byte - runs as it does today. That is what keeps
  the existing code from being damaged: a change that reaches the default
  fails them. (Since that change, step F5, every such check runs the tools
  in the original mode itself - `MUTOS_MODE=original` or `-H` -, so it
  still fails on a change that reaches the original mode.)
- **A closed list of rules.** Each correction (named by its bug, C1-03 ..)
  and each V30 rule (V30-PUSH, V30-SHIFT, V30-IMUL) is in a source file of
  its own, reached through a one-line hook in the ported code, guarded by
  its switch, and delivered as a patch of its own. A check in the style of
  `scripts/check_docs.py` compares the hooks with the list and the
  documents. Taking a rule out is deleting its file and its hook.
- **Every difference accounted for.** A developer option makes `c1`, `c2`,
  `as` and `ld` log each rule they apply (its name and the source line). A
  checker compiles the corpus, the kernel's sources and fuzz programs with
  and without the switch: every byte that differs must belong to a logged
  rule, or the check fails. A rule cannot have a side effect unnoticed. The
  same for the library: the corrected copy differs from the original archive
  only in the members replaced and in `__.SYMDEF`.
- **Semantics instead of bytes where no golden can exist.** For a
  correction, C's semantics on a 16-bit `int` is the reference:
  `tests/mutos_cc/fuzz/fuzz_c.py` computes it and `x86sim.py` executes the
  generated code, modelling the flags and stopping on a flag the 8086 leaves
  undefined. For `-1`, the same program compiled without `-1` is the
  reference: the V30 computes as the 8086 (shifts by `cl` not masked, a
  quotient of -32768 a divide error - `docs/devlog/m2_as.md`, "CPU
  reference"), so both must give the same values. `tests/realbin/mutosemu.py`
  runs whole programs with the original `libc.a` or its corrected copy (Unicorn emulates an 80386
  and masks shift counts; the V30 rules use counts 3 to 15 only, where that
  makes no difference). `x86sim.py` stands in for the runtime routines by
  C's semantics (its `aldiv` computes C's quotient): it checks the compiler,
  not the library. The library is checked by running its own code under
  `mutosemu.py` against Python's arithmetic.
- **The hardware for acceptance**, not for every change: probes of each
  80186/V30 form with edge values, a program per stage that prints its
  values (compared on the host, not by the compiler under test), and the
  kernel, built in the corrected mode and with `-1`, booted from a test
  disk. The owner's machine has a V30: it shows what the V30 does, not what
  an 8086 would. What keeps code built without `-1` 8086 code is `mutos_as`,
  which refuses the 80186 forms without `-1`, and `x86sim.py`, which stops on
  a flag the 8086 leaves undefined (the two processors may leave different
  values there). A check on an unmodified A7100 or A7150, should one be at
  hand, would add to it.

### 7.3 Stage F: the corrections

| Step | What |
|---|---|
| F0 | Infrastructure, shared with stage V: `cc` passes the mode to `c0`, `c1`, `as` and `ld` and `-1` to `c1`, `c2` and `as` (today an unknown option such as `-1` goes to `ld`), the environment variable read where the switch is (decision 13); the rule log and the accounting checker (7.2); `fuzz_c.py` generates longs; `x86sim.py` executes the three V30 forms (with the NEC manual's flag rules) and counts V30 clocks; `mutos_as`'s report (decision 16). Hooks at the known bug sites in `c1` and `ld` report, in a diagnostic mode, when the original's wrong path is taken - output unchanged -, run over the corpus and the kernel's sources: which bugs real code meets. Nothing the tools write changes. **Done 2026-11-08** (`STATUS.md`, "Step F0"; `docs/RULES.md`): `src/h/mutos_mode.h`; `cc` takes `-1`, `-F`, `-H` outside its image and passes the mode through the environment; the rules directories `c1rules/` and `ldrules/`, `scripts/check_rules.py`, the rule log with `out=` ranges, `tests/rules/check_accounting.py` (every output the same in all five configurations); hooks at C1-01, C1-02, C1-03, C1-06, LD-06 and LD-08 - the kernel's `amx.c` meets C1-03; `as: -1: ...`; `fuzz_c.py --longs` (two new bugs of `c1`: C1-12, C1-13); `x86sim.py`'s V30 forms (`v30=True`) and clocks. |
| F1 | The `c1` bugs that make wrong code silently: C1-03 (`x = l++` loses the carry), C1-06 (`l <<= i` on a local long, `i == 0`, jumps into an instruction), C1-02 (`e * 0`, `e & 0` lose `e`'s side effects), C1-01 (a branch on stale flags after `not` and `mov`; with C1-02 about 0.9% of `fuzz_c.py`'s programs) - the smallest change first. **C1-03 done 2026-11-08** (`STATUS.md`, "Step F1"): the increment of a long gets a copy of its name node; `tests/rules/check_corrected.py` (triggers under `x86sim.py` and `mutosemu.py`, `fuzz_c.py --mode corrected`). **C1-06 done 2026-11-08**: the rows skip the loop only, `jz .+8`. **C1-02 done 2026-11-08**: the operands with a side effect kept as a comma expression before the 0. **C1-01 done 2026-11-08**: `or r,r` after `~`, `!` and a shift by a variable count in `cctab`'s row 40c2 - **F1 done**. Found on the way: C1-14 and C1-15 (candidates for F4). |
| F2 | `ld`: LD-06 (a warning clears an earlier error: exit status 0 and an executable), LD-08 (a text of 65,530 bytes or more wraps). **LD-06 done 2026-11-09** (`STATUS.md`, "Step F2"): `errlev` raised, never lowered; `ld`'s triggers in `tests/rules/check_corrected.py` (the original's end without a switch, a right link's with `-F`), `tests/realbin/ldcmp.py cases` and `ldfuzz.py` with `--mode corrected` (against the emulated original, every difference an applied rule's). **LD-08 done 2026-11-09**: the six bytes added by `add()`, an overflow is `text overflow` - **F2 done**. Found on the way: LD-09 (`-i` and `-n` round a text of 65,468 bytes or more to 0), LD-10 (`-D` without `-i` pads the data short), LD-11 (an object cut where one of its parts begins) - **LD-09 corrected with F2 (2026-11-09)**, as LD-08 (the rounding's 077 added by `add()`); LD-10 and LD-11 for F4. |
| F3 | Measure the runtime compiled code calls: the routines `c1`'s code tables call (in the corpus's and the kernel's code: `fldd`, `fstdp`, `faddd`, `itof`, `ftoi`, `fmuld`, `fcmp`, `lmul`, `ldiv`, `lrem`, `aldiv` ...), fourteen members of `libc.a` - `aldiv.o`, `almul.o`, `alrem.o`, `ldiv.o`, `lmul.o`, `lrem.o`, `chkstk.o`, `convert.o` (`itof`, `ftoi`, `itod`, `dtoi`), `lconvert.o` (`ltof`, `ftol`), `dmath.o` (`dadd`, `dsub`, `dmul`, `ddiv`), `stacks.o`, `stkmath.o`, `singles.o`, `doubles.o` -, which in turn pull in `fperr.o` (`__ovfl`, `__div0`: the SIGFPE), `cret.o`, `atof.o` and `fltpr.o` (through `__fltu3`, `__fltu2`). Measured so far: `aldiv`/`alrem` (L-04), `dmul` (L-05) and, through `atof`, `ldexp` (L-06). Each entry point under `mutosemu.py` against Python's arithmetic (exact rationals for the floating ones), on edge values and many random ones, as `tests/mutos_as/float_coverage/libcatof.py` does for `atof`. Findings into `docs/MUTOS_ORIGINAL_BUGS.md`. **Done 2026-11-09** (`STATUS.md`, "Step F3"): `tests/libc_runtime/rtcheck.py` (`make check-runtime`, in `make check-realbin`) - 41 entry points, every difference a model of a known bug, four seeds of 20,000 cases per entry point and set without an unexplained one. Measured at run time: L-01 (`itof` is `itod`), L-02, L-03, L-04 (`ldiv`/`lrem` too: `99999L / 100000` is 2), L-05. New: L-08 (`alrem` leaves no result in DX:AX, which compiled code reads), L-09 (`fsubrs`, not called by compiled code), L-10 (`fcmp` by subtraction), L-11 (`ftol` overflows from 2\*\*30), L-12 (the floating-point stack's ends compared signed), L-13 (`chkstk` wraps), L-14 (`dadd`/`dsub` drop an operand 57 binary orders below). |
| F3b | The corrected copy of `libc.a` (decision 14), member by member, for the findings of F3 that compute wrongly in ordinary programs: first a source reconstructed from the original member that `mutos_as` assembles to that member byte for byte (as `tests/mutos_as/libc_recon/ldexp.s` is for `ldexp.o`) - the proof of the reconstruction -, then the correction as a small change of that source (L-05 is one displacement, `2[di]` for `4[di]`). The sources in a directory of their own; the archive built from the original by replacing those members in place (`mutos_ar`, `mutos_ranlib`), so that order and every other member stay. Checked: each entry point exhaustively at the edges and on many random values against Python; the interface by linking the corpus programs the original compiler made (the goldens) with the copy and running them under `mutosemu.py` - the same values but where a bug is corrected; the `c1`/`as` re-enactments against the copy; on the hardware, a program linked by hand with `ld` against the copy before it replaces anything. Which library `ld` takes for `-lc` in which mode, and where the copy lives in the root, is settled with this step. From F3 (2026-11-09): wrong in ordinary programs, so in the copy by decision 14: L-01 (`convert.o`), L-04 and L-08 (`aldiv.o`, `ldiv.o`, `alrem.o`, `lrem.o`), L-05 (`dmath.o`), L-11 (`lconvert.o`). The owner's to choose: the edge bugs - Claude's recommendation: L-12 (a correct program fails by its size; two jumps), L-10 (a valid comparison raises SIGFPE or is wrong), L-03 (one operand) and L-14 (one byte; whether the alignment then rounds a difference of 57 right is to be measured) too; L-13 (the program is out of stack either way), L-09 (not called) and L-02 (no value) not. The re-enactments to follow the copy in the corrected mode: `c1_itod()`, `c1_aldiv()`/`c1_alrem()`, `fltconst.c`'s product, `c1_ftol()`, `c1_dtoi()`. Checked with `rtcheck.py --archive` and `--fixed`. **Decided by the owner 2026-11-09**: L-12, L-10, L-03 and L-14 go into the copy too, L-13, L-09 and L-02 stay (documented); the copy is the root's `lib/fixed/libc.a`, and in the corrected mode `ld`'s `-lX` takes `/lib/fixed/libX.a` first; a corrected `arith.a` is made from the same sources (his `arith.a` measured the same day: its long helpers compute as `libc.a`'s). **Done 2026-11-11** (`STATUS.md`, "Step F3b"): `src/libc_fixed/` - the nine members reconstructed (`orig/`, `mutos_as -C` gives each byte for byte), `fix_archive.py` (the copy, and `arith.a`), `check_copy.py`, the register of the copy in `docs/RULES.md`; `ld`'s rule LIBC-F; the nine corrections, a patch each; the copy of the kernel's `arith.a` (`tests/mutos1700_arith/`, the owner's); checked by `rtcheck.py --copy` (four seeds of 20,000: every result right but L-02, L-09, L-13), `tests/libc_runtime/linkcheck.py` (the goldens linked with the copy run as with the original) and a trigger program per correction (the original's result with `cc`, C's with `cc -F`) - 2026-11-09. Then the re-enactments of `c1` and `as` following the copy in the corrected mode, as the owner chose on 2026-11-11 from Claude's proposal: a rule of the tool per corrected bug, named after it (`c1`: L-01, L-03, L-04, L-05, L-11; `as`: L-05), `applied` only where the copy's result differs; L-06, L-07 and the bytes of a zero stay (`docs/RULES.md`, "The tools follow the copy"); checked by `tests/libc_runtime/foldcheck.py` (what `c1` folds is what the program computes at run time, in both modes), `libcatof.py copy` (the copy's own `atof()`), `fltmodel.py check --copy` and a trigger each in `check_corrected.py`. The hardware check (a program linked with the copy by the original `ld`) - its kit since 2026-11-11, `tests/libc_runtime/hwkit.py` (the nine triggers, compiled by the hardware's `cc`, linked by its `ld` with `/lib/libc.a` and with the copy alone, every object and image and every exit status predicted by the emulated originals, the cross toolchain making the same) - **passed on the owner's A7100 (NEC V30) on 2026-11-14**: every status and each of the 27 files as predicted (`tests/libc_runtime/hwlog_2026-11-14.txt`). **F3b is closed.** |
| F4 | As the owner chooses: what the ports refuse or the original reports today - C1-07 first (a long constant shifted by a constant: common in real code), then C1-11, C1-09, C1-08, C1-04, C1-05, C1-10, and `c0`'s crashes; since F0 also C1-12 and C1-13 (relations of long constants, found by `fuzz_c.py --longs`); since F1 C1-14 (a relation compared with 0 by `<` or `>=` drops its side effects, as C1-02) and C1-15 (a signed comparison with 0 of a shift by more than 1 branches on the undefined overflow flag), found by `fuzz_c.py --scope --mode corrected`; since F2 LD-10 (`-D` without `-i`) and LD-11 (an object cut where one of its parts begins). **Chosen by the owner 2026-11-30** (`STATUS.md`, "Step F4"), after a measurement that real code - the C sources of `v7/` and the kernel's in the tree - meets none of them: group A, the bugs that make wrong code without a message, C1-14, C1-15, C1-05; then group B, valid C that `c1` refuses or rejects, C1-09, C1-07, C1-11, C1-12 with C1-13, C1-04, C1-08; each a rule and a patch of its own. Not chosen: LD-10, LD-11, C1-10, `c0`'s crashes. **C1-14 done 2026-11-30**: an inner relation with a side effect kept before the constant as a comma expression. Found with it: C1-16 (the folded 0 or 1 is `c1`'s one node of the constant, which later folds write into) - **done 2026-11-30**: a node of its own. **C1-15 done 2026-11-30**: a signed relation of a shift by a constant with 0 tests the shift's value (`or r,r`) before the branch. **C1-05 done 2026-11-30**: a floating `+=`/`-=` hoisted out of a relation whose value is taken is compiled as a statement (its store pops). Group A done; group B next. **C1-09, its documented form, done 2026-11-30**: an unsigned converted to a long with R being AX takes DX:AX. **C1-07 done 2026-11-30**: a long constant shifted by a constant is folded by the count's low word, 0 included. **C1-09, every form, done 2026-12-01**: a tree compiled under an attempt, and where the original would print a register outside `regname[]`, compiled again with a higher register, the registers between saved (`docs/RULES.md`, "Attempts"); none of 6,000 `c1fuzz.py` programs refused there, `fuzz_c.py --regs` (new) computes C's values. Found with it and corrected (group A's kind, a patch each): C1-17 (shift assignments through a pointer read a register they never set), C1-19 (a pushed floating call value's register is its arguments' byte count: `?:` overwrites SI), C1-20 (`0 <= (a > b)` folded by the operator before the swap); found and listed, not chosen: C1-18 (`a[i] *= x` of a long array: "No code table for op: &"). **C1-11 done 2026-12-01**: a field's `*=` .. `>>=` as `s.f = s.f op x`, a side effect in the word's address kept in SI or DI (a pin, `docs/RULES.md`, "Pins"). Found with it and corrected (group A's kind, a patch each): C1-21 (a field's `+=`, `-=`, `++`, `--` carry into the bits above it), C1-22 (a field assignment's value popped into the address's register), C1-23 (a field's `&=` clears the word's other fields), C1-24 (`y = (*p += 1)`: six `regtab` rows never compute the address). **C1-12 and C1-13 done 2026-12-02**: a relation of two int constants, and of a long constant with an int one, folded in `optim()` to a node of its own (the accounting learned `labels=1`: the long comparison's labels no longer made). **C1-04 done 2026-12-02**: `rcexpr()`'s second try of a floating assignment pushed as an argument with `fpkeep` raised - the store keeps the value for the push. **C1-08 done 2026-12-02**: `xzero` restored after `longrel()` (measured: the label is read by the enclosing long comparison in the same statement). Group B done - **F4 done**. |
| AS | (Decided 2026-12-01, decision 9; between F4 and F5.) The port of `as`: from the binary (text 26,944 bytes, data 27,564), the original the specification and oracle as for `c0`, `c1`, `c2` and `ld`; `mutos_as`'s extensions carried over - `-1` with the 17 words the original lacks and its refusals, the report of `-1`, `-F`/`-H`/`MUTOS_MODE`, L-05; the original's bugs (AS-04 to AS-14) reproduced in the original mode, corrections of them the owner's choice as in F4. Checked with `ascmp.py` (goldens, cases - their pins become `same`), `asfuzz.py`, the 76 golden objects, the kernel with `-1` byte for byte, `check_v30.py`, the accounting. **Done 2026-12-02** (`STATUS.md`, "Step AS"; `src/mutos_as/README.md`): the original's functions in `as1.c`, `as2.c`, `as3.c`, its old `libc.a` in `aslib.c`, on an image of its 64K data segment; the parser's tables the binary's (`astables.py --check-c`), those of `-1`'s grammar generated by an LALR(1) generator proved to give the binary's for the original grammar (`asgram.py`, `astables.py --v30`). Goldens 432/432 and 198 of 202 cases `same`, the rest pinned (refusals and `-1`'s report); the fuzzers find no difference where the original finishes; three bugs found (AS-15 to AS-17), AS-03 and AS-06 explained. Which of AS-01 to AS-17 the corrected mode corrects: open, the owner's choice. |
| F4b | (Decided 2026-12-02, decision 9; after AS, before F5.) What the port of `as` left to the owner, chosen from Claude's recommendations (`STATUS.md`, "Step AS"). **Done 2026-12-03** (`STATUS.md`, "Step F4b"; the details after the plan below). Two parts, each correction a patch of its own as in F4. **1. `-1` in both modes** (an extension, not a rule): the eight spellings `inb`, `outb`, `movsw`, `scas`, `scasb`, `repe`, `repne`, `bloss` taken out of `src/mutos_as/v30/v30.c` - `-1` is then the nine 80186/V30 words and the forms; a shift or rotate by a constant with `-1` takes a count of 0 to 31 (the range in which the 80186, which masks the count to five bits, and the V30, which does not, give the same result; `c1` writes 3 to 15), any other an error "Value out of range for a shift count (0 to 31)"; a count from a symbol not defined before is "Value error" with `-1` too, as without it - the length of the instruction is decided in pass 1. **2. The corrections of the corrected mode**, each a rule in `src/mutos_as/asrules/` with its row in `docs/RULES.md`, triggers in `tests/rules/check_corrected.py` and its entry in `docs/MUTOS_ORIGINAL_BUGS.md` - in this order: (a) wrong output without a message: AS-04 (`aam` as `D4 0A`), AS-07 (the data segment and its relocation table padded whatever segment came last), AS-08 (`name = sym` evaluated in pass 2 like any expression), AS-10 with AS-06 (an operand `(bp)` without a displacement gets a value of its own, not the last one made - which also ends AS-06's crash), AS-11 (a conditional branch to an indirect address with `FF /4`), AS-13 (a line longer than 127 characters an error, not two lines), AS-15 (the hash an unsigned sum), AS-18 (a byte constant checked against its form's range: -128 to 127 sign-extended into a word, -128 to 255 for a byte operand, 0 to 255 for `int`; the error of `-1`'s `push` and `imul`); (b) a crash or garbage instead of a message: AS-03 (the overflow message alone), AS-09 ("division by zero" an error of `as`), AS-14 (a byte of 0200 or more in code an error), AS-16 (an empty character constant an error), AS-17 (no object left after an error, so that nothing - `make` - takes it for current; the stale type then reaches no file); (c) worked around by Robotron in the kernel's `mch.s`: AS-05 (`hlt` found - `mch.s` writes `.byte /f4`), AS-12 (`jmpi` and `calli` of a plain expression an error; `mch.s` writes its far jump as five `.byte`s - a syntax for a segment would be an extension, not wanted). Not corrected: AS-01 (the manual's options; the manual pages describe the binary's) and AS-02 (a name alone is a statement of the language: `c1` writes `_esc30` and `L10004` alone as data words, so an unknown word cannot be an error). Checked as every step: nothing the compiler writes and no source of the tree meets any of them (`ascmp.py`, `asfuzz.py` in the original mode unchanged), the accounting, a fresh clone. **Done 2026-12-03**, sixteen patches: `-1` as planned; AS-03, AS-04, AS-05, AS-07, AS-08, AS-09, AS-10 (with AS-06), AS-11, AS-12, AS-13, AS-14, AS-15, AS-16, AS-17, AS-18 each a rule of `src/mutos_as/asrules/` with its triggers in `check_corrected.py` (new there: the triggers of `as` - the original's object and messages and the corrected ones, with `--realbin` the emulated original -, and every assembler source of the tree with `-H` and `-F`). Measured on the way, decided within the plan and confirmed by the owner on 2026-12-03: AS-13's limit is the buffer's, 126 characters and the linefeed - a statement of 127 is already a syntax error after which the original drops the rest of the file, a comment of 127 counts as two lines -, so a line of more than 126 characters is the error; AS-18 checks the byte constant `*n` alone - `#n` in a byte form is C's conversion to a char in the compiler's output (`orb *23.(bx),#16384.` in the kernel's `amx.c`, `andb *7.(bx),#-129.` in `dlock.c` and `slp.c`), which an error would refuse; AS-12 needs no syntax for a segment, the original has it - rule 58, `jmpi off,#seg`, five bytes, `jmpi /20,#/fffb` being `mch.s`'s five `.byte`s. Every source of the tree assembles with `-F` as without (but L-05's constants, the probe `fltsig.s` of AS-03, and no object after an error). |
| F5 | The change of default (decision 13), in one change: the corrected mode, with the corrected `libc.a`, is what `cc` and `ld` do without a switch; the checks against the originals run in the original mode; the kernel built in the corrected mode, its differences from the original accounted for, booted on the hardware from a test disk. **Done 2026-12-03** (`STATUS.md`, "Step F5"), **the corrected kernel booted on the A7100 on 2026-12-05**: first the checks - every check against the goldens or the emulated originals runs the tools in the original mode itself (`MUTOS_MODE=original` in their environment, or `-H`), whatever the default; found by building the tools with a default that logs every run without a switch or `MUTOS_MODE` and running `make all`, `make test` and the parts of `make check-realbin` that run a ported tool with them - 33 scripts of the tests and of `src/libc_fixed/` (whose `fix_archive.py` assembles the reconstructed sources as the original `as` does), and two checks broken since the port of `as` repaired (`rtcheck.py`'s `hlt`, `v30time.py`'s `aam`: AS-05 and AS-04 of the original mode); the checks of the modes run each mode by name and compare a run with neither with the default's (`tests/rules/modes.py`). Then the change, one line of `src/h/mutos_mode.h` (`MUTOS_MODE_DEFAULT`) and one of `tests/rules/modes.py`: `cc`, `as` and `ld` - `c0`, `c1` through `cc` - are in the corrected mode without a switch, and `-lc` links the corrected `libc.a`; every check passes as before, `check_v30.py` runs in the corrected mode too (with `-1` the default now builds corrected code). Then the kernel: `tests/rules/check_kernel_mode.py` (five kernel sources and `mch` through the kernel's makefile in each mode) and `scripts/kcmp.py -t -l`, which accounts for every object that differs by the rule log and for the kernel by them and the corrected `arith.a`; from the repository's sources the corrected kernel differs from the original by `arith.a` alone (`amx.o`, C1-03, is compiled but not linked in the 7100 configuration). The guide for the owner's tree and the boot: `docs/KERNEL_BUILD_CORRECTED.md`; the original kernel is built with `MUTOS_MODE=original` since (`docs/KERNEL_BUILD.md`, step 5). **The boot, 2026-12-05**: on the owner's tree the corrected kernel is the original's but for `arith.a` (text 50,560 bytes; `amx.o` differs by C1-03 and is not linked), every difference accounted for (`kcmp.py -t -l`, exit status 0); it boots and works on the A7100 (`dmesg`, `ls -l /`, the machine's `cc`, the kit of V4 with every value as expected, the file system clean). The same with `-1` (the guide's step 9): text 49,216 bytes, accounted for the same way, reported booting. On the way `kcmp.py -l` stopped counting the V30 rules' entries, which both builds of step 9 have. **Done.** |

Not planned: the bugs of `cpp` and `c2` that need exotic input (CPP-12,
CPP-13, C2-04, ...); those of `ar`, `ranlib`, `make`, `nm`, `size`,
`strip`, `tsort`, `lorder`, `ed` and `em` (refused or harmless - and a
correction to `ed` or `em` would change what the kernel makefile's scripts
do); AS-01 and AS-02 (step F4b); the members of `libc.a` outside the
runtime of F3, and the kernel's `arith.a` (decision 14). Since 2026-12-13
step F6 takes some of what was left (section 9, decision 19).

Each correction changes its entry in `docs/MUTOS_ORIGINAL_BUGS.md` ("This
project": corrected in the corrected mode) in the same change.

### 7.4 Stage V: 80186/V30 code

| Step | Rule | What |
|---|---|---|
| V0 | - | Part of F0. With `-1` passed through and no rule yet, `c1`'s and `c2`'s output with and without `-1` is the same. **Done 2026-11-08** with F0 (`tests/rules/check_accounting.py`). |
| V1 | V30-PUSH | In `c2`: `pushopt()` makes `mov r,x` / `push r` into `push x` already, but not for a constant `x` (one condition, `src/mutos_cc/c2port/c21.c`), since the 8086 cannot push one. Under `-1` the condition goes. The test that `r` is not read again is the original's: `regmask()` follows the branches and takes an op it does not know as reading and writing every register. `c2` counts `push *n.` as 4 bytes (it is 2 or 3): branch lengths stay safe. **Done 2026-11-14** (`STATUS.md`, "Step V1"; `docs/RULES.md`, "The V30 rules"): `src/mutos_cc/c2rules/` - `v30_push.c` and `c2`'s rule log, which accounts by function, since `c2`'s passes run again after the rule (a branch made short, a block moved); `*n.` pushed only from -128 to 127; `x86sim.py` runs `c2`'s output; `tests/rules/check_v30.py` - triggers and generated programs of calls, the same values with `-1` as without. |
| V2 | V30-SHIFT | In `c1`: a shift by a constant count of 3 to 15 as `sal r,*n.` (and `sar`, `shr`), not `mov cx,*n.` / `sal r,cl` - the same result and the same flags, CX not loaded. A row of `c1`'s code tables, used only under `-1`. `c2` counts the form as 4 bytes (it is 3). **Done 2026-11-14** (`STATUS.md`, "Step V2"; `docs/RULES.md`, "The V30 rules"): `src/mutos_cc/c1rules/v30_shift.c`, hooked in `cexpr()` - the row rewritten when matched (the tables are generated); a shift of a register only: with a word of address the form is 5 bytes, one more than `c2` counts, so a shift in memory stays (the kernel's code has none by a constant from 3 on). Found on the way: `mutos_as` took the length of the form in pass 1 for that of a shift by 1, so every label after one was a byte low - corrected. `check_v30.py`: six triggers, programs of shifts, `c1`'s code and `c2`'s. |
| V3 | V30-IMUL | In `c1`, last: `imul ax,*n.` (or the form with a memory operand) for `mov cx,*n.` / `imul cx`. First `c2` must learn the form's length: `isreg()` reads only an operand's first two characters, so `c2` takes `imul ax,*30.` for a 2-byte instruction (it is 3 or 4) and could make a branch too short to reach. **Done 2026-11-15** (`STATUS.md`, "Step V3"; `docs/RULES.md`, "The V30 rules"): `src/mutos_cc/c1rules/v30_imul.c`, hooked in `cexpr()` - the rows of `*` and `=*` with a constant used without the load of CX, `imul ax,*n.` from -128 to 127 and `imul ax,#n` otherwise (the form with a memory operand is not written: the row's `mov ax,`left stays); `src/mutos_cc/c2rules/v30_imul.c`, hooked in `toofar()` - the constant's bytes counted under `-1`. Before it `mutos_as` was made to refuse a short jump that does not reach, as the original does (the owner's decision of 2026-11-15). `check_v30.py`: six triggers, programs of products, and the lengths `c2` counts. |
| V4 | - | On the V30: probes of each form with edge values, a program per rule that prints its values, the kernel built with `make CFLAGS="-c -O -K1024 -1"` and booted from a test disk; the gain measured (V30 clocks in `x86sim.py`, run times on the hardware). **The kit, 2026-11-15** (`STATUS.md`, "Step V4"): `tests/rules/v30kit.py` - `probe.v` (287 routines: every form the rules write, edge values, the flags set and clear, each beside its 8086 twin), a program per rule as 8086 code and as V30 code, a timing program per rule, `v30check.sh`, every line predicted in Python and printed so under the emulator; the kernel's build with `-1` is `docs/KERNEL_BUILD.md`, step 8 (`scripts/v30report.py`). **The run on the A7100 (V30 at 15 MHz), 2026-11-21**: every value as predicted; gains by user time push 2.6%, shift 14.7%, imul 12.8% - the bus's wait states explain them, but `imul r,r,imm` is slower than the NEC manual says (`tests/rules/v30bus.py`). **2026-11-28**: the kit's timing programs set for the V30's 15 MHz, not the 4.9152 MHz of the A7100's 8086 (3.05 times the turns). **V4b, 2026-11-21**: each form timed alone, to see where `imul` loses (`tests/rules/v30time.py`), run on the A7100 the same day: every value as predicted; `imul r,r,imm` takes 40 clocks (44 with a negative product) with a byte as with a word, not the manual's 28-34 for a byte, and a shift of a register by n 10 + n, not 7 + n - with these clocks the bus model gives V4's six times as measured; V30-IMUL gains 8 clocks a product by a byte, 3.7 by a word (`STATUS.md`, "Step V4b"; `docs/CPU_REFERENCE.md`). **The kernel, 2026-11-28**: built on the owner's tree by its guide (`docs/KERNEL_BUILD_V30.md`, since 2026-11-21) - `scripts/v30report.py --forms`: 1,310 80186/V30 instructions in 58 sources (push 856, shift 208, imul 246), each a form the kit ran on the V30; the text 50,496 to 49,152 bytes (2.7%) -, booted on the A7100 and working (the CF card's `v30ide`, the console, the V24 line, the machine's `cc`, `fsck` clean afterwards); the kit of 2026-11-28 ran under it, every value as predicted, the times those of 2026-11-21 scaled by the turns. The second boot with the corrected `arith.a` not run (the owner's decision). **Done.** |

Then the list is closed. Left out, with the reasons:

- `enter`/`leave`: with the fixed frame layout no faster than the
  instructions they replace, and longer (`docs/devlog/m5_c2_v30.md`).
- `pusha`/`popa`: they save eight registers in their own order; a compiled
  function saves `bp`, `di` and `si` at fixed places. For hand-written
  assembler only.
- Two `sar r,*1` made into `sar r,*2`: slower on the V30 (2 clocks each
  against 7 + n) and the overflow flag undefined instead of 0 - `c1`
  branches on the flags of a shift's result.
- A pass after `c2`: `c2` keeps constants in registers. In the kernel's
  `amx.s`, after `mov cx,*30.` / `imul cx` it uses `cx` for 30 in two more
  `imul cx` and in an `add ax,cx` that `c1` wrote as `add ax,*30.`; rewriting
  the first pair afterwards would leave `cx` undefined there. 32 `imul cx` of
  the kernel's `c2` output have no `mov cx` right before them.
- NEC-only instructions: `-1` is the set the 80186 and the V30 share
  (section 4).

The gain, counted in the `c2` output of the kernel's 62 sources
(`tests/mutos_as/kernel_opt/`) - upper bounds, since whether the register
is used again was not checked; clocks from the NEC manual, V30, even
addresses:

| Today | With `-1` | Places | Gain each |
|---|---|---|---|
| `mov r,` constant / `push r` | `push` constant | 478 (389 of them 8-bit) | 1 or 2 bytes; `push imm8` 7 clocks for the `mov` and a `push` of 8 |
| `mov cx,*n.` / `sal r,cl` | `sal r,*n.` | 210 | 2 bytes and the `mov`; CX stays free |
| `mov cx,` constant / `imul cx` | `imul ax,` constant | 215 (203 of them 8-bit) | 1 or 2 bytes; 28-34 (8-bit) or 36-42 clocks for the `mov` and 41-47 |

Together at most 1,705 of the kernel's 50,496 bytes of text (3.4%).

The clocks are the manual's, as estimated on 2026-11-08. Measured on the
owner's V30 (step V4b, 2026-11-21): `imul` with an immediate takes 40 clocks
(44 with a negative product) with a byte as with a word, so a product by a
byte constant gains about 8 clocks and one by a word about 4 (`STATUS.md`,
"Step V4b"); a shift of a register by n takes 10 + n clocks, by CL as by an
immediate, so V30-SHIFT saves the `mov cx,*n.` and its bytes.
The 13 kernel sources of the tree came out 3.7% smaller with `-1` (step V3).
The whole kernel built with `-1` (2026-11-28, `STATUS.md`, "The kernel with
`-1`"): push 856, shift 208, imul 246 in its 58 sources; its text 1,344 bytes
(2.7%) smaller. The 478 above count the numbers alone: `mov r,` an address
(`#L12`, `#156.+_u`) / `push r` is 303 places more, and `c2`'s `sub r,r` /
`push r` 91 (under `-1` the zero is pushed before `simplify()` makes the `sub`);
the 215 products only those with the `mov cx` right before them, of 247
`imul cx`. Fewer bytes than the 1,705 all the same: a `push #...` saves one
byte, and nine of the objects are not linked in the owner's configuration.

A program compiled with `-1` must not run on an 8086: there 0x60-0x6F are
conditional jumps and 0xC0/0xC1 are `ret`, so it goes wrong without a
message. The manual pages will say so.

### 7.5 Order

F0 (with V0), F1, F2, F3, F3b, then V1 to V4, then F4 as the owner chooses,
then AS (the port of `as`, decided 2026-12-01), then F4b (the corrections of `as` the owner chose on 2026-12-02), then F5, and - decided 2026-12-13 - F6 (section 9). Each step is a patch of its own (F5 a series), checked as every step before it
(`make test`, `make check-realbin`, `make check-docs`, a fresh clone).

Where it stands (2026-12-05): F0 to F3b and V1 to V4 done (V4b with them;
the kernel built with `-1` booted on the A7100 on 2026-11-28); F4 done (the owner's choice of 2026-11-30; group A - C1-14, C1-16, C1-15, C1-05 - on 2026-11-30, with C1-09's documented form and C1-07 of group B; 2026-12-01 C1-09 whole, and C1-17, C1-19, C1-20 found with it; C1-11, and C1-21 to C1-24 found with it; 2026-12-02 C1-12 with C1-13, C1-04, C1-08); AS done 2026-12-02 (the port of `as`); F4b chosen the same day and done 2026-12-03 (`-1`'s tidying, AS-03 to AS-18 corrected); F5 done 2026-12-03 (the corrected mode the default), its kernel booted on the A7100 on 2026-12-05 (`docs/KERNEL_BUILD_CORRECTED.md`) - stages F and V are done. Then `make install` (done 2026-12-05, section 8) and the manual pages.

## 8. Installing, and the manual pages (decided 2026-12-05)

### 8.1 Decision 17: `make install`

17. **`make install` puts the toolchain where it stays when the build tree
    is gone** (`scripts/install.sh`; the project owner's choices of
    2026-12-05, Claude's recommendations, in brackets the alternative not
    taken):
    - **The places**: `PREFIX`, by default `/usr/local`; the commands in
      `BINDIR` (`$(PREFIX)/bin`), the installed MUTOS root in `ROOTDIR`
      (`$(PREFIX)/lib/mutos_root`, the name of decision 3), the manual
      pages in `MANDIR/manN/` (`$(PREFIX)/share/man`); `DESTDIR` stages
      the files for a package, the tools still looking for `ROOTDIR`.
      `make uninstall` with the same variables removes the same files, and
      the root's directories that are then empty - a library someone put
      into its `usr/lib/` stays.
    - **The commands**: the thirteen `mutos_cc`, `mutos_as`, `mutos_ld`,
      `mutos_ar`, `mutos_ranlib`, `mutos_make`, `mutos_nm`, `mutos_size`,
      `mutos_strip`, `mutos_tsort`, `mutos_lorder`, `mutos_ed`, `mutos_em`.
      The passes `cpp`, `c0`, `c1`, `c2` are not among them: they are
      programs in the installed root's `lib/`, under the names MUTOS gives
      them (`/lib/c0`), and `cc` runs them from there. (Not taken: the
      passes in `BINDIR` too, as `mutos_cpp` .. `mutos_c2`, with pages of
      their own.)
    - **The root compiled in**: decision 2 extended - the installed tools
      have the installed root compiled in, as the build tree's have the
      tree's `mutos_root/`. So `make install` builds the commands and
      passes again, in a temporary copy of `src/`, with `ROOTDIR` as
      `MUTOS_ROOT_DEFAULT`; the build tree's own tools and `mutos_root/`
      stay as they are, and `make test` keeps testing them. `MUTOS_ROOT`
      still overrides the default. The places are refused unless they are
      absolute paths of the characters `A-Z a-z 0-9 _ . / + -` (they go
      into C strings and `sed` expressions), and `ROOTDIR` may not be the
      tree's own root.
    - **The installed root** is the build tree's root (decision 3) with
      three differences: the passes are programs, not links; its `bin/`
      links to the commands in `BINDIR` (relative,
      `../../../bin/mutos_cc`, in the default layout); and its `tmp` is a
      symbolic link to the host's `/tmp`, so that the root stays read-only
      for its users (FHS: `/usr` may be mounted read-only), the host
      cleaning up after the tools as it does after its own. (Not taken: a
      directory of its own with mode 1777.)
    - **The manual pages**: every file of `man/` whose name ends in `.N`
      (N 1 to 9) goes to `MANDIR/manN/` - so the pages of section 8.3
      decide which are installed. A page that defines the string `Mr`
      (a line `.ds Mr <path>`, shown in its text as `\*(Mr`) gets the
      installed root as its value; every other line is copied as it is.
      The original German pages of `mutos/mutos_man/` are not installed:
      they stay archive material in the repository. (Not taken: them in
      the installed root's `usr/man/`.)

    **Done 2026-12-05**: `scripts/install.sh`, `make install`, `make
    uninstall`; checked by `tests/install/check_install.py` (in `make
    test`): an installation staged with `DESTDIR` and moved into place,
    its files, the root compiled in, the installed tools - with
    `MUTOS_ROOT` unset - giving the build tree's bytes, and the uninstall
    (`STATUS.md`, "make install").

### 8.2 What the manual pages bring to it

What `make install` expects of the pages to come (section 8.3), so that
they install without a change to it:

- **Names**: a page per installed command, named as the command and in
  section 1 - `man/mutos_cc.1` .. `man/mutos_em.1`, installed as
  `MANDIR/man1/mutos_cc.1`, so that `man mutos_cc` finds it. The passes
  are described in `mutos_cc(1)` (decision 17), not in pages of their own.
  Other sections by their number (a file format `.5`, an overview `.7`).
- **The installed root** (the default of `MUTOS_ROOT`) in a page's text
  through the string `Mr`: the page defines it near its top with the
  default, `.ds Mr /usr/local/lib/mutos_root`, and writes `\*(Mr/lib/c0`;
  `make install` sets the installed root.
- **Pages dropped or renamed**: a page an earlier tree installed and this
  one has not goes into `RETIRED_MAN` in `scripts/install.sh`
  (`man1/mutos_c0.1`), which `install` and `uninstall` remove - the pages
  of today's `man/` that section 8.3 drops (`mutos_c0.1`, `mutos_c1.1`,
  `mutos_cpp.1`, and mutos_aout.h.5 if it is renamed) among them, since
  an installation made before then has them.
- **The check**: with the pages, `tests/install/check_install.py` gets
  the check that every installed command has its page in section 1.

### 8.3 Order

`make install` (done 2026-12-05), then the manual pages (done 2026-12-06,
section 8.4): written as
decision 12 says (English, no development details, references to the other
tools, one wording and structure), with what section 8.2 asks for, and
with what the work before them left for them - among it `-1`'s warning
that its code must not run on an 8086 (section 7.4), the options of `as`
as the binary takes them (AS-01, `docs/MUTOS_ORIGINAL_BUGS.md`), the
corrected mode and the original's behaviour (`-F`, `-H`, `MUTOS_MODE`),
`MUTOS_ROOT`, and `ld`'s extension `-r`/`-d`.

### 8.4 Decision 18: the manual pages (2026-12-06)

18. **The manual pages**, chosen by the project owner on 2026-12-06 from
    Claude's questions (in brackets the alternatives not taken), with the
    requirements of decision 12 - English, references to the other tools,
    one wording and structure - and his: in the manner of the MUTOS 1700
    pages, every switch described in detail, the original mode, the
    80186/V30 code and the corrected mode clearly apart:
    - **The pages**: one per command in section 1 (`man/mutos_cc.1` ..
      `man/mutos_em.1`), and `mutos_intro(7)` - the MUTOS root,
      `MUTOS_ROOT`, the modes, `MUTOS_MODE`, the rule log, the C library and
      its corrected copy, the refusals -, the file formats `mutos_a.out(5)`
      (in place of mutos_aout.h.5) and `mutos_ar(5)`, and the assembly
      language in a page of its own, `mutos_as(7)` (the original pointed to
      a separate manual). The passes `cpp`, `c0`, `c1`, `c2` with every
      option of their command lines in `mutos_cc(1)` (decision 17). (Not
      taken: section 1 alone.)
    - **The modes**: in `mutos_cc(1)`, `mutos_as(1)` and `mutos_ld(1)` the
      common behaviour under DESCRIPTION, then a section each, `ORIGINAL
      MODE`, `CORRECTED MODE` and `80186/V30 CODE`, with exactly what
      differs; the other commands, which have the original mode only, a
      section `MODES` saying so. (Not taken: the modes at each option; the
      modes only in `mutos_intro(7)`.)
    - **The bugs of the originals**: each one by itself, its effect as a
      user meets it and its identifier (`AS-04`, `C1-03`, ...), the
      corrected ones under `CORRECTED MODE`, the others under `BUGS`;
      `mutos_intro(7)` names `docs/MUTOS_ORIGINAL_BUGS.md` of the source
      distribution as the place of the details - the one reference to a
      development document, which decision 12 otherwise excludes. (Not
      taken: without identifiers; a summary per tool.)
    - **The form**: the sections of the original pages - NAME, SYNOPSIS,
      DESCRIPTION with the options in it, FILES, SEE ALSO, DIAGNOSTICS, BUGS
      - with ENVIRONMENT and the sections of the modes added; the header
      "MUTOS 1700". The content follows the original pages where they still
      describe the programs, in English words of the project's own (the
      original pages are Robotron's, not licensed by the project); where
      the binary and its manual differ, the pages describe the binary
      (AS-01). (Not taken: the structure alone; a modern structure with
      OPTIONS, EXIT STATUS, EXAMPLES.)

    **Done 2026-12-06**: the seventeen pages; `mutos_c0.1`, `mutos_c1.1`,
    `mutos_cpp.1` and mutos_aout.h.5 removed and named in `RETIRED_MAN` of
    `scripts/install.sh`; `tests/install/check_install.py` checks that every
    command has its page in section 1 and that every page another page
    refers to is there (`STATUS.md`, "The manual pages").

## 9. The last open points, settled (2026-12-13)

On 2026-12-13 the owner asked Claude to bring the documents up to date, to
help him decide the one open question, to look at the bugs of the
originals that remain and recommend, and to recommend on `atof.o` and
`ecvt.o`; with that he closed four points himself. He chose Claude's
recommendations throughout (`STATUS.md`, "The decisions of 2026-12-13").

### 9.1 Decision 19: step F6

19. **A last step of stage F, F6**: what still goes wrong without a
    message, or refuses valid input, where a user of the cross toolchain
    can meet it, each a correction of its own as in F4 (a rule with its
    triggers, its row in `docs/RULES.md`, its entry in
    `docs/MUTOS_ORIGINAL_BUGS.md`, the pages):
    - **in the corrected mode**: C1-18 (`a[i] *= x` on an external long
      array: "No code table" - valid C refused, F4's group B, found after
      the owner's choice of 2026-11-30); LD-10 (`ld -D` without `-i` pads
      the data short) and LD-11 (an object that ends where one of its parts
      begins is read as empty) - a link that ends wrongly without a
      message, F2's kind, left out of F4 on 2026-11-30; C1-10 (a second
      floating overflow kills `c1` without a message); AS-19 (`as` leaves
      its temporary file after "cannot open output file"); CC-01 (a
      source's name runs past `ts[]` - long paths are common on a host);
      C0-09 (a line mark's file name of more than 63 characters runs over
      `c0`'s `filename[64]`: a valid source given by a path that long fails
      with "Symbol table overflow" - found the same day as a failure of
      `make test`, added by the owner then; the first rule of `c0`, which
      gets a rules directory as `c1` has);
    - **in both modes, refused as `make` refuses a path component of
      more than 14 characters (MK-12)**: names longer than MUTOS's
      `DIRSIZ`, which the MUTOS kernel cuts and the host does not - in `cc`
      a source's name whose last component has more than 14 characters
      (CC-07: not taken for a source, with `-c` nothing done, exit status
      0), in `ar` a name of more than 14 characters (AR-01: never matches a
      member, so `ar r` adds the file again each time).

    Not chosen: CPP-01 and CPP-13 (wrong preprocessing without a message,
    for spellings seldom written - they would need a mode in `cpp` first);
    nothing else. What stays, and why: the bugs of `c0` need invalid
    input, and the port refuses where the original crashes; those of `cpp`
    and `cc` but CC-01 need limits or absurd options; those of `c2` input
    that `c1` never writes, or a statistic; L-02, L-06, L-07, L-09 and L-13
    were decided on 2026-11-09; the tools with the original mode only
    (`ar`, `ranlib`, `make`, `nm`, `size`, `strip`, `tsort`, `lorder`,
    `ed`, `em`) keep it - a corrected mode for them would be a decision of
    its own (section 7.3, "Not planned").

    Order: AS-19, C1-10, LD-10, LD-11, CC-01, C0-09, C1-18, then the two
    refusals; each a patch of its own, checked as every step (`make test`,
    the parts of `make check-realbin` of the tool, `make check-docs`, a
    fresh clone).

    **Done** (2026-12-13; `STATUS.md`, "Step F6"): AS-19, C1-10, LD-10, LD-11,
    CC-01, C0-09, C1-18; CC-07 and AR-01 refused - F6 is done.

### 9.2 Settled the same day

- **`cc -o` with a `.c` or `.o` name** (section 6): meant. The MUTOS `cc`
  replaced v7's refusal ("Would overwrite") by code of its own - the name
  read again as an argument, the program named after the first object
  that follows -, consistent and overwriting nothing: not a bug.
  `mutos_cc(1)` says where it surprises: with `-c` such a name names no
  file (`cc -c -o obj/x.o x.c` writes `x.o` into the current directory,
  exit status 0). Out of "Suspect" in `docs/MUTOS_ORIGINAL_BUGS.md`, into
  the introduction of `cc`'s section.
- **`atof.o` and `ecvt.o`**: measured that day - `ecvt.o` is v7's `ecvt.c`
  compiled by `cc -O -c`, `atof.o` v7's `atof.c` with two lines written
  otherwise and two functions added (`_fltu3()`, `fltrd()`). The owner
  chose whole objects as goldens: `v7/libc/gen/` (v7's two files),
  `tests/mutos_cc/libc_recon/` (the MUTOS sources), checked by
  `tests/mutos_cc/check_driver.py` against `libc.a`'s members, byte for
  byte. Done in the same patch; `STATUS.md`'s open items 6 and 7 closed.
- **The goldens of Milestone 1** (`myhello`, `idhello`, linked on the
  hardware): the owner will not supply them. The original `ld` is the
  port's oracle under the emulator, and the kernel linked on the hardware
  its real-hardware evidence (2026-11-07).
- **The 8087 passes** (`c0f`, `c1f`, `asf`, `libf.a`; section 6): they will
  not come - the owner's A7100 has no arithmetic processor (K 1810 WM 87).
  `cc -f` keeps failing; the cross toolchain makes no 8087 code.
- **`em`'s screen mode** (`o`): not needed; it stays refused. `em` is the
  "editor for mortals" of George Coulouris (Queen Mary College, London,
  1975-76), from which MUTOS's evidently descends: its origin and the
  evidence are in `src/mutos_em/README.md`, a sentence in `mutos_em(1)`.
- **MUTOS sources for the V30**: as far as the owner knows there are none -
  his A7100 with the NEC V30 is presumably the first and only MUTOS 1700
  system for it, and this project's `-1` its first code generation. The
  hope of checking `-1`'s spellings against such a source (`STATUS.md`,
  open item 2) is given up; the forms `-1` writes are checked on his V30
  (steps V4, V4b).
