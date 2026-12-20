# The origin of MUTOS 1700

Where do MUTOS 1700 and its C compiler come from - a system of Robotron's own, a
copy of Venix/86, a System III or a Version 7 UNIX? This document sums up what was
found on 2026-12-20 from four kinds of evidence: the original files in this
repository (`mutos/`, `tests/mutos1700_libc/`, `tests/mutos1700_crt0/`), the
original kernel sources of the owner's MUTOS 1700 distribution (only the kernel
came as source; the commands and the compiler came as binaries; the sources are not
in this repository, their compiled form is in `tests/mutos_as/kernel_opt/`), the
manuals and contemporary reports, and published descriptions of the other early
8086 UNIX systems. The sources are listed at the end.

## In short

- **The kernel is the Version 7 kernel**, ported to the 8086, with **code from an
  early Microsoft XENIX-86** (the V7-based XENIX of about 1982-83), System III's
  table of tunables (`struct var`), and Robotron's own extensions (MS-DOS programs,
  a loader for Intel OMF-86 files, the A7100 drivers).
- **The commands are V7's sources, compiled with the MUTOS compiler.** Five of them
  rebuild byte for byte from the unchanged Research V7 sources. They are not XENIX
  binaries.
- **The compiler is V7's** (`c0`, `c1`, `c2` and Reiser's `cpp`) retargeted to the
  8086, with an assembler of its own. The code it makes follows XENIX-86's run-time
  conventions. Whether the 8086 retargeting was done in the GDR or taken over from
  XENIX-86's early compiler is open.
- **Not Venix/86, not System III.** Nothing in the system matches Venix/86; of
  System III there is only the table of tunables.
- **Robotron's part** is the port and its adaptation - drivers, the MS-DOS and
  OMF-86 additions, the documentation - not a design of its own.

## Who made it

- The manuals name a collective of VEB Robotron-Elektronik Dresden as their
  authors, published by VEB Robotron-Projekt Dresden. The manuals of `as`
  ([`MUTOS1700_Assembler_as.pdf`](MUTOS1700_Assembler_as.pdf)) and of `adb` were
  written by a collective of the TH Ilmenau on behalf of Robotron-Elektronik
  Dresden.
- None of the manuals names UNIX, V7 or Bell Laboratories. The C preprocessor
  predefines `mutos` alone, not `unix`.
- Version 1.1 (manual of 3/89) added the "DCP mode", in which MUTOS 1700 agrees
  closely with MUTOS 1834 for the EC 1834. The family also had MUTOS 1630 (K 1630),
  MUTOS 8000 (A 5120.16), MUTOS 1800 (K 1840) and MUTOS 1835, a port for a Robotron
  AT compatible done under contract by the TU Karl-Marx-Stadt and never produced.
- In 1990 a developer of the ZfT EAW wrote that the GDR's UNIX work started from
  parts of the generally accessible Version 7, later from BSD tapes; the founder of
  the GDR's UNIX developers' and users' group (LfA Berlin) said the same year that
  the actual developer of MUTOS could no longer be determined.

## The kernel

### The skeleton is V7

The owner's kernel sources were compared with Research V7's `usr/sys/sys/` and
`usr/sys/dev/bio.c`. The comments are V7's throughout; the counts are the lines
of the MUTOS file that are not in V7's (`diff -wB`):

| File | Lines | Not in V7 | File | Lines | Not in V7 |
|---|---|---|---|---|---|
| `malloc.c` | 77 | 1 | `iget.c` | 343 | 24 |
| `pipe.c` | 217 | 1 | `prf.c` | 143 | 39 |
| `prim.c` | 106 | 3 | `fio.c` | 289 | 41 |
| `acct.c` | 134 | 12 | `sys3.c` | 294 | 47 |
| `subr.c` | 216 | 12 | `bio.c` | 470 | 62 |
| `rdwri.c` | 228 | 13 | `sys2.c` | 382 | 66 |
| `sys4.c` | 437 | 19 | `sig.c` | 431 | 66 |
| `nami.c` | 241 | 20 | `clock.c` | 235 | 72 |
| `alloc.c` | 335 | 21 | `slp.c` | 587 | 115 |
| | | | `sys1.c` | 919 | 520 (the loader) |

`sysent.c` is V7's table with V7's comments ("49 = reserved for USG", "55 =
readwrite (in abeyance)"), without the PDP-11's second column (the arguments
passed in registers); acct, phys and lock are switches (off in the kernel built),
mpx is gone, 62 is
`clocal` and 63 `cspec`. System III's calls (57 utssys, 62 fcntl, 63 ulimit) are
not there.

### System III: the table of tunables

