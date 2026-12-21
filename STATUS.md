# MUTOS 1700 Cross-Compiler Toolchain — Status

The current state of every tool and how it is checked. Nothing here is to be
taken on trust: a claim holds because a check in the tree reproduces it - a
real-hardware golden compared byte for byte, the original binary run under the
emulator, or a run on the owner's A7100 whose log is in the tree. The details
of each tool are in its `README.md`, the rules of the corrected mode and of
`-1` in [`docs/RULES.md`](docs/RULES.md), the bugs of the originals in
[`docs/MUTOS_ORIGINAL_BUGS.md`](docs/MUTOS_ORIGINAL_BUGS.md), the decisions in
[`docs/TOOLCHAIN_PLAN.md`](docs/TOOLCHAIN_PLAN.md).

Last updated: 2026-12-21.

## At a glance

| Tool or part | State | Details |
|---|---|---|
| `mutos_ld` | a port of the original `ld`; `-r`/`-d` an extension; corrected mode: LD-06, LD-08 .. LD-11, LIBC-F | `src/mutos_ld/README.md` |
| `mutos_as` | a port of the original `as`; extensions `-1`, `-F`/`-H`; corrected mode: L-05, AS-03 .. AS-20 | `src/mutos_as/README.md` |
| `mutos_cpp` | a port of the original `cpp` | `src/mutos_cpp/README.md` |
| `mutos_cc`, `mutos_c0`, `mutos_c1`, `mutos_c2` | ports of the original `cc`, `c0`, `c1`, `c2`; corrected mode: CC-01, C0-09, C1-01 .. C1-24, and L-01, L-03, L-04, L-05, L-11 in `c1`; `-1`: V30-PUSH (`c2`), V30-SHIFT, V30-IMUL (`c1`) | `src/mutos_cc/README.md` |
| `mutos_ar`, `mutos_ranlib` | ports of the originals | their `README.md` |
| `mutos_make` | a port of the original `make` | `src/mutos_make/README.md` |
| `mutos_nm`, `mutos_size`, `mutos_strip`, `mutos_tsort`, `mutos_lorder` | ports of the originals (`lorder` the original shell script) | their `README.md` |
| `mutos_ed`, `mutos_em` | ports of the originals (`em`'s line mode; its screen mode refused) | their `README.md` |
| The corrected copy of `libc.a` and of the kernel's `arith.a` | L-01, L-03, L-04, L-05, L-08, L-10, L-11, L-12, L-14 corrected; interfaces kept | `src/libc_fixed/README.md` |
| The corrected mode | the default of `cc`, `as` and `ld`; `-H` or `MUTOS_MODE=original` gives the original's behaviour | `docs/RULES.md` |
| The MUTOS kernel | built with its unchanged makefile: in the original mode the original kernel byte for byte; with `-1` and in the corrected mode booted and working on the A7100 | "The MUTOS kernel" below |
| `make install`, the manual pages | thirteen commands, an installed MUTOS root, a page per command and four more | `tests/install/README.md`, `man/` |
| Next | nothing planned; the owner's to decide | `docs/TOOLCHAIN_PLAN.md`, section 9 |

## Build and checks

`make` builds every tool (each through its `src/mutos_<tool>/Makefile`), the
corrected copy of `libc.a` and `arith.a` (`src/libc_fixed/`) and the MUTOS root
`mutos_root/` (`scripts/mutos_root.sh`: `lib/crt0.o`, `lib/libc.a` at its
`__.SYMDEF` time, `lib/fixed/libc.a`, the passes and tools as symbolic links
into `src/`, `usr/include/` - the original headers -, `usr/lib/`, `tmp/`). Every
tool is compiled with `-DMUTOS_ROOT_DEFAULT='"<tree>/mutos_root"'`, the default
of `src/h/mutos_root.h`'s lookup, which `$MUTOS_ROOT` overrides. It builds
without a warning under `-std=c11 -Wall -Wextra -Wpedantic`. `make clean`
removes the build products and the root, never anything under `tests/` or
`mutos/`.

| Target | Needs | What it checks |
|---|---|---|
| `make test` | | Every golden: the assembler's (`tests/mutos_as/`, the floating constants with `check_floatdat.sh` and `fltmodel.py`, every compiler `.s` assembled), the preprocessor's, the compiler's at every stage (`tests/mutos_cc/run_goldens.sh`), the driver with the ported passes (`check_driver.py`: `cc -S`, `-P`, `-O -S`, `-o`, `-O -o`, `cc -O -c` making `libc.a`'s `atof.o` and `ecvt.o`); the root and its lookup (`check_root.py`); `libc.a` rebuilt by `mutos_ar` and `mutos_ranlib` (`check_libc.py`); the corpus's makefiles through `mutos_make` (`check_corpus.py`, `check_pid.py`); the binary utilities (`check_tools.py`); the kernel's makefile with `mutos_ed` and `mutos_em` (`check_editors.py`); the corrected copy (`check_copy.py`, `fltmodel.py check --copy`); the rules (`check_rules.py`, `tests/rules/`); `make install` (`check_install.py`). |
| `make check-realbin` | Python `unicorn` and `capstone` | Every port against its original under the emulator (`tests/realbin/`) - on every golden, hand-written cases and differential fuzzing -, the original `cc` with its original passes against the goldens, the triggers of the rules linked and run, `v30kit.py --check`, `v30time.py --check` and the checks of `make check-runtime`. About 60 to 90 minutes on two cores. |
| `make check-runtime` | `unicorn` | The runtime of `libc.a`, of the corrected copy and of both `arith.a` (`tests/libc_runtime/`). |
| `make check-libcatof` | `unicorn` | The floating conversion and `c1`'s constant texts against `libc.a`'s own `atof`/`ecvt` (`tests/mutos_as/float_coverage/libcatof.py`). |
| `make fuzz` | | Random programs through the compiler, executed by `x86sim.py` against C's semantics (`tests/mutos_cc/fuzz/`). |
| `make check-docs` | | The Markdown files: links, anchors, file names, restated facts, date stamps (`scripts/check_docs.py`; also in CI and, after `make install-hooks`, before every commit) and the rules against `docs/RULES.md` (`scripts/check_rules.py`). |
| `make install`, `make uninstall` | | `scripts/install.sh` (`tests/install/README.md`). |

