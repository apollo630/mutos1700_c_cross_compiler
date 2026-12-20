# `mutos/` — the original MUTOS 1700 files

**Historical files from the German Democratic Republic (GDR), of the VEB Kombinat
Robotron, provided exclusively for archival, scientific and educational purposes.
They are not licensed by this project; if a holder of rights in them objects, they
will be removed immediately - please open an issue in the repository
([`NOTICE.md`](../NOTICE.md), section 3).** The one exception in this directory is
`mutos_include/sys/h/v30ide.h`, the project owner's own code (`NOTICE.md`,
section 1).

Every file in this directory comes from MUTOS 1700 itself. It
is reference data under `CLAUDE.md`'s Golden Master Integrity rule
(Workflow Guideline 2): never regenerate, re-encode, reformat or
otherwise alter it - a file that is wrong is replaced from the hardware,
not edited.

| Directory | What |
|---|---|
| [`mutos_bin/`](mutos_bin/README.md) | the binaries, as base64 text (`<name>.golden.base64.txt`): the toolchain `as`, `c0`, `c1`, `c2`, `cc`, `cpp`, `ld`; `make`, `ar`, `ranlib`, `nm`, `size`, `strip`, `tsort` and the shell script `lorder`; the editors `ed`, `em`. Headers and provenance in its `README.md`. |
| `mutos_include/usr/include/` | the header files C programs include (`stdio.h`, `a.out.h`, `ar.h`, ...), with `sys/` and `local/` |
| `mutos_include/sys/h/` | the kernel's header files; `tests/mutos_cpp/h/` is a copy of them, file for file |
| `mutos_man/` | manual pages (German): `as`, `cc`, `ld`, `make`, `ar`, `ranlib`, `lorder`, `tsort`, `nm`, `size`, `strip`, `ed` (section 1), `a.out`, `ar`, `types`, `filsys` (section 5) |

## The headers

`usr/include/` (26 files, `local/uparm.h`, and 46 in `sys/`) is what C
programs include; `sys/h/` (43) is the kernel's. The two `sys` directories
agree but for `k5170.h` (`sys/h/`'s has comments and a `HLT8` more) and the
files only `usr/include/sys/` has (`kbd.h`, `times.h`, `mch.awk`, `mch.sed`)
or only `sys/h/` (`v30ide.h`). They show what the project had derived from
the binaries: `a.out.h` is the 16-byte header of eight words and the 12-byte
`nlist` with `n_name[8]` (`src/h/mutos_aout.h`), its `FORMAT` is `"%04x"`
(v7: `"%06o"`) with a new `FWIDTH`; `sys/dir.h` has `DIRSIZ` 14; `ar.h` is
v7's (`ARMAG` 0177545, `long` `ar_date` and `ar_size`). `sys/h/a.out.h` (and
`usr/include/sys/a.out.h`) is not that header but the x.out one, of which
`v7/ld/a.out.h` is a copy.

The header copies beside v7's sources in `v7/` are partly v7's own, not
MUTOS's: `a.out.h` (in `make/`, `nm/`, `ranlib/`, `size/`, `strip/`: the
octal `FORMAT`), `types.h` (in `make/`, `ar/`: `label_t[6]`, MUTOS
`label_t[16]`), `errno.h` (MUTOS adds `EUCLEAN` 35), `setjmp.h`
(`jmp_buf[3]`, MUTOS `jmp_buf[3+15]`), `sgtty.h` (MUTOS has delays and the
screen size in `sgttyb`); `ctype.h` differs in white space only, the others
are identical. A port follows the binary, so where a v7 tool prints with
`FORMAT` the MUTOS one prints hexadecimal.

## The headers and the MUTOS root

`make` copies `mutos_include/usr/include/` as it is into the MUTOS root's
`usr/include/` (`scripts/mutos_root.sh`; `docs/TOOLCHAIN_PLAN.md`,
decisions 2 and 3), where the tools look up `/usr/include` - so a source
that includes `<stdio.h>` compiles against the original headers. A file
is rewritten there only when it differs; edit nothing in the root, it is
rebuilt from here. The kernel's `sys/h/` is not copied.

## The manual pages against the binaries

The pages say in places what the binaries do not do. `as.1.d` documents `-L`
and `-W` only (`docs/MUTOS1700_Assembler_as.pdf` also `-D`, `-T`; the binary
none of the four, AS-01) and names `/lib/as`, `/lib/asf`, where the original
`cc` runs `/bin/as`, `/bin/asf`. `ld.1.d` documents `-s`, `-u`, `-l`, `-x`,
`-X`, `-n` (a message, then as `-i`), `-i`, `-o`, `-e`, `-O`, `-D` - no `-r`,
no `-d`, which the binary refuses. `cc.1.d` has no `-a`, `-K`, `-2`, `-20`,
and names `/usr/c/` for `-B`/`-t`, where the binary has `/usr/src/cmd/c/`.
`make.1.d` - `=` macros and two-suffix rules only, each command line in a
shell of its own, the options `-f`, `-i`, `-k`, `-n`, `-t`, `-r`, `-s` -
gives the default suffix list `.out .o .c .e .r .f .y .l .s`, v7's manual's;
the binary has v7's built-in `.out .o .c .f .e .r .y .yr .ye .l .s`, and its
built-in rules and macros are v7's `builtin[]` (`v7/make/files.c`, the branch
for other machines than the VAX: `AS=as -`), all 67 strings.

## Reading the manual pages

The pages `<name>.<section>.d` are in a terminal format: `ESC G` and
`ESC H` around highlighted text, `ESC 9` and `ESC 8` around subscripts,
and overstrikes with backspace - umlauts as letter, backspace, `"`
(`a`, BS, `"` is `ä`), `ß` as `p`, BS, `8`, underlining as `_`, BS,
letter. To read one as plain text (umlauts as `ae`, `oe`, `ue`):

```sh
sed -e 's/\x1b[GH89]//g' -e 's/p\x088/ss/g' \
    -e 's/\([aouAOU]\)\x08"/\1e/g' -e 's/.\x08//g' mutos/mutos_man/ld.1.d
```
