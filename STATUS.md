# MUTOS 1700 Cross-Compiler Toolchain — Status

This document tracks the current functional status of the toolchain components. It is
meant to be re-verified, not trusted: per the project's core methodology, no fix or
feature is considered real until it has been rebuilt and diff-checked byte-for-byte
against a real hardware-linked golden reference file. Each section says when its
claims were last verified ("verified 2026-10-20"); anything carried from an earlier
session without being re-run says so, and is to be treated with the same skepticism
the project applies to any unverified claim. The plan for the work ahead is
[`docs/TOOLCHAIN_PLAN.md`](docs/TOOLCHAIN_PLAN.md); the session records this file
held until 2026-10-20 are in [`docs/history/`](docs/history/), the narrative behind
them in [`docs/DEVLOG.md`](docs/DEVLOG.md).

Last updated: 2026-12-13.

## At a glance (2026-12-13)

Where each milestone and stage stands; the sections below hold the evidence and
the dates of each check.

| Milestone or stage | State | Section |
|---|---|---|
| 1 - `mutos_ld` | a port of the original `ld` (2026-10-22), `-r`/`-d` an extension; in the corrected mode LD-06, LD-08, LD-09 corrected (F2) and the corrected `libc.a` linked (LIBC-F, F3b) | Milestone 1 |
| 2 - `mutos_as` | a port of the original `as` (step AS, 2026-12-02); `-1`, `-F`/`-H` and L-05 its extensions. Until then a re-implementation, measured against the original (step 5, 2026-10-25); the `.comm` difference found 2026-11-30 went with it | Milestone 2; "Step AS" |
| 3 - `mutos_cpp` | a port of the original `cpp` (2026-10-22) | Milestone 3 |
| 4 - `mutos_cc`, `mutos_c0`, `mutos_c1` | ports of the originals (2026-10-24, 2026-10-18, 2026-10-13) | Milestone 4 |
| 5 - `mutos_c2` and 80186/V30 code | `c2` a port of the original (2026-10-25); the three rules of `-1` done (V1 to V3, 2026-11-14 and 2026-11-15); the kit's run on the owner's A7100 (NEC V30) and the timing kit's (V4, V4b, 2026-11-21): every value as predicted; the kit's timing programs set for the V30's 15 MHz (2026-11-28); the kernel built with `-1` booted and worked on the A7100, the kit of 2026-11-28 ran under it with every value as predicted (V4, 2026-11-28). **Done**; the optional boot with the corrected `arith.a` not run (the owner's decision) | Milestone 5; "Step V1" to "Step V4b"; "The kernel with `-1`" |
| 6 - `make`, `ar`, `ranlib`, `nm`, `size`, `strip`, `tsort`, `lorder`, `ed`, `em` | ports of the originals (steps 6 to 9, 2026-10-26 and 2026-11-02; `lorder` the original script) | Milestone 6 |
| The MUTOS kernel | built with its unchanged makefile through the cross toolchain: the original kernel byte for byte (2026-11-07; since step F5 with `MUTOS_MODE=original`); with `-1` for the NEC V30: its text 2.7% smaller, booted and run on the owner's A7100 (2026-11-28); in the corrected mode (F5): built on the owner's tree, every difference from the original accounted for (in the kernel `arith.a` alone), booted and run on the A7100 (2026-12-05), with `-1` too | "The MUTOS kernel, built with the cross toolchain"; "The kernel with `-1`"; "Step F5" |
| The corrected mode (stage F) | F0 to F3b done (2026-11-08 to 2026-11-11; F3b's check on the hardware passed 2026-11-14). **F4 done 2026-12-02** (the owner's choice of 2026-11-30: the bugs of `c1` that make wrong code without a message, then valid C that `c1` refuses): C1-14, C1-16 (found with it), C1-15 and C1-05 done (2026-11-30) - group A complete; of group B, C1-09's documented form (an unsigned converted to floating) and C1-07 done (2026-11-30), C1-09's other forms - a shortage of registers - done 2026-12-01 (the tree compiled again with a higher register where the original would print one outside `regname[]`), and three bugs found with them corrected: C1-17, C1-19, C1-20 (wrong code without a message); C1-18 found, listed. With C1-11's triggers four more bugs found, all wrong code without a message: all four corrected (a field's `+=`, `-=`, `++`, `--` carrying into the bits above it; a field assignment's value popped into the address's register; a field's `&=` clearing the word; `y = (*p += 1)` never loading `p`); C1-11 done (a field's `*=` .. `>>=`, the address pinned in SI or DI where it has a side effect); C1-12 with C1-13 (relations of two constants folded), C1-04 (an assignment pushed as a floating argument keeps its value) and C1-08 (`xzero` restored after `longrel()`) done 2026-12-02 - group B complete. **AS done 2026-12-02**: `as` ported from its binary (decided 2026-12-01), `mutos_as`'s 80186/V30 features, `-F`/`-H` and L-05 kept. **F4b chosen the same day, done 2026-12-03**: `-1` reduced to the 80186/V30 words and forms, its shift counts 0 to 31 and known in pass 1; the bugs of `as` corrected in the corrected mode but AS-01 and AS-02 - AS-03 to AS-18, each a rule with its triggers (AS-06 with AS-10), AS-17 by leaving no object after an error; measured on the way: AS-13's limit is 126 characters, AS-18 checks `*n` alone (`#n` in a byte form is the compiler's conversion to a char, in the kernel's `amx.c`, `dlock.c`, `slp.c`), and the far jump with its segment exists (`jmpi off,#seg`) - the three confirmed by the owner on 2026-12-03. **F5 done 2026-12-03**: the corrected mode is the default of `cc`, `as` and `ld` (`-H` or `MUTOS_MODE=original` the original's behaviour); every check against the goldens and the originals runs in the original mode itself, the checks of the modes test the default; `check_v30.py` in the corrected mode too; the kernel's sources through its makefile in each mode, `kcmp.py -t -l` accounting for each difference (`check_kernel_mode.py`). **The corrected kernel booted and worked on the A7100 on 2026-12-05** (`docs/KERNEL_BUILD_CORRECTED.md`): the original's but for the corrected `arith.a` (text 50,560 bytes), every difference accounted for; also built with `-1` (text 49,216) and booted. **Stage F done** | "The corrected mode and `-1`"; "Step F4"; "Step AS"; "Step F4b"; "Step F5" |
| `make install` | **done 2026-12-05** (decision 17, the owner's choices of that day): the thirteen commands `mutos_cc` .. `mutos_em` in `$(PREFIX)/bin`, the installed MUTOS root in `$(PREFIX)/lib/mutos_root` - the passes in its `lib/`, `tmp` a link to `/tmp` -, the manual pages of `man/` in `$(PREFIX)/share/man`; the tools built again with the installed root compiled in; `make uninstall`; checked by `tests/install/check_install.py` in `make test` | "`make install`" |
| The manual pages | **written 2026-12-06** (the owner's choices of that day, section 8.4 of the plan): a page per command in section 1 (`mutos_cc` with its passes), `mutos_a.out(5)`, `mutos_ar(5)`, `mutos_as(7)` (the assembly language), `mutos_intro(7)` (the root, the modes, the C library); the original mode, the corrected mode and `-1` in sections of their own, every switch described, every known bug of the originals by its identifier; the four old pages retired | "The manual pages" |
| `bc` and `bnc` (AS-20) | **decided and done 2026-12-13** (the owner's choice of that day): the question the manual pages left - `bc` and `bnc` reach their label when the carry is clear and set, the other way round from their names - settled as AS-20: an error in the corrected mode, the original's bytes with `-H` | "`bc` and `bnc`: AS-20" |
| The last open points | **settled 2026-12-13** (the owner's choices of that day, Claude's recommendations): step F6 decided (decision 19); `cc -o name.c` meant, not a bug; `atof.o` and `ecvt.o` made byte for byte from v7's sources (`tests/mutos_cc/libc_recon/`, in `make test`); not coming: the goldens of Milestone 1, the 8087 passes (no arithmetic processor in the owner's A7100), `em`'s screen mode; as far as the owner knows, no MUTOS source for the V30 exists; C0-09 found by the patch's `make test` (a valid source given by a path of 64 characters or more fails) and added to F6 | "The decisions of 2026-12-13" |
| Step F6 (decision 19) | **done 2026-12-13**, a patch per bug: AS-19, C1-10, LD-10, LD-11, CC-01, C0-09 and C1-18 corrected in the corrected mode, each a rule with its triggers; names of more than 14 characters refused by `cc` (CC-07: a source's) and `ar` (AR-01) in both modes. Found on the way: AS-19 also after a floating overflow, C1-18 also through a pointer in memory, LD-11 also for a cut inside a part's first word | "Step F6" |
| Next | nothing planned; the owner's to decide | `docs/TOOLCHAIN_PLAN.md`, section 9 |

---

## Top-level build (verified 2026-10-25)

A repo-root `Makefile` builds every component - through each one's own
`src/mutos_<tool>/Makefile` (`mutos_ld`'s since its port, 2026-10-22), `mutos_ld`,
`mutos_as`, `mutos_cpp`, `mutos_cc`/`mutos_c0`/`mutos_c1`/`mutos_c2` (`mutos_c2`
since 2026-10-25), since 2026-10-26 `mutos_ar` and `mutos_ranlib` and, since 2026-11-02,
`mutos_make`, `mutos_nm`, `mutos_size`, `mutos_strip`, `mutos_tsort`, `mutos_lorder`, `mutos_ed`
and `mutos_em` - and
makes the MUTOS root `mutos_root/` (`make root`, `scripts/mutos_root.sh`: `lib/crt0.o`,
`lib/libc.a` at its `__.SYMDEF` time, the passes and tools as symbolic links into
`src/`, `usr/lib/`, `usr/include/` - since 2026-10-25 the original headers, copied from
`mutos/mutos_include/usr/include/` -, since 2026-10-22 `tmp/`, and since 2026-10-26
`bin/ar` and `bin/ranlib`, and since 2026-11-02 `bin/make`, `bin/nm`, `bin/size`, `bin/strip`,
`bin/tsort`, `bin/lorder`, `bin/ed` and `bin/em`; `make clean` removes it). Every component is
compiled with `-DMUTOS_ROOT_DEFAULT='"<tree>/mutos_root"'`, the default of
`src/h/mutos_root.h`'s lookup (`$MUTOS_ROOT` overrides it); `mutos_cpp` and `mutos_ld`
use it since 2026-10-22 (the default include directory; `-lX`'s libraries and the
temporary file), `mutos_cc` since 2026-10-24 (its passes, the startup file, its
temporary files). A
`.gitignore` covers `mutos_root/` and the build
products, scoped so that no reference file can fall under it.
`make install` and `make uninstall` (since 2026-12-05, `scripts/install.sh`) put the
toolchain into a prefix of its own and take it out again ("`make install`" below).
`make test` runs every component's golden-diff suite from one place (`mutos_as`'s
`kernel_nonopt`/`kernel_opt`/`libc_recon`/`float_coverage` plus its `.float`/`.double`
checks - `check_floatdat.sh` and `float_coverage/fltmodel.py` - and the assembly of
every real compiler `.s` in `tests/mutos_cc`, `mutos_cpp`'s, the compiler's,
`tests/mutos_root/check_root.py` on the root and its lookup, and since 2026-10-24
`tests/mutos_cc/check_driver.py`: the driver `mutos_cc` with the ported passes, since
2026-10-25 also `cc -O` with `mutos_c2`, since 2026-12-13 also `cc -O -c` making `libc.a`'s
`atof.o` and `ecvt.o` from their sources, and since 2026-10-26 `tests/mutos_ar/check_libc.py`:
`libc.a` rebuilt from its objects by `mutos_ar` and `mutos_ranlib`, and since 2026-11-02
`tests/mutos_make/check_corpus.py`: the thirteen `Makefile.mutos` of `tests/mutos_cc/`
run through `mutos_make` and the ported tools, `tests/mutos_binutils/check_tools.py`, and
`tests/mutos_ed/check_editors.py`: the MUTOS kernel's makefile run through `mutos_make` with
`mutos_ed` and `mutos_em`).
`make check-realbin` and `make check-libcatof` need the Python module `unicorn` and
are not part of `make test`: the first checks the original binaries and the ports of
`c0`, `c1`, `cpp`, `ld`, `cc`, `c2`, `ar`, `ranlib`, `make`, `nm`, `size`, `strip`, `tsort`,
`lorder`, `ed` and `em` against the emulated originals (and `mutos_ld`'s
extension `-r`/`-d`), the original `cc` traced through its
original passes against the goldens it made (Milestone 4), and the original `ld`
through the root (Milestone 1); the second the
`.float`/`.double` conversion and `mutos_c1`'s constant texts against `libc.a`'s own
`atof`/`ecvt` (Milestones 2 and 4). `make check-docs` checks the Markdown files.

Verified 2026-10-20: `make clean && make all` with zero warnings under
`-std=c11 -Wall -Wextra -Wpedantic` (a second `make` changes nothing in the root),
then `make test` - its output as before step 0 plus the root's checks, all passed
(results in the milestone sections) -, `make check-realbin` and
`make check-libcatof`. Re-run 2026-10-22 on a fresh clone with step 0's change
applied: `make all`, `make test`, `make check-realbin`, `make check-libcatof`,
`make check-docs` - the same results. Verified 2026-10-22 with the port of `cpp`
(Milestone 3): `make clean && make all` with zero warnings, `make test` - its output
the same as before, line for line -, `make check-realbin` with the port's new checks,
`make check-docs`. Verified 2026-10-22 with the port of `ld` (Milestone 1): `make clean
&& make all` with zero warnings, `make test` - its output the same as before, line for
line, plus the root's `tmp/` -, `make check-realbin` with the port's new checks,
`make check-libcatof`, `make check-docs`. Verified 2026-10-24 with the port of `cc`
(Milestone 4), on a fresh clone with the change applied: `make clean && make all`
with zero warnings, `make test` - its output as before, line for line, but
`check_root.py`'s list of dangling links (`lib/c2` alone now) and with
`check_driver.py`'s lines added -, `make check-realbin` with the port's new checks,
`make check-libcatof`, `make check-docs`.

Verified 2026-10-25 with the port of `c2` (Milestone 5), on a fresh clone with the
change applied: `make clean && make all` with zero warnings, `make test` - its output
as before, line for line, but `check_root.py` without the dangling `lib/c2` and with
`check_driver.py`'s two new lines (`cc -O -S` 9/9, `cc -O -o` 62/62) -, `make
check-realbin` with the port's new checks, `make check-libcatof`, `make check-docs`.

Verified 2026-10-25 after the original files moved into `mutos/` (commit `d58f110`:
`mutos_bin/` became `mutos/mutos_bin/`): `tests/realbin/`'s scripts
(`mutosemu.py` and the `*tables.py`, `c1dis.py`) read the binaries from
`mutos/mutos_bin/` - after the move `make check-realbin` stopped at its first check,
the binary not found. On a copy of the tree with the change: `make clean && make all`
with zero warnings, `make test` - its output the same as before, line for line -,
`make check-realbin` (all checks passed, no difference against the originals),
`make check-libcatof`,
`make check-docs`.

Verified 2026-10-25 with the headers in the root: `scripts/mutos_root.sh` copies
`mutos/mutos_include/usr/include/` (73 files, `sys/` and `local/` included) into the
root's `usr/include/`, a file only when it differs; `tests/mutos_root/check_root.py`
checks them byte for byte and has `mutos_cc` compile and link a program with
`<stdio.h>`, `<sys/types.h>` and `<sys/stat.h>` through the root - with `--realbin` it
runs under the emulator and prints `hello, 512 30` (`BUFSIZ`, a 30-byte `struct stat`).
The original chain, the emulated `cc` running the original passes with the same headers
in its root (`tests/realbin/cctrace.py --run`), gives that program's `a.out` byte for
byte. On a copy of the tree: `make clean && make all` with zero warnings, `make test` -
its output as before, line for line, plus `check_root.py`'s three new lines -, `make
check-realbin` (the same, line for line, plus the new lines), `make check-libcatof`,
`make check-docs`.

Verified 2026-10-26 with step 5 (the measurement of `mutos_as`, the work of 2026-10-25;
`mutos_as`, `tests/realbin/` and the documentation changed, no other tool). On fresh
clones of the commit, with and without the change: `make clean && make all` with zero
warnings; `make test` exit 0, its output the same in both, line for line, but for the
two lines `tests/mutos_as/check_switches.sh` adds (`-1`, `-C`) and the reason
`mutos_as` gives for refusing the compiler's own invalid `fltprobe/p19_open3` (its line
229 is a hundred bytes of garbage: `statement too long` now, `could not classify
operands` before); all 76 golden objects byte for byte (`mch_insw_outsw` with `-1`);
`make check-docs`. In the
working tree: `make check-realbin` (all checks passed, the new ones among them:
`ascmp.py goldens` 432 runs and `ascmp.py cases` 158 runs against their pins,
`asfuzz.py --gen cc --strict` 300 cases, all the same object) and `make
check-libcatof` (0 differ). The final fuzzer run (about 5,500 cases) is in "Step 5 of
the plan", Milestone 2.

Verified 2026-10-26 with the ports of `ar` and `ranlib` (Milestone 6, step 6), on a fresh
clone of the commit with the change applied (`git apply`; the new files added with `git
add`, which `check-docs` reads): `make clean && make all` with zero warnings under
`-std=c11 -Wall -Wextra -Wpedantic`; `make test` exit 0, its output the same as the
commit's without the change, line for line, but for the lines the change adds - the two
`make` calls for `src/mutos_ar` and `src/mutos_ranlib`, `check_root.py`'s `bin/ar` and
`bin/ranlib`, and `check_libc.py`'s five; `make check-realbin` exit 0, all checks passed
(the new ones: `ardata.c` current, `arcmp.py cases` 366 runs, `arfuzz.py` plain and
damaged, `ranlibcmp.py cases` and `libc`, `ranlibfuzz.py` plain and damaged, seed 1 -
the results in Milestone 6); `make check-libcatof` (0 differ); `make check-docs`. The
longer fuzzer runs of Milestone 6 (seeds 2 and 3) ran in the working tree.

Verified 2026-11-02 with the port of `make` (Milestone 6, step 7), on a fresh clone of the
commit with the change applied (`git apply`; the new files added with `git add`, which
`check-docs` reads): `make clean && make all` with zero warnings under `-std=c11 -Wall
-Wextra -Wpedantic`; `make test` exit 0, its output the same as the commit's without the
change, line for line, but for the lines the change adds - the `make` call for
`src/mutos_make`, `check_root.py`'s `bin/make`, and the one line of `check_corpus.py` (131
`.s`, 132 `.i`, 132 `.1` and 132 `.2` as the goldens, 1 `.s` refused as `invalid_goldens.txt`
says, second runs idle, `clean` clean); `make check-realbin` exit 0, all checks passed (the
new ones: `makedata.c` current, `makecmp.py cases` 457 runs and `makecmp.py corpus` 312 runs,
`makefuzz.py` plain and damaged, seed 1 - the results in Milestone 6; the earlier ones as
before, `ascmp.py cases` against its pins unchanged); `make check-libcatof` (0 differ in both literal runs);
`make check-docs`. The longer fuzzer runs of Milestone 6 (seeds 11 to 13, 3,600 cases) ran
in the working tree.

Verified 2026-11-02 with the ports of `nm`, `size`, `strip` and `tsort` and the script `lorder`
(Milestone 6, step 8), on a fresh clone of the commit with the change applied (`git apply`; the new
files added with `git add`, which `check-docs` reads): `make clean && make all` with zero warnings under
`-std=c11 -Wall -Wextra -Wpedantic`; `make test` exit 0, its output the same as the commit's without the
change, line for line, but for the lines the change adds - the five `make` calls for `src/mutos_nm`,
`mutos_size`, `mutos_strip`, `mutos_tsort` and `mutos_lorder`, `check_root.py`'s five `bin/` links, and
`check_tools.py` (30 checks, 0 failed) - and a temporary directory's name; `make check-realbin` exit 0, all
checks passed, run in the working tree whose sources are the patch's (the new ones: `utilcmp.py cases` 1,118
cases, 3,729 the same, 125 refused, 18 where the original does not finish; `utilfuzz.py` seed 1, 300 cases
plain and 300 damaged, no difference - the results in Milestone 6); `make check-libcatof` (0 differ);
`make check-docs`. The longer fuzzer runs of Milestone 6 (seeds 2 and 3, 1,500 cases each) ran in the
working tree, too.

Verified 2026-11-02 with the ports of `ed` and `em` (Milestone 6, step 9), on a fresh clone of the commit
with the change applied (`git apply`; the new files added with `git add`, which `check-docs` reads): `make
clean && make all` with zero warnings under `-std=c11 -Wall -Wextra -Wpedantic`; `make test` exit 0, its
output the same as the commit's without the change (a second fresh clone), line for line, but for the lines
the change adds - the two `make` calls for `src/mutos_ed` and `src/mutos_em`, `check_root.py`'s `bin/ed` and
`bin/em`, and `check_editors.py` (212 checks, 0 failed) - and a temporary directory's name; `make check-docs`.
Of `make check-realbin`, the checks the change adds ran in that clone - `edcmp.py cases` (244 cases: 225 the
same, 7 refused, 12 where the original loops for ever and the port refuses), `edfuzz.py` seed 1 (ed: 400 the
same; em: 380 the same, 20 where em asks "sure?" for ever), all passed - and `check_root.py --realbin` (all
checks passed); the targets before them are unchanged by the change (no source of another tool, only the root's
two new links). The longer fuzzer run (seeds 1000 to 3999, 3,000 cases) ran in the working tree.

Verified 2026-11-07 with the kernel build's documents (`docs/KERNEL_BUILD.md`, `docs/PROJECT_MEMORY.md`,
`scripts/kcmp.py` and the documents brought up to date; no tool and no test changed), on a fresh clone of the
commit with the change applied (`git apply`; the new files added with `git add`, which `check-docs` reads):
`make clean && make all` with zero warnings; `make test` exit 0, its output the same as a second, unchanged
clone's, line for line, but for a temporary directory's name; `make check-docs`; `scripts/kcmp.py` on a kernel
tree built from the repository's sources (13 of 61 objects the goldens, the rest stand-ins) and on the 61 goldens
linked through the kernel's makefile (`same: 61`). The kernel build itself: "The MUTOS kernel, built with the cross
toolchain" below.

Since the steps of section 7 of `docs/TOOLCHAIN_PLAN.md` (2026-11-08 on; each step's own
section below says how it was verified): `make` also builds the corrected copy of `libc.a`
and of the kernel's `arith.a` (`src/libc_fixed/`, step F3b), and the root has
`lib/fixed/libc.a`. `make test` also runs `src/libc_fixed/check_copy.py`, `fltmodel.py
check --copy`, `scripts/check_rules.py`, `tests/rules/check_accounting.py`,
`check_corrected.py` and `check_v30.py`, and `tests/mutos_cc/fuzz/check_x86sim_v30.py`;
`make check-libcatof` the copy's `atof()` (`libcatof.py copy`); `make check-runtime` (new
with step F3, needs `unicorn`) the runtime of `libc.a`, of the copy and of both
`arith.a` (`tests/libc_runtime/rtcheck.py`, `linkcheck.py`, `foldcheck.py`); and `make
check-realbin` in addition `ldcmp.py`/`ldfuzz.py --mode corrected`, the triggers of
`check_corrected.py` and `check_v30.py` linked and run under the emulator,
`v30kit.py --check`, `v30time.py --check` and the checks of `make check-runtime`. The
last whole `make check-realbin`: step V3, 2026-11-15 (exit status 0); steps V4 and V4b
changed no tool's source.

---

## The MUTOS kernel, built with the cross toolchain (verified 2026-11-07)

**Status: the MUTOS 1700 kernel builds on Linux with its original, unchanged
makefile, and is the kernel the original build made on the hardware, byte for
byte.** The guide: [`docs/KERNEL_BUILD.md`](docs/KERNEL_BUILD.md); how it was found:
`docs/devlog/originals_and_ports.md`, "The MUTOS kernel, cross-built". The kernel
tree and the original kernel are the project owner's and not in this repository;
its makefile is (`tests/mutos_ed/kernel/conf.Makefile`, without the dependency
lines `make depend` appends).

- **On the project owner's tree** (2026-11-07): the kernel's `conf/Makefile` - the
  7100 configuration (`TYP = M7100`, `DRIVER = V30IDE V24 IFSS`), with the
  dependency lines - run unchanged by `mutos_root/bin/make` in a copy of the tree
  without its old objects: 62 `cc` calls (`cc -c -O -K1024 -DM7100 -DASK -DIFSS
  -DV24 -DV30IDE` for 58 sources, `cc -c` with the same flags for `c.c` and
  `symtab.c`, `cc -P`, `em mch.i <fakeawk` and `cc -c mch.s` for `mch.c`), 55
  sources touched by the dependency rules (the headers were newer), `ld -i` with
  `conf/arith.a`; no message, exit status 0; `size mutos`: `50496+8288+44600 =
  103384b = 0311730b`.
- **All 61 objects are the real-hardware goldens of `tests/mutos_as/kernel_opt/`**
  (`scripts/kcmp.py`: `same: 61` - header, text, data and relocation, an external
  one by its symbol's name; the symbols are the golden's without the local `L`
  symbols, which `cc`'s `as -gC` leaves out). Until then the tests had compiled
  only `11_kernel`'s nine sources (`cc -O -S`, `tests/mutos_cc/check_driver.py`) and
  `mch` (`tests/mutos_ed/check_editors.py`) to them; of the other 51, 48 have no C
  source in the tree. It settles too that `kernel_opt/`'s objects are what `cc -c -O
  -K1024` makes with this configuration.
- **The kernel `mutos` has the MD5 sum of the original build's `conf/mutos`**
  (`5f60bb499b26df4d4adb6c82dd928b2e`): `mutos_make`, `mutos_cc` with `mutos_cpp`,
  `mutos_c0`, `mutos_c1`, `mutos_c2` and `mutos_as`, `mutos_em` and `mutos_ld -i`
  together give the hardware's kernel - the first real-hardware evidence for a
  0411 output of `mutos_ld` (open item 1) and for a whole program through the
  ported chain.
- **`arith.a`** (the owner's `conf/arith.a`, dated 1989; no source makes it):
  `locking.o` (`_locking`, `_locked`, `_unlckf`, `_deadloc`, `_lockadd`,
  `_lockall`, `_lockfre`) and `libc.a`'s long routines `aldiv.o`, `almul.o`,
  `alrem.o`, `ldiv.o`, `lmul.o`, `lrem.o`, without `__.SYMDEF` - `ld` reads it
  member by member; no "out of date" warning.
- **Checked beforehand with this repository's material** (2026-11-07, Ubuntu 24.04,
  `/bin/sh` dash): a kernel tree of the makefile, `tests/mutos_cpp/h/`, `mch.c`,
  `fakeawk`, the thirteen real kernel sources of `tests/mutos_cc/11_kernel/` and
  `tests/mutos_cpp/c/` and stand-ins for the other 48: `mutos_make` ran the same 62
  `cc` calls, `em`, `ld -i`, `size`; the thirteen gave the `kernel_opt/` objects;
  the 61 `kernel_opt/` objects linked through the `mutos` rule (0411); a second
  `make` did nothing; a newer header (`touch ../h/v30ide.h`) touched the two
  sources that include it and rebuilt their objects and the kernel.
- **Not checked**: the other configurations (7150, 1834, other drivers and
  options), whose objects have no goldens; the kernel was not started on its own
  (its bytes are the original's).
- **With `-1`, for the NEC V30** (2026-11-28, "The kernel with `-1`" below;
  `docs/KERNEL_BUILD_V30.md`): the same tree and makefile with `CFLAGS="-c -O -K1024
  -1"` - 1,310 80186/V30 instructions in 45 of the 58 objects, the kernel's text
  49,152 bytes -, booted on the owner's A7100 and working.

---

## Milestone 1 — `mutos_ld` (linker)

**Status: a port of the original `ld` binary (2026-10-22)** -
`docs/TOOLCHAIN_PLAN.md`, decision 5 and step 2, done. `mutos_ld` is the
original MUTOS 1700 `ld` - v7's `ld.c` with the MUTOS deltas -, every function
read from the stripped binary beside `v7/ld/ld.c` (`tests/realbin/ldmap.txt`),
running on an image of the original's data segment, with one documented
extension: `-r` and `-d`, which the original refuses. The port of v7's `ld.c` it
replaces (`mutos_ld.c`) is deleted; its record is in
[`docs/history/status_m1_ld.md`](docs/history/status_m1_ld.md). The original's
behaviour, the deltas and what the port refuses: `src/mutos_ld/README.md`; how it
went: `docs/devlog/originals_and_ports.md`, "The port of `ld`". Since 2026-11-08 it
takes `-F` and `-H`; in the corrected mode it corrects LD-06, LD-08 and LD-09 ("Step
F2", 2026-11-09) and `-lX` takes the corrected copy of `libc.a` (LIBC-F, "Step F3b");
since step F5 (2026-12-03) the corrected mode is its default, and with `-H` or
`MUTOS_MODE=original` it is the original still.

### The port (verified 2026-10-22)

- **Sources** (`src/mutos_ld/`): `ld.h` (the image, the binary's data addresses,
  read from its code), `ld.c` (`ld.o`'s 38 functions - v7's 37 and `bytrel()`),
  `ldlib.c` (the machine: the system calls on the host's files, libc.a's printf to
  stdout in 512-byte blocks, `atoi()`, `mktemp()`, the refusals), `lddata.c` (the
  binary's data, generated by `tests/realbin/ldtables.py --c`), `main.c`, a
  `Makefile` of its own. Zero warnings under `-std=c11 -Wall -Wextra -Wpedantic`.
- **Against the emulated original** (`tests/realbin/ldcmp.py`): every one of the 131
  assemblable `.s` goldens of `tests/mutos_cc`, assembled by `mutos_as`, linked
  with twelve command lines each (`-X crt0.o x.o -lc`, without `-X`, `-x`,
  `-s -o`, `-i`, `-n`, `-S -O`, the object alone, `-t -u -e` with `libc.a` by
  name and out of date, `libc.a` by name and current, `-D`, the object twice):
  1,572/1,572 the same - messages, exit status, and every file left in the
  directory, bytes and mode; 91 hand-written cases (every message, `-v`, `-D`,
  `-e`, `-u`, `-l` names of every length, archives with and without a table of
  contents, bad and short files, the tables' limits, byte-shifted relocations):
  89 the same, 2 refused (a directory; an object of 32K text, LD-07).
- **Differential fuzzing** (`tests/realbin/ldfuzz.py`, the final build): 2,000 cases
  - 1,000 generated (seed 2) and 1,000 with half of the files damaged (seed 3,
  `--mutate 0.5`) -, no difference: 1,955 the same, 45 refused (an input that is a
  directory; an `lseek()` to a negative offset from a damaged archive). An ASan/UBSan
  build of the port: 1,000 more (seeds 5 and 6: 976 the same, 24 refused), the
  goldens (1,572/1,572), the cases and `check_rflag.py` - no report, no difference
  (it found one fault of the port earlier, a signed left shift in `lookup()`'s hash,
  fixed). `make check-realbin` runs 300 of each kind (seed 1: 294 the same, 6
  refused, in each).
- **The extension `-r`/`-d`** (`tests/mutos_ld/check_rflag.py`): the 62 programs of
  the construct corpus, each linked through a relocatable object four ways (`ld -r
  x.o`, `ld -r crt0.o x.o -lc`, with `-d`, and `-d` then `-i`), run under the
  emulator as the program linked at once: 248/248 (two of them v7's `-d`
  defining `_end`, which the second link reports as "Multiply defined", as v7's
  does). The original refuses both (exit status 4).
- **`make test`**: as before, plus the root's new `tmp/`; `check_root.py` links
  through the root without "out of date". `make check-libcatof`, which links
  `libc.a`'s floating-point runtime through `mutos_ld`: the same results.
- **Paths**: `/lib/libX.a`, `/usr/lib/libX.a` and the temporary `/tmp/ldaXXXXXX` -
  the absolute paths the original has compiled in - are looked up under the MUTOS
  root, which has a `tmp/` since this step; names from the command line are the
  host's (the rule the port of `cpp` set and the project owner confirmed on
  2026-10-22).
- **Refused on purpose** (exit status 2, a message ending in "refused"): a write
  into libc.a's data by a `-l` name of 124 characters or more (LD-01), an
  `lseek()` to a negative offset (MUTOS's kernel takes it, the emulator does not -
  LD-07, damaged archives), an input that is a directory, a printf conversion the
  port does not have (only from formats a long `-l` name has overwritten).
- **The original's bugs**: LD-01 to LD-08 in `docs/MUTOS_ORIGINAL_BUGS.md`, each but
  LD-03 with a trigger run under the emulator - among them a `-l` name of 14
  characters or more written over the messages (LD-01), more than 256 archive
  entries run past `liblist[]` (LD-02, "internal error: symbol not found"), a
  warning that clears an earlier error (LD-06), a text of 65,530 bytes that wraps
  (LD-08). Found 2026-11-09 with step F2 (below, "The corrected mode and `-1`"):
  LD-09 to LD-11, three more ways to an output its header does not describe - with
  `-i` or `-n` a text of 65,468 bytes rounded to 0, `-D` without `-i` padding the
  data short (or "Multiply defined"), an object cut where one of its parts begins;
  the port reproduces them, `ldcmp.py cases` has a case of each (96 cases since).

### What the binary does differently from v7 (read 2026-10-22)

The relocation word's bit 15 marks a word that starts at the next byte (`bytrel()`,
new); data and BSS values are offsets in their own segment (`readhdr()` clears
`cdrel`, `cbrel`); symbol types are compared as words, the spare byte included;
the text gets six bytes of "jmp $" (`eb fe`) at its end, before `-i`'s 64-byte
rounding (the one difference step 0 had seen: `mutos_ld.c` rounded to 8); `-n` sets
`iflag` (a 0411 output); the entry point is the symbol's value; `-lX` tries
`/lib`, then `/usr/lib`; the output is written as `..ldtmp<pid>` in the current
directory and linked to `a.out` (without `-o`); `-r` and `-d` refused, v7's code
for them gone. Per function: `tests/realbin/ldmap.txt`.

### Auxiliary deliverables

- `man/mutos_ld.1` — the manual page (since 2026-12-06, "The manual pages").
- `src/mutos_ld/README.md` — the original's behaviour, the port, its refusals, the
  extension.
- `tests/realbin/`: `ldmap.txt`, `lddis.py`, `ldtables.py`, `ldcmp.py`, `ldfuzz.py`
  (its `README.md`); `tests/mutos_ld/check_rflag.py`.

---

## Milestone 2 — `mutos_as` (cross-assembler)

**Since 2026-12-02 `mutos_as` is the port of the original `as`** (step AS:
"Step AS" below, `src/mutos_as/README.md`). What follows in this milestone, up
to "`mutos_as` opcode coverage", is the re-implementation it replaced - how it
was measured against the original and what differed -, kept as the record.

**Status until 2026-12-02: PROVISIONALLY COMPLETE for the real corpus** - every golden object
byte-identical (76/76 with `-1` for the one that has an 80186 instruction), and the
compiler's output assembled to the same object as by the original in every case the
original accepts. "Provisional" because, per this project's core rule, no milestone is
ever declared permanently closed. Step 5 of the plan (2026-10-25: `-C` and `-1`
done, the differential fuzzer built and run, below) measured how far the
re-implementation differs from the original `as`: in its options, its messages, its
instruction words and in what it accepts beyond the corpus. The decision on a port
(`docs/TOOLCHAIN_PLAN.md`, decision 9) is the project owner's; the measurements and a
recommendation are in "Step 5 of the plan" below. Since then: `-F` and `-H` and the
report of `-1` (step F0, 2026-11-08); the rule L-05 in the corrected mode (step F3b,
2026-11-11); a `push *n`/`imul ...,*n` outside -128 to 127 refused under `-1`
(2026-11-14); a shift by a constant sized right in pass 1 (step V2, 2026-11-14); a short
jump that does not reach, or that goes to an external symbol, refused as the original
refuses it (2026-11-15, below).

The re-implementation (`src/mutos_as/` until 2026-12-02: `mutos_as.h`, `lexer.c`,
`parser.c`, `pass2.c`, `symtab.c`, `encode.c`, `objwrite.c`, `fltconst.c`,
`assemble.c`; secondary tools `main.c` (→ `parse_dump`) and `classify_test.c`; in
the git history) was a two-pass cross-assembler producing real MUTOS `a.out`
relocatable object files for the 8086 (and the 80186 instructions listed under
"`mutos_as` opcode coverage").

### Verified 2026-10-20

- **Clean rebuild** (`make clean && make all`), zero warnings under
  `-std=c11 -Wall -Wextra -Wpedantic`.
- **`-g`/`-C`**: `-gC`, `-g -C` and `-Cg -ox.o` give the object of no option
  (`10_integ/01_wordcount.s.golden`, which has no `L` symbol to leave out; since
  2026-10-25 `-C` does what the original's does - "Step 5 of the plan" below);
  `-gx` and `-L` are still the usage error.
- **Full regression (`make test`): 76/76 golden files byte-for-byte identical**,
  full file compare (header + text + data + text-reloc + data-reloc + symtab):
  `tests/mutos_as/kernel_opt/` 62/62 (with `mch_insw_outsw.s`, whose golden is the
  real `mch.o` - see the opcode coverage below), `kernel_nonopt/` 5/5,
  `libc_recon/` 1/1 (`ldexp.s`, a source reconstructed from the real `libc.a`
  object), `float_coverage/` 8/8 (real-hardware objects from hand-written
  `.float`/`.double` sources).
- **`.float`/`.double` against real bytes**: `libc_recon/check_floatdat.sh` 13/13
  comparisons byte-identical to the real `atof.o`/`ecvt.o` data.
- **Conversion model**: `float_coverage/fltmodel.py survivors` - the 38
  known-source constants in the 8 goldens leave 2 of 80 combinations, exactly the
  set `fltconst.c` uses; `fltmodel.py check` - 2,107 texts, 0 differences between
  `fltconst.c` and the independent Python model.
- **Every real compiler output assembles**: `tests/mutos_as/assemble_cc_goldens.sh` -
  131/131 `tests/mutos_cc` `.s.golden` files (the 62-file corpus, `11_kernel`'s nine
  and 60 of the 61 `fltprobe` files); the 61st, `fltprobe/p19_open3`, is the real
  compiler's own invalid output and refused as `invalid_goldens.txt` lists. There
  are no reference objects for these; their bytes are checked only where the
  kernel and `libc_recon` goldens cover the same constructs.
- **Against `libc.a`'s own `atof`** (`make check-libcatof`): 34 of the 38 golden
  constants byte-identical to `libc.a`'s `atof.o` on `libc.a`'s own floating-point
  runtime under an 8086 emulator (with the real assembler's zero handling), the
  other 4 the known exception (all-zero texts with decimal exponent 0, not
  emulated), 0 different; 8,357 texts through `fltconst_test`, 7,588 compared, 0
  differ, all 210 refused as `RANGE` raise `SIGFPE` in the emulated runtime; the
  runtime's `dmul`/`ddiv`/`dadd` on 2,000 random operand pairs each identical to
  `fltmodel.py`'s arithmetic.

### The original `as`, compared (2026-10-20)

Run under `tests/realbin/mutosemu.py` (`docs/devlog/originals_and_ports.md`, "The
other originals as oracles"):

- **Options.** The original knows `-o`, `-e` (only external symbols in the symbol
  table), `-g`, `-C` and `-l`, letter by letter (`-gCe`); `-g`, `-C`, `-l` showed no
  effect on the probes. Every other letter gives `Unknown option X ignored.` - the
  manual's `-L`, `-W`, `-D` and `-T` included. `mutos_as` has `-o`, `-W` and `-v`,
  and **since 2026-10-20 takes `-g` and `-C`** - alone or together (`-gC`), letter by
  letter as the original reads them (plan decision 9): the original `cc`'s
  `as -gC -o x.o tmp` works. They ignored both then; `-g` still does, `-C` leaves out the
  `L` symbols since 2026-10-25, as the original's (below), and `-1` is the switch for
  the 80186 instructions - since 2026-11-08 with one line on the standard error that
  counts them by kind (`docs/TOOLCHAIN_PLAN.md`, decision 16) -, `-F` and `-H` the mode
  of `docs/RULES.md` (2026-11-08). Every other option is still its usage error.
- **Output** (checked under the emulator, 2026-10-20): `mutos_as` wrote a summary
  line (`x.s: text=... -> x.o`) to stderr on every run, the original nothing -
  **since 2026-10-24 only with `-v`**, so that the driver (step 3), which runs `as`
  for every source, writes what the original's chain writes (verified: `make test`
  unchanged, `tests/realbin/cccmp.py programs` with stderr compared exactly). It
  makes an object without undefined symbols executable (0755), the original leaves
  it as `creat` made it (0666 less the umask) - the one difference in the files of
  `ascmp.py`'s runs that is left on purpose (step 5, below).
- **Mnemonics.** The original's table has the whole 8087 set (not needed here) and
  no 80186 mnemonic; an unknown mnemonic assembles silently to a word referring to an
  undefined external of that name (AS-02). Spellings `mutos_as` accepts that the
  original's table does not have: `scas`/`scasb`, `movsw`, `inb`/`outb`, `bloss`
  (see "Untested / unconfirmed opcodes" below).
- **Exit status**: the original exits with 2 on syntax errors and 4 on the floating
  overflow abort; `mutos_as` with 1 for both - a documented difference no test
  depends on.

### Step 5 of the plan: measured against the original (2026-10-25)

`mutos_as` is a re-implementation, not a port (`docs/TOOLCHAIN_PLAN.md`, decision 9), so
the question of step 5 was not "is it the same?" but "where does it differ, and does it
matter?". The original `as` runs under the emulator (`tests/realbin/mutosemu.py`) as the
oracle, and two new tools in `tests/realbin/` (their `README.md`) ask it:

- **`ascmp.py`** gives the original and `mutos_as` the same command line in two copies
  of one directory and puts every pair into a class: `same`; `obj-same` (the objects
  are equal, something else - the file mode, a message - is not); `both-reject`; and the
  three that count - `PORT-REJECTS` (the original accepts, `mutos_as` refuses),
  `PORT-ACCEPTS` (the other way round) and `OBJ-DIFF` (both accept, the objects
  differ). Modes: `goldens` (every `.s` of the tree - the kernel, `libc_recon`, the
  seven `v30_speculative` files and the 132 compiler outputs - under `-gC -o` and under
  `-o`), `cases` (158 hand-written then, 191 since 2026-11-30: output names, stdin, several inputs, every option,
  syntax errors, the original's limits, every form fixed below), `options` (the original
  against itself: what `-g`, `-C`, `-l`, `-e` change) and `files`. `--write`/`--check` pin
  the runs that are not `same` in `ascmp_goldens.txt` and `ascmp_cases.txt`.
- **`asfuzz.py`** fuzzes. Generators: `insn` (one to six instructions in every form),
  `prog` (programs with segments, labels, directives, expressions), `corpus` (lines of
  the real sources recombined), `cc` (the real compiler's output for `c1fuzz.py`'s
  and `fuzz_c.py`'s programs, a third of it after `mutos_c2`) and `mix`, with `--mutate`
  to damage the cases. A serious case is reduced to a minimal source and clustered by
  what each tool says; `--words` runs all 273 instruction words of the original (read
  from its binary) and of `mutos_as` through up to 30 operand shapes.

**The result for what the toolchain really feeds it.** The compiler's output is
assembled to the same object by both in every case the original accepts: all 1,284 of
1,284 programs of the `asfuzz.py --gen cc` run (1,500 cases, 91 not compilable). But
for one shape the generator does not write (found 2026-11-30): a variable declared
and then defined in one file, `.comm` and a label of one name, which the original
takes and `mutos_as` refuses ("Measured, differences kept", below). Of
the 132 compiler `.s` goldens and
the 84 other sources, 404 of 432 runs are `same`, 16 `obj-same` (the file mode only:
`mutos_as` makes an object without undefined symbols executable, the original leaves
`creat`'s mode), 12 `both-reject` - the five `v30_speculative` files that need `-1` and
`p19_open3`, the compiler's own invalid output, under both command lines; of the 76
real-hardware golden objects the original gives 75 and `mutos_as` 75, the 76th being
`mch_insw_outsw`, which needs `-1` (76/76 with it). The original refuses 125 of the
1,409 compiled programs of the `cc` run (byte shifts and operations on `si`/`di`,
`(dx)` as an index, a `j` to an undefined label: the compiler's own invalid output, as
`p19_open3`); `mutos_as` refuses 105 of them too and takes 20.

**Found and fixed in `mutos_as`** (each one a form the fuzzer showed and the original
assembles; those marked * gave a different object without a message, which is the
kind that matters):

- *Operands.* A shift or rotate of a global (`sarb _g,cl`, `shl _g,cl`) was refused or,
  with a displacement, wrong; `test cx,_d` took the address for an immediate*; `xchg
  al,bl` was assembled as the word form*; `xchg`, `xchgb`, `test` and `testb` with a
  memory operand in either order, `pop` of a memory operand, `lds`/`les` with an
  address, `incb`/`decb` of a register, `int *3.` (the one-byte `CC`*), `ret *n.` and
  `reti *n.` were missing or wrong.
- *Displacements.* The size of `disp(reg)` follows the original's: a number is taken as
  16 bits first (`65535.(bx)`, `/ff80(bx)` are short, `65536.(bx)` is 0), a `.` makes it
  long with a relocation, and - the one that matters for hand-written code* - an
  absolute value of symbols that are defined by then is short when it fits: `K = 5`,
  then `mov ax,K(bx)`, or `b-a(bx)` for two labels of one segment, is `8B 47 05`, not the
  `8B 87 05 00` that a symbol had always forced (a label alone, an external symbol
  and a symbol defined further down stay long).
- *`call`, `jmp`, `calli`, `jmpi`.* `call @(bx)` is the word at `[bx]` (`FF 17`), not the
  register (`FF D3`)*, and so for `(si)`, `(di)`, `(bp)`; `@x` (the word at an address,
  `FF 16` + relocation), `@(bx)(si)` and `@disp(bx)(si)` were refused; a bare
  register (`call ax`, `jmp bx`) is taken; `call (bx)`, `call 10(bx)`, `call x(bx)`
  without the `@` and an `@` on any other instruction (`mov ax,@bx`) are refused, as the
  original does.
- *Strings and escapes.* `.asciz` knew no backslash escapes (`\n`, `\t`, octal `\012`,
  `\\`, `\*`: the original's rules, with the quirks at odd digits)*; `.ascii` and strings
  delimited by `"` were missing.
- *Labels and symbols.* More than four labels in front of one statement lost the others
  (the original takes at least 24 and fails at 32; `08_tty` has eight)*; the symbols of
  an instruction are made in the order they are written (`sbb _tab,#_buf2` numbered
  `_buf2` first)*; a number alone on a line in `.text` went into the data*, in `.bss`
  likewise; an odd `.bss` size is rounded up to even*; a name that starts with a dot
  (`.baz`, `.foo = 3`) is a symbol unless it is one of the original's 21 directives.
- *Directives.* `.blkw`, `.ascii`, `.end`, `.list`, `.nlist`, `.insrt "file"` (ten
  levels), `.targref` and `.textref` were missing; `.dlptr` is an error, as in the
  original.
- *Expressions.* The original has no operator precedence - left to right - and the
  operators `+ - * / & ! ^ << >>` (`!` is or, `^` the remainder), one unary `-`, `+` or
  `~` before an operand, 16-bit signed arithmetic for the rest than `+` and `-`; numbers
  are decimal (`010` is 10; hexadecimal starts with `/`); a shift
  count of 16 or more saturates; `|` starts a comment; parentheses and a single `<` or
  `>` are errors; `name = expr` takes any expression of the symbols it knows, a
  symbol further down included (`_b = _a+1`, `_e = .+2`), and the symbol gets the kind
  of its value.
- *Silent wrong objects, found in the last rounds* (each one a form a person could
  write, and each one assembled without a message to a different object): a character
  constant (`'a'`, `'ab'`, with the escapes `\n \t \b \f \r` and `\c` for any other `c`)
  became 0; a `.word`, `.byte`, `.blkb`, `.blkw` or data value that
  `mutos_as` could not parse became 0; an expression of more than 16 tokens was cut
  after the 16th (the limit is 64 tokens in an operand and 32 operands now, and an
  error beyond it); the size of `K(bx)` for an assigned `K` (above); `call @(bx)`
  (above); the numbering of the symbols of `sbb _tab,#_buf2`.
- `-C` (below) and the order of `L` symbols under it.

**Options, measured on the original and done.** `-g` changes nothing; `-C` leaves out
every defined symbol that is not global and starts with a capital `L` - the compiler's
`L<number>` labels, a `La = 5`, a label in `.data` or `.bss` - and writes an `L` name
that stays undefined after all the others, one made external by `.globl` or `.comm`
at that directive; the symbol numbers in the relocations follow. `mutos_cc` has passed
`-gC` all along, so the objects `mutos_cc -c` makes have no `L` symbols now, as the
original chain's (`libc.a`'s 167 objects have none either, while every kernel golden
has them: the kernel was assembled without `-C` - open item 6). `-1` is the 80186/V30
switch of the plan, section 4.

**Measured, differences kept** (`ascmp_goldens.txt`, `ascmp_cases.txt`, the output of
`asfuzz.py`; none of them is in the compiler's output or in the corpus):

- *Command line.* The original reads its options letter by letter: `-e` (only external
  symbols in the symbol table) and `-l` (a listing, `x.L`) are not in `mutos_as`;
  `Unknown option X ignored.` and go on (`-L -D -T -X -u -`, `-W`, `-1`), where `mutos_as` has
  the usage error or - for `-W`, `-1`, `-v` and, since 2026-11-08, `-F` and `-H`, its own -
  takes them; `-oNAME` (attached) is
  `mutos_as`'s only. The default output is the input name with its last character
  made `o` (`x.s` gives `x.o`; any name: `prog` gives `proo`), `mutos_as` writes `a.out`
  unless `-o`; stdin and several inputs (the original: `Warning input file ... does not
  end in .s`, `More than one input, a.s used.`, status 4) are `mutos_as`'s own;
  the original's exit status is 2 for errors in the source, 4 for a file it cannot
  open, `mutos_as`'s 1; it leaves a partial object after an error, `mutos_as` none.
- *Messages.* `***ERROR*** syntax error, line N` on stdout and stderr, then `x.s: N errors.`
  - not `mutos_as`'s `x.s:N: error: ...`.
- *Words.* The original knows 273 words, `mutos_as` 173 (156 of them the original's):
  the 113 words of the 8087 (`fadd`, `fld`, ...: `asf` and `cc -f`, which the project
  does not need - the owner's A7100 has no arithmetic processor, 2026-12-13), `bc`, `bnc`, `scab` and `scaw`;
  `mutos_as` has 17 the original does not (`bloss`, `bound`, `enter`, `leave`,
  `pusha`, `popa`, `insb`, `insw`, `outsb`, `outsw` - those on `-1` -, `inb`, `outb`,
  `movsw`, `scas`, `scasb`, `repe`, `repne`), which the original reads as
  undefined symbols. `hlt` (AS-05) and `aam` (AS-04) are bugs of the original, which
  `mutos_as` does not repeat.
- *Bugs of the original, not repeated* (`docs/MUTOS_ORIGINAL_BUGS.md`, AS-04 to AS-14;
  AS-02 and AS-03 were known): `aam` is `D6 0A` (AS-04); `hlt` is in the table and not
  found (AS-05); `(bp)` and then the first `.float`/`.double` crashes it (AS-06); an odd
  `.data` followed by `.bss` gives a short object (AS-07); `name = sym` before `sym` is
  defined makes `name` an undefined external with the value `0x7870` (AS-08); a division
  or remainder by zero in an expression crashes it (AS-09); `(bp)` with an immediate
  after some statements gets the immediate's low byte as its displacement (AS-10);
  a conditional branch to an indirect address (`ble @cx`) writes `EA` where the `jmp`
  needs `FF` (AS-11); `jmpi X` and `calli X` with a plain address are seven bytes where
  the 8086's far jump has five (AS-12); a line of 128 characters or more is cut after
  the 127th and the rest is read as a line of its own, a comment's tail included
  (AS-13: the tail of a long comment is assembled); a byte of `0200` or more in code
  is read in a way that depends on its value, one of them (`0351`) jumping into unmapped
  memory (AS-14). `ascmp_cases.txt` keeps each of them as a pinned difference where one
  was shown.
- *Forms*, rare by hand and absent from the compiler: `pop cs`; a byte register as the
  operand of `push`, `pop` or `lea` (the original takes `pop al` as `pop ax`); `movb`
  and `cmpb` without an operand (`A4`, `A6`); a branch (`bgt`, `ble`, ...) to an
  indirect address (AS-11, which `mutos_as` refuses rather than repeat); `jmpi X` and
  `calli X` with a plain address (AS-12); a statement that is only an expression (a symbol
  plus a number, `_x+2`, or a name with a dot, `mov.b`); a line of 128 characters or more
  (AS-13); an operand of more than 64 tokens (a sum of 40 terms; the original's limit is
  the line's 127 characters); and `.globl L` twice under `-C` (the original writes the
  `L` symbol once more for each). (`jmpi` and `calli` of a register and `br`/`call` of a
  byte register are done.)
- *Leniency.* `mutos_as` does not make the checks that give the original
  `Byte instruction cannot use R`, `Relocatable values not allowed for bytes`,
  `Illegal relocatable expression`,
  `Invalid index register`, `Value out of range`, `Illegal redeclaration of symbol`
  (and `Illegal jump out of segment`, `Illegal intersegment jump` for a short jump
  to a data label or a number), and takes a missing last linefeed, CR LF and the shift count `1` unmarked; it refuses a byte
  with the high bit set (`0200` and up) in code and a NUL, which the original takes
  (AS-14).
- *`.comm` and a definition of the same name* (found 2026-11-30, measuring the
  real code for step F4; **the compiler's output, so the one kept difference that
  real C meets** - decided 2026-12-01: it goes with the port of `as`, `mutos_as` is
  not changed for it before). A file-scope `int x;` compiles to `.comm
  _x,2`, and when the same file then defines `x` (`int isn 1;` in V7's
  `v7/cc/c00.c`, after `c0.h`'s `int isn;`), to `.globl _x` / `_x:` as well. The
  original takes the label after the `.comm`: `_x` becomes a symbol of the label's
  segment, the `.comm` is dropped (measured in `.data`, `.text` and `.bss`, used
  before the label too). `mutos_as` refuses it - "redefinition of symbol '_x'",
  status 1 -, so `mutos_cc -c` fails on `c00.c`, `c05.c`, `c10.c`, `c13.c` and
  `c20.c` of `v7/cc/` where the original chain compiles them. Two neighbours: a
  `.comm` after the label the original refuses ("Illegal redeclaration of symbol",
  status 2 - in the list of checks `mutos_as` does not make, below), `mutos_as`
  takes it; and of two `.comm` of one name the original keeps the last size,
  `mutos_as` the larger (`.comm _x,4` / `.comm _x,2`: an `OBJ-DIFF`). Eight cases in
  `ascmp.py cases` (".comm: ..."): five `PORT-REJECTS`, one `PORT-ACCEPTS`, one
  `OBJ-DIFF`, one `obj-same`. The fuzzer's `cc` generator never wrote a declaration
  and a definition of one name, so the result above ("every case the original
  accepts") did not show it.
- *A short jump that does not reach* is refused since 2026-11-15 (the owner's
  decision of that day): the conditional jumps, `j`, the loops and `jcxz` reach 127
  bytes ahead and 128 back; beyond that the original ends with status 2 - "Short
  jump out of range" ahead, "Value out of range" back and for `.+n` (measured:
  `ascmp.py cases`, "short jump", 17 cases at the ends of the range, the same class
  as the original in each) - and `mutos_as` wrote the low byte of the distance, a
  jump to somewhere else, without a message. Now: "short jump out of range", in
  pass 2 (`encode_short_jump()`, `encode.c`), status 1, no object, with or without
  `-1`. It is the net under `c2`'s branch lengths (`toofar()`): a branch `c2` makes
  short on a length it counted too small no longer becomes wrong code. A short jump to a symbol
  the file does not define - undefined, with `-g` or without, `.globl`'d, a `.comm`
  symbol, or one of them plus a number - is refused as well (the owner's second
  decision of that day; the original: "Short jump to external not allowed", status
  2; `mutos_as` wrote a distance from address 0, a byte having no relocation): "short
  jump to an external symbol", 10 more cases in `ascmp.py cases`, the same class as
  the original in each. A short jump to a data or bss label or to a number is left
  (the original refuses these too). Checked on this second change: `make test`,
  `make check-docs`, and of `make check-realbin` the parts of the assembler
  (`ascmp.py goldens` and `cases`, `asfuzz.py`) and `check_v30.py --realbin`. `tests/mutos_as/check_switches.sh` has the ends of the
  range for the four kinds.

**The last run of the fuzzer** (the final binary; the seed in brackets):

| generator | cases | `same` | `obj-same` | `both-reject` | `PORT-REJECTS` | `PORT-ACCEPTS` | `OBJ-DIFF` |
|---|---|---|---|---|---|---|---|
| `insn` (20) | 1,200 | 169 | 533 | 356 | 26 | 89 | 27 |
| `prog` (20) | 800 | 114 | 31 | 558 | 12 | 66 | 19 |
| `corpus` (20) | 800 | 338 | 80 | 230 | 0 | 150 | 2 |
| `mix --mutate 0.5` (21) | 600 (8 skipped) | 132 | 60 | 316 | 6 | 68 | 10 |
| `cc` (20) | 1,500 (91 skipped) | 1,284 | 0 | 105 | 0 | 20 | 0 |
| `cc --mutate 0.5` (21) | 600 (28 skipped) | 357 | 0 | 168 | 8 | 37 | 2 |

Every `OBJ-DIFF` and `PORT-REJECTS` of these runs is on the list of kept differences
above: the words only one of the two has (`aam`, `hlt`, `repe`, `repne`, `scas`, `scasb`,
`inb`, `outb`, `movsw`, `fadd`), `(bp)` with an immediate (AS-10: `lds`/`xorb`, `rorb`,
`and`, `cmp`, `lea`, `sub`), `.globl L` twice under `-C`, a comment line of 128 characters
or more (AS-13), `pop cs`, `mov.b`, `push bl`, `bloss`, a branch to an indirect address
(AS-11), `jmpi L` (AS-12), a sum of 54 terms (64 tokens in an operand), and a byte
`0377` (`mutos_as` refuses bytes with the high bit set). `asfuzz.py --words` ran all 273
words of the original and the 17 only `mutos_as` has through the operand shapes: its
5,582 cells give 94 `same`, 575 `obj-same`, 4,606 `both-reject`, 124 `PORT-REJECTS`,
133 `PORT-ACCEPTS` and 50 `OBJ-DIFF`; the 50 words with an `OBJ-DIFF` are the 39
operand-less words of the 8087, `aam`, `hlt`, `scab`, `scaw`, `inb`, `outb`, `movsw`,
`repe`, `repne`, `scas`, `scasb`. No cluster was unexplained; the three kinds the
confirmation run still turned up - AS-12, AS-13 and AS-14 - are bugs of the original,
not of `mutos_as`.

**Recommendation on a port** (the decision is the project owner's). *Not now.*

- *For the compiler chain a port would change nothing*: its output is assembled to the same
  object in every case the original accepts, and the 76 golden objects are byte for
  byte (76/76 with `-1`).
- *Where it would matter is hand-written assembler*, and there the record is the
  argument: every time the fuzzer was taught a new dimension - the size of `K(bx)`, `call
  @(bx)`, the order of symbols, character constants, a long sum, an operand it could
  not parse - it found a form that `mutos_as` assembled to a different object without
  saying so, more than a dozen in all, none of them in the corpus; all are fixed. The
  confirmation run on the final binary (5,500 generated cases) found none of that kind,
  which is evidence and not proof. A re-implementation can only be as good as the
  dimensions somebody thought to probe; a port is the original's code, its messages,
  options (`-e`, `-l`), exit statuses, 8087 words and its bugs (AS-04 to AS-14: listed,
  and reproduced where they can be, as the ports of `c1` and `c2` do).
- *For a port*: the project description names the original's sources as the basis; the
  oracle, the comparator, the pins and the 76 goldens exist, so a port is checked from
  its first line; the earlier ports (`c0`, `c1`, `cpp`, `ld`, `cc`, `c2`) took about one
  session each; the instruction table (273 words) can be read from the binary.
- *Against, or at least not urgent*: nothing the compiler writes is affected;
  the next steps (6: `ar`/`ranlib`, 7: `make`) do not use `as`'s differences; `-1` is
  an extension the original does not have and would be added to the port; a port
  also repeats the original's bugs, so that a hand-written source with a long comment
  line (AS-13) would fail as it fails on the hardware.
- *Proposal*: keep `mutos_as` for now and schedule the port after step 6 (`ar`,
  `ranlib`) - earlier if hand-written assembler (the kernel's `.s` files, a runtime
  library) becomes a goal of the project, because that is the only place where the
  present differences can matter. `mutos_as` stays until then; the tests (`make test`,
  `ascmp.py`, `asfuzz.py --gen cc --strict`) become the regression suite of the port.
  Steps 6 and 7 are done (2026-10-26, 2026-11-02). **Decided 2026-12-01** (the owner,
  from a recommendation of that day): `as` is ported, in a step of its own after F4 and
  before F5 (`docs/TOOLCHAIN_PLAN.md`, decision 9, step AS), with every feature of
  `mutos_as` beyond the original kept as an extension (`-1` with its words, refusals and
  report; `-F`/`-H`; L-05). What tipped it: the condition above was met - the kernel's
  `mch.s` and `mch_insw_outsw.s` are built with `-1` since 2026-11-21 -, and C1-17
  showed what a check `mutos_as` does not make costs: `c1`'s `(dx)`, which the
  original refuses ("Invalid index register"), assembled as `(bx)` without a message.

### Carried from 2026-09-29 (not re-run this session)

- **AddressSanitizer + UBSan** (`-fsanitize=address,undefined`, `-O0 -g`,
  LeakSanitizer off): 0 errors over 156 `.s` inputs (the goldens, `floatdat.s`,
  `float_open/fltsig.s`, the seven `v30_speculative` sources and the 71 compiler
  goldens of then) plus a probe of every `.float`/`.double` acceptance and refusal
  path; `fltconst_test` under both sanitizers over 130,107 texts.
- The records of the sessions that added `.float`/`.double` and settled the real
  conversion (2026-09-27 to 2026-09-29) are in
  [`docs/history/status_m2_as.md`](docs/history/status_m2_as.md); the conversion
  itself is summarized in open item 7 below and in
  `tests/mutos_as/float_coverage/README.md`.

### Auxiliary deliverables
- `man/mutos_as.1` and `man/mutos_as.7` — the manual pages of the command and of
  its language (since 2026-12-06, "The manual pages").
- `fltconst_test` — reads `f <text>`/`d <text>` lines and prints what
  `.float`/`.double` would store, or why it is refused (`SYNTAX`, `ROUNDING`,
  `RANGE`, `UNKNOWN`) (for `float_coverage/fltmodel.py check` and
  `libcatof.py check`).
- `float_coverage/libcatof.py` — `libc.a`'s own `atof` under an 8086 emulator.
- `run_goldens.sh` / `mk_goldenbase64.sh` — batch golden-diff test runner and base64
  golden-file generator.
- CLI: `-o output` (also `-ooutput`), `-W` (suppress diagnostics), `-v`, `-g` (accepted,
  no effect) and `-C` (leaves out the compiler's `L` symbols - the original `cc` passes
  `-gC`; since 2026-10-25), `-1` (the 80186/V30 instructions; since 2026-10-25,
  with its report since 2026-11-08), `-F`/`-H` (the corrected mode and the original's
  behaviour, `docs/RULES.md`; since 2026-11-08), multi-file concatenation, stdin
  fallback, exec-bit on success, `asf` argv[0] alias. `-L` (control 'L'-prefixed
  compiler-internal label output) was implemented, found to break golden parity, and was **deliberately removed** per explicit prior
  user decision; the original does not have it either (it is `Unknown option L
  ignored.`), while its `-C` is what the manual's `-L` seems to have been.
- `tests/realbin/ascmp.py` and `asfuzz.py` - the differential comparator and fuzzer
  against the emulated original (`tests/realbin/README.md`); `tests/mutos_as/
  check_switches.sh` - `-g`/`-C`/`-1` (in `make test`).
- Modified native-kernel `conf/Makefile` (`-S` instead of `-c`, retains `.s` files,
  copies output to `.o.golden`) — mechanism for generating more real hardware golden
  files from the kernel source tree in the future.

---

## Milestone 3 — `mutos_cpp` (C preprocessor)

**Status: a port of the original `cpp` binary (2026-10-22)** -
`docs/TOOLCHAIN_PLAN.md`, decision 4 and step 1, done. `mutos_cpp` is the original
MUTOS 1700 `cpp` (Reiser's, `cpp.c 1.6 12/12/86` and `yylex.c 1.3 12/12/86`), every
function read from the binary beside `v7/cpp` (`tests/realbin/cppmap.txt`), running on
an image of the original's data segment. The from-scratch re-implementation it replaces
(`util.c`, `source.c`, `macro.c`, `ifexpr.c`, `directive.c`, `scan.c`, `main.c`,
`mutos_cpp.h`) is deleted; its records are in
[`docs/history/status_m3_cpp.md`](docs/history/status_m3_cpp.md). The original's
behaviour, its MUTOS deltas from v7 and what the port refuses: `src/mutos_cpp/README.md`;
how it went: `docs/devlog/originals_and_ports.md`, "The port of `cpp`".

### The port (verified 2026-10-22)

- **Sources** (`src/mutos_cpp/`): `cpp.h` (the image, the binary's data addresses),
  `cpp.c` (`cpp.o`'s 24 functions), `cpy.c` (`yylex()`, `tobinary()`, `yyparse()`),
  `cpplib.c` (the machine: files, the output in 512-byte blocks, libc.a's printf,
  `calloc()`, the frames, the refusals), `cppdata.c` (the binary's data, generated by
  `tests/realbin/cpptables.py --c`), `main.c`. Zero warnings under
  `-std=c11 -Wall -Wextra -Wpedantic`.
- **`make test`**: `tests/mutos_cpp/run_goldens.sh` 5/5 byte-identical; through
  `tests/mutos_cc/run_goldens.sh` all 132 `.i` goldens of the compiler corpus, its
  results unchanged (Milestone 4).
- **Against the emulated original** (`tests/realbin/cppcmp.py goldens`): the source of
  every one of the 137 `.i` goldens three ways - with `-P` (the original's output also
  against the golden), without `-P` (the `# N "file"` lines, as `cc` runs `cpp`), into
  an output file named on the command line: 411/411 identical (output, messages, exit
  status); the same with an ASan/UBSan build.
- **Differential fuzzing** (`tests/realbin/cppfuzz.py`), with the final port and
  tools: 2,000 programs - 1,000 generated (seed 20) and 1,000 with half of them mutated
  (seed 21, `--mutate 0.5`), one in ten at cpp's limits -, no difference: 1,802 identical; 33
  refused by the port, its output and messages a prefix of the original's (a frame
  array run past or read unwritten, an `#include` of a directory); 130 on which the
  original does not finish (it crashes on its overwritten stack, an `idiv` faults, it
  loops) - each refused by the port, its output a prefix of what the original wrote -;
  35 endless in both (v7's endless expansions; the outputs agree as far as the shorter
  goes). `make check-realbin` runs 200 of each kind (seed 1): 172 identical in each, the
  rest refused, not finished by the original or endless. The fuzzing also found a
  fault of the emulator: it lost the end of an output file when the original crashed
  (fixed in `mutosemu.py`; `tests/realbin/README.md`, "Limits of the emulator").
- **`# N "file"` lines**: written without `-P` as the original writes them - `CLAUDE.md`'s
  exception for `mutos_cpp` has ended. Through them the real `c0`'s messages carry the
  file name and the right line (`e.c:3:`, where the re-implementation gave `4:`).
- **Paths**: the default include directory `/usr/include` is looked up under the MUTOS
  root (`src/h/mutos_root.h`), and so is an absolute `#include` name and everything found
  through either; names from the command line (input, output, `-I`) are host paths
  (`src/mutos_cpp/README.md`, "Options and files").
- **Refused on purpose** (exit status 2, a message ending in "refused"; the output
  written is a prefix of the original's): an access to libc.a's stdio state, crt0's words
  or unallocated memory through a wild pointer; a frame array run past (`doincl()`'s
  `filname[]`, `dodef()`'s `formtxt[]`, `stsym()`'s `buf[]`, `subst()`'s frame up to its
  saved BP) or read where it was not written (`#include "name` without the closing
  quote); an `#include` that opens a directory; a `#if` division by 0 or of -32768 by
  +-1 (the 8086's `idiv` faults). The port keeps the original's stack pointer, so those
  frames are where the original's are (under the emulator's layout of the arguments).
- **The original's bugs**: CPP-01 to CPP-14 (CPP-14 found 2026-10-25) in
  `docs/MUTOS_ORIGINAL_BUGS.md`, each with
  a trigger run under the emulator - among them a miscompiled octal character constant
  in `#if` (CPP-01, the compiler reused a register), eight `-I` options switching `-P`
  off (CPP-03), actuals over 512 bytes running over `subst()`'s frame (CPP-05,
  reproduced: the frame is in the image), a comment's linefeeds in a macro call written
  twice (CPP-10).

### What the binary does differently from v7 (read 2026-10-22)

A name is significant to 128 characters (v7: 8) and may contain `$`; `mutos` is the
only predefined name; the symbol table has 1000 entries, the string space 32000 bytes;
"missing endif" at the end of the input; a macro call across lines keeps the output's
line count (its actuals' linefeeds come back with the expansion); an escaped linefeed
in a `#define` writes a linefeed; `#line N "name"` takes the file name; no expansion
inside `<...>` of an `#include`; `#undef` of an unknown name enters nothing; comments in
`#if` lines removed under `-C` too; `tobinary()` reads a-f right. Per function:
`tests/realbin/cppmap.txt`.

### Auxiliary deliverables

- `man/mutos_cc.1` — the manual page, which describes `cpp` among the passes
  (since 2026-12-06, "The manual pages"; the old page of its own retired).
- `src/mutos_cpp/README.md` — the original's behaviour, the port, its refusals.
- `tests/mutos_cpp/run_goldens.sh` — batch golden-diff test runner.
- `tests/realbin/`: `cppmap.txt`, `cppdis.py`, `cpptables.py`, `cppcmp.py`,
  `cppfuzz.py` (its `README.md`).

---

## Milestone 4 — `mutos_cc`/`mutos_c0`/`mutos_c1` (C compiler)

**Status: the driver and the two compiler passes are ports of the originals.**
`mutos_c1` (since 2026-10-13), `mutos_c0` (since 2026-10-18) and the driver `mutos_cc`
(since 2026-10-24, `docs/TOOLCHAIN_PLAN.md`, step 3) are ports of the original `c1`,
`c0` and `cc`, read from their binaries and checked against the originals running
under an 8086 emulator. Every golden of `tests/mutos_cc` is reproduced at every stage
(`.i`, `.1`, `.2`, `.s`, messages and exit status): the 62-file construct corpus,
the nine real kernel files of `11_kernel/` and the 61 `fltprobe/` probes of fourteen
rounds - 132 files, `fltprobe/p19_open3` up to the real compiler's own invalid
output -, and since the driver also through `mutos_cc` itself. `mutos_c2` followed
(Milestone 5, 2026-10-25). `src/mutos_cc/README.md` describes the three ports; the records of the
hand-written `mutos_c0`/`mutos_c1` before them are in
[`docs/history/status_m4_compiler.md`](docs/history/status_m4_compiler.md). Since 2026-11-08
`mutos_cc` takes `-F`, `-H` and `-1` and passes them on, and `mutos_c1` holds rules: the
corrections C1-01, C1-02, C1-03, C1-06 ("Step F1") and L-01, L-03, L-04, L-05, L-11 ("Step
F3b", part 2) in the corrected mode, V30-SHIFT and V30-IMUL under `-1` ("Step V2", "Step V3");
since step F5 (2026-12-03) the corrected mode is the default, and with `-H` or
`MUTOS_MODE=original` every output is the original's ("The corrected mode and `-1`" below).

### `mutos_cc` is the port of the real `cc` (verified 2026-10-24)

`mutos_cc` is the original MUTOS 1700 `cc` - v7's `cc.c` with the MUTOS deltas -,
every function read from the stripped binary beside `v7/cc/cc.c`
(`tests/realbin/ccmap.txt`), running on an image of the original's 64K segment. The
original's behaviour, the image, the paths and what the port refuses:
`src/mutos_cc/README.md`, "The port of the real `cc`"; how it went:
`docs/devlog/originals_and_ports.md`, "The port of `cc`".

- **Sources** (`src/mutos_cc/ccport/`): `cc.h` (the image, the binary's addresses),
  `cc.c` (`cc.o`'s ten functions), `cclib.c` (the machine: the image's initial
  state with `main()`'s frame, libc.a's printf, `strcpy()`, `strcat()`, `malloc()`
  and `mktemp()` on the image, the system calls and the passes on the host, the
  paths, the refusals), `ccdata.c` (the binary's text and data, generated by
  `tests/realbin/cctables.py --c`), `main.c`. Zero warnings under `-std=c11 -Wall
  -Wextra -Wpedantic`.
- **Against the traced original** (`tests/realbin/cccmp.py`; the port's passes are
  `tests/realbin/ccstub.c`, which logs its arguments and leaves the files the pass
  would write): the passes run with their MUTOS paths and arguments, stdout and
  stderr before, between and after them, the exit status, the files left in the
  directory and the root's `tmp/` - `cases`, 177 command lines (every option,
  `-o` in its forms, sources, objects, libraries, the limits and overruns,
  passes that fail or are killed): 175 the same, 2 refused (CC-01, a pointer
  past the break); `run`, the construct corpus with the emulated original passes
  run in both: 124/124 the same.
- **Whole programs**: `cccmp.py programs`, the port with the ported passes against
  the original chain (`cc x.c`, `cc -O -o x x.c` on the construct corpus): 124/124
  the same `a.out` and messages; `cccmp.py goldens`, the ported chain against the
  real-hardware goldens: `cc -S` 132/132 (`c1`'s messages and exit status
  included, `p19_open3` refused as `invalid_goldens.txt` says), `cc -P` 132/132,
  `cc -O -S` 9/9 (with the original `c2`; since 2026-10-25 with `mutos_c2`, the same -
  Milestone 5). `make test`'s
  `tests/mutos_cc/check_driver.py` (no emulator): `cc -S` 131/131 and 1 refused,
  `cc -P` 132/132, `cc -o` on the construct corpus 62/62. The corpus's
  `Makefile.mutos` files with the host's `make` and the root's tools (re-run
  2026-10-25): all thirteen - the eleven categories', `11_kernel`'s and `fltprobe`'s -,
  527 of their 528 `.s`, `.i`, `.1` and `.2` files the golden; the one that is not,
  `fltprobe/p19_open3.s`, `mutos_c1` refuses as `invalid_goldens.txt` says.
  `fltprobe`'s runs with `make -i`: its ten probes in `c1_errors.txt` end with `c1`'s
  messages and exit status 1, as on the hardware (on 2026-10-24 the twelve others were
  run).
- **Differential fuzzing** (`tests/realbin/ccfuzz.py`, the passes traced): 6,000
  cases - 1,000 with seed 1 (985 the same, 15 refused) and 5,000 with seed 2 (4,949
  the same, 51 refused) -, no difference; every refusal is CC-01. An ASan/UBSan
  build: the cases, `run` and 2,000 more fuzz cases (seed 5: 1,981 the same, 19
  refused) - no report, no difference. Thirteen mutants of the port, one small
  fault each: every one that can change what `cc` does is found by the cases or
  the fuzzing; the four that are not cannot (`tests/realbin/README.md`).
  `make check-realbin` runs `cases`, `run`, `programs`, `goldens` and 1,000 fuzz
  cases (seed 1).
- **Paths**: what the original names by an absolute path of the MUTOS file system -
  its passes, the startup files, `/tmp/ctm...` - is looked up under the MUTOS root,
  and given to the passes as the host path under it; the command line's names are
  the host's (decision 4), also inside a name `cc` builds (`-B`'s prefix): the image
  marks every byte from the command line. The passes run as host processes with
  `MUTOS_ROOT` set to `cc`'s root.
- **Refused on purpose** (exit status 2, a message ending in "refused"): libc.a's
  data and buffers (about 150 `-P`: CC-02), memory past the break (CC-01's broken
  `malloc()` list), a heap that reaches `main()`'s frame, arguments longer than
  about 32K.
- **The original's bugs**: CC-01 to CC-06 in `docs/MUTOS_ORIGINAL_BUGS.md`, each
  with a trigger run under the emulator but CC-06 (no visible effect) - a source
  path of 50 characters or more runs past `ts[]` or its `malloc()` block (CC-01),
  more than 100 `-P` run over `main()`'s `pv` (CC-02), a long `-K` over the passes'
  paths (CC-03), a long `-B` prefix into the next path (CC-04), `-o` before an
  option without an object after it (CC-05).

### What the binary does differently from v7 (read 2026-10-24)

`-a` writes "Executing ..." before each pass (the messages the traces had seen in
the data); `-K<n>` gives `c1` its option `s<n>` (`kopt[]`, appended without a
check); `-f` swaps in `/lib/c0f`, `/lib/c1f`, `/bin/asf` and adds `-lf` (no
`fcrt0.o`, no `-lfpsim`); `-o` with a `.c` or `.o` name, or one starting with `-`,
reads it again as an input, and the next object's name without suffix and
directory becomes the output's (v7: "Would overwrite"); one
`mktemp("/tmp/ctm0XXXXXX")`; `as -gC` (v7: `-u`); a failed `c0` unlinks `tmp4`, a
failed `c1` `tmp1` and `tmp2`, no `cunlink()` before `as`; `ld -X pref [-o out]
files [-l2 | [-lf] -lc]`. The option switch is hashed (`c % 5`, then `c / 5`).

### Verified 2026-10-20

- **`make test`** (`tests/mutos_cc/run_goldens.sh`): 121 files byte-exact at all
  four stages - the 62-file corpus, all nine `11_kernel` files and 50 `fltprobe`
  files -, `fltprobe/p19_open3` in category 8 (the first 228 lines, then refused
  where the original prints bytes past `regname[]`), ten `fltprobe` files in
  category 9 with all of the real `c1`'s messages (`p21_fltexp` 2, `p28_fltstk` 12,
  `p37_fltstk3` 17, `p41_fltstk4` 23, `p45_fltstk5` 23, `p49_fltstk6` 26,
  `p52_fltinf8` 22, `p53_fltstk7` 5, `p56_fltinf9` 18, `p57_fltstk8` 18);
  categories 2 to 7 and 10 empty, 0 mismatches.
- **`make check-realbin`**: the real `cpp`, `c0`, `c1` and `as` against the goldens -
  137/137 `.i`, 132/132 `.1`/`.2`, 132/132 `.s` (with the messages of
  `c1_errors.txt`), 75 of the 76 `.o` (the 76th, `mch_insw_outsw`, as expected); 160
  of the 496 `c1` code-table rows used; `c1_tables.txt`, `c1tab.c` and `c0data.c`
  current; `mutos_c1` at depths 2, 3 and 4 identical on 131 of 132 files,
  `p19_open3` refused as specified; `c1fuzz.py` (200 programs, seed 1): 175 the
  same, none different, 20 refused by the port on purpose, 4 rejected by the real
  `c0`, 1 on which the original does not finish (refused by the port); `mutos_c0` on
  all 137 `.i` inputs identical to the original; `c0fuzz.py` (200 programs, seed 1,
  plain and mutated): none different - 198 and 195 the same, the rest refused by the
  port or not finished by the original, as specified. New with step 0 of the plan:
  **the original `cc`, traced** (`tests/realbin/cctrace.py goldens`), running the
  original passes from inside each corpus directory as on the hardware - `cc -S`
  132/132 `.s` goldens, with exactly the messages of `c1_errors.txt` and the round
  logs and exit status 1 where `c1` printed any, none and 0 elsewhere; `cc -P` 132/132
  `.i` goldens, `cpp` the only pass; `cc -O -S` on `11_kernel` 9/9 the
  `kernel_opt/` sources, `c2` the last pass.
- **`make check-libcatof`**: `mutos_c1`'s constant texts against `libc.a`'s own
  `ecvt(atof())` - 5,630 literals compared, 0 differ; float initializers through
  `fstsp` - 5,649 compared, 0 differ (the `mutos_as` half: Milestone 2).

### `mutos_c0` is the port of the real `c0` (verified 2026-10-18)

`docs/C0_PORT_PLAN.md` is done: `mutos_c0` is built from
`src/mutos_cc/c0port/` - the original `c0`'s 73 functions decompiled from
the binary with v7's `c00.c`..`c04.c` as the skeleton
(`tests/realbin/c0map.txt`: 60 as v7's, 12 with local MUTOS deltas,
`werror()` new), running on an image of the original's 64K data segment
whose initialized part is generated from the binary (`c0data.c`,
`c0tables.py --c`). The from-scratch front end (`c0_lex.c`, `c0_diag.c`,
`c0_outcode.c`, `c0_sym.c`, `c0_parser.c`, `c0_main.c`, their headers and
`mutos_cc.h`, 8,189 lines) is deleted. The port was written in the session
of 2026-10-14 and left uncommitted, its plan already saying "done"; the
session of 2026-10-18 built it in, checked it, corrected the emulator and switched.
Verified 2026-10-18, with the final build:

- **`make test`**: 121 files byte-exact at all four stages - the 62-file
  corpus, 50 `fltprobe` files and all nine `11_kernel` files (`02_prim`
  to `09_amx` end-to-end for the first time) -, `p19_open3` in category
  8 (228 lines), ten files in category 9 with all of the real `c1`'s
  messages; category 3 (now "`mutos_c0`: refused"; any other failure of
  `mutos_c0` counts as a mismatch, since the real `c0` wrote every
  golden) and category 10 empty; 0 mismatches. `mutos_as` 76/76, 131/131
  compiler goldens assemble (`p19_open3` refused as listed), `mutos_cpp`
  5/5.
- **`make check-realbin`** (with the new `c0` steps): the real `cpp`,
  `c0`, `c1`, `as` against the goldens as before (137/137, 132/132,
  132/132, 75 of 76); `mutos_c1` at depths 2, 3 and 4 131/132 identical,
  `p19_open3` refused as specified, its 200-program fuzz run without a
  difference; `c0data.c` current; `mutos_c0` on all 137 `.i` goldens
  identical to the original - `.1`, `.2`, messages, exit status -; its two
  200-program fuzz runs without a difference.
- **Differential fuzzing** of `mutos_c0` against the emulated original
  (`tests/realbin/c0fuzz.py`, final build and emulator): 5,800 programs
  - 2,000 of its own declaration-heavy generator (seed 21), 2,000 of them
  mutated at the token level (seed 22), 600 each of `c1fuzz.py`'s and
  `fuzz_c.py`'s generators (seeds 23, 24) and 600 of `c1fuzz.py`'s
  mutated (seed 25) - 5,723 identical (`.1`, `.2`, messages and exit
  status), **none different**, 22 refused by the port, each checked
  against what the original wrote up to there (12 a member redeclared in
  a structure's list, C0-04; 10 a `goto` after a syntax error, C0-06),
  and 55 on which the original does not finish, all refused by the port
  (33 reading past the end of the file, C0-02; 22 an initialized array
  of zero-length elements, C0-03). Earlier in that session, with the
  emulator's shifts fixed but not yet its division, 11,800 more programs
  (seeds 100 to 500, 9 and 10: 10,000 of its own generator, 1,200 of
  `c1fuzz.py`'s, 600 of `fuzz_c.py`'s, 5,600 of all of them mutated) and
  1,000 through an ASan/UBSan build - no difference either.
- **ASan/UBSan** build of the port: no report on the 137 goldens nor on
  1,000 fuzz programs (seeds 31 and 32, half of them mutated: 976
  identical, 7 refused, 17 on which the original does not finish).
- **The emulator was an 80386.** Unicorn masks a shift count to CL's
  low five bits and lets a signed quotient of -32768 through; the 8086
  and the V30 do neither (the AP-186 note; the V20/V30 manual: "temp <-
  CL, while temp != 0", the most negative quotient -32,767). So the
  emulated `c0` folded `1 << 40` to 256 (the hardware: 0) and `-32768 /
  1` to -32768 (the hardware: a divide error). `tests/realbin/mutosemu.py`
  now does the 8086's shift and the 8086's divide error itself (hooks on
  those instructions that can reach the cases); the real binaries give
  every golden as before, `mutos_c1` is unchanged at every depth. The
  first port's refusal of large shift counts - which rested on the
  emulator - is gone (`c0port/c01.c` shifts as the 8086, as
  `c1port/c1.h` did); `-32768 / 1` and `% 1` are refused by both ports.
- **The originals' bugs**: `docs/MUTOS_ORIGINAL_BUGS.md` has C0-02 to
  C0-12 (new, each with a minimal trigger run under the emulator) and
  C0-01 extended to `-32768 / 1` - now eleven in `c1`, seven in `libc.a`,
  three in `as`, twelve in `c0`. Among them: a structure with enough
  alignment holes overruns `strdec()`'s member list and frame (the
  original ends in `main()`'s "Arg count"), input bytes 0200..0377 index
  `ctab[]` past its end (0200 acts as `+`, from 0250 on as EOFC), and
  whether a redefined enum tag is reported depends on its storage class.
- **`tests/mutos_cc/fuzz/fuzz_c.py`** accepts the port's refusals (exit
  status 2) and counts a `mutos_c0` rejection of a program the real `c0`
  accepts as BAD; `make fuzz` (500 programs against the real `c0` and
  `c1`): 499 correct, 1 wrong exactly as the real compiler, 0 WRONG, 0
  BAD. `c1fuzz.py --gen lconst` (300) without a difference; its real `c0`
  now stops on a `-32768 / 1` it folds, as the 8086 does.
- **`dump_temp.py`**: every one of the 264 golden `.1`/`.2` files decodes;
  its comments point to the port. The man pages `mutos_c0.1` (rewritten)
  and `mutos_c1.1` (its description of `c1_gen.c` replaced by the port's)
  describe the ports.

### `mutos_c1` is the port of the real `c1` (verified 2026-10-14)

`docs/C1_PORT_PLAN.md`'s steps A to E are done: `mutos_c1` is built from
`src/mutos_cc/c1port/` - the original `c1`'s 67 functions decompiled from
the binary with v7's `c10.c`..`c12.c` as the skeleton (each function's
text offset and its changes against v7 in `tests/realbin/c1map.txt`), its
code tables and op data generated from the binary (`c1tab.c`,
`c1tables.py --c`), and the `libc.a` routines its output passes through
re-enacted as the binary has them (`c1lib.c`). `c1_gen.c` (15,143 lines),
`c1_main.c` and `c1_stream.c` are deleted. Verified 2026-10-14:

- **`make test`**: 113 files byte-exact at all four stages (62/62 corpus,
  50 `fltprobe` files - round 14's `p54_long10` and `p55_elem11` among
  them - and `11_kernel/01_delay`), `p19_open3` in category 8 (now 228
  lines: the port writes the statement's valid start and refuses at the
  register name outside `regname[]`), ten files in category 9 with all of
  the real compiler's `c1` messages and exit status 1 (`p56_fltinf9` and
  `p57_fltstk8` new, eighteen messages each, from `round14.log` into
  `c1_errors.txt`), and a new category 10: `mutos_c1` alone, from the
  `.1`/`.2` goldens of a file `mutos_c0` refuses - all eight other
  `11_kernel` files byte-exact; 0 mismatches. `mutos_as` 76/76, 131/131
  compiler goldens assemble (`p19_open3` refused as listed), `mutos_cpp`
  5/5.
- **`make check-realbin`** (now with the port): on all 132 golden
  `.1`/`.2` pairs, depth 2 (the trees as read and after `optim()`), depth
  3 (the `.s` with all of the original's traces on) and depth 4 (the
  `.s`, the messages and the exit status) identical on 131, `p19_open3`
  refused after 228 identical lines as `invalid_goldens.txt` specifies;
  then a 200-program fuzz run at depth 4.
- **Differential fuzzing** against the emulated original
  (`tests/realbin/c1fuzz.py`, depth 4, with the final build, run
  2026-10-14): 6,000 programs of its own generator (seeds 1 to 6: char
  to double, pointers, a structure with bit-fields, register variables,
  calls, switches) - 5,151 identical, **none different**, 694 refused by
  the port on purpose, each refusal checked against the original (634 the
  register "after" AX, `p19_open3`'s case; 22 `ltof` of 0; 20
  `xlongrel()`; 17 a long constant shift; 1 `regname[8]`), 16 where the
  original does not finish and the port refused, 139 the real `c0`
  rejects (the generator's own errors); 1,500 programs of `fuzz_c.py`'s
  generator - all identical; 1,000 of long constant arithmetic (`--gen
  lconst`) - 929 identical, the rest rejected by the real `c0` (its own
  divide checks).
- **ASan/UBSan** builds of the port: no report on any golden at any depth
  nor on 500 more fuzz programs (seed 7: 426 identical, 59 refused as
  above, none different).
- **Found by the fuzzer and fixed in the port**: `libc.a`'s `aldiv`,
  through which `lconst()` folds a long constant `/`, is not C's division
  - its short path divides by the low word alone when the high word is 0
  and the low word positive or 1 and the low word negative, its long path
  does sixteen shift-and-subtract steps and clears the quotient's high
  word (`0x7fffffffL / 0177777` is -65535); `alrem`'s long path is the
  same sixteen steps. Both re-enacted on 16-bit words; a generator for
  long constants at those edges (`--gen lconst`) found the old port
  different on 232 of 300 programs, the new one on none.
- **Refused on purpose** (exit status 2, everything before written; the
  fuzzer checks that the original wrote the same up to there, or did not
  finish): a register name outside `regname[]`, a long constant shifted
  by a count whose tested word is 0 (`lconst()` jumps into an
  instruction), `xlongrel()` reading past `lrtab[]`, `ltof` of 0, `dtoi`
  and `ftol` overflows and `dtoi` from 2\*\*15.
- **`tests/mutos_cc/fuzz/fuzz_c.py`**: its default oracle is now the
  emulated original - `mutos_c0`'s `.1`/`.2` and `mutos_c1`'s `.s`,
  messages and exit status must be the real `c0`'s and `c1`'s byte for
  byte -, `x86sim.py` stays the semantic check, and now models the
  8086's flags as the 8086 sets them (the port branches on the flags of
  `add`, `sar`, `test`, ..., which `c1_gen.c` never did); same results on
  every golden as before. 5,000 programs (seeds 1 to 4, with and without
  arrays and file scope): 4,957 correct, 0 WRONG, 0 BAD, 43 wrong or not
  checkable exactly as the real compiler's own code (next item).
- **The real `c1` miscompiles** some expressions, and `mutos_c1` with it
  (counted apart by `fuzz_c.py`, not a failure - about 0.9% of its
  programs): its code tables keep PDP-11 assumptions where the 8086
  differs. On the PDP-11 `com` and `mov` set the condition codes, on the
  8086 `not` and `mov` set no flags - so `s = (~a[k][j] || n++);` is
  `not di` / `bne`, branching on the flags of the `add` before it (`n++`
  is lost), and `y = (!y >= 0);` branches after a `mov`; `(u = 4, x) * 0`
  drops the assignment (v7's own `acommute()` returns the 0 of `e * 0`
  or `e & 0` without looking for side effects). `x86sim.py` finds these
  because it models `not` and `mov` as leaving the flags alone.
- **`mutos_c0` fixed** (found by the same oracle in 14 of the first 4,000
  programs): it folded `!c`, `c1 && c2` and `c1 || c2` of constants;
  v7's `fold()` has no EXCLA, LOGAND or LOGOR, and the real `c0` writes
  `CON 1 / EXCLA` for `!(12 >> 3)`. Now it does too; `make test`
  unchanged, the 5,000 programs above have no `c0` difference.
- **The originals' bugs in one place**: `docs/MUTOS_ORIGINAL_BUGS.md`
  (new, kept current by `CLAUDE.md`'s Workflow Guideline 9) lists every
  bug found so far in `c0`, `c1`, `as` and `libc.a` - eleven in `c1`,
  seven in `libc.a`, three in `as`, one in `c0`, none known in `cpp` or
  `ld` - with trigger, mechanism, evidence, what this project's tools do
  with it, and a fix idea. Found while writing it: the original `c1`
  cannot fold a long constant `>>` at all (`0x12345678L >> 4` crashes
  it - C1-07), and `libc.a`'s `itod` makes `double d = 1001;`
  `1.00100001525902189e+03` (L-01).
- Constructs `c1_gen.c` refused that `mutos_c0` accepts - an int divided
  by a constant, `++`/`--` and compound assignment on a global, a member
  of a file-scope struct, a call's value tested - now compile through
  `mutos_c0` and `mutos_c1` exactly as through the real `c0` and `c1`
  (checked under the emulator); the remaining refusals are `mutos_c0`'s.

### The original binaries: an emulated oracle, `c1`'s tables (verified 2026-10-12, re-run 2026-10-20)

The original `as`, `c0`, `c1`, `c2`, `cc`, `cpp` and `ld` came from the
hardware (commit `8ae4e58`; since 2026-10-25 in `mutos/mutos_bin/`, until then
`mutos_bin/` - see its `README.md`). They run on
the modern host under an 8086 emulator - `tests/realbin/` (`make
check-realbin`, needs the Python module `unicorn`, not part of `make
test`) - and give the project's goldens back:

- **real `cpp`: 137/137** `.i` goldens (`tests/mutos_cc` and
  `tests/mutos_cpp/c`); **real `c0`: 132/132** `.1`/`.2` goldens;
- **real `c1`: 132/132** `.s` goldens, with exactly the messages of
  `c1_errors.txt` and of `round14.log` (`p56`, `p57`) and exit status 1
  where it printed any; `p19_open3`'s invalid lines included;
- **real `as`: 75/76** `.o` goldens - the 76th, `kernel_opt/
  mch_insw_outsw`, is not the real `as`'s output for its source: the real
  `as` does not know `insw`/`outsw` and assembles each as an undefined
  external word, silently; the golden is the real `mch.o` (see Milestone
  2's table).

Reading the stripped `c1` (`tests/realbin/c1map.txt`, `c1dis.py`): it is
v7's `c1` ported to the 8086 - 67 functions in v7's source order (v7's
62 without `oddreg`/`psoct`, plus seven new), v7's data structures, and
code tables in v7's own `cvopt` encoding with MUTOS assembler text:
`regtab`, `efftab`, `cctab`, `sptab`, 496 rows and 292 templates, read
back into v7's `table.s` notation in `tests/realbin/c1_tables.txt`. The
goldens use 160 of the 496 rows (`check_real.py coverage`). Compared with
v7 so far: ten functions do what v7's do (`reorder`, `sreorder`, ...),
seven have small local changes (`main`, `match`, `degree`, `dcalc`,
`delay`, `acommute`, `optim`), twelve are rewritten for the 8086 and the
floating-point runtime (`rcexpr`, `cexpr`, `comarg`, `doinit`, ...),
seven are new; the other 31 are placed, not compared yet. The real `c1`'s own debug traces (options `a`, `b`, `c`,
`d`, `r`) show its trees before and after `optim()` and every
`rcexpr`/`cexpr` call; option `s<n>` is the `chkstk` frame threshold.
Full findings: `docs/devlog/originals_and_ports.md`'s "The original binaries".

**Since step 0 of the plan (2026-10-20)** the emulator fakes `fork`/`exece`/`wait`
and serves `stat`/`fstat`, `link`, `chmod` and `umask`, so the original `cc` and `ld`
run too: `tests/realbin/cctrace.py` traces `cc` - each pass's path and arguments, the
messages, the exit status - or, with `--run`, runs the whole original chain; through
it `cc -S` gives the 132 `.s` goldens (with `c1`'s messages and exit status as the
hardware's transcripts have them), `cc -P` the 132 `.i` goldens, `cc -O -S` the nine
`kernel_opt/` sources. The original `ld`'s output against `mutos_ld`'s: Milestone 1.
Findings: `docs/devlog/originals_and_ports.md`, "Step 0 of the plan".

**Decision (2026-10-12): `mutos_c1` becomes a port of the real `c1`**
(v7's sources, the binary's deltas, the binary's tables generated, not
typed), built beside `c1_gen.c` and checked against the emulated
original at four depths - see `docs/C1_PORT_PLAN.md`. Round 14 is left
to the port.

**`make test` at that commit failed, on round 14 only** (the four
round-14 goldens in the tree, `c1_gen.c` refusing `p54_long10`,
`p55_elem11` and `p57_fltstk8` and differing on `p56_fltinf9`) - until
the port, see the section above.

### Real-hardware finding: the real `as` on `p19_open3.s` (2026-10-07)

The real assembler refuses the real compiler's invalid lines too. On
MUTOS, `as -o p19.o p19_open3.s` prints `***ERROR*** syntax error, line
229` four times and `***ERROR*** syntax error, line 231` twice, then
`p19_open3.s: 3 errors.`, exits with status 2 and leaves a 0-byte `p19.o`
(`tests/mutos_cc/fltprobe/p19_as.log`). No MUTOS 1700 binary can contain
that code. `mutos_as`'s refusal of the same two lines ("could not classify
operands", exit status 1, no object) and `p19_open3`'s place in
`invalid_goldens.txt` are confirmed; nothing in the code changes. The
real exit statuses are 2 for syntax errors and 4 for the floating overflow
abort; `mutos_as` exits with 1 for both, a documented difference that no
test depends on. A first attempt, run with `> p19_as.log 2>&1`,
left the log empty, even the `echo` appended after it, and that is
unexplained (the disk was not full). The transcript was copied from the
screen.

### Next up

The order of [`docs/TOOLCHAIN_PLAN.md`](docs/TOOLCHAIN_PLAN.md), section 3 (decided
2026-10-20), and after step 9 its section 7.5 (decided 2026-11-08):

0. ~~**Infrastructure**~~ - **done 2026-10-20**: `tests/realbin/mutosemu.py` fakes
   `fork`/`exece`/`wait` and serves `stat`/`fstat`, `chmod`, `umask` and `link`;
   `tests/realbin/cctrace.py` traces the original `cc` (the goldens through it: see
   "The original binaries" above); `mutos_root/` is built by `make`
   (`scripts/mutos_root.sh`), `src/h/mutos_root.h` is the lookup, every Makefile
   passes its default; a `.gitignore` for `mutos_root/` and the build products;
   `mutos_as` accepts `-g`/`-C`. Checked by `tests/mutos_root/check_root.py` (`make
   test`) and `make check-realbin`.
1. ~~**Port of `cpp`**~~ - **done 2026-10-22** (Milestone 3): `mutos_cpp` is the
   original `cpp`, read from its binary - the `# N "file"` lines, `/usr/include` under
   the root, the original's behaviour where the re-implementation simplified, its bugs
   (CPP-01 to CPP-13; CPP-14 found 2026-10-25). Checked by `tests/realbin/cppcmp.py` and
   `cppfuzz.py`.
2. ~~**Port of `ld`**~~ - **done 2026-10-22** (Milestone 1): `mutos_ld` is the
   original `ld`, read from its binary - `-l` under the root, the six bytes of
   "jmp $", the byte-shifted relocations, its bugs (LD-01 to LD-08); `-r`/`-d` kept as
   an extension. Checked by `tests/realbin/ldcmp.py` and `ldfuzz.py` (the emulated
   original in place of the missing `myhello`/`idhello` goldens) and
   `tests/mutos_ld/check_rflag.py`.
3. ~~**The `mutos_cc` driver**~~ - **done 2026-10-24**: `mutos_cc` is the original
   `cc`, read from its binary - `-a`, `-K`, `-f`, the new `-o`, `as -gC`, the
   passes and the startup file under the root, its bugs (CC-01 to CC-06); `-P` stops
   after `cpp`, with or without `-S`. Checked by `tests/realbin/cccmp.py` and
   `ccfuzz.py` against the traced original, and in `make test` by
   `tests/mutos_cc/check_driver.py`. `mutos_as`'s summary line is written only with
   `-v` since (Milestone 2).
4. ~~**Port of `c2`**~~ - **done 2026-10-25** (Milestone 5): `mutos_c2` is the
   original `c2`, read from its binary, 8086 only - v7's `c2` rewritten for the 8086
   with its new passes, libc.a's stdio on the image, its bugs (C2-01 to C2-07). Checked
   by `tests/realbin/c2cmp.py` and `c2fuzz.py` against the emulated original, and in
   `make test` by `tests/mutos_cc/check_driver.py` (`cc -O -S` against `kernel_opt/`).
   Every pass `mutos_cc` runs is a port of the original now.
5. ~~**`mutos_as`**~~ - **done 2026-10-25** (Milestone 2): `-C` (found to be a real
   switch of the original) and `-1` for the 80186 instructions; the differential
   comparator `tests/realbin/ascmp.py` and the fuzzer `asfuzz.py` against the emulated
   original; the compiler's output is assembled to the same object in every case
   the original accepts; the forms the fuzzer showed that matter for hand-written
   assembler are fixed, the rest measured and listed. The decision on a port is the project owner's - see
   "Step 5 of the plan" in Milestone 2 for the measurements and a recommendation.
6. ~~**Ports of `ar` and `ranlib`**, `bin/` in the root for the new tools~~ - **done
   2026-10-26** (Milestone 6): `mutos_ar` and `mutos_ranlib` are the originals, read from
   their binaries - none of the 38 functions differs from v7's in what it does; `ranlib`
   starts `$MUTOS_ROOT/bin/ar`, the root has `bin/ar` and `bin/ranlib`; their bugs (AR-01
   to AR-05, RL-01 to RL-07). Checked by `tests/realbin/arcmp.py`, `arfuzz.py`,
   `ranlibcmp.py` and `ranlibfuzz.py` against the emulated originals, and in `make test` by
   `tests/mutos_ar/check_libc.py` (`libc.a` rebuilt from its 167 objects).
7. ~~**Port of `make`**~~ (decided 2026-10-25 in place of the wrapper `mutos_make` of
   2026-10-20) - **done 2026-11-02** (Milestone 6): `mutos_make` is the original, read from
   its binary - 49 of its 50 functions are v7's, `yyparse()` is yacc's skeleton on tables
   taken from the binary; `bin/make` in the root; its bugs (MK-01 to MK-13). Checked by
   `tests/realbin/makecmp.py` and `makefuzz.py` against the emulated original, and in `make
   test` by `tests/mutos_make/check_corpus.py` (the thirteen `Makefile.mutos` of the
   corpus run through `mutos_make` and the ported tools: every golden).
8. ~~**Ports of `nm`, `size`, `strip`, `tsort`**, and `lorder`~~ - **done 2026-11-02**
   (Milestone 6): `mutos_nm`, `mutos_size`, `mutos_strip` and `mutos_tsort` are the
   originals, read from their binaries - all v7's functions, on the libc.a stdio that
   `src/h/mutos_stdio.h` models -, and `mutos_lorder` is the original shell script, run by
   the host's shell with the root's `bin/nm`; `bin/nm`, `bin/size`, `bin/strip`, `bin/tsort`
   and `bin/lorder` in the root; their bugs (SZ-01 to LO-03, 22 in all). Checked by
   `tests/realbin/utilcmp.py` and `utilfuzz.py` against the emulated originals, and in `make
   test` by `tests/mutos_binutils/check_tools.py` (an independent reading of the a.out headers
   and symbol tables, no emulator).
9. ~~**Ports of `ed` and `em`**~~ - **done 2026-11-02** (Milestone 6): `mutos_ed` is the
   original `ed` - v7's `ed.c` with two MUTOS changes, rebuilt byte for byte by the project's
   own `cc -O -s` -, `mutos_em` the original `em`'s line mode (the original `ed` with em's
   own `main()`, `commands()`, input reader, session log and commands; the screen mode
   refused); `bin/ed` and `bin/em` in the root; their bugs (ED-01 to ED-08, EM-01 to EM-13).
   Checked by `tests/realbin/edcmp.py` and `edfuzz.py` against the emulated originals, and in
   `make test` by `tests/mutos_ed/check_editors.py` (the MUTOS kernel's makefile through
   `mutos_make`: its targets that edit it with `ed`, its `mch` rule with `em` - the real
   `mch.s` and `mch.o`). **Next** (decided by the project owner 2026-11-08,
   `docs/TOOLCHAIN_PLAN.md`, section 7): stage F - the bugs of the originals corrected in
   a mode that becomes the default at the end, with a corrected copy of `libc.a` for the
   runtime bugs measured (the original archive stays) - and stage V - 80186/V30 code in
   `c1`/`c2` behind `-1`, three rules -, in the order F0 (shared infrastructure, no
   change to any output), F1, F2, F3, F3b, V1 to V4, F4, F5. Then `make
   install` and the manual pages. The decision on a port of `as` is still open.
   **F0 done 2026-11-08** ("The corrected mode and `-1`" below, `docs/RULES.md`): the
   switches `-F`/`-H`, `MUTOS_MODE` and `-1` reach the passes, the rule log, register
   and accounting checks, diagnostic hooks at C1-01, C1-02, C1-03, C1-06, LD-06 and
   LD-08 (real kernel code meets C1-03), `mutos_as`'s report of `-1`, longs in
   `fuzz_c.py`, the V30 forms and clocks in `x86sim.py`; every output unchanged.
   **F1 done 2026-11-08**: the four corrections of `c1`. **F2 done 2026-11-09** ("Step F2"
   below): the corrections of `ld`. **F3 done 2026-11-09** ("Step F3" below): the runtime
   of `libc.a` measured - `tests/libc_runtime/rtcheck.py`, L-01 to L-05 measured at
   run time, seven new bugs (L-08 to L-14). **F3b done 2026-11-11** ("Step F3b"
   below): the corrected copy of `libc.a` - the reconstructed sources, the
   copy, `ld`'s LIBC-F, the nine corrections, the copy of `arith.a`, checked
   by `rtcheck.py --copy`, `linkcheck.py` and a trigger program per
   correction (2026-11-09) -, and `c1` and `as` following the copy in the
   corrected mode: the rules L-01, L-03, L-04, L-05, L-11 of `c1` and L-05
   of `as` (2026-11-11). Its last check, the hardware's - a program
   linked with the copy by the original `ld`, the kit of
   `tests/libc_runtime/hwkit.py` -, **passed on the A7100 (NEC V30) 2026-11-14**
   ("Step F3b" below): F3b is closed. **V1 done 2026-11-14** ("Step V1" below):
   V30-PUSH, the first rule of `-1` - `c2` pushes a constant (`push *n.`, `push #...`)
   where the original loads a register to push it; `c2`'s rules directory and rule
   log (by function), `x86sim.py` runs `c2`'s output, `tests/rules/check_v30.py`
   (the same values with `-1` as without). **V2 done 2026-11-14** ("Step V2" below):
   V30-SHIFT - `c1` shifts a register by a constant from 3 to 15 (`sal r,*n.`) where
   the original loads CX; a shift in memory is left, since `c2` would count it a
   byte short; on the way `mutos_as`'s length of that form in pass 1 corrected
   (the labels after it were a byte low). **V3 done 2026-11-15** ("Step V3" below):
   V30-IMUL - `c1` multiplies by a constant with `imul ax,*n.` / `imul ax,#n` where
   the original loads CX, and `c2` counts that form's length when it makes a branch
   short; before it, `mutos_as` was made to refuse a short jump that does not reach
   (Milestone 2). The three rules of `-1` are done. **V4, the kit, 2026-11-15** ("Step V4"
   below): `tests/rules/v30kit.py` makes the kit for the check on the hardware - a probe of
   every 80186/V30 form the rules write, a program per rule as 8086 code and as V30 code, a
   timing program per rule, every line they print predicted -, and `docs/KERNEL_BUILD.md`,
   step 8, has the kernel with `-1`. **The kit's run on the A7100 (NEC V30 at 15 MHz),
   2026-11-21**: every value as predicted - each form, each program as 8086 code and as
   V30 code -; the gains measured, by user time: push 2.6%, shift 14.7%, imul 12.8%
   (the bus with its wait states explains them, but for `imul r,r,imm`, which is slower
   than the NEC manual says - `tests/rules/v30bus.py`). Since 2026-11-28 the kit sets its
   timing programs by the V30's clock, 15 MHz, not the 4.9152 MHz of the A7100's 8086.
   **The kernel built with `-1`, 2026-11-28** ("The kernel with `-1`" below; the guide
   `docs/KERNEL_BUILD_V30.md`, with `scripts/v30report.py --forms`): built on the owner's
   tree - 1,310 80186/V30 instructions in 58 sources, each a probed form, the text
   50,496 to 49,152 bytes -, booted on his A7100 and working (the drivers of the CF card,
   the console and the V24 line, the machine's `cc`, `fsck` clean afterwards), the kit
   of 2026-11-28 run under it with every value as predicted. **V4 is done.** **V4b, the timing kit, 2026-11-21** ("Step V4b"
   below), asked for by the owner to understand `imul`: `tests/rules/v30time.py` times
   each form of `-1`, and the 8086 code it replaces, alone. **Its run on the A7100,
   2026-11-21**: every value as predicted; on the owner's V30 `imul r,r,imm` takes 40
   clocks (44 with a negative product) with a byte as with a word - the NEC manual has
   28-34 for a byte -, a shift of a register by n 10 + n (7 + n), `mul` of a word 32-33
   (29-30). With these clocks the bus model gives all six timing programs of V4 as
   measured (`v30bus.py --measured`); V30-IMUL gains 8 clocks a product by a byte (15%),
   3.7 by a word (7%).
   **F4 done 2026-12-02** ("Step F4" below): the corrections the owner chose on
   2026-11-30 - group A, the bugs of `c1` that make wrong code without a message
   (C1-14, C1-15, C1-05, and C1-16 found with them), and group B, valid C that `c1`
   refuses (C1-09, C1-07, C1-11, C1-12 with C1-13, C1-04, C1-08) -, and the bugs of
   the original `c1` found on the way and corrected (C1-17, C1-19 to C1-24); C1-18
   listed. **AS done 2026-12-02** ("Step AS" below): `as` ported from its binary.
   **F4b done 2026-12-03** ("Step F4b" below): `-1` reduced to the 80186/V30's words
   and forms, its shift counts 0 to 31 and known in pass 1; the original `as`'s bugs
   AS-03 to AS-18 corrected in the corrected mode (AS-06 with AS-10), each a rule with
   its triggers, every source of the tree assembling with `-F` as without. **F5 done
   2026-12-03** ("Step F5" below): the corrected mode is what `cc`, `as` and `ld` do
   without a switch; every check against the goldens and the originals runs in the
   original mode itself; the kernel in the corrected mode has its guide
   (`docs/KERNEL_BUILD_CORRECTED.md`); **booted on the owner's A7100 on 2026-12-05** -
   it works, the original kernel but for the corrected `arith.a`. **`make install`
   done 2026-12-05** ("`make install`" below; `docs/TOOLCHAIN_PLAN.md`, decision 17).
   **The manual pages written 2026-12-06** ("The manual pages" below;
   `docs/TOOLCHAIN_PLAN.md`, section 8.4); the question they left, `bc` and
   `bnc`, decided 2026-12-13 ("`bc` and `bnc`: AS-20" below); step F6, the
   last corrections, done 2026-12-13 ("Step F6" below). Nothing further is
   planned.

With steps 0 to 9 done, the MUTOS kernel was built with the cross toolchain on
2026-11-07 - its original makefile unchanged, all 61 objects the real-hardware goldens,
the kernel the original build's byte for byte (above, "The MUTOS kernel, built with the
cross toolchain"; `docs/KERNEL_BUILD.md`).

Steps 6 to 9 are Milestone 6 (below), all four done; their originals are in
`mutos/mutos_bin/` since 2026-10-25, the order was proposed that day.

Smaller, not on the path: `tests/mutos_cc/fuzz/fuzz_c.py`'s generator still keeps
the limits it had for `c1_gen.c`'s sake (no constant divisor, no `x = y;`, simple
right operands, small frames); the ports refuse none of them, and
`tests/realbin/c1fuzz.py`'s generator covers those shapes against the original.

---

## Milestone 5 — Optimizer (`c2`) & NEC V30 (`-1`)

**Status: the optimizer is a port of the original `c2`, for the 8086** (since
2026-10-25, `docs/TOOLCHAIN_PLAN.md`, decision 7 and step 4); **the 80186/V30 half,
decided on 2026-11-08, has its three rules** - V30-PUSH in `c2` (step V1, 2026-11-14),
V30-SHIFT in `c1` (step V2, 2026-11-14) and V30-IMUL in `c1`, with a half in `c2` (step
V3, 2026-11-15) -, checked on the owner's A7100 with its NEC V30 (steps V4 and V4b,
2026-11-21: every value as predicted), and the kernel built with `-1` booted and
working there (step V4, 2026-11-28). **The milestone is done.** The rules: "The corrected mode and `-1`" below, "Step V1" to "Step
V4b", "The kernel with `-1`". `src/mutos_cc/README.md` ("The port of the real `c2`") describes the
port; how it went: `docs/devlog/originals_and_ports.md`, "The port of `c2`".

### `mutos_c2` is the port of the real `c2` (verified 2026-10-25)

`mutos_c2` is the original MUTOS 1700 `c2` - v7's `c2` with `c21.c`'s machine half
rewritten for the 8086 and the MUTOS assembler (`op dst,src`, `*n.` constants, the
short branches), and new passes: register renaming (`pushopt()`, `renback()`,
`renfwd()`), `mov`/`push` and `push`/`pop` pairs, index modes (`indexopt()`),
`simplify()`, short branches (`shortbr()`) - every function read from the stripped
binary beside `v7/cc/c20.c` and `c21.c` (`tests/realbin/c2map.txt`), running on an
image of the original's data segment.

- **Sources** (`src/mutos_cc/c2port/`): `c2.h` (the image, the binary's addresses,
  the 16-byte node), `c20.c` (`c20.o`'s functions), `c21.c` (`c21.o`'s, the new passes
  among them), `c2lib.c` (the machine: the image's initial state with crt0's words and
  the arguments, `sbrk()`, libc.a's stdio on the image - FILE structures and buffers
  at the original's addresses -, the system calls on the host, the refusals),
  `c2data.c` (the binary's initialized data, generated by `tests/realbin/c2tables.py
  --c`), `main.c`. Zero warnings under `-std=c11 -Wall -Wextra -Wpedantic`.
- **Real-hardware goldens**: the nine `11_kernel` `.s` goldens give
  `tests/mutos_as/kernel_opt/`'s optimized kernel sources byte for byte - `delay.s`,
  `prim.s`, `mem.s`, `pipe.s`, `nami.s`, `fio.s`, `v24.s`, `tty.s`, `amx.s` -, by
  themselves and through `mutos_cc -O -S` with every pass ported
  (`tests/mutos_cc/check_driver.py`, in `make test`: 9/9).
- **Against the emulated original** (`tests/realbin/c2cmp.py`; the output, the
  messages, the exit status): `goldens`, every `.s` golden three ways - `c2 in out`,
  `c2 - in out` (the statistics), `c2 <in >out` -: 396/396 the same; `cases`,
  66 hand-written cases (the command lines, the input's form, the line buffer's end,
  long tokens and operands over the fixed buffers, many chunks, a large function, the
  heap's end, label numbers, every bug): 59 the same, 6 where the original never ends
  and the port refuses (C2-01, C2-07), 1 refused (a directory as the input).
- **Differential fuzzing** (`tests/realbin/c2fuzz.py`), no difference: the real
  compiler's output for random programs, through the ported chain - `c1fuzz.py`'s,
  1,000 with seed 2 (886 the same, 114 the chain does not compile) and 100 with seed 1
  (92 the same, 8), `fuzz_c.py`'s, 500 with seed 2 and 100 with seed 1 (all the same)
  -; assembly made for `c2`'s passes, 2,000 with seed 2 (1,997 the same, 3 where the
  original never ends: C2-07) and 100 with seed 1 (99 the same, 1 C2-07); damaged input
  (`--mutate 0.5`), 500 with seed 3 (382 the same, 49 refused - memory past the break,
  C2-03 -, 50 where the original never ends: 24 C2-01, 26 a lookup in the overwritten
  opcode hash table, C2-03; 19 not compiled) and 100 with seed 1 (81 the same, 12
  refused, 5 where the original never ends, 2 not compiled). `make check-realbin` runs
  the four with seed 1. An ASan/UBSan build of the port over every golden and 2,400
  generated cases (seeds 11 to 13, plain and damaged): no report.
- **The whole chain**: `tests/realbin/cccmp.py` with `mutos_c2` in place of the
  emulated original: `programs` - the construct corpus, `cc x.c` and `cc -O -o x x.c`,
  against the original chain - 124/124 the same `a.out` and messages; `goldens` -
  every pass ported - `cc -S` 132/132, `cc -P` 132/132, `cc -O -S` 9/9.
- **Refused on purpose** (exit status 2, a message ending in "refused", after the
  original's output up to there): memory past the break (reached through pointers a
  long operand has written over the opcode hash table, C2-03), a system call after
  crt0's far pointer was changed, a heap that would reach the stack, and the
  original's two endless loops where the port sees them (C2-01, C2-07).
- **The original's bugs**: C2-01 to C2-07 in `docs/MUTOS_ORIGINAL_BUGS.md`, each with a
  trigger run under the emulator - `dest()`'s endless loop on a destination equal to a
  constant or empty (C2-01), "mov/push converted to push" never counted (C2-02), the
  operand buffers filled without a check (C2-03), a `test` without a comma removed
  (C2-04), `lea` into memory clearing a counter's byte (C2-05), a jump to an undefined
  label turning `br` into `beq` (C2-06), an empty line after a label taken for the
  list's head (C2-07). None needs input that `c1` writes.

### What the binary does differently from v7 (read 2026-10-25)

`getline()` drops an empty line after a line; `jmp` is read as `br`, the short `j`,
`je` .. `jae` as `br` and the conditional branches, `loop` is a branch; `ret` ends a
block as `br` does, `.bss` stops the deletion of unreachable code; a redirected
branch takes its new target's code; `findrand()` searches the constants too and
returns the register's number; `setcc()` and `reducelit()` are gone (`ccloc` only
ever cleared); `toofar()` measures branches in bytes from the instructions' text; the
statistics have four new counters ("mov/push converted to push", "pop/push converted
to mov", "ors -> tests", "long branches to short") and no "sob's added". The node has
two more bytes, the registers read and written (`regmask()`).

**80186/V30 code generation** in `mutos_c1` and `mutos_c2` was decided on 2026-11-08
(`docs/TOOLCHAIN_PLAN.md`, decision 15 and section 7.4; step F0 made
`-1` reach `c1` and `c2`, with their output unchanged, and `x86sim.py` run the three
forms; the first rule, V30-PUSH in `c2`, and the second, V30-SHIFT in `c1`, since
2026-11-14, the third, V30-IMUL in `c1` with a half in `c2`, since 2026-11-15: "The
corrected mode and `-1`" below, "Step V1" to "Step V3"): behind `-1`, the
name `mutos_as` has for the 80186/V30 instructions (section 4), three rules - a
constant pushed (`c2`), a shift by a constant count and a multiplication by a constant
(`c1`) -, and every assembly with `-1` reports the 80186/V30 instructions it produced
(decision 16). The target is the project owner's A7100 with a NEC V30 in place of its
8086. One design question was
settled ahead of it and stands: code built for the V30 must stay link-compatible
with the real, unmodified `libc.a`/`crt0.o` - no separate runtime is planned, so the
ABI-visible frame layout from Milestone 4's ABI research can never change for it.
Under that constraint, real NEC
µPD70116 (V30) timing data (NEC's V20/V30 manual, `docs/CPU_REFERENCE.md` - NEC calls
`ENTER`/`LEAVE` `PREPARE`/`DISPOSE`) shows the only layout-compatible use of
`PREPARE`/`DISPOSE` is an exact cycle-for-cycle tie against the discrete-instruction
prologue/epilogue, with a small code-size regression - so not those. `PUSHA`/`POPA`,
once listed as candidates, do not fit a compiled function's frame (they save eight
registers in their own order) and are left to hand-written assembler (2026-11-08). Full numbers and
derivation in `docs/devlog/m5_c2_v30.md`.

---

## Milestone 6 — `make`, `ar`, `ranlib` and the other MUTOS tools

**Status: steps 6 to 9 done - `mutos_ar` and `mutos_ranlib` (2026-10-26), `mutos_make`, `mutos_nm`,
`mutos_size`, `mutos_strip`, `mutos_tsort`, `mutos_ed` and `mutos_em` (2026-11-02) are ports of the
real `ar`, `ranlib`, `make`, `nm`, `size`, `strip`, `tsort`, `ed` and `em` (its line mode), and
`mutos_lorder` is the real shell script**
(`docs/TOOLCHAIN_PLAN.md`, decision 10, steps 6 to 9). **Decided 2026-10-25**: `make` is ported from its binary like every other tool - the
wrapper `mutos_make` around the host's `make`, planned on 2026-10-20, is dropped -, and
so are all the other binaries brought from the hardware that day: `ar`, `ranlib`,
`nm`, `size`, `strip`, `tsort`, the editors `ed` and `em`, and the shell script
`lorder`. The executables: `mutos_make`, `mutos_ar`, `mutos_ranlib`, `mutos_nm`,
`mutos_size`, `mutos_strip`, `mutos_tsort`, `mutos_lorder`, `mutos_ed`, `mutos_em`.

The material is in the tree since 2026-10-25 (decision 11): the binaries
(`mutos/mutos_bin/`, headers in its `README.md`), their manual pages, `make.1.d`
included (`mutos/mutos_man/`, German), the original headers (`mutos/mutos_include/`)
and v7's sources (`v7/make/`, `v7/ar/`, `v7/ranlib/`, `v7/nm/`, `v7/size/`,
`v7/strip/`, `v7/tsort/`, `v7/ed/`; their header copies are partly v7's, not MUTOS's;
`em` has no v7 source). Read so far (2026-10-25, from the binary's strings, not its
code): the original `make`'s built-in rules and macros are v7's `builtin[]`
(`v7/make/files.c`, `AS=as -`) string for string; `make.1.d` gives another default
suffix list than the binary has (v7's manual's). Since 2026-10-26 `ar` and `ranlib` run
under `tests/realbin/` (below), and since 2026-11-02 `make`, `nm`, `size`, `strip`, `tsort`, `ed`
and `em`. What the real `make` is known to do and not do on the hardware is in
`docs/devlog/m4_foundations.md`, "MUTOS 1700 host-tooling findings"; what the new
files showed in `docs/devlog/originals_and_ports.md`, "The originals of 2026-10-25".

### `mutos_ar` and `mutos_ranlib` are ports of the real `ar` and `ranlib` (verified 2026-10-26)

`mutos_ar` is the original MUTOS 1700 `ar` - v7's `ar.c` for the 8086 - and
`mutos_ranlib` the original `ranlib` - v7's `ranlib.c`, which is `nm`'s code with another
`main()` -, every function read from the stripped binary beside the v7 source
(`tests/realbin/armap.txt`, `ranlibmap.txt`; `ardis.py` and `ranlibdis.py` disassemble one
function by name). **None of the 33 functions of `ar.o` and the five of `ranlib.o`
differs from v7's in what it does**; what differs is the representation and the libc.a
underneath: the 26-byte archive header with its longs high word first, the 12-byte
`nlist`, 16-bit `int`s, signed `char`s, libc.a's `perror()` (41 messages), `mktemp()`,
`ctime()`, and stdio with twenty slots and its `isatty()` at the first output.

- **Sources**: `src/mutos_ar/` (`ar.h`, `ar.c` - the 33 functions in v7's order with the
  binary's text offsets -, `arlib.c` - what `ar` takes from libc.a and the MUTOS paths -,
  `ardata.c` - libc.a's `sys_errlist[]`, generated from the binary by `tests/realbin/
  artables.py --c` and checked by `--check-c` -, `README.md`) and `src/mutos_ranlib/`
  (`ranlib.c`, `README.md`). Each has a Makefile; the top-level `make all` builds both
  (`all: ld as cpp cc ar ranlib root`).
- **In the MUTOS root**: `bin/ar` and `bin/ranlib` as links into `src/`
  (`scripts/mutos_root.sh`, `tests/mutos_root/check_root.py`). `mutos_ranlib` runs
  `$MUTOS_ROOT/bin/ar` with `fork`/`execv` where the original goes through `/bin/sh -c`.
  The temporary files of `ar` are `/tmp/v*` under the root (`vXXXXX` in the current
  directory with the key `l`).
- **`libc.a`, rebuilt**: `tests/mutos_ar/check_libc.py` (in `make test`, no emulator)
  makes `libc.a` from its 167 objects with `mutos_ar rc` and `mutos_ranlib`: 72,178 bytes,
  the original archive byte for byte but for the three header fields of `__.SYMDEF` -
  its first member - that the tools write themselves: the date (the clock plus five
  seconds), the group (0, the original's 1) and the mode (0100644, the original's
  0100664); `t`, `x` and `p` list and extract its 167 objects as the original archive
  has them, and `ranlib` run twice, `ar d` and `ar rb` do what is expected of them.
  `ranlibcmp.py libc` does the rebuild with the emulated `ar` and `ranlib`: the same.
- **Against the emulated originals** (`tests/realbin/arcmp.py`, `ranlibcmp.py`; the
  messages, the exit status and both trees - names, bytes, modes - after every step, in two
  copies of a directory, `TZ=UTC`): `arcmp.py cases` 366 runs (one run is one `ar`
  command line) of 90 hand-written cases - every key and message, positions, `u`,
  `l`, names of every length, damaged and foreign archives, owners above 127, times to
  past 2038, files that change between commands -: 364 the same, 2 refused (an opened
  directory); `ranlibcmp.py cases` 146 runs of 57 cases - every message, every magic
  number, symbols of every type, cut tables, names of 14 characters, more than seventeen
  files that are no archives, the limits -: 139 the same, 6 refused, 1 where neither the
  original nor the port ends (a negative member size, RL-06).
- **Differential fuzzing** (`tests/realbin/arfuzz.py`, `ranlibfuzz.py`; random files and
  random objects, random commands, files that change between the steps), no difference:
  `ar`, 300 with seed 1 (all the same) and 1,500 with seed 2 (1,499 the same, 1 limits); damaged
  archives (`--mutate 0.12`), 300 with seed 1 (all the same) and 600 with seed 3 (598 the same, 2 limits);
  `ranlib`, 150 with seed 1 (all the same) and 400 with seed 2 (396 the same, 4 refused); damaged
  (`--mutate 0.15`), 150 with seed 1 (148 the same, 2 refused) and 400 with seed 3 (385 the same, 14 refused, 1 slow).
  `make check-realbin` runs the seed-1 runs.
- **Result classes** of the two comparators, besides *same*: *refused* (below), *orig-fails*
  (the original does not finish and the port refused), *endless* (neither finishes),
  **limits** (new: the port is stopped by the harness's 16 MB file-size limit - a damaged
  header that makes `ar` copy or print a member of a gigabyte -, by `SIGXFSZ` or by a short
  write that `ar` reports), **slow** (new: the original is stopped by the instruction budget
  on such a member while the port, on the host, finishes; what the original said by then is
  a prefix of the port's; one case re-run with a budget of three billion instructions gave
  the same output), and *DIFFERENT*. In both of the new classes what the original had
  written is a prefix of what the port wrote, or the other way round.
- **The emulator** (`tests/realbin/mutosemu.py`) learned what `ar` and `ranlib` need:
  `time()`/`ftime()`, the error number of a failed `write()` and `open()`, files without
  buffering, host file names as bytes, and a write at a file-size limit that is short
  (it returns the count; `EFBIG` only when nothing fits) - the fuzzing had found the
  last: a `write error: No such file or directory` where the original said `File too
  large` (10 of the first 600 damaged archives of seed 3, none after the fix). The next
  run found two more differences in the port, both now fixed and in the bug list: the
  `ENOTTY` the original's first output to a file or pipe leaves in `errno`, which
  `perror()` prints after a short write (`ar_out()`), and the 16-bit counter of short
  reads in `copyfil()` (AR-05).
- **Refused on purpose** (exit status 125, a last message line ending in "refused",
  `ar`'s temporary files removed first): `ar` - an opened directory (the original reads
  its entries as bytes), a file name past the host's limits, a time the host's calendar
  cannot give; `ranlib` - a directory as an argument, a seek to a negative offset, a symbol
  table that ends inside its first entry (the original uses its stack's old bytes), an
  `ar_name` with no 0 among its 42 bytes, a command line of 256 characters or more (the
  original smashes its frame, RL-04), a name the shell would take apart or expand, no
  `bin/ar` in the root or one that refused.
- **The originals' bugs**: AR-01 to AR-05 and RL-01 to RL-07 in
  `docs/MUTOS_ORIGINAL_BUGS.md`, each with a trigger run under the emulator - a name of
  more than 14 characters never matches (AR-01), a member cut short copied whole with the
  old bytes (AR-02), owner and group as signed chars (AR-03), a key given 256 times
  counted as not given (AR-04), 65536 short reads counted as none (AR-05); a 14-character name that runs on through the header
  (RL-01), a file that is no archive keeping its stdio slot (RL-02), headers that are not
  reset (RL-03), `buf[256]` for `ar`'s command line (RL-04), `ar` run through the shell
  (RL-05), a negative member size that sends the scan round for ever (RL-06), `fixdate()`
  dating the first member whatever it is (RL-07).
- **Not done**: `ar`'s and `ranlib`'s manual pages (the manual pages come at the end,
  Workflow Guideline 10).

### `mutos_make` is a port of the real `make` (verified 2026-11-02)

`mutos_make` is the original MUTOS 1700 `make` - Unix V7's `make` for the 8086 -, every
function read from the stripped binary (a 0411 a.out: text 16192, data 3288, bss 6430
bytes) beside the v7 source (`tests/realbin/makemap.txt`; `makedis.py` disassembles one
function by name). **49 of the 50 functions of `make.o` are v7's**: v7's `main.c`,
`doname.c`, `misc.c`, `files.c`, `dosys.c` and `gram.c`, compiled with this project's own
`cc -O -Dunix`, give the original's bytes, with three differences that are the headers' -
`METERFILE` is not defined (no `meter()`), MUTOS's `struct nlist` has `char n_type` where
v7's has an `int`, and `NLEFTS`, the number of names in one rule, is 300 where v7's `defs`
says 40. The fiftieth, `yyparse()`, is yacc's skeleton (v7's `yaccpar` without `yydebug`)
on eight tables; they and `builtin[]`, the built-in rules and macros (string for string
v7's `files.c`), are generated from the binary into `makedata.c` by `tests/realbin/
maketables.py --c`, and `--check-c` keeps the file current. What differs from a build of
v7's code for the host is the representation and the environment, which the port makes
explicit: 16-bit `int`s (`status >> 8` of a command that exits 200 is -56: MK-10), signed
`char`s, 32-bit times, libc.a's stdio (512-byte blocks, `printf("%s", 0)` prints `(null)`),
a directory read as MUTOS gives it (`.` and `..`, then the names in byte order, those of more
than 14 characters left out), an empty path name that is the current directory, and the
heap and the frames of the recursive functions counted in the original's sizes against the
64K segment.

- **Sources**: `src/mutos_make/` (`make.h`; `main.c`, `doname.c`, `misc.c`, `files.c`,
  `dosys.c`, `gram.c` - v7's functions with the binary's text offsets in their comments -;
  `mklib.c`, the libc/segment model; `makedata.c`, generated; `README.md`). Its Makefile is
  called by the top-level `make all` (`all: ld as cpp cc ar ranlib make root`).
- **In the MUTOS root**: `bin/make` as a link into `src/` (`scripts/mutos_root.sh`,
  `tests/mutos_root/check_root.py`). The commands of a makefile run through the host's
  `/bin/sh -c` (`-ce` without `-i`) when they have a shell character, and through `execvp()`
  otherwise, with `$MUTOS_ROOT/bin` first in the `PATH`: `cc`, `as`, `ld`, `ar`, `ranlib`
  and `make` in a recipe are the MUTOS tools of the root. **An absolute path in a recipe**
  (`/lib/c0`, `/lib/cpp` in the corpus's makefiles) **is run by the host and cannot be
  redirected by any `make`**: such a makefile takes it as a macro
  (`make CC=$MUTOS_ROOT/bin/cc CPP=$MUTOS_ROOT/lib/cpp C0=$MUTOS_ROOT/lib/c0`,
  `docs/TOOLCHAIN_PLAN.md`, decision 10).
- **The corpus through `mutos_make`** (`tests/mutos_make/check_corpus.py`, in `make test`, no
  emulator, a second): the thirteen `tests/mutos_cc/*/Makefile.mutos`, written for the real
  `make` on the hardware, run in scratch copies with the macros above and `-i` - and make
  131 `.s`, 132 `.i`, 132 `.1` and 132 `.2` that are the real-hardware goldens byte for byte
  (the `.s` that `mutos_c1` refuses, `fltprobe/p19_open3`, by the golden's first lines, as
  `invalid_goldens.txt` says); a second run does nothing in all thirteen, and `clean` leaves
  each directory as it was. The same makefiles also run under the comparator, below.
- **Against the emulated original** (`tests/realbin/makecmp.py`; `fork`, `exece` and `wait`
  are faked and the commands it runs are the host's, the same for both, with fake `cc`, `as`,
  `ld`, `yacc`, `lex`, `cpp` and `c0` in a root's `bin/` that say what they were asked and
  make the file they were asked for; after every step the messages, the exit status and both
  directory trees - names, bytes, modes -, in two copies of a directory, `TZ=UTC`):
  `makecmp.py cases` 457 runs (one run is one `make` command line) of 307 hand-written
  sequences - the description file and `-f`, every flag, rules and dependencies, `::`, macros
  in every form, the line syntax (comments, continuation, tabs, CR LF, long lines, NUL and
  high bytes), every syntax error, the prefixes of commands, exit statuses and signals,
  `.DEFAULT` and the other special targets, the built-in rules for every suffix, wildcards,
  archives of every kind (damaged ones, entry points `lib((sym))`, a directory in the
  name) -: 430 the same, 25 refused, 2 where the original does not finish (a command that
  expands to more than `string[2500]` ends at address 0 without an exit: MK-06); `makecmp.py corpus` 312 runs - the thirteen makefiles under three
  timestamp conditions and eight command lines each (`-n`, a run, a second run, `-q`, `-pn`,
  `-t`, `clean`, `-n clean`) -: all the same.
- **Differential fuzzing** (`tests/realbin/makefuzz.py`; random makefiles with macros, suffix
  rules, explicit rules, wildcards, archive members and every flag, command lines and files
  that change between the steps; with `--mutate` the makefile also damaged), no difference:
  plain, 1,500 cases with seed 11 (1,377 the same, 123 refused) and 600 with seed 13 and six
  steps each (528 the same, 72 refused); damaged (`--mutate 0.5`), 1,500 with seed 12 (1,363
  the same, 137 refused). `make check-realbin` runs the seed-1 runs (300 cases, plain and
  damaged).
- **Result classes** of the comparator, besides *same*: *refused* (below), *orig-fails*,
  *endless*, *limits*, *DIFFERENT* and *BAD-REFUSAL* (the port refused, but wrote what the
  original did not). The first runs found three differences, all in the port and fixed: a
  null `%s` that the original prints `(null)` (the macro `@` between two commands, in `-p` and
  `-d`), the empty path name, and the 301st name of a rule, which the original stores over
  `nlefts` and survives by luck (MK-03); and one fault of the judge itself (an empty
  output is no line). The longest fuzz run then showed two false BAD-REFUSALs that were the
  comparator's: `-d` prints `TIME(name)=<clock>` for a target a step has made, the two runs are
  some milliseconds apart, and when the second ticked between them the lines differed - a time
  within an hour of the run now counts as `<now>`.
- **Refused on purpose** (exit status 125, a last message line ending in "refused"; what was
  written before is the original's, in order): `$?` read when it holds what `mkqlist()` returns
  for an empty chain (MK-01), a `$` as the last character of a string (MK-02), `$*` after the
  `doname()` that set it has returned (MK-05), a command or a name that would run over one of
  the original's stack buffers (MK-06), a byte of 0x80 or more where the original indexes
  `funny[]` or the ctype table, a path component of more than 14 characters (MK-12), a
  directory as the description file, an archive of one byte (MK-09), a member size that takes
  the position below zero (MK-08), the 14 characters of a member name with no end (MK-07),
  more than 300 names in a rule while the heap is above 32K, the stack and the heap together
  above the segment model's limit, and a `fork()` that fails.
- **The originals' bugs**: MK-01 to MK-13 in `docs/MUTOS_ORIGINAL_BUGS.md` - `$?` of a command
  with nothing newer (MK-01), a `$` at the end of a string (MK-02), the 301st name of a rule
  (MK-03), `-d` with a wildcard (MK-04), `$*` read after its frame has gone (MK-05), buffers
  of the stack without checks (MK-06), a 14-character member name (MK-07), a negative archive
  position (MK-08), an archive of one byte (MK-09), `status >> 8` on a signed int (MK-10), a
  command that is blank after its prefixes (MK-11), a path component of more than 14
  characters (MK-12), and the "out of memory" the hardware reported for a 19 KB makefile
  (MK-13). The port reproduces MK-03, MK-10, MK-11 and the cases of MK-01 whose value is
  defined.
- **Not verified**: the limit of the segment (`SEG_LIMIT` 0xF000) is a model - the hardware
  ran out of memory for the 124-target makefile that `tests/mutos_cc` had before it was split
  per category (MK-13) while the emulated original and the port run it; the order of a
  directory (the port sorts it), the policy for names of more than 14 characters and the
  empty path name are V7's, not measured on the hardware; the signal handlers (`intrupt()`,
  `enbint()`) are read, not compared, and a `fork()` that fails cannot be tested. A byte of
  0x80 or more is refused, though the first fifty of the 128 bytes before `funny[]` are the
  tail of libc's ctype table, which could be modelled.
- **Process numbers above 32767** (found and fixed 2026-11-28): the port kept the number
  of the process a command runs in (v7's `waitpid`) in its 16-bit `int`. A host's process
  numbers go above 32767 (Linux's `pid_max` is 4194304 on a 64-bit system with systemd,
  the owner's Ubuntu machine's), MUTOS's do not: cut to 16 bits the number never was the
  one `wait()` returned, `wait()` returned -1 once the child was gone, and make stopped
  after the first command with `Make: bad wait code.  Stop.`, exit status 1. On the
  owner's machine `make test` failed so in `tests/rules/check_v30report.py` (10 of 46
  checks), the first check to run `mutos_make` after the numbers below 32768 were used up;
  the cloud sandbox's `pid_max` is 32768, where it cannot occur. Now `waitpid_` is a
  `pid_t` (`src/mutos_make/make.h`, `main.c`, `dosys.c`); the other ports that wait for a
  child (`cc`, `ranlib`, `ed`, `em`) keep its number as a `pid_t` already. New,
  in `make test`: `tests/mutos_make/check_pid.py` runs a makefile in a pid namespace of
  its own (`unshare --user --map-root-user --pid`, no privilege) whose process numbers
  start at 40001 and at 70001 - a command through the shell and one through `execvp()`,
  the built-in `.c.o` rule and a link through the root's `cc`, a failing command through
  each path with its exit code (22 checks); the `mutos_make` of `f4ffeb2` fails 18 of
  them, each with "bad wait code". Without a pid namespace it runs in the current one
  if its numbers are already above 32767, and says it was skipped otherwise. Checked
  2026-11-28 with `pid_max` raised to 4194304 and the next number set to 40000:
  `check_v30report.py` 52 checks, 0 failed (46 and 10 failed before); `make test` exit 0.
- **Not done**: `make`'s manual page (the manual pages come at the end, Workflow
  Guideline 10).

### `mutos_nm`, `mutos_size`, `mutos_strip`, `mutos_tsort` and `mutos_lorder` (verified 2026-11-02)

`mutos_nm`, `mutos_size`, `mutos_strip` and `mutos_tsort` are the original MUTOS 1700 `nm`,
`size`, `strip` and `tsort` - Unix V7's programs for the 8086 -, every function read from the
stripped binary beside the v7 source (`tests/realbin/nmmap.txt`, `sizemap.txt`, `stripmap.txt`,
`tsortmap.txt`; `nmdis.py`, `sizedis.py`, `stripdis.py` and `tsortdis.py` disassemble one
function by name): `size` has one function, `strip` three, `nm` three (and libc.a's `qsort()`
under it), `tsort` eight (and `fscanf`) - **none differs from v7's in what it does**. What the
port makes explicit is the representation and the libc.a underneath: 16-bit `int`s, signed
`char`s, the 16-byte a.out header, the 12-byte `struct nlist` with its word `n_type`, the
26-byte archive header, longs with the high word first, and **libc.a's stdio, which the four share
in one header, `src/h/mutos_stdio.h`** - standard output in 512-byte blocks, standard error with
no buffer, `_IOERR` set by a short `write()` and never cleared, `printf()` returning
`ferror(stdout) ? -1 : 0`, and `main()` without `exit()` handing crt0 what is left in AX
(the exit status of `size nothere` is 0, that of `tsort < /dev/null` 255: SZ-02, TS-03).
`mutos_lorder` is the shell script of the original, which is not ported but run (the host's
`sh`, `sed`, `sort` and `join` in the C locale, with `$MUTOS_ROOT/bin/nm`); the three changes to
its text are in `src/mutos_lorder/README.md`.

- **Sources**: `src/mutos_{size,strip,nm,tsort}/` (the one C file of each, the offsets of the
  binary in the comments; a `Makefile` and a `README.md` each), `src/mutos_lorder/`
  (`mutos_lorder.in`, built into `mutos_lorder` by its `Makefile`), `src/h/mutos_stdio.h`. The top-level
  `make all` builds them (`all: ld as cpp cc ar ranlib make nm size strip tsort lorder root`),
  zero warnings under `-std=c11 -Wall -Wextra -Wpedantic`.
- **In the MUTOS root**: `bin/nm`, `bin/size`, `bin/strip`, `bin/tsort` and `bin/lorder` as links into
  `src/` (`scripts/mutos_root.sh`, `tests/mutos_root/check_root.py`). `lorder` finds `nm` there.
- **Against the emulated originals** (`tests/realbin/utilcmp.py`; a case is a directory and a few
  steps, run in two copies, each with a MUTOS root of its own, the messages, the exit status and
  both trees - names, bytes, modes - compared after every step; `nm` and `tsort` also with both output
  streams on one pipe, for the order of their messages; `size` and `tsort` also with standard output
  on `/dev/full`): `utilcmp.py cases` **1,118 cases, 3,872 runs: 3,729 the same, 125 refused, 18 where
  the original does not finish, no difference** - `size` 294 cases (313 the same, 3 refused), `strip`
  311 (636, 1), `nm` 410 (2,504, 30), `tsort` 89 (226 the same, 90 refused, 18 where the original
  ends in an invalid instruction), `lorder` 14 (50, 1). Every object and archive of the tree is in
  them - the 76 `.o` goldens, `crt0.o`, `libc.a` and its 167 objects, executables linked from them
  - each with every option (`nm -gnopru` and combinations, an invalid one, one file and several, archives
  and objects mixed; `strip` of objects, executables and stripped files; `size` of every magic number),
  besides headers of every shape, cut and damaged files, archives of odd sizes, full disks,
  directories, graphs of every kind for `tsort` (DAGs, cycles, self-loops, duplicates, odd data,
  items of up to 200 characters, separators of every kind) and `lorder` on `libc.a`'s objects; chains of
  1900, 1974 and 1975 pairs (the port's limit) and of 2010 (passes) and 2011 (the original: "too many
  items") for `tsort`.
- **Differential fuzzing** (`tests/realbin/utilfuzz.py`; objects and archives the fuzzer makes - symbols
  of every type, names of 1 to 14 characters, bytes of 0200 and more, equal names and values, the four
  magic numbers and some that are none, cut tables -, command lines with random options, graphs for
  `tsort`, `lorder` into `tsort`; with `--mutate` the files are also cut or changed between the
  runs; one case runs the five tools in turn): no difference. Seed 1, 300 cases plain and 300 with `--mutate
  0.3` (`make check-realbin`); seed 2, 1,500 cases plain (1,382 the same, 117 refused, 1 where the
  original does not finish); seed 3, 1,500 cases with `--mutate 0.3` (1,411 the same, 89 refused).
  The first fuzz run found one fault of the judge (the process number `join` prints into a message
  is normalised); the comparison found one of the port, fixed: the heap limit of `tsort`
  (`TS_HEAP` was 0xA000 and refused a chain of 1500 pairs which the original sorts; **measured on the
  original: 2010 pairs pass, 2011 end "too many items"**, so about 56K of blocks fit; the port
  stops 1K short at 0xD800).
- **Without an emulator** (`tests/mutos_binutils/check_tools.py`, in `make test`, 30 checks, no
  difference): the a.out headers and symbol tables of `crt0.o`, the 167 objects of `libc.a` and
  a program the ported `cc` and `ld` make are read independently of `nm` and `size`, and what they print
  - the sizes, the type letters, `-g`, `-u`, `-n`, `-r`, `-o`, `-p` - is compared with it; the
  `__.SYMDEF` of `libc.a` with the table `nm -g` gives; a program after `strip` (no symbols,
  the flag set, the file as long as header, text and data; "already stripped" the second time);
  `tsort` on a chain, a diamond, a cycle, odd data, a missing file and a file argument;
  `lorder` of one object (the pair twice), of `crt0.o` (no name list) and of `libc.a` - every pair
  derived from the symbol tables - and `lorder libc.a | tsort`, which names each of the 167 objects once.
- **Refused on purpose** (exit status 125, a last message line ending in "refused"; what was written
  before is the original's, in order): a directory named as a file (all four: the original reads its entries),
  `nm`'s eighteenth file left open (NM-04), a negative member size that sends the original's
  `fseek()` below zero (NM-06), a 14-character member name with no 0 in the 42 bytes behind it
  (NM-03), more than `NM_MAXSYM` = 2000 symbols in one object (NM-08), `tsort`'s item of 54
  characters or more in the first place or 104 in the second (TS-01), a byte of 0200 or more
  in `tsort`'s input (TS-02), more graph than 54K of blocks (TS-04, TS-05); `lorder` passes `nm`'s refusal on.
- **The originals' bugs**: 22 in `docs/MUTOS_ORIGINAL_BUGS.md` - `size`: the header buffer is not reset (SZ-01),
  no `exit()` (SZ-02); `strip`: the header is not reset (ST-01), the file is truncated before the copy is
  written (ST-02), the temporary name from 15 bits of the process number (ST-03), an object's
  relocation is dropped (ST-04); `nm`: unaligned columns (NM-01), `arch_flg` never reset
  (NM-02), the 14-character member name (NM-03), the unclosed file (NM-04), `arp`/`exp`/`sym` never
  reset (NM-05), a negative member size (NM-06), signed name comparison (NM-07), the heap
  (NM-08); `tsort`: the 50-character item (TS-01), `__sctab` (TS-02), no `exit()` (TS-03), the
  unchecked `malloc()` (TS-04), the 64K (TS-05); `lorder`: only `T` and `D` are definitions (LO-01),
  working files in the current directory (LO-02), names must end in `.o` and `$*` is unquoted
  (LO-03). The port reproduces them all but NM-04, NM-08, TS-02, TS-04 and TS-05, which it refuses,
  and the parts of NM-03, NM-06 and TS-01 named above.
- **Not verified**: the limits of the 64K segment are models - `tsort`'s 2010 pairs are measured on
  the emulated original, but a failing `malloc()` of a predecessor list is silent (TS-04), so the
  limit can only be read from `index()`'s message, and `NM_MAXSYM` = 2000 is a safe bound, not a
  measured one; none of this was run on the hardware; `strip`'s temporary name takes the host's process
  number, as `mktemp()` takes the original's; `lorder`'s `sed`, `sort` and `join` are the host's,
  not MUTOS's (the C locale makes them agree in every case measured); the stdio model is
  libc.a's as read for these four programs, nothing more; `tsort`'s `findloop()` errors 1 and 2
  are read, not reached.
- **Not done**: the manual pages of the five tools (they come at the end, Workflow Guideline 10).

### `mutos_ed` and `mutos_em` are ports of the real `ed` and `em` (verified 2026-11-02)

`mutos_ed` is the original MUTOS 1700 `ed`: **v7's `ed.c` with two changes**, which this
project's own `cc -O -s` (the ported chain) compiles and links with `libc.a` to the original
binary **byte for byte** - 11,522 bytes of text, 234 of data, 4,886 of bss. The two changes,
found by diffing the rebuild against the binary instruction by instruction: `j` with one address
joins it and the next line (v7: nothing), and `m` to the line before the first one moved, or to the
first one itself, does nothing. `tests/realbin/edmap.txt` is the rebuild's symbol table, `eddis.py`
disassembles a function by name. The port keeps what a caller can tell of the 8086: 16-bit numbers
and addresses that wrap around the segment before they are checked (`1+65536p` is line 1), the
line table `malloc()`ed at 0x4104 (measured) and grown in place, the bss arrays `savedfile`,
`file`, `linebuf`, `rhsbuf` and `expbuf` one behind the other (a long file name runs on through
them), signed chars, the input read a byte at a time, the seek to the end of the standard input
after an error (a script from a file ends at its first error; through a pipe it goes on), the
output a line at a time, `/tmp/eXXXXX` under the root. `!` runs the host's `/bin/sh` with the
root's `bin/` first in the `PATH`.

`mutos_em` is the original `em`'s **line mode**. `em` has no source: matching the original `ed`'s
functions against its text found **33 of ed's functions unchanged and ten changed**; the rest -
`main()`, `commands()`, the input reader, the session log, `ask()`, `confirm()`, `mark()`, the help,
the screen mode - is em's own (`tests/realbin/emmap.txt`, `emdis.py`). What it adds to ed: "Editor"
and the prompt ">" (`-`, `-s` silent; `<`, `>` switch), `-e` (only the named file), the session log
`<file>.elog` and its replay `-r` (only with a terminal), 8-bit text, "sure? " for `q`/`e` with
changes, `s///n` (the count), `z` (`s` asking at each match), `"`, `&`, `%` (screenfuls), `|cmd`, `!`
with `%` and `!!`, `h` (help files of `/usr/lib/emhelp/`), `b+`/`b-`. **The screen mode `o` is
refused** - not needed, the owner decided on 2026-12-13. Most of these commands are those of
George Coulouris's `em`, the "editor for mortals" (Queen Mary College, London, 1975-76), from which
MUTOS's evidently descends (`src/mutos_em/README.md`, "Where `em` comes from"; 2026-12-13).

- **Sources**: `src/mutos_ed/ed.c`, `src/mutos_em/em.c` (the offsets of the binaries in the
  comments; a `Makefile` and a `README.md` each). The top-level `make all` builds them (`all: ld as cpp
  cc ar ranlib make nm size strip tsort lorder ed em root`), zero warnings under `-std=c11 -Wall
  -Wextra -Wpedantic`.
- **In the MUTOS root**: `bin/ed` and `bin/em` as links into `src/` (`scripts/mutos_root.sh`,
  `tests/mutos_root/check_root.py`), where the kernel's makefile finds them through `mutos_make`'s
  `PATH`.
- **The MUTOS kernel's makefile** (`tests/mutos_ed/kernel/conf.Makefile` and `fakeawk`, as the
  project owner gave them; `tests/mutos_ed/check_editors.py`, in `make test`, no emulator, 212 checks,
  no difference): run through `mutos_make` in a scratch kernel tree, `make 7150`, `make 1834`, `make
  7100` edit the configuration blocks and the `mutos:` lines as an independent reading of the eddep
  script gives them (and `make 7100` gives the original file back byte for byte); all 34 option targets
  (`AMX`, `noAMX`, .. `V30IDE`, `noV30IDE`) change `DRIVER`, `CONFIG` or `FLAGS` as their scripts say and
  touch the sources that test the option; `make depend` writes the dependencies of every source behind
  the marker, twice the same; **`make ../mdep/mch_M7100.o` runs `cc -P` (the configuration's
  `-DM7100 -DASK -DIFSS -DV24 -DV30IDE`, those the kernel's goldens were made with), `em mch.i
  <fakeawk` and `cc -c`: `mch.i` is `tests/mutos_cpp/c/mch.i.golden`, `em` makes of it
  `tests/mutos_as/kernel_opt/mch.s`, and the object's text, data and relocation are
  `kernel_opt/mch.o.golden`'s** - real hardware all three; its symbols are the golden's without the
  five local `L` symbols (`cc` runs `as -gC`, the golden was assembled without `-C`). The editors'
  shell commands are checked there too (`!` of both, em's `%`, `!!`, `|`).
- **Against the emulated originals** (`tests/realbin/edcmp.py`; a case is a directory, a command line
  and the script on the standard input - a file, and again through a pipe, which the seek after an
  error cannot skip -, run in two copies with a MUTOS root each; the standard output and error, the exit
  status and both trees compared): `edcmp.py cases` **244 cases: 225 the same, 7 refused, 12 where the
  original loops for ever and the port refuses, no difference** - ed and em on every command, the error
  paths, the 16-bit addresses, overrunning names, long lines, NUL and 8-bit bytes, a full temporary file
  ("?TMP"), 4,000 lines; the kernel makefile's eddep scripts on it (18, and three of them in one run);
  em's options, "sure?", `z`, `"`, `&`, `%`, `<`, `>`, `b`, `h`, `s///n`, a byte 0377, replayed logs,
  and `fakeawk` on the real `mch.i`.
- **Differential fuzzing** (`tests/realbin/edfuzz.py`: random files - tabs, control characters, for em
  8-bit bytes - and random scripts of every command, address form, regular expression and replacement,
  most through a pipe): no difference. Seed 1, 400 cases each for ed and em (`make check-realbin`: ed
  400 the same; em 380 the same, 20 where em asks "sure?" for ever at the end of the script); seeds 1000
  to 3999, 3,000 cases (2,919 the same, 1 refused, 80 where em asks "sure?" for ever).
- **Refused on purpose** (exit status 125, a last message line ending in "refused"; what was written
  before is the original's): em's screen mode `o`; a write or read past the bss arrays (ED-01, ED-02,
  ED-06, EM-02 .. EM-04); a line table above 0xF000 (where the break fails is not measured); where the
  originals loop for ever (ED-05, EM-05, EM-06) or read the stack's garbage (EM-05); the encryption
  (`-x`, an `e` after `x`: ED-03) - `x` itself fails as the original's does without
  `/usr/lib/makekey` (ED-04).
- **The originals' bugs**: 21 in `docs/MUTOS_ORIGINAL_BUGS.md` - `ed`: the file name without a bound
  (ED-01, ED-02), the encryption's errors (ED-03, ED-04), the empty group repeated (ED-05), a NUL in a
  pattern (ED-06), the last line without a newline counted (ED-07), the address that wraps (ED-08);
  `em` (ed's bugs, and): `!` alone takes the next line (EM-01), the shell command, `|` and `h` without a
  bound (EM-02 .. EM-04), "sure?" reads the script (EM-05), `z` reads the standard error (EM-06), a byte
  0377 ends the input (EM-07), 8-bit replacement text loses its top bit (EM-08), the byte after a
  replayed log (EM-09), the line break that does nothing (EM-10), the log's first line number (EM-11),
  `<` and `>` (EM-12), `|`'s signals (EM-13).
- **Not verified**: what needs `fork()`, `pipe()` or a terminal - `!`, `|`, the prompt's 128-byte
  reads from a terminal, the session log and its replay from a terminal, the lines and columns of a
  terminal (the port takes the host's window size for MUTOS's `sgttyb` bytes 10 and 11), `z` with a
  readable standard error, `-x` - is checked by reading the binaries (and `!`, `|` in
  `check_editors.py` against what the reading says; em's prompt, log, "sure?" and replay through a
  pseudo-terminal, by hand), not against the originals; where the kernel
  refuses the break for a big line table is not known (the port refuses above 0xF000); nothing was run
  on the hardware.
- **Not done**: em's screen mode (`o`, an ANSI terminal with the A7100's function keys - refused;
  not needed, the owner's decision of 2026-12-13); the manual pages of the two tools (at the end,
  Workflow Guideline 10; written 2026-12-06).

---

## The corrected mode and `-1` (`docs/TOOLCHAIN_PLAN.md`, section 7)

Decided by the project owner on 2026-11-08: the bugs of the originals are corrected
in a corrected mode that becomes the default at the end (decision 13; done with step
F5, 2026-12-03 - the step records before it say "without a switch" for the original
mode, then the default), and `c1`/`c2`
write 80186/V30 code behind `-1` (decision 15), each change a rule of its own, listed
in [`docs/RULES.md`](docs/RULES.md).

### Step F0: the shared infrastructure (verified 2026-11-08)

Nothing any tool writes changed; what F1 and the rules after it need is in place.

- **The switches** (names confirmed by the project owner on 2026-11-08): `-F` the
  corrected mode, `-H` the original's behaviour, to `cc`, `as` and `ld` (the last one
  counts; `ld` finds them wherever they stand, `ldrules/ldrules.c`); without them
  `MUTOS_MODE=corrected|original` (unset or empty: the default, the original's until
  F5; any other value: exit status 1). `cc` puts the mode a switch chose into the
  environment of its passes - `c0` takes any fourth argument for `-p`, so no pass gets
  a new argument for it - and takes `-1` itself, which the original hands to `ld`: `c1`
  gets an argument `-1` after its others (the original reads its characters and ignores
  both), `c2` a first argument `-1` (taken off before the original's `main()`), `as`
  `-1` after `-gC`. None of it is in `cc`'s image: a command line without them does what
  the original does (`tests/realbin/ccfuzz.py` no longer counts `1`, `F`, `H` among the
  letters the original hands to `ld`). `src/h/mutos_mode.h` is the shared code.
- **Rules and the register**: a rule is a file of its own in its tool's rules
  directory (`src/mutos_cc/c1rules/`, `src/mutos_ld/ldrules/`), one hook in the ported
  code and a row of `docs/RULES.md`; `scripts/check_rules.py` (in `make test` and `make
  check-docs`) checks the three against each other and against the bug's entry.
- **The rule log** (`MUTOS_RULELOG=<file>`, a developer aid): a line per hook passed -
  `c1 C1-03 met src=09_amx.c line=1344 out=41935-42035 op=++` -, `out=` the bytes of
  `c1`'s output that came from the statement; `cc` names the source
  (`MUTOS_RULELOG_SRC`) when the log is on. `scripts/rulelog_summary.py` sums a log up
  by rule - for the whole kernel: `MUTOS_RULELOG=/tmp/rules.log mutos_root/bin/make` in
  its `conf/`.
- **The accounting** (`tests/rules/check_accounting.py`, in `make test`): the 62
  programs of the construct corpus, the 61 floating-point probes, the kernel sources
  of the tree (the nine of `11_kernel/`, the five of `tests/mutos_cpp/c/`) and 40 programs of
  `fuzz_c.py` (half with longs) through `cc -S`, `cc -O -S`, `cc -O -c` and `cc -o`, each
  without a switch and with `-H`, `-F`, `-1` and `-F -1`, the rule log on: every byte
  that differs must lie in an `applied` rule's range - with no active rule, every
  output is the same in all five (177 sources, 694 stages); `ld`'s two cases of LD-06
  and LD-08 the same in every mode. Checked against a planted difference (a line
  appended under `-F`: six failures).
- **Diagnostic hooks** at the bugs F1 and F2 correct (`docs/RULES.md`, state
  "diagnostic": they report "met", the code is the original's): C1-01, C1-02, C1-03,
  C1-06, LD-06, LD-08. What the code meets (`check_accounting.py --report`, and
  `--fuzz 3000 --base-only` for the fuzz programs, seed 1): **the kernel source
  `11_kernel/09_amx.c` meets C1-03 twice** (`setbyte(ds,(int)temp++,...)`, `x =
  getbyte(ds,(int)temp++)`: the local long's increment is done on its low word); the
  construct corpus, the other kernel sources and the probes meet nothing else but
  C1-03 (`p31_long4`, `p34_long5`) and C1-06 (`p38_long6`, `p42_long7`), as the
  probes were written to; in the 3,000 fuzz programs C1-01 69 times (all `~`), C1-02
  once, C1-03 59 times, C1-06 237 times. `ld`'s two cases meet LD-06 and LD-08. The
  whole kernel (62 sources) is the project owner's to run (above). Reading the hooks
  found more: C1-03's mechanism is a node shared by `delay()`'s tree and the increment
  (the entry said `unoptim()` distributed the conversion), and C1-01 has a third form,
  a shift by a variable count (`sal di,cl` with a count of 0 leaves the flags).
- **`mutos_as -1` reports** (decision 16): one line on the standard error per
  assembly, `as: -1: 12 80186/V30 instructions: push 7, shift 3, imul 2` or `as: -1:
  no 80186/V30 instructions`, counted by opcode from the bytes written; also under
  `-W`; `cc -S -1` assembles nothing and reports nothing. The seven
  `v30_speculative/` sources' lines are pinned (`v30_with_1.report`, in
  `check_switches.sh`), their counts checked against `objdump -m i8086`.
- **`fuzz_c.py --longs`**: `long` variables `p`, `q` and `r` (`r` only through
  `++`/`--`), long constants around the 16-bit borders, `+ - * / % & | ^`, shifts by a
  constant and, as statements, `p op= e`, `p <<= i` (a count of 0 when `i` is), `x =
  r++`, conversions and comparisons in int expressions, under C's 32-bit semantics;
  `x86sim.py` reads a long local as two words, the high one first. Without `--longs`
  the generator gives the programs it gave (checked on 1,200 programs; `c0fuzz.py`,
  `c1fuzz.py`, `c2fuzz.py` use it so). Against the emulated original c0 and c1, 150
  programs (seed 1): 138 correct, 12 "as the real compiler", no difference; without
  the oracle, 1,500 (seed 3): every wrong or failing program meets one of the hooked
  bugs or C1-13. **Two new bugs of the original `c1`** (`docs/MUTOS_ORIGINAL_BUGS.md`):
  C1-12, a relation of a long constant cast to int (`(int)100L <= 13`) reported as
  "C error: const" and replaced by its left constant, and C1-13, a relation of two
  long constants compiled to `cmp` of two immediates, which `as` rejects.
- **`x86sim.py`**: the three V30 forms - `push` of a constant, a shift by a constant
  (`shr` too), `imul` by a constant with two or three operands - run with `v30=True`
  only, with the NEC manual's flags (shift: CY the last bit out, V undefined; `imul`:
  CY = V = the product past 16 bits, S and Z undefined, DX untouched); every run
  counts its V30 clocks (`Result.clocks`, lowest and highest; the manual's uPD70116
  figures at even addresses; a runtime call counted as the call). The 132 `.s`
  goldens give what they gave. `tests/mutos_cc/fuzz/check_x86sim_v30.py` (in `make
  test`) pins twelve programs' values and clocks, three undefined flags, and that
  `mutos_as -1` takes their syntax.
- **Verified** on a fresh clone of `c46bd94` with the patch: `make clean && make all`
  without a warning under `-std=c11 -Wall -Wextra -Wpedantic`; `make test` exit 0,
  its output the same as before but for the new lines (the `-1` report in
  `check_switches.sh`, `check_rules.py`, `check_accounting.py`,
  `check_x86sim_v30.py`); `make check-docs` clean. `make check-realbin` did not run
  whole on the machine of the session (two cores); the parts of the tools F0 changed
  ran against the final tree, all with exit status 0: `cctables`, `cccmp.py cases`
  (177 runs: 175 the same, 2 refused), `run` and `programs` (124/124 each),
  `goldens` (132/132, 132/132, 9/9), `ccfuzz.py` (200: 197 the same, 3 refused);
  `ldtables`, `ldcmp.py cases` (91: 89, 2 refused) and `goldens` (1,572/1,572),
  `ldfuzz.py` plain and `--mutate 0.5` (200 each: 195 the same, 5 refused),
  `check_rflag.py` (248/248); `c2tables`, `c2cmp.py goldens` (396/396) and `cases`
  (66: 59 the same, 6 the original fails, 1 refused), `c2fuzz.py` with the four
  generators (as before); `ascmp.py goldens` and `cases` against their pins,
  `asfuzz.py --gen cc --strict` (300: 251 the same object of the 251 the original
  accepts); `check_root.py --realbin`; `makecmp.py corpus` (312/312). The checks of
  `c0`, `c1` and `cpp` (`check_real.py`, `c1trees.py`, `c1fuzz.py`, `c0cmp.py`,
  `c0fuzz.py`, `cppcmp.py`, `cppfuzz.py`) passed against a tree of the session from
  before the last changes, which touched `c0` and `c1` only where the rule log is on.
  A whole `make check-realbin` ran after F1 (see "Step F1": exit 0).

### Step F1: the corrections of `c1` (verified 2026-11-08)

The `c1` bugs that make wrong code silently, corrected in the corrected mode (`-F`,
`MUTOS_MODE=corrected`), each a rule of `docs/RULES.md` delivered as a patch of its
own; without a switch every output is still the original's (`check_accounting.py`).

- **C1-03** (`x = l++` loses the carry), active: the increment of a long gets a copy
  of its name node before `delay()` compiles the tree, so that `unoptim()`'s change of
  the node left in the tree (the low word, for `(int)l`) is not done to the increment:
  `mov di,2.+_l` / `add 2.+_l,*1.` / `adc _l,*0` where the original has `inc 2.+_l`.
  The hook moved before the compilation; the rule log tells, once the statement is
  compiled, whether the node in the tree stopped being a long ("met" in the original
  mode, "applied" in the corrected one - `c1_rule()` hands a rule's check the pointer
  it named, `c1rules.h`). In the tree's real code it changes the kernel's `amx.o` at
  its two `(int)temp++` (lines 1344 and 1427 of `11_kernel/09_amx.c`); the corpus's
  probes `p31_long4` and `p34_long5` compile as before (their `l++`'s value is never
  converted to an int).
- **C1-06** (`l <<= i` on a local long jumps into an instruction for `i == 0`),
  active: the twelve rows with `jz .+16` skip the loop only - `jz .+8`, the
  original's own form for the value of `l << i` -, and with a count of 0 the stores
  write back the unchanged registers. Every such row changes, a file-scope long's too
  (whose jump was right); no kernel source has one. `x86sim.py` reads `+2(bx)` now
  and counts the stores' bytes for `jz .+16` (a long through a pointer is 2 + 3 bytes,
  which it let pass); its results on the 132 `.s` goldens are unchanged.
- **C1-02** (`e * 0` and `e & 0` drop `e`'s side effects), active: the operands with
  a side effect stay, in their order, as a comma expression before the 0 (`SEQNC`
  nodes with `optim()`'s degree); a list without one still folds to 0. The tree's
  real code never meets it. Its triggers found a second way into C1-12: `(x * 0) ==
  0`, a product only `c1` folds, gives "C error: const" (the emulated original
  too); with a side effect in the product the corrected mode compiles it.
- **C1-01** (branches on stale flags after `not` and `mov`), active: in `cctab`'s
  row for `!`, `-`, `~`, `+`, `-`, `>>`, `<<`, `|`, `^`, the three that end in an
  instruction setting no flags - `~` (`not`), `!` (its value by `mov r,*0.` /
  `mov r,*1.`), a shift by a count that is not a constant (`sal r,cl` with 0) - get
  `or r,r` (`orb` for a char) after the computation, the test `rcexpr()` appends where
  `cctab` has no row; the hook moved from the template letter `H` to the template of a
  row once matched, where C1-06's is. The tree's real code never meets it.
- **Two new bugs of the original `c1`**, found by `fuzz_c.py --scope --mode corrected`
  (seed 4, 3,000 programs: 2,997 correct, three failures no hooked bug explains; the
  emulated original `c0` and `c1` write the same code): **C1-14**, `(rel) < 0` and
  `(rel) >= 0` folded by `optim()` to 0 and 1 without the relation's side effects
  (`((u = 6) != 7) < 0` leaves `u`), and **C1-15**, a signed comparison with 0 of a
  shift by a count other than 1 (`(t >> 3) <= 0`: `sar di,cl` / `ble`) branching on
  the overflow flag, which the 8086 leaves undefined after such a shift - whether the
  hardware branches wrongly is not measured. Both are candidates for step F4
  (`docs/MUTOS_ORIGINAL_BUGS.md`).
- **`tests/rules/check_corrected.py`** (new, in `make test`): what an active
  correction writes computes what C says. Its triggers - for C1-03 two, `x = l++` /
  `x = m--` / `y = a++` (C 91, the original 0) and the kernel's `f((int)t++)` (C 10,
  the original 1); for C1-06 two, a local, a file-scope and a pointed-to long shifted
  by 0 and 2 (C 70) and a count computed first (C 44), where `x86sim.py` refuses the
  original's code; for C1-02 three, the symptom's shape (C 752, the original 111),
  a condition, an argument and a sum (C 131, the original 1001), and a char, an
  unsigned, a long, an index, a pointer sum, `?:`, `switch` (C 347, the original
  11); for C1-01 two, the symptom's `~a || n++` and `!y >= 0` and shifts by a count of
  0 after a comparison (C 1230, the original 100) and `~(a + b)`, `(x << k) && a`, `?:`
  and `~f()` (C 140, which `x86sim.py` refuses in the original's code) - compiled
  without a switch, with `-H`, `-F` and `MUTOS_MODE=corrected` and run under
  `x86sim.py`; then `fuzz_c.py --mode corrected` on seed 1, 1,000 programs with arrays
  and 1,000 with longs: every program correct but those failing through a bug not
  corrected yet (1,000 and 989 correct; 7 C1-13, 4 refused). With `--realbin` (in `make
  check-realbin`) the triggers are linked against the root's `libc.a` and run under
  `mutosemu.py`, with and without `c2`: C's value with `-F`, the original's without.
- **`fuzz_c.py --mode original|corrected`**: `c0`, `c1` and `as` in that mode, the
  semantic check alone, each build with a rule log; a failure through a bug of the
  original (a `met` line in its log, or C1-13's `cmp` of two immediates) is tallied
  by bug, not as WRONG or BAD. Seed 3, 3,000 programs with longs: the original mode
  2,731 correct (C1-01 11, C1-02 1, C1-03 19, C1-06 220, C1-13 22 - a program can
  meet more than one), the corrected mode with C1-03 2,742 (no C1-03 left), with
  C1-06 too 2,959 (C1-01 9, C1-02 1, C1-13 26), with C1-02 too 2,960 (C1-01 9, C1-13
  26), with all four 2,968 (C1-13 27), 5 refused, no WRONG or BAD in any. With all
  four: seed 3 without longs 3,000 of 3,000 correct (the original mode: 2,989, C1-01
  11); seed 5, 5,000 with longs and file scope, 4,934 correct, 18 refused, 48 C1-13.
- **Verified** - each of the four patches (C1-03, C1-06, C1-02, C1-01, applied in
  that order) on a fresh clone of `10baa57` with the ones before it: `make clean &&
  make all` without a warning under `-std=c11 -Wall -Wextra -Wpedantic`; `make test`
  exit 0, its output the same as before but for the new line of
  `check_corrected.py` (and the section's title); `make check-docs` clean. Without a
  switch every output is the original's: `check_accounting.py` (177 sources, 694
  stages, five configurations), and against the emulated originals on the final
  tree - `c1tables.py --check-c`, `c1trees.py` at depths 2, 3 and 4 (131/132, 1
  refused on purpose, each), `c1fuzz.py` (200, seed 1: 175 the same, none
  different, the rest refused as before), `fuzz_c.py` with the oracle (300, seed 1:
  300 correct; 300 with longs, seed 2: 272 correct, 28 as the real compiler, none
  different), `cccmp.py goldens` (132/132, 132/132, 9/9), `c2fuzz.py --gen fuzz_c`
  (100/100) - and `check_corrected.py --realbin` (the nine triggers linked and run
  under `mutosemu.py`, with and without `c2`).
- **`make check-realbin` whole** (2026-11-08, after F0 and F1): on a fresh clone of
  `2caa54d` (the four patches committed) in a cloud session, two cores, after
  `make all` without a warning: exit 0, every check passed, 75 minutes. The
  numbers are those of the steps before: `c1trees.py` 131/132 at depths 2-4 (1
  refused on purpose), `c1fuzz.py` 175 the same, 0 different; `c0cmp.py` 137/137;
  `cppcmp.py` 411/411; `ldcmp.py goldens` 1,572/1,572; `cccmp.py` cases 175 of 177
  (2 refused), `run` and `programs` 124/124, `goldens` 132/132, 132/132, 9/9;
  `ccfuzz.py` 1,000: 985 the same, 15 refused; `c2cmp.py goldens` 396/396;
  `ascmp.py goldens` and `cases` as their pins; `asfuzz.py --strict` 251 the same
  object of the 251 the original accepts; `arcmp.py` 364 of 366 (2 refused);
  `libc.a` rebuilt the same; `makecmp.py` 430 of 457 and 312/312; `utilcmp.py`
  1,118 cases, 3,729 runs the same, none different; `edcmp.py` 244 cases, 225 the
  same, none different; `edfuzz.py` ed 400/400, em 380 the same, 20 the original
  asks "sure?" for ever; `check_root.py --realbin`; `check_corrected.py --realbin`
  (the nine triggers of C1-01, C1-02, C1-03, C1-06). This covers F0 too.

### Step F2: the corrections of `ld` (verified 2026-11-09)

The bugs of `ld` that let a link end wrongly - with exit status 0 and an executable
output where the original reported an error or wrote an output its header does not
describe -, corrected in the corrected mode, each a rule of `docs/RULES.md` and a
patch of its own; without a switch every link is still the original's.

- **LD-06** (a warning clears an earlier error), active: `errlev` is raised, never
  lowered (`rule_ld_06()` returns the higher level in the corrected mode). The case
  of the bug - `No relocation bits`, then `out of date (warning)` - ends with exit
  status 1 and the output not executable, its bytes the same as the original's. One
  message changes with it: `error()` writes `ld:` only while `errlev` is 0, so a
  message after such a warning has none, as a message after an error never has (the
  original, its level back at 0, starts it with `ld:` again).
- **LD-08** (a text of 65,530 bytes or more wraps), active: the six bytes of "jmp $"
  are added by the original's own `add()`, which `middle()` hands to the rule, so a
  sum past 65,535 is `ld:text overflow` at level 1, as an overflow of pass 1 is - exit
  status 1, the output not executable, its bytes the same (the header still says
  the wrapped size). A text of 65,528 bytes (65,534 with the six) links as before.
- **LD-09** (`-i` and `-n` round a text of 65,468 bytes or more to 0), found with F2
  (below) and active: the 077 of `middle()`'s rounding to 64 bytes is added by
  `add()` as well, so a `-i` or `-n` link whose rounding passes 65,535 is a `text
  overflow` too - the same end as LD-08's. Without it LD-08's correction left `ld -i`
  with 65,468 to 65,529 bytes of text wrapping without a message, where the same link
  without `-i` is right or reported.
- **How `ld`'s corrections are checked** (new with F2):
  `tests/rules/check_corrected.py` links triggers of each active correction of `ld`
  (LD-06: five - an error then a warning, the warning twice, an error after them,
  and two links it must leave alone, a warning before an error and a warning alone;
  LD-08: five - a text of 65,530 bytes, three objects that add up to it, the same
  with `-i`, after an error, and 65,528 bytes, which it must leave alone; LD-09:
  three - 65,528 bytes with `-i`, three objects of 65,468 with `-n`, and 65,466 with
  `-i`, which rounds to 65,472)
  without a switch, with `-H`, with `-F` and with `MUTOS_MODE=corrected`: without a
  switch the original's end (exit status, whether the output is executable, the
  messages - pinned, and with `--realbin` the emulated original's), with `-F` the
  corrected mode's (pinned) and the end of a right link - exit status 0 exactly when
  every message is a warning, the output executable exactly then and as long as its
  header says -; the output's bytes the same in all four, `met` and `applied` in the
  rule log exactly where the end changes. `tests/rules/check_accounting.py`'s cases
  of LD-06, LD-08 and LD-09 check what the accounting asks of every rule (`-H` changes
  nothing, the corrected runs agree, a different end only with an `applied` entry,
  the output's bytes never). `tests/realbin/ldcmp.py cases` and `ldfuzz.py` take
  `--mode corrected` (in `make check-realbin`): the port in the corrected mode
  against the emulated original - a difference only in the exit status, the
  messages or the files' modes, and only with an `applied` entry of `ld` in the
  port's rule log ("corrected").
- **Three new bugs of the original `ld`** (`docs/MUTOS_ORIGINAL_BUGS.md`), each v7's
  own and run under the emulator: **LD-09**, `-i` and `-n` round the text to 64 bytes
  without `add()`'s check - 65,528 bytes with `-i` (or 65,468 from three objects with
  `-n`) link with exit status 0 and the header says text 0 (found measuring LD-08's
  limits); **LD-10**, `-D` without `-i` pads the data up to an address, not a size,
  so `tsize` bytes too little - a data symbol defined after it is "Multiply defined"
  (the existing case `-D` shows it), and without one the output is `tsize` bytes
  shorter than its header says, exit status 0 (`ld main.o foo.o -D 4000`: 14 bytes);
  **LD-11**, an object cut where one of its parts begins is read as if the part were
  empty - no message, the output short (cut inside a part: "Premature EOF"). LD-10
  and LD-11 came out of trying the test of a right link on `ldfuzz.py`'s random links
  (seeds 2 to 4, 1,500 each, plain and damaged); the rest it flagged there were
  damaged objects with an odd text size, read out of step as the original reads
  them, so the test stays with the triggers and the fuzz runs check the accounting.
  `ldcmp.py cases` has a case of each (and `-D -i`, which is right): 96 cases. LD-09
  is corrected with F2 (above), as a patch of its own; LD-10 and LD-11 are candidates
  for step F4.
- **Verified** - each of the three patches (LD-06, LD-08, LD-09, applied in that
  order) on a fresh clone of `5630a5a` with the ones before it: `make clean && make
  all` without a warning under `-std=c11 -Wall -Wextra -Wpedantic`; `make test` exit
  0, its output the same as before but for two lines (`check_accounting.py`'s "ld's
  cases", `check_corrected.py`'s triggers of `ld`) and, with LD-09,
  `check_rules.py`'s count (7 rules); `make check-docs` clean. The parts of `make
  check-realbin` for `ld`, on each: `ldtables.py --check-c`, `ldcmp.py goldens`
  (1,572/1,572 the same), `cases` (96: 94 the same, 2 refused), `ldfuzz.py` seed 1
  plain and `--mutate 0.5` (300 each: 294 the same, 6 refused), the same three with
  `--mode corrected` (cases: 1 corrected with LD-06, 2 with LD-08 - LD-06's case and
  `text 65530 (6 bytes wrap)` -, 4 with LD-09 - and the two cases of LD-09 -, 2
  refused, the rest the same; fuzz: 1 corrected, 6 refused, the rest the same, in
  the plain run, 6 refused and the rest the same in the damaged one),
  `check_rflag.py` (248/248), `check_corrected.py --realbin` (the triggers of `c1`
  emulated, `ld`'s five, ten and thirteen the emulated original's); and, with
  LD-06, `ldfuzz.py --mode corrected` on seeds 2 to 4, 1,500 cases each, plain and
  damaged: 41 corrected, no difference.
- **`make check-realbin` whole** (2026-11-09, after F2): on the fresh clone of
  `5630a5a` with the three patches, in a cloud session, two cores: exit 0, every
  check passed, 63 minutes. The numbers of the tools F2 did not touch are those of
  F1's run: `c1trees.py` 131/132 at depths 2-4 (1 refused on purpose), `c1fuzz.py`
  175 the same, 0 different; `c0cmp.py` 137/137; `cppcmp.py` 411/411; `cccmp.py`
  cases 175 of 177 (2 refused), `run` and `programs` 124/124; `ccfuzz.py` 1,000: 985
  the same, 15 refused; `c2cmp.py goldens` 396/396; `ascmp.py goldens` and `cases`
  as their pins; `asfuzz.py` 251 the same; `arcmp.py` 364 of 366 (2 refused);
  `libc.a` rebuilt the same; `makecmp.py` 430 of 457 and 312/312; `utilcmp.py`
  1,118 cases, 3,729 runs the same, none different; `edcmp.py` 244 cases, 225 the
  same, none different; `edfuzz.py` ed 400/400, em 380 the same; `check_root.py
  --realbin`; `check_corrected.py --realbin` (the nine triggers of `c1`, the 13 of
  `ld`). `ld`'s: as above.

### Step F3: the runtime measured (verified 2026-11-09)

What compiled code calls of `libc.a` without the programmer naming it - the
fourteen members of the plan - measured entry point by entry point against Python's
arithmetic. Nothing any tool writes changed; the result is the list the corrected copy
of step F3b is made from.

- **The checker** `tests/libc_runtime/rtcheck.py` (its `README.md`; `make
  check-runtime`, and in `make check-realbin`): the members (`aldiv`, `almul`,
  `alrem`, `ldiv`, `lmul`, `lrem`, `chkstk`, `convert`, `lconvert`, `dmath`, `stacks`,
  `stkmath`, `singles`, `doubles`, with `fperr`, `cret` and through `fltused` `atof`
  and `fltpr`) linked with `crt0.o` and a two-instruction `main` by `mutos_ld -i`;
  `tests/realbin/mutosemu.py` runs `crt0` up to `main`, and each of the 41 entry
  points is then called as compiled code calls it - arguments in AX, SI/DI or on the
  stack, the floating-point stack set up, a HLT as return address, the registers it
  must keep (SI, DI, BP; BX for the long helpers) holding a guard value; `__ovfl` and
  `__div0` stop the call ("SIGFPE"), an 8086 divide error too. The right result is
  C's on 32-bit longs and 16-bit ints, and the exact rational result rounded to the
  nearest 56-bit double (ties to even; 0 below the smallest, SIGFPE above the
  largest). Each bug of the original has a model that predicts its exact wrong
  result; a difference no model predicts is `UNEXPLAINED` (exit 1). Every entry
  point gets "ordinary" cases (floating magnitudes 2\*\*-40 to 2\*\*40, ints, longs
  and divisors of every length and sign) and "edge" cases (the limits, the smallest
  and largest doubles, zeros of every byte form, cancellation, powers of two next to
  operands 55 to 59 binary orders below, full and empty stacks, frames larger than
  the room below the stack pointer); the `layout` group links the runtime with up to
  36K of data before `fpstk`. `--archive` takes the members an archive has from it
  (the corrected copy of F3b, or the kernel's `arith.a`), `--fixed` drops the models
  of the bugs it corrects; `show` gives one call (the triggers in
  `docs/MUTOS_ORIGINAL_BUGS.md`).
- **Measured**: four seeds of 20,000 cases per entry point and set (`-n 20000
  --seed 1` to `4`), 3,745,620 calls - every result right or what a model predicts.
- **Wrong for ordinary values** (`docs/MUTOS_ORIGINAL_BUGS.md`; the share of
  `rtcheck.py`'s ordinary cases):
  - **L-01** `itof` (int to floating, `d = i`) is `itod`, the same routine:
    34 % of the ints become a double off in their low bytes (`1001` is
    1001.0000152590219); a float is right. Until now only `c1`'s folding was known.
  - **L-04** `ldiv`/`aldiv` 7 % - `ldiv` and `lrem` (`l / m`, `l % m`) are the code
    of `aldiv` and `alrem`, so `l / m` has the bug too: divisors 98304..131071 divide
    by their low word (`99999L / 100000` is 2), a negative one-word divisor gives
    ±65535 once the quotient reaches 65536, -2\*\*31 always; the remainder only for
    -2\*\*31 (and `-2**31 % 32768`).
  - **L-08** (new) the value of `l %= m` - `c1` reads DX:AX after `alrem` (`call
    Id`) - is wrong for every divisor outside -32768..32767 (35 %): the long way
    stores the remainder but leaves DX the divisor's high word, AX the remainder's.
  - **L-05** `dmul` 77 %, the products on the stack 76 to 86 % (`fmul`, `fmuld`,
    `fmuls`); a product is right when `dmul`'s `[si]` operand has a low word of 0,
    as a float has.
  - **L-11** (new) `ftol` raises SIGFPE from 2\*\*30 instead of 2\*\*31: `(long)1.5e9`,
    and `(unsigned)d`, which `c1` compiles through `ftol` (3 %).
- **Wrong only at the edges**: **L-03** `ftoi` - `(int)-32768.0` raises SIGFPE
  unless the word at address 8000 is 0x8000 (measured now); **L-10** (new) `fcmp`
  compares by `dsub`: `1e38 > -1e38` raises SIGFPE, different values below about
  1e-22 can compare equal; **L-12** (new) `incfpsp`/`decfpsp` compare `fpsp` signed: a
  program whose `fpstk` lands from 0x7fc0 to 0x8008 (about 32K of data before it)
  cannot compute in floating point; **L-13** (new) `chkstk` ignores the borrow of `sp
  - size`: a frame larger than the stack pointer's offset wraps round the segment;
  **L-14** (new, found by the 20,000-case runs) `dadd`/`dsub` drop an operand 57
  binary orders below the other - a power of two minus such a value stays the power
  of two (`2 - 1.5e-17` is 2), 5 of 300,000 ordinary additions and subtractions.
- **Not called by compiled code**: **L-09** (new) `fsubrs` subtracts the top from the
  eight bytes after its float operand (`mov di,si` for `mov si,di`); `c1` uses none
  of the reverse forms. **No value changed**: **L-02** `ltof(0)` leaves old bytes
  below its zero (measured now), which none of these routines reads.
- **Right**: `lmul`, `almul`, `ddiv`, the divisions and (but for L-14) additions and
  subtractions on the stack, `ftest`, `fneg`, `fldd`, `flds`, `fdup`, `fstd`, `fstdp`,
  `fsts`, `fstsp` (a float store keeps the double's high four bytes - truncates, as C
  allows), the floating-point stack's ninth push and an empty pop (SIGFPE), every
  routine's preserved registers, stack pointer and direction flag.
- Two comments of `src/mutos_cc/c1port/c1lib.c` described the ranges wrongly and are
  corrected (comments only): `c1_aldiv()`'s long way gives ±65535 once the quotient
  reaches 65536, not its low sixteen bits; `c1_ftol()` refuses from 2\*\*30, not
  2\*\*31.
- **For step F3b** (decision 14: the copy corrects the runtime bugs that compute
  wrongly in ordinary programs): L-01 (`convert.o`), L-04 and L-08 (`aldiv.o`,
  `ldiv.o`, `alrem.o`, `lrem.o`), L-05 (`dmath.o`), L-11 (`lconvert.o`). The edge
  bugs L-03, L-10, L-12, L-13 and L-14, L-09 (not called) and L-02 (no value) are the
  project owner's to choose (recommendation in `docs/TOOLCHAIN_PLAN.md`, F3b). The
  re-enactments in `c1` and `as` that would follow the copy in the corrected mode:
  `c1_itod()` (L-01), `c1_aldiv()`/`c1_alrem()` (L-04), `fltconst.c`'s product
  (L-05), `c1_ftol()` (L-11), `c1_dtoi()` (L-03) - done with F3b, 2026-11-11, as
  rules of `c1` and `as`. The kernel's `arith.a` was not in
  the tree then; `rtcheck.py --archive ~/sys/conf/arith.a long` shows whether its long
  helpers are `libc.a`'s. (The owner added it the same day,
  `tests/mutos1700_arith/`: they are, byte for byte - "Step F3b".)
- **Verified** on a fresh clone of `bd43454` with the patch: `make clean && make all`
  without a warning under `-std=c11 -Wall -Wextra -Wpedantic`; `make test` exit 0, its
  output line for line an unchanged clone's but for a temporary directory's name;
  `make check-docs` clean; `make check-runtime` exit 0 (every result right or
  explained); `make check-libcatof` 0 differences. **`make check-realbin` whole** on
  that clone, in a cloud session on two cores: exit 0, every check passed, 76 minutes,
  the numbers of F2's run - `c1trees.py` 131/132 at depths 2-4 (1 refused on purpose),
  `c1fuzz.py` 175 the same, 0 different; `c0cmp.py` 137/137; `cppcmp.py` 411/411;
  `ldcmp.py goldens` 1,572/1,572, `cases` 94 of 96 (2 refused; in the corrected mode
  4 corrected), `ldfuzz.py` 294 of 300 plain and damaged; `cccmp.py` cases 175 of 177,
  `run` and `programs` 124/124, `ccfuzz.py` 985 of 1,000; `c2cmp.py goldens`
  396/396; `ascmp.py` as its pins; `asfuzz.py` 251 the same; `arcmp.py` 364 of 366;
  `libc.a` rebuilt the same; `makecmp.py` 430 of 457 and 312/312; `utilcmp.py` 1,118
  cases, 3,729 runs the same; `edcmp.py` 244 cases, 225 the same; `edfuzz.py` ed
  400/400, em 380 the same; `check_root.py --realbin`; `check_corrected.py --realbin`
  (9 triggers of `c1`, 13 of `ld`) - and, new at its end, `rtcheck.py` (1,000 cases
  per entry point and set).

### Step F3b: the corrected copy of `libc.a` (verified 2026-11-09 and 2026-11-11; run on the A7100 2026-11-14)

Decided by the project owner on 2026-11-09, after step F3: the copy corrects
L-01, L-04, L-05, L-08 and L-11 (wrong in ordinary programs, decision 14) and
four of the edge bugs, L-03, L-10, L-12 and L-14; L-02, L-09 and L-13 stay, as
documented in `docs/MUTOS_ORIGINAL_BUGS.md`. The copy is the root's
`lib/fixed/libc.a`, and `ld`'s `-lX` takes `/lib/fixed/libX.a` first in the
corrected mode; a copy of the kernel's `conf/arith.a` is made from the same
sources (its long helpers measured by the owner the same day: the same
results as `libc.a`'s, L-04 and L-08 included).

- **The reconstructions** (`src/libc_fixed/orig/`, its `README.md`): the nine
  members with a correction - `aldiv.o`, `ldiv.o`, `alrem.o`, `lrem.o`,
  `convert.o`, `lconvert.o`, `dmath.o`, `stkmath.o`, `stacks.o`, all
  hand-written assembler - as sources that `mutos_as -C` assembles to the
  original members byte for byte (header, text, data, both relocation tables,
  the symbol table): drafted by `src/libc_fixed/objsrc.py` from the disassembly
  (capstone), spelled as the original assembler reads it, the symbol table's
  order kept by placing `.globl`/`.comm` lines, jump targets without a symbol
  labelled `L1`, `L2` ... (`-C` leaves them out), then annotated: a header and
  a comment per routine, and `| L-nn` at each bug's site. The drafts were
  exact for all nine at the first attempt but for the symbol order of two
  (`stacks.o`'s data in two parts, `dmath.o`'s local label for a target with a
  global one too).
- **The copy** (`src/libc_fixed/fix_archive.py`, run by `make`): the original
  archive with the members of `fixed/` assembled and replaced in place
  (`mutos_ar r`, the order and the old member's date kept), `__.SYMDEF` made
  anew by `mutos_ranlib`, the file's time that of the table; it refuses to
  replace a member that is not the original's byte for byte - so it corrects
  the kernel's `arith.a` too, if its long helpers are `libc.a`'s, and
  nothing else. With no `fixed/` source yet the copy is the original archive.
  `scripts/mutos_root.sh` puts it into the root as `lib/fixed/libc.a`.
- **The checks**: `src/libc_fixed/check_copy.py` (in `make test`) - every
  reconstruction byte for byte its member; every corrected source keeps its
  member's interface (the same global symbols, no new external reference);
  the copy has the original's members in its order, each the original's but
  the corrected ones and `__.SYMDEF`. `scripts/check_rules.py` - every line of
  `fixed/` that differs from `orig/` lies in a change marked with a correction
  of the new register of `docs/RULES.md` ("The corrected copy of `libc.a`"),
  and every row has its change and its entry in `docs/MUTOS_ORIGINAL_BUGS.md`.
  `tests/mutos_root/check_root.py` - `lib/fixed/libc.a` is the copy, with its
  time, and `ld -lc` takes it with `-F` only.
- **`ld`'s rule LIBC-F** (`src/mutos_ld/ldrules/libc_f.c`, hook in
  `getfile()`): in the corrected mode `-lX` opens `/lib/fixed/libX.a` under
  the root if there is one, logged `applied` (each of `ld`'s two passes),
  else the original's lookup; the messages still name `/lib/libX.a`. It
  accounts for a linked program that differs in `check_accounting.py`.
- **The corrections** (`src/libc_fixed/fixed/`, one patch each, the copy's
  register in `docs/RULES.md`; each checked with `rtcheck.py --archive
  mutos_root/lib/fixed/libc.a --fixed <the corrections>` - every result
  right but where a bug not corrected explains it):
  - L-03 (`convert.o`): `ftoi`/`dtoi` compare with the immediate 0x8000;
    -32768 to -32768.99... give -32768, the rest from 2\*\*15 SIGFPE (the
    original also raised SIGFPE for -32768.5 to -32768.99...). `rtcheck.py
    show` takes `--archive` too.
  - L-12 (`stacks.o`): `incfpsp` and `decfpsp` compare the stack's ends
    unsigned (`jae`, `jb`); a floating-point stack across address 0x8000
    works (`rtcheck.py`'s layout group: every placement from 0x7e00 to
    0x9000 right).
  - L-05 (`dmath.o`): `pmuld`'s a0\*b2 partial product from b2's word;
    every product of `dmul`, `fmul`, `fmuld` and `fmuls` correctly rounded
    (`atof`'s too, at run time).
  - L-14 (`dmath.o`): `dadd`/`dsub` let an exponent difference of 57
    through to the alignment (`cmp ah,*/39`), whose sticky bit rounds it;
    measured for differences 50 to 65 (6,000 additions and subtractions
    each, powers of two among the larger operands): every result correctly
    rounded.
  - L-08 (`alrem.o`): `alrem`'s long way leaves the remainder in DX:AX as
    well (`mov dx,ax` / `mov ax,di`); `rtcheck.py` models L-04's wrong
    remainders with L-08 corrected or not.
  - L-01 (`convert.o`): `itof`/`itod` clear AX before the store loop;
    each of the 65,536 ints converts exactly (measured under the emulator).
  - L-11 (`lconvert.o`): `ftol` converts 2\*\*30 to 2\*\*31 in magnitude
    without a shift and overflows from 2\*\*31, but for -2\*\*31 (to
    -2\*\*31-0.99...); 20,072 doubles measured, every result C's.
  - L-04 (`aldiv.o`, `ldiv.o`, `alrem.o`, `lrem.o`): the divisions' short
    path only for a divisor of 0 to 32767; every other divisor below
    2\*\*16 in magnitude (the remainders': from 32768) takes two `div`s
    once both operands are positive; from 2\*\*16 the sixteen steps,
    compared unsigned. `rtcheck.py`'s long group, seeds 1 to 3, up to
    20,000 cases per entry point and set: every result C's.
  - L-10 (`stkmath.o`): `fcmp` compares without subtracting (signs, then
    the words from the top, unsigned, reversed for negative values, every
    zero +0) and sets the flags and AH as before; no comparison raises
    SIGFPE or calls different values equal (`rtcheck.py`'s cases and
    120,032 pairs differing in one bit, every comparison right).
- **The copy checked as a whole** (`make check-runtime`, and in `make
  check-realbin`): `rtcheck.py --copy` - the copy with the models of the bugs
  its register names dropped; `-n 20000`, seeds 1 to 4 (3,745,620 calls):
  every result right but where L-02, L-09 or L-13 (not corrected) explains it,
  and `-2**31 / -1` (undefined in C). `tests/libc_runtime/linkcheck.py` - the
  122 linkable goldens of `tests/mutos_cc` linked with the original and with
  the copy: 73 the same image, the 49 others run under the emulator with the
  same exit status and output; `triggers/*.c`, nine programs, one per
  correction, compiled and linked by the port's `cc` and `cc -F` in the MUTOS
  root: the original's wrong result (or SIGFPE) with `cc`, C's with `cc -F` -
  the corrected mode's whole path, `ld`'s LIBC-F included.
- **The kernel's `arith.a`** (`tests/mutos1700_arith/`, added by the project
  owner the same day): its six long helpers are `libc.a`'s byte for byte;
  `make` builds the corrected copy `src/libc_fixed/arith.a` from it (the same
  members, order, dates, owners and modes, `aldiv.o`, `ldiv.o`, `alrem.o`,
  `lrem.o` replaced; no `__.SYMDEF`, as the original); `check_copy.py`
  checks it as the `libc.a` copy, `make check-runtime` measures both
  (`rtcheck.py --archive tests/mutos1700_arith/arith.a.base64.txt long`:
  L-04, L-08; `--copy src/libc_fixed/arith.a long`: every result C's).
  `docs/KERNEL_BUILD.md`, step 7: the copy in the working tree's `conf/`
  for a kernel with the corrected long helpers - the makefile names
  `arith.a` by path, which LIBC-F does not reach. `fix_archive.py` now keeps
  a replaced member's owner, group and mode as well as its date.
- **Verified** on a fresh clone of `e83785d` with the thirteen patches: `make clean
  && make all` without a warning; `make test` exit 0, its output an unchanged
  clone's with the new checks added (the copy, the root's `lib/fixed/libc.a`,
  LIBC-F, the copy's register); `make check-docs` clean (after `git add -A`);
  `make check-runtime` exit 0. **`make check-realbin` whole** on that clone, in
  a cloud session on two cores: exit 0, every check passed, 76 minutes, the
  numbers of F3's run (`c1trees.py` 131/132 at depths 2-4, `cppcmp.py` 411/411,
  `ldcmp.py goldens` 1,572/1,572, in the corrected mode `cases` 4 corrected,
  `cccmp.py` `run` and `programs` 124/124, `c2cmp.py goldens` 396/396, `asfuzz.py`
  251 the same, `arcmp.py` 364 of 366, `makecmp.py` 430 of 457 and 312/312, `ed`
  400 and `em` 380 of 400 the same, `check_root.py --realbin` and
  `check_corrected.py --realbin` passed - its triggers of `c1` and `ld` now linked
  with the copy under `-F`); at its end `rtcheck.py` on the original, `--copy`,
  both on `arith.a`, and `linkcheck.py` as above. Only `fix_archive.py`'s file
  time (not after now) and its docstring changed after that run; a third
  clone checked `git apply`, `make all`, `make test` and `make check-docs`.
- Found on the way: `mutos_as` takes numeric labels (`1:`, referenced `1f`,
  `1b` - its manual page describes them) and resolves a forward reference
  wrongly (`jns 1f` jumps to itself) and puts the label into the symbol table
  as `1:`; the original assembler has no numeric labels ("syntax error",
  under the emulator). The reconstructions do not use them (open item 8).

**Part 2, 2026-11-11: `c1` and `as` follow the copy.** Decided by the project
owner that day, from Claude's proposal: each corrected bug that a tool
re-enacts is a rule of that tool, named after the bug of `libc.a` - `c1`:
L-01, L-03, L-04, L-05, L-11; `as`: L-05 -, logged `applied` (`met` in the
original mode) only where the copy's result differs from the original's;
what the copy does not correct (L-06, L-07, the bytes of a zero) stays.
`docs/RULES.md`, "The tools follow the copy".

- **The rules** (one patch each): L-01 (`c1rules/l_01.c`, hook at the end of
  `c1_itod()`): the exact double - `d = 1001;` a `.float` constant,
  `double d = 1001;` `.double 1.00100000000000000e+03`. L-04 (`l_04.c`, hook
  after `lconst()`'s fold): C's quotient and remainder, `-2**31 / -1` -2\*\*31
  as the copy gives it - `99999L / 100000` is 0. L-03 (`l_03.c`, in
  `c1_dtoi()` for 2\*\*15 to 2\*\*16): `int i = -32768.0;` (to -32768.99...)
  is -32768, which the original mode refuses (its result depends on a word of
  `c1`'s data); every other value refused as SIGFPE. L-11 (`l_11.c`, in
  `c1_ftol()` from 2\*\*30): `long l = 1.5e9;` and -2\*\*31 folded, which the
  original mode refuses (SIGFPE); every other value refused. L-05
  (`c1rules/l_05.c` in `c1_atof()`, `src/mutos_as/asrules/l_05.c` in
  `assemble.c`, the first rule of `as` - `asrules/` now holds `as_mode`):
  `fltconst.c`'s new `flt_encode_with(..., FLT_LIBC_FIXED)`, the exact
  product rounded to nearest, ties even - `.float 1.26765060022822940e+30`
  is 2\*\*100, `00 00 00 e5`; 749 of `libcatof.py check`'s 8,357 texts change.
  `fltconst_test -F` converts that way.
- **What changed besides**: `c1`'s rule log keeps an entry met while an
  expression's leaf is read (a constant's conversion) until the statement
  that writes it is compiled, with its line (`c1_rule_mark(building)`);
  `scripts/check_rules.py` takes a rule's name per tool; the accounting
  (`check_accounting.py`) compiles the triggers of `check_corrected.py` too
  - and with them found that its ranges must be whole lines (an
  initializer's line starts with the label an operation before wrote) and
  joined where they meet (C1-02's triggers have hunks across two
  statements: an unaccounted difference since F1, in no source of the
  accounting until now), and that a statement the original refuses runs to
  the end of the file; `x86sim.py` reads an int's and a long's initializer
  (`_i:/8000`, `.word /5968,/2f00`); `check_corrected.py` takes a trigger
  the original's `c1` refuses ("cc: ...").
- **The checks**: `check_corrected.py` - five new triggers (L-01, L-03, L-04,
  L-05, L-11): the original's values or refusals without a switch, C's with
  `-F`, under `x86sim.py` and, with `--realbin`, linked (the copy with `-F`)
  and run under the emulator with and without `c2`. `fltmodel.py check
  --copy` (in `make test`): `fltconst_test -F` against the independent model
  with the exact product, 2,107 texts (20,107 measured): no difference.
  `libcatof.py copy` (in `make check-libcatof`): `atof()` linked with the
  copy's members under the emulator against `fltconst_test -F`, 7,588 texts
  compared, none differs; the copy's `dmul` against the correctly rounded
  product, 3,000 pairs; the copy's `ecvt()` the original's on 5,731 values -
  `c1`'s printing needs no rule. `tests/libc_runtime/foldcheck.py` (in `make
  check-runtime`): programs whose initializers `c1` folds - long `/` and `%`,
  int to double, double to int, double to long - and that compute the same
  at run time, with `cc` (the original `libc.a`) and `cc -F` (the copy):
  every folded value the computed one (300 per kind, also 2,000 with seed
  2); int to double in the corrected mode only - in the original mode the
  folded double goes through `c1`'s 18-digit text and the assembler's
  `atof()`, which gives 777's back one unit below `itof(777)`.
- Found with it: the text of 2\*\*127, `.double 1.70141183460469232e+38`,
  was one unit below the largest double with the original's product and is
  0 with the exact one - L-06's wrapped exponent, which the copy keeps
  (`docs/MUTOS_ORIGINAL_BUGS.md`, L-06).
- **Verified** 2026-11-11: each of the eight patches (with those before it)
  on a clone of `1b15f29` - `make clean && make all` without a warning, `make
  test` exit 0 (its output an unchanged clone's with the new checks' lines),
  `make check-docs` clean, `check_corrected.py --realbin` passed, from patch
  19 on `foldcheck.py` too. The whole series: `make check-runtime` and `make
  check-libcatof` exit 0, `check_accounting.py --fuzz 400 --seed 3 --full`
  every difference accounted for. **`make check-realbin` whole** on a fresh
  clone with the series, in a cloud session on two cores: exit 0, every
  check passed, 68 minutes (with another job beside it), the numbers of
  F3b's first run (`c1trees.py` 131/132 at depths 2-4, `cppcmp.py` 411/411,
  `ldcmp.py goldens` 1,572/1,572, in the corrected mode `cases` 4
  corrected, `cccmp.py` `run` and `programs` 124/124, `c2cmp.py goldens`
  396/396, `asfuzz.py` 251 the same, `arcmp.py` 364 of 366, `makecmp.py`
  430 of 457 and 312/312, `ed` 400 and `em` 380 of 400 the same,
  `check_root.py --realbin` passed), `check_corrected.py --realbin` with its
  14 triggers of `c1` - the five new ones linked with the copy under `-F` -
  and 13 of `ld`, and at its end `rtcheck.py` (the original, `--copy`, both
  on `arith.a`), `linkcheck.py` and `foldcheck.py`. Only comments,
  docstrings and documents changed after that run. Without a switch every
  output is the original's (the goldens; the accounting's `-H` and
  no-switch runs).
- **The check on the hardware** (the plan's last check of F3b: a program
  linked with the copy by the original `ld`): its kit,
  `tests/libc_runtime/hwkit.py` (2026-11-11; its `README.md`, "The check
  on the hardware") - the nine triggers, the copy as `fixlibc.a` and
  `hwcheck.sh` for the hardware's `sh`: `cc -c`, then `ld -X /lib/crt0.o
  -o N.H [-i] N.o -lc` and the same with `fixlibc.a` alone for `N.F`, both
  run, every file compared with the kit's `expect/`. The prediction,
  verified 2026-11-11 on `6e954a7`: the original `cc`'s chain and the
  original `ld` under the emulator make what `mutos_cc -c` and `mutos_ld`
  make, `mutos_cc -F` makes the same `N.F`, the original `ld` with the
  copy's table of contents out of date warns and links the same `N.F`, and
  every image ends as its trigger says (with `/lib/libc.a` the original's
  results - 0, 2 or SIGFPE -, with the copy C's). **The run on the
  hardware (the owner's A7100 with the NEC V30 under MUTOS 1700,
  2026-11-14): passed, all of it as predicted** - the log is `tests/libc_runtime/hwlog_2026-11-14.txt`.
  The nine status lines are the predicted ones (with `/lib/libc.a` 0, 136,
  2, 0, 0, 136, 136, 136, 0; with the copy 1, and 0 for `l04_ldiv`), the
  shell's status for a program killed by SIGFPE is 136 and its message
  "Floating exception - core dumped" (four times, for `l03_ftoi`,
  `l10_fcmp`, `l11_ftol`, `l12_fpstk` with `/lib/libc.a`; none with the
  copy), and the script's two last lines are `statuses: as expected` and
  `files: every .o, .H and .F as expected`: each of the 27 files the
  hardware's `cc` and `ld` made is the emulated originals' byte for byte.
  So the copy links with the original `ld` and corrects the nine bugs on
  the hardware (decision 14), and the emulator's `cc -c` and `ld` are
  confirmed on these nine programs. The machine's CPU is the V30 (its 8086
  is no longer available, the owner 2026-11-14), the emulator's an 8086:
  the V30 computes these programs as the 8086 does, the four divide
  errors included. The log has no "out of date" warning
  of `ld`: `fixlibc.a` evidently arrived with its file time kept, and `ld` read
  it through its table of contents - the member-by-member reading of an
  archive out of date is so measured under the emulator only.

### Step V1: V30-PUSH, a constant pushed (verified 2026-11-14)

The first of the three V30 rules (`docs/TOOLCHAIN_PLAN.md`, section 7.4;
`docs/RULES.md`, "The V30 rules"). Under `-1`, `c2` writes `push *n.` or `push
#...` for `mov r,`constant / `push r`; without `-1` every output is as before.

- **The rule** (`src/mutos_cc/c2rules/v30_push.c`, hooked in `pushopt()`,
  `c2port/c21.c`): the original makes `mov r,x` / `push r` into `push x` when `r`
  is not read before it is written again, but leaves a pair with a constant `x`
  before it looks. The port now notes the constant, lets the original's own loop
  see whether `r` is read again - which changes nothing - and asks the rule only
  where the push would be made: under `-1` it is made. `*n.` only for `n` from
  -128 to 127 (`mutos_as` encodes `push *n.` as 6A ib, sign-extended; `c1` writes
  no other `*n.`), `#...` as 68 iw, an address with its relocation.
- **`c2`'s rules directory** (`src/mutos_cc/c2rules/`): `c2rules.c`, the rule log
  of `c2` - an entry waits for `output()` to write its node (`out=` the node's
  line; `c2_outpos` counts the bytes `putc()` gives the standard output) -, and
  one more entry per rule and function, `out=` the whole function, `chunk=1`.
  That is what the accounting found necessary: `c2`'s passes run again after the
  rule, and with one node where there were two they may shorten a branch, move
  another block or turn a branch around (in 5 of 600 generated programs of
  calls). Within a function a rule was applied in, `c2`'s output may differ
  anywhere; outside it nowhere.
- **`x86sim.py` runs `c2`'s output** (new): its branch names (`br`, `j`, `je` ..
  `jae`), two registers in an address (`(bx)(si)`), `c2`'s spelling of the frame
  comments, and the address of an element (`#4.+_ga`). Of 1,500 `fuzz_c.py`
  programs, `c2`'s code computes what `c1`'s does in all but three, which meet
  C1-01 (the stale flags after `~` differ once `c2` has moved the code).
- **`tests/rules/check_v30.py`** (new, in `make test`; with `--realbin` in `make
  check-realbin`): seven triggers of V30-PUSH - C's value with and without `-1`,
  the pinned number of pushes, as many `applied` entries and `as`'s report; the
  cases where the rule must not apply (one constant for two arguments, a long
  constant with `cwd`); the `-1` code refused as 8086 code by `x86sim.py` and by
  `mutos_as` without `-1` -, and generated programs: 300 of calls (functions
  called with constants of every kind, in conditions, loops and both arms of an
  `if`) and 300 of `fuzz_c.py`, the same values with `-1` as without. Run once
  with `--calls 1500 --fuzz 1500 --seed 2`: no difference; `-1` made 88,847 pushes
  of a constant there, the text 10.0% smaller (1,311,954 to 1,181,336 bytes), the
  V30 clocks 2.7% fewer.
- **The accounting** (`check_accounting.py`) takes the triggers of
  `check_v30.py` and 40 of its programs of calls (`--calls N`); run once with
  `--fuzz 200 --calls 600 --seed 5 --full`: every difference accounted for.
- **The gain on kernel code**: the five kernel sources of
  `tests/mutos_as/kernel_nonopt/` (`amx`, `bus`, `intr`, `lp_AC`, `sys1`) through
  `c2 -1` and `as -1`: 176 pushes of a constant (114 of a byte), the text 12,296
  to 12,016 bytes (2.3%); the kernel C sources of the tree with `cc -O -c -1`:
  321 pushes, 25,520 to 25,010 bytes (2.0%) - 13 sources, as counted again with
  step V2. The whole kernel is for step V4, on
  the owner's machine.
- **Checked**: `make test`; `make check-docs`; `make check-realbin` on this
  change: exit status 0, 86 minutes on two cores (`c2cmp.py` and `c2fuzz.py` among it: without `-1` the port
  is the original still).

After step V1: `mutos_as` encoded `push *n.` for an `n` outside -128 to 127 as 6A with the low
byte, without a message (`push *200.` pushes -56); `c2` never writes one (the
rule leaves such a pair). By the owner's decision of 2026-11-14 `mutos_as -1`
now refuses it ("push of a byte constant (*n) outside -128 to 127: it is pushed
sign-extended; write #n for the word"; `encode.c`, in pass 2, where the value is
known; `tests/mutos_as/check_switches.sh`). `push_imm_test.s` lost its `push */80`
(15 pushes; object and report recorded anew). `imul r,x,*n.` (6B ib) took the
low byte of any `n` in the same way (`imul cx,ax,*200.` multiplied by -56;
`tests/mutos_as/v30_speculative/README.md`, finding 1). By the owner's decision
of the same day `mutos_as -1` refuses that too ("imul by a byte constant (*n)
outside -128 to 127: it is multiplied sign-extended; write #n for the word";
`encode_imul_imm()`, in pass 2; `check_switches.sh`). In `imul_imm_test.s` the
`imul cx,ax,*200.` became `imul cx,ax,*-128.` (19 `imul` still; object recorded
anew). Step V3's rule, which writes that form, has to keep to the range.

### Step V2: V30-SHIFT, a register shifted by a constant (verified 2026-11-14)

The second of the three V30 rules (`docs/TOOLCHAIN_PLAN.md`, section 7.4;
`docs/RULES.md`, "The V30 rules"). Under `-1`, `c1` writes `sal r,*n.` (`sar`,
`shr`) for `mov cx,*n.` / `sal r,cl`; without `-1` every output is as before.

- **The rule** (`src/mutos_cc/c1rules/v30_shift.c`, hooked in `cexpr()`,
  `c1port/c10.c`, where C1-06 and C1-01 are): the rows of a shift by an
  addressable count are `movB2 cx,A2` / `IB1 R,cl` (the value) and, for `=<<` and
  `=>>`, the same with `A1` or `#1(R*)` for the destination. For a count that is
  a constant from 3 to 15 - 0 is folded, 1 has its own row, 2 becomes two shifts
  by 1 - and a shift of a register (the row's `R`, or its `A1` when that is a
  register variable) the row is used without the load and with `A2` for `cl`.
  `c1tab.c` is generated from the binary and stays as it is: the row is
  rewritten when it is matched, once, and kept. The shift by a constant gives
  the result and the flags of the shift by CL with that count (`c1` branches on
  them: `if (a << 4)`); CX is not loaded, which `c1` never relies on.
- **A shift in memory is left** (`g <<= 3`, `*p >>= 4`, a local): `c2`'s
  `toofar()` takes any shift for 4 bytes, the length of the count's text - right
  for the 8086, whose shift is 4 bytes at most, and safe for `sal r,*n.` (3).
  But `sal _g,*n.`, with a word of address, is 5 bytes. Tried by hand: 27 of
  them in an `if` are 135 bytes, `c2` counts 108 and makes the branch over them
  short, and `mutos_as` writes a displacement that does not reach (the original
  `as` would refuse it, "Short jump out of range"; `mutos_as` had no such check then -
  it has since 2026-11-15, Milestone 2 above). So the rule
  keeps to registers; the `c2` output of the kernel's 62 sources has no shift in
  memory by `cl` at all (215 shifts by `cl`, all of a register, 208 of them
  after `mov cx,*n.` with n from 3 to 15).
- **`mutos_as`: the length of a shift by a constant** (found here, corrected
  first, a patch of its own). `encode_group2()` took every count for 1 in pass
  1, which does not evaluate expressions: `sal ax,*3.` counted as 2 bytes and
  was written as 3, so every label after one was a byte low and a branch to it
  landed a byte before its target. Nothing had assembled the form with a label
  behind it. A count made of numbers is now evaluated in pass 1 (`const_value()`);
  a count with a symbol in it is taken for 1 there and refused in pass 2 if it
  is not ("shift by a count that is not a number and not 1: its length is not
  known in pass 1; write the number") - the corpus has none.
  `tests/mutos_as/check_switches.sh` compares the bytes of a branch back over
  `sal ax,*3.` and over `sal _g,*7.`.
- **`tests/rules/check_v30.py`**: six triggers of V30-SHIFT, each compiled without
  `-O` (`c1`'s code) and with it - the three shifts; the ends of the range (3 and
  15 shifted by a constant, 2 and 16 not); register variables shifted in place
  and the value of one; shifts in memory, left; branches on a shift's flags; a
  char widened and a product by 8 under an index - with C's value, the pinned
  number of shifts, the rule log's entries and `as`'s report, and with
  `--realbin` linked and run under `mutosemu.py`. New generated programs of
  shifts (`--shifts N`, 300 in `make test`): counts from 0 to 17 and variable
  ones, ints, unsigneds, a char, register variables, values, assignments,
  conditions and indices, compiled with and without `-O`. `fuzz_c.py`'s programs
  are compiled without `-O` too (every other one). Run once with `--calls 300
  --shifts 1500 --fuzz 1500 --seed 2`: no difference; in the programs of shifts
  `-1` made 79,098 shifts by a constant, the text 9.0% smaller (1,823,550 to
  1,659,802 bytes), the V30 clocks 4.5% fewer.
- **The accounting** (`check_accounting.py`) takes the new triggers and as many
  programs of shifts as of calls (`--calls N`); run once with `--fuzz 200 --calls
  300 --seed 5 --full`: every difference accounted for.
- **The gain on kernel code**: the 13 kernel C sources of the tree with `cc -O
  -c -1`: 59 shifts by a constant besides the 321 pushes, the text 25,520 bytes
  without `-1`, 25,010 with V30-PUSH alone, 24,888 now (2.5%).
- **Checked**: `make test`; `make check-docs`; `make check-realbin` on this
  change: exit status 0, 63 minutes on two cores (the 13 triggers of both rules
  linked and run under `mutosemu.py` among it).

### Step V3: V30-IMUL, a product by a constant (verified 2026-11-15)

The third and last of the three V30 rules (`docs/TOOLCHAIN_PLAN.md`, section 7.4;
`docs/RULES.md`, "The V30 rules"). Under `-1`, `c1` writes `imul ax,*n.` or `imul
ax,#n` for `mov cx,*n.` / `imul cx`; without `-1` every output is as before.

- **The rule in `c1`** (`src/mutos_cc/c1rules/v30_imul.c`, hooked in `cexpr()`,
  `c1port/c10.c`, after V30-SHIFT): the rows of `*` and `=*` for a right operand
  that is a constant or a register variable are `mov ax,`left / `movB2 cx,A2` / `I
  cx` (and, for `=*`, the store). For a constant the row is used without the load
  and with `ax,A2` for `cx` - five templates, rewritten when matched, `c1tab.c`
  untouched. `c1` writes a constant from -128 to 127 as `*n.` (6B /r ib, 3 bytes)
  and any other as `#n` (69 /r iw, 4 bytes), which is the range `mutos_as` keeps
  the byte form to. The low word of the product in AX is the same; CX is not
  loaded and DX not written - `c1` reads neither after a product (a long product is
  `lmul`'s) -, and it tests a product with `or ax,ax`, not by the flags. Left as
  they are: a product by a variable or a register variable, a power of two (a
  shift), a long, and a byte instruction (`imulb`).
- **The rule's half in `c2`** (`src/mutos_cc/c2rules/v30_imul.c`, hooked in
  `toofar()`, `c2port/c21.c`): `c2` takes `imul ax,*30.` for the 8086's `imul` of
  one operand, `ax` - right for what it reads and changes (AX read and written; DX
  taken as written, which it is not: less known than true) -, but as 2 bytes when
  it measures a branch. Under `-1` the hook adds the constant's bytes (and, for
  the form with three operands, which `c1` does not write, the middle operand's
  displacement). Without `-1` `c2` counts as the original. Shown by
  `check_v30.py`'s `lengths()`: a branch over ten products by a word (130 bytes)
  stays long with `-1`; `c2` without `-1` on the same code of `c1` makes it short
  (it counts 110), and `mutos_as` refuses that branch - the check of 2026-11-15
  under every length `c2` counts.
- **`tests/rules/check_v30.py`**: six triggers of V30-IMUL, each compiled without
  `-O` and with it - a byte, a word, a negative constant, an unsigned and a char;
  the ends of the byte (-128 and 127 `*n.`, -129 and 129 `#n`, 128 a shift);
  products in place (a register variable, a file-scope int, through a pointer, an
  element); the products left; a product tested, compared and under the index of
  an array of structures; the branch over ten products. New generated programs of
  products (`--products N`, 300 in `make test`): constants of every kind and
  variables as factors, ints, unsigneds, a char, register variables, `=*` in
  memory, conditions, structures under an index, `if`s and loops around them.
  The report of `as` is compared as a whole now (a trigger of one rule may meet
  another). `x86sim.py` takes a member of an element as an address
  (`28.+_a(bx)`). Run once with `--calls 300 --shifts 1500 --products 1500 --fuzz
  1500 --seed 2`: no difference; in the programs of products `-1` made 125,655
  80186/V30 instructions, the text 8.4% smaller (2,350,758 to 2,153,028 bytes),
  the V30 clocks 12.5% fewer.
- **The accounting** (`check_accounting.py`) takes the new triggers and as many
  programs of products as of calls and of shifts (`--calls N`); run once with
  `--fuzz 200 --calls 300 --seed 5 --full`: every difference accounted for.
- **The gain on kernel code**: the 13 kernel C sources of the tree with `cc -O -c
  -1`: 210 products by a constant besides the 321 pushes and 59 shifts, the text
  25,520 bytes without `-1`, 24,888 with the first two rules, 24,574 now (3.7%).
  `09_amx.c` alone has 162 of the products (7,644 to 7,256 bytes).
- **Checked**: `make test`; `make check-docs`; `make check-realbin` on this
  change: exit status 0, 92 minutes on two cores that other runs shared (the 19 triggers
  of the three rules linked and run under `mutosemu.py`, `ascmp.py`'s 17 new cases of
  short jumps, `c2cmp.py` and `c2fuzz.py` among it: without `-1` `c2` is the original
  still).

**A shift in memory stays as it is** (the owner's decision of 2026-11-15, after
step V3): V30-SHIFT keeps to registers. The change was built and measured - the
rule without its condition, and a half in `c2` counting the fifth byte of `sal
_g,*n.` in `toofar()` - and passed (1,500 programs of shifts, 1,500 of
`fuzz_c.py`, no difference), but it gains nothing in the kernel (no such shift in
it; 24,574 bytes either way) and 8 places at most in the 28 Version 7 tool sources
of `v7/` that compile, 2 bytes and 4 clocks each, against a second half of the
rule to keep and to prove on the hardware. It was in the tree for one commit
(`d26ee1c`, with step V3) and is taken out again; `stepV3_03_shift_mem_optional.patch`
of that day has it.

### Step V4: the 80186/V30 code on the hardware - the kit (verified 2026-11-15, its clock 2026-11-28; run on the A7100 2026-11-21 and 2026-11-28; the kernel with `-1` booted 2026-11-28)

The plan's last step of stage V (`docs/TOOLCHAIN_PLAN.md`, section 7.4): probes of
each form with edge values, a program per rule that prints its values, the kernel
built with `-1`, the gain measured. The hardware has no tool that takes `-1` - the
original `as` has none of the 80186 instructions -, so everything is built by the
cross toolchain and the kit carries linked programs. The kit and its prediction are
done (2026-11-15), and so is its run on the owner's A7100 (NEC V30, 2026-11-21, below);
the kernel built with `-1` booted and worked there on 2026-11-28, and the kit ran under
it ("The kernel with `-1`", below). **V4 is done.**

- **The kit** (`tests/rules/v30kit.py [--out DIR] [--tar FILE]`, by default `v30kit/`,
  ignored by git): `probe.v`; the programs `pushO`, `shift`, `shiftO`, `imul`, `imulO`,
  each as `N.8` (8086 code, `cc`) and `N.v` (V30 code, `cc -1`; the `O` ones with `-O`
  - V30-PUSH is `c2`'s rule, the other two are `c1`'s and go both ways); the timing
  programs `bpush`, `bshift`, `bimul` (`.8` and `.v`); `v30check.sh` for the
  hardware's `sh` (`sh v30check.sh >log 2>&1`), which runs them all and compares what
  they print with `expect/`; `README` with the tables; `src/`, the sources, for
  reading. Two builds give the same kit byte for byte.
- **The probes** (`probe.v`): 287 routines, one for each form the rules write,
  assembled by `mutos_as -1` - 23 pushes (`push *n.` from -128 to 127, `push #n`,
  `push #`address), 234 shifts (`sal`, `sar`, `shr` of each of AX, BX, CX, DX, SI, DI
  by each count from 3 to 15), 30 products (`imul ax,*n.`, `imul ax,#n`). The driver
  (C, 8086 code) calls each with 19 edge values (a push once) and with the six
  arithmetic flags all clear and all set beforehand, and prints the result, the flags
  the NEC manual defines for the form (push: all six, unchanged; a shift: CY, P, Z, S;
  `imul`: CY, V) and how many of the other registers changed (none: CX not loaded, DX
  not written; for a push the stack pointer's step) - 10,078 lines. Beside each
  routine its twin, the 8086 sequence the rule replaces (`mov cx,*n.` / `sal r,cl`
  ...): the driver counts on the standard error in how many of the 8,596 pairs of
  calls the result or any of the six flags differs, the undefined ones included -
  none under the emulator; what the V30 does with the flags a form leaves undefined
  is for the record (`c1`'s code reads none of them but through C1-15).
- **A program per rule**: `pushO` - twelve functions of calls with constants of every
  kind (bytes, words, characters, addresses, strings), variables and calls as
  arguments, in conditions and loops: 900 pushes of a constant, 190 lines; `shift` -
  every count from 1 to 15 of an int, an unsigned, a char and register variables, as
  values, in place, as conditions and under an index, for 25 values: 221 shifts by a
  constant, 3,375 lines; `imul` - 27 constants (bytes, words, negative ones, the ends
  of the byte) times an int, an unsigned, a char, a register variable, in place (a
  register, a file-scope int, through a pointer, an element), tested, compared, and
  under the index of arrays of structures: 316 products, 4,750 lines.
- **The timing programs**: a loop of the rule's instructions each, which prints a sum
  (compared) and the seconds `time()` measured (to the log). `x86sim.py` counts the V30
  clocks of one turn with and without `-1`; the number of turns is set so that the 8086
  code takes 40 seconds by its clocks at 15 MHz, the clock of the owner's V30 (`--mhz`;
  until 2026-11-28 the A7100's original 4.9152 MHz - "The kit since 2026-11-28",
  below). Predicted gain: `bpush` 4.2%, `bshift` 12.5%, `bimul` 27.5% (27-31 instead of
  38-42 seconds).
- **The prediction.** What a program must print is computed in Python - for the
  probes from the forms' definitions, for the programs from the sources' arithmetic
  on 16 bits -, not by the compiler under test; and every program, as 8086 code and
  as V30 code, prints exactly that under `tests/realbin/mutosemu.py`. Checked besides:
  `mutos_as` without `-1` refuses each module of the probes; each `N.v` has its rule's
  instructions and each `N.8` none; every 80186/V30 instruction in the kit's programs
  and in the 13 kernel sources of the tree (`cc -O -S -1`: 321 pushes, 59 shifts, 210
  products) is one of the probed forms. A disagreement writes no kit.
  `v30kit.py --check` is the prediction alone (in `make check-realbin`).
- **`v30check.sh` tried on the host**: under `dash`, with the emulator standing in
  for each program - `probe.tw: as expected`, every exit status 0, `values: every
  output as expected`; with a changed line in `expect/probe.out` and in
  `expect/imulO.out` it reports `probe.out`, `imulO.o8` and `imulO.ov` as `DIFFERENT`.
- **Found on the way**: the probes as one module are 36,900 bytes of text, which the
  original `ld` cannot link (LD-07; `mutos_ld` refuses it) - they are five modules,
  each with its part of the driver's table, which the link order makes one. And
  `-32768` as an argument is a long (two words pushed): the generated calls have no
  such constant.
- **The kernel with `-1`** (`docs/KERNEL_BUILD.md`, step 8): `make CFLAGS="-c -O
  -K1024 -1"` with the unchanged makefile, `scripts/v30report.py` (new) sums the
  reports of `as` in the build's log. Tried here on seven of the kernel sources of
  the tree through the kernel's makefile (`v24`, `amx`, `v30ide`, `prim`, `pipe`,
  `nami`, `fio`): without `-1` the seven objects are `kernel_opt/`'s (`kcmp.py`:
  `same`), with it 443 80186/V30 instructions (push 217, shift 33, imul 193), `amx.o`
  7,644 to 7,256 bytes of text.
- **Checked**: `make test`; `make check-docs`; `v30kit.py --check`. No tool's source
  changed, so the whole `make check-realbin` was not run again (its new line is that
  check).
- **The run on the A7100 (reported 2026-11-21)**: the owner's machine, its NEC V30 at
  15 MHz (a clock of 67 ns) and its memory with 3 or 4 wait states (a bus cycle of 7
  clocks at best), under MUTOS 1700; the kit unpacked on Linux and copied onto a
  v7-formatted CF card, read through the machine's IDE interface. The log, the times
  and the owner's checks are `tests/rules/hwlog_2026-11-21.txt`.
  - **Every value as predicted.** `probe.out`, `probe.tw` and the sixteen `N.o8`/`N.ov`
    are `expect/`'s byte for byte (compared on the host); every exit status 0. So all
    287 forms compute as defined on the V30, defined flags included, and `probe.tw`
    has no difference at all in the 8,596 pairs: the V30 sets even the flags a form
    leaves undefined as its 8086 twin does - as the emulator does.
  - **The log said `DIFFERENT` for every file all the same**: `expect/` had arrived
    empty (`ls -l expect`: `total 0`; `cmp: cannot open expect/probe.out`), and `cmp
    -s` had hidden why. The kit's script runs `cmp` without `-s` since, so the reason
    is in the log, and its README says that `expect/` must arrive with its files.
  - **The times** (user time of MUTOS's `time`, in tenths of a second; the programs'
    own `time()` seconds as well in the log):

    | program | 8086 code | V30 code | gain measured | predicted (manual, 4.9152 MHz) | bus model (15 MHz, 3 wait states) |
    |---|---|---|---|---|---|
    | `bpush` | 23.0 s | 22.4 s | 2.6% | 4.2% (40 / 38 s) | 2.2% (24.7 / 24.2 s) |
    | `bshift` | 21.1 s | 18.0 s | 14.7% | 12.5% (40 / 35 s) | 13.4% (20.6 / 17.8 s) |
    | `bimul` | 15.6 s | 13.6 s | 12.8% | 27.5% (38-42 / 27-31 s) | 27.2% (15.1-16.5 / 10.8-12.2 s) |

    The kit's prediction assumed the A7100's original clock, 4.9152 MHz, and memory
    without wait states; hence its seconds. `tests/rules/v30bus.py` (new) runs one
    turn of each timing program under the emulator, instruction by instruction, and
    counts the NEC manual's clocks with a 6-byte queue, a bus cycle of 4 + 3 clocks
    for each word fetched and each data transfer, and the queue emptied by a taken
    branch. It gives five of the six times within 8% (`bpush` 7-8% slow, `bshift`
    within 3%, `bimul.8` within its range) and the gains of push and shift: at 3.5
    clocks a byte of code, the short instructions wait for the bus, and a rule gains
    by the bytes it saves about as much as by the clocks. (With 4 wait states the
    model is 10-22% too slow for `bpush` and `bshift`.)
  - **`imul r,r,imm` is slower than the manual says.** `bimul.v` took 13.6 s, 1.4 s
    above the model's highest (12.2 s); the model gives 13.6 s when the form takes
    about 9 to 12 clocks more than the manual's 28-34 (36-42 with a word), as the
    data fall in its range -
    `v30bus.py --imul3 12`. `imul cx` of the 8086 code, 41-47 clocks, fits as
    printed. So V30-IMUL gains about half of what was predicted - still 12.8% in a
    loop of products. One program says it; a timing kit that measures each form
    alone would confirm it - asked for by the owner the same day: step V4b below.
  - In the second run `bimul.v`'s `real` was 19.0 s against its user time of 13.6 s
    (something else ran meanwhile); its user time is the one compared, and agrees
    with the first run (14 seconds by `time()`).
- **The kit since 2026-11-21**: `v30check.sh` runs `cmp` without `-s` and the timing
  programs under `time`; the README says so. The programs and `expect/` are the same
  as in the run (two builds still give the same kit byte for byte). Tried on the host
  under `dash` as before, with the emulator for each program and a stand-in for
  `time`: `values: every output as expected`; with `expect/` empty every file is
  reported with `cmp`'s "No such file or directory", with a changed line with the
  character and line where it differs.
- **The kit since 2026-11-28: the V30's clock** (the owner: the V30 in the A7100 runs at
  15 MHz). `v30kit.py` still counted with the A7100's original 4.9152 MHz (`HZ =
  4915200`), for the turns of the timing programs and for the seconds of its README,
  though `v30bus.py` and `v30time.py` have counted with 15 MHz since 2026-11-21. Now
  `MHZ = 15.0`, and `--mhz F` takes another clock. The turns grow by the ratio, 3.05:
  `bpush` 304 to 929, `bshift` 878 to 2,678, `bimul` 702 to 2,142; the README's seconds
  stay what they were (40 / 38, 40 / 35, 38-42 / 27-31 - now at 15 MHz, memory without
  wait states), and so do the predicted gains. Of the kit only the README and the six
  timing programs change (the number in `work()`); `probe.v`, the ten programs of the
  rules, `expect/` and `v30check.sh` are the run's of 2026-11-21 byte for byte. On the
  machine, the times of 2026-11-21 scaled by the turns: about 70 / 68 s (`bpush`),
  64 / 55 s (`bshift`), 48 / 42 s (`bimul`), the six runs some six minutes. `v30bus.py`'s
  `TURNS` stay the 2026-11-21 kit's, to which its measured times belong. Checked:
  `v30kit.py --check --seconds 2`; the kit built twice, the same byte for byte, and
  against the kit before the change; `make test`; `make check-docs`.
- **The run of the kit of 2026-11-28 on the A7100** (reported 2026-11-28, under the
  kernel built with `-1` - step 7.3 of its guide, "The kernel with `-1`" below; the log
  is `tests/rules/hwlog_2026-11-28.txt`): `probe.tw: as expected`, every exit status 0,
  `values: every output as expected` - `expect/` arrived with its files this time (the
  ten files sent back are `expect/`'s byte for byte). The times, by user time:

  | program | 8086 code | V30 code | gain | the run of 2026-11-21 scaled by the turns |
  |---|---|---|---|---|
  | `bpush` | 70.0 s | 68.2 s | 2.6% | 70.3 / 68.5 s, 2.6% |
  | `bshift` | 64.2 s | 54.9 s | 14.5% | 64.4 / 54.9 s, 14.7% |
  | `bimul` | 47.5 s | 41.3 s | 13.1% | 47.6 / 41.5 s, 12.8% |

  Each within 0.5% of the first run scaled by its turns (×3.05), as the kit's
  description of 2026-11-28 expected (about 70 / 68, 64 / 55, 48 / 42 s); the six runs
  346 s, the whole script 7:37 (user 7:02.5). The README's 40 / 38, 40 / 35,
  38-42 / 27-31 s count the manual's clocks without wait states; the machine takes
  longer by its wait states and by `imul`'s clocks, as on 2026-11-21 - the bus model
  and step V4b explain it.

### Step V4b: each form timed alone - the kit (verified 2026-11-21; run on the A7100 2026-11-21)

The owner asked (2026-11-21) to understand why `bimul.v` was slower than the bus
model with the NEC manual's clocks allows (step V4, above), with a timing kit if need
be. `tests/rules/v30time.py [--out DIR] [--tar FILE]` makes it (by default `v30time/`,
ignored by git); `--analyze LOG` turns the machine's log into clocks.

- **The method.** A measurement runs a block of copies of one unit - an instruction,
  or the few a rule writes or replaces - in a loop, once with 8 copies and once with
  72, each timed by `times()` in ticks of 1/20 s. The difference is 64 copies, with
  the loop - its counter, its jump, the queue filled again after the jump - cancelled
  out. The iterations are set by the bus model (15 MHz, 3 wait states) so that the run
  of 72 takes about 9 seconds (5 for the units of the clock and the bus); a tick is
  then 0.2 to 0.33 clocks of a product, 1.3 to 1.9 of a loop body. 80 measurements,
  about 13 minutes.
- **The units.** The bus: `nop`, `inc ax` (1 byte), `mov ax,bx` (2), `mov ax,#n` (3),
  `push ax`/`pop ax` - they wait for the bus, so they show the wait states. The clock:
  `sal ax,cl` by 15 and by 3, `sal ax,*15.` and `sal ax,*3.`, `aam`, `mul cx` - the
  long ones wait for the execution unit, so they show the clock (by the manual a
  shift by 15 is 22 clocks). The products: `imul ax,bx,*n.` (the form of `-1` with a
  source other than its target, so that the data stay the same) for nine bytes n
  from -128 to 127 and eight values from 0 to /ffff; `imul ax,bx,#n` for five words;
  `mov ax,bx`/`imul cx` (the 8086's one-operand form) for the same data;
  `mov ax,bx`/`imul ax,*10.` (`#300.`), the form as `c1` writes it, and
  `mov ax,bx`/`mov cx,*10.`/`imul cx` (`#300.`), the 8086 code it replaces - their
  difference is what V30-IMUL gains per product. And the body of `bimul`'s inner
  loop as 8086 code and as V30 code, i from 100.
- **What it tells apart**: a form slower than the manual alone (the products), slower
  only as `c1` writes it (its source its target), or only in the context of the loop
  (the bodies against their units); the clock and the wait states come with it.
- **The values are predicted.** Every routine returns AX; what the routines of 8
  and of 72 copies return is computed in Python and must be what `vtime.v` prints -
  under `mutosemu.py` with the iterations divided by 500, and on the machine. For
  that the emulator serves `times()` since (every time 0). The kit is flat, with no
  subdirectory (step V4's `expect/` arrived empty), and its script compares the
  values with `cmp` and copies the timings into the log. Tried on the host under
  `dash`, the emulator in the place of `vtime.v`: `values: as expected`; with a
  changed line in `vtime.exp`, `cmp`'s line and `values: DIFFERENT`. `--analyze` was
  tried on timings made from the model: it gives back the clocks they were made
  from. Two builds give the same kit byte for byte. `v30time.py --check` is in `make
  check-realbin`.
- **Found on the way**: a symbol has eight characters, so the routines are numbered
  (`_t14a`, `_t14b`); a comment line of the script is a command of the shell (`:`),
  so a redirection in it is one - `>log` in a comment would have emptied the log.
- **The run on the A7100 (2026-11-21)**, `tests/rules/hwlog_v4b_2026-11-21.txt`
  (`v30time.py --analyze` on it): `values: as expected` - every routine returned
  what was computed. The clocks of a copy, ±2 ticks 0.1 to 0.7 clocks:
  - **The clock and the bus are as assumed.** The units that wait for the bus take
    3.55 clocks a byte of code (a word per bus cycle of 7 clocks: 3.5 - 3 wait
    states at 15 MHz); `aam`, which waits for the execution unit, 15.1 (the manual:
    15). (The analysis of the kit as built took the clock from the shift by 15 and
    gave 13.2 MHz; that shift is not 22 clocks on this V30, the next point.)
  - **A shift of a register by n takes 10 + n clocks**, by CL as by an immediate
    count (`sal ax,cl` 25.1 and 13.2 for 15 and 3, `sal ax,*15.` 25.4, `sal ax,*3.`
    13.1); the manual says 7 + n. **`mul cx` 32.6** (29-30). V30-SHIFT is not
    touched: the shift it writes and the one it replaces take the same; it saves
    the `mov cx,*n.`.
  - **`imul r,r,imm` takes 40 clocks, 44 when the product is negative - with a byte
    as with a word**: `imul ax,bx,*n.` 40.4 / 44.5 for the nine bytes and eight
    values, `imul ax,bx,#n` 40.6 / 44.4 for the five words; the manual has 28-34 for
    the byte form, 36-42 for the word form. The word form fits the manual (but its
    negative products, 2 clocks above), the byte form is 6 to 12 clocks slower than
    the manual says. That is the discrepancy of V4: `bimul.v` has four products by a
    byte in its loop. The one-operand `imul cx` takes as the manual says: 42.2 / 46.5
    after `mov ax,bx` (41-47).
  - **As `c1` writes it** (`mov ax,bx`/`imul ax,*10.`) the form takes 43.4 / 47.3 -
    the `mov` and the product, nothing more. The 8086 code it replaces
    (`mov ax,bx`/`mov cx,*10.`/`imul cx`) 52.3 on average: **V30-IMUL gains 8.0 clocks
    a product by a byte (15%), 3.7 by a word (7%)**, and 2 bytes of code and CX.
  - **The loop bodies**: 301 clocks as 8086 code, 257 as V30 code (bus model with
    the manual: 287-317 and 196-226).
- **The model with these clocks**: `v30bus.A7100` holds the three differences, and
  `v30bus.py --measured` and `v30time.py --analyze` (its last column) count them.
  The six timing programs of V4 then come out as measured: `bimul.v` 13.3-14.2 s
  (measured 13.6), `bshift.8`/`.v` 21.0 / 18.4 s (21.1 / 18.0), `bimul.8` 15.1-16.5
  (15.6); `bpush` stays 7% above (24.7 against 23.0). The gains by the model: push
  2.2%, shift 12.5%, imul 13.3% (measured 2.6%, 14.7%, 12.8%). Each unit of the kit
  falls in the range the model gives with these clocks, within a clock - but
  `push ax`/`pop ax`, 27.2 against 26: the stack is where the model is least exact.
  `docs/CPU_REFERENCE.md` has them beside the manual's.

### The kernel with `-1`: the guide, `v30report.py --forms`, the boot (verified 2026-11-21; booted on the A7100 2026-11-28)

Asked for by the owner for the open part of step V4, the kernel built with `-1` and
booted. **Built on the owner's tree and booted on his A7100 on 2026-11-28: it boots
and works** (below, "The build and the boot").

- **The guide**: [`docs/KERNEL_BUILD_V30.md`](docs/KERNEL_BUILD_V30.md) - a working
  copy beside the reference build of `docs/KERNEL_BUILD.md` (step 5), `$M/make
  CFLAGS="-c -O -K1024 -1"` with the unchanged makefile in the original mode and with
  the tree's own `arith.a` (one change at a time), the checks of the build, the kernel
  as `/mutos` of a test medium (the original medium unchanged), the boot, what to try
  and what to bring back. `docs/KERNEL_BUILD.md`, step 8, points to it.
- **`scripts/v30report.py --forms`** (new): each source of the build's log compiled
  with `-1` is compiled again with the same command and `-S` for `-c`, in a scratch
  directory, and its assembler text checked: as many 80186/V30 instructions by kind as
  the build's report counted (`as` counts them from the bytes, so an instruction the
  text check would not see shows), each one a form the kit ran on the V30. So the
  forms the hardware has run are checked for all 58 of the owner's sources, not only
  for the 13 of the tree. `V30_LINE` and `PROBED` moved from `tests/rules/v30kit.py`
  to `v30report.py`, which `v30kit.py` takes them from (`v30kit.py --check` as
  before: the 13 kernel sources push 321, shift 59, imul 210, each a probed form).
- **`tests/rules/check_v30report.py`** (new, in `make test`): in
  `check_editors.py`'s scratch kernel tree the four real kernel sources of
  `tests/mutos_cpp/c/` (`main.c` in `mdep/`, `sys.c`, `tty.c`, `v30ide.c` in `io/`)
  built through the makefile - without the macro 8086 code and no report; with
  `CFLAGS="-c -O -K1024 -1"` every `cc` with `-1`, each followed by its report (194
  80186/V30 instructions: push 129, shift 36, imul 29); `v30report.py`'s sum;
  `--forms` exit status 0, the tree unchanged; `--forms` fails on a changed report, a
  missing source and a log without `-1`; what `PROBED` takes and refuses (52 checks).
- **Found on the way**: `docs/KERNEL_BUILD.md`, step 1, still said that `make test`
  ends with `check_editors`' line; since step F0 more checks follow it.
- **Checked**: `make test` (exit status 0); `v30kit.py --check`; `make check-docs`.
- **Step 8 of the guide (optional, added 2026-11-21 at the owner's request)**: once
  the first kernel boots, the same kernel linked with the corrected copy of `arith.a`
  (`src/libc_fixed/arith.a`, step F3b) and booted as a second test. It changes no
  result of this kernel: every call of the long helpers in the compiler output of the
  kernel's objects (`tests/mutos_as/kernel_opt/*.s`: `ldiv` 14, `lrem` 14, `aldiv` 2,
  `alrem` none) divides by 2, 7, 16, 60, 512, 1024, 2048, 86400, by `printn`'s base 8
  or 10, or by an unsigned word of the K5170 driver - none a divisor of L-04, and L-08
  is `alrem`'s - but `-2**31 % 32768`, should a K5170 word of 32768 meet that
  dividend. Its commands tried in a scratch kernel tree with the 61 objects of
  `kernel_opt/` and the owner's `arith.a`: the copy in place makes `mutos_make` link
  again without a `cc` or a warning, the text 50,496 to 50,560 bytes (`aldiv.o`,
  `ldiv.o`, `lrem.o` 38 bytes longer together, `ld -i` rounding to 64), data and bss
  the same; the original back gives the first kernel byte for byte.
- **The build and the boot on the A7100** (reported 2026-11-28; what the host and the
  machine printed, and the owner's report, are `tests/rules/hwlog_2026-11-28.txt`):
  - **The build** (the guide's steps 3 to 5, in `~/sys_cross`): `v30report.py --forms`:
    `58 of 58 sources with -1 compiled again with -S: 1310 80186/V30 instructions (push
    856, shift 208, imul 246), each a probed form and as many as the build's report` -
    the kernel has no form the V30 had not run. `kcmp.py -t` against the owner's
    original tree (the objects and the kernel the original build made on the hardware;
    so the "reference" column is the build with `-1`): the same are `symtab`, `c` and
    `mch` and the 13 objects whose sources got no 80186/V30 instruction (`dosent`,
    `delay`, `dsort`, `clp`, `c5170`, `casp`, `camx`, `cram`, `ccons`, `acct`,
    `clocal`, `malloc`, `sysent`); the other 45 objects differ in the header, each
    with a shorter text and the same data and bss; `mutos`: text 50,496 to 49,152
    bytes (1,344 or 2.7% less), data 8,288 and bss 44,600 the same.
  - **Reproduced here**: the twelve of these objects whose sources the repository has
    (`tests/mutos_cc/11_kernel/`, `tests/mutos_cpp/c/`: `delay`, `prim`, `mem`,
    `pipe`, `nami`, `fio`, `v24`, `tty`, `amx`, `main`, `sys`, `v30ide`), compiled
    with the makefile's `cc -c -O -K1024 -DM7100 -DASK -DIFSS -DV24 -DV30IDE`, without
    and with `-1`, have the text of both columns, each of them (`amx` 7,644 and 7,256,
    as on 2026-11-15).
  - **What the kernel links**: by the makefile (`DRIVER = V30IDE V24 IFSS`, no
    `CONFIG`), `amx`, `bus`, `ifsp`, `lp_AC`, `ramfl`, `dlock`, `msdos`, `load86` and
    `kdebug` are compiled but not linked. The 36 linked objects with 80186/V30
    instructions are 1,352 bytes shorter together, the other nine 730 (`amx` 388 of
    them, and 263 of the 1,310 instructions); the kernel's 1,344 agree, as `ld -i`
    rounds the text up to 64 bytes. So the boot ran the 80186/V30 code of 36 objects;
    that of the other nine is checked by `--forms` alone.
  - **The counts against the plan's** (section 7.4: at most 478 pushes, 210 shifts,
    215 products in the original `c2`'s output of the kernel; the guide's step 4 took
    them over). The shifts are the 208 of `kernel_opt/` with a count from 3 to 15. The
    478 pushes were the numbers alone (389 `*n.`, 89 `#n`): counted again in
    `kernel_opt/*.s` (the 58 sources), there are 303 more pairs `mov r,`address /
    `push r` (`#L12`, `#156.+_u` - a string's, a variable's), which V30-PUSH takes as
    well, and 91 `sub r,r` / `push r` - `c2`'s zero, which under `-1` is pushed as
    `push *0.`, since `pushopt()` takes the `mov r,*0.` before `simplify()` makes it
    a `sub` (`tty.c`): 872 places at most, 856 taken (in the others the register is read
    again). The 246 products are more than the 215 with a `mov cx,` constant right
    before them: `kernel_opt/` has 247 `imul cx`, as `c2` keeps a constant in CX for
    the next product (`nami.c`: three `imul ax,*6.` where the 8086 code loads CX
    twice); under V30-IMUL, a rule of `c1`, there is no load to keep. More instructions, fewer bytes
    than the plan's 1,705: a `push #...` saves one byte, not two, and nine objects are
    not linked - the 58 objects are 2,082 bytes shorter together.
  - **The boot** (step 7, the owner's report): the kernel boots without a problem;
    `ls -l`, `date`, `dmesg` work; several small programs compiled with the machine's
    original `cc`, without a problem and with identical code; the `v30ide` driver (the
    CF card), the console and the V24 terminal work; the kit of 2026-11-28 ran under
    it, every value as predicted ("Step V4" above); `sync`, shutdown and the file
    system's `fsck` afterwards without an error. Not part of the report: the IFSS
    interface, the floppy drive (`k5170`), the optional times of step 7.4.
  - **Step 8 not run**: the owner's decision (2026-11-28). It would have changed no
    result of this kernel (above); the kernel in the corrected mode is the plan's
    step F5.
  - **Checked (2026-11-28)**: the twelve objects (above); the counts in
    `kernel_opt/*.s` and the diffs of `cc -O -S` without and with `-1` of `tty.c`
    and `nami.c`; the ten files sent back against `expect/` of the kit built from
    `de40436`; `make test`; `make check-docs`.

### Step F4: the corrections the owner chose (done; verified 2026-12-02)

The step "as the owner chooses" of `docs/TOOLCHAIN_PLAN.md`, section 7.3. Chosen
by the owner on 2026-11-30, from Claude's measurement and recommendation: **group
A**, the bugs of `c1` that make wrong code without a message - C1-14, C1-15,
C1-05, and C1-16, found on the way -, then **group B**, valid C that `c1` refuses or rejects - C1-09, C1-07,
C1-11, C1-12 with C1-13, C1-04, C1-08 -, in that order, each a rule of
`docs/RULES.md` and a patch of its own, the corrected mode only; without a switch
every output stays the original's. Not chosen: LD-10, LD-11, C1-10 and the crashes
of `c0` (they stay in both modes, as listed in `docs/MUTOS_ORIGINAL_BUGS.md`).

- **What real code meets** (measured 2026-11-30, before the choice): the C sources
  of `v7/` (the compiler, `cpp`, `ld`, `make`, `ar`, `ranlib`, `nm`, `size`,
  `strip`, `tsort`, `ed`) and the kernel's sources in the tree
  (`tests/mutos_cc/11_kernel/`, `tests/mutos_cpp/c/`), each with `cc -S`, `cc -O -S`
  and `cc -c`: none of the candidates - no message or refusal of one, and no shift
  by a count other than 1 followed by a signed branch (C1-15) in the code, with or
  without `c2`, with or without `-1`; the owner's whole kernel has compiled byte for
  byte since 2026-11-07. Only the probes written for them meet them. F4 changes
  nothing in the kernel that step F5 will build; it makes the corrected mode right
  for code the tree does not have. The same measurement found a difference of
  `mutos_as` (Milestone 2, "`.comm` and a definition"), the owner's to decide.
- **C1-14** (a relation compared with 0 by `<` or `>=` drops its side effects),
  active since 2026-11-30: where `optim()` folds such a relation to 0 or 1, an inner
  relation with a side effect is kept before the constant as a comma expression
  (`SEQNC`, as `c0` writes a comma) - `((u = 6) != 7) < 0` is `((u = 6) != 7, 0)`;
  one without a side effect still folds. The test for a side effect and the comma
  node are C1-02's, moved to `c1rules.c` (`c1_sideeffect()`, `c1_seqnc()`) for both.
  Triggers in `tests/rules/check_corrected.py`: the symptom's two statements (C 621,
  the original 131) and the relation in a condition, as an argument, under `?:`, into
  a long and as a loop's condition with `=`, `++`, a call and `+=` in it (C 11531,
  the original 11000). `fuzz_c.py --scope --mode corrected`, seed 4 (where C1-14 was
  found, 3,000 programs): 2,999 correct, the one left C1-15's.
- **A new bug of the original `c1`, found with C1-14's triggers: C1-16.** The
  0 or 1 that `optim()` folds such a relation to is the address of `c1`'s one
  static node of the constant (`czero`, `cone`), and the rest of the statement
  folds into it in place: after `x = ((n != 0) < 0) + 1;` the node is 1, and
  every later relation's value (`y = (a > b)`: `mov di,*1.` in both arms) and
  every later shift by 2 (two shifts by `cone`) in the file use it. The emulated
  original `c0` and `c1` write the same; listed in `docs/MUTOS_ORIGINAL_BUGS.md`.
  It makes wrong code without a message, so it is group A's kind; C1-14's
  triggers keep the folded constant out of any further folding.
- **C1-16**, active since 2026-11-30 (a patch of its own, after C1-14's): the fold
  gives the tree a node of its own with the constant (after C1-14's comma too), and
  `czero` and `cone` stay 0 and 1. Its hook takes C1-14's result at the same line
  (`rule_c1_16(rule_c1_14(...))`). The rule log needed one thing new: the original's
  changed node shows in the statements after the one that changed it, so the
  `applied` entry carries `tail=1`, and `check_accounting.py` lets its range run to
  the end of `c1`'s output (`docs/RULES.md`, "The accounting"); `applied` only where
  the node of its own was changed by the end of the statement (the original's would
  have been) or after C1-14's comma, `met` in the original mode where the static node
  was. Triggers: the symptom's statements with the fold met again after the change
  (C 1034, the original 1494); C1-14's comma before the fold, `~` of the folded 0, a
  relation's value in a function after `main()` (C 2109, the original 1707).
- **C1-15** (a signed comparison with 0 of a shift branches on an undefined flag),
  active since 2026-11-30: for `<`, `<=`, `>`, `>=` of an int shift by a constant
  count other than 1 with 0, the shift is computed as `cctab`'s row computes it
  (through `cregtab`) and tested with `or r,r` - the sign flag the value's, the
  overflow flag 0 -, then `cbranch()` branches as before; `==` and `!=` keep the
  original's code (the zero flag is right after a shift). The hook is in `cbranch()`,
  before the relation goes to `cctab`: below it, in `cexpr()` where C1-01's hook is,
  the relation is gone (`rcexpr()` takes its left operand alone). Under `-1` the shift
  is V30-SHIFT's `sar r,*n.` and the test follows it. Triggers: the four signed
  relations of `t >> 3` with 0 beside `==` and unsigned ones left alone (C 35); `0 >
  (t >> 3)`, a value, a count of 20, a register variable, a parameter, a loop's
  condition (C 1009) - without a switch `x86sim.py` stops on the branch. `fuzz_c.py
  --scope`, seed 4, 3,000 programs: the corrected mode 3,000 correct; the original
  mode 2,985, the 15 others put down to C1-01 (11), C1-02 (1), C1-14 (2) and C1-15
  (1). `fuzz_c.py`'s tally no longer takes the `met` lines of the V30 rules for bugs
  (C1-15's failure had been put down to V30-SHIFT, logged `met` where `-1` would
  apply it).
- **C1-05** (hoisted `+=` values left on the floating-point stack), active since
  2026-11-30: `sreorder()` hoists an assignment operator on a name out of an
  expression and compiles it for its effect; a floating store computed on the stack
  pops (`fstB1<R>`) only while `fpkeep`, `rcexpr()`'s nesting counter, is 0, and a
  relation whose value is taken is compiled from inside `cexpr()` with it raised - so
  `x = (d += w + 1.0) > 2.0` stored `d` with `fstd`, a value nothing pops. The
  correction compiles such a hoist (a floating `+=` or `-=`) with `fpkeep` 0, as a
  statement; the hook is the hoist's `rcexpr()` call itself (`rule_c1_05()` makes
  it). `x86sim.py` holds eight values on the floating-point stack now, as `stacks.o`
  does, and stops at a ninth (the leftover was invisible to it); `p56_fltinf9`'s
  golden stops there, and linked with `libc.a` it ends with SIGFPE under
  `mutosemu.py`. Triggers: the symptom's shape ten times in a loop - the original's
  stack full (`x86sim.py`; emulated, SIGFPE: 136), C 666 with `-F`; nine hoists
  under relations whose value is taken, in an assignment, an argument, `?:`, `==`,
  `!=`, `<=` - the original does not compile ("Floating point stack overflow;
  simplify expression"), C 1177 with `-F`. `applied` is logged for every such hoist,
  also where the row stores with a pop of its own (`d += w`, the operand in memory)
  and nothing changes - which row is cexpr()'s choice, made inside the hoist.
- **C1-09** (the register "after" AX), group B's first, active since 2026-11-30 **for
  its documented form**: an unsigned converted to a long - and so to floating -
  takes regtab's row 3c30, "`F1!` / `sub R,R`", the operand into R1, the register
  below R; with R being AX that is register -1, `regname[-1]`, and the port refuses.
  In the corrected mode that row with R being AX takes DX:AX ("`F1d` / `sub R,R`"),
  the registers the signed int's row 3c36 ("`F1d` / `cwd`") uses for the same
  conversion everywhere. Triggers: `d = (d * e) + u` (C 6) and the conversion in an
  argument, a comparison, a difference, a product and `d += u` (C 6802), refused
  without a switch. Its other forms followed on 2026-12-01 (below).
- **C1-07** (folding a long constant shift jumps into an instruction), active since
  2026-11-30: `lconst()` shifted a long constant by the count's high word for `>>`
  and its low word for `<<`, and a word of 0 jumped into the switch's table - so
  `0x12345678L >> 4` never compiled. In the corrected mode both directions shift by
  the low word, a count of 0 leaves the constant, from 32 on every bit is out. The
  hook gives `lconst()` the count (`rule_c1_07()`; one shift loop for both now).
  Triggers: five shifts in one statement each (C 31) and shifts in initializers, a
  function and a conversion (C 7531), refused without a switch. `c1fuzz.py`'s
  programs through the ported passes: the 15 refusals of 2,000 at this fold are
  gone with `-F`.
- **Verified** (2026-11-30), each of the four patches - C1-14 (with the `.comm`
  cases), C1-16, C1-15, C1-05 - on `275f710` with the ones before it: `make` without
  a warning; `make test` exit 0, its output that of `275f710` but for the lines of
  `check_rules.py` (19, 20, 21, 22 rules), `check_accounting.py` (332, 334, 336, 338
  sources: the new triggers) and `check_corrected.py` (16, 18, 20, 22 triggers of
  10 to 13 corrections of `c1`); `check_corrected.py --realbin --fuzz 0` (the
  triggers linked and emulated with and without `c2`); `make check-docs`; `git
  apply --check` on a fresh clone of `275f710`, one patch after the other.
  `ascmp.py cases --check` with the eight new `.comm` cases. That the accounting
  needs C1-16's `tail=1`: without it, three differences of its triggers are
  unaccounted for. **`make check-realbin` whole** on a fresh clone of `275f710`
  with the four patches applied, after `make all` without a warning: exit 0, every
  check passed, 68 minutes (two cores) - `c1trees.py` 131/132 at depths 2 to 4 (1
  refused on purpose), `c1fuzz.py` 175 the same, 0 different; `ascmp.py cases`
  against its pins with the `.comm` cases; `check_corrected.py --realbin` (22
  triggers of 13 corrections, linked and emulated with and without `c2`).
- **Verified** (2026-11-30), the patches of C1-09 and C1-07, after the four: `make`
  without a warning; `make test` exit 0 (23 and 24 rules; 340 and 342 sources; 24
  and 26 triggers of 14 and 15 corrections); `check_corrected.py --realbin --fuzz
  0`; `make check-docs`; `git apply --check` after the four on a fresh clone. Both
  change code on the original's path too (`cexpr()`'s template chain, `lconst()`'s
  shift loop), so against the emulated original: `c1trees.py --depth 4` 131/132
  (1 refused on purpose), `c1fuzz.py` 200 of seed 1 (175 the same, 0 different)
  and 300 of seed 5 (261 the same, 0 different).

- **C1-09, every form** (2026-12-01): through the ported `cpp`, `c0` and `c1`,
  `c1fuzz.py`'s generator (2,000 programs, seed 1) gave 196 refusals at
  `regname[-1]` without a switch and 118 (and one at `regname[8]`) after the
  documented form. Analysed: the rows are right, the registers they are given
  are not. `c1` hands out registers downwards, and AX reaches a template that
  needs the register below it - in the operand of a conversion to a long (`F1d`,
  `F1!`: 78 of them), the second arm of `?:` (the first arm's register, AX after a
  product, a call, a floating operation: 23), a template taking over the register
  its operand came back in (8); 86 in a function with two register variables -,
  most often to test a long for zero (`l ? a : b`: 60). Making each caller choose
  better would change the original's code where it is right; the correction
  instead tries the original's way first. `rcexpr()` compiles every tree under an
  *attempt* (`c1rules.c`): where it reaches a register outside `regname[]`, the
  output is cut back, the counters, the pending rule log entries and the tree's
  nodes restored, and the tree compiled with a higher register - the registers
  between pushed before and popped after, the value moved down; the innermost
  attempt that has a higher register tries first, the next one out if that fails
  too (`docs/RULES.md`, "Attempts"). So the output differs from the original's
  only where the original prints such a register; the rule replaces the row
  rewrite of 2026-11-30, whose form is now `push dx` / the conversion in DX:AX /
  `pop dx` (two instructions more, DX being free there). Four lines in the ported
  code serve the attempts (`rname()`, `error()`, `werror()`, `c1trap()`); `c1`'s
  time is unchanged (39 attempts in `v7/cc/c12.c`, a few `lseek()`s). Measured:
  `c1fuzz.py`'s generator, seeds 1 to 3, 6,000 programs - none left at a
  register outside `regname[]` in the corrected mode. For the values, `fuzz_c.py`
  has `--regs` now (`i` and `j` register variables, longs tested for zero, a
  compound int made a long; `x86sim.py` gives a register variable's value at each
  statement): seeds 11 and 12, 2,000 programs each with `--longs --regs` - the
  original mode refuses 15 of seed 11's at `regname[-1]`, the corrected mode
  computes every one as C says (seed 11: 1,972 correct, 6 refused at "C error:
  const", C1-12, 22 C1-13). Triggers: `(long)(l ? r1 : r2) + m` with two
  register variables, a long `?:` of a product, `l && m` in a `?:` arm (C 9814);
  the second arm of `?:` after a floating quotient, an unsigned `?:` made a long,
  a long `?:` as an argument (C 23003) - refused without a switch;
  `check_corrected.py` runs `fuzz_c.py --longs --regs --mode corrected` too.
- **Found with C1-09: C1-17, C1-18, C1-19, C1-20** (each checked on the emulated
  original; `docs/MUTOS_ORIGINAL_BUGS.md`). Three make wrong code without a
  message - group A's kind - and are corrected as C1-16 was, each a rule and a
  patch of its own; C1-18 is a refusal and only listed:
  - **C1-17**, active: five rows of the shift assignments through a pointer name
    a register their first lines did not set. `*gp <<= gi + gj` loads the count
    over the pointer and shifts by SI (`%n*,e`: `S` where `S1` is meant; regtab,
    efftab, cctab); `v = (*lp >>= 1)` reads the long back through `(dx)` (`%nl*,1`:
    `F*` where `F*1` is meant), which the original `as` refuses and `mutos_as`
    assembles as `(bx)`. Corrected: the forms of the neighbouring rows. 5 of
    C1-09's 118 were this. Triggers: the word forms (C 4122, the original 1032),
    the long forms (C 1100; the original stops `x86sim.py` at `(dx)`, which
    `x86sim.py` refuses now as no 8086 base register).
  - **C1-18**, listed: a long `*=`, `/=`, `%=` of an external array's element with
    a computed index (`a[i] *= x`) - "No code table for op: &": `hardlongs()`
    takes the address of op 89, which nothing folds or compiles.
  - **C1-19**, active: a call's floating value pushed returns the arguments' byte
    count as its register, and `?:` compiles its second arm with it - SI, a
    register variable's, for 2 bytes (`add(c ? dh(i) : ++i, 1.0)` overwrites
    it), register 8 for 8 (C1-09's seen-once `regname[8]`). Corrected: 0, as
    through `regtab`. Triggers: SI (C 4300, the original 4103), register 8 (C 93,
    refused without a switch).
  - **C1-20**, active: `0 <= (a > b)` and the other three relations with 0 on the
    left are folded by the operator read before `optim()` swapped the operands:
    `!(a > b)` where C says 1. Found by `fuzz_c.py --regs`. Corrected: the
    mirrored operator. Trigger: the four and `0 <= ((u = 7) > t)` (C 10115, the
    original 1024).
  Real code - the C sources of `v7/`, `11_kernel/`, `tests/mutos_cpp/c/`, with and
  without `-1`, in both modes - meets none of the four, and no attempt of C1-09 is
  taken back there.
- **Verified** (2026-12-01), the four patches - C1-17, C1-19, C1-20, C1-09 - on
  `7c03d3d`, each on the ones before it: `make` without a warning; `make test`
  exit 0, its output that of `7c03d3d` but for the lines of `check_rules.py` (25,
  26, 27, 27 rules), `check_accounting.py` (344, 346, 347, 349 sources) and
  `check_corrected.py` (28, 30, 31, 33 triggers of 16 to 18 corrections of `c1`;
  with the last, `fuzz_c.py` three times 1,000, `--longs --regs` the third);
  `check_corrected.py --realbin --fuzz 0` (every trigger linked and emulated with
  and without `c2`); `make check-docs`; `git apply --check` on a fresh clone of
  `7c03d3d`, one patch after the other. All four change code on the original's
  path (the rules' hooks; C1-09's four lines for the attempts), so against the
  emulated original, with all four: `c1trees.py --depth 4` 131/132 (1 refused on
  purpose), `c1fuzz.py` 300 of seed 1 (259 the same, 0 different; one the
  original does not finish, C1-07's loop) and 300 of seed 5 (261 the same, 0
  different).
- **C1-11** (a bit-field's `*=`, `/=`, `%=`, `<<=`, `>>=`), group B's next,
  active since 2026-12-01: `s.f op= x` is compiled as `s.f = s.f op x` - the
  field assignment (`FSELA`) of the field read as `c0` writes a field's value,
  the operator without the assignment (the unsigned one where `optim()` made it
  so). The hook is in `optim()` before the tree goes to `lvfield()`: `/=`, `%=`
  and `>>=` never reach `lvfield()` (`optim()` has made them the unsigned
  `ASUDIV`, `ASUMOD`, `ASULSH`, which `opdope[]` does not mark as lvalue
  operators) - in the original they fail later, at the code tables. The word is
  read and written: a copy of its tree where its address has no side effect;
  where it has one (`p++->f *= 2`, `f()->f /= 3`), a **pin** - the address
  computed once into SI or DI (the one the statement does not name), pushed and
  popped unless it is the free register given, the pin's names given the
  register when the tree is compiled (`c1rules.c`; `docs/RULES.md`, "Pins"; one
  line in `rcexpr()`'s `SEQNC` case), `nreg` lowered below it meanwhile so that
  C1-09's attempts leave it alone (an attempt's undo restores `nreg` now). In a
  function whose two register variables are both named in the statement there is
  no register for a pin: the original's messages stay, logged `met` with
  `pin=none`. Triggers: the five operators by name, by element, through a
  pointer and a register pointer, as statements and values (C 18221); through
  `p++->`, `(++p)->`, a function's result, as an argument and a condition, and
  `q++->` of a register pointer, the pin in SI (C -31214) - refused without a
  switch. The fuzzer of fields (below), 800 programs of the five operators on the
  patches up to this one: 788 C's values, 12 refused - every one the case
  without a register for a pin.
- **Found with C1-11's triggers: C1-21 to C1-24** (2026-12-01; each checked
  on the emulated original - `docs/MUTOS_ORIGINAL_BUGS.md`). A fuzzer of
  bit-fields written for C1-11 (random `*=` .. `>>=`, then every assignment
  operator, on fields of a structure reached by name, by element, through a
  pointer and a register pointer, with and without a side effect, as statements
  and as values; C's result computed beside it; not kept - its cases are the
  triggers) turned up four bugs of the original `c1`, all wrong code without a
  message, each - as C1-17, C1-19, C1-20 - a rule and a patch of its own, to
  take or drop:
  - **C1-21**: a field's `+=`, `-=`, `++`, `--` work on the whole word - where
    the field wraps, the carry or borrow goes on into the bits above it. Active,
    for a field below bit 15 (above it the carry leaves the word): `w ^= ((w +
    D) ^ w) & mask` (`w - D` for `-=` and `--`), `D` the value shifted into place
    - only the field's bits change; the value of `x++` and `x--` the field of the
    result less (more) `D`. Five instructions where the original has one; `s.f++`
    as a statement computes its value too (two more: `lvfield()` cannot tell). The
    word is read twice and written: copies of its tree, or a pin where its address
    has a side effect, as for C1-11; without a register for a pin the original's
    code stays (`met`, `pin=none`). The hook in `lvfield()`, before C1-23's.
    Triggers: `s.b += 1` from 31, `s.d++` at the top of the word, `y = (t[i].a -=
    1)` from 0, `t[2].c++` from 15, `--t[i].b` (C 7851, the original 2851);
    `p++->c += x`, `f(p++->b--)`, `++p->a` from 7 - pinned (C 7000, the original
    0).
  - **C1-22**, active: a value assigned to a field through a computed address,
    the value used (`x = (t[i].f = y)`), matches regtab's row 35f4 - `pop bx` /
    `or #1(R*),bx`, where R* is BX unless R is SI or DI: the value replaces the
    address. Corrected: the row pops into AX, as the efftab row does. Trigger:
    `x = ident(t[i].a = y + 1)` and `x * 10 + (p->b = y + r1)` with two register
    variables (C 16369, the original 10309).
  - **C1-23**: a field's `&=` ands the whole word with the value shifted into
    place - the word's other fields cleared (v7's `&=` was `=&~` of the
    complement; MUTOS's is `=&` of the value). Active: the value with the bits
    outside the field set, `((x & m) << shift) | ~mask` (`s.a &= 6` is `and
    _s,*-2.`); the hook in `lvfield()`, where it has made the operator one on the
    word. Trigger: `s.a &= 6` beside three other fields, `y = (t[i].b &= x + 3)`
    and `(p++->c &= 7)` (C 15169, the original 9100) - the last through C1-24's
    row, so the patch needs C1-24's.
  - **C1-24**: `+=`, `&=`, `|=`, `^=` by a constant and `-=` by a constant or a
    name through a computed address, the value used - `y = (*p += 1)`: six rows
    of `regtab` (38cc, 38d2, 39a0 to 39b2), one template without the `F*` that
    computes the address; the operation goes through whatever the register
    holds. Not a matter of fields: any `*p`, `p->m`, `a[i]`. Active: for `+=`,
    `&=`, `|=`, `^=` the template with `F*` before it, for `-=` the
    neighbouring row's form through AX. Triggers: `y = (*p += 1)`, `(sp->m |=
    1)`, `(a[i] ^= 3)`, `f(*q &= 6)` (C 13566, the original 6250); `y = (*p -=
    1)`, `(a[i] -= x)`, `f(p[1] -= 2)` (C 10853, the original -132).
  Real code - the C sources of `v7/`, `11_kernel/`, `tests/mutos_cpp/c/`, with
  and without `-1` - meets none of the four (and none of C1-11's operators): no
  hook of theirs is passed.
- **Verified** (2026-12-02), the five patches 12 to 16 (C1-22, C1-24, C1-11,
  C1-23, C1-21), each on its predecessor on a fresh clone of `e7f46c6`: `make`
  without a warning, `make test` exit 0, `check_corrected.py --realbin --fuzz 0`
  (the triggers also linked and run under `mutosemu.py`, with and without `c2`),
  `make check-docs`; `git apply --check` one after another. Against the emulated
  original, all five applied: `c1trees.py --depth 4` 131/132, `c1fuzz.py` seed 1
  and seed 5 (175 same each), 0 different - the original mode is unchanged. The
  fuzzer of fields on all five: 800 programs of C1-11's operators and 1,800 of
  every assignment operator, `++` and `--` - all C's values but 23, each a
  statement without a register for a pin (both register variables named, `q++->`),
  which keeps the original's message.
- **C1-12 and C1-13** (relations of two constants), group B's next, active since
  2026-12-02, one patch (17), two rules. **C1-12**: a relation of two int constants
  that only `c1` makes - `(int)100L` (an LTOI of a long constant), `x * 0`
  (`acommute()`) - reaches `const_()`, which has no case for a relation: "C error:
  const", the relation replaced by its left constant. Corrected: folded where
  `optim()` calls `const_()`, to a node of its own with 1 or 0 (the operands compared
  as ints, unsigned for `<p` and the other operators of unsigned values; not the left
  operand changed in place, which may be a shared node - C1-16). **C1-13**: a long
  constant left of a relation and an int constant right (the ITOL of a nonnegative
  constant dropped by `optim()`), compiled half by half as two `cmp`s of immediates,
  which `as` rejects. Corrected in the same place, before the int constants are
  folded, the same way (the long values compared); the other forms of two long
  constants - a long constant right that stays an `LCON` (negative, or above 32767),
  an ITOL on the left - are loaded into registers by the original and compile right,
  so the rule leaves them. A fold of C1-13 makes none of the labels the long
  comparison made, so the statements after it number theirs otherwise: its `applied`
  entry carries `labels=1`, and `check_accounting.py` compares `c1`'s own labels by
  place after it (`docs/RULES.md`, "The accounting"). Two more changes of the
  accounting came with the triggers: a label at a line's start is compared as an item
  of its own (the long comparison's `L10000:` precedes the next statement's
  instruction), and the stage before a link (`cc -o`, no `c2`) is `cc -c`, or `cc -S`
  without `--full` - it had been `cc -O -c`, which differed under `-1` where the
  original `as` refused the program at other lines. `x86sim.py` now refuses a `cmp`
  of two immediates, as the 8086 has none, and `fuzz_c.py --mode` no longer looks for
  that `cmp` in the code: C1-13's hook logs `met`. Triggers: `x = ((int)100L <= 13)`
  and its test, an unsigned relation where a signed one would say 1, `(int)-70000L <
  (int)70000L`, a fold folded again (C 1003); `(y * 0) == 0` in a condition, `(y & 0)
  != 0` as an argument, before `?:` (C 1101) - refused without a switch; `-70000L <
  100L` in a condition, `5 < -70000L` (swapped), `70000L == 4464`, `100000L - 99995L
  > 7` (folded by `lconst()` first), before `?:` (C 30004); in a loop's condition
  with `&&`, as an argument, before `?:`, a long variable compared beside them (C
  11103) - without a switch `x86sim.py` stops at the `cmp`. `fuzz_c.py --longs`, seed
  11, 2,000 programs: the corrected mode 2,000 correct; the original mode 1,803, 191
  put down to bugs of the original, C1-13 23 of them. Real code (`v7/`, `11_kernel/`,
  `tests/mutos_cpp/c/`, with and without `-F`, `-1`, `c2`) meets neither hook.
- **C1-04** (an assignment passed as a floating argument pops twice), active since
  2026-12-02 (patch 18): every argument is pushed through `sptab`; a floating
  assignment has no row there, so `rcexpr()` compiles it a second time through
  `regtab` and pushes the value from the floating-point stack - but that second try
  runs with `fpkeep` as it is, 0 at a statement's outermost level, and the store at
  the end of the rows of `=`, `+=`, `-=`, `*=`, `/=` (`fstB1<R>`) pops while `fpkeep`
  is 0. Corrected: that second try for `sptab` with `fpkeep` raised, as the first -
  `fstd`, and the push takes the value. The hook is the second try's `cexpr()` call
  (`rule_c1_04()` makes it). Every row with `R` ends in its store, and a row without
  it does not depend on `fpkeep`, so nothing else changes. Measured: an assignment as
  an argument inside an enclosing evaluation (`x = half(d = 3.0)`, an operand) has
  `fpkeep` raised and was right; `+=`, `-=` on a name are hoisted (`sreorder()`) and
  right; the wrong code is an `=`, `+=`, `-=`, `*=`, `/=` to a name, an element,
  through a pointer, on a float too, as the argument of a call that is a statement,
  an assignment's right side, an argument. Triggers: `f = half(d = 3.0)`,
  `half(e = 5.0)`, `half(t[i] += 1.0)`, `half(*p *= 2.0)`, `half(g /= 0.5)` (C
  30253); `note(d = 3.0)` as a statement, `add(d = i, e = 2.0)` in a loop, `add(*q
  -= 1.0, e)` (C 5462) - both refused without a switch ("floating point stack
  underflow"). A fuzzer of such calls (not kept: statements, assignments, sums,
  conditions, two arguments, `int` results; values exact in a float), 1,200
  programs: all C's values with `-F`; without a switch 46 of the first 300. Real code
  (`v7/`, `11_kernel/`, `tests/mutos_cpp/c/`, all modes, with and without `c2`) never
  passes the hook's condition.
- **C1-08** (`longrel()` overwrites the saved `xzero`), active since 2026-12-02
  (patch 19), group B's last: where `cctab` has no row for a long value tested
  (`l & m`), `longrel()` tests it word by word and keeps the label it makes in the
  variable that holds the saved `xzero`, so `xzero` comes back as a label number; an
  enclosing long comparison's row - its operands computed before its branches - then
  has `xlongrel()` index `lrtab[]` with it (`if (l > ((l & m) ? m : 7L))`), which the
  port refuses. Measured on `c1fuzz.py`'s generator (seeds 1 to 3, 6,000 programs,
  the port alone): 20 refusals, 19 of this kind, each in one statement - not, as the
  bug list had it, from an earlier statement (`longrel()` sets `xzero` on entry) -,
  the 20th C1-13's (`xop` 0, a long comparison of two constants as a value).
  Corrected: `xzero` restored after `longrel()` to what it was before the call; the
  rule makes `cbranch()`'s call (`longrel()`'s only caller), so the ported
  `longrel()` stays the original's. Logged where a comparison was compiled by a row
  after one inside it left a label: 21 programs of seeds 1 and 2 - the 16 refused at
  `lrtab[]`, four the original refuses earlier for another bug, and one whose row has
  no branch of `xlongrel()` after the label (the same code in both modes); none
  refused at `lrtab[]` with `-F` in the 6,000. Triggers: `l > ((l & m) ? m : 7L)` in a
  condition, `m < ((l & n) ? l : 2L)` as a value, `((l ^ m) ? l : m) == 6L` (C 103);
  in a loop with a long array's elements, as a loop's condition through a long
  function's value (C 304) - refused without a switch. `x86sim.py` reads `#_a
  +2(di)` now (the second word of a long element of an external array, `c1`'s
  `#1+2(IJ)`), which the second trigger needs.
- **Verified** (2026-12-02), the three patches 17 to 19 (C1-12 with C1-13, C1-04,
  C1-08), each on its predecessor on a fresh clone of `9d6c5fe`: `make` without a
  warning, `make test` exit 0, `check_corrected.py --realbin --fuzz 0` (the triggers
  also linked and run under `mutosemu.py`, with and without `c2`), `make check-docs`;
  `git apply --check` one after another. Against the emulated original, all three
  applied: `c1trees.py --depth 4` 131/132, `c1fuzz.py` seed 1 and seed 5 (175 same
  each), 0 different - the original mode is unchanged. Step F4 is done: every
  correction the owner chose on 2026-11-30 is active, and the bugs of the original
  `c1` found on the way are corrected, but C1-18 (listed).

### Step AS: the port of `as` (done; verified 2026-12-02)

Decided 2026-12-01 (`docs/TOOLCHAIN_PLAN.md`, decision 9, section 7.3): `as` is
ported from its binary as every other tool, between F4 and F5, `mutos_as`'s
extensions kept. **Done 2026-12-02** - `src/mutos_as/README.md` describes it; the
re-implementation is in the git history.

**The port.** The original (0411, text 26,944 bytes, data 27,564, stripped) is a C
program around a yacc parser with no v7 counterpart. Its functions are mapped in
`tests/realbin/asmap.txt` (`asdis.py` disassembles them): `yyparse()` with the
grammar's 150 actions (`as1.c`; pass 1 writes the intermediate file), `main()`, the
code, pass 2 and the symbol table (`as2.c`), the lexer and the lookups (`as3.c`),
and an old `libc.a` - stdio with `malloc()`'d buffers, `_doprnt()`, `malloc()`,
`mktemp()`, the string functions, `atof()` (`aslib.c`). They run on an image of the
original's 64K data segment (`as.h`): its initialized data at 0 (`asdata.c`,
`tests/realbin/astables.py --c`), every global at its address, the heap from the
original's break, 16-bit pointers and ints, signed chars; what the image does not
model - the original's stack frames, a value the stack left - is refused (exit
status 2, "... refused"). The floating constants go through `fltconst.c`, which
since this step also says where `atof()` overflowed and what its frame held (AS-03).

**The extensions, kept** (`src/mutos_as/v30/`, `asrules/`): `-1` - the seventeen
words, the forms (`push` and `imul` of a constant, a shift by a constant, `enter`),
the error for a byte constant `*n` outside -128..127, the report on stderr
(decision 16) -, `-F`, `-H`, `MUTOS_MODE` and L-05. The original's parser tables
cannot take new forms, so `-1` brings its own: `tests/realbin/asgram.py`, an
LALR(1) generator with v7 yacc's packing, gives for the original grammar (read
from the binary's tables by `astables.py --grammar`) tables equal to the binary's
(a one-to-one map of states, `astables.py --check-v30` proves it each time), then
the grammar with rules 153 to 164 - which differs from the original only where the
original reports a syntax error (a simulation relation) - gives
`v30/v30tab.c`. Without `-1` the original's tables are used.

**What changed for the chain** (each the original's behaviour now, where the
re-implementation had its own): the options (`-e` and `-l` exist, `-W` and the
other letters are "Unknown option ... ignored"), the messages and exit statuses (an
error 2, the floating overflow 4 with AS-03's text), `1:`/`1f`/`1b` a syntax error
(open item 8 closed), a label after a `.comm` of its name taken (the finding of
2026-11-30, "`.comm` and a definition", closed), AS-04 to AS-14 reproduced or
refused (`docs/MUTOS_ORIGINAL_BUGS.md`), and with `-1` only: the eight 8086
spellings `inb`, `outb`, `movsw`, `scas`, `scasb`, `repe`, `repne`, `bloss`, the
error text "Value out of range for a byte constant *n (-128 to 127)" (exit status
2), a shift by a symbol's count: defined before, its value (`sal ax,*N` with `N=3`:
`C1 E0 03`), defined after, `C1 /x ib` with the count from pass 2 even for 1 (the
original without `-1`: "Value error" for a later symbol; the re-implementation took
a symbol's 1 and refused any other count). The tests that spelled the
re-implementation's messages follow the original's (`tests/mutos_as/check_switches.sh`,
`tests/rules/check_v30.py`'s "Short jump out of range"); `check_accounting.py`
takes `cc`'s temporary names as one, since `as` now names its input in the count of
its errors. `as` writes a temporary file into the root's `tmp/`, which the
re-implementation did not; without one the original writes through a null FILE and
loops, the port refuses - so `src/libc_fixed/`'s `fix_archive.py`, `check_copy.py` and
`objsrc.py` give it a root of their own (in a fresh clone `mutos_root/` is made after
`libc_fixed`, found by the check on a fresh clone); the corrected `libc.a` it builds
has the same 168 members, byte for byte.

**Checked:**

- `make test`: exit status 0 - the golden objects (75 of 76 as the original, 76 with
  `-1`), the switches, the compiler's output, the kernel with `-1` through its
  makefile (`check_v30report.py`), the rules with their accounting.
- Against the emulated original (`tests/realbin/README.md`, "The port of `as` against
  it"): `ascmp.py goldens` 432/432 `same`; `ascmp.py cases` 198 of 202 `same`, pinned:
  `-1`'s report, the crash of byte `0351` and the text of an overflow past `atof()`'s
  frame (both refused), an empty character constant (refused, AS-16);
  `asfuzz.py` - `mix` 1,000 (`--mutate 0.5`), `prog` 2,000, `insn` 1,000, `corpus`
  1,400, `cc` 900, `--words` 5,582 cells -: every case the original finishes the same,
  the ones it does not (AS-06, AS-09, crashes) refused. `make check-realbin` runs
  `astables.py --check-c` and `--check-v30`, both pins and three fuzz runs.
- Against the re-implementation, whose `-1` objects made the kernel that booted on the
  A7100 (2026-11-28): every C source of the tree compiled with `-1`, `-O -1`, and
  without, 488 compilations - the same objects and the same report of `-1` (332
  80186/V30 instructions). The owner's kernel tree is not in the repository: the
  kernel built with `-1` there should be the one that booted, byte for byte
  (`docs/KERNEL_BUILD_V30.md`).

**Found** (`docs/MUTOS_ORIGINAL_BUGS.md`): AS-15 (a name with a negative hash sum is
entered below the hash table - the cause of AS-14's crash too), AS-16 (an empty
character constant takes a byte of the stack), AS-17 (after an illegal relocatable
expression pass 2 relocates by a stale type); AS-03 and AS-06 explained, AS-10,
AS-13 and AS-14 read in the code.

**Decided by the owner, 2026-12-02** (from Claude's recommendations; step F4b of
`docs/TOOLCHAIN_PLAN.md`, not started): the corrected mode corrects AS-03 to AS-18 -
AS-17 by leaving no object after an error - and not AS-01 (the manual pages will
describe the binary's options) or AS-02 (a name alone is a statement: the compiler
writes data words that way). `-1` loses the eight spellings, which the original has
under its own names and nothing in the tree writes; its error for a byte constant out
of range stays as it is; a shift count of `-1` must be 0 to 31 (`sal ax,*300.` is
`sal ax,*44.` today, and from 32 on the 80186, which masks the count, and the V30,
which does not, differ) and known in pass 1 ("Value error" for a symbol defined
after it, as without `-1`). Found while measuring it: AS-18 - the original writes a
byte constant out of range without a message (`add bx,*200.` is `add bx,-56`).

### Step F4b: the corrections of `as` and `-1`'s shape (done; verified 2026-12-03)

The owner's choice of 2026-12-02 (`docs/TOOLCHAIN_PLAN.md`, step F4b; "Step AS"
above), a patch for each part.

**1. `-1` in both modes** (an extension of the language, `src/mutos_as/v30/v30.c`,
not a rule):

- The eight spellings of the re-implementation (`inb`, `outb`, `movsw`, `scas`,
  `scasb`, `repe`, `repne`, `bloss`) are out of `-1`'s table: `-1` is the nine words
  of the 80186/V30 (`pusha`, `popa`, `leave`, `insb`, `insw`, `outsb`, `outsw`,
  `bound`, `enter`) and its forms. With `-1` too each of the eight is a name, as in
  the original (AS-02): one word of data, an undefined external.
- A shift or rotate by a constant other than 1 (`C0`/`C1 /x ib`) takes a count from
  0 to 31, the counts on which the 80186, which masks the count to five bits, and the
  V30, which does not, agree; any other is an error, "Value out of range for a shift
  count (0 to 31)" (the instruction is written all the same and not counted in the
  report, as `push`'s byte constant out of range). `c1` writes 3 to 15.
- The count must be an absolute value known in pass 1, where the length of the
  instruction is decided: a symbol defined further down, an expression of one, or a
  relocatable value is "Value error" with `-1`, as without it (until now with `-1`
  `C1 /x ib` with the count of pass 2, even for 1).
- `tests/mutos_as/v30_speculative/shift_rotate_imm_count_test.s` lost its count of
  33, written to show that the assembler does not mask; its recorded object and
  report follow (`shift 20`). `tests/mutos_as/check_switches.sh` checks the counts 0,
  31 and `/1f` taken, 32, 33, 300, -1 and `/20` refused (also behind a symbol), four
  counts not known in pass 1, and the eight spellings as names.

**2. The corrections of the corrected mode**, each a rule of `src/mutos_as/asrules/`
with its row in `docs/RULES.md`, its entry in `docs/MUTOS_ORIGINAL_BUGS.md` and its
triggers in `tests/rules/check_corrected.py` - new there: the triggers of `as`, each
a source assembled without a switch, with `-H`, `-F` and `MUTOS_MODE=corrected`, the
original's end (exit status, the object's bytes, the messages) and the corrected
mode's pinned, the rule log `met` and `applied` where the correction changes the
output, and with `--realbin` the emulated original the same as the port without a
switch. In the plan's order, (a) the wrong output without a message:

- **AS-04** (`as_04.c`, rule 38): `aam` is `D4 0A`. Triggers: `aam` before `aad`,
  between two `nop`s; `aad` alone as the original.
- **AS-07** (`as_07.c`, `pass2()`): the odd text and data padded, with their
  relocation words, whatever segment came last. Read in the port: the original pads
  under the test its writes are under (the last segment not `.bss`); the text's pads
  become holes where something is written further on, the data's relocation word is
  missing from the FILE that writes the symbols, which then start two bytes early -
  so an odd text alone before `.bss` is short as well (17 bytes for `nop` / `.bss`).
  The rule logs where the object differs. Triggers: odd data then `.bss`, with a
  label (the symbols), an odd text alone, three bytes of data among segment
  switches; as the original: an odd text with a symbol after it, odd data then
  `.text`.
- **AS-08** (`as_08.c`, `assign()`): `name = sym` with `sym` not defined yet is made
  `name = sym+0` by the original's `expr()`, kept as a node and evaluated in pass 2.
  The value `0x7870` of the bug list is the address of `sym`'s symbol on the heap,
  which `assign()` copies with its type 3. Triggers: `bar = 5` after, the label
  `bar` after, `bar` never defined (a reference to `bar`'s external, as `foo =
  bar+0` gives), `.globl foo` (a global text symbol); `bar = 5` before as the
  original. A loop (`foo = bar`, `bar = foo`) is an error now ("Reference loop in
  definition of symbol bar"), where the original wrote two externals.
- **AS-10 with AS-06** (`as_10.c`, rule 117): `(bp)` alone gets a value of its own
  from the pool for its displacement 0, not the last value made; with that nothing
  is written over crt0's far pointer either, and the `.float` after `(bp)` assembles
  (AS-06). The rule logs every `(bp)` without a displacement: whether the stale
  value is made again later in the statement is decided after the hook. Triggers:
  `sub (bp),#16.` after `mov ax,10(bx)`, twice in a row, `mov (bp),#16.`, `(bp)`
  before any value and then a `.float` (the emulated original crashes, the port
  refuses without a switch); as the original: after a `nop` (met), `0(bp)`.
- **AS-11** (`as_11.c`, before `action()`'s switch): a branch to an indirect address
  (rules 69 to 71) writes the `jmp` it skips to as `FF /4`; the three actions are
  made in the rule with `FF` for `EA`, the rest the original's. Triggers: `ble @cx`,
  `@(bx)`, `@10(bx)`, `@x` (with its relocation), `bgt cx`; as the original: `jmp
  @cx`, `beq` to a label.
- **AS-13** (`as_13.c`, `getch()`): measured first - the buffer keeps a line's
  linefeed only up to 126 characters; a piece without one ends in the 0, which the
  lexer returns as token 0, the end of the input, so a *statement* of 127 characters
  or more is a syntax error after which the rest of the file is dropped, and a
  *comment* of 127 comes out right as two lines (later line numbers one too high).
  So the limit of the correction is the buffer's, not the plan's "longer than 127":
  a line of more than 126 characters is an error ("Line too long (more than 126
  characters)"), its rest dropped, the statement ended where the buffer ends - the
  comment of 127 characters too, which the original took. Triggers: a statement of
  127 characters, a comment of 128 ending in a name, a statement and a comment of
  130 ending in `nop`, the comment of 127; a statement of 126 as the original.
- **AS-15** (`as_15.c`, `lookup()`): the sum of a name taken unsigned for its
  bucket. The known cases (`ascmp.py cases`) come out the same in both modes - their
  words below the table are harmless -, so the triggers aim at the original's
  globals just below it: bucket -24, the line number (a later message says "line
  30857"), -25, the location counter (a `.bss` of 30,816 bytes); -2, `.`'s name, as
  the original with the rule met. The rule logs every name hashed below the table.
- **AS-18** (`as_18.c`, `imm8()` in `as1.c`): a byte constant `*n` that a form writes
  as a byte is checked against the form's range - -128..127 sign-extended into a word
  (`83 /x ib`), -128..255 with a byte operand (`mov` of a byte, the arithmetic and
  `test` of a byte), 0..255 for `int` -, in pass 1 or, for a value known only then,
  in pass 2; out of range an error. The five actions call `imm8()` with their form's
  range instead of `emit_vbyte()`; the pass-2 check is the one `-1`'s `push` and
  `imul` had (`as_v30_range()`), made a shared check of `asrules.c` - a byte's
  record flagged, its check queued (`as_byte_check()`, `as_byte_checked()`).
  **Found with it**: a constant `#n` in a byte form is cut the same way, and the
  compiler relies on it - `c1` writes the int value of an expression assigned to a
  char, whose low byte is C's conversion: `parm |= 040000` of a char in the kernel's
  `amx.c` is `orb *23.(bx),#16384.` (C's no-op), `&= ~0200` in `dlock.c` and `slp.c`
  is `andb *7.(bx),#-129.`. A first version that checked `#n` too refused those
  three kernel sources; the rule checks `*n` alone. Triggers: `add bx,*200.`,
  `*-129.`, `cmp cx,*128.`, `mov al,*300.`, `int *300.`, `add bx,*N` and `int *N`
  with `N` defined after (pass 2), `movb (bx),*256.` and `*-129.`; as the original:
  the ends of each range, `#n` in a byte form. New in `check_corrected.py`: every
  assembler source of the tree (369 files, plain, `-gC`, `-1`) with `-H` and `-F`
  - the same objects and messages but where L-05 converts a constant.

(b) a crash or garbage instead of a message:

- **AS-03** (`as_03.c`, `c_atof()`): an overflow of `atof()` (L-07) prints `onfpe()`'s
  message with an empty second string - the original's text and linefeed, then `,
  line n` -, exit status 4; the port no longer refuses where the original's text
  would run past `atof()`'s frame. Triggers: `.float 1e300`, `.double 2e305` on line
  3; `.double 1e40` as the original. The tree's check allows the one source made to
  meet it, the probe `tests/mutos_as/float_open/fltsig.s`.
- **AS-09** (`as_09.c`, `eval()`): `/` or `^` by 0, and -32768 by -1, are an error of
  the expression ("Division by zero in an expression", "Division overflow in an
  expression (-32768 by -1)"), the value 0, as an illegal relocatable expression is
  handled (`eval()` returns -1: the statement dropped in pass 1, 0 written in pass 2).
  Triggers: `.word 7/0`, `5^0`, `/8000/-1`, `7/N` with `N = 0` after (the emulated
  original dies, the port refuses without a switch); as the original: divisions that
  do not trap.
- **AS-14** (`as_14.c`, `yylex()` where a token starts): a byte of 0200 or more there,
  or in the name or number the token is (the run `getname()` would read), is an
  error ("Illegal character (0200 or more) in code"), once for each run; at a token's
  start it is skipped with the blanks after it, inside a name or a number it is made
  a blank, so the name ends there. Comments, strings and character constants are not
  lexed and keep their bytes; no source of the tree has such a byte. Triggers: `0200`
  alone (its class is NUL's - token 0, the end of the input: the original's object is
  empty), `0377` before `std`, `0351` (the emulated original crashes, AS-15), `0341`
  in a label, `0346` in a hexadecimal number; as the original: the bytes in a comment,
  an `.asciz` and a character constant.
- **AS-16** (`as_16.c`, `yylex()`): an empty character constant `''` is an error ("Empty
  character constant"), its value 0; without a switch the port refuses as before (the
  original's value is a byte its stack holds). Triggers: `.word ''` before `.word 1`,
  `mov al,*''`; `'a'` and `'ab'` as the original. With `--realbin`, `check_corrected.py`
  accepts the port's refusal where the original's result depends on what the port does
  not model, as `ascmp_cases.txt` pins it.
- **AS-17** (`as_17.c`, `main()` after pass 2): no object after an error - the output
  is removed when an error was reported, so that nothing (`make`) takes it for current
  and the stale relocation type reaches no file. From this patch on every corrected
  run of `check_corrected.py` must end as an assembly must (status 0 exactly without
  an error, an object exactly then), and the earlier triggers' corrected pins with an
  error have no object; the tree's check takes an assembly with errors (the
  `v30_speculative` files without `-1`, `v7/cc/table.s`, ...) to end the same with
  `-F` but for the object. Triggers: a sum of two relocatable values in pass 2 (the
  original relocates by `6752`), a difference of two segments after a sum (by the
  sum's type), a syntax error; no error as the original.

(c) worked around by Robotron in the kernel's `mch.s`:

- **AS-05** (`as_05.c`, `lookop()`): a word the original's search misses is looked for
  in the whole table - `hlt` is `F4`, `fcomsp m` `D8 /3` -, the table untouched.
  Triggers: `hlt`, between two `nop`s, `fcomsp (bx)` (the original: a syntax error);
  as the original: `fstsp` and `fcoms`, which the search finds, and `.byte /f4`, the
  way `mch.s` writes `hlt`.
- **AS-12** (`as_12.c`, rule 59): `jmpi` and `calli` of a plain expression are an error
  ("Far jump or call without its segment (jmpi off,#seg)"), nothing written. **Found
  on the way**: the original has the far jump with its segment - rule 58, `jmpi
  off,#seg` (or `*seg`), five bytes, right: `jmpi /20,#/fffb` is the `EA 20 00 FB FF`
  that `mch.s` writes as five `.byte`s; the bug entry had called the plain expression
  the only direct form. So the plan's "no new syntax for far jumps" needs none.
  Triggers: `jmpi 5` (the `nop` after it at byte 7), `calli _f`; as the original:
  `jmpi /20,#/fffb`, `calli _f,*0`.

**Confirmed by the owner, 2026-12-03**: the three points where the measurement
changed the plan's wording - AS-13's limit of 126 characters, AS-18 for `*n` alone,
and AS-12's error naming the original's `jmpi off,#seg`.

**Not corrected**, as decided: AS-01 (the manual pages will describe the binary's
options) and AS-02 (a name alone is a statement).

- **Verified** (2026-12-03), the seventeen patches `stepF4b_01` to `stepF4b_17`
  against `7de0c03`, each on its predecessor on a fresh clone: `make` without a
  warning, `scripts/check_rules.py`, `make check-docs`, `check_corrected.py --fuzz 0`
  and `tests/mutos_as/check_switches.sh` after each; `make test` exit 0 on the last.
  With all applied: `check_corrected.py --realbin` (74 triggers of 15 corrections of
  `as`, the emulated original the same as the port without a switch, or crashing,
  looping or reading what the port does not model where the port refuses), the tree's
  369 assembler sources the same with `-F` but for L-05's constants, the probe of AS-03
  and the object after an error; against the emulated original - the original mode
  unchanged -: `astables.py --check-c` and `--check-v30`, `ascmp.py goldens` 432/432
  `same`, `ascmp.py cases` as pinned, `asfuzz.py -n 300 -s 1` with `--gen cc`, `--gen
  mix` and `--gen mix --mutate 0.5`: no serious difference. The accounting (`make
  test`): every difference of the corrected mode in the compiler's output accounted
  for - none of `as`'s rules is applied there.

### Step F5: the corrected mode the default (done 2026-12-03, verified 2026-12-03; the corrected kernel booted on the A7100 2026-12-05)

Decision 13's change (`docs/TOOLCHAIN_PLAN.md`, step F5), as a series of patches:
the checks first, then the one line, then the kernel.

**1. Every check names its mode** (no change of behaviour). Each check that compares
the tools with the goldens or with the emulated originals runs them in the original
mode itself: `MUTOS_MODE=original` in the environment it gives them (a switch on a
command line still wins), whatever the default - the shell scripts of the goldens,
`check_driver.py`, `check_corpus.py`, `check_editors.py`, `check_tools.py`,
`check_root.py`, `check_v30.py`, `check_v30report.py`, `check_x86sim_v30.py`,
`fuzz_c.py` without `--mode`, the runners of the ports in `tests/realbin/` (`c0cmp`,
`c1trees`, `c1fuzz`, `c2fuzz`'s generator, `cccmp`, `ascmp`, `ldcmp`, `utilcmp`),
`check_rflag.py`, the runtime checks and kits (`rtcheck`, `linkcheck`, `foldcheck`,
`hwkit`, `v30kit`), and `src/libc_fixed/`'s build (`fix_archive.py`, `objsrc.py`,
`check_copy.py`: the reconstructed sources are written for the original `as`). Found
with a build of the tools whose default logged every run without a switch or
`MUTOS_MODE` (command line, directory, calling script) and `make all`, `make test` and
the parts of `make check-realbin` that run a ported `c0`, `c1`, `cc`, `as` or `ld`. The
checks of the modes run the original mode by name as their reference and compare the
run with neither switch nor variable with the default mode's, which
`tests/rules/modes.py` names: `check_corrected.py`'s triggers of `c1`, `ld` and `as`
(five runs each), `check_root.py`'s `-lc`. `check_accounting.py`'s base is the original
mode by name, its `-1` configuration `-H -1` (with it only V30 rules may apply).
Two checks outside `make test` had been broken since the port of `as` (step AS), both
writing a word the original `as` gets wrong in the original mode: `rtcheck.py`'s
harness `hlt` (AS-05: a data word naming an undefined `hlt`, the link failed) and
`v30time.py`'s unit `aam` (AS-04: D6 0A, its loop decoded without the jump). Both
write the bytes now (`.byte /f4` as the kernel's `mch.s`; `.byte /d4,/0a`, what the
kit had on the A7100).

**2. The default** (`src/h/mutos_mode.h`: `MUTOS_MODE_DEFAULT` is `MUTOS_CORRECTED`;
`tests/rules/modes.py`). Without `-F`, `-H` and `MUTOS_MODE`, `cc` (with `c0`, `c1` and
`as` through it), `as` and `ld` are in the corrected mode: `c1` corrects what
`docs/RULES.md` lists, `as` too (AS-17: no object after an error), `ld` takes
`lib/fixed/libc.a` for `-lc` (LIBC-F). `-1` without `-H` builds corrected 80186/V30
code; `check_v30.py` has `--mode` and runs in `make test` in the corrected mode too (60
programs of each kind; `make check-realbin`: its triggers linked and run).

**3. The kernel.** From the repository's sources the corrected kernel differs from the
original by the corrected `arith.a` alone: of the 13 kernel C sources only `amx.c`
applies a rule (C1-03, twice, with and without `-1`), and the 7100 configuration does
not link `amx.o`; no kernel assembler source changes (`check_corrected.py`'s tree
check); the kernel's link meets none of `ld`'s corrections and names `arith.a` by path
(no LIBC-F). With the copy put in place by hand the text is 50,560 bytes instead of
50,496. New: `scripts/kcmp.py -t CONF REFCONF -l LOG` - every object that differs
accounted for by an `applied` entry of `c1` or `c2` for its source, the kernel by its
objects and by `conf/arith.a` when that is the corrected copy; exit status 0 only then.
`tests/rules/check_kernel_mode.py` (in `make test`): `main.c`, `sys.c`, `tty.c`,
`v30ide.c`, the AMX driver and `mch` through the kernel's makefile with
`MUTOS_MODE=original`, `=corrected` and unset - unset the default's build byte for
byte; `kcmp.py -t -l`: `amx.o` accounted for by C1-03 2, the rest the same, with the
original build's log not accounted for; the kernel's row with each `arith.a`. The
guide for the owner's tree: [`docs/KERNEL_BUILD_CORRECTED.md`](docs/KERNEL_BUILD_CORRECTED.md)
(build with the rule log, `kcmp.py -t -l` against the reference build, test medium,
boot; optionally the same with `-1`). The original kernel is built with
`MUTOS_MODE=original` since (`docs/KERNEL_BUILD.md`, step 5; `KERNEL_BUILD_V30.md`,
step 1). **Booted on the A7100 on 2026-12-05** (4., below).

**4. The kernel on the A7100** (2026-12-05; what the host and the machine printed, and
the owner's report, are `tests/rules/hwlog_2026-12-05.txt`). Built on the owner's tree
by `docs/KERNEL_BUILD_CORRECTED.md`, its result as the guide expected it, line for line:
the `size` line `50560+8288+44600 = 103448b = 0312030b`; `kcmp.py -t -l` against the
reference build of the original mode: `amx.o` (text 7,652 against 7,644) accounted for
by C1-03, twice, the kernel (text 50,560 against 50,496, data and bss the same) by it
and the corrected `arith.a`, 60 objects the same, exit status 0. So in the owner's tree
the corrections changed the code of `amx.c` alone, which the 7100 configuration does
not link, and the kernel is the original's but for `aldiv.o`,
`ldiv.o` and `lrem.o` of the corrected `arith.a`. **It boots and works**: `dmesg`,
`ls -l /`, a program compiled with the machine's `cc`, the kit of step V4
(`v30check.sh`: every value as expected), the file system check clean afterwards.
With it F5 is done, and stage F.

Step 9, the same with `-1` (optional; such a kernel runs on the V30 or an 80186 only):
`v30report.py --forms` as on 2026-11-28 - 58 of 58 sources, 1,310 80186/V30
instructions (push 856, shift 208, imul 246), each a probed form; `kcmp.py -t -l`
against the V30 build of `KERNEL_BUILD_V30.md` (the original mode): `amx.o` (7,264
against 7,256) accounted for by C1-03, the kernel (49,216 against 49,152) by it and
`arith.a`, 60 the same, exit status 0 - the corrections change the V30 kernel exactly as
they change the 8086 one (8 bytes in `amx.o`, 64 in the kernel). It boots with no
issue. The `size` line of the first report, `49152+8288+44600 = 102040b = 0307230b`, was
the reference's (the V30 kernel of 2026-11-28); asked the same day, the owner sent this
build's, `49216+8288+44600 = 102104b = 0307330b` - the line the guide's step 9 now
gives -, and `kcmp.py -t -l` run again with the `kcmp.py` below: `amx.o` `accounted
for: C1-03 2` alone, the kernel as before, `accounted for: 2, same: 60`, nothing
unaccounted for (exit status 0).

**`kcmp.py -l` and the V30 rules** (2026-12-05). The accounting counts the entries of
the corrections only, not those of V30-PUSH, V30-SHIFT and V30-IMUL: `kcmp.py -l`
compares two builds made with the same flags, so with `-1` (the guide's step 9, against
the V30 build of `KERNEL_BUILD_V30.md`) both have the V30 rules, and without `-1` they
are not applied. Until then they counted: the owner's step 9 listed `amx.o` as
`accounted for: C1-03 2, V30-IMUL 304, V30-PUSH 99, V30-SHIFT 2` (log entries: V30-IMUL
is `c1`'s 162 products and the 142 lengths `c2` measured), and an object of that
build that differed by something else would have been accounted for by its V30 entries
- 45 of the 58 sources compiled with `-1` have some (the 45 objects the V30 rules
shortened on 2026-11-28). `check_kernel_mode.py` now builds its tree
with `CFLAGS="-c -O -K1024 -1"` in both modes too: `amx.o` accounted for by `C1-03 2`
alone (the owner's line, reproduced from the repository's `amx.c` with the same counts;
on his tree the same day the rerun gave `C1-03 2` alone), the others the same; the `-1` build against the 8086 build of the original mode - whose
objects with 80186/V30 code differ by the V30 rules alone - not accounted for, exit
status 1. Both checks fail with the `kcmp.py` of F5. The guide's step 9 gives what to
expect (the `size` line `49216+8288+44600`, the `kcmp.py` lines).

- **Verified** (2026-12-03), the five patches `stepF5_01` to `stepF5_05` against
  `6cf3bce`, each on its predecessor on a fresh clone: `make` without a warning,
  `scripts/check_rules.py`, `make check-docs` (the new files staged); `make test` exit 0
  after 02 (the original default), after 03 (the corrected default: `aam` without a
  switch D4 0A) and after 05 (with `check_kernel_mode.py`: 37 checks). The audit build
  (the default logging every run without a mode) after 03: `make all` nothing, `make
  test` only `check_corrected.py`'s 234 runs without a switch, `check_root.py`'s one and
  `check_kernel_mode.py`'s 23 - the runs that test the default. On the end state, the
  parts of `make check-realbin` that run a ported tool, with small counts: `c1trees.py`
  depth 4 (131/132, one refused on purpose), `c1fuzz.py`, `c0cmp.py goldens`, `c0fuzz.py`,
  `ldcmp.py goldens` 1572/1572 and `cases` (both modes), `ldfuzz.py` (both modes),
  `check_rflag.py`, `cctrace.py goldens`, `cccmp.py` cases/run/programs/goldens,
  `ccfuzz.py`, `c2fuzz.py` (both generators), `ascmp.py goldens` and `cases` as pinned,
  `asfuzz.py` (cc, mix), `astables.py --check-c`/`--check-v30`, `utilcmp.py`,
  `ranlibcmp.py`, `makecmp.py`, `check_root.py --realbin`, `check_corrected.py --realbin`,
  `check_v30.py --realbin` in both modes, `v30kit.py --check`, `v30time.py --check`,
  `rtcheck.py` (the four runs of `check-runtime`), `linkcheck.py`, `foldcheck.py`,
  `hwkit.py`: all as before; `make fuzz` (500 programs against the real `c0` and `c1`):
  499 correct, 1 as the real compiler.

## `make install` (done 2026-12-05, verified 2026-12-05)

Decision 17 of `docs/TOOLCHAIN_PLAN.md` (section 8), the owner's choices of
2026-12-05: `make install` (`scripts/install.sh`) puts

- the thirteen commands `mutos_cc`, `mutos_as`, `mutos_ld`, `mutos_ar`,
  `mutos_ranlib`, `mutos_make`, `mutos_nm`, `mutos_size`, `mutos_strip`,
  `mutos_tsort`, `mutos_lorder`, `mutos_ed`, `mutos_em` into `$(BINDIR)`
  (`$(PREFIX)/bin`, `PREFIX` by default `/usr/local`);
- the installed MUTOS root into `$(ROOTDIR)` (`$(PREFIX)/lib/mutos_root`): the
  passes `cpp`, `c0`, `c1`, `c2` as programs in its `lib/` (not in `BINDIR`),
  `bin/` links to the commands (`../../../bin/mutos_cc`), `lib/crt0.o`,
  `lib/libc.a` at its `__.SYMDEF` time, `lib/fixed/libc.a` at the time
  `src/libc_fixed/` gave it, the 73 original headers in `usr/include/`, an
  empty `usr/lib/`, and `tmp` a symbolic link to `/tmp`;
- the manual pages of `man/` into `$(MANDIR)/manN/` (`$(PREFIX)/share/man`), by
  their suffix; a page's string `Mr` is set to the installed root. Today these
  are the six old pages, which stay as they are until the manual pages are
  written (`docs/TOOLCHAIN_PLAN.md`, section 8.2: what the new ones bring).

The commands and passes are built a second time for it, in a temporary copy of
`src/`, with the installed root compiled in as `MUTOS_ROOT_DEFAULT`; the build
tree's tools and `mutos_root/` stay as they are. `DESTDIR` stages the files for
a package. The four places must be absolute paths of `A-Z a-z 0-9 _ . / + -`;
`ROOTDIR` may not be the tree's own root. `make uninstall`, with the same
variables, removes the same files and then the root's empty directories - a
library put into the root's `usr/lib/` stays. `make -n install` installs nothing
(the recipe has no `+`).

**Checked** by `tests/install/check_install.py` (in `make test`): one
installation into a temporary prefix, staged with `DESTDIR` and moved into place.
The files (the commands alone in `bin/`; the root's links under the names of the
tree root's `bin/`, the passes as programs under those of its `lib/` links;
`crt0.o`, `libc.a` with its time, the copy with its time, the headers file for
file, `tmp`, nothing else; the pages, a test page's `Mr` the installed root);
nothing outside the stage's prefix; no installed file naming the tree's root or
the stage, the eleven programs that look up the root naming the installed one;
the installed tools, `MUTOS_ROOT` unset, giving the tree's bytes - `cc` on a
program with `<stdio.h>` without a switch, with `-O`, `-H` and `-O -1`, on
`08_float/01_floatbas.c`; a library made by `ar` and `ranlib`, put into the
installed root's `usr/lib/` and linked with `-lx`; `make` running `cc` through
the root's `bin/`; `lorder`, `nm`, `size`, `strip`, `ed` -; `uninstall` leaving
the library and its directories, a second one the root gone. 365 checks. Broken
on purpose, it fails: tools built with the tree's root (the compiles still
agree, since the tree's root exists; the library linked from the installed root
and the search for the tree's path do not), a directory for `tmp`, a page with
`Mr` not set.

- **Verified** (2026-12-05), the patch `install_01_make_install` against `cce0155`
  on a fresh clone: `make` without a warning; `make test` exit 0 (with
  `check_install.py`, 365 checks); `make check-docs` clean; by hand `make install
  PREFIX=...` and `make uninstall` (nothing left but the empty `bin/`, `lib/` and
  `share/man/manN/`), a second install over the first, and `make -n install`, which
  installs nothing.


(The re-implementation's, until 2026-12-02. The port has the original's
instruction table - `tests/realbin/astables.py --optab` - and, with `-1`, the
words and forms of `src/mutos_as/v30/v30.c`, which are this section's
80186/V30 set; `tests/realbin/asfuzz.py --words` compares every word with the
original.)

This is the detailed breakdown requested for this document. "Confirmed real" means
verified byte-exact against an actual hardware-linked object file; "unconfirmed" means
implemented per the standard 8086/80186 ISA (and, where available, hand-checked via a
smoke test) but never exercised by any real sample. `MUTOS1700_Assembler_as.pdf` (this project's
only period-accurate reference manual) documents the **K1810WM86**, a 1:1 Soviet clone
of the plain 8086 — it does not cover any 80186/V30 opcode at all, confirmed by
grepping all 51 OCR'd pages for "80186"/"V30"/"V20". 80186/V30 coverage below is
therefore either backed by real corpus evidence or added speculatively toward the
project's stated goal of broad 80186/V30 support in the final version, with no
manual/corpus material to check it against.

### 80186/V30 opcodes — implemented

| Mnemonic | Opcode | Status |
|---|---|---|
| `pusha` | `0x60` | implemented — no real corpus sample; cross-checked¹ |
| `popa` | `0x61` | implemented — no real corpus sample; cross-checked¹ |
| `push #imm16` | `0x68 iw` | implemented — no real corpus sample; cross-checked¹; run on the V30³ |
| `push *imm8` | `0x6A ib` | implemented — no real corpus sample; cross-checked¹; run on the V30³ |
| `insb` | `0x6C` | implemented — no real corpus sample; cross-checked¹ |
| `insw` | `0x6D` | implemented — encoding **confirmed real** (`mch.s`'s `.byte /6d`, `mch_insw_outsw.s`); the original `as` has no such mnemonic (AS-02) |
| `outsb` | `0x6E` | implemented — no real corpus sample; cross-checked¹ |
| `outsw` | `0x6F` | implemented — encoding **confirmed real** (`mch.s`'s `.byte /6f`, `mch_insw_outsw.s`); the original `as` has no such mnemonic (AS-02) |
| shift/rotate, immediate count ≠1/CL | `C0`/`C1 /digit ib` | implemented (register + indirect-memory dest) — no real sample (every real sample uses count=1 or CL); cross-checked¹; its length in pass 1 corrected 2026-11-14 ("Step V2" above: the labels after it were a byte low); written by `c1 -1` since then (V30-SHIFT); `sal`/`sar`/`shr` of a register run on the V30³ |
| `leave` | `0xC9` | implemented — no real corpus sample; cross-checked¹ |
| `enter framesize,nestlevel` | `0xC8 iw ib` | implemented — no real corpus sample; cross-checked¹ |
| `bound reg,mem` | `0x62 /r` | implemented (indirect-memory operand only, matching this codebase's LDS/LES/LEA convention) — no real corpus sample; cross-checked¹ |
| `imul dst,imm` (2-op) | `0x69`/`0x6B /r` | implemented — no real corpus sample; cross-checked¹ ²; run on the V30³ |
| `imul dst,src,imm` (3-op) | `0x69`/`0x6B /r` | implemented — no real corpus sample; cross-checked¹ ²; run on the V30³ |

¹ "Cross-checked" = independently re-encoded with NASM (`CPU 186`, `BITS 16`, `-O0`)
and/or independently re-decoded with `objdump -D -b binary -m i8086`; see
`tests/mutos_as/v30_speculative/README.md`. This is a **strictly weaker** confidence
tier than "confirmed real" and does **not** change any row's fundamental status below —
no real MUTOS 1700 toolchain exists that supports these opcodes to produce genuine
hardware-linked golden output against. Do not read "cross-checked" as "verified"
anywhere else in this document's terminology.

² The question that README raised on this row - `encode_imul_imm()` took the form
from the marker alone, so `imul cx,ax,*200.` was encoded with the low byte `0xC8`
(a multiplication by -56), where NASM takes the word form - is closed since
2026-11-14 by the owner's decision: `mutos_as` refuses a `*n` outside -128 to 127,
for `imul` as for `push` ("Step V1" above).

³ "Run on the V30" = `mutos_as -1`'s bytes executed on the owner's A7100 with its NEC V30
(2026-11-21): step V4's probes (`push *n.`, `push #n`, `push #`address; `sal`, `sar`,
`shr` of each of six registers by 3 to 15; `imul ax,*n.`, `imul ax,#n`) and step V4b's
timing kit (`imul ax,bx,*n.`, `imul ax,bx,#n`) - every result and every defined flag as
the forms' definitions give them ("Step V4", "Step V4b"). That confirms what the CPU does
with these encodings; it is not a golden - no MUTOS 1700 tool on the hardware writes
them.

Every 80186 addition covered in this project's working spec (register/flag behavior
aside, which is a CPU runtime distinction, not an assembler-encoding one) is now
implemented in at least best-effort form. **Only INSW/OUTSW carry real hardware
confirmation** in the sense of a golden — the other twelve entries are unconfirmed by
a real sample, and would have been the first candidates for verification had real
V30-targeted source/object pairs become available - as far as the owner knows there are
none (2026-12-13: his A7100 with the V30 is presumably the first and only MUTOS 1700
system for it; open item 2). They carry independent-tooling cross-checks (see
above), and the five rows marked ³ - every form `-1`'s rules write among them - ran on
the V30: the evidence there is, in the absence of a real MUTOS 1700 toolchain that
supports them.

**Behind the switch `-1` since 2026-10-25 (`docs/TOOLCHAIN_PLAN.md` section 4, step 5).**
Until then `mutos_as` always accepted these instructions; the original `as` has
none of them and assembles each such word, silently, as a reference to an undefined
external (AS-02). Without `-1` `mutos_as` does what the original does (the
mnemonics are unknown words, the 80186 forms of `push`, `imul` and the shifts are
refused); `mch_insw_outsw.s` and `tests/mutos_as/v30_speculative/` (seven test files
covering the twelve rows without a real sample, cross-checked with NASM and objdump -
its `README.md`; the session that added them is recorded in
[`docs/history/status_m2_as_v30.md`](docs/history/status_m2_as_v30.md)) are assembled
with `-1` (`tests/mutos_as/check_switches.sh`, in `make test`).

### Untested / unconfirmed opcodes (implemented, no real sample)

Self-documented as `UNCONFIRMED`/"no real sample" in `encode.c`, beyond the 80186 set
above:

- `jnae`/`jnb`/`jng`/`jnge`/`jnl`/`jnle` — Jcc alias spellings (opcode itself is
  confirmed via the "positive" spelling; the alias acceptance is not).
- `bloss` — 5-letter alias of the confirmed-real 4-letter `blos`.
- `cmps`/`cmpsb`/`scas`/`scasb`.
- bare `movs` defaulting to the word form (`0xA5`); `movsw` (only `movsb` is directly
  confirmed real).
- `inb`/`outb` as accepted synonyms for the confirmed-real bare `in`/`out` byte forms.
- `aam`/`aad`.
- `clc`/`cmc`/`stc`/`hlt`/`lahf`/`sahf`/`into`/`xlat`/`lock`/`daa`/`das`/`aaa`/`aas`
  (unambiguous single-byte, zero-operand 8086 opcodes with no encoding quirk possible).
- `lds`/`les` (same ModRM shape as the confirmed-real `lea`, opcode itself untested).
- Group1 store-direction ("+1", `r/m,reg`) form — the load direction ("+3") is
  confirmed real; the store direction follows the identical rule but has no direct
  sample.
- `incb`/`decb` (byte-sized `FE`/`FF` ModRM form — only the word short-form `40–4F` is
  directly confirmed).
- XCHG general `reg,mem` ModRM form — only reg,reg and the AX-shortcut forms have real
  samples (see "missing" below for the case that's not implemented at all).

Of these spellings, `bloss`, `scas`/`scasb`, `movsw`, `inb`/`outb`, `repe` and `repne`
are not in the original `as`'s mnemonic table (read from its binary, 2026-10-20, and
run through all operand shapes by `asfuzz.py --words`, 2026-10-25): the original
assembles each as a word referring to an undefined external (AS-02). They are
`mutos_as`'s own spellings and are kept (step 5 of the plan: no source the
toolchain makes uses them, and the object differs only where someone wrote them).
`aam` is confirmed against the original's binary and differs from it: the original
writes `D6 0A` (AS-04), `mutos_as` the instruction's `D4 0A`; the same for `hlt`, which
the original does not find (AS-05) and `mutos_as` writes as `F4`. `incb`/`decb` of a
register, `xchg` with a memory operand and the shift of a global are now confirmed
against the original's output too.

### 8086 opcodes still missing

Identified from `MUTOS1700_Assembler_as.pdf` Anlage A/B (the K1810WM86 base-chip
manual) and, since 2026-10-25, measured against the original binary and its table of
273 words (`asfuzz.py --words`, `tests/realbin/ascmp_goldens.txt`):

- **Done 2026-10-25**: `ret`/`reti` with an immediate (`C2 iw`/`CA iw`), the one-byte
  `int *3.` (`CC`; the original does that, `int *4.` is `CD 04`), `xchg`/`xchgb`
  with a memory operand in either order, `test`/`testb` of memory and register,
  `pop` of a memory operand, `lds`/`les` with an address, and the shifts and rotates
  of a bare address (`shl _g,cl`; the old note that Group2 had no DIRECT destination).
- **`esc`/`escb`** (`0xD8`-`0xDF`, coprocessor escape): not missing in the original's
  sense - the original has neither word (it reads them as undefined symbols); its
  8087 words (`fadd`, `fld`, ..., 113 of them, used by `asf`, the assembler
  `cc -f` calls) are what makes the escape bytes. `mutos_as` has none of them.
- `lods`/`stos` under their literal Anlage-A spelling: the original does not have
  them either (it has `lodb`/`lodw`/`stob`/`stow`).
- `bc`, `bnc` (the original's carry branches) and `scab`/`scaw`: in the original's
  table, not in `mutos_as` - in it since the port (step AS); `bc` and `bnc` an
  error in the corrected mode since 2026-12-13 (AS-20).
- Forms the original takes and `mutos_as` refuses (rare by hand, absent from the
  compiler's output and from the corpus): `pop cs`; a byte register as the operand of
  `push`, `pop` or `lea` (the original takes `pop al` as `pop ax`); `movb` and `cmpb`
  without an operand (`A4`, `A6`); a conditional branch (`bgt`, `ble`, ...) to an
  indirect address (AS-11: the original gets it wrong); `jmpi X` and `calli X` with a
  plain address (AS-12: seven bytes); a statement that is only an expression (a symbol
  plus a number, or a name with a dot such as `mov.b`); an operand of more than 64 tokens;
  `.globl L` twice under `-C`. (`jmpi`/`calli` of a register and `br`/`call` of a byte register are done
  since 2026-10-25.)

Already-known, deliberately-not-implemented gap (corrected 2026-10-25):

- **CALLI/JMPI with a direct address.** The note of earlier sessions - a `d:s`
  (segment:offset) form needing a colon-separated operand syntax - was a guess:
  the original has no such syntax (`jmpi 5:6` and `jmpi 5,6` are syntax errors). It
  has a plain expression, `jmpi X`/`calli X`, which it writes as seven bytes (AS-12).
  Not offered, no corpus evidence of use. The indirect (`@reg`/`@disp(reg)`) form of
  both is fully implemented, and the same as the original's.

### 80186/V30 opcodes still missing

None from this project's working 80186/V30 specification — see the "implemented"
table above. This is **not** an exhaustive audit against a complete 80186 instruction
reference (no such document exists in this project's materials); it reflects full
coverage of the specific instruction set discussed and specified in this project so
far.

---

## The manual pages (written 2026-12-06, verified 2026-12-06)

Decision 18 of `docs/TOOLCHAIN_PLAN.md` (section 8.4), the owner's choices of
2026-12-06 from Claude's questions. `man/` holds seventeen pages:

- section 1, one per command `make install` installs: `mutos_cc.1` (with the
  passes `cpp`, `c0`, `c1`, `c2` and every option of their command lines, and
  the C of the compiler in brief), `mutos_as.1`, `mutos_ld.1`, `mutos_ar.1`,
  `mutos_ranlib.1`, `mutos_make.1`, `mutos_nm.1`, `mutos_size.1`,
  `mutos_strip.1`, `mutos_tsort.1`, `mutos_lorder.1`, `mutos_ed.1`,
  `mutos_em.1`;
- section 5: `mutos_a.out.5` (the object format, with MUTOS's relocation bit 15
  and the data and bss symbols' offsets in an object) and `mutos_ar.5` (the
  archive and the table of contents `__.SYMDEF`);
- section 7: `mutos_as.7` (the assembly language - lexical conventions,
  statements, expressions, operands, directives, every instruction word, the
  8087's, the 80186/V30 words of `-1`) and `mutos_intro.7` (the commands, the
  MUTOS root and `MUTOS_ROOT`, the modes and `MUTOS_MODE`, the bug
  identifiers, the C library and what its copy corrects, the refusals,
  `MUTOS_RULELOG`).

Every page has the sections of the MUTOS 1700 originals (NAME, SYNOPSIS,
DESCRIPTION with the options, FILES, SEE ALSO, DIAGNOSTICS, BUGS) and
ENVIRONMENT; `mutos_cc.1`, `mutos_as.1` and `mutos_ld.1` have `ORIGINAL MODE`,
`CORRECTED MODE` and `80186/V30 CODE` between DESCRIPTION and ENVIRONMENT, the
other commands' pages a section `MODES` (the original mode only). Every bug of
`docs/MUTOS_ORIGINAL_BUGS.md` is in a page by its identifier and its effect:
the corrected ones under `CORRECTED MODE`, the rest under `BUGS` (the `L-`
bugs of `libc.a` in `mutos_intro.7`), with "Refused" where the command
refuses the input. The installed root is the string `Mr` in every page that
shows it. `mutos_c0.1`, `mutos_c1.1`, `mutos_cpp.1` and mutos_aout.h.5 are
gone and listed in `RETIRED_MAN` of `scripts/install.sh`.

Each switch was taken from the port's `main()` and run on a small input, the
messages read from the streams they go to; the assembly language from the
grammar (`tests/realbin/astables.py --grammar`) and from the bytes of each
construct - where the binary and the original manuals differ, the pages
describe the binary (`docs/devlog/m8_install.md`, "The manual pages"). Found
on the way: `as`'s `-g` is on from the start (AS-01 corrected), `bc`/`bnc`
branch on the carry clear and set (listed as suspect; since 2026-12-13 AS-20,
below), and AS-19 (the temporary file left after "cannot open output file";
emulator).

**Checked**: every page by `groff -man -ww` and `mandoc -Tlint` without a
warning (but mandoc's note that it does not parse the date);
`tests/install/check_install.py` (in `make test`) now also checks that every
command has its page in section 1, that every page a page refers to as
`mutos_<name>(N)` is in `man/`, and that the installed pages have the
installed root as `Mr` - 425 checks.

- **Verified** (2026-12-06), the patch `man_01_manual_pages` against `bebff25`
  on a fresh clone: `make` without a warning; `make test` exit 0 (with
  `check_install.py`, 425 checks); `make check-docs` clean.

## `bc` and `bnc`: AS-20 (done 2026-12-13, verified 2026-12-13)

The manual pages left one question (found 2026-12-06): `bc lab` is `72 03
E9 ..` and reaches `lab` when the carry is clear, `bnc lab` (`73 03 E9 ..`)
when it is set - `bhis` and `blo` under other names, the other way round from
the 8086's `jc` and `jnc`. The word table holds, for each long branch, the
opcode of the short jump on the opposite condition; for `bc` and `bnc` it holds
those of `jc` and `jnc` themselves. Whether that is meant cannot be shown (the
manual lists neither word); a slip is likelier. Nothing in the tree uses
either word. The owner chose on 2026-12-13, from Claude's three options, the
one that needs no answer to that question:

- **In the corrected mode `bc` and `bnc` are an error** - "bc would branch
  when the carry is clear (blo: when set, bhis: when clear)", "bnc would branch
  when the carry is set (bhis: when clear, blo: when set)" -, nothing is
  written, and no object is left (AS-17). The rule AS-20
  (`src/mutos_as/asrules/as_20.c`, `docs/RULES.md`), hooked in `action()`
  before AS-11's hook, for rules 68 to 71 (a label, `@m`, `@reg`, `reg`);
  `-1` changes nothing.
- With `-H` (`MUTOS_MODE=original`) the original's bytes, as before; the rule
  log says `met`.
- Not chosen: leaving it documented only, and giving the words the 8086's
  meaning in the corrected mode - with which a source would branch one way
  under `mutos_as` and the other way under the original `as` on the A7100.
  `blo` and `bhis` are the branches on a set and a clear carry in either
  mode.

Recorded in `docs/MUTOS_ORIGINAL_BUGS.md` (AS-20, out of "Suspect"),
`man/mutos_as.1` (CORRECTED MODE) and `man/mutos_as.7` (the branches),
`src/mutos_as/README.md`, `docs/TOOLCHAIN_PLAN.md` (section 6),
`docs/devlog/m7_rules.md` ("AS-20") and `docs/PROJECT_MEMORY.md`.

- **Verified** (2026-12-13), the patch `as20_01_bc_bnc` against `540ab71`
  on a fresh clone: `make` without a warning; `make test` exit 0 -
  `check_corrected.py` with four triggers of AS-20 (`bc` and `bnc` to a
  label; `bc @cx`, `bnc cx`; `bnc @(bx)`, `bc` to an external; `blo`,
  `bhis`, `jc`, `jnc` unchanged), 78 triggers of 16 corrections of `as`, the
  tree's 369 assembler sources the same with `-F` (none has either word),
  `check_rules.py` 52 rules, `check_accounting.py`; `make check-docs`
  clean; both pages without a warning from `groff -man -ww` and `mandoc
  -Tlint`. Of `make check-realbin`, the parts of `as`:
  `check_corrected.py --realbin` (the emulated original gives the pinned
  objects of the original mode for all four triggers), `astables.py
  --check-c` and `--check-v30`, `ascmp.py cases` and `goldens` (432 runs,
  432 the same), and `asfuzz.py`'s three runs (no serious difference) - the
  rule changes nothing in the original mode, which the rest of
  `check-realbin` checks.

## The decisions of 2026-12-13 (verified 2026-12-13)

The owner asked for eight things on 2026-12-13: the three stale places in
the documents brought up to date, help with the one open decision, a
critical look at the bugs of the originals that remain with a
recommendation, a recommendation on `atof.o` and `ecvt.o`, and four points
closed by himself. He chose Claude's recommendations throughout;
`docs/TOOLCHAIN_PLAN.md`, section 9, has the decisions.

1. **The documents.** `docs/MUTOS_ORIGINAL_BUGS.md`'s overview said
   "reproduced" or "refused" for AS-03 to AS-18 alone, without the
   correction of step F4b that their entries describe - each row has
   "corrected in the corrected mode (`-F`)" now (AS-06 with AS-10). Open
   item 8 below said the manual pages still had to drop numeric labels; they
   have none. The plan's section 6 said that `mutos_as` has neither `-l` (the
   listing) nor `-e` (external symbols only); it has both since the port of
   `as` (checked: `as -l` writes `t.L`, `as -e` keeps `_f` and drops `loc`).
2. **`cc -o` with a `.c` or `.o` name** (listed as "Suspect"; measured
   again: `cc -o foo.c` compiles `foo.c` into the program `foo`, `cc -c -o
   obj/foo.o foo.c` writes `foo.o` into the current directory, `obj/` stays
   empty, exit status 0): meant - the MUTOS `cc` replaced v7's "Would
   overwrite" by code of its own, consistent and overwriting nothing. Not a
   bug; out of "Suspect" into the introduction of `cc`'s section of the bug
   list, and `mutos_cc(1)`'s `-o` names the case that surprises. CC-05's
   fix idea no longer proposes v7's refusal. Not chosen: v7's refusal in the
   corrected mode (it would break `cc -o foo.c` and `cc -c -o foo.o
   foo.c`), an error only where the file written is not the one named.
3. **The bugs that remain.** Looked at by what a user of the cross
   toolchain can meet: wrong code from valid C without a message is left
   only in `cpp` (CPP-01, CPP-13, rare spellings); valid C refused, C1-18;
   a link that ends wrongly without a message, LD-10 and LD-11; small things
   with a one-line fix, C1-10, AS-19, CC-01; the rest needs invalid input,
   limits or absurd options, input `c1` never writes, or is a statistic -
   and the tools with the original mode only keep it. New, found while
   looking (and so in the bug list, Workflow Guideline 9): **CC-07** - a
   source whose last component has more than 14 characters is no source to
   `cc` (`cc -c a_rather_long_name.c` does nothing, exit status 0;
   `cc a_rather_long_name.c` gives it to `ld`: "Bad format"), v7's
   `getsuf()`; on MUTOS the kernel cuts such a name, on a host it is common.
   With AR-01 (`ar` never matches a longer name) and MK-12 (`make` refuses
   one) the three tools treated such names three ways. Measured under the
   emulator: `cccmp.py files -c a_rather_long_name.c` and `cccmp.py files
   a_rather_long_name.c` give `same`. **Chosen: step F6** (decision 19) -
   AS-19, C1-10, LD-10, LD-11, CC-01 and C1-18 corrected in the corrected
   mode, and names of more than 14 characters refused by `cc` (CC-07) and
   `ar` (AR-01) in both modes, as `make` refuses them. Not chosen: CPP-01
   and CPP-13 (a mode for `cpp` first); closing stage F as it was.
   Recorded in the plan, the bug list's entries and `docs/PROJECT_MEMORY.md`;
   **not started** - the next step. **C0-09 added to F6 the same day** - found by
   this patch's own `make test` (item 9).
4. **The goldens of Milestone 1** (`myhello`, `idhello`): the owner will not
   supply them. Open item 1 is closed; `CLAUDE.md` and
   `tests/mutos_ld/README.md` no longer wait for them.
5. **`atof.o` and `ecvt.o`** (open items 6 and 7): they are compiled C, and
   their sources are v7's. `ecvt.o` is v7's `ecvt.c`, unchanged; `atof.o` is
   v7's `atof.c` with `exp += eexp;` and `if ((exp >>= 1) == 0) break;`
   written so, and two functions added - `_fltu3()`, empty, whose name
   `stacks.o` asks for so that a program computing in floating point links
   this object (and not `fkatof.o`'s stubs), and `fltrd()`, `scanf`'s
   floating conversion. Found by compiling v7's sources with `cc -O -c` in the
   original mode and comparing the disassembly with the members'. **Chosen
   and done**: `v7/libc/gen/` holds v7's two files (the V7 distribution's
   `usr/src/libc/gen/`), `tests/mutos_cc/libc_recon/` the MUTOS sources with
   a README; `tests/mutos_cc/check_driver.py` runs `cc -O -c` on each and
   compares the object with `libc.a`'s member, byte for byte - the whole
   chain `cpp`, `c0`, `c1`, `c2`, `as -gC`, the floating constants in a whole
   object included. (The corrected mode gives the same two objects;
   measured, not checked.) `NOTICE.md` names the two places.
6. **The 8087 passes** (`c0f`, `c1f`, `asf`, `libf.a`): they will not come -
   the owner's A7100 has no arithmetic processor (K 1810 WM 87). `cc -f`
   keeps failing ("Can't find /lib/c0f"); `mutos_cc(1)` says that the cross
   toolchain has no code for it; the plan's section 6 closes the point.
7. **`em`'s screen mode** (`o`): not needed; it stays refused, and is not
   planned. `em` is the "editor for mortals", which George Coulouris made
   from `ed` at Queen Mary College, London, in 1975-76 (the owner pointed to
   Wikipedia's account); MUTOS's `em` evidently descends from it - the prompt
   `>`, `<` and `>`, the open mode `o` with `o+`, `o-`, `o;`, the commands
   `"`, `&`, `%`, `b`, `h` with `/usr/lib/emhelp/`, `s///n`, `%` and `!!` in
   `!` are QMC `em`'s; QMC's interactive `x` is MUTOS's `z`. Recorded in
   `src/mutos_em/README.md` ("Where `em` comes from", with the sources), in a
   sentence of `mutos_em(1)`, in the bug list's introduction of `em` and in
   `NOTICE.md`.
8. **MUTOS sources for the V30**: as far as the owner knows there are none;
   his machine is presumably the first and only MUTOS 1700 system with a NEC
   V30, and `-1` its first code generation. Open item 2 is closed; the forms
   `-1` writes were checked on his V30 (steps V4, V4b).

9. **Found by `make test`: C0-09 breaks a valid compile by a long path.**
   `tests/install/check_install.py` (since 2026-12-05) compiled the corpus's
   `08_float/01_floatbas.c` by its whole path; in this session's checkout,
   `/home/claude/mutos1700_c_cross_compiler/...`, that path has 77 characters,
   and `c0` said `.../08_float/main:9: Symbol table overflow` (status 1, no
   object) - in a checkout under `/home/<user>/`, as the owner's, the same
   (the earlier checks ran in fresh clones under shorter paths). The cause
   is C0-09: the line mark carries the source's name as `cc` was given it,
   and a name of more than 63 characters runs over `c0`'s `filename[64]` into
   `symbuf`, `hshused` and `hshtab`. The emulated original does the same
   (`cccmp.py files --run -c <79 characters>`: `same`). C0-09's entry and
   `mutos_cc(1)` say so now; `check_install.py` compiles the file by its short
   name in its work directory. The owner added C0-09 to step F6 the same day
   (the plan's section 9.1).

- **Verified** (2026-12-13), the patch `decisions_01_2026-12-13` against
  `5566ef2` on a fresh clone at `/home/claude/fresh/mutos1700_c_cross_compiler`
  (a path as long as a checkout under `/home/<user>/`): `make` without a
  warning; `make test` exit 0 - `check_driver.py` with `cc -O -c` 2/2 as
  `libc.a`'s members, `check_install.py` 425 checks -; `make check-docs`
  clean - but run before the new files were added to the index, so it did
  not read `tests/mutos_cc/libc_recon/README.md`, and the owner's pre-commit
  hook found a reference there to a file that does not exist; corrected by
  the follow-up patch `decisions_02_check_docs`, after which `make
  check-docs` with every file added is clean -; `mutos_cc(1)` and
  `mutos_em(1)` without a warning from `groff -man
  -ww` and `mandoc -Tlint`. No tool changed, so `make check-realbin` was not
  run; the emulator was asked through `cccmp.py files` (CC-07, C0-09).

## Step F6: the last corrections (done 2026-12-13, verified 2026-12-13)

Decision 19 of 2026-12-13 (`docs/TOOLCHAIN_PLAN.md`, section 9.1): seven bugs
corrected in the corrected mode, each a rule of `docs/RULES.md` with its
triggers, and two kinds of names refused in both modes - a patch for each,
in the plan's order.

1. **AS-19** (`src/mutos_as/asrules/as_19.c`, hooked in `aslib.c`'s
   `as_exit()`, which every way out passes): an intermediate file that is
   still there at the end is closed and removed. Found on the way: the
   original leaves it not only after "cannot open output file" but also
   after the floating overflow that aborts an assembly (`onfpe()`; the
   tree's `tests/mutos_as/float_open/fltsig.s`) - the entry says so, the
   rule covers both. `check_corrected.py`: two triggers (the output in a
   directory that is not there; the standard input without `-o`) with the
   number of files left in the root's `tmp/` pinned - one in the original
   mode, none corrected -, every corrected trigger and every corrected
   assembly of the tree's 369 sources without one, and "cannot open" counted
   as an error message where an assembly must end with an error.
2. **C1-10** (`src/mutos_cc/c1rules/c1_10.c`, hooked in `c1lib.c`'s
   `c1_atof()`): from the second floating constant `atof()` cannot convert
   (L-07) on, `fpeintr()` answers as for the first - the message, the value
   1.0 -, where the original's `c1` is killed; its `.s` whole, exit status 1.
   The rule writes its entry at once (the original mode ends right after
   it), with `tail=1` from where the original's file ends. `check_corrected.py`
   has a new part for the corrections that change how a compilation ends:
   a command line of `mutos_cc` in the five ways, the exit status, the
   messages and the files left pinned; two triggers - two constants in the
   data (the original's `.s` empty), and one in each of two functions after
   512 bytes of code (the original's `.s` cut at 1,024) - and the corrected
   `.s` the same as the source's with `1.0` written for each constant.
3. **LD-10** (`src/mutos_ld/ldrules/ld_10.c`, hooked in `ld.c`'s
   `endload()`): pass 2 pads `-D`'s data until the data so far - `dorigin`
   less the data's origin (the text's size without `-i` and `-r`) - reaches
   the number, as pass 1 counted; the comparison unsigned. The hook gets the
   end of the pad from the rule, the original's end worked out the original's
   way in the original mode. The output's bytes change, which no rule of `ld`
   did before: the log entry says so (`bytes=1`), and `check_corrected.py`
   and `check_accounting.py` compare the bytes across the modes only where
   no rule says that. Triggers: `-D 40` before data with a symbol ("Multiply
   defined" in the original mode, linked with `-F`), `-D 4000` after the files
   (the original's output 10 bytes short of its header), `-D 40 -i` the same
   in both.
4. **LD-11** (`src/mutos_ld/ldrules/ld_11.c`, hooked in `ld.c`'s
   `readhdr()`): once an object's header is read, each part of a size other
   than 0 - text, data, their relocation (unless the header says there is
   none), symbols, at the places `load2()` reads them - is compared with the
   file's length in words; one that starts at or past the end is "Premature
   EOF", exit status 4, as a part cut short is. Not in `dseek()`, which the
   fix idea offered: `ld` itself finds the end of an archive and a file
   without a word by reading past the end there. Found on the way: an object
   cut inside the first word of a part is one of these (a last odd byte is no
   word), which the entry now says. Triggers: a header alone, an object
   without its symbols, an archive member of its header alone asked for by
   `-u` ("Undefined" in the original mode), and an object cut inside its
   symbols, "Premature EOF" in both.
5. **CC-01** (`src/mutos_cc/ccrules/cc_01.c`, hooked in `cc.c`'s `copy()`):
   a name that would not fit into what is left of `ts[]` or its block gets a
   new block before the copy, as large as the original's or as the name;
   the check after the copy stays. `cc`'s first rule: `ccrules/` with its
   mode, which `cc_mode_init()` finds before the original's `main()` reads
   the arguments - a source's name is copied while they are read, and a
   `-F` after it must count -, `check_rules.py` knows `cc` as a tool. Two
   triggers with stand-ins for the passes, which write the names `as` and
   `ld` get: `cccmp.py`'s `ts[] full at tsa + 1000` (the original's `ld`
   gets `!` for `b.o`) and `malloc() blocks, one overrun` (refused in the
   original mode, all 40 names right with `-F`).
6. **C0-09** (`src/mutos_cc/c0rules/c0_09.c`, hooked in `c00.c`'s
   `symbol()`, the loop that copies a line mark's file name): the name stops
   at `filename + 63`, where its 0 goes; the rest is read and dropped. The
   first rule of `c0`, with `c0rules/` (`c0rules.h`; the mode was there,
   `c0lib.c`'s `c0_mode`). Two triggers through `mutos_cc`: a valid source
   by a path of 77 characters ("Symbol table overflow" in the original
   mode, an object with `-F`) and a message after a path of 74 (the name
   with `z` from `symbuf`, cut to 63 characters with `-F`).
7. **C1-18** (`src/mutos_cc/c1rules/c1_18.c`, hooked in `c12.c`'s
   `unoptim()`, the `AMPER` case): `&` of op 89 - the indirection through an
   addition that `unoptim()` made before `hardlongs()` asked for its address
   - is that addition again, typed as the address. Found with the triggers:
   the original refuses not only `a[i] *= x` but also `lp[1] *= 3` and
   `sp->l *= 5` through a pointer that is no register variable (the emulated
   original the same, `cctrace.py`); the entry says so. Two programs in
   `check_corrected.py`'s values (external and static arrays; pointers, a
   member, an array of structures), C's value with `-F`. `x86sim.py` learnt
   the operands `_a+2(bx)` and `-4.+_a`, which these programs are the first
   to need.
8. **CC-07**, refused in both modes (`ccport/cc.c`'s `getsuf()`, the port's
   own check, no rule): a name that ends in `.c` or `.s` with more than 14
   characters after its last `/` - a source the original would not take for
   one - ends `mutos_cc` with exit status 2 ("a source's name of more than 14
   characters after its last '/' (MUTOS cuts it: CC-07) - ... refused").
   Other long names - objects, libraries, a program's name - pass as before;
   a long directory does not count. `cccmp.py cases` has four more refusals
   (171 the same, 6 refused, of 177 runs: `long name`, `many long names`
   and two sources of 16 and 17 characters), `ccfuzz.py` 1,000 with seed 1
   891 the same, 109 refused (the generator draws such names on purpose);
   every refusal a prefix of what the original wrote, as the comparison
   requires.
9. **AR-01**, refused in both modes (`ar.c`'s `longnames()`, before the
   command runs): a name of more than 14 characters after its last `/` -
   a file to put in, a member to look for, a position name - ends
   `mutos_ar` with exit status 125. `arcmp.py cases`: 348 runs, 342 the
   same, 6 refused (fewer runs than the 366 before: a case stops at its
   refusal) - four more refusals, `long names added twice`, `d a long
   name`, `ra with a long position name` and `names past 14 characters`,
   split from `names`, which with `everything` keeps to 14 characters now
   to test what it was for. `arfuzz.py` drew such names so often that they
   ended half its cases; it draws them seldom now: 300 with seed 1, 288 the
   same, 12 refused; damaged (`--mutate 0.12`), 289 the same, 10 refused, 1
   limits.

- **Verified** (2026-12-13), the nine patches `f6_01_as19` .. `f6_09_ar01`
  against `e88a41f`, each on a fresh clone with the ones before it: `make`
  without a warning, `make test` exit 0 and `make check-docs` clean after
  each; `check_corrected.py` at the end with 51 triggers of 28 corrections
  of `c1` (two of C1-18), 6 of `cc`, `c0` and `c1` (CC-01, C0-09, C1-10),
  20 of 5 of `ld` (seven of LD-10 and LD-11), 80 of 17 of `as` (two of
  AS-19), the tree's 369 assembler sources without an intermediate file
  left; `check_rules.py` 59 rules; `check_accounting.py` with the cases of
  LD-10 and LD-11; every changed page without a warning from `groff -man
  -ww` and `mandoc -Tlint`. Of `make check-realbin`, the parts of the
  tools changed, on the final tree: `check_corrected.py --realbin` (C1-18's
  programs linked and run under the emulator with and without `c2`; the
  emulated original `ld` and `as` on every trigger), `astables`, `ascmp.py
  goldens` and `cases` as pinned, `asfuzz.py`'s three runs; `ldtables`,
  `ldcmp.py goldens` and `cases`, `ldfuzz.py`'s four runs (in the corrected
  mode LD-10's bytes and LD-11's missing output now "corrected"),
  `check_rflag.py`; `c0tables`, `c0cmp.py goldens`, `c0fuzz.py`'s two runs;
  `cctrace.py goldens`, `cctables`, `cccmp.py cases`, `run`, `programs`,
  `goldens`, `ccfuzz.py`; `artables`, `arcmp.py cases`, `arfuzz.py`'s two
  runs; `c1tables`, `check_real.py goldens` and `coverage`, `c1trees.py`
  at depths 2 to 4, `c1fuzz.py` - the original mode as before, which the
  rest of `check-realbin` checks.

---

## Open items / suggested next steps

1. ~~Milestone 1's golden binaries (`myhello`/`idhello`) are missing from the tree~~ -
   **dropped 2026-12-13**: the owner will not supply them, and the item is closed.
   Since the port of `ld` (2026-10-22) the emulated original `ld` is its oracle -
   1,572 links of the compiled goldens and the fuzzing without a difference. Real-hardware
   evidence came on 2026-11-07 from another side: the MUTOS kernel, linked by
   `mutos_ld -i` (0411) from 61 objects and `arith.a`, has the MD5 sum of the kernel
   linked on the hardware ("The MUTOS kernel, built with the cross toolchain"). The kernel
   is the project owner's, not in the tree; that link and the emulated original are
   the evidence.
2. ~~If real V30-targeted MUTOS source ever surfaces~~ - **given up 2026-12-13**: as
   far as the owner knows there is none; his A7100 with the NEC V30 is presumably the
   first and only MUTOS 1700 system for it, and `-1` its first code generation, so the
   spellings `-1` writes are this project's own. What the item said: prioritize
   re-checking INSB/OUTSB,
   PUSHA/POPA, PUSH imm, ENTER/LEAVE/BOUND, the IMUL immediate forms, and the
   count≠1/CL shift/rotate form — currently the only unconfirmed-by-corpus opcodes in
   active use by this project's stated final-version goal. Test files and an
   independent-tooling cross-check for all twelve now exist in
   `tests/mutos_as/v30_speculative/` (see above) — this makes verification against a
   real sample, if one ever surfaces, a drop-in comparison rather than starting from
   nothing, but does **not** reduce the priority of finding that real sample. The
   `imul`-immediate marker-truncation question (the opcode-coverage table's
   footnote ²) is closed since 2026-11-14: a `*n` outside -128 to 127 is refused.
   What the V30 does with PUSH imm, the IMUL immediate forms and a shift by a
   constant other than 1 - each form `-1` writes - is confirmed on the hardware since
   2026-11-21 (step V4's kit); their spelling in a real MUTOS source is not - and
   cannot be, there being none.
3. ~~`esc`/`escb`, `ret`/`reti` with an immediate, the dedicated `int 3` encoding~~ -
   **closed 2026-10-25** by the measurement against the original (step 5): `ret N` and
   `int *3.` are done, `esc`/`escb` do not exist in the original. What differs
   from the original is listed under "Step 5 of the plan" and in "8086 opcodes still
   missing" above; whether any of it should be closed is the port decision -
   **closed 2026-12-02 by the port** ("Step AS").
4. ~~Finish Milestone 4~~ - **done 2026-10-24**: `mutos_c1`, `mutos_c0` and the
   driver `mutos_cc` are ports of the real `c1`, `c0` and `cc` (`docs/C1_PORT_PLAN.md`,
   `docs/C0_PORT_PLAN.md`, `docs/TOOLCHAIN_PLAN.md` step 3), every golden reproduced
   through the driver too. `mutos_c2` followed on 2026-10-25 (Milestone 5), then
   `mutos_as`'s differential fuzzer (Milestone 2, step 5), then `mutos_ar` and
   `mutos_ranlib` (Milestone 6, step 6), `mutos_make` (step 7) and `mutos_nm`, `mutos_size`,
   `mutos_strip`, `mutos_tsort`, `mutos_lorder` (step 8) and `mutos_ed`, `mutos_em` (step 9);
   what follows the owner ordered on 2026-11-08 (`docs/TOOLCHAIN_PLAN.md`, section 7):
   stages F and V - F0 to F5 (with AS and F4b) and V1 to V4 done, the corrected
   kernel booted on the A7100 on 2026-12-05; `make install` done the same day; see
   "Next up".
5. ~~`mutos_cpp`'s documented simplifications~~ - **closed 2026-10-22**: the port of
   `cpp` does what the original does in each (a formal inside a string of a macro body,
   a macro with parameters named without `(` - CPP-11 -, a macro call across lines -
   CPP-10), checked against the emulated original; the old list is in
   [`docs/history/status_m3_cpp.md`](docs/history/status_m3_cpp.md).
6. `mutos_as`'s `-L` deviation (see `CLAUDE.md` rule 3) - **explained 2026-10-25, as far
   as the evidence goes, by `-C`**. The 2026-09-28 experiment on the hardware had ruled
   the flag `-L` out (`as -L -o v30ide.oL v30ide.s` printed `Unknown option L ignored`
   and proceeded: the binary does not implement `-L`, whatever
   `docs/MUTOS1700_Assembler_as.pdf` sect. 3.1 documents), and left a question: none
   of `libc.a`'s 167 objects - compiled C such as `atof.o`/`ecvt.o` included - has an
   `L`-number label, while every kernel golden does (`malloc.o`: 14). The
   emulated original (step 5, `tests/realbin/ascmp.py options`) answers it: it has the
   option **`-C`**, which leaves out every defined, non-global symbol that starts with a
   capital `L`, and the original `cc` runs `as -gC` on every source. So an object made
   by `cc -c` has no `L` symbols and one made by `as` without `-C` has them - and the
   kernel goldens were made by the native kernel build's `cc -S` followed by a plain
   `as` (`kernel_opt/Makefile.mutos`), `libc.a` presumably by `cc -c`. That last step is
   a reading, not a record: nothing in the tree says how `libc.a` was built, but the
   two facts fit and nothing else is known to. `mutos_as` does the same since
   2026-10-25: `-C` leaves them out, without it it keeps them (every kernel golden),
   and `mutos_cc` passes `-gC` as the original does, so its objects have none.
   **Confirmed 2026-11-07** by the kernel build: compiled by `cc -c` (`as -gC`), the 61
   kernel objects are the goldens without their `L` symbols, and the kernel linked from
   them is the original build's byte for byte - so the original kernel build, too, ran
   `cc -c`, and the `L` symbols of the goldens come from assembling `kernel_opt/`'s `.s`
   with a plain `as`. What is not done: a whole `atof.o`/`ecvt.o` as a `libc_recon/` golden (the `L` labels
   were their last blocker, item 7) - it needs the disassembly turned into a source.
   **Done another way on 2026-12-13**: both are compiled C with known sources - `ecvt.o` is
   v7's `ecvt.c`, `atof.o` v7's `atof.c` with two lines written otherwise and two functions
   added - and `mutos_cc -O -c` makes each byte for byte (`tests/mutos_cc/libc_recon/`,
   checked by `check_driver.py` in `make test`; "The decisions of 2026-12-13").
7. **Floating constants: settled (2026-09-29), overflow included.** The real
   conversion is re-enacted (Milestone 2's "The real conversion, re-enacted",
   "Rounding pinned, zeros on both paths", "The real product, zeros at
   exponent 0" and "Range: `ldexp` wraps, an overflow aborts"): v7 `atof()` on
   the 56-bit double, nearest-even rounding everywhere, `libc.a`'s inexact
   product in the multiplication, zeros from what the accumulator `fac` held,
   and `libc.a`'s `ldexp`, which wraps the exponent byte of a result outside
   the range (`float_coverage/fltovf.o.golden`). A step of the arithmetic that
   overflows (5\*\*k for k >= 55, e.g. `.float 1.00000000000000000e-38`)
   makes the real assembler abort - `***ERROR*** floating point over/under
   flow- assembly aborted`, exit status 4, no object
   (`tests/mutos_as/float_open/fltsig.s`, kept there as the evidence) - and
   `mutos_as` refuses it too (`FLT_RANGE`; exit status 1, not 4 - since the port
   of 2026-12-02 it aborts as the original does, its message included: AS-03). Still
   unobserved, and refused (`FLT_UNKNOWN`): LOGHUGE after a dropped digit
   (the value is below the format's range anyway; the compiler never writes
   such a text). Not understood but pinned by real bytes: where the digit
   loop's `ff ff ff` for an all-zero text comes from. With `atof.o`'s and
   `ecvt.o`'s floating constants all reproduced (`floatdat.s`, `ecvt.o`'s
   `.03` included), only the `L` labels (open item 6; `-C`, which `mutos_as`
   has since 2026-10-25) kept them from being `libc_recon/` goldens - what was missing
   then is a source for each; since 2026-12-13 both objects are made from v7's C
   sources (item 6).
8. ~~`mutos_as` and numeric labels~~ (found 2026-11-09, step F3b): it accepted `1:` with
   references `1f`/`1b`, as its manual page says, but resolved a forward reference
   wrongly (`jns 1f` assembled to a jump onto itself) and wrote the label into the
   symbol table as `1:`. The original assembler rejects such a source ("syntax
   error") - **and so does the port, since 2026-12-02**. The manual pages of 2026-12-06
   have no numeric labels: `mutos_as(7)` describes the local labels the binary has,
   `n$:` and `n$`.
