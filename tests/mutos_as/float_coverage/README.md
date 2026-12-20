# `tests/mutos_as/float_coverage/` — the real assembler's floating constants

Eight hand-written assembler sources (not reconstructed from a real object,
unlike `../libc_recon/`), each assembled on real MUTOS 1700 hardware; their
objects are the goldens that pin down how the original `as` converts a
`.float` or `.double` text. The sources stay as they were assembled on the
hardware (`CLAUDE.md`, Workflow Guideline 2), so the comments of three of
them still name the former development log, DEVLOG.md, which is in the git
history only. `mutos_as` reproduces all eight byte for byte, in
the top-level `make test` (`../run_goldens.sh` in this directory), and so
does `fltmodel.py` (below), which reads every golden here.

| File | What it pins |
|---|---|
| `fltaddr.s` | `lea <reg>,<label>` and `call` addressing a `.float` constant, in a whole object |
| `fltmulti.s` | two `.float` constants, a `.text`/`.data` switch with even padding, chained runtime calls |
| `fltzero.s` | `.float 0.00000000000000000e+00`, the compiler's spelling of zero |
| `fltdbl.s` | `.double`, a value needing more than 24 mantissa bits (`1 + 2**-32`) |
| `fltopen.s` | `.float 0.0`, a negative zero, a zero `.double`, `.float 0.1` |
| `fltmode.s` | four `.double` constants that separate the rounding modes, an exact 18-digit `.float`, `.double 0.1`, a negative zero `.double`, zeros with decimal exponent 0, +4 and -25 |
| `fltmul.s` | five constants whose bytes depend on how `dmul` forms its product, zeros with decimal exponent 0 (one digit, a `.double`, negated), a text `atof` gives up on (LOGHUGE), a negative nonzero `.float` |
| `fltovf.s` | results outside the format's exponent range (above the largest value, below the smallest, either sign) while every step before `ldexp` stays in range, and two controls just inside |

