# Project memory — working agreements and context for AI sessions

What the other documents do not hold: how the project owner wants the work
delivered, his standing rules, his local setup, and where each of his
decisions is recorded. `CLAUDE.md`'s Session-Start Protocol names this file;
Claude's conversation memory of the claude.ai project "MUTOS 1700
Cross-Compiler Toolchain" is kept in step with it (`CLAUDE.md`, Workflow
Guideline 11). The repository is the authority; where this file and another
document disagree, the other document wins, and this file is corrected.

Keep it short and current: a new standing rule or decision of the owner's
goes here in the same change that acts on it, or into the document it belongs
to with a pointer here.

## Working agreements

| Agreement | Where it is enforced |
|---|---|
| Claude has no write access to the repository. Changes are delivered as a git patch against the owner's current `HEAD`, checked with `git apply --check` on a fresh clone; the owner applies, commits and pushes. Never push. | `CLAUDE.md`, Workflow Guideline 7 |
| Every bug found in an original MUTOS 1700 binary goes into `docs/MUTOS_ORIGINAL_BUGS.md` in the change that finds it, so that it can be fixed later. | Workflow Guideline 9 |
| A tracked document with a `Last updated: YYYY-MM-DD` stamp (`STATUS.md`, `docs/MUTOS_ORIGINAL_BUGS.md`) gets the stamp bumped to the commit's date in the same edit; `scripts/check_docs.py` (check 5) fails otherwise. | `make check-docs`, CI, the pre-commit hook |
| The manual pages (`man/`) are in English, without development details, with references to the other tools and one wording and structure throughout; a change to a tool's behaviour, a switch or a bug's state changes its page in the same change. | Workflow Guideline 10; `docs/TOOLCHAIN_PLAN.md`, decisions 12 and 18 |
| Everything in the repository is English (code comments, documents, manual pages). The owner writes to Claude in German; answers to him are German, what goes into the repository English. | `CLAUDE.md`, "AI Collaboration Persona & Rules" |
| Decisions on direction are the owner's: Claude measures, recommends and waits. | — |
| Claude's conversation memory of the claude.ai project is synced into this file: what Claude files there goes into this file in the same session's patch (a patch of this file alone if the session delivers no other); what the automatic memory pass files after a turn is caught at the next session start. Where the two disagree, the repository wins and the memory is corrected. | `CLAUDE.md`, Workflow Guideline 11 and the Session-Start Protocol |
| No German summary when a patch is delivered, and no documents of development steps in the claude.ai project: the repository holds everything. | — |
| The documents describe the current state and the findings, not how they were reached: no session records, step or round narratives or dated verification runs. A new finding goes into the reference document it belongs to (`CLAUDE.md`, Workflow Guideline 6). | `CLAUDE.md`, Workflow Guideline 6 |
| `make check-realbin` is run in the cloud session (the owner's own computer, a Core 2 Duo from 2009, is too slow): it takes 60 to 90 minutes on two cores - install the Python modules `unicorn` and `capstone` first, then run it in the background with a log. | — |

## The owner's decisions, and where they are recorded

| Decision | Record |
|---|---|
| Every tool is a port of the original MUTOS 1700 binary: the binary the specification, v7's source the scaffold, the emulated original the oracle. | `docs/TOOLCHAIN_PLAN.md`, decision 1 |
| The MUTOS root ("variant A"): absolute MUTOS paths are looked up under `$MUTOS_ROOT`, by default the build tree's `mutos_root/` compiled in at build time; the passes are symbolic links in it; the original headers are copied into its `usr/include/`; `tmp/` for the temporary files. Paths of the MUTOS file system (absolute names a tool has compiled in, absolute `#include` names) are looked up under the root; names from the command line are the host's. | decisions 2 to 5 |
| `ld` keeps `-r`/`-d` as a documented extension, following MUTOS's object convention; its output is renamed where the host file system has no hard links. | decision 5; `src/mutos_ld/README.md` |
| MUTOS makefiles are supported by porting `make` (not a wrapper around the host's `make`), and with it every other binary brought from the hardware: `ar`, `ranlib`, `nm`, `size`, `strip`, `tsort`, `lorder` (a script), `ed`, `em`. | decisions 10 and 11 |
| All original MUTOS files live under `mutos/` (`mutos_bin/` binaries as base64 text, `mutos_include/`, `mutos_man/`), reference data never altered. | `mutos/README.md`; Workflow Guideline 2 |
| `as` is ported too, with extensions beyond the original: `-1` with its words, refusals and report, `-F`/`-H`, L-05. `-1` keeps only the 80186/V30 words and forms; its error for a byte constant `*n` of `push`/`imul` outside -128 to 127 stays; a level of `enter` outside 0 to 255 is an error too; a shift count of `-1` must be 0 to 31 and known in pass 1; the report leaves out the instructions of a line with an error, in either pass. No 8087 support. | decisions 9 and 16 |
| `mutos_as` refuses a short jump that does not reach its target (127 bytes ahead, 128 back) and a short jump to an external symbol, as the original does. | `src/mutos_as/README.md` |
| The switch for 80186/V30 code is `-1`, in `as` and in `cc` (which passes it to `c1`, `c2` and `as`). | `docs/TOOLCHAIN_PLAN.md`, section 4 |
| The bugs of the originals are corrected in a corrected mode, which is the default; the original's behaviour stays selectable: `-F` the corrected mode, `-H` the original's behaviour, in `cc`, `as` and `ld`; the environment variable `MUTOS_MODE` (`corrected`, `original`). The first concern: no wrong code, no existing code broken little by little by special cases, a clean and testable code base. | decision 13; section 7; `docs/RULES.md` |
| The original `libc.a` stays; the corrected mode links a corrected copy in which only measured runtime bugs are corrected (L-01, L-03, L-04, L-05, L-08, L-10, L-11, L-12, L-14; not L-02, L-09, L-13), each member with its interface kept; the copy is the root's `lib/fixed/libc.a`, which `ld -lX` takes first in the corrected mode. The kernel's `arith.a` gets a corrected copy from the same sources. | decision 14; `docs/RULES.md`, "The corrected copy of `libc.a`" |
| `c1` and `as` follow the copy in the corrected mode: a rule of the tool per corrected bug it re-enacts (`c1`: L-01, L-03, L-04, L-05, L-11; `as`: L-05), logged `applied` only where the result differs; what the copy does not correct (L-06, L-07, the bytes of a zero) stays. | `docs/RULES.md`, "The tools follow the copy" |
| `c1`/`c2` generate 80186/V30 code behind `-1`, for faster code on his V30: a closed list of three rules (V30-PUSH, V30-SHIFT, V30-IMUL); V30-SHIFT keeps to registers. A run with `-1` prints which and how many 80186/V30 instructions were generated. | decisions 15 and 16; section 7.4 |
| What the corrected mode corrects: every bug of `c1`; LD-06, LD-08 to LD-11; AS-03 to AS-20 (not AS-01, AS-02); CC-01; C0-09; names of more than 14 characters refused by `cc` (CC-07) and `ar` (AR-01) in both modes. Not CPP-01, CPP-13, nor the bugs of `c2` and of the tools with the original mode only. AS-13's limit is 126 characters; AS-18 checks the byte constant `*n` only; AS-12's form with a segment, `jmpi off,#seg`, exists. | section 7.3; decision 19 |
| `as`'s `bc` and `bnc`, which branch on the opposite carry: AS-20, an error in the corrected mode, the original's bytes in the original mode (not left as documented, not given the 8086's meaning). | section 6; `docs/MUTOS_ORIGINAL_BUGS.md`, AS-20 |
| `cc -o` with a `.c` or `.o` name is meant (Robotron's code), not a bug; documented with the case that surprises. | section 9.2; `man/mutos_cc.1` |
| `atof.o` and `ecvt.o` are whole-object goldens made from v7's sources (`v7/libc/gen/`, `tests/mutos_cc/libc_recon/`). | section 9.2 |
| Not coming: the goldens `myhello`/`idhello` of the first linker; the 8087 passes (`c0f`, `c1f`, `asf`, `libf.a`); `em`'s screen mode. | section 9.2 |
| `make install`: the thirteen commands `mutos_cc` .. `mutos_em` in `$(PREFIX)/bin`; the passes only in the installed root's `lib/` (described in `mutos_cc(1)`); the installed root `$(PREFIX)/lib/mutos_root`, compiled into the installed tools; its `tmp` a link to `/tmp`; the original German manual pages not installed. | decision 17 |
| The manual pages: a page per command in section 1, `mutos_intro(7)`, `mutos_a.out(5)`, `mutos_ar(5)`, `mutos_as(7)`; the passes' options in `mutos_cc(1)`; the original mode, the corrected mode and `-1` in sections of their own; every bug of the originals by its identifier and effect, the corrected ones under `CORRECTED MODE`, the others under `BUGS`, `mutos_intro(7)` naming `docs/MUTOS_ORIGINAL_BUGS.md`; the sections of the MUTOS 1700 pages with ENVIRONMENT and the modes added. | decision 18; Workflow Guideline 10 |
| The license: MIT for the project's own work (the copyright line without a personal name), the Caldera license for V7's sources and the ports built on them, the MUTOS 1700 material not licensed by the project, marked as historical files of the GDR's VEB Kombinat Robotron for archival, scientific and educational purposes and removed at once if a rights holder objects. `LICENSE` points to `NOTICE.md` above the unchanged MIT text. The Intel and NEC manuals are not in the repository (also removed from its history); what the project uses of them is in `docs/CPU_REFERENCE.md`. | `LICENSE`, `LICENSES/Caldera.txt`, `NOTICE.md`; Workflow Guideline 12 |
| The owner's own code in the MUTOS material: the V30 IDE driver (`v30ide.h`, `v30ide.c`, with parts of Robert Nordier's V7/x86), `_isNEC` (after "Processor Identification" by Chris Dragan and Chili) and `_hdio` in `mch.c` (so in `mch.s`, `mch_insw_outsw.s`), the second `#ifdef V30IDE` part of `mch.c` (`_haltcpu`, the CPU back to the slow clock before a reboot or the monitor), the `V30IDE` lines of the kernel's makefile, and the shutdown types of `sysx.c`'s `shutup()` (`MONITOR`, `REBOOT`, `POWEROFF`, `haltcpu(type)`; `tests/mutos_as/kernel_opt/sysx.s` holds them). |
| MUTOS 1700 is based on V7 and keeps V7's system call numbers and `a.out` format; it is not binary-compatible with V7 (which ran on the PDP-11). | `README.md`; `CLAUDE.md`, "Project Background & Goal" |
| The kernel built with `-1` is booted with the tree's own `arith.a`; the relink with the corrected `arith.a` stays an optional step of the guide, not run. | `docs/KERNEL_BUILD_V30.md`, step 8 |

Open: nothing; what comes next is the owner's to decide.

Points on the license to keep in mind (no legal advice):

- `LICENSE` has a paragraph above the standard MIT text; GitHub's license
  detection (licensee, a match of at least 98% with the standard text) will
  probably no longer call it "MIT" (derived from licensee's source, not
  tried). The way out, if wanted: the paragraph out again and `NOTICE.md`
  under a name such as `LICENSE-NOTICE.md`.
- Who holds the rights to Robotron's software today is unclear. German law
  (section 69e UrhG) allows decompilation only for interoperability, and the
  information gained may not be used for a program substantially similar in
  its expression; the ports made from the binaries touch exactly this point.

## The owner's setup

- An Ubuntu machine; the repository cloned at `~/mutos1700_c_cross_compiler`.
  Its process numbers go above 32767 (Ubuntu's `pid_max` is 4194304), the
  cloud sandbox's do not (`pid_max` 32768): a host value a port keeps in 16
  bits fails only there (`tests/mutos_make/check_pid.py` runs `mutos_make` in
  a pid namespace of its own above 32767 for that reason).
- The MUTOS 1700 kernel source tree at `~/sys` - `conf/`, `h/`, `io/`, `mdep/`,
  `sys/`, `cfg/` directly under it; builds in a copy, `~/sys_cross` (copied, not
  moved, so that the original stays to compare with). A second tree with the
  original build's products, the kernel included, at `~/mutossys/sys`. None of
  them is in the repository; the kernel's makefile is
  (`tests/mutos_ed/kernel/conf.Makefile`, without the dependency lines).
- The real MUTOS 1700 hardware, a Robotron A7100: the goldens in `tests/` come
  from it. Its 8086 is replaced by a NEC V30 (the 8086 is no longer available on
  it, so hardware runs are on the V30), and an IDE interface added; it has no
  arithmetic processor (K 1810 WM 87). As far as the owner knows it is the first
  and only MUTOS 1700 system with a V30, and there are no MUTOS sources for the
  V30. The V30 runs at 15 MHz (a clock of 67 ns), not the A7100's original
  4.9152 MHz; a read of the memory has 3 or 4 wait states, 7 clocks at best - a
  prediction of run times has to count the bus (`tests/rules/v30bus.py`). MUTOS
  there has a `time` command (user time in tenths of a second).
- How kits reach the machine: unpacked on Linux and copied onto a v7-formatted
  CF card, which MUTOS reads through the IDE interface. A subdirectory can
  arrive empty that way - a kit's script must not rely on its subdirectories
  silently, and the owner checks that they arrived.
- The kernel's `conf/arith.a` is in the repository (`tests/mutos1700_arith/`):
  `locking.o` and the six long helpers, which are `libc.a`'s byte for byte.
