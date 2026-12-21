# `tests/rules/` — the checks of the modes and of `-1`, and the kits for the hardware

What each check requires is `docs/RULES.md`'s ("The accounting", "What a
correction computes", "What `-1` computes"); this file says what is here and
what the runs on the owner's A7100 (NEC V30 at 15 MHz, the memory with 3 or 4
wait states) showed.

## The checks

| File | In | What |
|---|---|---|
| `check_accounting.py` | `make test` | The corpus, the probes, the kernel sources of the tree and `fuzz_c.py`'s programs compiled with and without `-F`, `-H` and `-1`, the rule log on: every byte that differs lies in an applied rule's logged range; `--report` lists the bugs the code meets. |
| `check_corrected.py` | `make test`; `--realbin` in `make check-realbin` | Each active correction's triggers - `c1`'s under `tests/mutos_cc/fuzz/x86sim.py` (the original's value in the original mode, C's with `-F`, the default mode's without a switch), `ld`'s and `as`'s by how the run ends - and `fuzz_c.py --mode corrected`; with `--realbin` the triggers linked and run under `tests/realbin/mutosemu.py`, and `ld`'s against the emulated original `ld`. |
| `check_v30.py` | `make test`; `--realbin` in `make check-realbin` | Each V30 rule's triggers and generated programs of calls, shifts and products and of `fuzz_c.py`: the same values with `-1` as without; the lengths `c2` counts; in the original mode and, with fewer programs, in the corrected mode. |
| `check_kernel_mode.py` | `make test` | Five real kernel sources and `mch` through the kernel's makefile in each mode, `scripts/kcmp.py -t -l` accounting for every difference by the rule log; also with `-1` in both builds, where the V30 rules account for nothing. |
| `check_v30report.py` | `make test` | Four real kernel sources (`tests/mutos_cpp/c/`) built with `-1` through the kernel's makefile (`mutos_make CFLAGS="-c -O -K1024 -1"`): 194 80186/V30 instructions (push 129, shift 36, imul 29); `scripts/v30report.py`'s sum and `--forms`, which fails on a changed report, a missing source or a log without `-1`. |
| `modes.py` | | The mode the checks expect as the default. |
| `v30kit.py`, `v30time.py`, `v30bus.py` | `--check` in `make check-realbin` | The kits for the hardware and the bus model (below); `v30time.py` and `v30bus.py` need the Python module `capstone` besides `unicorn`. |
| `hwlog_*.txt` | | The logs of the runs on the A7100, as the machine printed them, with the owner's reports. |

## The kit for the V30: `v30kit.py`

No tool on the hardware takes `-1` - the original `as` has none of the 80186
instructions -, so everything is built by the cross toolchain and the kit
carries linked programs. `tests/rules/v30kit.py [--out DIR] [--tar FILE]
[--mhz F]` (by default `v30kit/`, ignored by git) makes:

- **`probe.v`**: 287 routines, one for each form the rules write - 23 pushes
  (`push *n.` from -128 to 127, `push #n`, `push #`address), 234 shifts (`sal`,
  `sar`, `shr` of each of AX, BX, CX, DX, SI, DI by each count from 3 to 15), 30
  products (`imul ax,*n.`, `imul ax,#n`). The driver (8086 code) calls each with
  19 edge values and with the six arithmetic flags all clear and all set, and
  prints the result, the flags the NEC manual defines for the form and how many
  other registers changed - 10,078 lines. Beside each routine its twin, the 8086
  sequence the rule replaces: the driver counts in how many of the 8,596 pairs of
  calls the result or any of the six flags differs, the undefined ones included.
  The probes are five modules: as one they would be 36,900 bytes of text, which
  the original `ld` cannot link (LD-07).
- **A program per rule**, as 8086 code (`N.8`, `cc`) and as V30 code (`N.v`, `cc
  -1`; the `O` ones with `-O`): `pushO` (900 pushes of a constant, 190 lines),
  `shift` and `shiftO` (221 shifts by a constant, 3,375 lines), `imul` and `imulO`
  (316 products, 4,750 lines).
- **Timing programs** `bpush`, `bshift`, `bimul` (`.8` and `.v`): a loop of the
  rule's instructions, which prints a sum (compared) and the seconds `time()`
  measured; the turns are set so that the 8086 code takes 40 seconds by the NEC
  manual's clocks at 15 MHz without wait states.
- **`v30check.sh`** for the hardware's `sh` (`sh v30check.sh >log 2>&1`): runs
  everything, the timing programs under `time`, and compares the output with
  `expect/` by `cmp` (without `-s`, so that the reason is in the log - `expect/`
  must arrive with its files).

What a program must print is computed in Python - for the probes from the
forms' definitions, for the programs from the sources' arithmetic on 16 bits -,
not by the compiler under test, and every program prints exactly that under
`tests/realbin/mutosemu.py`. Checked besides: `mutos_as` without `-1` refuses
each module of the probes; each `N.v` has its rule's instructions and each `N.8`
none; every 80186/V30 instruction in the kit's programs and in the 13 kernel
sources of the tree (`cc -O -S -1`: 321 pushes, 59 shifts, 210 products) is a
probed form. A disagreement writes no kit; two builds give the same kit byte for
byte. `scripts/v30report.py --forms` checks the same for every source of a whole
kernel build (`V30_LINE` and `PROBED` are there).

## The timing kit: `v30time.py`

Each form of `-1` and the 8086 code it replaces, timed alone.
`tests/rules/v30time.py [--out DIR] [--tar FILE]` makes it (by default
`v30time/`, flat, no subdirectory); `--analyze LOG` turns the machine's log
into clocks. It calibrates the clock by the bus units and `aam`, not by a
shift: a shift takes longer on this V30 than the manual says, and a
calibration by `sal ax,*15.` would give 13.2 MHz for the 15 MHz clock.

- **The method.** A measurement runs a block of copies of one unit in a loop,
  once with 8 copies and once with 72, each timed by `times()` in ticks of 1/20
  s; the difference is 64 copies, the loop cancelled out. The iterations are set
  by the bus model so that the run of 72 takes about 9 seconds (5 for the units of
  the clock and the bus): a tick is 0.2 to 0.33 clocks of a product, 1.3 to 1.9 of
  a loop body. 80 measurements, about 13 minutes.
- **The units.** The bus: `nop`, `inc ax` (1 byte), `mov ax,bx` (2), `mov ax,#n`
  (3), `push ax`/`pop ax` - they wait for the bus and show the wait states. The
  clock: `sal ax,cl` by 15 and by 3, `sal ax,*15.`, `sal ax,*3.`, `aam`, `mul cx` -
  they wait for the execution unit. The products: `imul ax,bx,*n.` for nine bytes
  n from -128 to 127 and eight values from 0 to /ffff, `imul ax,bx,#n` for five
  words, `mov ax,bx`/`imul cx` for the same data, `mov ax,bx`/`imul ax,*10.`
  (`#300.`) as `c1` writes it and `mov ax,bx`/`mov cx,*10.`/`imul cx` (`#300.`),
  the 8086 code it replaces. And the body of `bimul`'s inner loop as 8086 code and
  as V30 code.
- Every routine returns AX, and what it returns is computed in Python and
  compared (`vtime.exp`); the emulator serves `times()` for it (every time 0).
  Routines are numbered (`_t14a`, `_t14b`), as a symbol has eight characters; a
  comment line of the script is a command of the shell (`:`), so it holds no
  redirection.

## The bus model: `v30bus.py`

Runs one turn of a timing program under the emulator, instruction by
instruction, and counts the NEC manual's clocks with a 6-byte queue, a bus cycle
of 4 + 3 clocks for each word fetched and each data transfer, and the queue
emptied by a taken branch. `v30bus.A7100` holds the clocks measured where the
V30 differs from the manual, and `--measured` counts with them
(`docs/CPU_REFERENCE.md`, "Measured on the owner's V30").

## On the A7100

**The kit** (`hwlog_2026-11-21.txt`, and again under the kernel built with
`-1`: `hwlog_2026-11-28.txt`): every value as predicted - `probe.out`,
`probe.tw` and the sixteen program outputs byte for byte, every exit status 0.
All 287 forms compute as defined on the V30, defined flags included, and the
8,596 pairs show no difference at all: the V30 sets even the flags a form leaves
undefined as its 8086 twin does. The times, by MUTOS's `time` (user time):

| Program | 8086 code | V30 code | Gain | Manual, no wait states | Bus model, 3 wait states |
|---|---|---|---|---|---|
| `bpush` | 70.0 s | 68.2 s | 2.6% | 4.2% (40 / 38 s) | 2.2% |
| `bshift` | 64.2 s | 54.9 s | 14.5% | 12.5% (40 / 35 s) | 12.5% to 13.4% |
| `bimul` | 47.5 s | 41.3 s | 13.1% | 27.5% (38-42 / 27-31 s) | 13.3% (with the measured clocks) |

(A first run of a kit with a third of the turns gave 23.0 / 22.4 s, 21.1 / 18.0
s and 15.6 / 13.6 s - the same gains within 0.5%.) At 3.5 clocks a byte of code
the short instructions wait for the bus, so a rule gains by the bytes it saves
about as much as by the clocks; with the manual's clocks the bus model gives
five of the six times within 8% (`bpush` 7-8% slow), but `bimul.v` 1.4 s faster
than it took.

**The timing kit** (`hwlog_v4b_2026-11-21.txt`): every routine returned what
was computed. The clocks of a copy (±2 ticks, 0.1 to 0.7 clocks):

- The units that wait for the bus take 3.55 clocks a byte of code (a word per
  bus cycle of 7 clocks: 3 wait states at 15 MHz); `aam` 15.1 (the manual: 15).
- A shift of a register by n takes 10 + n clocks, by CL as by an immediate count
  (`sal ax,cl` 25.1 and 13.2 for 15 and 3, `sal ax,*15.` 25.4, `sal ax,*3.`
  13.1; the manual: 7 + n). V30-SHIFT saves the `mov cx,*n.`, not clocks of the
  shift. `mul cx` 32.6 (29-30).
- `imul r,r,imm` takes 40 clocks, 44 when the product is negative, with a byte
  as with a word (`imul ax,bx,*n.` 40.4 / 44.5, `imul ax,bx,#n` 40.6 / 44.4; the
  manual: 28-34 and 36-42) - the byte form 6 to 12 clocks slower than the
  manual, which is why `bimul.v` was slow. The one-operand `imul cx` takes what
  the manual says (42.2 / 46.5 after `mov ax,bx`; 41-47).
- As `c1` writes it (`mov ax,bx`/`imul ax,*10.`) the form takes 43.4 / 47.3,
  the 8086 code it replaces 52.3: V30-IMUL gains 8.0 clocks a product by a byte
  (15%), 3.7 by a word (7%), and 2 bytes of code and CX.
- `bimul`'s loop body: 301 clocks as 8086 code, 257 as V30 code (the bus model
  with the manual: 287-317 and 196-226). With the measured clocks the model gives
  the six timing programs as measured but `bpush` (7% above), and every unit of
  the kit within a clock but `push ax`/`pop ax` (27.2 against 26): the stack is
  where the model is least exact.