Why hand-written sources: the real compiled-C objects that hold floating
constants (`libc.a`'s `atof.o`, `ecvt.o`) have lost their assembler input, so
they cannot say how a given text is converted. `../libc_recon/floatdat.s`
compares isolated constants with them (`check_floatdat.sh`), but has no code
around them; `ldexp.s` has code but no `.float`. A probe whose source is known
gives ground truth the compiled objects cannot. `../float_open/fltsig.s`, an
overflow inside the conversion, has no golden: the real assembler aborts on it
(below).

## Making the goldens

Two steps, split across two machines - the same shape as every other golden
corpus here (`tests/mutos_cc/README.md`):

1. `make -f Makefile.mutos` - on real MUTOS 1700 hardware, from inside this
   directory: `fltaddr.o` ... `fltovf.o`.
2. `make goldens` - on the Linux side, after copying the `*.o` back: each
   `*.o.golden` (a verbatim copy) and `*.o.golden_base64.txt`
   (`../mk_goldenbase64.sh`), the naming of `../kernel_opt/`,
   `../kernel_nonopt/` and `../libc_recon/`.

## What the goldens show

The format (`src/mutos_as/fltconst.h`): `0.1mmm...(binary) * 2**(e-128)`,
little-endian as a whole, the excess-128 exponent in the highest byte, the
sign in the top bit of the byte below it, 23 stored mantissa bits in a float,
55 in a double; `e` = 0 is zero. `fltdbl.o`'s `00 00 80 00 00 00 00 81` is
`1 + 2**-32`: exponent byte 0x81, one mantissa bit 32 bits in.

**Zeros and truncation** (`fltzero.o`, `fltopen.o`):

| Constant | Real bytes | Reading |
|---|---|---|
| `.float 0.00000000000000000e+00` | `bc a2 31 00` | the mantissa of 5\*\*17, exponent byte 0 - the bytes of every zero compiled into `atof.o`/`ecvt.o` |
| `.float 0.0` | `00 00 20 00` | the mantissa of 5\*\*1 |
| `.float -0.00000000000000000e+00` | `bc a2 b1 00` | the same zero with the sign bit |
| `.double 0.00000000000000000e+00` | `00 00 c5 2e bc a2 31 00` | 5\*\*17 in 56 bits; its high half is the float's |
| `.float 0.10000000000000000e+00` | `cc cc 4c 7d` | 0.1 truncated to 24 bits - correct rounding gives `cd`: a `.float` is the double's high half |

**Rounding** (`fltmode.o`):

| Label | Constant | Real bytes | Reading |
|---|---|---|---|
| `M1` | `.double 1.47397409833160963e-08` | `ff ff ff ff 10 3a 7d 66` | these four leave 2 of the 64 rounding-mode combinations |
| `M2` | `.double 2.97967517326469533e-09` | `ff ff ff ff ff c2 4c 64` | |
| `M3` | `.double 1.45615926012396812e-02` | `fe ff ff ff be 93 6e 7a` | |
| `M4` | `.double 1007211910940938336` | `05 d5 52 58 5e a5 5f bc` | |
| `CF` | `.float 2.93572534179687500e+03` | `9b 7b 37 8c` | the exact value: `dmul` does not truncate |
| `D1` | `.double 0.10000000000000000e+00` | `cd cc cc cc cc cc 4c 7d` | |
| `NZ` | `.double -0.00000000000000000e+00` | `00 00 c5 2e bc a2 b1 00` | |
| `Z0` | `.float 0.00000000000000000e+17` | `ff ff ff 00` | decimal exponent 0: not the mantissa of `flexp` = 1.0 |
| `Z4` | `.float 0.0e+05` | `00 40 1c 00` | the mantissa of 5\*\*4, exponent byte 0 (the multiplication path) |
| `Z25` | `.double 0.0000000000000000000000000` | `85 14 40 61 51 59 04 00` | the mantissa of the rounded 5\*\*25 |

`dmul` and `dadd` round to nearest, ties to even; `ddiv` to nearest (its tie
rule never matters).

**The product** (`fltmul.o`):

| Label | Constant | Real bytes | Reading |
|---|---|---|---|
| `P1` | `.float 1.18059162071741130e+21` | `ff ff 7f c6` | `libc.a`'s product (the exact product: `00 00 00 c7`) |
| `P2` | `.float 1.26765060022822940e+30` | `ff ff 7f e4` | `libc.a`'s product (the exact product: `00 00 00 e5`) |
| `P3` | `.double 1.23456789012345678e+25` | `4d ea 27 82 c9 64 23 d4` | `libc.a`'s product (the exact product: `a6 ...`) |
| `P4` | `.double 1.23456789012345678e-33` | `d5 c8 7d e1 b5 20 4d 13` | `libc.a`'s product (the exact product: `cb ...`) |
| `Z54` | `.double 0.00000000000000000e-37` | `45 4e a6 40 3c 0c 27 00` | 5\*\*54 as `libc.a`'s product builds it (the exact one: `6d 4e ...`) |
| `K1` | `.float 0e0` | `ff ff ff 00` | like `Z0` with one digit instead of 18 |
| `K2` | `.double 0.00000000000000000e+17` | `00 00 00 00 ff ff ff 00` | `Z0`'s high half, low half 0 |
| `K3` | `.float -0.00000000000000000e+17` | `ff ff 7f 00` | `fneg` flips bit 7 of byte 6 |
| `LH` | `.double 1e-41` | `00 00 00 00 00 00 00 00` | LOGHUGE: `fl` = 1.0 left in `fac`, exponent byte 0 |
| `NG` | `.float -1.50000000000000000e+00` | `00 00 c0 81` | |

All five constants the product decides have `libc.a`'s: the real assembler
multiplies like `libc.a`'s `dmath.o`, whose partial-product routine takes one
term, a0\*b2, from the wrong word (b1) - L-05 of `docs/MUTOS_ORIGINAL_BUGS.md`.
The zeros with decimal exponent 0 have the same bytes whatever the digit count
(1 or 18) and whatever constant came before: the digit loop leaves a fixed `00
00 00 00 ff ff ff` in `fac` for an all-zero text - not what `libc.a`'s runtime
leaves there (-2\*\*56), so one of the real runtime's operations on zeros
differs in a way these bytes do not show. After LOGHUGE (`fl = 0`, exponent 0)
the multiplication by `flexp` = 1.0 finds a zero and keeps `fac`, which the
digit loop's last `fadd` left holding `fl` = 1.0, whose stored mantissa bits
are all 0 (for another LOGHUGE text whose last digit was accumulated, `fac`
holds that `fl`: `123456789e-50` gives `00 00 00 a0 a2 79 6b 00`).

**The range** (`fltovf.o`):

| Label | Constant | Real bytes | Reading |
|---|---|---|---|
| `E1` | `.double 1.70141183460469232e+38` | `c9 ff ff ff ff ff 7f ff` | control: 2\*\*127 in the compiler's form, in range |
| `E2` | `.double 3.0e-39` | `14 11 ff 27 1e ab 02 01` | control: just above the smallest value |
| `O1` | `.float 2.00000000000000000e+38` | `99 76 16 00` | exponent byte 256 → 0 |
| `O2` | `.float -2.00000000000000000e+38` | `99 76 96 00` | the same, negative |
| `O3` | `.double 1.0e+39` | `eb 50 e2 a4 3f 14 3c 02` | 258 → 2 |
| `O4` | `.double 1.0e+50` | `ce 24 f3 2b 76 d8 08 27` | 295 → 39 |
| `U0` | `.double 2.5e-39` | `21 c7 53 ed dc c7 59 00` | exponent byte 0 |
| `U1` | `.double 1.0e-39` | `1b 6c a9 8a 7d 39 2e ff` | -1 → 255 |
| `U2` | `.float 5.0e-40` | `7d 39 2e fe` | -2 → 254 |

`atof`'s last step is `ldexp(fl, exponent)` (10\*\*k = 5\*\*k × 2\*\*k), and
`libc.a`'s `ldexp` (`mov al,fac+7` / `sub ah,ah` / `add ax,bx` / `jo ldexp2` /
`mov fac+7,al`) adds the exponent to `fac`'s exponent byte as a 16-bit sum,
checks only for a signed 16-bit overflow and stores the low byte - so the
exponent byte wraps, and the real assembler writes the result without a
diagnostic, with the value's own mantissa (L-06). Inside `atof` nothing else
leaves the range for such texts: the digit loop stays below 2\*\*60, and a
quotient `fl / flexp` with k <= 54 has an exponent between about -125 and +60.

