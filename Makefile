# Makefile - MUTOS 1700 Cross-Compiler Toolchain (top level)
#
# Builds all toolchain components in one place, per CLAUDE.md's
# "Build Requirement" workflow rule. Each component keeps its own
# build logic in its own src/mutos_<tool>/ directory (see that
# directory's own Makefile, where one exists); this Makefile just
# aggregates them so `make` from the repo root builds everything.
#
# Components:
#   mutos_ld   - linker              (src/mutos_ld/, a port of the
#                                      original ld)
#   mutos_as   - cross-assembler     (src/mutos_as/)
#   mutos_cpp  - C preprocessor      (src/mutos_cpp/, a port of the
#                                      original cpp)
#   mutos_cc   - C compiler          (src/mutos_cc/, produces the
#                                      driver mutos_cc and the passes
#                                      mutos_c0/mutos_c1/mutos_c2 - ports
#                                      of the original cc, c0, c1 and
#                                      c2; see src/mutos_cc/README.md)
#   mutos_ar   - archiver            (src/mutos_ar/, a port of the
#                                      original ar)
#   mutos_ranlib - archive indexer   (src/mutos_ranlib/, a port of the
#                                      original ranlib; it runs mutos_ar
#                                      through the MUTOS root's bin/ar)
#   mutos_make - program maintainer  (src/mutos_make/, a port of the
#                                      original make; it runs the host's
#                                      /bin/sh and the tools of the MUTOS
#                                      root's bin/)
#   mutos_nm, mutos_size, mutos_strip, mutos_tsort - the name list, segment
#                                      sizes, symbol stripper and topological
#                                      sort (src/mutos_nm/ .. src/mutos_tsort/,
#                                      ports of the original nm, size, strip
#                                      and tsort)
#   mutos_lorder - library orderer   (src/mutos_lorder/, the original lorder,
#                                      a shell script, run by the host's sh
#                                      with the root's bin/nm)
#   mutos_ed, mutos_em - the editors (src/mutos_ed/, src/mutos_em/, ports
#                                      of the original ed and of em's line
#                                      mode; the MUTOS kernel's makefile
#                                      runs both)
#   mutos_root/ - the MUTOS root     (scripts/mutos_root.sh: crt0.o,
#                                      libc.a, the passes as symbolic
#                                      links; docs/TOOLCHAIN_PLAN.md,
#                                      decisions 2 and 3)
#
# Usage:
#   make            # build everything, and make mutos_root/
#   make ld         # build just mutos_ld
#   make as         # build just mutos_as
#   make cpp        # build just mutos_cpp
#   make cc         # build just mutos_cc/mutos_c0/mutos_c1/mutos_c2
#   make ar         # build just mutos_ar
#   make ranlib     # build just mutos_ranlib
#   make make       # build just mutos_make
#   make nm         # build just mutos_nm (likewise size, strip, tsort, lorder)
#   make ed         # build just mutos_ed (likewise em)
#   make root       # make (or bring up to date) mutos_root/
#   make clean      # clean every component, remove mutos_root/
#   make test       # run every component's golden-diff test suite
#   make fuzz       # semantic fuzzing of mutos_c0/mutos_c1 (see
#                   # tests/mutos_cc/fuzz/README.md); FUZZ_ARGS passes
#                   # options, e.g. make fuzz FUZZ_ARGS="-n 2000 -s 7"
#   make check-docs # check the Markdown docs for drift (see scripts/check_docs.py),
#                   # and the rules against docs/RULES.md (scripts/check_rules.py)
#   make check-libcatof # .float/.double against libc.a's own atof, and
#                   # mutos_c1's floating-constant and float-initializer
#                   # text against libc.a's own ecvt and fstsp, run under
#                   # an 8086 emulator; then the corrected mode's
#                   # conversion (the rules L-05 of c1 and as) against
#                   # the atof of the corrected copy of libc.a (needs the
#                   # Python module "unicorn"; see
#                   # tests/mutos_as/float_coverage/libcatof.py)
#   make check-runtime # the runtime of libc.a that compiled code calls (the
#                   # long helpers, chkstk, the conversions, the floating-
#                   # point stack and its operations), every entry point
#                   # run under an 8086 emulator against Python's
#                   # arithmetic, every difference a known bug of the
#                   # original - then the same for the corrected copy
#                   # (src/libc_fixed/), every difference a bug it does
#                   # not correct; the long helpers of the kernel's
#                   # arith.a and of its copy too; the goldens linked with both run the
#                   # same, and a trigger program per correction gives
#                   # the original's and C's result with cc and cc -F;
#                   # what c1 folds (long / and %, the conversions) is
#                   # what the program computes at run time, with cc
#                   # and with cc -F (tests/libc_runtime/foldcheck.py)
#                   # (needs the Python module "unicorn"; see
#                   # tests/libc_runtime/README.md); RUNTIME_ARGS passes
#                   # options, e.g. make check-runtime RUNTIME_ARGS="-n 20000"
#   make check-realbin # the original MUTOS c0 and c1 (mutos/mutos_bin/), run under
#                   # an 8086 emulator, against every tests/mutos_cc
#                   # golden, tests/realbin/c1_tables.txt against the c1
#                   # binary, and mutos_c1, mutos_c0 and mutos_cpp (the
#                   # ports of c1, c0 and cpp) against the emulated
#                   # originals; the
#                   # original cc, traced, with the original passes
#                   # against the goldens it made; mutos_ld (the port
#                   # of ld) against the original on every compiled
#                   # golden, hand-written cases and two fuzz runs, and
#                   # its -r/-d extension (tests/mutos_ld/); mutos_cc
#                   # (the port of cc) against the original, traced, with
#                   # the original passes and with the ported ones, and a
#                   # fuzz run; mutos_c2 (the port of c2) against the
#                   # original on every .s golden, hand-written cases and
#                   # four fuzz runs; mutos_as (the port of as; its
#                   # parser's tables against the binary's, the -1 tables
#                   # against the generator) against the original on every
#                   # golden source and hand-written case, what still
#                   # differs pinned in tests/realbin/ascmp_*.txt, and
#                   # three fuzz runs; mutos_ar and mutos_ranlib (the
#                   # ports of ar and ranlib) against the original on
#                   # hand-written cases and fuzz runs, and libc.a rebuilt
#                   # from its objects; mutos_make (the port of make) against
#                   # the original on hand-written cases, the corpus
#                   # makefiles and two fuzz runs; mutos_nm, mutos_size,
#                   # mutos_strip and mutos_tsort (the ports of nm, size,
#                   # strip and tsort) and mutos_lorder (the original script
#                   # with mutos_nm) against the originals on every object
#                   # and archive of the tree with every option, hand-written
#                   # cases and fuzz runs; mutos_ed and mutos_em (the ports
#                   # of ed and em) against the originals on hand-written
#                   # scripts - the kernel makefile's among them - and fuzz
#                   # runs; the runtime of libc.a (check-runtime); the
#                   # original ld through mutos_root/ (needs the Python
#                   # module "unicorn" and, for cc's stub, a C compiler;
#                   # see tests/realbin/README.md)
#   make install    # install the toolchain (scripts/install.sh;
#                   # docs/TOOLCHAIN_PLAN.md, decision 17): the commands
#                   # mutos_cc .. mutos_em in $(BINDIR), the MUTOS root in
#                   # $(ROOTDIR) with the passes in its lib/, the manual
#                   # pages of man/ in $(MANDIR)/manN/ - the tools built
#                   # again with $(ROOTDIR) as their root; DESTDIR stages
#                   # them for a package, e.g.
#                   # make install PREFIX=$HOME/.local
#   make uninstall  # remove what "make install" installed (with the same
#                   # PREFIX, BINDIR, ROOTDIR, MANDIR and DESTDIR)
#   make install-hooks # one-time per clone: run check-docs automatically
#                       # before every commit (see .githooks/pre-commit)

