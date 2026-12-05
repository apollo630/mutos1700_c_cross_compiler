# Milestone 8 — `make install` and the manual pages

Part of the development log; the index of all parts is [`docs/DEVLOG.md`](../DEVLOG.md). The plan's section 8 (decided 2026-12-05): installing the toolchain, and what the manual pages that follow bring to it.

---

## `make install` (2026-12-05)

The owner asked to go on with `make install` and to take the manual pages of
the next step into account. Three questions were his, each with a
recommendation, and he took all three: the passes stay in the installed
root's `lib/` (as `/lib/c0` on MUTOS; `mutos_cc(1)` describes them), the
root's `tmp` is a link to `/tmp`, and the original German pages are not
installed. The rest followed from the decisions already taken.

**The root compiled in.** Decision 2 has the tools find the root through a
default compiled in at build time - the build tree's `mutos_root/`. An
installed tool needs the installed root there, so `scripts/install.sh`
builds the commands and passes a second time with `ROOTDIR` as
`MUTOS_ROOT_DEFAULT`. Weighed against it: wrappers in `BINDIR` that set
`MUTOS_ROOT` (the programs in the root would still name the build tree, which
may be gone, as their fallback - wrong as soon as anything runs them
directly), and a root found relative to the program at run time (Linux's
`/proc/self/exe`, a change of decision 2, and still a second build, since the
tree's and the installation's relative paths differ). The second build runs in
a temporary copy of `src/`: the sub-Makefiles build in place, and a copy's
build products are as new as its sources, so each directory is cleaned first
(`distclean` for `mutos_as`, whose `clean` keeps its programs). Only the
programs are built, not the test helpers. The tree's own tools and
`mutos_root/`, which `make test` tests, are not touched: the script writes
nothing into the tree (under `sudo` it leaves no file there owned by root). Of the 17 programs, 11 name the root
(`cc`, `cpp`, `as`, `ld`, `ar`, `ranlib`, `make`, `strip`, `ed`, `em`, and
`lorder`'s script); `c0`, `c1`, `c2`, `nm`, `size` and `tsort` never look
it up.

**`make -n install`.** A recipe that names `$(MAKE)`, or has a `+`, runs
under `-n` too - that is how a recursive make shows what it would do. For an
install that would install. So the line has neither: `MAKE` reaches the
script through a variable (`INSTALL_ENV`), which GNU make does not count as
a reference. The script's makes then do not share the calling make's
jobserver; it strips `--jobserver-auth` from `MAKEFLAGS`, so they take its
`-j` and its variables (`CC=...`) and start jobservers of their own instead
of warning. The fifteen "jobserver unavailable" warnings `make -j all` prints
are older and not the install's: `$(SUBMAKE)` names `$(MAKE)` through a
variable the same way.

**The libraries' times.** `ld` reads an archive's `__.SYMDEF` only if the
file is not newer than the table; the installed `lib/libc.a` gets the time of
its table (1989-01-31 20:41:17 UTC), as in the tree's root, and
`lib/fixed/libc.a` the time `src/libc_fixed/` gave the copy (its table's).
Every file is written as a new file and renamed over the old one, so a
program in use can be replaced.

**The pages.** Which pages are installed is the pages' own business: every
`man/*.N` goes to `MANDIR/manN/`. A page that shows the installed root - the
default of `MUTOS_ROOT`, the FILES of `cc` - cannot hold a fixed path when
`PREFIX` is a choice. Rather than generated pages (`.1.in`), a troff string:
the page defines `Mr` with the default path near its top and writes
`\*(Mr/lib/c0`; the install rewrites that one definition. The page in the
repository stays a valid page (`man ./man/mutos_cc.1` shows the default). A
page dropped or renamed later would stay behind in an installation made
before; `RETIRED_MAN` lists such pages, and both `install` and `uninstall`
remove them - the pages of the passes and `mutos_aout.h.5` will be the first.

**Uninstall** removes what the tree's install puts there, by the same lists,
and then the root's directories that are empty; a library someone put into
the root's `usr/lib/` keeps it and the directories above it. `BINDIR` and
`MANDIR/manN/` are shared with other software and stay.

**The check** (`tests/install/check_install.py`) installs once, into a
temporary prefix, staged with `DESTDIR` and then moved to the prefix - as a
package manager would unpack it. One build so covers both: that nothing
lands outside the stage's prefix, and that the moved tools, with
`MUTOS_ROOT` unset, work from the root they have compiled in. Their output
is compared with the build tree's tools' (with the tree's root), byte for
byte, so the check needs no reference of its own. Breaking the script on
purpose showed what it catches: tools built with the tree's root (the
compile still gave the same bytes, since the tree's root exists - the
library in the installed root's `usr/lib/`, which only the installed root
has, and the search of the binaries for the tree's path failed), a
directory in place of the `tmp` link, and a page whose `Mr` was not set.