## The tools

### `mutos_ld`

The port of the original `ld` (0411, text 12,480 bytes), running on an image
of its data segment: `-l` under the MUTOS root, the six bytes `eb fe` after the
text, the byte-shifted relocation words, the original's bugs (LD-01 ..).
Checked against the emulated original on every compiled golden with a matrix of
options (1,572 links), on hand-written cases and by differential fuzzing, in
both modes. Its `-i` output has real-hardware evidence in the MUTOS kernel,
which it links byte for byte as the hardware did. The goldens `myhello` and
`idhello` the earliest `mutos_ld` was checked against are missing and will not
come. `-r`/`-d`, which the original refuses, are checked by
`tests/mutos_ld/check_rflag.py`: programs linked through a relocatable object
run as the same programs linked at once.

### `mutos_as`

The port of the original `as` (0411, text 26,944 bytes), which has no v7
counterpart. 75 of the 76 golden objects come out as the original's, the 76th
(`mch_insw_outsw`) with `-1`; every compiler `.s` of `tests/mutos_cc/`
assembles but the real compiler's own invalid `p19_open3`, which is refused as
the original refuses it. Against the emulated original (`ascmp.py`,
`asfuzz.py`): every case the original finishes the port finishes the same, the
others are refused. The floating constants follow the real conversion
(`tests/mutos_as/float_coverage/README.md`). `-1` takes the 80186/V30
instructions, which no original has (`tests/mutos_as/v30_speculative/`:
cross-checked against NASM and objdump only).