CC     = cc

# The MUTOS root (docs/TOOLCHAIN_PLAN.md, decisions 2 and 3): every tool
# looks up the absolute MUTOS paths (/lib/crt0.o, /lib/c0, /usr/include)
# under $MUTOS_ROOT, by default this tree's mutos_root/ - its absolute
# path, compiled in as MUTOS_ROOT_DEFAULT (src/h/mutos_root.h). Every
# component gets the same definition: passed to the sub-Makefiles (each
# compiles with -std=c11 -Wall -Wextra -Wpedantic), which work out the
# same path when run on their own. After moving the tree:
# rebuild, or set MUTOS_ROOT.
ifneq ($(words $(CURDIR)),1)
$(error the path of the build tree must not contain blanks: $(CURDIR))
endif
MUTOS_ROOT_DEFAULT = $(CURDIR)/mutos_root
SUBMAKE = $(MAKE) MUTOS_ROOT_DEFAULT='$(MUTOS_ROOT_DEFAULT)'

# Where "make install" puts the toolchain (docs/TOOLCHAIN_PLAN.md,
# decision 17; scripts/install.sh): the commands in BINDIR, the installed
# MUTOS root - the default the installed tools have compiled in - in
# ROOTDIR, the manual pages in MANDIR/manN/. DESTDIR, empty by default,
# is put in front of all three for staging a package; the tools still
# look for ROOTDIR.
PREFIX  = /usr/local
BINDIR  = $(PREFIX)/bin
ROOTDIR = $(PREFIX)/lib/mutos_root
MANDIR  = $(PREFIX)/share/man
DESTDIR =
INSTALL_ENV = PREFIX='$(PREFIX)' BINDIR='$(BINDIR)' ROOTDIR='$(ROOTDIR)' \
              MANDIR='$(MANDIR)' DESTDIR='$(DESTDIR)' MAKE='$(MAKE)'

.PHONY: all ld as cpp cc ar ranlib make nm size strip tsort lorder ed em libc_fixed root clean test fuzz check-docs check-libcatof check-runtime check-realbin install uninstall install-hooks

all: ld as cpp cc ar ranlib make nm size strip tsort lorder ed em libc_fixed root

ld:
	$(SUBMAKE) -C src/mutos_ld

as:
	$(SUBMAKE) -C src/mutos_as

cpp:
	$(SUBMAKE) -C src/mutos_cpp

cc:
	$(SUBMAKE) -C src/mutos_cc

ar:
	$(SUBMAKE) -C src/mutos_ar

ranlib:
	$(SUBMAKE) -C src/mutos_ranlib

make:
	$(SUBMAKE) -C src/mutos_make

nm:
	$(SUBMAKE) -C src/mutos_nm

size:
	$(SUBMAKE) -C src/mutos_size

strip:
	$(SUBMAKE) -C src/mutos_strip

tsort:
	$(SUBMAKE) -C src/mutos_tsort

lorder:
	$(SUBMAKE) -C src/mutos_lorder

ed:
	$(SUBMAKE) -C src/mutos_ed