The kernel sizes its tables through System III's `struct var v` (`v.v_proc`,
`v.v_maxup`, `v.v_call`, `v.v_clist`, `v.ve_inode`, `v.ve_file`, `v.ve_mount`)
instead of V7's constants (`NPROC`, `MAXUPRC`, `&mount[NMOUNT]`, ...); its own
field is `v_lock`, the size of the record lock table. No other System III code was
found.

### XENIX-86

- **The executable format.** The kernel's `a.out.h` defines `struct exec` as an
  x.out header (`x_magic`, `x_mach`, `x_form`, longs for the sizes) and V7's
  header as `struct oexec`, "a.out header, obsolete". The magic numbers are
  Microsoft's early multi-processor scheme: `A_MAG86` 0500 (commented
  "K1810WM86"), `A_MAGZ8K` 0502, `A_MAG68K` 0504, plus 1 for a runnable file -
  `file(1)` knows 0x140 as the "old Microsoft 8086 x.out", older than the 0x206
  x.out of SCO XENIX 2.1.3 for the 8086. `getxfile()` (`sys1.c`) turns 0407, 0411
  and 0405 headers into this form (0405, the overlaid program, into the Z8000
  value, which the kernel reuses as its mark of an overlay; the 68000 value is
  unused). A relocation routine for x.out files with large code (`reloc()`,
  `struct srel86`) is there, commented out - code for a format MUTOS 1700 never
  used.
- **The XENIX system call multiplexer.** Call 63 (`cspec`, `sysx.c`) takes the
  sub-function from the high byte of the call number, like XENIX's own multiplexer
  (call 0x28): 0 `shutup`, 1 `locking`, 2 to 6 `nosys`, 7 `rdchk`, 8 `stkgrow`.
  These are XENIX's numbers - 1 locking, 2 to 6 the semaphore calls (left out), 7
  rdchk, 8 the stack growth.
- **`shutdn`.** `shutup()` does what a 1988 description of XENIX's `shutdn()`
  says, in the same order: it sets `Hogproc` to its own process, writes a clean
  superblock for every mounted file system, calls `update()`, and takes a changed
  root superblock from the caller (for `fsck`). `Hogproc` is an internal name, not
  V7's; `sched()` and `swtch()` (`slp.c`) run no one else while it is set. The C
  library's stub is called `shutdn`, XENIX's name.
- **The clean flag.** The superblock has `s_clean` right after `s_fname` and
  `s_fpack`, `S_CLEAN` 0106 (0x46) - XENIX's place and value. `smount()` refuses a
  file system that was not closed cleanly with `EUCLEAN`; a writable mount clears
  the flag, `umount` sets it. `EUCLEAN` is 35 and `EDEADLOCK` 36, XENIX's numbers.
- **Record locking.** `rdwr()` and `creat()` check the locks (`ip->i_locklist`,
  `locked()`), `closef()` releases them (`unlckf()`); `sys/locking.h` has the
  `LK_*` flags of XENIX's `locking()`.
- **`rdchk`** asks the driver through the ioctl `FIORDCHK`, XENIX's name for it.
- **The superblock's totals.** `alloc.c` keeps `s_tfree` and `s_tinode`; V7 did
  not ("remainder not maintained by this version of the system" stood right after
  `s_time` in V7's `filsys.h`; MUTOS's has it after `s_tinode`). System III and
  XENIX keep them too.
- **The C library** has `locking`, `rdchk`, `shutdn`, `defopen`/`defread`
  (`deflt.o`) and `chkstk` (stack growth through `stkgrow`) - XENIX's interface.

Which XENIX: one of the V7 time. Its system calls are V7's (XENIX 3.0 was based
on System III), and its executable format is the old x.out (0x140); by May 1984
the x.out of Altos's XENIX compiler was already the 0x206 format. `Hogproc` and the clean superblock
logic are internal and cannot have come from a manual; the dead code (the 68000
magic, `reloc()`) points to an inherited source base rather than to a
reimplementation from documents. No name or comment in the sources mentions
XENIX or Microsoft - as `unix` became `mutos`, names were removed throughout.

### Robotron's additions

- MS-DOS programs (`#ifdef MSDOS` in `sys1.c`, `nami.c`, `subr.c`, `rdwri.c`,
  `sig.c`): an `MZ` file is loaded with a PSP, vectors 22h to 24h are set, one DOS
  process at a time (`ms_proc`).
