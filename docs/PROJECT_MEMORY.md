# Project memory — working agreements and context for AI sessions

Until 2026-11-07 this was kept in Claude's conversation memory of the claude.ai
project "MUTOS 1700 Cross-Compiler Toolchain"; the project owner had it moved
into the repository so that every session - on any surface - reads the same.
`CLAUDE.md`'s Session-Start Protocol names this file. It holds what the other
documents do not: how the owner wants the work delivered, his standing rules,
his local setup, and where each decision is recorded. The repository is the
authority; where this file and `STATUS.md` or `docs/TOOLCHAIN_PLAN.md` disagree,
those win, and this file is corrected.

Keep it short and current: a new standing rule or decision of the owner's goes
here (dated) in the same change that acts on it, or into the document it belongs
to with a pointer here. Claude's conversation memory is still kept; since
2026-11-07 everything in it is in this file too (`CLAUDE.md`, Workflow
Guideline 11).

## Working agreements

| Since | Agreement | Where it is enforced |
|---|---|---|
| — | Claude has no write access to the repository. Changes are delivered as a git patch against the owner's current `HEAD`, checked with `git apply --check` on a fresh clone; the owner applies, commits and pushes. Never push. | `CLAUDE.md`, Workflow Guideline 7 |
| 2026-10-14 | Every bug found in an original MUTOS 1700 binary goes into `docs/MUTOS_ORIGINAL_BUGS.md` in the change that finds it, so that it can be fixed later. | Workflow Guideline 9 |
| — | A tracked document with a `Last updated: YYYY-MM-DD` stamp (today `STATUS.md` and `docs/MUTOS_ORIGINAL_BUGS.md`) gets the stamp bumped to the commit's date in the same edit; `scripts/check_docs.py` (check 5) fails otherwise. | `make check-docs`, CI, the pre-commit hook |
| 2026-10-20 | Manual pages (`man/`) are written at the end of the project, in English, without development details, with references to the other tools and one wording and structure throughout; the existing ones stay as they are until then. Written 2026-12-06 (the owner's choices: the table below); since then a change to a tool's behaviour, a switch or a bug's state changes its page in the same change. | Workflow Guideline 10; `docs/TOOLCHAIN_PLAN.md`, decisions 12 and 18 |
| — | Everything in the repository is English (code comments, documents, manual pages). The owner writes to Claude in German; answers to him are German, what goes into the repository English. | `CLAUDE.md`, "AI Collaboration Persona & Rules" |
| — | Decisions on direction are the owner's: Claude measures, recommends and waits. Open ones are listed below. | — |
| 2026-11-07 | Claude's conversation memory of the claude.ai project is synced into this file: what Claude files there goes into this file in the same session's patch (a patch of this file alone if the session delivers no other); what the automatic memory pass files after a turn is caught at the next session start, when Claude compares its memory with this file. Where the two disagree, the repository wins and the memory is corrected. | `CLAUDE.md`, Workflow Guideline 11 and the Session-Start Protocol |
| 2026-12-20 | No German summary when a patch is delivered (until then each step's patch came with a short German summary in the claude.ai project, `claude/step*_*.md`). | — |

## The owner's decisions, and where they are recorded

| Date | Decision | Record |
|---|---|---|
| 2026-10-20 | Every remaining tool is a port of the original MUTOS 1700 binary, as `c0` and `c1` were: the binary the specification, v7's source the scaffold, the emulated original the oracle. | `docs/TOOLCHAIN_PLAN.md`, decision 1 |
| 2026-10-20 | The MUTOS root ("variant A"): absolute MUTOS paths are looked up under `$MUTOS_ROOT`, by default the build tree's `mutos_root/` compiled in at build time; the passes are symbolic links in it; `make install` later. | decisions 2 and 3 |
| 2026-10-20 | `cpp` and `ld` ported; `ld` keeps `-r`/`-d` as a documented extension. | decisions 4 and 5 |
| 2026-10-20 | `mutos_as`: `-g`/`-C` accepted, no 8087 support, a differential fuzzer against the original before deciding on a port; the 80186/V30 instructions behind the switch `-1` (name confirmed that day). | decision 9; section 4 |
| 2026-10-20 | `c2` ported for the 8086 only; `c1` and `c2` stay without 80186/V30 code generation until the 8086 toolchain works completely - then it is decided. | decisions 7 and 8 |
| 2026-10-20 | Order of work: infrastructure, `cpp`, `ld`, `cc`, `c2`, then the measurement of `as`. | section 3 |
| 2026-10-22 | Path rule: paths of the MUTOS file system (absolute names a tool has compiled in, absolute `#include` names) are looked up under `$MUTOS_ROOT`; names from the command line are the host's. With the `ld` port: `tmp/` in the root; `-r` follows MUTOS's object convention; the output is renamed where the host file system has no hard links. | decisions 4 and 5; `src/mutos_ld/README.md` |
| 2026-10-25 | The original headers (`mutos/mutos_include/usr/include/`) are copied into the root's `usr/include/`. | decision 3 |
| 2026-10-25 | MUTOS makefiles are supported by porting `make` (not a wrapper around the host's `make`), and with it every other binary brought from the hardware: `ar`, `ranlib`, `nm`, `size`, `strip`, `tsort`, `lorder` (a script), `ed`, `em`. | decisions 10 and 11 |
| 2026-10-25 | All original MUTOS files live under `mutos/` (`mutos_bin/` binaries as base64 text, `mutos_include/`, `mutos_man/`), reference data never altered. | `mutos/README.md`; Workflow Guideline 2 |
| 2026-11-07 | The switch for 80186/V30 code generation in `cc`/`c1`/`c2`, should it come, is `-1` as well, the name `mutos_as` has; the older working name was replaced in every Markdown document. | `docs/TOOLCHAIN_PLAN.md`, section 4 |
| 2026-11-08 | After weighing the correction of the originals' bugs against 80186/V30 code generation - his first concern: no wrong code, no existing code broken little by little by special cases, a clean and testable code base -: both come, in the order of the plan's section 7.5 (shared infrastructure first, then the corrections that matter, then the V30 rules). | `docs/TOOLCHAIN_PLAN.md`, section 7 |
| 2026-11-08 | The corrected mode becomes the default at the end; until then a switch chooses it, and afterwards the original's behaviour stays selectable (switch and environment variable; names to be proposed). | decision 13 |
| 2026-11-08 | First: `libc.a` stays the original. Revised the same day, after Claude's recommendation: the original archive stays untouched and is the original mode's library; the corrected mode links a corrected copy in which only measured runtime bugs are corrected (L-04, L-05 and what step F3 finds), each member with its interface kept, so that the copy also works with the original `cc`/`ld` on the hardware. | decision 14; steps F3, F3b |
| 2026-11-08 | `c1`/`c2` generate 80186/V30 code behind `-1`, for faster code on his V30; a closed list of three rules. | decision 15; section 7.4 |
| 2026-11-08 | A run with `-1` prints briefly which and how many 80186/V30 instructions were generated (counted by `mutos_as`, one line per assembly). | decision 16 |
| 2026-11-08 | The names, chosen from Claude's proposals with step F0: `-F` the corrected mode ("fixed"), `-H` the original's behaviour ("historic"), in `cc`, `as` and `ld`; the environment variable `MUTOS_MODE` with `corrected` or `original`. | `docs/TOOLCHAIN_PLAN.md`, section 6; `docs/RULES.md` |
| 2026-11-09 | The corrected copy of `libc.a` (step F3b) takes, besides the bugs that compute wrongly in ordinary programs (L-01, L-04, L-05, L-08, L-11), the edge bugs L-12, L-10, L-03 and L-14; L-13, L-09 and L-02 are left out, and documented as such. | `docs/TOOLCHAIN_PLAN.md`, F3b; `docs/MUTOS_ORIGINAL_BUGS.md` |
| 2026-11-09 | The copy is the MUTOS root's `lib/fixed/libc.a`; in the corrected mode `ld`'s `-lX` looks for `/lib/fixed/libX.a` first (chosen from Claude's proposals). | `docs/RULES.md`, "The corrected copy of `libc.a`" (LIBC-F) |
| 2026-11-09 | The kernel's `conf/arith.a` - its long helpers measured by him with `rtcheck.py --archive`: the same results as `libc.a`'s - gets a corrected copy from the same sources, for the kernel in the corrected mode; the old one stays for the original mode. | `docs/TOOLCHAIN_PLAN.md`, section 6; `src/libc_fixed/README.md` |
| 2026-11-11 | F3b, part 2 (confirmed from Claude's proposal): `c1` and `as` follow the copy in the corrected mode - a rule of the tool per corrected bug it re-enacts, named after the bug of `libc.a` (`c1`: L-01, L-03, L-04, L-05, L-11; `as`: L-05), logged `applied` only where the result differs from the original's; what the copy does not correct (L-06, L-07, the bytes of a zero) stays. So in the corrected mode some constants become a float instead of a double, some doubles change in their last bits, and `(int)-32768.0` and `(long)1.5e9` are folded instead of refused. | `docs/RULES.md`, "The tools follow the copy" |
| 2026-11-15 | `mutos_as` refuses a short jump that does not reach its target (127 bytes ahead, 128 back), as the original `as` does; it wrote the low byte of the distance. | `STATUS.md`, Milestone 2 ("A short jump that does not reach"); `docs/devlog/m7_rules.md` |
| 2026-11-15 | `mutos_as` refuses a short jump to an external symbol (undefined, `.comm`, or either plus a number), as the original `as` does. | `STATUS.md`, Milestone 2 ("A short jump that does not reach") |
| 2026-11-15 | V30-SHIFT keeps to registers: a shift in memory by a constant is not written as `sal x,*n.` (measured: no gain in the kernel). | `STATUS.md`, "Step V3" ("A shift in memory stays as it is") |
| 2026-11-21 | To understand why `imul r,r,imm` measured slower than the model: a timing kit if need be (step V4b, each form timed alone). | `STATUS.md`, "Step V4b" |
| 2026-11-21 | A license: the code freely available, without breaking the terms of the V7 or the Robotron parts; Claude's proposal built into the patch at his request - MIT for the project's own work, the Caldera license kept for V7's sources and the ports built on them, the MUTOS 1700 material not licensed by the project and removed at a rights holder's request. | `LICENSE`, `LICENSES/Caldera.txt`, `NOTICE.md`; `CLAUDE.md`, Workflow Guideline 12 |
| 2026-11-21 | The license refined: the Intel and NEC manuals (PDFs) removed from the repository, what the project uses of them kept in its own words in `docs/CPU_REFERENCE.md` (and in Claude's memory as a pointer to it); the copyright line without a personal name ("The MUTOS 1700 Cross-Compiler Toolchain authors" - a name is not required); the V30 IDE driver (`v30ide.h`, `v30ide.c`) is the owner's own work, with parts from Robert Nordier's V7/x86 under his notice; the SCO-v.-Novell caveat and the section on third parties' documents taken out of `NOTICE.md`. | `NOTICE.md`; `docs/CPU_REFERENCE.md`; `CLAUDE.md`, Workflow Guideline 12 |
| 2026-11-21 | The two PDFs removed from the history as well: the owner rewrites it with `git filter-repo` and force-pushes (every commit hash changes; the hashes the documents cite are mapped to the new ones in the commit after the rewrite). Done the same day: the rewrite, then commit `4f2458f` with the documents' hashes mapped (one, round 6's `fltprobe` goldens, was mapped only later, to `e6ef9e1`). | the git history; `4f2458f` |
| 2026-11-21 | `_isNEC` and `_hdio` in the kernel's `mch.c` (and so `mch.s`, `mch_insw_outsw.s`) are the owner's code, `_isNEC` after "Processor Identification" by Chris Dragan and Chili. | `NOTICE.md`, section 1 |
| 2026-11-21 | Also the owner's code: the other `#ifdef V30IDE` part of `mch.c`, in `_haltcpu` (the CPU back to the slow clock before a reboot or the return to the monitor), and the `V30IDE` lines of the kernel's makefile (`tests/mutos_ed/kernel/conf.Makefile`). | `NOTICE.md`, section 1 |
| 2026-11-21 | The MUTOS 1700 files marked plainly as historical files of the GDR (VEB Kombinat Robotron), provided exclusively for archival, scientific and educational purposes, with immediate removal offered if a rights holder objects. | `NOTICE.md`, section 3; `README.md`; `mutos/README.md` |
| 2026-11-21 | MUTOS 1700 is not binary- or architecture-compatible with V7 (V7 ran on the PDP-11): it is based on V7 and keeps V7's system call numbers (its `sysent`) and `a.out` format. The wrong claim corrected everywhere, the two manual pages that made it included (a correction of the fact, not the end-of-project rewrite). | `README.md`, "Overview"; `CLAUDE.md`, "Project Background & Goal"; `man/mutos_a.out.5` (until 2026-12-06 man/mutos_aout.h.5), `man/mutos_ld.1` |
| 2026-11-21 | `LICENSE` points to `NOTICE.md` in a paragraph above the MIT text; the MIT text itself stays the standard text. | `LICENSE`; `CLAUDE.md`, Workflow Guideline 12 |
| 2026-11-21 | `README.md`'s bullet "100% V7 Compatibility" removed. | `README.md` |
| 2026-11-21 | The kernel with `-1` is booted first with the tree's own `arith.a`; the corrected copy of `arith.a` follows as an optional second boot once the first works (it changes no result of this kernel: none of its long divisions meets L-04 or L-08). | `docs/KERNEL_BUILD_V30.md`, step 8; `STATUS.md` |
| 2026-11-28 | The optional second boot (the kernel with `-1` linked with the corrected `arith.a`, step 8 of the guide) is not run; the step stays in the guide as an option. | `docs/KERNEL_BUILD_V30.md`, step 8; `STATUS.md`, "The kernel with `-1`" |
| 2026-11-30 | Step F4's corrections, chosen from Claude's measurement (real code - the C sources of `v7/` and the kernel's in the tree - meets none of the candidates) and recommendation: group A, the bugs of `c1` that make wrong code without a message (C1-14, C1-15, C1-05), then group B, valid C that `c1` refuses or rejects (C1-09, C1-07, C1-11, C1-12 with C1-13, C1-04, C1-08); not LD-10, LD-11, C1-10 or `c0`'s crashes. | `docs/TOOLCHAIN_PLAN.md`, F4; `STATUS.md`, "Step F4" |
| 2026-12-01 | `as` is ported from its binary (Claude's recommendation, option B of three: not `mutos_as` made like the original for `.comm` alone, nor that first and the port later), in a step of its own after F4 and before F5; every 80186/V30 feature of `mutos_as` is kept - `-1` with its words and refusals, the report of `-1` - and so are `-F`/`-H` and L-05. The `.comm` difference goes with the port; `mutos_as` is not changed for it before. | `docs/TOOLCHAIN_PLAN.md`, decision 9 and step AS |
| 2026-12-02 | After the port of `as`, from Claude's recommendations (step F4b, not started): the corrected mode corrects the bugs of `as` - AS-03 to AS-18, AS-17 by leaving no object after an error - but not AS-01 (the manual pages describe the binary's options) and not AS-02 (a name alone is a statement; `c1` writes data words so). `-1` keeps only the 80186/V30 words and forms: the eight other spellings (`inb`, `outb`, `movsw`, `scas`, `scasb`, `repe`, `repne`, `bloss`) go; its error for a byte constant out of range stays; a shift count of `-1` must be 0 to 31 and known in pass 1. | `docs/TOOLCHAIN_PLAN.md`, decision 9 and step F4b; `STATUS.md`, "Step AS" |
| 2026-12-05 | `make install` (Claude's recommendations, chosen by the owner): the thirteen commands `mutos_cc` .. `mutos_em` in `$(PREFIX)/bin` (`PREFIX` by default `/usr/local`); the passes `cpp`, `c0`, `c1`, `c2` only in the installed root's `lib/`, as on MUTOS, described in `mutos_cc(1)` (not as `mutos_cpp` .. `mutos_c2` in `bin/` with pages of their own); the installed root `$(PREFIX)/lib/mutos_root`, compiled into the installed tools; its `tmp` a link to `/tmp` (not a directory with mode 1777); the original German manual pages not installed (not into the root's `usr/man/`). The manual pages to come are taken into account: named as the commands, section by suffix, the installed root through the string `Mr`. | `docs/TOOLCHAIN_PLAN.md`, decision 17 and section 8; `STATUS.md`, "`make install`" |
| 2026-12-06 | The manual pages, from Claude's questions (asked before writing, as he wished): besides the thirteen pages of the commands, `mutos_intro(7)` (the root, the modes, the C library), `mutos_a.out(5)` and `mutos_ar(5)`, the passes with all their options in `mutos_cc(1)`, the assembly language in a page of its own (`mutos_as(7)`); the original mode, the corrected mode and `-1` in sections of their own in the pages of `cc`, `as`, `ld` (the others: a section `MODES`, the original mode only); every bug of the originals by itself, its effect and its identifier, the corrected ones under `CORRECTED MODE`, the others under `BUGS`, `mutos_intro(7)` naming `docs/MUTOS_ORIGINAL_BUGS.md` for the details; the sections of the MUTOS 1700 pages, ENVIRONMENT and the modes' added, the original pages' content where it still holds. His requirements: English, cross-references, one wording, in the manner of the MUTOS 1700 pages, every switch in detail, the modes clearly apart. | `docs/TOOLCHAIN_PLAN.md`, decision 18; `CLAUDE.md`, Workflow Guideline 10; `STATUS.md`, "The manual pages" |
| 2026-12-03 | Confirmed, the three points where step F4b's measurement changed the plan's wording: AS-13's limit is 126 characters (the buffer's; a statement of 127 is already a syntax error after which the original drops the rest of the file, a comment of 127 counts as two lines - in the corrected mode both are the error); AS-18 checks the byte constant `*n` only, not `#n` (`c1` writes C's conversion to a char that way: the kernel's `amx.c`, `dlock.c`, `slp.c`); AS-12 needs no new syntax - the original has `jmpi off,#seg` (rule 58), and the error of the form without a segment names it. Then: step F5. | `docs/TOOLCHAIN_PLAN.md`, step F4b; `STATUS.md`, "Step F4b" |
| 2026-12-13 | `as`'s `bc` and `bnc`, which reach their label when the carry is clear and set - the other way round from their names, as `bhis` and `blo` do (found 2026-12-06, listed as suspect) -: after Claude's explanation (a slip in the table likelier than intent, neither provable) he chose Claude's recommendation, option C of three: in the corrected mode both are an error, nothing written, the original mode unchanged - not left as documented (A), not given the 8086's meaning (B), which would make a source branch one way under `mutos_as` and the other way under the original `as` on the A7100. `blo` and `bhis` are the branches on a set and a clear carry. The bug is AS-20, its rule `as_20.c`. | `docs/MUTOS_ORIGINAL_BUGS.md`, AS-20; `docs/RULES.md`; `STATUS.md`, "`bc` and `bnc`: AS-20" |
| 2026-12-13 | `cc -o` with a `.c` or `.o` name (`cc -o foo.c` makes the program `foo`; `cc -c -o obj/foo.o foo.c` writes `foo.o` into the current directory, exit status 0), listed as suspect: after Claude's explanation he chose Claude's recommendation, option A of three - meant (Robotron's own code in place of v7's "Would overwrite"), not a bug, documented with the case that surprises; not v7's refusal in the corrected mode (B), not an error only where the file written is not the one named (C). | `docs/TOOLCHAIN_PLAN.md`, sections 6 and 9.2; `docs/MUTOS_ORIGINAL_BUGS.md`, `cc`'s introduction; `man/mutos_cc.1` |
| 2026-12-13 | Decision 19, step F6 (after Claude's critical look at the remaining bugs, his recommendation): AS-19, C1-10, LD-10, LD-11, CC-01 and C1-18 corrected in the corrected mode, each a rule and a patch - and C0-09, added the same day on Claude's recommendation when the session's `make test` showed that a source given by a path of 64 characters or more fails with "Symbol table overflow" (`check_install.py` now compiles by a short name); names of more than 14 characters refused in both modes by `cc` (CC-07, new: a source name that long is no source, `cc -c` does nothing) and `ar` (AR-01), as `make` refuses them (MK-12). Not CPP-01 and CPP-13 (`cpp` would need a mode first); not closing stage F as it was. | `docs/TOOLCHAIN_PLAN.md`, section 9.1 |
| 2026-12-13 | `atof.o` and `ecvt.o` (open items 6 and 7): measured that day to be v7's `ecvt.c` and v7's `atof.c` with MUTOS's changes, made byte for byte by `cc -O -c`; he chose Claude's recommendation - whole objects as goldens (`v7/libc/gen/`, `tests/mutos_cc/libc_recon/`, checked by `check_driver.py`), not `.s` goldens for `as`, not dropping the point. | `docs/TOOLCHAIN_PLAN.md`, section 9.2; `tests/mutos_cc/libc_recon/README.md` |
| 2026-12-13 | Closed by the owner: he will not supply Milestone 1's goldens (`myhello`, `idhello`); the 8087 passes (`c0f`, `c1f`, `asf`, `libf.a`) will not come - his A7100 has no arithmetic processor; `em`'s screen mode is not needed (`em` is the "editor for mortals" - he pointed to Wikipedia's account of George Coulouris's `em`; its history is in `src/mutos_em/README.md`, a sentence in `mutos_em(1)`, as he chose from Claude's options); there are no MUTOS sources for the V30 as far as he knows - his project is presumably the first and only one. | `docs/TOOLCHAIN_PLAN.md`, section 9.2; `STATUS.md`, "The decisions of 2026-12-13" |
| 2026-12-20 | The shutdown types in the kernel's `sysx.c` `shutup()` (`MONITOR`, `REBOOT`, `POWEROFF`, `haltcpu(type)`) are the owner's own addition, not MUTOS code (said while the origin of MUTOS 1700 was researched); `tests/mutos_as/kernel_opt/sysx.s` was compiled from his tree and holds them. | `docs/MUTOS_ORIGIN.md`, "Robotron's additions" |

Still to do (`docs/TOOLCHAIN_PLAN.md`, sections 3, 6, 7, 8 and 9, and
`STATUS.md`, "Next up"): nothing - step F6 (decision 19, 2026-12-13, C0-09
added the same day) is done, a patch per bug (`STATUS.md`, "Step F6").
Nothing is left for the owner to decide: the plan was done with the manual
pages of 2026-12-06, and what was still open was settled on 2026-12-13
(`as`'s `bc` and `bnc`, AS-20; `cc -o name.c`; the remaining bugs, F6;
`atof.o` and `ecvt.o`; four points the owner closed himself). (The port of
`as` and the `.comm` difference were decided on 2026-12-01, the corrections
of `as` and the shape of `-1` on 2026-12-02, `make install` on 2026-12-05,
the manual pages on 2026-12-06, the rest on 2026-12-13, the table above.)

## The owner's setup

- An Ubuntu machine; the repository cloned at `~/mutos1700_c_cross_compiler`.
  Its process numbers go above 32767 (Ubuntu's `pid_max` is 4194304), the
  cloud sandbox's do not (`pid_max` 32768): a host value a port keeps in 16
  bits fails only there - `mutos_make`'s "bad wait code" in his `make test`
  of 2026-11-28 (`docs/devlog/process_lessons.md`).
- The MUTOS 1700 kernel source tree at `~/sys` - `conf/`, `h/`, `io/`, `mdep/`,
  `sys/`, `cfg/` directly under it (confirmed 2026-11-07); builds in a copy,
  `~/sys_cross` (on 2026-11-28 it held the build with `-1`). A second tree with the original build's products, the kernel
  included, at `~/mutossys/sys`. None of them is in the repository; the kernel's
  makefile is (`tests/mutos_ed/kernel/conf.Makefile`, without the dependency
  lines).
- The real MUTOS 1700 hardware (A7100) for golden runs: the goldens in `tests/`
  come from it, in rounds (the round-14 `fltprobe` goldens since 2026-10-12). Its
  8086 has been replaced by a NEC V30 (the 8086 is no longer available on
  it, said 2026-11-14), and an IDE interface added (said 2026-11-08): the machine for the hardware checks of the 80186/V30 code.
  It has no arithmetic processor (K 1810 WM 87; said 2026-12-13), and as far as the
  owner knows it is the first and only MUTOS 1700 system with a V30, and there are
  no MUTOS sources for the V30 (said 2026-12-13).
  The V30 runs at 15 MHz (a clock of 67 ns), not the A7100's original 4.9152 MHz;
  a read of the memory has 3 or 4 wait states, 7 clocks at best (said
  2026-11-21) - a prediction of run times has to count the bus
  (`tests/rules/v30bus.py`). MUTOS there has a `time` command (user time in
  tenths of a second).
- How kits reach the machine (said 2026-11-21): unpacked on Linux and copied
  onto a v7-formatted CF card, which MUTOS reads through the IDE interface.
  Step V4's kit arrived that way with its subdirectory `expect/` empty - a kit's
  script must not rely on its subdirectories silently, and the owner checks
  that they arrived.
- The kernel's `conf/arith.a` is in the repository since 2026-11-09
  (`tests/mutos1700_arith/`, added by the owner): `locking.o` and the six long
  helpers, which are `libc.a`'s byte for byte.
- The owner's local computer (a Core 2 Duo from 2009) is too slow for `make
  check-realbin`; he has it run in the cloud session instead (asked 2026-11-08).
  There it took 75 minutes on two cores after F1, 63 after F2, 76 after F3 and
  after F3b's copy, 68 after F3b's part 2, 86 after V1, 63 after V2, 92 after V3 (the cores shared), 68 after F4's group A: run it in the background with a
  log, and record the result in `STATUS.md`.
- The claude.ai project also holds short German summaries of steps 5 to 9, of
  the kernel build, of the plan of 2026-11-08, of steps F0 to F3b and V1 to V4b and of the
  license work of 2026-11-21 (`claude/step*_*.md`,
  `claude/kernelbuild_pruefung_2026-11-07.md`, `claude/plan_korrekturen_v30_2026-11-08.md`),
  and a German version of `docs/KERNEL_BUILD_V30.md`
  (`claude/anleitung_kernel_v30_2026-11-21.md`);
  their content is in `STATUS.md` and the development log, which are
  authoritative. None is written since 2026-12-20 (the owner's rule, above),
  but for the German research notes behind `docs/MUTOS_ORIGIN.md`
  (`claude/herkunft_mutos1700_2026-12-20.md`, written during the research,
  before the patch); the repository's document is authoritative.

## Milestones of note

- 2026-11-02: steps 0 to 9 of `docs/TOOLCHAIN_PLAN.md` done - every tool but `as`
  is a port of its original (`as` too since 2026-12-02, step AS).
- 2026-11-07: the MUTOS kernel, built on the owner's machine with its original,
  unchanged makefile through the cross toolchain, is the original kernel byte for
  byte (`docs/KERNEL_BUILD.md`; `STATUS.md`, "The MUTOS kernel, built with the
  cross toolchain").
- 2026-11-08: step F0 of section 7 - the switches, the rule log and register, the
  accounting, the diagnostic hooks; no output changed (`STATUS.md`, "Step F0";
  `docs/RULES.md`).
- 2026-11-08: step F1 - the four bugs of `c1` that make wrong code silently (C1-03,
  C1-06, C1-02, C1-01) corrected in the corrected mode, four patches; without a
  switch every output is still the original's (`STATUS.md`, "Step F1"). The same
  day, a whole `make check-realbin` on `2caa54d`: exit 0.
- 2026-11-09: step F2 - the bugs of `ld` that end a link wrongly (LD-06, LD-08)
  corrected in the corrected mode, a patch each; `ld`'s corrections checked by how
  a link must end and, with `--mode corrected`, against the emulated original.
  Found with it: LD-09, LD-10, LD-11; LD-09 (`-i`/`-n`'s rounding, next to LD-08)
  corrected too, as a third patch (`STATUS.md`, "Step F2").
- 2026-11-09: step F3 - the runtime of `libc.a` that compiled code calls
  measured, entry point by entry point, against Python's arithmetic
  (`tests/libc_runtime/rtcheck.py`, `make check-runtime`): L-01 to L-05 confirmed
  at run time (`itof` is `itod`; `ldiv`/`lrem` share L-04 - `99999L / 100000` is
  2), seven new bugs L-08 to L-14; wrong in ordinary programs, so for the copy of
  F3b: L-01, L-04, L-05, L-08, L-11 (`STATUS.md`, "Step F3").
- 2026-11-09: step F3b, the corrected copy of `libc.a` - the nine members
  reconstructed byte for byte (`src/libc_fixed/orig/`), the nine corrections
  (L-01, L-03, L-04, L-05, L-08, L-10, L-11, L-12, L-14) a patch each, `ld`'s
  LIBC-F, the copy of `arith.a`; checked by `rtcheck.py --copy`, `linkcheck.py`
  and a trigger program per correction (`STATUS.md`, "Step F3b").
- 2026-11-11: step F3b done - `c1` and `as` follow the copy in the corrected
  mode (the rules L-01, L-03, L-04, L-05, L-11 of `c1`, L-05 of `as`), checked
  by `tests/libc_runtime/foldcheck.py` (what `c1` folds is what the program
  computes at run time), `libcatof.py copy` (the copy's own `atof()`) and a
  trigger each (`STATUS.md`, "Step F3b"). The hardware check of F3b - a program
  linked with the copy by the original `ld`, the kit of
  `tests/libc_runtime/hwkit.py` - passed on the A7100 (NEC V30) 2026-11-14, every
  status and file as predicted: F3b is closed.
- 2026-11-14: step V1 - V30-PUSH, the first rule of `-1`: `c2` pushes a
  constant (`src/mutos_cc/c2rules/`); `c2`'s rule log accounts by function;
  `x86sim.py` runs `c2`'s output; `tests/rules/check_v30.py` - the same
  values with `-1` as without (`STATUS.md`, "Step V1"). Next by the plan:
  V2 (V30-SHIFT, in `c1`), V3 (V30-IMUL), V4 (the hardware).
- 2026-11-14, the owner's decision: `mutos_as -1` refuses `push *n` for an
  `n` outside -128 to 127 (6A ib is pushed sign-extended), with a message.
  The same day, the same decision for `imul r,x,*n` (6B ib): refused
  outside -128 to 127.
- 2026-11-14, step V2 (V30-SHIFT, `c1`): a register shifted by a constant
  from 3 to 15 as `sal r,*n.`; a shift in memory is left (`c2` counts any
  shift as 4 bytes, the form with a word of address has 5). `mutos_as`
  had the form's length wrong in pass 1 (labels a byte low) - corrected.
  Next by the plan: V3 (V30-IMUL), V4 (the hardware).
- 2026-11-15, the owner's decision: `mutos_as` refuses a short jump that
  does not reach, as the original does ("Short jump out of range", status
  2; `mutos_as` wrote the low byte) - done the same day, before V3.
- 2026-11-15, step V3 (V30-IMUL): `c1` writes `imul ax,*n.` / `imul
  ax,#n` for a product by a constant (`c1rules/v30_imul.c`); `c2` counts
  the form's length in `toofar()` (`c2rules/v30_imul.c`). The three rules
  of `-1` are done; the kernel sources in the tree are 3.7% smaller with
  `-1`. Next by the plan: V4 (the hardware).
- 2026-11-15, two more decisions of the owner after V3: `mutos_as`
  refuses a short jump to a symbol the file does not define, as the
  original does ("Short jump to external not allowed") - done; and
  V30-SHIFT is not extended to shifts in memory (built and measured: no
  gain in the kernel, 8 places at most in the Version 7 tools) - the
  optional patch, committed with V3 in `d26ee1c`, is taken out again.
- 2026-11-15, step V4 (the hardware), the kit: `tests/rules/v30kit.py`
  makes `v30kit/` - `probe.v` (every 80186/V30 form the rules write, with
  edge values), a program per rule as 8086 code and as V30 code, timing
  programs, `v30check.sh` -, every line predicted in Python and printed
  so under the emulator; the kernel with `-1` is `docs/KERNEL_BUILD.md`,
  step 8 (`make CFLAGS="-c -O -K1024 -1"`, `scripts/v30report.py`). The
  run on the A7100, the kernel's build and boot and the measured times
  are the owner's; V4 is open until they are back (the kit's run came back on
  2026-11-21, the kernel's build and boot on 2026-11-28, below).
- 2026-11-21, step V4, the kit's run on the A7100 (V30 at 15 MHz): every
  value as predicted (the log said `DIFFERENT` only because `expect/` had
  arrived empty; `v30check.sh` runs `cmp` without `-s` and the timing
  programs under `time` since). Gains by user time: push 2.6%, shift 14.7%,
  imul 12.8%; `tests/rules/v30bus.py` explains them by the wait states of
  the bus, but for `imul r,r,imm`, about 10 clocks slower than the NEC
  manual says (`STATUS.md`, "Step V4"; `tests/rules/hwlog_2026-11-21.txt`).
  Open of V4: the kernel built with `-1` and booted.
- 2026-11-21, step V4b, the timing kit (at the owner's request): each form
  of `-1` and the 8086 code it replaces timed alone - blocks of 8 and 72
  copies, `times()`, 80 measurements, about 13 minutes -, every value
  predicted and printed so under the emulator (`tests/rules/v30time.py`;
  `STATUS.md`, "Step V4b"). Its run on the A7100 came back the same day
  (below). The same day the repository got its license (`NOTICE.md`).
- 2026-11-21, the license refined at the owner's request (the table above):
  the PDFs of Intel's AP-186 and NEC's V20/V30 manual are gone from the
  tree, and - by the owner's rewrite the same day - from the git history; their facts
  are in `docs/CPU_REFERENCE.md`, to which every former path now points.
- 2026-11-21, step V4b, the timing kit's run on the A7100: every value as
  predicted. On the owner's V30 `imul r,r,imm` takes 40 clocks (44 with a
  negative product) with a byte as with a word - the NEC manual's 28-34 for
  a byte do not hold -, a register shift by n 10 + n (7 + n), `mul` of a word
  32-33 (29-30); the clock (15 MHz) and the bus (3 wait states) as assumed.
  With these clocks (`v30bus.py --measured`) the six timing programs of V4
  come out as measured. V30-IMUL gains 8 clocks a product by a byte (15%),
  3.7 by a word (7%) (`STATUS.md`, "Step V4b";
  `tests/rules/hwlog_v4b_2026-11-21.txt`; `docs/CPU_REFERENCE.md`). Open of
  V4: the kernel with `-1`, the owner's.
- 2026-11-21, a docs audit (milestone states brought up to date across the
  Markdown files, `STATUS.md`'s table "At a glance"), then at the owner's
  request a guide for the kernel with `-1`: `docs/KERNEL_BUILD_V30.md` - the
  build in the original mode with the tree's own `arith.a`, its checks, the
  kernel as `/mutos` of a test medium, the boot, what to bring back - and
  `scripts/v30report.py --forms`, which checks that every 80186/V30
  instruction of the build is a form the kit ran on the V30
  (`tests/rules/check_v30report.py`, in `make test`). The corrected copy of
  the kernel's `arith.a` has been in the tree since step F3b
  (`src/libc_fixed/arith.a`; `docs/KERNEL_BUILD.md`, step 7); a kernel with
  it is not built or booted yet - since the same day the guide's optional
  step 8, after the first boot of the kernel with `-1`.
- 2026-11-28, step V4, the kit's clock (the owner: the V30 in the A7100
  runs at 15 MHz, to be fixed everywhere): `tests/rules/v30kit.py` still
  set its timing programs by the 4.9152 MHz of the A7100's 8086; now by
  15 MHz (`MHZ`, `--mhz`) - 3.05 times the turns, the README's seconds at
  15 MHz, the rest of the kit byte for byte as run on 2026-11-21
  (`STATUS.md`, "Step V4"). Delivered as a patch with the kit's tar; its
  run on the A7100 is the owner's (by the times of 2026-11-21, about 42
  to 70 s a timing program).
- 2026-11-28, step V4, the kernel with `-1` on the A7100 (the owner's
  report): built by the guide on his tree (in `~/sys_cross`; `v30report.py
  --forms`: 1,310 80186/V30 instructions in 58 sources, push 856, shift 208,
  imul 246, each a probed form; `kcmp.py -t` against `~/mutossys/sys/conf`:
  16 objects the same, 45 shorter, the text 50,496 to 49,152 bytes), booted
  and working - `ls -l`, `date`, `dmesg`, the machine's `cc` (identical
  code), the `v30ide` driver, the console, the V24 terminal, `fsck` clean
  after the shutdown -, and the kit of 2026-11-28 ran under it, every value
  as predicted, the times those of 2026-11-21 times the turns within 0.5%.
  Step 8 not run (his decision, the table above). V4, and stage V, is done
  (`STATUS.md`, "The kernel with `-1`"; `tests/rules/hwlog_2026-11-28.txt`).
  The plan's estimate of the places (478 pushes, 215 products) was low: it
  left out the pushes of an address and `c2`'s `sub r,r` before a push, and
  the products where `c2` kept a constant in CX (`docs/devlog/m7_rules.md`).
- 2026-11-30, step F4 begun: the owner chose groups A and B (the table
  above) after a measurement that real code meets none of the candidates;
  C1-14 corrected (a relation compared with 0 by `<` or `>=` keeps its side
  effects), and C1-16, found with it (the folded 0 or 1 was `c1`'s one node
  of the constant, which later folds wrote into), and C1-15 (a signed
  relation of a shift by a constant with 0 tests the value first) and C1-05
  (a hoisted floating `+=` pops its store) - group A done; of group B,
  C1-09's documented form (an unsigned converted to floating; its other
  forms, a shortage of registers, stay refused) and C1-07 (a long
  constant shifted by a constant folds). The measurement also found that `mutos_as` refuses a label
  after a `.comm` of the same name, which the original takes and the
  compiler writes (V7's `v7/cc/c00.c`: `int isn;` then `int isn 1;`) - the
  owner's to decide (`STATUS.md`, Milestone 2, and "Step F4").
- 2026-12-01, step F4: C1-09's other forms (the owner's next item) - not a
  wrong row but registers: where the original would print one outside
  `regname[]`, `c1` takes the tree back (an attempt) and compiles it with a
  higher register, the registers between saved; nothing else changes. Found
  with it, each delivered as a patch of its own for the owner to take or drop:
  C1-17 (shift assignments through a pointer read a register they never set),
  C1-19 (a pushed floating call value's register is its arguments' byte count:
  `?:` overwrites SI), C1-20 (`0 <= (a > b)` folded by the operator before the
  swap) - wrong code without a message, corrected -, and C1-18 (`a[i] *= x` of
  a long array refused), listed only. `fuzz_c.py --regs` checks the values with
  register variables.
- 2026-12-01, step F4 (after the plan for `as`): C1-11, the owner's next item -
  a bit-field's `*=`, `/=`, `%=`, `<<=`, `>>=` compiled as `s.f = s.f op x`;
  where the word's address has a side effect it is kept in SI or DI for the
  statement's part, a *pin* (`docs/RULES.md`, "Pins"; one line in `rcexpr()`),
  and in a function whose two register variables are both named there is none
  (the original's message stays). Its triggers and a fuzzer of fields found four
  bugs of the original `c1`, all wrong code without a message, each delivered as
  a patch of its own to take or drop: C1-21 (a field's `+=`, `-=`, `++`, `--`
  carry into the bits above it), C1-22 (a field assignment's value popped into
  the address's register), C1-23 (a field's `&=` clears the word's other
  fields) and C1-24 (`y = (*p += 1)`, `y = (a[i] -= x)`: six rows of `regtab`
  never compute the address - not about fields). Real code in the tree meets
  none of them. Patches 12 to 16, in the order C1-22, C1-24, C1-11, C1-23,
  C1-21 (C1-11's and C1-23's values need the two before). Next: C1-12 with
  C1-13, C1-04, C1-08, then the port of `as`.
- 2026-12-02, step F4 finished (patches 17 to 19, against `9d6c5fe`): C1-12
  and C1-13 in one patch - a relation of two int constants (`(int)100L <= 13`,
  `(x * 0) == 0`), and of a long constant left with an int one right (`-70000L <
  100L`: two `cmp`s of immediates), folded in `optim()` to a node of its own;
  the other forms of two long constants compile right and are left. The fold
  makes none of the long comparison's labels, so later statements number
  theirs otherwise: the accounting's new key `labels=1` compares `c1`'s own
  labels by place after it; `check_accounting.py` also splits a label off a
  line's start, and takes `cc -c` (or `cc -S`) as the stage before `cc -o`.
  C1-04 - an assignment pushed as a floating argument - compiled with `fpkeep`
  raised in `rcexpr()`'s second try. C1-08 - measured: the label `longrel()`
  leaves in `xzero` is read by the enclosing long comparison in the same
  statement, not by a later one as the bug list said - `xzero` restored after
  the call, the rule making `cbranch()`'s call so that the port stays the
  original's. Real code in the tree meets none of the four. Group B done, F4
  done; next the port of `as` (step AS), then F5.
- 2026-12-02, step AS (patch 20, against `95362c2`): `as` ported from its binary
  (`src/mutos_as/README.md`; `STATUS.md`, "Step AS") - `as1.c`, `as2.c`, `as3.c`,
  `aslib.c` on an image of its data segment, the parser's tables the binary's,
  `-1`'s tables from `tests/realbin/asgram.py` (proved to give the binary's for
  the original grammar); `-1` moved to `src/mutos_as/v30/` (a language extension,
  not a rule). Against the original: goldens 432/432, cases 198 of 202 (4
  pinned: `-1`'s report and three refusals), the fuzzers without a difference
  where the original finishes; against the re-implementation's `-1` output
  (which booted): 488 compilations the same. Found AS-15 to AS-17; AS-03 (the
  overflow message is `atof()`'s frame) reproduced. Pushed as `5c83f46` with
  the follow-up 0021 (two `.gitignore` entries of the old assembler's
  programs, which `git add -A` had taken). The same evening the owner chose
  step F4b (the table above); AS-18 found while measuring for it. Next:
  F4b, then F5.
- 2026-12-03, step F4b (patches 01 to 17, against `7de0c03`; `STATUS.md`,
  "Step F4b"): `-1` without the eight spellings, its shift counts 0 to 31 and
  known in pass 1 (`shift_rotate_imm_count_test.s` lost its count of 33);
  AS-03 to AS-18 corrected in the corrected mode, a rule and a patch each
  (AS-06 with AS-10), in the plan's order. `check_corrected.py` has
  triggers of `as` now (original and corrected ends pinned, `--realbin`
  against the emulated original) and assembles every `.s` of the tree with
  `-H` and `-F`. Measured on the way and decided within the plan - confirmed
  by the owner the same day (pushed as `6cf3bce`): AS-13's limit is the buffer's (more than 126 characters
  is the error; a statement of 127 already makes the original drop the rest
  of the file); AS-18 checks `*n` only, because `c1` writes `#n` in byte
  forms as C's conversion to a char (the kernel's `amx.c`: `orb
  *23.(bx),#16384.`; `dlock.c`, `slp.c`); the original has the far jump with
  its segment (`jmpi off,#seg`, rule 58), so AS-12's error names it. AS-17's
  correction (no object after an error) turned on the trigger check that a
  corrected assembly ends as an assembly must. Next: F5.
- 2026-12-03, step F5 (patches `stepF5_01` to `stepF5_05` against `6cf3bce`;
  `STATUS.md`, "Step F5"): **the corrected mode is the default** of `cc`,
  `as` and `ld` (`MUTOS_MODE_DEFAULT` in `src/h/mutos_mode.h`); `-H` or
  `MUTOS_MODE=original` is the original's behaviour. Before the line, every
  check against the goldens or the emulated originals was given
  `MUTOS_MODE=original` (or `-H`) itself - found with a build of the tools
  whose default logs each run without a mode; afterwards that log held only
  the three checks that test the default. `tests/rules/modes.py` names the
  default the checks expect. `check_v30.py --mode corrected` in `make test`
  too. The kernel: `scripts/kcmp.py -t -l LOG` accounts for every
  difference by the rule log and the corrected `arith.a`;
  `tests/rules/check_kernel_mode.py`; the guide
  `docs/KERNEL_BUILD_CORRECTED.md` (from the repository's sources the
  corrected kernel differs by `arith.a` alone). Since F5 the original kernel
  is built with `MUTOS_MODE=original` (`KERNEL_BUILD.md`, step 5;
  `KERNEL_BUILD_V30.md`, step 1). Open of F5: the corrected kernel booted on
  the owner's A7100. Then `make install` and the manual pages. (Pushed as
  `0edeba6`.)
- 2026-12-05, step F5, the corrected kernel on the A7100 (the owner's
  report; `STATUS.md`, "Step F5", 4.; `tests/rules/hwlog_2026-12-05.txt`):
  built on his tree by `docs/KERNEL_BUILD_CORRECTED.md`, every number as
  the guide expected - `50560+8288+44600`, `kcmp.py -t -l`: `amx.o` by
  C1-03 2, the kernel by it and the corrected `arith.a`, 60 the same, exit
  status 0 (in his tree, too, the corrections change `amx.c` alone) -;
  booted and working (`dmesg`, `ls -l /`, the machine's `cc`, the V4 kit
  as expected, the file system clean). **F5 done, and stage F.** Step 9
  (with `-1`): `v30report.py --forms` as on 2026-11-28, `kcmp.py` exit
  status 0 with the kernel at 49,216 bytes of text, booting; the `size`
  line of the first report was the reference's (`49152+...`) - asked, he
  sent the build's the same day, `49216+8288+44600`, and `kcmp.py` again,
  `amx.o` by `C1-03 2` alone. Found with it:
  `kcmp.py -l` counted the V30 rules' entries as accounting (the `amx.o`
  line listed `V30-IMUL 304, V30-PUSH 99, V30-SHIFT 2`); since then it
  counts the corrections' alone, and `check_kernel_mode.py` checks step
  9's case. Next: `make install` and the manual pages. (Pushed as
  `bd6fbde`; the confirmation of step 9 in a patch of its own after it.)
- 2026-12-05, `make install` (decision 17; `STATUS.md`, "`make install`"):
  asked to go on with `make install` and to take the manual pages of the
  next step into account; chose Claude's three recommendations (the passes
  only in the root, `tmp` a link to `/tmp`, the original pages not
  installed). `scripts/install.sh` builds the commands and passes again in
  a temporary copy of `src/`, with the installed root as
  `MUTOS_ROOT_DEFAULT`, and installs them, the root's files and the pages
  of `man/`; `make uninstall` takes them out again, a library in the root's
  `usr/lib/` excepted. The recipe has no `+`, so `make -n install` installs
  nothing. `tests/install/check_install.py` in `make test`. What the pages
  must bring for it is in the plan's section 8.2. Next: the manual pages.
- 2026-12-06, the manual pages (decision 18; `STATUS.md`, "The manual
  pages"): asked for them with five requirements (English, cross-references
  and one wording, in the manner of the MUTOS 1700 pages, every switch in
  detail, the original mode, `-1` and the corrected mode clearly apart) and
  for questions first; chose Claude's recommendations on all four (the
  extra pages - all four offered -, a section per mode, each bug by effect
  and identifier, the original pages' sections with ENVIRONMENT and the
  modes added). Seventeen pages; the four old ones retired. Found while
  writing them: the original `as` has `-g` on from the start (its flag byte
  is initialized to 1; `-ng` makes an undefined name an error), and its
  `bc`/`bnc` branch on the carry clear and set respectively (listed as
  suspect).
- 2026-12-13, AS-20 (`STATUS.md`, "`bc` and `bnc`: AS-20"): asked to explain
  the `bc`/`bnc` finding and to help him decide; chose the error in the
  corrected mode (option C). `as_20.c`, four triggers in
  `check_corrected.py` (the emulated original's objects in the original
  mode), the two pages of `as`, the bug list (out of "Suspect").
- 2026-12-13, the last open points (`STATUS.md`, "The decisions of
  2026-12-13"; `docs/TOOLCHAIN_PLAN.md`, section 9): asked for eight things -
  the stale documents updated (the bug list's overview for AS-03 to AS-18, open
  item 8, `-l`/`-e` of `mutos_as`), help with `cc -o name.c` (meant, option A),
  a critical look at the remaining bugs with a recommendation (step F6,
  decision 19; found with it: CC-07), a recommendation on `atof.o`/`ecvt.o`
  (both from v7's sources, byte for byte - done, `tests/mutos_cc/libc_recon/`),
  and four points closed: no Milestone 1 goldens, no 8087 passes (no
  arithmetic processor), no screen mode for `em` (its origin documented), no
  V30 sources. The patch's own `make test` failed in `check_install.py`: a
  source given by its whole path of 77 characters runs over `c0`'s
  `filename[64]` (C0-09, "Symbol table overflow"); the check now uses a short
  name, and he added C0-09 to F6. Next: F6.
- 2026-12-13, step F6 (`STATUS.md`, "Step F6"; `docs/TOOLCHAIN_PLAN.md`,
  section 9.1): "Weiter mit F6" - nine patches against `e88a41f`, one per
  bug in the plan's order: AS-19 (`as_19.c`; also the floating overflow's
  abort, found then), C1-10, LD-10 (the first rule of `ld` that changes
  bytes: `bytes=1`), LD-11 (in `readhdr()`, not `dseek()`), CC-01 (`cc`'s
  first rule, `ccrules/`, its mode found before the arguments), C0-09
  (`c0rules/`), C1-18 (wider than listed: `lp[1] *= 3`, `sp->l *= 5`), CC-07
  refused for a name ending in `.c`/`.s`, AR-01 refused for any name. New in
  `check_corrected.py`: triggers of how a compilation ends, stand-ins for
  the passes.
- 2026-12-20: the origin of MUTOS 1700 researched at the owner's request, with
  the original kernel sources he gave from his tree (`docs/MUTOS_ORIGIN.md`):
  the V7 kernel with code of an early XENIX-86 and System III's `struct var`;
  `size`, `strip`, `nm`, `tsort` and `ranlib` rebuild byte for byte from the
  Research V7 sources with `cc -O`; not Venix/86, not System III.
