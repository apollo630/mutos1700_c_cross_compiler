# `tests/mutos_cc/fltprobe/` — floating-point probes with real-hardware goldens

Not part of the 62-file corpus (and not counted in its N/62 figure): small
K&R programs - the four files `03_fltcmp` .. `06_fltfunc` and `p1_compare`
.. `p57_fltstk8` - whose `.s`/`.i`/`.1`/`.2` were generated on real MUTOS
1700 hardware with this directory's own `Makefile.mutos`, the same way as
every corpus category (`../README.md`, "Workflow"). They probe floating-point
shapes, and the `long` and int shapes next to them, that the corpus does not
reach. `mutos_c0` and `mutos_c1` reproduce every golden at every stage
(`p19_open3` up to the real compiler's own invalid output, at line 228);
`../run_goldens.sh` picks up every file that has a `.i.golden`, and checks
one with only a `.1.golden` from `mutos_c0` on (category 7). The logs of the
runs on the hardware are `round7.log` .. `round14.log`.

What the probes show about the original `c1`, beyond the shapes in the table
below:

- **Its floating-point stack model.** `c1` counts the floating-point stack at
  compile time, in a model of six values that is not reset between functions,
  and reports what it finds - and writes the whole `.s` all the same (`cc -S`
  keeps it; `c1` exits with status 1): "floating point stack underflow" for a
  value popped twice (`p21_fltexp`'s `f = half(d = 3.0)`, where the real
  compiler's code does pop it twice), "Floating point stack overflow; simplify
  expression" when values pile up (`p52_fltinf8`'s value comparisons). A store
  under a call depends on the call's own consumer, not on the statement's type;
  the push of a variable as a floating argument is checked, that of a sum, an
  element subscripted by a variable or a member through a pointer is not; the
  store of a compound assignment or increment reports in upper case
  ("Floating point stack underflow"). `p28_fltstk`, `p37_fltstk3`,
  `p41_fltstk4`, `p45_fltstk5`, `p49_fltstk6`, `p53_fltstk7` and `p57_fltstk8`
  were written to make it report; `../c1_errors.txt` lists every probe with
  messages and the messages themselves.
- **Wrong code of the original**, in `docs/MUTOS_ORIGINAL_BUGS.md`: a hoisted
  `+=` stored without a pop under a comparison (`x = (d += ++w + ++y) > 2.0`,
  `fstd d`, C1-05), `l <<= i`'s `jz .+16`, which with a count of 0 jumps into a
  local's store (`p38_long6`), `p19_open3`'s `d = (d * e) + u`, which has 118
  bytes of libc's `_ctype_` table where a register name belongs (the real
  `c1` asks for the register pair starting at AX; `../invalid_goldens.txt`).
- **The stack frame**: `sub sp,N` up to 98 bytes, `mov ax,N` / `call chkstk`
  from 100 (`p27_frame`, `p29_frame2`; frames are even - `docs/MUTOS_C_ABI.md`,
  section 1.9).
- **A `long` variable passed as an argument** is pushed in two words (`mov
  di,l+2` / `push di` / `mov di,l` / `push di`).
- The shapes follow v7's `c1` with its 8086 code tables: `distrib()`
  factors sums (`f(1) * 4 + f(2) * 8` is `(f(2) * 2 + f(1)) * 4`), `sreorder()`
  hoists assignment operators (of a `+` the right operand first), `acommute()`
  orders operands by degree, `unoptim()` distributes an `LTOI` over a long
  tree after `optim()`, and an `ITOL` of a negative constant becomes an
  `LCON` (`l = -300` loads both words, `l = 300` uses `cwd`).

## Why these, and not goldens alone

`libc.a` (`../../mutos1700_libc/`) contains four objects compiled from C by the
real MUTOS 1700 compiler - `atof.o`, `ecvt.o`, `gcvt.o`, `fltpr.o` - and their
code showed most floating shapes before any golden did. But `libc.a` was
compiled **with `-O`** (`atof.o` shares one `fstdp` between the two arms of an
`if`/`else`, `c2`'s cross-jumping), and it cannot show what the real compiler
does with a shape its sources do not contain. The first probes checked both:
they confirmed the shapes taken from `libc.a`, showed where `libc.a` misleads
(a floating constant's degree), and answered what the sources do not contain.

## The files

| File | What it probes | Result |
|---|---|---|
| `03_fltcmp.c` | comparisons as conditions: two doubles, a variable against a constant (exchanged by v7's `degree()` rule), a constant on the left, a float variable against a constant and against a double, an int converted, `!(a > b)`, a `while` | 95 |
| `04_fltconst.c` | int constants converted to floating (`d = 0`, `f = 4`, `e + 10`, `10 * d`, `e = -2`), the written zero, unary minus on a variable and on a written constant (folded: `.float -1.5...`) | 7 |
| `05_fltasop.c` | `atof.o`'s `10*fl + (c-'0')` (`c - '0'` computed in AX as `c + -48`), `*=` / `/=` by variables and int constants, a computed value `-` / `/` an int variable, a float target, an assignment's value compared | 33 |
| `06_fltfunc.c` | double and float parameters, double arguments (`sub sp,*8` - no decimal point), three functions returning a double, their results used | 26 |
| `p1_compare.c` | a float variable or a computed value compared with 0 (compared, never tested), a comparison as a value, `&&`, a computed value against a constant or another computed value, `1.5 < i`, `i < 1.5` (no truth test: the real `cc` rejects `!e` on a double, and `if (d)` / `while (a)` made its `c1` report "Floating point stack underflow") | 30 |
| `p2_arith.c` | `d + i`, `d - i`, `d * i`, `d / i` (no "reversed" entry points: `fldd d / itof / fsub`), computed right operands, a constant right operand of a computed value, `-(-e)`, `+=`, `-=`, `/=` by a computed value, `d *= i`, a compound assignment's value, `i *= e` | 17 (16 on MUTOS) |
| `p3_global.c` | file-scope `double`/`float` (plain, `static`, `extern`, initialized), a local `static double`, arrays, pointers, a structure member | 12 |
| `p4_const.c` | constants that are not exactly a float (`0.1`, `.03`, ...: `.double`, the MUTOS `ecvt()`'s digits), 2\*\*24 and more, `2 * 1.5` (label order), `d - 2.0`, constant call arguments | 3 |
| `p5_call.c` | an unused double result, a function returning a float, a computed argument that is not the last one, two double results in one expression, `long` and `char` to and from floating, a `register` variable converted | 12 |
| `p6_dblcon.c` | 8-byte constants (`0.1`) where the operand order depends on their degree: `d + 0.1`, `0.1 + d`, `a * 0.1` with a float, comparisons each way - degree 0, as a double variable | 9 |
| `p7_itofreg.c` | the register an int converted to floating is loaded into after a `/`, a call (AX), a negation (DI); `x + 1`, `x - 1`, `i + j` in AX (`inc ax`, `dec ax`, `add ax,j`), `i + j` in DI, `i * 3` | 62 |
| `p8_misc.c` | a `long` converted with DI free (`ltof`'s pushes through DI), `*p + 1.5` (degree 1 - as written), `i += d` and `i -= d` into an int (`add i,ax`), a double array subscripted by a variable (`mov cx,*3.` / `sal si,cl`) | 6 |
| `p9_init.c` | file-scope initializers: an int constant into a double (`.double 2.0`), `0.1` into a double and into a float (truncated: `9.99999940395355225e-02`), `-1.5`, a `static` one, and a code constant after them (`L10005`) | 6 |
| `p10_elem.c` | elements subscripted by a variable as a second operand (`1.5 + arr[i]` loads the element first - degree 2), two in one expression, compared, a float array's; arrays of 8- and 16-byte structs by a variable, `ps[i].c * qs[i].g` (the left loaded first, not spilled) | 21 |
| `p11_itof2.c` | ints computed in DI (a shift, a difference, `0 - i`) or AX (a quotient, a product by a constant after a `/`) converted; `i += f()` / `i -= f()` | 109 |
| `p12_init2.c` | an int constant into a float, a negated int, a negated inexact constant into a float, a `static float`, `0.3` into a float (truncated) | 7 (6 on MUTOS) |
| `p13_open.c` | an int converted after a conversion and after an element (DI), a difference and a shift for AX, `x + 0` for AX (the `+ 0` dropped), `j /= e` (`mov cx,ax`), a floating zero added and subtracted (kept) | 41 (42 on MUTOS) |
| `p14_axint.c` | no floating point: a value in AX plus a constant stored (`x / y + 3`, `f() + 1`, `x * y - 1`), an int `+ 0` / `- 0` in DI, `a[i] * b[j]` (spilled: `push di` / `pop cx` / `imul cx`) and `a[i] & b[j]` (the address pushed: `pop bx` / `and di,(bx)`) of int arrays, `x /= f()`, `y %= f()` | 129 |
| `p15_fltinf.c` | `(d * d) + arr[i] + i` (the element first by its degree, then i in AX - after d * d), a shift by 3 and a right shift converted in AX, a call's result then an element | 45 |
| `p16_open2.c` | an int converted after `*p` (DI) and after an assignment (AX, its `*`), a remainder converted (`mov ax,dx`), `-0.0` (written as 0.0), `(int) 2.5` and `i = 2.5` (`flds` / `ftoi`), `d += c` with a char (the char first, `faddd d`), an `unsigned` converted (`sub di,di` / `ltof`) | 79 |
| `p17_elem2.c` | no floating point: `return a[i] * b[j]` and `s = ps[i].c * qs[i].d` (the offset decides, not the context), `+`, `-`, `\| byte-exact | 84 |
| `p18_fltop3.c` | `d += e * 2` (computed first), `f += i` into a float, `(d * e) + (i % j)` (the remainder first, `mov ax,dx`), `(long) 3.75`, a negated zero as an initializer | 27 |
| `p19_open3.c` | `long` with int-class variables (`l + i` and `i + l` - the int widened first, `l > i` and `l == i` - swapped, in DX:AX, `l += i`, `l = u` - `sub di,di`), `&` / `\| byte-exact to line 228, then refused on purpose | 111 |
| `p20_fltlv.c` | a double struct member (target, operand, through a pointer, `+=` - `lea ax,(di)` / `\| byte-exact | 128 |
| `p21_fltexp.c` | `d = e = 2.5` (`fstd e` / `fstdp d`), `d++`, `++d`, `e = d--` (`fdup`), `d + c`, `c * 2.5`, `(double) (i + j)`, `(double) (i * j) + 0.5`, `d = -i` (`neg di`), `e = l + 1` (the sum, then `ltof`), `(unsigned) d` (`ftol`, the low word), `x ? d : e`, `(i = 2, d - 40000.0)`, `half(d = 3.0)` (the value popped twice - the real `c1`'s two messages) | 60 (the real program: a stack underflow) |
| `p22_long2.c` | no floating point: `l - i`, `i - l`, `l + 1`, `l - 2`, `l ^ 7`, `l -= i`, `l *= i` (`almul`), `l / i`, `l % i`, `x = 40000`, `l < 0L`, `l >= 0L`, `x = l > 0L`, `i < l`, `l > 2`, `l > 0` (no `tst`), `if (l)`, `!l`, `u < l`, `l > m`, `l == m`, `-100000`, `~l`, `l << 2` (`sal si,*1` / `rcl di,*1`), `l >> 1`, `x ? l : m`, `x = (int) (l - 5)`, `(long) u`, `l & m` | 83 |
| `p23_elem3.c` | no floating point: `ps[i].c > b[j]` (`cmp *4.(bx),di`), `a[i] > ps[i].c`, `x * b[j]` (the element in AX, `imul x`), `x - *p`, `5 - b[j]`, `g - b[j]` (a file-scope `g`), `b[j + 1]` of a local array, `a[i] + b[j + 1]`, two elements compared as values (the right term first, pushed) and under `&&` (`or di,di`) | 136 |
| `p24_fltinf2.c` | inferred: `e = ++d`, `e = --d`, `x ? 1.5 : 2.5`, `(i > j) ? e : d`, `-i * e`, `q->y -= e`, `q->x /= e`, `x = q->y * 4.0`, `q->x > e`, `a[i] < q->y`, `a[i] + q->x * s.y`, `d + i * j`, `d * (i + 1)`; refused: `(x ? d : e) * 2.0`, `q->x += d * e`, `a[i + 1]` of doubles, `d = q->k`, `*pick(a, 1) = 2.5`, `f++` on a float | 174 |
| `p25_long3.c` | no floating point; inferred: `l \|\| j`, `l ? 2 : 50`, `l++`, `++l`, `l--`, `m = l = 5`, `l * 3` | byte-exact | 153 |
| `p26_elem4.c` | no floating point; inferred: `x * *ip`, `*ip * j`, `if (b[i])`, `b[j] != 0`, `x = b[j] > 0`, `b[j] > 5` under `&&`, `if (ps[i].c)`, `ps[i].c > 2`, `b[i] * b[j] + b[j - 1]`, `g * b[j]`, `b[j] - g`, `(b[i] + 1) * b[j]`, `b[3] = b[j] + b[0]`, `b[j] / b[i]`, `b[j] % b[i]`; refused: three comparisons of two elements summed, `b[i] += b[j]`, `b[j] -= x`, `b[0] *= b[i]`, `*ip += 2`, `ps[i].c += x` | 238 |
| `p27_frame.c` | no floating point: eight functions with frames of 82, 90, 100, 110, 120, 124, 126 and 127 bytes (`char buf[N]`): `sub sp,*82.`/`*90.`, from 100 `mov ax,*N.` / `call chkstk` (127 rounded: `#128.`); `main()`'s sum of eight calls (each right call pushed: `push ax` / ... / `pop bx` / `add ax,bx`) | 24 |
| `p28_fltstk.c` | NOT a program to run: `half(d = 3.0)` (p21's double pop) on purpose, to see the real `c1`'s floating-stack model go on: never reset (not between functions), the argument push, an unused result and a returned double's store into `fac` unchecked, `fmul`/`fadd`/`fcmp` below the bottom upper case; `x = half(d = 3.0)` stored with `fstd` (right code) | - (the real program: a stack underflow) |
| `p29_frame2.c` | no floating point: frames of 92, 94, 96 and 98 bytes - all `sub sp,*N.` | 50 |
| `p30_fltstk2.c` | written NOT to run: an assignment passed as a floating argument after a floating statement in an int statement, after an int use of a double, under a floating sum, a comparison as a condition and as a value, `return half(d = 3.0)` in a double function, two such arguments - `fstd` everywhere (the call's value used: right code, no message) | 9 |
| `p31_long4.c` | no floating point: `l -= 1`, `--l`, `l += 300`, `m = -l`, `l && m`, `l << 5`, `l >> 7`, `l * 7`, `m * i` (the long pushed first), `l ? x : 7`, `x = l++` (`mov di,l+2` / `inc l+2` - the low word as an int), `l += 70000` (through DI:SI), `l << i` (`mov cx,i` / `or cx,cx` / `jz .+8` / ... / `loop .-4`), `x = !l`, `10 - (int) (l - 35)` (`mov di,*10.` first) | 140 |
| `p32_elem5.c` | no floating point: `if (!b[i])`, `x = !b[j]`, `b[j] ? 3 : 9`, `if (a[i][j])`, `(b[i] - x) * b[j]`, `~b[i] * b[j]`, `(b[j] + 3) / b[i]`, `(b[3] & 7) % b[4]`, `b[i] += 7`, `ps[i].d ^= x`, `p->b += x`, `a[i][j] += x`, `(x > 2) * 2 + (x < 9) * 4 + (x == 5) + x` (each comparison into SI after the left term), `... * 2 + ... * 2 + x`, `x = f(1) + g(2)`, `... + h(3)`, `*ip += x` (`push ip` / ... / `pop bx` / `add (bx),di`), `b[3] ^= b[i]` (`xor *-50.(bp),di`), `x = x + f(1) + g(2)` (the calls first, `add ax,x`), `b[j] / b[i] + b[j] % b[i]` (the remainder first, `push dx`) | 284 |
| `p33_fltinf3.c` | `++f`, `--f`, `f--`, `(x ? d : e) + 1.5`, `((i > j) ? d : e) * f`, `q->y /= 2.0`, `q->x -= d * e`, `q->x /= d + e`, `a[i + 1] += 1.0`, `a[i + 2] = a[j] * 2.0`, `d = q->k * 2.0`, `*pick(a, i) = d + e`, `e = f++` (`fdup`), `d = ++f` (`fstsp f` / `flds f`), `e = (q->x += d)` (`fldd d` first, `fstd` through the popped address), `e = ++d * 2.0` (the increment first, then `flds 2.0` / `fmuld d`) | 82 |
| `p34_long5.c` | no floating point: `x = ++l` (`add *-6.(bp),*1.` / `adc *-8.(bp),*0`, then the low word), `x = --l`, `x = l--`, `l += -5` (`mov si,*-5.` / `mov di,*-1.`), `l -= -3`, `l = l >> i`, `m = i * m`, `l *= 3`, `l = -i` (`mov ax,i` / `neg ax` / `cwd`), `l = l + m * 2`, `l = l * m`, `l <<= 3` and `l >>= 2` (`mov cx,*N.` / ... / `loop .-4`, stored high word first), `l /= m` (`aldiv`), `x = (int) (l * 2)` (`mov x,ax`), `l = l - m - 1`, `l = 100000 - l` | 248 |
| `p35_elem6.c` | no floating point: `*ip -= y`, `*ip \| byte-exact | 856 |
| `p36_fltinf4.c` | `e = (q->x *= 2.0)`, `e = (q->x *= d + e)`, `e = (a[i] += d)` (`fldd d` first), `e = (a[i] *= 2.0)`, `e = f--`, `d = --f`, `e = ++d + 1.5`, `e = 10.0 - --d`, `e = ++d / 4.0`, `e = ++d * ++e`, `e = ++f * 2.0`, `e = (d += 1.0) * 2.0` (`d += 1.0` first, `fstdp d`), `e = -(++d)`, `e = d * (e = 2.0)`, `e = (d = 2.0) * 3.0`, `e = (q->y -= d)` and `e = (q->y /= d)` (`push ax` / `fldd` / `fldd d` / `fsub` / `pop ax` / `fstd`), `e = d++ * 2.0` (`fdup`, then `fmuls 2.0`), `x = ++d > 2.0` and `if (++d > 2.0)` (`flds 2.0` / `fldd d` / `fcmp`) | 133 |
| `p37_fltstk3.c` | NOT a program to run: an assignment passed as a floating argument of a call nested as an argument (`fstdp`), of two calls in a sum (`fstd`), of an int function (its value stored: `fstd`; unused: `fstdp`), two of them as arguments of an unused call (`fstdp`), one of two with the value stored (`fstdp`, the constant's push checked), the call's value returned from an int function (`fstd`) and stored into a float (`fstdp`) | - (the real program: a stack underflow) |
| `p38_long6.c` | no floating point: `l <<= 1` (`sal *-6.(bp),*1` / `rcl *-8.(bp),*1` / `mov di,*-8.(bp)` / `mov si,*-6.(bp)`), `l <<= i` and `l >>= i` (`jz .+16`), `l += 5L` (`add` / `adc ...,*0`), `l -= 70000`, `l /= i`, `l %= m`, `l %= 7`, `l *= m`, `x = (int) (l / m)`, `x = (int) (l % 7)`, `l = (l + m) - 3`, `l = (l - m) + 70000`, `l = l * m - 1`, `l = l / m + l`, `l = 5L - l` and `l = 5 - l` (`mov ax,*5.` / `cwd`), `l = -5L - l`, `l = m + -i`, `l = m - -i`, `l = (l - m) + 3` (the 3 pushed first), `l = l * m * 2` (the 2 pushed, then the first product's DX:AX), `l <<= 0` (no code) | 525 |
| `p39_elem7.c` | no floating point: `x = c % d + c % y`, `x = f(1) - c / d`, `x = c / d - f(1)`, `x = c % d - c / d`, `x = f(1) - c % d`, `x = f(1) + c * d`, `x = f(1) + b[i]`, `x = (y > 2) + (x <= 3) * 4`, `x = (y > 2) + (5 < x)`, `x = (y < 2) + (y > 1) * 2 + (x == 3)`, `x = g(2) * 3 + f(1)`, `x = c % d + f(1)`, `x = f(2) * f(3) * 2` (`sal ax,*1`), `x = x - f(1)` (the call pushed), `x = f(1) - x` (`sub ax,x`), `x = c * f(1) + d`, `x = (y > 2) + (x < y)` (`mov si,y` / `cmp x,si`), `x = f(1) & b[i]` (`and ax,(bx)`), `x = c * d + c * y`, `x = c * d - f(1)`, `x = f(1) + c * 3`, `x = (y > 2) - (x < 3)` (`sub di,si`), `x = f(1) + g(2) - f(3)`, `x = f(1) \| byte-exact | 1141 |
| `p40_fltinf5.c` | `e = (d -= 0.5) * 2.0`, `e = 3.0 - (d += 1.0)`, `e = (d += e * 2.0) * 3.0`, `e = (d += i) * 2.0`, `e = (s.x += 1.0) * 2.0`, `e = (f -= 0.5) * 2.0`, `x = (d += 1.0) > 2.0`, `if ((d -= 1.0) < 1.0)`, `x = 1.0 < (d += 1.0)`, `if (--d < 1.0)`, `x = ++f > 2.0` (`flds 2.0` first), `e = (d += 2.0) + (e -= 1.0)` (`e -= 1.0` first), `e = (d *= 2.0) * 3.0` and `e = (d /= 2.0) + 1.0` (not hoisted), `e = (q->y -= 0.5)`, `e = (q->y /= 2.0)`, `e = (q->x += d * e)` (`fmuld` / `mov ax,q` / `mov bx,ax` / `lea ax,(bx)` / ... / `faddd`), `e = (q->y -= d * e)`, `e = (q->x /= d + e)`, `e = (q->x *= d * e)` (through AX into BX), `e = (a[i] += 1.5)`, `e = (a[i] -= 0.5)`, `e = (a[i] /= 2.0)`, `e = d-- * 2.0`, `e = f++ * 2.0`, `e = d++ + e--` | 143 |
| `p41_fltstk4.c` | NOT a program to run: the floating-stack model one below the bottom from the start (`half(d = 3.0);`), then a variable (checked), a sum (not checked) and an int converted pushed as arguments, a call nested in an int conversion (`fstd`), a call nested in an unused call and two of them (`fstdp`), a call's value multiplied, negated and compared (`fstd`), a constant argument of an unused call (checked) | - (the real program: a stack underflow) |
| `p42_long7.c` | no floating point: `l >>= 1` (`sar *-8.(bp),*1` / `rcr *-6.(bp),*1` / `mov di,*-8.(bp)` / `mov si,*-6.(bp)`), `l >>= 0` (no code), `l = -300` (`mov si,#-300.` / `mov di,*-1.` - an LCON to v7's `optim()`), `l >>= i`, `l <<= i`, `l += 5L`, `l -= 5L`, `l += 300L`, `l -= 300`, `5L - l`, `5 - l`, `300 - l`, `-5L - l`, `(l - m) + 3`, `(l + m) + 300`, `l * m + 3`, `l / m + 7`, `l * m * 2`, `l * m * 3`, `l / m * 2`, `(l * m) / 3`, `(l * m) % 5`, `l * m + l`, `x = (int) ((l - m) + 3)` (`mov di,*-6.(bp)` / `sub di,*-10.(bp)` / `add di,*3.`), `l = (l + m) * 2` (`mov ax,*2.` / `cwd` / `push ax` / `push dx` / [the sum] / `push si` / `push di` / `call lmul`), `x = (int) (l * m * 2)` (`mov *-16.(bp),ax`) | 9554 |
| `p43_elem8.c` | no floating point: a call, quotient, remainder or product shifted in AX/DX (by CL too), `5 - f(1)`, `x - c / d`, `x - c % d`, `c * 3 - f(1)`, `b[i] - f(1)`, `f(1) - b[i]`, `c * d - x`, `c / d - x`, `c % d - x` (`sub dx,*-16.(bp)` / `mov *-16.(bp),dx`), differences of comparisons, `\| byte-exact | 1100 |
| `p44_fltinf6.c` | three hoists in a `+` chain, a hoist next to a variable, a product of two hoists times a constant, a hoisted sum under a `-`, `d -= (e += 1.0) + 2.0`, a returned sum of two hoists, two hoisted floats compared, `q->y += d * e` and other pointer targets after a `*`, `e = (a[i] += d * e)`, a hoist inside a hoisted `+=`, `e = (d += ++w + ++y) * 2.0` (`++w`, then `++y`, then `fldd w` / `faddd y` / `faddd d` / `fstdp d` - the hoisted `+=`'s right operand reordered as a node) | 120 |
| `p45_fltstk5.c` | NOT a program to run: the floating-stack model one below the bottom from the start, then a float variable pushed (checked, as a double), an element subscripted by a variable and a member through a pointer (NOT checked - a `*` node, not a NAME), a negation, a conversion, a product and a call's value multiplied (not checked), a variable and a sum as two arguments | - (the real program: a stack underflow) |
| `p46_long8.c` | no floating point: `l = -5L`, `l = -1` (two words), `lsub(-300L, 7L)` (`mov di,#-300.` / `push di` / `mov di,*-1.` / `push di`), `return -5L;`, `(int) (l - m)`, `(int) (l + m) + 3`, `r + (int) (l - m)`, `(int) ((l + m) - i)`, `(int) (i + (l - m))` (the difference first: `mov di,l` / `sub di,m` / `add di,i`), `(int) (l + m + l)`, `(int) (l - (m - l))` (`mov di,l` / `mov si,m` / `sub si,l` / `sub di,si`), `(l - m) * 3`, `(l + m) / 3`, `(l - m) % 7`, `(int) (l / m * 2)`, `(int) ((l * m) % 9)`, `(l + i) * 3`, `(int) ((l + m) * 3)`, `(int) (l & m)` and `(int) (l \| byte-exact | 1682 |
| `p47_elem9.c` | no floating point: `y / (c % d + s)` (`add dx,s` / `push dx`), `y / f(1)`, `y % f(2)`, `y / (c / d)`, `b[i] / (c / d - s)`, `y % (f(1) - s)`, `y % (c - s)` (`mov di,c` / `sub di,s` / `push di` / `mov di,y` / `mov ax,di` / `cwd` / `pop cx` / `idiv cx`), `y % (c * d - s)` (`sub ax,s` / `push ax`), `c % d + x` and `c % d + 3` (`add dx,...`), `f(1) * 2 + c % d`, `f(1) * 3 - c / d`, `c * d + f(1) * 2`, `f(1) * 3 - x`, `x - f(1) * 3` (the product pushed), `f(2) * 4 - f(1)`, `f(1) % c`, `x * (c / d)`, `f(1) - (x < y)` (`mov di,ax` / [the comparison into SI] / `sub di,si`), `y % (c * d)` (pushed from AX), `c % d - b[i]` (the address pushed: `sub dx,(bx)`), `c * 3 + f(1) * 5` (the call's product moved into DI), `f(1) * 2 + f(2) * 3` (the left product pushed first) | 563 |
| `p48_fltinf7.c` | `d += ++w + ++y;` as a statement (`++y` first), `e = (d -= ++w + ++y) * 2.0`, `e = (d += ++w + ++y + 1.0) * 2.0`, `e = (d += (w += 1.0) + ++y) * 3.0`, `e = (d += --w + --y) + 1.0` (`--y` first: the `+=` reached by `reorder()`), `x = (d += ++w + ++y) > 2.0` (`fstd d` - stored WITHOUT a pop), `e = (q->x += ++w + 1.0)`, `e = (a[i] += ++w + 1.0)`, `e = (d *= ++w + 1.0) * 2.0`, `e = (++w + ++y) * (++d + 1.0)`, `e = (d += ++w * ++y) * 2.0` and `e = (d += ++w - ++y) * 2.0` (left to right) | 737 |
| `p49_fltstk6.c` | NOT a program to run: the floating-stack model one below the bottom from the start, then a file-scope double, a constant-indexed element of a file-scope array, a local struct's member and a local static pushed as arguments (checked - NAMEs), `*p`, `p[1]` and a float element (not checked - `*` nodes), a member and an element as two arguments | - (the real program: a stack underflow) |
| `p50_long9.c` | no floating point: `(int) (i - (l - m))`, `(int) (5 - (l - m))` (the left word or constant into DI first, the difference into SI), `(int) (l - (m + i))` (`mov di,l` / `mov si,i` / `add si,m` / `sub di,si` - i first), `(int) (l - (m - n) - i)`, `(int) ((l + m) - (l - n))`, `(int) (l ^ m)`, `(int) ((l & m) + i)`, `(int) (i + (l \| byte-exact | 1870 |
| `p51_elem10.c` | no floating point: `a - (c - d)`, `a - (c + 7)`, `5 - (c + d)`, `a - (c < d)`, `a - (c > 2) * 4`, `f(1) - (c + d)`, `(c < d) - (a - s)`, `(a + c) - (d - s)` (the left one into DI first, the right one into SI), `c % d + 1`, `c % d - 1` (`inc dx`, `dec dx`), `c % d + b[i]`, `c / d - b[i]`, `c / d + b[i]` (the address pushed), `y / (c + d)`, `y % (c << 1)`, `b[i] / (c - d)`, `y / (-c)`, `(c + d) % (a - s)` (pushed), `x - f(1) * 2`, `f(1) * 3 + f(2) * 2`, `f(1) * 4 + f(2) * 8` (`distrib()`: [f(1)] / `push ax` / [f(2)] / `sal ax,*1` / `pop bx` / `add ax,bx` / `sal ax,*1` twice), `c * 5 + f(1)`, `c * d + f(1) * 4`, `x - c * d` (`mov di,x` / `mov ax,c` / `imul d` / `sub di,ax`), `c % d - (a - s)` (`mov di,dx` first), `c % d * 3`, `c % d + c % s`, `f(1) * 3 - f(2) * 2`, `a - (c - d) * 2` (`sal si,*1`), `f(1) / (c - d)` (the divisor pushed: `pop cx` / `idiv cx`), `c % d & b[i]` (`and dx,(bx)`), `c % d \| byte-exact | 434 |
| `p52_fltinf8.c` | `e = (d += ++w * ++y) + 1.0`, `e = (d += ++w - ++y) + 1.0`, `e = (d += ++w + ++y) - 1.0`, `e = 1.0 + (d += ++w + ++y)`, `e = (d += --w + --y + 1.0) + 2.0`, `e = (d += ++w + ++y) + (v -= 1.0)`, `x = (d += ++w + 1.0) > 2.0`, `x = (d -= ++w + ++y) < 0.0`, `x = 2.0 < (d += ++w + ++y)`, `x = (d += ++w + ++y) == (v += 1.0)`, `x = (d += w + y) > 2.0`, `x = (d += a[i] * e) > 2.0` (`fstd d` - the value left on the stack), `if ((d += ++w + ++y) > 2.0)` (`fstdp d`), `e = (d += ++w + ++y) / 2.0`, `e = (d *= ++w + ++y) + 1.0`, `e = -(d += ++w + ++y)` (hoisted, left to right) - and the twenty-two overflow messages its six leftovers caused | 711 |
| `p53_fltstk7.c` | NOT a program to run: the floating-stack model one below the bottom from the start, then `x = (d += ++w + ++y) > 2.0;` - its `fstd d` leftover counted (the model back at the bottom: `fcmp` and everything after it silent), the hoisted increments' stores reported in UPPER case | - (compiler messages; under `x86sim.py` 5: f2's leftover absorbs f1's double pop) |
| `p54_long10.c` | no floating point; inferred: `(int) (l + (m + i))`, `(int) ((m + i) - l)`, `(int) (i - (m + i))`, `(int) (l & i)`, `(int) (l \| i))`, `x = (int) (l ^ (m + i))` | byte-exact | 915 |
| `p55_elem11.c` | no floating point; inferred: `y - c * 3`, `5 - c * d`, `f(1) - c * d` (the left one into DI first?), `c * d - (a - s)`, `c / d - (a - s)`, `c / d - (a + 7)`, `c % d - (s - 7)` (`mov di,ax`, `mov di,dx` first?), `a - (c + d) * 4`, `f(1) - (c - d) * 2`, `5 - (c + d) * 2` (shifted in SI?), `f(1) % (c + d)`, `f(1) / (c * d)`, `f(1) % (c - 3)`, `(c * d) / (a - s)`, `(c / d) % (a - s)`, `(c % d) / (a - 8)` (the divisor pushed first, `mov ax,ax`, `mov ax,dx`?), `f(1) * 2 + f(2) * 4 + f(3) * 8`, `f(1) + f(2) * 2 + f(3) * 4`, `f(1) * 8 + f(2) * 2`, `f(1) * 2 + f(2) * 2`, `f(1) * 4 + f(2) * 8 + x`, `f(1) * 4 - f(2) * 8` (`distrib()`?), `c / d \| b[i]`, `c % d ^ b[i]`, `c / d ^ b[i]` (the address pushed?); refused: `x = c % d * 4 + f(1)` | byte-exact | 705 |
| `p56_fltinf9.c` | inferred: `x = (d += e) > 2.0`, `x = (d -= e) < 0.0`, `x = (d += *p) > 2.0`, `x = (d += w) > (v += y)` (a leaf: `fstdp`?), `x = !((d += ++w + 1.0) > 2.0)`, `x = ((d += w + y) > 2.0) ? 3 : 4`, `x = (d += w + y) > 2.0 && x`, `while ((d += w + y) < 30.0)` (a branch: `fstdp`?), `x = -(d += w + y) < 0.0`, `e = -(++d)`, `e = -(d -= w * y)`, `e = -(d += 1.0) * 2.0`, `e = -(--d) + w` (hoisted from the negation?), `x = (d += i) > 2.0`, `x = x + ((d += w * y) > 2.0)`, `e = (d -= e * 2.0) < 0.0` (`fstd`? - three leftovers, below the model's top) | 179 |
| `p57_fltstk8.c` | NOT a program to run: the floating-stack model one below the bottom, then the stores of `d += 1.0;`, `d++;`, `--d;`, `e *= 2.0;`, `q->x += 1.0;` (upper case?) against `d = 1.0;` and `e = d++;` (lower case?), a hoisted `+=` popped under an `if`; then seven value-comparisons up to the top (six), `e = d++;` (`fdup` checked at the top?) and `e = half(d) + 1.0;` (the argument and the call's value?) | - (compiler messages expected) |


"Result" is what `main()` returns under C semantics (the host C compiler's
value). The real compiler's `i *= e` is `i * (int)e`, not `(int)(i * e)` - v7's
`build()` converts the right-hand side of a compound assignment to the
target's type first (`p2_arith.1.golden`: `FTOI`, then `ASTIMES(INT)`) - so
`p2_arith`'s golden returns 16 - and `p13_open`'s `j /= e` gives 42 on
MUTOS for the same reason (its golden: `FTOI`, `ASDIV(INT)`); `p12_init2`'s
golden returns 6, its floats truncated. Every golden (but those of `p54` .. `p57`) runs
under `../fuzz/x86sim.py` and returns these values - `p19_open3`'s up to
its invalid statement (the first 223 lines, completed with `r = r + (int)
d`, return 104), and `p21_fltexp`'s with its doubly popped store (line
250, `fstdp`) made the `fstd` it should be (as written, `x86sim.py` stops
there: "'fstdp' with an empty floating-point stack"); `p28_fltstk`,
`p37_fltstk3`, `p41_fltstk4`, `p45_fltstk5`, `p49_fltstk6` and `p53_fltstk7` are not meant to run (`p53` runs all the same - f2's leftover absorbs f1's double pop, 5), and `p30_fltstk2`,
written not to, turned out right code (9); `mutos_c1`'s output is
byte-identical to them. (`p38_long6`'s `l <<= i` with `jz .+16` runs
because its count is never 0: with a count of 0 the jump lands inside a
local's three-byte store, which `x86sim.py` refuses to run. `p48_fltinf7`'s
`fstd d` leaves a value on the simulated stack that nothing pops - it runs
all the same, and so do `p52_fltinf8`'s six.)
The "What it probes" column keeps each file's question as it was asked
("inferred" and "refused" there name the state of an earlier compiler; every
file is reproduced byte for byte).

## Generating the goldens

The real compiler's answer for a new probe is also available without the
hardware, from the emulated binaries in `../../realbin/`. On MUTOS 1700, from
inside this directory:

```
make -f Makefile.mutos round14 2>&1 | tee round14.log
```

(a round's target, or plain `make -f Makefile.mutos` for every file), then
bring the `.s`, `.i`, `.1` and `.2` files back to this directory on the
modern host - all four kinds - and run `make goldens` in `..` (it packages
every category's, this directory's included). A probe meant to make `cc -S`
print messages exits with status 1 (`make` goes on: its recipe starts with
`-`); its `.s` is written all the same - bring back the messages (the log)
with the files. Should a file not compile on MUTOS, make the others by name
(`make -f Makefile.mutos p55_elem11.s p55_elem11.1`) and bring back the
failing one's messages instead. Should `make` itself run out of memory on
the larger `Makefile.mutos` (the corpus's one makefile of 62 did, see
`../README.md`), the commands are the ones `round13.log` shows - `cc -S
p54_long10.c`, then `/lib/cpp -P p54_long10.c > p54_long10.i; /lib/c0
p54_long10.i p54_long10.1 p54_long10.2` - for each file.

## The real assembler on `p19_open3.s`

On real hardware `as -o p19.o p19_open3.s` prints `***ERROR*** syntax error,
line 229` four times and `***ERROR*** syntax error, line 231` twice, then
`p19_open3.s: 3 errors.`, exits with status 2 and leaves a `p19.o` of 0 bytes
(`p19_as.log`, the terminal transcript - copied from the screen, since a run
redirected with `> p19_as.log 2>&1` left the file empty). The real compiler's
invalid lines are invalid for the real assembler too, so no MUTOS 1700 binary
can have contained this code. `mutos_as` does the same in the original mode;
in the corrected mode it leaves no object (AS-17).
