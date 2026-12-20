# MUTOS 1700 Cross-Compiler Toolchain

The C compiler, the assembler, the linker, `make` and the other development
tools of MUTOS 1700, for Linux. A program built with them on a Linux PC runs on
MUTOS 1700 as it is.

## MUTOS 1700

MUTOS 1700 is a UNIX system for the **Robotron A7100** and **A7150**, office
computers made in the German Democratic Republic (GDR) in the 1980s. It is
based on **Version 7 UNIX (V7)** and keeps V7's system call numbers and its
`a.out` object format, but runs on a 16-bit x86 processor - the Intel 8086, or
its GDR counterpart K1810WM86 - instead of V7's PDP-11. Its development tools
run only on the machine itself; this project brings them to Linux. Where MUTOS
1700 and its compiler came from - V7, with parts of an early Microsoft
XENIX-86 - is told in [`docs/MUTOS_ORIGIN.md`](docs/MUTOS_ORIGIN.md).

## What the project offers

Thirteen commands for Linux, each a MUTOS 1700 program, named after it with
`mutos_` in front:

| Command | The MUTOS 1700 program |
|---|---|
| `mutos_cc` | the C compiler (it runs the preprocessor `cpp`, the compiler passes `c0` and `c1`, the optimizer `c2`, the assembler and the link editor) |
| `mutos_as` | the assembler |
| `mutos_ld` | the link editor |
| `mutos_ar`, `mutos_ranlib` | the archiver for libraries, and their table of contents |
| `mutos_make` | `make` |
| `mutos_nm`, `mutos_size`, `mutos_strip` | list an object's symbols, show its segment sizes, remove its symbols |
| `mutos_tsort`, `mutos_lorder` | put a library's members in order |
| `mutos_ed`, `mutos_em` | the editors (`em` in its line mode) |

With them come the original header files, startup routine and C library of
MUTOS 1700.

- **Faithful to the originals**: every command but `mutos_lorder` (the
  original shell script) is a port of the original MUTOS 1700 program, read
  from its binary - with V7's source as the scaffold where there is one - and
  checked against the original running in an 8086 emulator and against
  output of the real machine. With `-H` the commands write exactly what the
  originals write, byte for byte: the MUTOS 1700 kernel, built on Linux with
  its own unchanged makefile, is byte for byte the kernel built on the
  machine ([`docs/KERNEL_BUILD.md`](docs/KERNEL_BUILD.md)).