em:
	$(SUBMAKE) -C src/mutos_em

# The corrected copy of libc.a (docs/TOOLCHAIN_PLAN.md, step F3b): the
# original archive with the members of src/libc_fixed/fixed/ replaced
# (src/libc_fixed/README.md); needs mutos_as, mutos_ar and mutos_ranlib.
libc_fixed: as ar ranlib
	$(SUBMAKE) -C src/libc_fixed

# mutos_root/: crt0.o and libc.a decoded from tests/ (libc.a with its
# __.SYMDEF time), the passes and tools as symbolic links into src/ (a
# link to a tool not built yet dangles), usr/lib/, usr/include/ and tmp/.
# scripts/mutos_root.sh rewrites only what differs. Ignored by git.
root:
	@sh scripts/mutos_root.sh

# "make clean" removes mutos_root/ too - with anything put into it (its
# usr/lib/ is for the user's own libraries) - and never touches tests/ or
# mutos/mutos_bin/ (CLAUDE.md, Workflow Guidelines 2 and 5).
clean:
	$(MAKE) -C src/mutos_ld clean
	$(MAKE) -C src/mutos_as clean
	$(MAKE) -C src/libc_fixed clean
	$(MAKE) -C src/mutos_cpp clean
	$(MAKE) -C src/mutos_cc clean
	$(MAKE) -C src/mutos_ar clean
	$(MAKE) -C src/mutos_ranlib clean
	$(MAKE) -C src/mutos_make clean
	$(MAKE) -C src/mutos_nm clean
	$(MAKE) -C src/mutos_size clean
	$(MAKE) -C src/mutos_strip clean
	$(MAKE) -C src/mutos_tsort clean
	$(MAKE) -C src/mutos_lorder clean
	$(MAKE) -C src/mutos_ed clean
	$(MAKE) -C src/mutos_em clean
	rm -rf ./mutos_root

