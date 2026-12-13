# `tests/mutos_cc/libc_recon/` — `libc.a`'s `atof.o` and `ecvt.o` from their C sources

Two members of the real MUTOS 1700 `libc.a` (`tests/mutos1700_libc/`) are
compiled C, and their sources are known: they are v7's. `mutos_cc -O -c`
makes each of them byte for byte, through the whole chain - `cpp`, `c0`,
`c1`, `c2` and `as -gC` (so no `L` symbols in the object). Found on
2026-12-13; until then the two were listed as waiting for a source written
from their disassembly (`STATUS.md`, open items 6 and 7;
`tests/mutos_as/libc_recon/README.md`).

| File | Source | The member |
|---|---|---|
| `ecvt.c` | v7's `ecvt.c`, unchanged (the same as `v7/libc/gen/ecvt.c`) | `ecvt.o`: `ecvt()`, `fcvt()` and the static `cvt()` |
| `atof.c` | v7's `atof.c` (`v7/libc/gen/atof.c`) with MUTOS's changes, below | `atof.o`: `__fltu3`, `_atof`, `_fltrd` |

`v7/libc/gen/` holds the two files of the V7 distribution's
`usr/src/libc/gen/` as they are (the Research-V7 tree, as kept in the Unix
History Repository); `diff v7/libc/gen/atof.c atof.c` shows what MUTOS
changed.

## What MUTOS changed in `atof.c`

Found by comparing the disassembly of v7's `atof.c`, compiled with `cc -O
-c`, with the member's: the code of `atof()` differs in two places, and the
member has two functions more. Written so, the source compiles to the
member byte for byte:

- `exp = exp + eexp;` is `exp += eexp;` (one `add` into memory, not three
  instructions);
- `exp >>= 1; if (exp==0) break;` is `if ((exp >>= 1) == 0) break;` (the
  branch on the flags of the shift, no `cmp`);
- `_fltu3()`, an empty function at the start of the object. Only its name is
  used: `stacks.o` - the floating-point stack, which every program that
  computes in floating point links - refers to `__fltu3`, so that such a link
  takes `atof.o`, and with it its `fltrd()`. `fkatof.o`, later in the
  archive, defines `_atof` and `_fltrd` too, as stubs (they write `atof:` or
  `fltrd:` and call `__fperr`), for the programs that do not compute in
  floating point. `__fltu2` does the same for `fltpr.o`, `printf`'s floating
  conversion;
- `fltrd()`, after `atof()`: `doscan.o`'s `_innum()` calls it with its
  pointer into the arguments, the number's text and a flag, and it stores
  `atof()`'s value through the pointer - as a double where the flag is not
  0, else as a float.

The comments in `atof.c` are the project's; the compiler drops them.

## What the check covers

`tests/mutos_cc/check_driver.py` (in `make test`) runs `mutos_cc -O -c x.c`
on each source in the original mode, as the goldens were made, and compares
the object with the member (`tests/mutos1700_libc/atof.o.base64.txt`,
`ecvt.o.base64.txt`): every
byte, the relocation and the symbol table included; the exit status 0 and
nothing written. Beyond the construct corpus, that covers floating constants
in a whole object - `atof.o`'s `big` (2\*\*56), its zeros (`bc a2 31 00`,
`tests/mutos_as/libc_recon/README.md`) and `ecvt.o`'s inexact `.03` - and
their addresses taken with `lea ax,<label>`, `c2`'s output of compiled
library code, and `as -gC`.

The corrected mode gives the same two objects (measured 2026-12-13) - none of
its corrections meets them; that is not checked here (a correction could
change them, and `tests/rules/check_accounting.py` would account for it).

These files are not part of the corpus compiled on the hardware (the
numbered directories); `Makefile` and `gen_mutos.sh`, which take every
`*.c`, would compile them there too - harmless, and the same objects.