- **The originals' bugs corrected**: by default the compiler, the assembler,
  the link editor and the C library's run-time routines correct many of the
  bugs found in the originals - see [The corrected mode](#the-corrected-mode).
- **Code for the NEC V30**: the switch `-1` uses instructions of the 80186
  and the NEC V20 and V30, for an A7100 whose 8086 has been replaced by a
  V30 - see [80186/V30 code](#80186v30-code--1).

The planned work is done; [`STATUS.md`](STATUS.md) has what is built and how
each part was checked.

## Getting started

### What you need

Linux on x86_64 with a C compiler (C11, such as `gcc` or `clang`), GNU `make`
and Python 3. Python's module `unicorn` (`pip install unicorn`) is optional:
it runs MUTOS programs on Linux (below) and the deeper checks (`make
check-realbin`).

### Build, test and install

```sh
git clone https://github.com/apollo630/mutos1700_c_cross_compiler.git
cd mutos1700_c_cross_compiler
make                    # build the commands and the MUTOS root
make test               # check them (a few minutes)
sudo make install       # install them under /usr/local
```

`make install` puts the commands into `/usr/local/bin`, their manual pages
into `/usr/local/share/man` and the MUTOS root into
`/usr/local/lib/mutos_root`. The MUTOS root is a directory with the parts of
the MUTOS file system the commands need: the original header files (on MUTOS
`/usr/include`), the startup routine `crt0.o` and the C library `libc.a` (on
MUTOS in `/lib`), and the passes of the compiler. The commands find it by
themselves; the environment variable `MUTOS_ROOT` names another one.

```sh
make install PREFIX=$HOME/.local    # another place, without sudo
make uninstall PREFIX=$HOME/.local  # remove it again, with the same PREFIX
```

Without `make install` the commands work in the tree as well:
`src/mutos_cc/mutos_cc`, `src/mutos_as/mutos_as`, `src/mutos_make/mutos_make`
and so on, with the tree's own MUTOS root, `mutos_root/`.

### Hello, world

The C compiler is MUTOS 1700's, a descendant of V7's: the C of the first
edition of Kernighan and Ritchie - no prototypes, no `void`. `hello.c`:

```c
main()
{
	printf("hello, world\n");
}
```

```sh
mutos_cc -O hello.c             # cpp, c0, c1, c2 (-O), as, ld: a.out
mutos_cc -O -o hello hello.c    # the same, named hello
mutos_size a.out                # text+data+bss: 3528+200+1186 = 4914b = 011462b
```

### Running a program

The `a.out` runs on MUTOS 1700 as it is: copy it onto the machine's file
system. On Linux, the 8086 emulator of the project's tests runs it, with the
system calls such a program needs. It is in the tree (here cloned at
`~/mutos1700_c_cross_compiler`) and needs Python's `unicorn`:

```sh
python3 ~/mutos1700_c_cross_compiler/tests/realbin/mutosemu.py a.out    # hello, world
```

## Using the tools

### Which name: `mutos_cc` or `cc`

Every command has two names: its `mutos_` name on Linux, and its MUTOS name
in a makefile that `mutos_make` runs.

| Where the command runs | The names | Why |
|---|---|---|
| A Linux shell, a shell script, a makefile run by GNU `make` | `mutos_cc`, `mutos_as`, `mutos_ld`, `mutos_make`, ... | The commands are installed under these names; `cc`, `as`, `ld` and `make` on Linux are the host's own. |
| The commands of a makefile run by `mutos_make` | `cc`, `as`, `ld`, `ar`, `ranlib`, `make`, ... - the MUTOS names | `mutos_make` puts the MUTOS root's `bin/` first in their `PATH`, and that holds the commands under their MUTOS names (symbolic links to the `mutos_` commands). So a MUTOS makefile - the kernel's - runs unchanged, and the same makefile runs on the A7100. |

- Never run a MUTOS makefile with the host's `make`: its `cc` is then the
  host's C compiler, and the result a Linux program.
- `mutos_cc` in a makefile works too, but the makefile then no longer runs
  on MUTOS 1700.
- An absolute path in a command (`/lib/c0`) is the host's; `man mutos_make`
  says how a macro on the command line gives the MUTOS root's.

### C and assembly language

`-S` stops after the compiler and leaves its assembly language, `-c` after
the assembler and leaves the object:

```c
sum(a, b)
{
	return a + b;
}
```

```sh
mutos_cc -S -O sum.c            # sum.s
mutos_cc -c -O sum.c            # sum.o
```

`sum.s` shows the calling convention: the arguments on the stack, the
first at `4(bp)`; the result in AX; BP, SI and DI preserved by the function
(`|` begins a comment; `cret` is the C library's common return):

```
.globl	_sum
.text
.even
_sum:
push	bp
mov	bp,sp
push	di
push	si
|NREG	3
|	_a=4.
|	_b=6.
mov	ax,*4.(bp)
add	ax,*6.(bp)
|RTYP	0
br	cret
.data
```

A function written by hand follows the same convention. `add.s`:

```
| add.s - add(a, b): returns a + b
.globl	_add
.text
_add:
	push	bp
	mov	bp,sp
	mov	ax,*4.(bp)
	add	ax,*6.(bp)
	pop	bp
	ret
```

and a C program that calls it, `main.c`:

```c
main()
{
	printf("%d\n", add(40, 2));
}
```

```sh
mutos_as -o add.o add.s         # assemble
mutos_cc -O main.c add.o        # compile main.c, link both: a.out prints 42
```

The convention in full: [`docs/MUTOS_C_ABI.md`](docs/MUTOS_C_ABI.md); the
assembly language: `man 7 mutos_as`.

### A makefile

`mutos_make` is MUTOS 1700's `make`, with the original's built-in rules for
`.c` and `.s` files. The `cc` and `as` in the makefile, and in the lines
`mutos_make` prints, are `mutos_cc` and `mutos_as` (see
[Which name: `mutos_cc` or `cc`](#which-name-mutos_cc-or-cc)). For the two
files above:

```make
CFLAGS = -O
OBJS = main.o add.o

prog: $(OBJS)
	cc -o prog $(OBJS)

clean:
	rm -f prog $(OBJS)
```

```sh
$ mutos_make
cc -O -c main.c
as - -o add.o add.s
cc -o prog main.o add.o
$ mutos_make clean
rm -f prog main.o add.o
$ mutos_make CFLAGS="-O -1"           # with 80186/V30 code (below)
$ MUTOS_MODE=original mutos_make      # in the original mode (below)
```

The MUTOS kernel's own makefile is built this way too:
[`docs/KERNEL_BUILD.md`](docs/KERNEL_BUILD.md). `man mutos_make` has what
differs from a modern `make`.

### The manual pages

Every command and every switch is described in a manual page, installed with
the commands: `man mutos_intro` gives the overview - the MUTOS root, the
modes, `-1`, the C library -, `man mutos_cc` to `man mutos_em` the commands,
`man 5 mutos_a.out` and `man 5 mutos_ar` the file formats, `man 7 mutos_as`
the assembly language. In the tree, before installing: `man ./man/mutos_cc.1`.

## The corrected mode

The original MUTOS 1700 tools have bugs: some make wrong code without a
message, some crash or print garbage, some refuse valid C. Every one found is
listed, with an identifier, in
[`docs/MUTOS_ORIGINAL_BUGS.md`](docs/MUTOS_ORIGINAL_BUGS.md). The corrected
mode, the default, corrects many of them: in `cc` and its
passes `c0` and `c1`, in `as` and in `ld`, and in the run-time routines of
`libc.a` that compiled code calls - long division and remainder, the
conversions between integers and floating point, floating multiplication,
addition, subtraction and comparison, the floating-point stack. Each tool's
manual page lists the bugs it corrects in its section "CORRECTED MODE" and
those that remain under "BUGS". The library is corrected in a copy,
`lib/fixed/libc.a` of the MUTOS root, which `-lc` takes in the corrected mode;
the original `lib/libc.a` is left as it is.

```c
main()
{
	long l, m;

	l = 99999;
	m = 100000;
	printf("%D\n", l / m);
}
```

```sh
mutos_cc -O div.c       # the corrected mode: a.out prints 0
mutos_cc -O -H div.c    # the original's behaviour: a.out prints 2 (L-04)
```

- **Choosing the mode**: `-F` or nothing for the corrected mode, `-H` for the
  original's behaviour, bugs included - to `mutos_cc`, `mutos_as` and
  `mutos_ld`; `MUTOS_MODE=corrected` or `MUTOS_MODE=original` for a makefile
  whose commands cannot carry a switch. A switch counts over the variable.
- **Byte for byte the original elsewhere**: a source that meets none of the
  bugs is compiled and assembled to the same object in both modes; a program
  differs where it links members of the corrected library. The original mode
  writes what the original tools write, byte for byte - the tests compare it
  with the originals.
- **What stays**: `cpp`, `c2` and the other commands work in the original
  mode only, their known bugs listed on their manual pages; of `libc.a`,
  routines a program calls by name (`atof`, `ldexp`, ...) and a few rare
  cases (L-02, L-09, L-13) are not corrected.
- **On the hardware**: what the corrected mode makes needs no changed kernel.
  The corrected copy of `libc.a` keeps the original's interface: programs
  compiled and linked with it by the original `cc` and `ld` on an A7100
  computed C's results. The MUTOS kernel built in the corrected mode booted
  on the A7100.
- **Which correction acted**: with `MUTOS_RULELOG=file` the tools log each
  rule that changed their output (`applied`) or would have (`met`).

Read on: `man mutos_intro` ("THE MODES", "THE C LIBRARY") and the section
"CORRECTED MODE" of `man mutos_cc`, `man mutos_as` and `man mutos_ld`;
[`docs/RULES.md`](docs/RULES.md) (every rule, the rule log);
[`src/libc_fixed/README.md`](src/libc_fixed/README.md) (the corrected
library, and its use on the A7100);
[`docs/KERNEL_BUILD_CORRECTED.md`](docs/KERNEL_BUILD_CORRECTED.md) (the
kernel in the corrected mode).

## 80186/V30 code (`-1`)

The switch `-1` makes code for the Intel 80186 and the NEC V20 and V30, which
have instructions the 8086 lacks. It was made for an A7100 whose 8086 has been
replaced by a V30, and runs there. The compiler uses three of them - a closed
list, each a rule of [`docs/RULES.md`](docs/RULES.md) ("The V30 rules"); all
other code is what it writes without `-1`:

| Rule | Instead of | With `-1` |
|---|---|---|
| V30-IMUL (`c1`, `c2`) | `mov cx,*10.` / `imul cx` | `imul ax,*10.` |
| V30-SHIFT (`c1`) | `mov cx,*4.` / `sal si,cl` | `sal si,*4.` |
| V30-PUSH (`c2`, with `-O`) | `mov di,*3.` / `push di` | `push *3.` |

```c
scale(i)
{
	return i * 10 + (i << 4);
}

main()
{
	printf("%d\n", scale(3));
}
```

```sh
$ mutos_cc -O -1 scale.c
as: -1: 4 80186/V30 instructions: push 2, shift 1, imul 1
```

- **The report**: each assembly with `-1` ends with that line on the
  standard error - how many 80186/V30 instructions the object holds, by kind.
- **Hand-written assembly**: `mutos_as -1` takes the 80186 instructions the
  V20 and V30 have too (`pusha`, `popa`, `enter`, `leave`, `insb`, `insw`,
  `outsb`, `outsw`, `bound`, a push, multiplication or shift by a constant);
  it refuses a byte constant of `push` or `imul` outside -128 to 127, and a
  shift count above 31, on which the 80186 and the V30 differ.
- **Either mode**: `-1` combines with the corrected and the original mode;
  it has no environment variable (in a makefile: `CFLAGS`).
- **Measured on the A7100's V30**: the MUTOS kernel built with `-1` is 2.7%
  smaller in its text, and booted and ran; test programs that mostly multiply
  or shift by constants took 13 to 15% less time, one that mostly pushes
  constants 2.6%.
- **Not for the 8086**: there the bytes 0x60 to 0x6F are conditional jumps
  and 0xC0 and 0xC1 returns - a program with 80186/V30 instructions goes
  wrong without a message.

Read on: the section "80186/V30 CODE" of `man mutos_cc` and `man mutos_as`,
and `man 7 mutos_as`; [`docs/RULES.md`](docs/RULES.md), "The V30 rules" (the
three rules, exactly); [`docs/CPU_REFERENCE.md`](docs/CPU_REFERENCE.md) (the
8086, the 80186 and the V30, the V30's clocks);
[`docs/KERNEL_BUILD_V30.md`](docs/KERNEL_BUILD_V30.md) (the kernel with
`-1`, and its result on the A7100); `scripts/v30report.py` (the reports of a
build's log, summed).

## Further reading

For using the tools:

* [The manual pages](#the-manual-pages) (above).
* [`docs/KERNEL_BUILD.md`](docs/KERNEL_BUILD.md) - building the MUTOS kernel
  with the cross toolchain, step by step;
  [`docs/KERNEL_BUILD_V30.md`](docs/KERNEL_BUILD_V30.md) - the same with
  `-1`, for the NEC V30;
  [`docs/KERNEL_BUILD_CORRECTED.md`](docs/KERNEL_BUILD_CORRECTED.md) - the
  kernel in the corrected mode.
* [`mutos/`](mutos/README.md) - the original MUTOS 1700 files: binaries,
  header files, manual pages (German).
* [`docs/MUTOS_ORIGIN.md`](docs/MUTOS_ORIGIN.md) - the origin of MUTOS 1700,
  its kernel, its commands and its compiler.

For working on the project:

* [`STATUS.md`](STATUS.md) - what is built and verified, tool by tool.
* [`CLAUDE.md`](CLAUDE.md) - the project guide: layout, rules, method.
* [`docs/TOOLCHAIN_PLAN.md`](docs/TOOLCHAIN_PLAN.md) - the decisions and
  their reasons.
* [`docs/C1_PORT_PLAN.md`](docs/C1_PORT_PLAN.md),
  [`docs/C0_PORT_PLAN.md`](docs/C0_PORT_PLAN.md) - how a binary is ported.
* [`docs/MUTOS_C_ABI.md`](docs/MUTOS_C_ABI.md) - the calling convention and
  the program startup.
* [`docs/MUTOS_ORIGINAL_BUGS.md`](docs/MUTOS_ORIGINAL_BUGS.md) - the bugs found
  in the original binaries.
* [`docs/RULES.md`](docs/RULES.md) - every change the corrected mode and `-1`
  make.
* [`docs/CPU_REFERENCE.md`](docs/CPU_REFERENCE.md) - the 8086, the 80186 and
  the NEC V30: their differences, the forms `-1` writes, the V30's clocks.
* The `README.md` of each tool (`src/mutos_<tool>/`) and test directory
  (`tests/`) - what the original does, what the port does, how it is checked;
  [`tests/rules/README.md`](tests/rules/README.md) - the runs on the A7100.

## License

The project's own work is under the MIT License ([`LICENSE`](LICENSE)). The parts
taken from UNIX Version 7, and the ports built on them, keep the Caldera license
([`LICENSES/Caldera.txt`](LICENSES/Caldera.txt)) - this product includes software
developed or owned by Caldera International, Inc.

The original MUTOS 1700 files are historical files from the German Democratic
Republic (GDR), of the VEB Kombinat Robotron. They are provided exclusively for
archival, scientific and educational purposes, are the reference of the tests, and
are not licensed by the project. If a holder of rights in them objects, they will
be removed immediately - please open an issue. Which files are which:
[`NOTICE.md`](NOTICE.md).