# Runs every component's own golden-diff test suite. Each suite is
# independently authoritative about what "pass" means for that
# component at its current stage of completeness (see each
# component's own STATUS.md entry) - this target just runs them all
# from one place rather than re-implementing any of their logic.
# Since step F5 of docs/TOOLCHAIN_PLAN.md (2026-12-03) the tools'
# default is the corrected mode: every check against the goldens or the
# emulated originals runs them in the original mode itself
# (MUTOS_MODE=original or -H, whatever the default), and those that test
# the default compare a run without a switch with the run of the mode
# tests/rules/modes.py names.
# mutos_as's run_goldens.sh is per-directory (it assembles every *.s
# in the current directory), so it is run once per golden subdirectory.
# libc_recon/ adds check_floatdat.sh (".float" bytes against real
# libc.a constants), float_coverage/ holds real-hardware objects from
# hand-written .float/.double sources (zeros, doubles, inexact values,
# the rounding probes fltmode.s and fltmul.s and the range probe fltovf.s
# among them), and assemble_cc_goldens.sh checks that every real
# compiler output in tests/mutos_cc assembles (no reference objects),
# and check_switches.sh the switches -1 (the seven v30_speculative
# sources assemble with it, to their recorded objects, not without it)
# and -C (the local L symbols left out).
# float_coverage/fltmodel.py (Python 3, standard library only) re-derives
# the .float/.double conversion model's unknowns from those goldens and
# checks src/mutos_as/fltconst.c against its own, independent model - and
# the corrected mode's conversion (the rule L-05, on the corrected copy of
# libc.a, whose product is exact) against the same model with that
# product.
# tests/mutos_as/float_open/ is deliberately NOT run here: it holds
# probes mutos_as still refuses - at present only fltsig.s, which the
# real "as" refuses too (see its README.md).
# tests/mutos_root/check_root.py checks mutos_root/ (its files against
# the references in tests/, libc.a's time, the links), the lookup of
# src/h/mutos_root.h, and that mutos_ld uses libc.a's __.SYMDEF without
# "out of date". tests/mutos_cc/check_driver.py runs the driver mutos_cc
# with the ported passes through mutos_root/ - "cc -S", "cc -P" against
# the goldens, "cc -O -S" (mutos_c2) against the kernel_opt sources,
# "cc -o" and "cc -O -o" on the construct corpus, and (since 2026-12-13)
# "cc -O -c" on libc_recon/'s sources against libc.a's atof.o and ecvt.o.
# tests/mutos_ar/
# check_libc.py rebuilds libc.a from its 167 objects with mutos_ar and
# mutos_ranlib (the same bytes but for __.SYMDEF's time, group and mode),
# lists, extracts and prints it, and runs ranlib twice. tests/mutos_make/
# check_corpus.py runs the thirteen tests/mutos_cc/*/Makefile.mutos through
# mutos_make (with the tools of the MUTOS root as macros): every .s, .i, .1
# and .2 it makes is the golden, the second run is idle, "clean" cleans.
# tests/mutos_make/check_pid.py runs a makefile through mutos_make where
# the host's process numbers are above 32767 (in a pid namespace of its
# own, from 40001 and from 70001 on): the commands through the shell and
# through execvp(), cc and ld, and failing commands with their exit codes.
# tests/mutos_binutils/check_tools.py runs mutos_size, mutos_strip, mutos_nm,
# mutos_tsort and mutos_lorder (through the MUTOS root's bin/) on crt0.o,
# libc.a and a program the ported cc makes: the facts of the files
# themselves (the sizes, the symbol tables, the table libc.a's __.SYMDEF
# holds, a stripped program), and libc.a's members in the order of
# lorder | tsort. tests/mutos_ed/check_editors.py runs the MUTOS kernel's
# makefile (tests/mutos_ed/kernel/) through mutos_make in a scratch kernel
# tree: the machine and option targets and "depend", which edit it with
# mutos_ed, against an independent reading of their scripts, and the mch
# rule - cc -P, mutos_em with fakeawk, cc -c - against the real-hardware
# mch.i, mch.s and mch.o; and the editors' shell commands.
# scripts/check_rules.py checks the rules of the corrected mode and of -1
# against their register (docs/RULES.md): one file and one hook each, a
# row, the bug's entry; tests/rules/check_accounting.py compiles the
# corpus, the probes, the kernel sources and fuzz_c.py's programs with and
# without -F, -H and -1, the rule log on, and requires every byte that
# differs to lie in a rule's logged range (ACCOUNTING_ARGS passes options,
# e.g. ACCOUNTING_ARGS="--fuzz 500 --full", or "--report" for the rules
# the code meets); tests/rules/check_corrected.py shows that what the
# active corrections write computes what C says: each one's triggers under
# x86sim.py - the original's value in the original mode, C's with -F,
# and without a switch the default mode's - and two
# fixed-seed runs of fuzz_c.py --mode corrected, in which every program
# must compute what C says unless it fails through a bug of the original
# not corrected yet (CORRECTED_ARGS passes options, e.g. "--fuzz 3000");
# for ld's corrections, links that end as the original's do in the
# original mode and as a link must with -F, as's assemblies the same way;
# tests/rules/check_v30.py shows that
# what the V30 rules write under -1 computes what the same program
# computes without -1: each rule's triggers and generated programs of
# calls, of shifts, of products and of fuzz_c.py, c1's and c2's code under
# x86sim.py, and the lengths c2 counts for the forms (V30_ARGS passes
# options, e.g. "--calls 3000 --shifts 3000 --products 3000 --fuzz 3000
# --seed 2") - in the original mode, and since step F5 also, with fewer
# programs (V30_CORRECTED_ARGS), in the corrected mode, the default with
# which -1 now builds.
# tests/rules/check_v30report.py builds four real kernel sources through
# the kernel's makefile with CFLAGS="-c -O -K1024 -1" on mutos_make's
# command line (docs/KERNEL_BUILD_V30.md) and checks scripts/v30report.py
# on the log: the sum of as's reports, and --forms - each source compiled
# again with -S has as many 80186/V30 instructions as its report, each a
# form step V4's kit ran on the V30.
# tests/rules/check_kernel_mode.py (since step F5) builds five real kernel
# sources and mch through the kernel's makefile with MUTOS_MODE=original,
# =corrected and unset (the default's build), and checks that
# scripts/kcmp.py -t -l accounts for every difference by the rule log
# (amx.o by C1-03), the kernel's row with conf/arith.a included; since
# 2026-12-05 also with CFLAGS="-c -O -K1024 -1" in both modes, where the
# V30 rules, which both builds have, account for nothing.
# tests/mutos_cc/fuzz/check_x86sim_v30.py pins what
# x86sim.py does with the three 80186/V30 forms (values, flags, V30
# clocks), which mutos_as -1 must take.
# tests/install/check_install.py (since 2026-12-05) runs scripts/install.sh
# into a temporary prefix, staged with DESTDIR and moved into place: the
# files and links installed, the installed root compiled into the tools,
# the installed tools - MUTOS_ROOT unset - giving the build tree's bytes
# (cc, a library in the root's usr/lib/, make, lorder, nm, size, strip, ed),
# and uninstall, which leaves a library put into the root alone.
ACCOUNTING_ARGS =
CORRECTED_ARGS =
V30_ARGS =
V30_CORRECTED_ARGS = --calls 60 --shifts 60 --products 60 --fuzz 60
test: all
	@echo "== mutos_as goldens (kernel_nonopt) =="
	@cd tests/mutos_as/kernel_nonopt && MUTOS_AS=$(CURDIR)/src/mutos_as/mutos_as ../run_goldens.sh
	@echo "== mutos_as goldens (kernel_opt) =="
	@cd tests/mutos_as/kernel_opt && MUTOS_AS=$(CURDIR)/src/mutos_as/mutos_as ../run_goldens.sh
	@echo "== mutos_as goldens (libc_recon - real libc.a objects) =="
	@cd tests/mutos_as/libc_recon && MUTOS_AS=$(CURDIR)/src/mutos_as/mutos_as ../run_goldens.sh
	@cd tests/mutos_as/libc_recon && MUTOS_AS=$(CURDIR)/src/mutos_as/mutos_as ./check_floatdat.sh
	@echo "== mutos_as goldens (float_coverage - .float/.double) =="
	@cd tests/mutos_as/float_coverage && MUTOS_AS=$(CURDIR)/src/mutos_as/mutos_as ../run_goldens.sh
	@echo "== mutos_as .float/.double conversion model (float_coverage/fltmodel.py) =="
	@python3 tests/mutos_as/float_coverage/fltmodel.py survivors
	@python3 tests/mutos_as/float_coverage/fltmodel.py check $(CURDIR)/src/mutos_as/fltconst_test
	@python3 tests/mutos_as/float_coverage/fltmodel.py check --copy $(CURDIR)/src/mutos_as/fltconst_test
	@echo "== mutos_as on the real compiler's .s (tests/mutos_cc goldens) =="
	@MUTOS_AS=$(CURDIR)/src/mutos_as/mutos_as tests/mutos_as/assemble_cc_goldens.sh
	@echo "== mutos_as switches -1 and -C =="
	@MUTOS_AS=$(CURDIR)/src/mutos_as/mutos_as tests/mutos_as/check_switches.sh
	@echo "== mutos_cpp goldens =="
	@cd tests/mutos_cpp && MUTOS_CPP=$(CURDIR)/src/mutos_cpp/mutos_cpp ./run_goldens.sh
	@echo "== mutos_cc (c0/c1) goldens =="
	@cd tests/mutos_cc && MUTOS_CPP=$(CURDIR)/src/mutos_cpp/mutos_cpp MUTOS_C0=$(CURDIR)/src/mutos_cc/mutos_c0 MUTOS_C1=$(CURDIR)/src/mutos_cc/mutos_c1 ./run_goldens.sh
	@echo "== the corrected copy of libc.a (src/libc_fixed/): the reconstructions, the copy =="
	@python3 src/libc_fixed/check_copy.py
	@echo "== the MUTOS root (mutos_root/, src/h/mutos_root.h) =="
	@python3 tests/mutos_root/check_root.py --cc "$(CC)" $(MUTOS_ROOT_DEFAULT)
	@echo "== mutos_cc (the driver) with the ported passes =="
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/mutos_cc/check_driver.py
	@echo "== mutos_ar and mutos_ranlib rebuild libc.a =="
	@python3 tests/mutos_ar/check_libc.py
	@echo "== mutos_make runs the corpus makefiles (tests/mutos_cc/*/Makefile.mutos) =="
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/mutos_make/check_corpus.py
	@echo "== mutos_make with process numbers above 32767 =="
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/mutos_make/check_pid.py
	@echo "== mutos_size, mutos_strip, mutos_nm, mutos_tsort and mutos_lorder on crt0.o and libc.a =="
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/mutos_binutils/check_tools.py
	@echo "== mutos_ed and mutos_em on the MUTOS kernel's makefile (mutos_make, cc) =="
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/mutos_ed/check_editors.py
	@echo "== the rules of -F and -1 (docs/RULES.md): register, every difference accounted for, what the corrections compute =="
	@python3 scripts/check_rules.py
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/rules/check_accounting.py $(ACCOUNTING_ARGS)
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/rules/check_corrected.py $(CORRECTED_ARGS)
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/rules/check_v30.py $(V30_ARGS)
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/rules/check_v30.py --mode corrected $(V30_CORRECTED_ARGS)
	@echo "== the kernel with -1 through its makefile, scripts/v30report.py and its --forms =="
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/rules/check_v30report.py
	@echo "== the kernel's sources through its makefile in each mode, scripts/kcmp.py -l =="
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/rules/check_kernel_mode.py
	@echo "== x86sim.py: the 80186/V30 forms of -1 and the V30 clocks =="
	@python3 tests/mutos_cc/fuzz/check_x86sim_v30.py --as $(CURDIR)/src/mutos_as/mutos_as
	@echo "== make install and make uninstall (scripts/install.sh), into a temporary prefix =="
	@python3 tests/install/check_install.py