An overflow inside the conversion is different (`../float_open/fltsig.s`):
`flexp` = 5\*\*k overflows from k = 55 on (`flexp *= exp5` for k = 55..63, the
squaring itself from 64) - the compiler's `%.17e` text from `e-38` down, a
value that may fit. In `dmul` an overflowing exponent sum (`jo ovchk`) that
wrapped positive (an underflow) goes silently to zero, anything else through
`__ovfl` (`fperr.o`: `errno` = `ERANGE`, `kill(getpid(), 8)`); the division by
the "zero" left behind then reaches `__div0`, a second `SIGFPE`. The real
assembler prints `***ERROR*** floating point over/under flow- assembly
aborted` twice for the line, exits with status 4 and writes no object.

## The conversion model

`src/mutos_as/fltconst.c` re-enacts the real assembler's conversion - v7
`atof()` on the 56-bit double, a `.float` the double's high four bytes - and
`fltconst.h` describes it in full: `dadd` nearest-even, `ddiv` nearest, `dmul`
nearest-even of `libc.a`'s product; a zero gives what `fac` held - `flexp`'s
mantissa for a nonzero decimal exponent, the digit loop's leftover for
exponent 0 - with exponent byte 0. Every constant it covers is determined:

- **Accepted**: every text whose arithmetic stays inside the exponent range -
  every `%.17e` constant `c1` writes, from `e-37` (`e-38` when `atof` drops
  the 18th digit) up to the largest value, every zero whose `flexp` stays in
  range, and a result that only `ldexp` takes out of the range, its exponent
  byte wrapped.
- **Refused, as the real assembler refuses it** (`FLT_RANGE`): a step of the
  arithmetic that overflows - `flexp` = 5\*\*k for k >= 55 (`.float
  1.00000000000000000e-38`), or the product `fl` × `flexp` (`.double
  9.9e+54`).
- **Refused, unknown** (`FLT_UNKNOWN`): a text `atof` gives up on (LOGHUGE)
  after dropping its last digit, where `fac` holds a difference no real
  constant shows, and a text of more than 100,000 digits. `FLT_ROUNDING`
  remains only for a tie in the division, which cannot occur.

`fltmodel.py` is an independent Python version of the same model.
`fltmodel.py survivors` reads every `<name>.s` here that has a golden, takes
each constant's real bytes from the golden's data segment, and reports which
combinations reproduce all of them - 2 of 80 (the 64 rounding-mode
combinations, plus `libc.a`'s product for `dmul`) - and fails if that set
differs from the one `fltconst.c` uses, or if a golden holds a constant the
model does not cover. `fltmodel.py check <fltconst_test>` compares `fltconst.c`
(through `src/mutos_as/fltconst_test`) with the model on fixed edge cases and
seeded random texts; `fltmodel.py check --copy <fltconst_test>` does the same
for the corrected mode's conversion (`fltconst_test -F`: the runtime of the
corrected copy of `libc.a`, whose `dmul` rounds the exact product - the rules
L-05 of `c1` and `as`, `docs/RULES.md`) against the model with that product
(`FIXED`). All three run in `make test`. A new golden dropped in here narrows
the set automatically; `survivors` then says so, and `fltconst.c`'s
`MODES_MUL`/`MODES_ADD`/`MODES_DIV` (and `fltmodel.py`'s `EXPECTED`) get
updated to match.

## `libcatof.py` — `libc.a`'s own `atof`, run

A second oracle, made of the real toolchain's machine code instead of a
model: `libc.a`'s `atof.o` and the software floating-point runtime it calls
(`stacks.o`, `stkmath.o`, `doubles.o`, `dmath.o`, `convert.o`, ...), decoded
from `tests/mutos1700_libc/`, linked with the real `crt0.o` by `mutos_ld`, and
`_atof(text)` called under Unicorn's 8086 mode. By default `dmath.o`'s `zero`
routine is patched to clear only `fac`'s exponent byte, as the real
assembler's runtime does ("assembler zeros" - `libc.a`'s `dmul`/`ddiv` clear
the whole `fac` for a zero operand); `--libc` runs it unmodified. It
reproduces every real constant here except the all-zero texts with decimal
exponent 0, which it reports separately ("not emulated": `libc.a`'s digit loop
leaves -2\*\*56 in `fac`, the real one `ff ff ff`).

