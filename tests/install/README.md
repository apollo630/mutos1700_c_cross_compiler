# `tests/install/` — `make install` and `make uninstall`

`make install` (`scripts/install.sh`; `docs/TOOLCHAIN_PLAN.md`, decision 17)
puts the toolchain where it stays when the build tree is gone: the thirteen
commands `mutos_cc` .. `mutos_em` in `$(BINDIR)`, the MUTOS root in
`$(ROOTDIR)` - the passes `cpp`, `c0`, `c1`, `c2` as programs in its `lib/`,
its `bin/` links to the commands, `tmp` a link to `/tmp` -, the manual pages
of `man/` in `$(MANDIR)/manN/`. The commands and passes are built again for
it, in a temporary copy of `src/`, with `$(ROOTDIR)` as the root they have
compiled in (`src/h/mutos_root.h`); the build tree's own tools and
`mutos_root/` stay as they are.

| File | What it is |
|---|---|
| `check_install.py` | The check, part of `make test` (most of its time the second build of the tools): `install.sh install` into a temporary prefix, staged with `DESTDIR` and moved into place as a package would be. The files - the commands alone in `bin/`, the root's links under the build tree's root's names, the passes as programs, `crt0.o`, `libc.a` with its `__.SYMDEF` time, the corrected copy with its time, the headers file for file, `tmp` -> `/tmp`, nothing else -, the pages with the string `Mr` set to the installed root; no installed file naming the build tree's root or the staging directory, and every tool that looks up the root naming the installed one; the installed tools, run with `MUTOS_ROOT` unset, giving the bytes the build tree's give: `cc` without a switch, with `-O`, `-H`, `-O -1`, a library made by `ar` and `ranlib` and linked from the installed root's `usr/lib/` with `-lx`, `make` running `cc` through the root's `bin/`, `lorder`, `nm`, `size`, `strip`, `ed`; `install.sh uninstall`, which leaves the library in `usr/lib/` and the directories above it, and a second one, which removes the root once the library is gone. |

Running it by hand, after `make`:

```sh
python3 tests/install/check_install.py
```

Installing for real:

```sh
make
sudo make install                    # /usr/local
make install PREFIX=$HOME/.local     # or a prefix of one's own
make uninstall PREFIX=$HOME/.local   # with the same variables
```
