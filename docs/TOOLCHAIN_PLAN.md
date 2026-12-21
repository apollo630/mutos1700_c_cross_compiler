# The toolchain's decisions

The decisions that shape the cross toolchain, taken with the project owner,
and the reasons for them; the numbers of the decisions and sections are
referred to from the code. `STATUS.md` has the state of each tool, the
tools' `README.md` files what each does, `docs/RULES.md` the rules of the
corrected mode and of `-1`.

## 1. The tools

| Tool | What it is | Checked against |
|---|---|---|
| `mutos_cpp` | port of the original `cpp` | the five kernel `.i` goldens; the emulated original: every `.i` golden's source with and without `-P`, differential fuzzing |
| `mutos_c0` | port of the original `c0` | every golden; the emulated original: every golden, differential fuzzing |
| `mutos_c1` | port of the original `c1` | every golden; the emulated original at four depths, differential fuzzing |
| `mutos_c2` | port of the original `c2` | `tests/mutos_as/kernel_opt/`'s nine real-hardware sources, also through `mutos_cc -O -S`; the emulated original: every `.s` golden three ways (`c2 in out`, `c2 - in out`, `c2 <in >out`), hand-written cases, differential fuzzing |
| `mutos_as` | port of the original `as`; `-1` (the 80186/V30 instructions), `-F`, `-H` and the rules of the corrected mode its extensions | 76 `.o` goldens, the floating conversion against `libc.a`'s own `atof`; the emulated original: every golden and compiler `.s`, hand-written cases, differential fuzzing (`tests/realbin/ascmp.py`, `asfuzz.py`) |
| `mutos_ld` | port of the original `ld`, `-r`/`-d` an extension | the emulated original: every compiled golden linked with a matrix of options, hand-written cases, differential fuzzing; the extension by running programs linked through `-r`; its `-i` output against the MUTOS kernel linked on the hardware (the same bytes) |
| `mutos_cc` | port of the original `cc` | the emulated original, its passes traced: a matrix of command lines, the corpus with the original passes run in both, the ported chain against the original chain and the goldens, differential fuzzing |
| `mutos_ar` | port of the original `ar` | the emulated original: hand-written command sequences, differential fuzzing (files and archives changed between the commands, damaged archives); `libc.a` rebuilt from its 167 objects |
| `mutos_ranlib` | port of the original `ranlib`; runs `mutos_ar` through the root's `bin/ar` as the original runs `ar` through the shell | the emulated original `ranlib` and `ar`: hand-written cases, differential fuzzing; `libc.a` rebuilt from its 167 objects, `__.SYMDEF` included |
| `mutos_make` | port of the original `make`; its commands run by the host's `/bin/sh` and the `PATH` with the root's `bin/` first | the emulated original (its `fork`/`exece`/`wait` faked, the commands the host's, fake tools in the root): hand-written cases, the corpus's `Makefile.mutos` files, differential fuzzing; the corpus's makefiles through `mutos_make` and the ported tools against the goldens |
| `mutos_nm`, `mutos_size`, `mutos_strip`, `mutos_tsort` | ports of the original `nm`, `size`, `strip` and `tsort`; the stdio they share is `src/h/mutos_stdio.h` | the emulated originals: every object and archive of the tree with every option, hand-written cases, differential fuzzing; `tests/mutos_binutils/check_tools.py` without an emulator |
| `mutos_lorder` | the original shell script, run by the host's `sh` with `$MUTOS_ROOT/bin/nm` and the host's `sed`, `sort` and `join` | the original script with the emulated `nm`: `libc.a`'s objects, hand-written cases, differential fuzzing; `lorder libc.a \| tsort` without an emulator |
| `mutos_ed` | port of the original `ed`: v7's `ed.c` with two MUTOS changes, rebuilt byte for byte by the project's own `cc -O -s` | the emulated original: hand-written scripts from a file and through a pipe, differential fuzzing; the kernel's makefile through `mutos_make` without an emulator |
| `mutos_em` | port of the original `em`'s line mode: the original `ed` with em's `main()`, `commands()`, input reader, session log and commands; the screen mode (`o`) refused | the emulated original: ed's scripts and em's own, differential fuzzing; the kernel's `mch.i` with `fakeawk` gives the real `mch.s` |

The originals run under `tests/realbin/mutosemu.py`, `cc` and `make` with
`fork`/`exece`/`wait` faked by the emulator and traced
(`tests/realbin/cctrace.py`). What they showed that shapes the decisions is
in section 5.

## 2. Decisions

1. **Ports as `c0` and `c1` were ported**: from the binary, with the v7
   source as the scaffold where there is one, checked against the emulated
   original on every golden and on random input (`docs/C0_PORT_PLAN.md`,
   `docs/C1_PORT_PLAN.md`).
2. **A MUTOS root.** One directory mirrors the MUTOS file system; every
   absolute path an original tool has compiled in is looked up under it
   (`/lib/crt0.o` → `$MUTOS_ROOT/lib/crt0.o`). Its location: the
   environment variable `MUTOS_ROOT`, otherwise a default compiled in at
   build time - the absolute path of the build tree's `mutos_root/`
   (rebuild, or set `MUTOS_ROOT`, after moving the tree); an installed
   toolchain has its installed root compiled in (decision 17). No new
   command-line option, so the command lines stay those of the originals.
   The host's own `/lib` and `/usr/lib` are never used (on some
   distributions `/usr/lib/libc.a` is glibc's). Paths of the MUTOS file
   system - absolute paths an original tool has compiled in, an absolute
   `#include` name, a file found through the default directory - are
   looked up under the root; names from the command line are host paths.
3. **`mutos_root/`** sits at the top of the repository, is ignored by git
   and removed by `make clean`; the build fills it:

   | Path | What |
   |---|---|
   | `lib/crt0.o` | decoded from `tests/mutos1700_crt0/crt0.o.base64.txt` |
   | `lib/libc.a` | decoded from `tests/mutos1700_libc/libc.a.base64.txt` as it is (not re-archived from the 167 objects), its modification time set to its `__.SYMDEF` time, 1989-01-31 20:41:17 UTC, so that `ld` uses the table without "out of date" |
   | `lib/fixed/libc.a` | the corrected copy the corrected mode links (decision 14) |
   | `lib/cpp`, `lib/c0`, `lib/c1`, `lib/c2`, `bin/as`, `bin/ld`, `bin/cc`, and `bin/` of the other tools | symbolic links to `mutos_cpp`, `mutos_c0`, ... - the passes are found through the root, so the driver maps each of the original's paths one to one, and `-B`/`-t` keep their meaning |
   | `usr/lib/` | empty: for the user's own libraries |
   | `usr/include/` | the original headers: `mutos/mutos_include/usr/include/` copied as it is, `sys/` and `local/` included |
   | `tmp/` | the temporary files the originals name under `/tmp` (`ld`'s `/tmp/ldaXXXXXX`, `cc`'s `/tmp/ctm...`, `as`'s intermediate file) |

4. **`mutos_cpp` is a port** of the original `cpp` (Reiser's, SCCS `cpp.c
   1.6 12/12/86`; the binary has its symbol table): the `# N "file"` lines
   a compile without `-P` writes - the real `c0` takes its messages' file
   names and line numbers from them -, the default include directory
   (`/usr/include` → `$MUTOS_ROOT/usr/include`). An absolute `#include`
   name in a source, and every file found through the default directory or
   such a name, is a MUTOS path (under the root); names from the command
   line - the input, the output, `-I` - are the host's.
5. **`mutos_ld` is a port** of the original `ld`. `-lX` is
   `$MUTOS_ROOT/lib/libX.a`, then `$MUTOS_ROOT/usr/lib/libX.a`, never the
   current directory (the original's order). Its temporary file
   `/tmp/ldaXXXXXX` is under the root; the output's own temporary name
   `..ldtmpXXXXXX`, `a.out` and the command line's names are relative to
   the current directory or the host's; on a host file system without hard
   links the output is renamed instead of linked. `-r` and `-d`, which the
   original refuses, stay as a documented extension, with v7's meaning and
   MUTOS's object convention (data and BSS values offsets in their own
   segment, the byte-shifted relocation words kept).
6. **`mutos_cc` is a port of the original `cc`** (0407, text 8,026 bytes),
   not of `v7/cc/cc.c`, which it differs from (section 5). It passes
   `$MUTOS_ROOT/lib/crt0.o` and `-lc` to `ld`, as the original passes
   `/lib/crt0.o` and `-lc`. Files the root does not have (`mcrt0.o` for
   `-p`, `crt2.o`/`crt20.o`/`lib2.a` for `-2`/`-20`, the `-f` passes and
   `libf.a`) fail as on a MUTOS system without them. The passes get host
   paths - `cc` passes its MUTOS paths on (`/tmp/ctm4...`, `/lib/crt0.o`)
   as the paths under the root, its command line's names as they are - and
   run with `MUTOS_ROOT` set to `cc`'s root; a name `cc` builds from both
   (`-B`'s prefix and `c0`) is a MUTOS path only if its leading `/` is not
   the command line's.
7. **`mutos_c2` is a port** of the original `c2`, for the 8086 (the original
   has no 80186/V30 transformation); its rule V30-PUSH under `-1` is an
   extension (decision 15).
8. **`mutos_c1` and `mutos_c2` get 80186/V30 code generation only once the
   8086 toolchain works completely** - replaced by decision 15: it comes,
   behind `-1`, as a closed list of three rules.
9. **`mutos_as` is a port** of the original `as`, as every other tool, with
   these extensions beyond the original: `-1` with the 80186/V30 words and forms, its error for a byte
   constant `*n` of `push`/`imul` outside -128 to 127 and for a level of
   `enter` outside 0 to 255, the report of `-1`
   (decision 16), `-F`/`-H` and the rule L-05. `-1` keeps the 80186/V30
   words and forms and nothing else - the original has every other
   instruction under its own name -; a shift count of `-1` must be 0 to 31
   and known in pass 1, as the original wants the count it takes (1) known
   then. `-g` and `-C`, which the original `cc` always passes, are the
   original's: `-g` has no effect, `-C` leaves the defined, non-global
   symbols starting with `L` out of the symbol table. No 8087 support. In
   the corrected mode the bugs of `as` are corrected but AS-01 and AS-02
   (section 7.3).
10. **`make` and the other tools are ported**: `mutos_make` is a port of the
    original `make`, from its binary with `v7/make/` as the scaffold, as
    every other tool (decision 1) - not a wrapper around the host's `make`,
    whose rules differ. So are all the other binaries brought from the
    hardware (decision 11): `ar`, `ranlib` - a makefile that builds a library
    needs them, and the host's `ar` writes a format `mutos_ld` cannot read -,
    `nm`, `size`, `strip`, `tsort`, the editors `ed` and `em` (`em` has no v7
    source: the binary alone), and `lorder`, which is a shell script, not a
    binary. The executables: `mutos_make`, `mutos_ar`, `mutos_ranlib`,
    `mutos_nm`, `mutos_size`, `mutos_strip`, `mutos_tsort`, `mutos_lorder`,
    `mutos_ed`, `mutos_em`. A recipe with an absolute path (`/lib/c0`) is
    run by the host's shell and cannot be redirected by any `make`; such
    makefiles need the path as a macro (`make CC=$MUTOS_ROOT/bin/cc
    CPP=$MUTOS_ROOT/lib/cpp C0=$MUTOS_ROOT/lib/c0`) - so all thirteen
    `tests/mutos_cc/*/Makefile.mutos` give every `.s`, `.i`, `.1` and `.2`
    golden but `fltprobe/p19_open3.s`, which `mutos_c1` refuses as
    `invalid_goldens.txt` says; `fltprobe`'s needs `-i`, because its ten
    probes in `c1_errors.txt` end with `c1`'s messages and exit status 1, as
    on the hardware.
11. **Binaries and manual pages from the hardware**: the originals are
    under `mutos/` (`mutos/README.md`) - the binaries in `mutos/mutos_bin/`,
    the manual pages (German) in `mutos/mutos_man/`, the original headers in
    `mutos/mutos_include/` -, v7's sources of `make`, `ar`, `ranlib`, `nm`,
    `size`, `strip`, `tsort` and `ed` in `v7/`.
12. **Manual pages** (`man/`): English, no development details, references
    to the other tools, consistent wording and structure throughout; the
    owner's further choices are decision 18.

## 3. How a port is checked

Every port has the same four kinds of check, in `tests/realbin/` unless said
otherwise (its `README.md`):

- **The goldens**: the real-hardware outputs of the tree, byte for byte, in
  `make test` where the port is in the chain that makes them.
- **A comparator** (`<tool>cmp.py`): the port and the emulated original on
  the same command line, in copies of one directory, each with a MUTOS root
  of its own; the outputs, the messages, the exit status and the files left
  compared - on every golden and on hand-written cases at the original's
  limits; the cases that are not `same` pinned.
- **A differential fuzzer** (`<tool>fuzz.py`): random and damaged input of
  every kind the tool reads, every difference reduced and classified.
- **The tables** (`<tool>tables.py --check-c`): the original's initialized
  data, generated from the binary into the port's source, checked to be
  current.

A refusal of the port - where the original's output depends on state the
port does not model - is a class of its own, never a silent difference.

## 4. The switch `-1`

`mutos_as -1` accepts the 80186 instructions (`pusha`, `popa`, `push` with
an immediate, `insb`/`insw`/`outsb`/`outsw`, `enter`, `leave`, `bound`,
`imul` with an immediate, shifts and rotates by an immediate count) - the
set the 80186, 80188, NEC V20 and V30 share; no NEC-only instruction. The
name: the original reads its options letter by letter (`-mv30` would be
four unknown options to it), `-1` is free in `as`, `cc` and `ld`, `cc`
already has digit options (`-2`, `-20`), and the 1 stands for the 80186.

Without `-1`, `mutos_as` does what the original does with such a line: an
identifier it does not know as an instruction starts an expression, which
assembles to a word referring to an undefined external of that name (AS-02
in `docs/MUTOS_ORIGINAL_BUGS.md`); the link then fails with `Undefined:
pusha` - a C program cannot define a name without the leading `_`. The forms
of `push` and `imul` with an immediate and of the shifts by a count are
refused without `-1`, as the original refuses them.
`tests/mutos_as/run_goldens.sh` passes `-1` for `mch_insw_outsw.s` (76/76
byte for byte; without `-1` 75/76, like the original), and
`tests/mutos_as/check_switches.sh` pins that the seven `v30_speculative`
sources give their recorded objects (`v30_with_1.md5`) with `-1` and not
without it.

The compiler's switch is `-1` too: `cc -1` passes it to `c1`, `c2` and
`as`, and every assembly with `-1` reports the 80186/V30 instructions it
produced (decision 16, section 7). Only the comment of
`tests/mutos_cc/01_expr/04_shift.c` keeps the old working name `-mv30`,
since that file is the source of real-hardware goldens.

## 5. What the originals showed

- **`cc`**: link step `/bin/ld -X /lib/crt0.o [-o out] <files> -lc`; `-p`,
  `-2`, `-20` and `-f` change the startup file and libraries as listed in
  decision 6; `-f` runs `c0f`, `c1f`, `asf`; `as` is called with `-gC`; a
  compile runs `cpp` without `-P`; `-P` stops after `cpp`, with or without
  `-S`; unknown options go to `ld`; `-o name.c` or `-o name.o` compiles or
  uses that file and writes `name` (no "Would overwrite"); `Can't find
  <path>` on stdout and exit status 1 for a pass that is not there (`-f`'s
  `/lib/c0f`); `x.c:` before each source's passes when there are several;
  the `.o` of a single source removed after the link. v7's `cc` with local
  MUTOS deltas (`tests/realbin/ccmap.txt`): `-a` switches on the "Executing
  ..." messages, `-K<n>` gives `c1` its option `s<n>`, `-f` swaps the paths
  of `c0`, `c1`, `as` and adds `-lf`, `-o`'s `.c`/`.o` name read again as an
  input, one `mktemp()` for the temporary files; its bugs CC-01 ..
- **`ld`**: `-l` searches `/lib`, then `/usr/lib`, never `./`; `-r` and `-d`
  refused. It appends **6 bytes** of `eb fe` (three `jmp $`) to the text,
  whatever its length. An archive newer than its `__.SYMDEF` time draws `out
  of date (warning)`. v7's `ld` with local MUTOS deltas
  (`tests/realbin/ldmap.txt`): a new `bytrel()` for the byte-shifted
  relocation words, symbol types compared as words, `-n` the same as `-i`,
  the output written under a temporary name in the current directory and
  linked to `a.out`; its bugs LD-01 ..
- **`as`**: options `-o`, `-e`, `-g`, `-C`, `-l`; the manual's `-L`, `-W`,
  `-D`, `-T` (`docs/MUTOS1700_Assembler_as.pdf`; the manual page
  `mutos/mutos_man/as.1.d` names `-L` and `-W`) unknown to the binary; the
  8087 set in its table, no 80186 mnemonic; an unknown mnemonic assembles
  silently as a word with an undefined external.
- **`c2`**: gives `kernel_opt/`'s nine kernel sources from the `11_kernel`
  `.s` goldens byte for byte. v7's `c2` (`tests/realbin/c2map.txt`) with
  `c21.c`'s machine-dependent half rewritten for the 8086 and the MUTOS
  operand order `op dst,src`, `setcc()` and `reducelit()` gone, and new
  passes - register renaming, `mov`/`push` and `push`/`pop` pairs, index
  modes, `mov r,*0.` and `cmp r,*0.` simplified, long branches made short;
  its bugs C2-01 ..
- **`cpp`**: writes `# N "file"` lines without `-P`; the real `c0`'s messages
  depend on them (`e.c:3: y undefined; func. main`). v7's `cpp` with local
  MUTOS deltas (`tests/realbin/cppmap.txt`); its bugs CPP-01 ..

## 6. Details settled

- **`as`'s options**: `-g` has no effect (it is on from the start; `-ng`
  turns it off - AS-01); `-C` leaves the defined, non-global symbols
  starting with `L` out of the symbol table; `-l` writes a listing `x.L`
  beside the object; `-e` keeps only the external symbols.
- **`cc -o` with a `.c` or `.o` name** writing `name`: meant - Robotron's own
  code in place of v7's refusal; documented in `mutos_cc(1)` with the case
  that surprises, `cc -c -o obj/x.o x.c` (section 9).
- **`as`'s `bc` and `bnc`**, which reach their label when the carry is clear
  and set, the other way round from their names: AS-20, an error in the
  corrected mode; the original mode keeps the original's bytes
  (`docs/RULES.md`).
- **`c0f`, `c1f`, `asf` and `libf.a`**: the compiler passes, the assembler and
  the library for 8087 (K 1810 WM 87) code, as `cc.1.d` and `as.1.d` in
  `mutos/mutos_man/` say. Not on hand, and not needed: the owner's A7100 has
  no arithmetic processor; `-f` fails ("Can't find /lib/c0f"), and the cross
  toolchain makes no 8087 code.
- **How `mutos_make` runs its recipes**: the original hands each line to
  `/bin/sh -c`; on the host that is the host's shell, with `$MUTOS_ROOT/bin`
  first in `PATH` (`mk_setpath()`) so that `cc`, `as`, `ld`, `ar` in a recipe
  are the MUTOS tools. An absolute path in a recipe (`/lib/c0`) is the
  host's (decision 10).
- **Where the tools sit in the MUTOS file system**, and so in the root:
  `bin/`, next to `as`, `ld` and `cc`. `ranlib` names only "ar" (`ar rlb %s
  %s %s`, `ar rl %s %s`, through `/bin/sh -c`, so the shell's search path
  finds it); `nm`, `size`, `strip` and `tsort` name no other tool; `lorder`
  calls `nm`, `sed`, `sort` and `join` through the `PATH`; the kernel's
  makefile calls `ed` and `em` through the `PATH`, and they name only
  `/bin/sh`, `/tmp/eXXXXX`, `/usr/lib/makekey`, `/lib/makekey` and em's
  `/usr/lib/emhelp/`. `make` names `/bin/sh`, and libc's `execvp` in it the
  search path `:/bin:/usr/bin` for a `PATH` not set.
- **`lorder`**: its port is the script, run by the host's shell with the
  MUTOS `nm`: `src/mutos_lorder/mutos_lorder.in` is the original's text with
  `nm` named as `$MUTOS_ROOT/bin/nm`, and `sed`, `sort` and `join` the
  host's, in the C locale.
- **What `ed` and `em` need of the terminal** (`sgtty`, `ioctl`): `ed` only
  for `-x`/`x` (`gtty()`, "?Input not tty" under the emulator); `em` asks
  `ioctl()` before every read of the input (128 bytes from a terminal, else
  one), for its log (only with a terminal), for the lines and columns of
  `"`, `&`, `%` (bytes 10 and 11 of MUTOS's `sgttyb`; 20 and 80 without a
  terminal) and for the screen mode, which the port refuses. The emulator's
  `ioctl()` is always "not a tty": the terminal's paths are checked by
  reading.
- **The mode's switch and environment variable** (decision 13): `-F` the
  corrected mode ("fixed"), `-H` the original's behaviour ("historic"), in
  `cc`, `as` and `ld`, the last one counting; the environment variable
  `MUTOS_MODE`, `corrected` or `original`. The letters are free in all three
  (`cc`'s options were S o O p a f E P c K 2 D I U C t B, `ld`'s o u e v D l
  x X S r d s n i O t, `as`'s o g C v W 1); `c0` and `c1` take the mode from
  the environment, where `cc` puts it.
- **The kernel's `conf/arith.a`** (the owner's, `tests/mutos1700_arith/`):
  its six long helpers are `libc.a`'s byte for byte (and
  `tests/libc_runtime/rtcheck.py --archive arith.a long` gives `libc.a`'s
  report); a corrected `arith.a` is made from the copy's sources
  (`src/libc_fixed/arith.a`, for the kernel in the corrected mode), the
  original stays for the original mode.

## 7. Corrections and 80186/V30 code

Two directions were weighed: correcting the known bugs of the originals
(`docs/MUTOS_ORIGINAL_BUGS.md`), and 80186/V30 code generation in `c1`/`c2`.
The owner's first concern is code that is wrong, or existing code broken
little by little by special cases; the code base is to stay clean and
testable.

### 7.1 Decisions

13. **The bugs of the originals are corrected, in a corrected mode that is
    the default**; the original's behaviour stays selectable. Besides the
    switch, an environment variable chooses the mode, either way - for
    makefiles whose command lines cannot carry a switch: the corpus's
    `Makefile.mutos` files, and the kernel's makefile, whose `c.c`,
    `symtab.c` and `mch` rules do not use `$(CFLAGS)` and whose link runs
    `ld` itself. The checks against the goldens and the emulated originals
    run in the original mode. The mode reaches `c0`, `c1`, `as` (its floating
    constants, decision 14) and `ld` (its own corrections, and which
    `libc.a` `-lc` means); `c2` has no correction and gets `-1` only.
14. **The original `libc.a` stays; the corrected mode links a corrected
    copy.** The original archive stays untouched where it is
    (`tests/mutos1700_libc/`) and is the library of the original mode. The
    copy differs only in members whose routines are measured to compute
    wrongly: the runtime that compiled code calls without the programmer
    naming it (the fourteen members `tests/libc_runtime/` measures). No
    general revision of the library: its other members are not examined.
    Each corrected member keeps its interface exactly - its symbols, the
    private calling convention of `docs/MUTOS_C_ABI.md` (section 1.8 for the
    long helpers: `bx` saved as well, the result written through the pointer
    and left in DX:AX), the registers it preserves, no new external
    reference - so that the copy is an ordinary MUTOS archive for the
    original `cc` and `ld` on the hardware as well, and objects compiled by
    the original compiler link with it. It stays 8086 code (no `-1`): it must
    run on every A7100 and A7150. Where `c1` and `as` re-enact a routine of
    the library for a constant (`c1`'s `itod` and `aldiv`, `fltconst.c`'s
    `atof` with `dmul`, `ldexp`), the corrected mode re-enacts the corrected
    routine, checked against the corrected library under the emulator - so a
    program computes the same whether a constant is folded or computed at
    run time, in either mode. Limits: the original `c1` and `as` on the
    hardware carry their own copies of the old routines, so a program
    compiled there folds constants the old way; the kernel does not link
    `libc.a` but its own `conf/arith.a`, of which a corrected copy is made
    from the same sources (section 6).
15. **`c1` and `c2` generate 80186/V30 code behind `-1`** (replaces decision
    8). The target is the project owner's Robotron A7100, whose 8086 he has
    replaced by a NEC V30 (and to which he has added an IDE interface): the
    machine for the hardware checks. The goal is faster code. The rules are a
    closed list of three (7.4); nothing is added without a measured gain. The
    frame layout and the link compatibility with the original `libc.a` and
    `crt0.o` stay (`docs/CPU_REFERENCE.md`, "Why `-1` does not use
    `enter`/`leave` for the frame").
16. **`-1` reports what it produced**: an assembly with `-1` prints one line
    to the standard error - how many 80186/V30 instructions the object holds,
    by kind (`push` of a constant, shift by a constant, `imul` by a
    constant, and any other form `-1` accepts). `mutos_as` counts them as it
    encodes them, so the count is the object's, whichever pass produced the
    instruction - but not an instruction on a line with an error, whichever
    pass finds it (a byte out of range counts nowhere): `cc -1` prints a
    line for each source it assembles (after
    `cc`'s own `x.c:` line when there are several), hand-written assembler is
    counted too, and `cc -S -1`, which assembles nothing, prints none.

### 7.2 How the work is kept safe

- **Every check against the goldens and the originals runs in the original
  mode** - `MUTOS_MODE=original` or `-H` -, whatever the default: a change
  that reaches the original mode fails them.
- **A closed list of rules.** Each correction (named by its bug, C1-03 ..)
  and each V30 rule (V30-PUSH, V30-SHIFT, V30-IMUL) is in a source file of
  its own, reached through a one-line hook in the ported code, guarded by
  its switch, and delivered as a patch of its own. `scripts/check_rules.py`
  compares the hooks with the list (`docs/RULES.md`) and the bug list.
  Taking a rule out is deleting its file and its hook.
- **Every difference accounted for.** The rule log (`MUTOS_RULELOG`) makes
  `c1`, `c2`, `as` and `ld` log each rule they apply (its name and the
  source line). `tests/rules/check_accounting.py` compiles the corpus, the
  kernel's sources and fuzz programs with and without the switches: every
  byte that differs must belong to a logged rule, or the check fails. A rule
  cannot have a side effect unnoticed. The same for the library: the
  corrected copy differs from the original archive only in the members
  replaced and in `__.SYMDEF`.
- **Semantics instead of bytes where no golden can exist.** For a
  correction, C's semantics on a 16-bit `int` is the reference:
  `tests/mutos_cc/fuzz/fuzz_c.py` computes it and `x86sim.py` executes the
  generated code, modelling the flags and stopping on a flag the 8086 leaves
  undefined. For `-1`, the same program compiled without `-1` is the
  reference: the V30 computes as the 8086 (shifts by `cl` not masked, a
  quotient of -32768 a divide error - `docs/CPU_REFERENCE.md`), so both must
  give the same values. `tests/realbin/mutosemu.py` runs whole programs with
  the original `libc.a` or its corrected copy (Unicorn emulates an 80386 and
  masks shift counts; the V30 rules use counts 3 to 15 only, where that
  makes no difference). `x86sim.py` stands in for the runtime routines by
  C's semantics (its `aldiv` computes C's quotient): it checks the compiler,
  not the library. The library is checked by running its own code under
  `mutosemu.py` against Python's arithmetic.
- **The hardware for acceptance**, not for every change: probes of each
  80186/V30 form with edge values, a program per rule that prints its
  values (compared on the host, not by the compiler under test), and the
  kernel, built in the corrected mode and with `-1`, booted from a test
  disk (`tests/rules/README.md`, `tests/libc_runtime/README.md`). The
  owner's machine has a V30: it shows what the V30 does, not what an 8086
  would. What keeps code built without `-1` 8086 code is `mutos_as`, which
  refuses the 80186 forms without `-1`, and `x86sim.py`, which stops on a
  flag the 8086 leaves undefined (the two processors may leave different
  values there). A check on an unmodified A7100 or A7150, should one be at
  hand, would add to it.

### 7.3 The corrections

What the corrected mode corrects is the register of `docs/RULES.md`; each
correction's entry in `docs/MUTOS_ORIGINAL_BUGS.md` says "corrected in the
corrected mode" and names its rule. By tool:

- **`c1`**: every listed bug - wrong code without a message (C1-01, C1-02,
  C1-03, C1-05, C1-06, C1-14 .. C1-17, C1-19 .. C1-24), valid C refused or
  rejected (C1-04, C1-07, C1-08, C1-09, C1-11, C1-12, C1-13, C1-18), the
  second floating overflow (C1-10) -, and the re-enactments of `libc.a`'s
  runtime follow the corrected copy (L-01, L-03, L-04, L-05, L-11).
- **`ld`**: a link that ends wrongly without a message (LD-06, LD-08 ..
  LD-11), and the corrected copy of `libc.a` for `-lc` (LIBC-F).
- **`libc.a`**, in the copy (decision 14): the runtime bugs that compute
  wrongly in ordinary programs (L-01, L-04, L-05, L-08, L-11) and the edge
  bugs L-03, L-10, L-12, L-14. Not L-13 (the program is out of stack either
  way), L-09 (not called by compiled code), L-02 (changes no value), nor
  `ldexp()`'s wrapped exponent (L-06) and the overflow of 5\*\*k (L-07),
  which are outside the runtime compiled code calls.
- **`as`**: AS-03 to AS-20 - wrong output without a message (AS-04, AS-07,
  AS-08, AS-10 with AS-06, AS-11, AS-13, AS-15, AS-18, AS-20), a crash or
  garbage instead of a message (AS-03, AS-09, AS-14, AS-16, AS-17: no object
  left after an error), what Robotron worked around in the kernel's `mch.s`
  (AS-05: `mch.s` writes `.byte /f4` for `hlt`; AS-12: its far jump as five
  `.byte`s - the form with a segment, `jmpi off,#seg`, exists), and the
  intermediate file left in `/tmp` (AS-19). Not AS-01 (the manual's options;
  the manual pages describe the binary's) and AS-02 (a name alone is a
  statement of the language: `c1` writes `_esc30` and `L10004` alone as data
  words, so an unknown word cannot be an error). AS-13's limit is the
  buffer's, 126 characters and the linefeed - a statement of 127 is already
  a syntax error after which the original drops the rest of the file, a
  comment of 127 counts as two lines. AS-18 checks the byte constant `*n`
  alone: `#n` in a byte form is C's conversion to a char in the compiler's
  output (`orb *23.(bx),#16384.` in the kernel's `amx.c`, `andb
  *7.(bx),#-129.` in `dlock.c` and `slp.c`), which an error would refuse.
- **`cc`**: CC-01 (a source's name runs past `ts[]` - long paths are common
  on a host). **`c0`**: C0-09 (a line mark's file name of more than 63
  characters runs over `filename[64]`: a valid source given by a path that
  long fails with "Symbol table overflow").
- **In both modes, refused** as `make` refuses a path component of more than
  14 characters (MK-12): names longer than MUTOS's `DIRSIZ`, which the MUTOS
  kernel cuts and the host does not - in `cc` a source's name whose last
  component has more than 14 characters (CC-07), in `ar` a name of more than
  14 characters (AR-01).

Not corrected, and why: CPP-01 and CPP-13 (wrong preprocessing without a
message, for spellings seldom written - they would need a mode in `cpp`
first); the other bugs of `c0`, which need invalid input (the port refuses
where the original crashes); those of `cpp` and of `cc` but CC-01, which
need limits or absurd options; those of `c2`, input that `c1` never writes
or a statistic; and the tools with the original mode only (`ar`, `ranlib`,
`make`, `nm`, `size`, `strip`, `tsort`, `lorder`, `ed`, `em`) - refused or
harmless, a correction to `ed` or `em` would change what the kernel
makefile's scripts do, and a corrected mode for them would be a decision of
its own. Real code - the C sources of `v7/` and the kernel's in the tree -
meets none of the corrected bugs of `c1`.

### 7.4 The V30 rules

| Rule | Pass | What |
|---|---|---|
| V30-PUSH | `c2` | `pushopt()` makes `mov r,x` / `push r` into `push x` already, but not for a constant `x` (one condition, `src/mutos_cc/c2port/c21.c`), since the 8086 cannot push one. Under `-1` the condition goes. The test that `r` is not read again is the original's: `regmask()` follows the branches and takes an op it does not know as reading and writing every register. `c2` counts `push *n.` as 4 bytes (it is 2 or 3): branch lengths stay safe. `*n.` is pushed only from -128 to 127. |
| V30-SHIFT | `c1` | A shift of a register by a constant count of 3 to 15 as `sal r,*n.` (and `sar`, `shr`), not `mov cx,*n.` / `sal r,cl` - the same result and the same flags, CX not loaded. The row of `c1`'s code tables rewritten when it is matched (the tables are generated from the binary). A shift in memory stays: with a word of address the form is 5 bytes, one more than `c2` counts, and it gains nothing in the kernel (no such shift by a constant from 3 on) and at most 8 places in the Version 7 tool sources of `v7/`, 2 bytes and 4 clocks each. |
| V30-IMUL | `c1`, with a half in `c2` | `imul ax,*n.` (-128 to 127) or `imul ax,#n` for `mov cx,`constant / `imul cx` - the rows of `*` and `=*` with a constant used without the load of CX. `c2`'s `isreg()` reads only an operand's first two characters, so `c2` takes `imul ax,*30.` for a 2-byte instruction (it is 3 or 4) and could make a branch too short to reach; the rule's half in `toofar()` counts the constant's bytes. Beneath every length `c2` counts lies `mutos_as`'s refusal of a short jump that does not reach, as the original refuses it. |

Then the list is closed. Left out, with the reasons:

- `enter`/`leave`: with the fixed frame layout no faster than the
  instructions they replace, and longer (`docs/CPU_REFERENCE.md`).
- `pusha`/`popa`: they save eight registers in their own order; a compiled
  function saves `bp`, `di` and `si` at fixed places. For hand-written
  assembler only.
- Two `sar r,*1` made into `sar r,*2`: slower on the V30 (2 clocks each
  against 7 + n) and the overflow flag undefined instead of 0 - `c1`
  branches on the flags of a shift's result (C1-01).
- A pass after `c2`: `c2` keeps constants in registers. In the kernel's
  `amx.s`, after `mov cx,*30.` / `imul cx` it uses `cx` for 30 in two more
  `imul cx` and in an `add ax,cx` that `c1` wrote as `add ax,*30.`; rewriting
  the first pair afterwards would leave `cx` undefined there. 32 `imul cx` of
  the kernel's `c2` output have no `mov cx` right before them. So each rule
  goes where the pass knows what it needs: V30-PUSH in `c2`, where the test
  that the register is not read again is; V30-SHIFT and V30-IMUL in `c1`,
  where the load of CX is made, so that `c2` never learns that CX held n.
- NEC-only instructions: `-1` is the set the 80186 and the V30 share
  (section 4).

The places, counted in the `c2` output of the kernel's C sources
(`tests/mutos_as/kernel_opt/`; clocks from the NEC manual, V30, even
addresses):

| 8086 code | With `-1` | Places | Gain each |
|---|---|---|---|
| `mov r,` constant / `push r` | `push` constant | 389 with an 8-bit number, 89 with a word, 303 with an address (`#L12`, `#156.+_u`), 91 of `c2`'s zero `sub r,r` / `push r` (under `-1` pushed as `push *0.`, since `pushopt()` takes the `mov r,*0.` before `simplify()` makes it a `sub`) - 872 at most, 856 taken | 1 or 2 bytes (a `push #...` saves one); `push imm8` 7 clocks for the `mov` and a `push` of 8 |
| `mov cx,*n.` / `sal r,cl` | `sal r,*n.` | 208 (counts from 3 to 15) | 2 bytes and the `mov`; CX stays free |
| `mov cx,` constant / `imul cx` | `imul ax,` constant | 246 (`kernel_opt/` has 247 `imul cx`, 215 of them with the `mov cx` right before; under V30-IMUL there is no load to keep) | 1 or 2 bytes; the `mov` and 8 clocks a product by a byte, 3.7 by a word, as measured on the owner's V30 (`tests/rules/README.md`) |

The kernel built with `-1`: its text 1,344 bytes (2.7%) smaller
(`docs/KERNEL_BUILD_V30.md`). On the owner's V30 a shift of a register by n
takes 10 + n clocks, by CL as by an immediate, so V30-SHIFT saves the `mov
cx,*n.` and its bytes; `imul` with an immediate takes 40 clocks (44 with a
negative product) with a byte as with a word (`docs/CPU_REFERENCE.md`).

A program compiled with `-1` must not run on an 8086: there 0x60-0x6F are
conditional jumps and 0xC0/0xC1 are `ret`, so it goes wrong without a
message. The manual pages say so.

### 7.5 Adding or removing a rule

A rule is a patch of its own: its file and hook, its row in `docs/RULES.md`,
its entry in `docs/MUTOS_ORIGINAL_BUGS.md` (for a correction) and the manual
pages, its triggers in `tests/rules/check_corrected.py` or `check_v30.py`;
checked by `make test` (the accounting among it), the parts of `make
check-realbin` of its tool, `make check-docs` and a fresh clone.

## 8. Installing, and the manual pages

### 8.1 Decision 17: `make install`

17. **`make install` puts the toolchain where it stays when the build tree
    is gone** (`scripts/install.sh`; in brackets the alternative not taken):
    - **The places**: `PREFIX`, by default `/usr/local`; the commands in
      `BINDIR` (`$(PREFIX)/bin`), the installed MUTOS root in `ROOTDIR`
      (`$(PREFIX)/lib/mutos_root`, the name of decision 3), the manual pages
      in `MANDIR/manN/` (`$(PREFIX)/share/man`); `DESTDIR` stages the files
      for a package, the tools still looking for `ROOTDIR`. `make uninstall`
      with the same variables removes the same files, and the root's
      directories that are then empty - a library someone put into its
      `usr/lib/` stays.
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
      tree's `mutos_root/`. So `make install` builds the commands and passes
      again, in a temporary copy of `src/`, with `ROOTDIR` as
      `MUTOS_ROOT_DEFAULT`; the build tree's own tools and `mutos_root/`
      stay as they are, and `make test` keeps testing them. `MUTOS_ROOT`
      still overrides the default. The places are refused unless they are
      absolute paths of the characters `A-Z a-z 0-9 _ . / + -` (they go into
      C strings and `sed` expressions), and `ROOTDIR` may not be the tree's
      own root.
    - **The installed root** is the build tree's root (decision 3) with
      three differences: the passes are programs, not links; its `bin/`
      links to the commands in `BINDIR` (relative, `../../../bin/mutos_cc`,
      in the default layout); and its `tmp` is a symbolic link to the host's
      `/tmp`, so that the root stays read-only for its users (FHS: `/usr` may
      be mounted read-only), the host cleaning up after the tools as it does
      after its own. (Not taken: a directory of its own with mode 1777.)
    - **The manual pages**: every file of `man/` whose name ends in `.N` (N 1
      to 9) goes to `MANDIR/manN/`. A page that defines the string `Mr` (a
      line `.ds Mr <path>`, shown in its text as `\*(Mr`) gets the installed
      root as its value; every other line is copied as it is. The original
      German pages of `mutos/mutos_man/` are not installed: they stay
      archive material in the repository. (Not taken: them in the installed
      root's `usr/man/`.)

    Checked by `tests/install/check_install.py` (in `make test`;
    `tests/install/README.md`).

### 8.2 What the manual pages bring to it

- **Names**: a page per installed command, named as the command and in
  section 1 - `man/mutos_cc.1` .. `man/mutos_em.1`, installed as
  `MANDIR/man1/mutos_cc.1`, so that `man mutos_cc` finds it. The passes are
  described in `mutos_cc(1)` (decision 17), not in pages of their own. Other
  sections by their number (a file format `.5`, an overview `.7`).
- **The installed root** (the default of `MUTOS_ROOT`) in a page's text
  through the string `Mr`: the page defines it near its top with the
  default, `.ds Mr /usr/local/lib/mutos_root`, and writes `\*(Mr/lib/c0`;
  `make install` sets the installed root.
- **Pages dropped or renamed**: a page an earlier tree installed and this one
  has not goes into `RETIRED_MAN` in `scripts/install.sh`
  (`man1/mutos_c0.1`, `mutos_c1.1`, `mutos_cpp.1`, mutos_aout.h.5), which
  `install` and `uninstall` remove.
- **The check**: `tests/install/check_install.py` checks that every
  installed command has its page in section 1 and that every page another
  page refers to is there.

### 8.3 What the pages say

Besides what decision 18 lists: `-1`'s warning that its code must not run
on an 8086 (section 7.4), the options of `as` as the binary takes them
(AS-01), the corrected mode and the original's behaviour (`-F`, `-H`,
`MUTOS_MODE`), `MUTOS_ROOT`, and `ld`'s extension `-r`/`-d`. A change to a
tool's behaviour, a switch or a bug's state changes its page in the same
change.

### 8.4 Decision 18: the manual pages

18. **The manual pages**, chosen by the project owner (in brackets the
    alternatives not taken), with the requirements of decision 12 and his:
    in the manner of the MUTOS 1700 pages, every switch described in
    detail, the original mode, the 80186/V30 code and the corrected mode
    clearly apart:
    - **The pages**: one per command in section 1 (`man/mutos_cc.1` ..
      `man/mutos_em.1`), and `mutos_intro(7)` - the MUTOS root,
      `MUTOS_ROOT`, the modes, `MUTOS_MODE`, the rule log, the C library and
      its corrected copy, the refusals -, the file formats `mutos_a.out(5)`
      and `mutos_ar(5)`, and the assembly language in a page of its own,
      `mutos_as(7)` (the original pointed to a separate manual). The passes
      `cpp`, `c0`, `c1`, `c2` with every option of their command lines in
      `mutos_cc(1)` (decision 17). (Not taken: section 1 alone.)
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
      original pages are Robotron's, not licensed by the project); where the
      binary and its manual differ, the pages describe the binary (AS-01).
      (Not taken: the structure alone; a modern structure with OPTIONS, EXIT
      STATUS, EXAMPLES.)

## 9. The last points settled

### 9.1 Decision 19: the last corrections

19. **What still goes wrong without a message, or refuses valid input,
    where a user of the cross toolchain can meet it, is corrected** - each a
    correction of its own (a rule with its triggers, its row in
    `docs/RULES.md`, its entry in `docs/MUTOS_ORIGINAL_BUGS.md`, the pages):
    in the corrected mode C1-18, LD-10, LD-11, C1-10, AS-19, CC-01 and
    C0-09; in both modes the refusals CC-07 and AR-01 (section 7.3). Not
    chosen: CPP-01 and CPP-13; for what else stays, section 7.3.

### 9.2 Settled besides

- **`cc -o` with a `.c` or `.o` name**: meant. The MUTOS `cc` replaced v7's
  refusal ("Would overwrite") by code of its own - the name read again as an
  argument, the program named after the first object that follows -,
  consistent and overwriting nothing: not a bug. `mutos_cc(1)` says where it
  surprises: with `-c` such a name names no file (`cc -c -o obj/x.o x.c`
  writes `x.o` into the current directory, exit status 0). It stands in the
  introduction of `cc`'s section of `docs/MUTOS_ORIGINAL_BUGS.md`.
- **`atof.o` and `ecvt.o`**: `ecvt.o` is v7's `ecvt.c` compiled by `cc -O
  -c`, `atof.o` v7's `atof.c` with two lines written otherwise and two
  functions added (`_fltu3()`, `fltrd()`). Whole objects as goldens:
  `v7/libc/gen/` (v7's two files), `tests/mutos_cc/libc_recon/` (the MUTOS
  sources), checked by `tests/mutos_cc/check_driver.py` against `libc.a`'s
  members, byte for byte.
- **The goldens of the first linker** (`myhello`, `idhello`, linked on the
  hardware): not supplied. The original `ld` is the port's oracle under the
  emulator, and the kernel linked on the hardware its real-hardware
  evidence.
- **The 8087 passes** (`c0f`, `c1f`, `asf`, `libf.a`; section 6): not coming.
- **`em`'s screen mode** (`o`): not needed; it stays refused. `em` is the
  "editor for mortals" of George Coulouris (Queen Mary College, London,
  1975-76), from which MUTOS's evidently descends: its origin and the
  evidence are in `src/mutos_em/README.md`, a sentence in `mutos_em(1)`.
- **MUTOS sources for the V30**: as far as the owner knows there are none -
  his A7100 with the NEC V30 is presumably the first and only MUTOS 1700
  system for it, and this project's `-1` its first code generation. The
  forms `-1` writes are checked on his V30 (`tests/rules/README.md`).
- **Next**: nothing planned; the owner's to decide.