### `mutos_cpp`

The port of the original `cpp` (`cpp.c 1.6 12/12/86`, 0411, text 14,080
bytes, the only original with a symbol table), on an image of its data segment:
the `# N "file"` lines without `-P`, `/usr/include` under the MUTOS root, the
original's bugs (CPP-01 ..). Checked against the five kernel `.i` goldens of
`tests/mutos_cpp/` (with their header tree, `sys/h/` file for file) and against
the emulated original on every `.i` golden's source and by differential
fuzzing.

### `mutos_cc`, `mutos_c0`, `mutos_c1`, `mutos_c2`

Ports of the original driver and passes. `mutos_c0` and `mutos_c1` reproduce
every golden of `tests/mutos_cc/` at every stage (`.i`, `.1`, `.2`, `.s`): the
62-file construct corpus (62/62), the nine kernel driver sources of
`11_kernel/` (9/9) and the 61 floating-point probes of `fltprobe/` - ten of
them with the real `c1`'s own messages and exit status
(`tests/mutos_cc/c1_errors.txt`), and `p19_open3` up to the real compiler's own
invalid output (`tests/mutos_cc/invalid_goldens.txt`). `mutos_c2` gives
`tests/mutos_as/kernel_opt/`'s optimized kernel sources from `11_kernel`'s
goldens byte for byte. Each is checked against its emulated original on every
golden and by differential fuzzing (`c0cmp.py`/`c0fuzz.py`, `c1trees.py` at
four depths/`c1fuzz.py`, `c2cmp.py`/`c2fuzz.py`, `cccmp.py`/`ccfuzz.py` with the
passes traced). The driver passes `-F`, `-H` and `-1` on (`src/mutos_cc/README.md`).
`fuzz_c.py` checks the compiled programs against C's semantics: the original's
miscompilations are bugs of the list, which the corrected mode corrects as far
as `docs/RULES.md` says.

### `mutos_ar`, `mutos_ranlib`, `mutos_make`, `mutos_nm`, `mutos_size`, `mutos_strip`, `mutos_tsort`, `mutos_lorder`, `mutos_ed`, `mutos_em`

