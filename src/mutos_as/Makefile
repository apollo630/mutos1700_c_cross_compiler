# Makefile - MUTOS 1700 assembler (mutos_as)
#
# mutos_as is a port of the original MUTOS 1700 as, read from its binary
# (mutos/mutos_bin/as.golden.base64.txt; docs/TOOLCHAIN_PLAN.md, decision 9):
#
#   as.h      the memory image and the layout of the original's data
#   as1.c     yyparse() - v7's yaccpar on the binary's tables - and the
#             grammar's actions (pass 1)
#   as2.c     main(), the code, the listing, the expressions, pass 2
#   as3.c     the lexer, the messages, the symbol table
#   aslib.c   the libc the binary was linked with, on the image (stdio,
#             malloc, atof), and the system calls
#   asdata.c  the binary's initialized data (tests/realbin/astables.py --c)
#   fltconst.c  atof() of a .float/.double on the floating-point runtime
#   asrules/  the switches -1, -F, -H and the rules of the corrected mode
#             (asrules.h; docs/RULES.md), one file each
#   v30/      -1, the 80186/V30 instructions (v30.h); v30tab.c the parser's
#             tables for -1 (tests/realbin/astables.py --v30)
#
# tests/realbin/asmap.txt maps every function to the binary.
#
# Also built: fltconst_test, which reads "f <text>"/"d <text>" lines and
# prints what .float/.double would store for each (fltconst.c), for
# tests/mutos_as/float_coverage/fltmodel.py; with -F what the corrected
# mode stores (docs/RULES.md, L-05).

CC      ?= cc
CSTD    := -std=c11
WARN    := -Wall -Wextra -Wpedantic
OPT     := -O2 -g
# The MUTOS root's compiled-in default for src/h/mutos_root.h
# (docs/TOOLCHAIN_PLAN.md, decision 2): the build tree's mutos_root/.
# The top-level Makefile passes the same path.
MUTOS_ROOT_DEFAULT ?= $(abspath $(CURDIR)/../../mutos_root)
CFLAGS  := $(CSTD) $(WARN) $(OPT) -DMUTOS_ROOT_DEFAULT='"$(MUTOS_ROOT_DEFAULT)"'
LDFLAGS :=

# the switches and rules: asrules.c and one file per rule - a rule is
# taken out by deleting its file, so the list is the directory's
RULES    := $(sort $(wildcard asrules/*.c))
SRCS     := as1.c as2.c as3.c aslib.c asdata.c fltconst.c $(RULES) v30/v30.c v30/v30tab.c
OBJS     := $(SRCS:.c=.o)
HDRS     := as.h fltconst.h asrules/asrules.h v30/v30.h ../h/mutos_mode.h ../h/mutos_root.h
FLTTEST_SRCS := fltconst.c fltconst_test.c
FLTTEST_OBJS := $(FLTTEST_SRCS:.c=.o)

TARGET  := mutos_as
FLTTEST := fltconst_test

.PHONY: all clean distclean

all: $(TARGET) $(FLTTEST)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $(OBJS)

$(FLTTEST): $(FLTTEST_OBJS)
	$(CC) $(LDFLAGS) -o $@ $(FLTTEST_OBJS)

%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(FLTTEST_OBJS)

distclean: clean
	rm -f $(TARGET) $(FLTTEST)