- `LOAD86`: an Intel OMF-86 file (`LHEADR` record) started by the superuser is
  loaded by `sched()`, and MUTOS then shuts down through `shutup()` ("load .86 file
  and shut down").
- The drivers of the A7100 and A7150 (AMX, ASP, K5170, IFSS and others), the clock
  ("ROM-BIOS int 8 (old) / int ff (new) because of floppy"), `Bigswap`, `Stand`,
  the time zone as variables (`Timezone`, `Dstflag`).
- Not V7 and of unknown origin: a second memory management path (`#ifdef MMU`:
  `mmuchk`, `mmuset`, `mmupget`, `mmupcop`; `core()` calls `estabur()`, the name of
  V7's PDP-11 routine), the inode cache by last use (`LRUI`), `bpurge()`
  (`B_PURGE`), `tasktime()`, `timecan()`, the growing process table
  (`Nproc`/`Nproca`).
- The shutdown types in the owner's `sysx.c` (`MONITOR`, `REBOOT`, `POWEROFF`,
  `haltcpu(type)`) are the owner's own addition, not MUTOS code; they are in
  `tests/mutos_as/kernel_opt/sysx.s` too, which was compiled from his tree.

A bug of the original kernel, found on the way: `closef()` calls a block device's
`d_close` twice at its last close (once in the `IFBLK` branch after `bpurge()`, once
after it) and passes `minor(dev)` where `openi()` and `smount()` pass `dev`.

## The commands

The Research V7 sources (`usr/src/cmd/*.c`, the same as `v7/` here), compiled with
`cc -O`, linked with the original `crt0.o` and `libc.a`, and stripped:

| Command | Result |
|---|---|
| `size`, `strip`, `nm`, `tsort`, `ranlib` | byte for byte the MUTOS 1700 binaries |
| `ar` | 10 bytes of text more in the original - a slightly changed V7 source |
| `ed` | 30 bytes of text more in the original - a slightly changed V7 source |
| `make` | not tried (several sources and a yacc grammar) |

The compiler was `mutos_cc -H` (the original's behaviour); `size` was built a second
time with the emulated original chain (`tests/realbin/cctrace.py --run`, a root
with `mutos/mutos_include/usr/include/`): its text and data are the binary's, only
the symbol table is missing in the original. In `libc.a`, `ecvt.o` and `atof.o` are
V7's `ecvt.c` and V7's `atof.c` with MUTOS's changes, compiled with `cc -O -c`
(`tests/mutos_cc/libc_recon/`).

Other traces of who built them: `cpp` is Reiser's V7 `cpp` with the SCCS
identifications `cpp.c 1.6 12/12/86` and `yylex.c 1.3 12/12/86` (V7's has none)
and `mutos` as its one predefined name; `make` reports "VERSION 2.58 14 MARCH
1979", V7's; `em` is the QMC editor; `libc.a` has a time zone table with MESZ and
its `__.SYMDEF` is dated 1989-01-31.

So the commands are not XENIX binaries: whoever made MUTOS 1700 had the sources,
changed some of them, and compiled them with the MUTOS compiler. Shipping binaries
only was what every UNIX vendor did; the kernel came as source because the system
is generated on the machine (section 9 of the manual).

## The compiler and its run-time conventions

`c0` is V7's `c0` (its functions in V7's order, few local changes), `c1` is V7's
`c1` with code tables for the 8086, `c2` is V7's `c2` rewritten for the 8086, `cpp`
is V7's; `as` has no V7 counterpart (a yacc grammar; `docs/C0_PORT_PLAN.md`,
`docs/C1_PORT_PLAN.md`, `src/mutos_as/README.md`). The programs it makes follow
XENIX-86's conventions, compared here with those measured for SCO XENIX 2.1.3 on
the 8086:

| | MUTOS 1700 (`crt0.o`, `libc.a`) | SCO XENIX 2.1.3 (8086) |
|---|---|---|
| text 0x00 | `jmp 0x80` (the code starts at 0x80) | `jmp 0x80` |
| text 0x02 | the system call gate (`Iscadr` = CS:0002) | the system call gate |
| text 0x04 | the stack growth (`Isgadr` = CS:0004) | the stack growth (`mov ax,0828h`) |
| further slots | `jmp $` (0x06 to 0x10) | `jmp $` (0x08 to 0x12) |
| call number | AX | AX |
| arguments | BX, CX, SI, DI | BX, CX, SI, DI |
| error | carry flag, AX the error number | carry flag, AX the error number |
| extended calls | AX = (sub-function << 8) \| 63 | AX = (sub-function << 8) \| 0x28 |

The two differ in the multiplexer's number (System III gives 63 to `ulimit`, so a
System III-based XENIX had to use another; whether the V7-based XENIX used 63 is
not known) and in the gate: MUTOS's files have `jmp $` at 0x02 and 0x04, which
the kernel must replace at load time (not traced; `ucodech()` in `getxfile()` is
the likely place). `c1` calls `chkstk` for large frames, which grows the stack
through the gate at 0x04 - the compiler was made for these conventions.