# Checks every *.md file for the kind of drift a rebuild/regression run
# can't catch: numbers restated in more than one place that disagree,
# stale file references (renamed/typo'd filenames), broken internal
# links/anchors, and a "Last updated" stamp that doesn't match the file's
# actual last commit. Independent of the "test" target above - this is
# about the docs, not the toolchain build. See scripts/check_docs.py's own
# header for exactly what it checks and why each check is shaped that way.
check-docs:
	@python3 scripts/check_docs.py
	@python3 scripts/check_rules.py

# mutos_as's .float/.double conversion against libc.a's own atof() on
# libc.a's own floating-point runtime, run under an 8086 emulator
# (Unicorn): every golden constant, fltconst.c's accepted output on
# seeded texts, the runtime's dmul/ddiv/dadd against fltmodel.py's
# arithmetic, and mutos_c1's constant texts (fltdec_test, "-f" a float
# initializer's) against libc.a's ecvt() (of fstsp's float); then
# "copy": the corrected mode's conversion (fltconst_test -F, the rules
# L-05 of c1 and as) against the atof() of the corrected copy of libc.a,
# the copy's arithmetic, and its ecvt() against the original's. Separate
# from "test" because it needs the Python module
# "unicorn" (pip install unicorn); LIBCATOF_N sets the number of texts.
LIBCATOF_N = 3000
check-libcatof: as ld cc ar libc_fixed
	@python3 tests/mutos_as/float_coverage/libcatof.py goldens
	@python3 tests/mutos_as/float_coverage/libcatof.py check $(CURDIR)/src/mutos_as/fltconst_test $(LIBCATOF_N)
	@python3 tests/mutos_as/float_coverage/libcatof.py ops
	@python3 tests/mutos_as/float_coverage/libcatof.py ecvt $(CURDIR)/src/mutos_cc/fltdec_test $(LIBCATOF_N)
	@python3 tests/mutos_as/float_coverage/libcatof.py fecvt $(CURDIR)/src/mutos_cc/fltdec_test $(LIBCATOF_N)
	@python3 tests/mutos_as/float_coverage/libcatof.py copy $(CURDIR)/src/mutos_as/fltconst_test $(LIBCATOF_N)

