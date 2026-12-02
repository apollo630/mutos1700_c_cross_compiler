#!/usr/bin/env python3
"""asdis.py - annotated 8086 disassembly of the real MUTOS 1700 as.

c1dis.py on mutos/mutos_bin/as.golden.base64.txt with asmap.txt: names the
functions and data from the map (the binary is stripped: the names are
the port's, src/mutos_as/, see asmap.txt), the libc.a functions linked in
by matching libc.a's objects against the text, and prints a listing with
call targets, data names and the strings an immediate points at. yyparse()'s
switch over the grammar's rules disassembles as code; astables.py
--strings lists the strings, --optab the instruction table, --grammar
the grammar.

Usage:
    asdis.py NAME               one function (a name from asmap.txt)
    asdis.py START END          a text range (hex offsets)
    asdis.py --functions        the function list with sizes and status

Requires the Python module "capstone" (pip install capstone). Analysis
tool for the as port; it is not part of any test.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import c1dis  # noqa: E402

c1dis.use('as')

if __name__ == '__main__':
    sys.exit(c1dis.main(sys.argv[1:]))