Who retargeted V7's compiler to the 8086 is open. Either it is XENIX-86's early
compiler, taken over and maintained by Robotron (an Altos release note of 1984
calls it the "a.out C compiler", which made small-model programs only, 64K of
code and 64K of data - MUTOS 1700's limits), or a GDR retargeting of V7's compiler
to these conventions (the manuals of `as` and `adb` are the TH Ilmenau's). A
development system of an early XENIX-86 (Altos 8600 or 586, Intel System 86, XENIX
2.x) would decide it: if its `cc` compiles V7's `size.c` into MUTOS's `size`, it
is the same compiler.

## Not Venix/86

Venix/86 enters the kernel with `INT F1h`, the call number in BX, the first
argument in AX and the error in CX; its compiler, according to Warner Losh, came
from MIT, whose 8086 compilers were PCC back ends. MUTOS 1700 has no `int` in its stubs, the number in AX, the first
argument in BX, V7's compiler, and the x.out format, which Venix does not use.
Nothing of Venix/86 was found.

## Open points

- The kernel files not seen yet - the one with `locking()`, `locked()` and
  `unlckf()`, `text.c`, `trap.c`, `mch.s` - for further XENIX-internal names.
- The origin of the `#ifdef MMU` path, of `LRUI` and of `bpurge()`.
- Where the kernel puts the gates into a program's first bytes.
- An early XENIX-86 development system, to compare the compilers.

## Sources

- Robotron, MUTOS 1700 manuals: [Anwendungsbeschreibung](https://www.tiffe.de/Robotron/MUTOS1700/MUTOS.pdf) (11/87),
  [Debugger adb](https://www.tiffe.de/Robotron/MUTOS1700/Debugger_adb.pdf) (11/87),
  [Anleitung für den Systemverantwortlichen](https://www.tiffe.de/Robotron/MMS16/MUTOS1700/mutos_sys.pdf) (3/89);
  the manual of `as` in this repository.
- G. Fischer, M. Clausz, [Unix in East Germany (GDR)](https://www.tuhs.org/Usenet/comp.unix.wizards/1990-June/037427.html),
  comp.unix.wizards, June 1990.
- Computerwoche: [the interview with H. Grützbach](https://www.computerwoche.de/article/2746090/das-unix-eldorado-liegt-in-der-ddr-nicht-hier.html)
  (23 March 1990) and [the report from the ZfT EAW](https://www.computerwoche.de/article/2754016/unix-bietet-der-ddr-dv-die-chance-zu-einem-neuanfang.html) (1990).
- Research V7: [unix-history-repo, branch Research-V7](https://github.com/dspinellis/unix-history-repo/tree/Research-V7).
- XENIX: [`file(1)`'s magic for XENIX](https://cgit.freebsd.org/src/plain/contrib/file/magic/Magdir/xenix);
  FreeBSD's [XENIX system calls](https://socsvn.freebsd.org/socsvn/mirror/FreeBSD/stable/5/sys/i386/ibcs2/syscalls.xenix)
  and [their dispatcher](https://reviews.freebsd.org/rGb811e070b4d3860da4b181476cd0c9400e945138?diff=1);
  the [iBCS error map](https://sources.debian.org/src/ibcs/971113-3/Doc/Error.map);
  Linux's [`sysv_fs.h`](https://tomoyo.sourceforge.net/cgi-bin/lxr/source/include/linux/sysv_fs.h) (the XENIX superblock);
  J. Elliott IV, [on `shutdn()`](https://www.tuhs.org/Usenet/comp.unix.wizards/1988-November/020158.html), comp.unix.wizards, November 1988;
  [`FIORDCHK`](https://www.tuhs.org/Usenet/comp.unix.xenix/1990-January/001721.html), comp.unix.xenix, January 1990;
  Altos, [XENIX C Compiler (x.out Format) 1.1a, release notes](https://ftp.mirrorservice.org/sites/www.bitsavers.org/pdf/altos/586_986/690-14768-002_Release_Notes_C_Compiler_x.out_Format_1.1a_May1984.pdf), May 1984;
  [xenix86-devsys, `ABI.md`](https://github.com/AlexanderAkilovTech/xenix86-devsys/blob/main/ABI.md) (SCO XENIX 2.1.3 on the 8086).
- Venix/86: W. Losh, [Venix/86 Emulation](https://docs.google.com/presentation/d/1aAxBk6ODGA28H32cH1GNghGJ4O-fSyam5faNFWVSrdI/htmlpresent)
  ([FOSDEM 2022](https://archive.fosdem.org/2022/schedule/event/venix/));
  TUHS, [History of non-Bell C compilers?](https://www.tuhs.org/pipermail/tuhs/2024-March/029502.html), March 2024,
  and [the MIT compilers' PCC back ends](https://minnie.tuhs.org/mailman3/hyperkitty/list/tuhs@tuhs.org/message/UPQSJSCSJI4YST3NKTIOE2IG6R75WVCD) in the same thread.