# The original MUTOS 1700 binaries as an oracle: the real c0 and c1 from
# mutos/mutos_bin/, run under an 8086 emulator (tests/realbin/mutosemu.py), must
# give back every tests/mutos_cc golden byte for byte - c1's messages and
# exit status included - and tests/realbin/c1_tables.txt must be what
# c1tables.py reads from the c1 binary; then the share of c1's code-table
# rows the goldens use; then mutos_c1, the port of c1 (src/mutos_cc/c1port/),
# against the emulated original: its generated tables (c1tab.c) current,
# and on every golden .1/.2 pair (tests/realbin/c1trees.py) its
# expression trees as read and after optim() (depths 1 and 2), its .s
# with all of the original's traces on (depth 3) and its .s, messages
# and exit status (depth 4) identical - p19_open3 refused where
# tests/mutos_cc/invalid_goldens.txt says; then a fixed-seed differential
# fuzz run against the original (tests/realbin/c1fuzz.py, depth 4); then
# mutos_c0, the port of c0 (src/mutos_cc/c0port/): its generated data
# segment (c0data.c) current, its .1, .2, messages and exit status the
# original's on every .i golden (tests/realbin/c0cmp.py), and two
# fixed-seed differential fuzz runs, one with mutated programs
# (tests/realbin/c0fuzz.py); then mutos_cpp, the port of cpp
# (src/mutos_cpp/): its generated data segment (cppdata.c) current, its
# output, messages and exit status the original's on every .i golden's
# source - with -P, without (the # N "file" lines), into an output file
# (tests/realbin/cppcmp.py) -, and two fixed-seed differential fuzz runs,
# one with mutated programs (tests/realbin/cppfuzz.py); then mutos_ld,
# the port of ld (src/mutos_ld/): its generated data segment (lddata.c)
# current, its messages, exit status and output files the original's on
# every compiled golden linked with a matrix of options and on the
# hand-written cases (tests/realbin/ldcmp.py), two fixed-seed
# differential fuzz runs, one with damaged files (tests/realbin/
# ldfuzz.py), the cases and the two fuzz runs again with the port in the
# corrected mode (--mode corrected: a difference only in how a link ends,
# and only where a rule of ld was applied), and its extension -r/-d,
# which the original refuses,
# by running programs linked through a relocatable object
# (tests/mutos_ld/check_rflag.py); then the
# original cc (tests/realbin/
# cctrace.py, fork/exece/wait faked) running the original passes
# against the goldens it made on the hardware - "cc -S" (c1's messages
# and exit status included), "cc -P", "cc -O -S" (c2: the kernel_opt
# sources); then mutos_cc, the port of cc (src/mutos_cc/ccport/): its
# generated segment (ccdata.c) current, the passes it runs with their
# arguments, its messages, exit status and the files left the
# original's - on a matrix of command lines with the passes traced, on
# the construct corpus with the original passes run in both, and with
# the ported passes against the original chain (tests/realbin/
# cccmp.py) -, the ported chain against the goldens, and a fixed-seed
# differential fuzz run (tests/realbin/ccfuzz.py); then mutos_c2, the
# port of c2 (src/mutos_cc/c2port/): its generated data segment
# (c2data.c) current, its output, messages and exit status the
# original's on every .s golden three ways ("c2 in out", "c2 - in out",
# "c2 <in >out"; the 11_kernel ones the kernel_opt sources) and on the
# hand-written cases (tests/realbin/c2cmp.py), and four fixed-seed
# differential fuzz runs - the real compiler's output for random
# programs, assembly made for c2's passes, both damaged
# (tests/realbin/c2fuzz.py); then mutos_as (a re-implementation, not a
# port): its runs on every golden source and hand-written case put into
# classes against the emulated original and compared with the classes
# pinned in tests/realbin/ascmp_goldens.txt and ascmp_cases.txt (a new
# or a vanished difference fails), and a fuzz run in which the real
# compiler's output must give the same object (tests/realbin/ascmp.py,
# asfuzz.py); then mutos_ar and mutos_ranlib (the ports of ar and ranlib,
# src/mutos_ar/, src/mutos_ranlib/): ar's generated error texts (ardata.c)
# current, its messages, exit status and the files left (every byte and
# mode) the original's on hand-written command sequences (tests/realbin/
# arcmp.py) and on two fixed-seed differential fuzz runs, one with damaged
# archives (arfuzz.py); ranlib's the same on hand-written cases
# (ranlibcmp.py, the original ar under the emulator too) with libc.a
# rebuilt from its objects, and two fuzz runs (ranlibfuzz.py); then
# mutos_make (the port of make, src/mutos_make/): its generated tables
# (makedata.c) current, its messages, exit status and the files left the
# original's on hand-written cases, on the corpus makefiles (fake tools
# in the root) and on two fixed-seed fuzz runs, one with damaged
# makefiles (makecmp.py, makefuzz.py); then mutos_nm, mutos_size, mutos_strip,
# mutos_tsort and mutos_lorder (the ports of nm, size, strip and tsort, and
# the original shell script lorder, src/mutos_nm/ .. src/mutos_lorder/):
# the messages, exit status and files left the originals' on every object
# and archive of the tree (the compiled goldens, crt0.o, libc.a and its
# objects) with every option, on hand-written cases and on fixed-seed fuzz
# runs, one with damaged files (utilcmp.py, utilfuzz.py); then mutos_ed and
# mutos_em (the ports of ed and em, src/mutos_ed/, src/mutos_em/): the output,
# exit status and files left the originals' on hand-written scripts - from a
# file and through a pipe, the kernel makefile's eddep scripts and fakeawk
# on mch.i among them - and on two fixed-seed fuzz runs (edcmp.py,
# edfuzz.py); then the original ld through mutos_root/ (check_root.py --realbin); then the
# triggers of the corrected mode's rules linked against the root's libc.a
# and run under the emulator, with and without c2 (check_corrected.py
# --realbin): C's value with -F, the original's in the original mode - and
# the triggers of ld's and as's corrections through the emulated originals;
# then the V30 rules' triggers linked and run, in the original and (since
# step F5) the corrected mode (check_v30.py --realbin). The ported tools
# run in the original mode throughout, whatever the default. Separate
# from "test" because it needs the Python module "unicorn" (pip install
# unicorn). See tests/realbin/README.md.
REALBIN_FUZZ_ARGS = -n 200 -s 1
REALBIN_C0FUZZ_ARGS = -n 200 -s 1
REALBIN_CPPFUZZ_ARGS = -n 200 -s 1
REALBIN_LDFUZZ_ARGS = -n 300 -s 1
REALBIN_CCFUZZ_ARGS = -n 1000 -s 1
REALBIN_C2FUZZ_ARGS = -n 100 -s 1
REALBIN_ASFUZZ_ARGS = -n 300 -s 1
REALBIN_ARFUZZ_ARGS = -n 300 -s 1
REALBIN_RANLIBFUZZ_ARGS = -n 150 -s 1
REALBIN_MAKEFUZZ_ARGS = -n 300 -s 1
REALBIN_UTILFUZZ_ARGS = -n 300 -s 1
REALBIN_EDFUZZ_ARGS = -n 400 -s 1
# The runtime of libc.a that compiled code calls, measured (step F3 of
# docs/TOOLCHAIN_PLAN.md, section 7.3; tests/libc_runtime/README.md).
RUNTIME_ARGS =
check-runtime: all
	@python3 tests/libc_runtime/rtcheck.py $(RUNTIME_ARGS)
	@python3 tests/libc_runtime/rtcheck.py --copy $(RUNTIME_ARGS)
	@python3 tests/libc_runtime/rtcheck.py --archive tests/mutos1700_arith/arith.a.base64.txt $(RUNTIME_ARGS) long
	@python3 tests/libc_runtime/rtcheck.py --copy src/libc_fixed/arith.a $(RUNTIME_ARGS) long
	@python3 tests/libc_runtime/linkcheck.py
	@python3 tests/libc_runtime/foldcheck.py

