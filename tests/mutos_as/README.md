# `tests/mutos_as/` — the assembler's goldens

| Directory or file | What |
|---|---|
| `kernel_opt/`, `kernel_nonopt/` | Real MUTOS 1700 kernel sources (the compiler's optimized - `c2`'s - and non-optimized output, and hand-written assembler such as `mch.s`; see each `.s`'s header) with the real assembler's object as `<name>.o.golden` - the regression baseline (`CLAUDE.md`, Workflow Guideline 2). |
| `float_coverage/` | Hand-written `.float`/`.double` probes with real-hardware goldens; the conversion model. |
| `float_open/` | Probes the real assembler refuses: no golden, not in `make test`. |
| `libc_recon/` | Real `libc.a` objects as goldens, with sources reconstructed from their disassembly. |
| `v30_speculative/` | The 80186/V30 instructions of `-1`, cross-checked against NASM and objdump only (no original assembler has them). |
| `run_goldens.sh` | Assembles every `*.s` of a directory and compares with `<name>.o.golden` (clean / differs / error). |
| `check_switches.sh` | `-g`, `-C`, `-1` and the refusals of `-1` and of short jumps (in `make test`). |
| `assemble_cc_goldens.sh` | Every real compiler `.s` of `tests/mutos_cc/` assembles - but those listed in `tests/mutos_cc/invalid_goldens.txt` (the real compiler's own invalid output), which must be refused. |
| `mk_goldenbase64.sh`, `Makefile` | The base64 companions of goldens (`*.o.golden_base64.txt`). |

`mutos_as` gives 75 of the 76 golden objects as the original does, and the
76th (`kernel_opt/mch_insw_outsw.s`, whose golden is the real `mch.o`) with
`-1`: its `insw`/`outsw` are `.byte`s in the real source, mnemonics here.

## The kernel goldens and the `L` symbols

Every kernel golden has the compiler's `L<number>` labels in its symbol table;
none of `libc.a`'s 167 objects has one. The original `as` leaves them out
with its undocumented option `-C` (every defined, non-global symbol starting
with a capital `L`), and the original `cc` runs `as -gC` on every source: the
kernel goldens were made by `cc -S` and a plain `as` (the kernel's makefile
changed for the purpose: `CFLAGS` `-S` instead of `-c`, an `AS` step, each
object copied to `NAME.o.golden`), `libc.a`'s objects by `cc -c`. The
kernel's own makefile, run through the cross toolchain, makes all 61 kernel
objects as the goldens of `kernel_opt/` without their `L` symbols, and the
kernel linked from them is the original build's byte for byte
(`docs/KERNEL_BUILD.md`).

## Result: the real `as` has no `-L`

The manual (`docs/MUTOS1700_Assembler_as.pdf`, section 3.1) documents a
switch `-L` that would keep those labels. The real binary does not implement
it: on the hardware `as -L -o v30ide.oL v30ide.s` prints `Unknown option L
ignored.` and assembles as without it. Nor does it have the manual's `-W`,
`-D` and `-T`; it has `-e`, `-g`, `-C` and `-l` instead (AS-01).

## The `Makefile.mutos` of `kernel_opt/` and `kernel_nonopt/`

They assemble every kernel `*.s` of their directory with the real `as`,
twice - `make -f Makefile.mutos noL` (`<name>.o`) and `make -f Makefile.mutos
L` (`<name>.oL`, with `-L`) - for the question whether the kernel goldens were
assembled with `-L`. The answer above came before a run was needed, so
neither target has run in full. They use one two-suffix rule (`.s.o:`,
`.s.oL:`) instead of a rule per file: on the hardware, `make` fails with
`Make: out of memory` on a makefile of about 124 explicit recipes (a fixed
internal table, `tests/mutos_cc/README.md`).

`./Makefile` (GNU make, Linux side) turns a `<name>.o`/`<name>.oL` pair into
`<name>.o_base64.txt`/`<name>.oL_base64.txt` - named with an underscore, not
like a golden, since such files would be candidates, not confirmed goldens.
No pair was ever produced.

### `mch_insw_outsw.s` — the one exception

`kernel_opt/mch_insw_outsw.s` is left out of both lists: its name has 16
characters, more than MUTOS's `DIRSIZ`=14 allows (`CLAUDE.md`'s "Identifier
length limits"). On the hardware it would be assembled under a short alias:

```sh
# on real MUTOS 1700 hardware, inside kernel_opt/:
cp mch_insw_outsw.s mio14.s
as        -o mio14.o  mio14.s
as -L -o  mio14.oL mio14.s
# copy mio14.o / mio14.oL back to the modern host, THEN:
mv mio14.o  mch_insw_outsw.o
mv mio14.oL mch_insw_outsw.oL
```