Needs the Python module `unicorn` (`pip install unicorn`) and a built
`mutos_as`/`mutos_ld`; not part of `make test` - run `make check-libcatof`
from the repository root, or directly:

```
python3 libcatof.py atof 0.1 1.26765060022822940e+30   # the bytes, double and float
python3 libcatof.py goldens [DIR ...]                  # every golden constant
python3 libcatof.py check ../../../src/mutos_as/fltconst_test 3000
python3 libcatof.py ops 2000                           # dmul/ddiv/dadd vs fltmodel.py
python3 libcatof.py ecvt ../../../src/mutos_cc/fltdec_test 3000
python3 libcatof.py fecvt ../../../src/mutos_cc/fltdec_test 3000
python3 libcatof.py copy ../../../src/mutos_as/fltconst_test 3000   # the corrected mode
```

`check` sends edge cases, seeded random texts and targeted ones (`%.17e` of
exact floats and doubles over the whole range, zeros, LOGHUGE texts, results
past both ends of the range) through `fltconst_test` and compares every
constant it accepts with the emulation. `__ovfl` and `__div0`, where the
runtime would send itself `SIGFPE`, stop the emulation: `atof` then prints
`SIGFPE` instead of bytes, and `check` requires that every text `fltconst_test`
refuses as `RANGE` raises it and that no accepted one does. A build with the
exact product instead of `libc.a`'s fails `check` (749 of 7,588 compared texts
differ), and so does one that refuses the wrapped results instead of writing
them (57 `RANGE` texts without `SIGFPE`). The linked image is checked before
use: `dmath.o`'s `zero` routine, its entry points and `pmuld`'s misplaced load
must be where the tool expects them.

`ecvt` checks the compiler side: the real `c1` writes a floating constant with
`printf("%.17e")` - `fltpr.o`'s `_pscien()` over `libc.a`'s own `ecvt.o` (v7's
`cvt()`, 18 digits) - of `libc.a`'s `atof()`, so the image also links `ecvt.o`
and `modf.o`, and the subcommand runs `_ecvt` on `_atof`'s result (the
unmodified runtime, as the compiler is an ordinary program) for C literals of
every shape, comparing text and size (`.float` when the double's low four
bytes are zero) with `c1`'s model, `src/mutos_cc/c1_fltdec.c`, through
`src/mutos_cc/fltdec_test`. That model reproduces
`tests/mutos_cc/fltprobe/p4_const.s.golden`'s texts (`0.1` ->
`1.00000000000000000e-01`, `1e30` -> `1.00000000000000005e+30`).

`fecvt` does the same for a `float` variable's initializer: v7's `c1` writes
it with `doinit()`'s `sfval = fval`, the double stored as a float (`fldd` /
`fstsp` on `libc.a`'s runtime) and printed - so the subcommand runs `fstsp`,
`flds` and `fstdp` on `_atof`'s result, then `_ecvt`, and compares with
`fltdec_test -f` (`c1_fltdec.c`'s `fdec_render_single()`). `fstsp` truncates -
it stores the double's high four bytes, which the subcommand also checks for
every literal: `fltprobe/p9_init.s.golden`'s `float gy = 0.1;` -> `.float
9.99999940395355225e-02`.

`copy` checks the corrected mode's conversion (the rules L-05 of `c1` and
`as`, `docs/RULES.md`, "The tools follow the copy"): the image linked with the
members the corrected copy of `libc.a` has (`src/libc_fixed/libc.a` - its
`dmath.o` loads `pmuld`'s partial product from the right word, `4[di]`), then
`check`'s texts through `fltconst_test -F` against that `atof()`, the copy's
`dmul` against the correctly rounded product (and `ddiv`, `dadd` against
nearest-even), and the copy's `ecvt()` against the original's on the copy's
`atof()` results. No text differs (749 of 7,588 change from the original's
bytes), and the copy's `ecvt()` gives the same digits - so `c1`'s printing of a
constant needs no rule.