check-realbin: cc cpp as ld ar ranlib make nm size strip tsort lorder ed em libc_fixed root
	@python3 tests/realbin/c1tables.py --check tests/realbin/c1_tables.txt
	@python3 tests/realbin/c1tables.py --check-c src/mutos_cc/c1port/c1tab.c
	@python3 tests/realbin/check_real.py goldens
	@python3 tests/realbin/check_real.py coverage
	@python3 tests/realbin/c1trees.py --depth 2
	@python3 tests/realbin/c1trees.py --depth 3
	@python3 tests/realbin/c1trees.py --depth 4
	@python3 tests/realbin/c1fuzz.py $(REALBIN_FUZZ_ARGS)
	@python3 tests/realbin/c0tables.py --check-c src/mutos_cc/c0port/c0data.c
	@python3 tests/realbin/c0cmp.py goldens
	@python3 tests/realbin/c0fuzz.py $(REALBIN_C0FUZZ_ARGS)
	@python3 tests/realbin/c0fuzz.py $(REALBIN_C0FUZZ_ARGS) --mutate 0.7
	@python3 tests/realbin/cpptables.py --check-c src/mutos_cpp/cppdata.c
	@python3 tests/realbin/cppcmp.py goldens
	@python3 tests/realbin/cppfuzz.py $(REALBIN_CPPFUZZ_ARGS)
	@python3 tests/realbin/cppfuzz.py $(REALBIN_CPPFUZZ_ARGS) --mutate 0.5
	@python3 tests/realbin/ldtables.py --check-c src/mutos_ld/lddata.c
	@python3 tests/realbin/ldcmp.py goldens
	@python3 tests/realbin/ldcmp.py cases
	@python3 tests/realbin/ldfuzz.py $(REALBIN_LDFUZZ_ARGS)
	@python3 tests/realbin/ldfuzz.py $(REALBIN_LDFUZZ_ARGS) --mutate 0.5
	@python3 tests/realbin/ldcmp.py cases --mode corrected
	@python3 tests/realbin/ldfuzz.py $(REALBIN_LDFUZZ_ARGS) --mode corrected
	@python3 tests/realbin/ldfuzz.py $(REALBIN_LDFUZZ_ARGS) --mutate 0.5 --mode corrected
	@python3 tests/mutos_ld/check_rflag.py
	@python3 tests/realbin/cctrace.py goldens
	@python3 tests/realbin/cctables.py --check-c src/mutos_cc/ccport/ccdata.c
	@python3 tests/realbin/cccmp.py cases
	@python3 tests/realbin/cccmp.py run
	@python3 tests/realbin/cccmp.py programs
	@python3 tests/realbin/cccmp.py goldens
	@python3 tests/realbin/ccfuzz.py $(REALBIN_CCFUZZ_ARGS)
	@python3 tests/realbin/c2tables.py --check-c src/mutos_cc/c2port/c2data.c
	@python3 tests/realbin/c2cmp.py goldens
	@python3 tests/realbin/c2cmp.py cases
	@python3 tests/realbin/c2fuzz.py $(REALBIN_C2FUZZ_ARGS) --gen c1fuzz
	@python3 tests/realbin/c2fuzz.py $(REALBIN_C2FUZZ_ARGS) --gen fuzz_c
	@python3 tests/realbin/c2fuzz.py $(REALBIN_C2FUZZ_ARGS) --gen asm
	@python3 tests/realbin/c2fuzz.py $(REALBIN_C2FUZZ_ARGS) --gen mix --mutate 0.5
	@python3 tests/realbin/astables.py --check-c src/mutos_as/asdata.c
	@python3 tests/realbin/astables.py --check-v30 src/mutos_as/v30/v30tab.c
	@python3 tests/realbin/ascmp.py goldens --check tests/realbin/ascmp_goldens.txt
	@python3 tests/realbin/ascmp.py cases --check tests/realbin/ascmp_cases.txt
	@python3 tests/realbin/asfuzz.py $(REALBIN_ASFUZZ_ARGS) --gen cc --strict
	@python3 tests/realbin/asfuzz.py $(REALBIN_ASFUZZ_ARGS) --gen mix --strict
	@python3 tests/realbin/asfuzz.py $(REALBIN_ASFUZZ_ARGS) --gen mix --mutate 0.5 --strict
	@python3 tests/realbin/artables.py --check-c src/mutos_ar/ardata.c
	@python3 tests/realbin/arcmp.py cases
	@python3 tests/realbin/arfuzz.py $(REALBIN_ARFUZZ_ARGS)
	@python3 tests/realbin/arfuzz.py $(REALBIN_ARFUZZ_ARGS) --mutate 0.12
	@python3 tests/realbin/ranlibcmp.py cases
	@python3 tests/realbin/ranlibcmp.py libc
	@python3 tests/realbin/ranlibfuzz.py $(REALBIN_RANLIBFUZZ_ARGS)
	@python3 tests/realbin/ranlibfuzz.py $(REALBIN_RANLIBFUZZ_ARGS) --mutate 0.15
	@python3 tests/realbin/maketables.py --check-c src/mutos_make/makedata.c
	@python3 tests/realbin/makecmp.py cases
	@python3 tests/realbin/makecmp.py corpus
	@python3 tests/realbin/makefuzz.py $(REALBIN_MAKEFUZZ_ARGS)
	@python3 tests/realbin/makefuzz.py $(REALBIN_MAKEFUZZ_ARGS) --mutate 0.5
	@python3 tests/realbin/utilcmp.py cases
	@python3 tests/realbin/utilfuzz.py $(REALBIN_UTILFUZZ_ARGS)
	@python3 tests/realbin/utilfuzz.py $(REALBIN_UTILFUZZ_ARGS) --mutate 0.3
	@python3 tests/realbin/edcmp.py cases
	@python3 tests/realbin/edfuzz.py $(REALBIN_EDFUZZ_ARGS) --tool ed
	@python3 tests/realbin/edfuzz.py $(REALBIN_EDFUZZ_ARGS) --tool em
	@python3 tests/mutos_root/check_root.py --cc "$(CC)" --realbin $(MUTOS_ROOT_DEFAULT)
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/rules/check_corrected.py --realbin --fuzz 0
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/rules/check_v30.py --realbin --calls 0 --shifts 0 --products 0 --fuzz 0
	@MUTOS_ROOT=$(MUTOS_ROOT_DEFAULT) python3 tests/rules/check_v30.py --realbin --mode corrected --calls 0 --shifts 0 --products 0 --fuzz 0
	@python3 tests/rules/v30kit.py --check --seconds 2
	@python3 tests/rules/v30time.py --check
	@python3 tests/libc_runtime/rtcheck.py
	@python3 tests/libc_runtime/rtcheck.py --copy
	@python3 tests/libc_runtime/rtcheck.py --archive tests/mutos1700_arith/arith.a.base64.txt long
	@python3 tests/libc_runtime/rtcheck.py --copy src/libc_fixed/arith.a long
	@python3 tests/libc_runtime/linkcheck.py
	@python3 tests/libc_runtime/foldcheck.py

