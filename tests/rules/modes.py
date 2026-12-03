"""modes.py - the modes of the tools, for the checks (docs/RULES.md, "The
switches"; docs/TOOLCHAIN_PLAN.md, decision 13 and step F5).

DEFAULT is the mode the tools are expected to take without -F, -H and
MUTOS_MODE - the default of src/h/mutos_mode.h (MUTOS_MODE_DEFAULT). The
checks that test the default (tests/rules/check_corrected.py,
tests/rules/check_accounting.py, tests/mutos_root/check_root.py) compare
a run without a switch with the run of this mode, so that a default that
changes without this line fails them.

Every other check that compares the tools with the originals or with the
goldens - the original's output - runs them in the original mode,
whatever the default: original_env() is the environment it gives them
(MUTOS_MODE=original; a switch on a command line still counts).

Python 3, standard library.
"""
import os

ORIGINAL = 'original'
CORRECTED = 'corrected'

# The default (decision 13): the corrected mode since step F5 (2026-12-03),
# the original mode until then.
DEFAULT = CORRECTED


def original_env(env=None, **extra):
    """A copy of env (os.environ when None) with MUTOS_MODE=original and
    the keys of extra."""
    e = dict(os.environ if env is None else env)
    e.update(extra)
    e['MUTOS_MODE'] = ORIGINAL
    return e
