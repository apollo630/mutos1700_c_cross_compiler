# `mutos/mutos_bin/` — the original MUTOS 1700 binaries

The real compiler, assembler and linker and the tools around them,
brought from MUTOS 1700 hardware, stored as base64 text like every other
binary reference in this repo - `<name>.golden.base64.txt`, decoded with
`base64 -d`. They are reference data of the same kind as the `*.o.golden`
files (`CLAUDE.md`'s Golden Master Integrity rule): never regenerate,
re-encode or alter them (the other originals beside them:
[`../README.md`](../README.md)).

| Binary | Magic | Text | Data | BSS | Symbols | Notes |
|---|---|---|---|---|---|---|
| `as` | 0411 | 26944 | 27564 | 2220 | - | the assembler |
| `c0` | 0411 | 23168 | 2878 | 13900 | - | compiler pass 1 |
| `c1` | 0411 | 32768 | 17166 | 1476 | - | compiler pass 2 - v7's `c1` ported to the 8086 |
| `c2` | 0411 | 17792 | 1476 | 2908 | - | the optimizer (`cc -O`) - v7's `c2` rewritten for the 8086 |
| `cc` | 0407 | 8026 | 894 | 2776 | - | the driver |
| `cpp` | 0411 | 14080 | 2770 | 40166 | 3204 | the preprocessor - the only one with symbols (267 entries) |
| `ld` | 0411 | 12480 | 952 | 36382 | - | the linker |
| `make` | 0411 | 16192 | 3288 | 6430 | - | `make` |
| `ar` | 0407 | 8930 | 1934 | 1870 | - | the archiver |
| `ranlib` | 0407 | 6794 | 424 | 9688 | - | an archive's `__.SYMDEF` |
| `nm` | 0407 | 6840 | 354 | 1270 | - | prints symbol tables |
| `size` | 0407 | 4530 | 282 | 1206 | - | segment sizes |
| `strip` | 0407 | 4588 | 398 | 1208 | - | removes symbols and relocation |
| `tsort` | 0407 | 7022 | 604 | 1206 | - | topological sort, for `lorder` |
| `ed` | 0407 | 11522 | 234 | 4886 | - | the editor |
| `em` | 0411 | 27136 | 2106 | 10966 | - | the extended editor, no v7 source |

Sizes in bytes, from each file's `a.out` header (`src/h/mutos_aout.h`);
all have relocation stripped (flag 1), and each file is exactly header,
text, data (and `cpp`'s symbols). 0411 is separate instruction and data
space: the text in one 64K segment, data, BSS and stack in another.

`lorder.golden.base64.txt` is no binary: `lorder` is a 400-byte shell
script (`nm -g`, `sed`, `sort`, `join`), kept here as base64 text like
the rest.

`tests/realbin/` runs every one of them under an 8086 emulator - the
oracle the ports are checked against: the real `cpp`, `c0`, `c1` and `as`
reproduce the project's goldens there (see its `README.md`); `c2` gives the
optimized kernel sources of `tests/mutos_as/kernel_opt/` from the `11_kernel`
goldens; `cc` runs with `fork`/`exece`/`wait` faked by the emulator, traced
by `tests/realbin/cctrace.py`, which also runs the whole original chain.
`c1`'s code tables, read from its data segment, are in
`tests/realbin/c1_tables.txt`. Every binary is ported: `c0`, `c1`, `c2` and
the driver `cc` in `src/mutos_cc/`, `cpp`, `ld`, `as`, `make`, `ar`,
`ranlib`, `nm`, `size`, `strip`, `tsort`, `ed` and `em` in
`src/mutos_<name>/`, and the script `lorder` is `src/mutos_lorder/`. v7's
sources of the tools are in `v7/` (`em` has none); the manual pages in
`../mutos_man/`.

Not present, but referred to by the original `cc`: `c0f`, `c1f`, `asf`
(its `-f` passes), and in `/lib` `mcrt0.o`, `crt2.o`, `crt20.o`,
`libf.a`, `lib2.a`.