# Random-program semantic fuzzing of mutos_c0/mutos_c1 - separate from
# "test" (whose golden diffs are exact and fast); a fixed default seed
# keeps a plain "make fuzz" repeatable.
FUZZ_ARGS = -n 500 -s 1
fuzz: cpp cc as
	@python3 tests/mutos_cc/fuzz/fuzz_c.py $(FUZZ_ARGS)

# The installation (docs/TOOLCHAIN_PLAN.md, decision 17): scripts/install.sh
# builds the commands and passes again in a temporary copy of src/, with
# ROOTDIR compiled in, and installs them with the root's files and the
# manual pages; the build tree's tools and mutos_root/ stay as they are.
# It needs the corrected copy of libc.a, which "all" builds. "uninstall"
# removes the same files, and the root's directories that are then empty.
# No "+" and no $(MAKE) of its own on the line: "make -n install" installs
# nothing (the script's makes do not share this make's jobs, but take its
# -j).
install: all
	@$(INSTALL_ENV) sh scripts/install.sh install

uninstall:
	@$(INSTALL_ENV) sh scripts/install.sh uninstall

# One-time setup per clone: points git at the tracked .githooks/ directory
# instead of the untracked (and therefore un-shareable) .git/hooks/, so
# check-docs runs automatically before every commit from here on. Safe to
# re-run.
install-hooks:
	git config core.hooksPath .githooks
	chmod +x .githooks/pre-commit
	@echo "Git hooks installed (core.hooksPath -> .githooks/). 'make check-docs' now runs automatically before every commit."