Ports of the originals (`lorder` is the original shell script, run by the
host's `sh` with `$MUTOS_ROOT/bin/nm`); `bin/` of the MUTOS root has each. Each
is checked against its emulated original by a comparator and a fuzzer
(`tests/realbin/`), and without an emulator: `libc.a` rebuilt from its 167
objects is the real archive byte for byte but for `__.SYMDEF`'s time, group and
mode (`tests/mutos_ar/check_libc.py`); the thirteen `Makefile.mutos` of the
construct corpus run through `mutos_make` and the ported tools give every golden
(`tests/mutos_make/check_corpus.py`); the sizes and symbol tables against an
independent reading of the headers (`tests/mutos_binutils/check_tools.py`); the
kernel's makefile with `mutos_ed` and `mutos_em` (`tests/mutos_ed/check_editors.py`).
`ed` is v7's `ed.c` with two MUTOS changes, which the project's own `cc -O -s`
compiles to the original binary byte for byte; `make`'s 49 of 50 functions are
v7's, found the same way.

## The corrected mode and `-1`

The bugs of the originals are corrected in the corrected mode, the default of
`cc`, `as` and `ld`; `-H` or `MUTOS_MODE=original` gives what the originals do,
and every check against a golden or an original runs in that mode. Every change
is a rule of its own, in a file of its own with one hook in the ported code,
listed in `docs/RULES.md` with its triggers; `check_accounting.py` requires that
every byte that differs between the modes belongs to an applied rule,
`check_corrected.py` that each correction gives C's result. The runtime bugs of
`libc.a` are corrected in a copy of the library (`lib/fixed/libc.a`), which the
corrected mode links; the original archive stays as it is.

Which bugs the corrected mode corrects is the owner's choice
(`docs/TOOLCHAIN_PLAN.md`, decisions 13, 14 and 19): exactly those
`docs/RULES.md` lists - every bug of `c1`, the runtime bugs of `libc.a` that
compute wrongly (in the copy), and some of `c0`, `cc`, `as` and `ld`. `cpp`,
`c2`, `ar`, `ranlib`, `make`, `nm`, `size`, `strip`, `tsort`, `lorder`, `ed` and
`em` behave as the originals in both modes, but that names of more than 14
characters are refused by `cc` (a source's, CC-07) and `ar` (AR-01) in both
modes. The overview of `docs/MUTOS_ORIGINAL_BUGS.md` gives each bug's state.

`-1` makes `c1` and `c2` write 80186/V30 instructions by a closed list of three
rules (V30-PUSH, V30-SHIFT, V30-IMUL) and `as` take them; with `-1` every program
computes what it computes without (`check_v30.py`). Every form the rules write
ran on the owner's NEC V30 with every value and every defined flag as predicted
(`tests/rules/README.md`); what `-1` gains is measured there too.

## The MUTOS kernel

The owner's kernel tree is not in the repository; its makefile is
(`tests/mutos_ed/kernel/conf.Makefile`).

- **The original kernel** (`docs/KERNEL_BUILD.md`): the 7100 configuration,
  built on Linux with the kernel's unchanged makefile through `mutos_make` in the
  original mode - all 61 objects are the real-hardware goldens of
  `tests/mutos_as/kernel_opt/`, and the kernel has the MD5 sum of the kernel the
  original build made on the hardware.
- **With `-1`, for the NEC V30** (`docs/KERNEL_BUILD_V30.md`): 1,310 80186/V30
  instructions, each a form that ran on the V30; booted and working on the
  A7100.
- **In the corrected mode** (`docs/KERNEL_BUILD_CORRECTED.md`): every difference
  from the original build accounted for by the rule log (`scripts/kcmp.py -t
  -l`); booted and working on the A7100, also with `-1`.

Not checked: the other configurations (7150, 1834, other drivers and options),
whose objects have no goldens.

## Evidence from the hardware

| Log | What ran on the owner's A7100 (NEC V30, 15 MHz) |
|---|---|
| `tests/libc_runtime/hwlog_2026-11-14.txt` | the corrected copy of `libc.a`: a trigger per correction compiled by the hardware's `cc`, linked by its `ld` with the original archive and with the copy - every status and each of the 27 files as predicted (`tests/libc_runtime/README.md`) |
| `tests/rules/hwlog_2026-11-21.txt` | the kit of every form `-1` writes and a program per rule: every value as predicted; the timing programs |
| `tests/rules/hwlog_v4b_2026-11-21.txt` | each form timed alone (`docs/CPU_REFERENCE.md`) |
| `tests/rules/hwlog_2026-11-28.txt` | the kernel built with `-1`: its build checks and boot; the kit again under it |
| `tests/rules/hwlog_2026-12-05.txt` | the kernel built in the corrected mode: build, boot, checks |

## Open questions

- **How `libc.a` was built.** That its objects come from `cc -c` (which runs
  `as -gC` and so leaves out the `L` symbols) is a reading, not a record:
  nothing in the tree says how `libc.a` was made, but every fact known fits it.
- **Floating constants, two corners** (`src/mutos_as/fltconst.h`): where the
  `ff ff ff` comes from that the real digit loop leaves in `fac` for an all-zero
  text (`libc.a`'s runtime leaves -2\*\*56) - pinned by real bytes, not
  understood; and LOGHUGE after a dropped digit, never observed and refused
  (`FLT_UNKNOWN`; the value is below the format's range, the compiler never
  writes such a text).
- **Untried on the hardware**: the 80186 instructions `-1` takes but `c1` and
  `c2` do not write (`pusha`/`popa`, `insb`/`outsb`, `enter`/`leave`, `bound`,
  the rotates), the kernel's IFSS interface and floppy drive under the `-1`
  kernel.