## What `-1` gains

Measured by `check_v30.py`'s generated programs (`--calls 1500 --shifts 1500
--products 1500 --fuzz 1500 --seed 2`, every value the same with `-1` as
without):

| Programs | 80186/V30 instructions | Text | V30 clocks |
|---|---|---|---|
| of calls (V30-PUSH) | 88,847 pushes of a constant | 1,311,954 to 1,181,336 bytes (10.0%) | 2.7% fewer |
| of shifts (V30-SHIFT) | 79,098 shifts by a constant | 1,823,550 to 1,659,802 bytes (9.0%) | 4.5% fewer |
| of products (all three rules) | 125,655 | 2,350,758 to 2,153,028 bytes (8.4%) | 12.5% fewer |

On kernel code: the 13 kernel C sources of the tree with `cc -O -c -1` have 321
pushes, 59 shifts and 210 products by a constant, their text 25,520 bytes
without `-1`, 25,010 with V30-PUSH, 24,888 with V30-SHIFT too, 24,574 with all
three (3.7%) - `09_amx.c` alone has 162 of the products (7,644 to 7,256 bytes).
The five kernel sources of `tests/mutos_as/kernel_nonopt/` (`amx`, `bus`,
`intr`, `lp_AC`, `sys1`) through `c2 -1` and `as -1`: 176 pushes of a constant
(114 of a byte), the text 12,296 to 12,016 bytes (2.3%).
The whole kernel: `docs/KERNEL_BUILD_V30.md` (1,310 80186/V30 instructions, the
text 2.7% smaller).
