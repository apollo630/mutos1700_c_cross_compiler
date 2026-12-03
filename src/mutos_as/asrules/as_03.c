/*
 * AS-03 - garbage in the floating-overflow message
 * (docs/MUTOS_ORIGINAL_BUGS.md, AS-03; docs/RULES.md).
 *
 * Hook: aslib.c's c_atof(), where atof() of a .float's or .double's text
 * overflowed (L-07: atof() cannot convert some constants) - the runtime
 * raises SIGFPE, and onfpe() (text 2056) calls error() with one argument:
 * error() prints two strings, and the second is the word above the
 * argument on the stack, the SI of the multiplication that overflowed - a
 * pointer into atof()'s frame, whose bytes up to the first 0 are printed
 * where a file name is expected (atof_range() lays them out; the port
 * refuses where they run past the frame).
 *
 * The correction (the corrected mode): onfpe()'s message with an empty
 * second string, as error(msg, "") would print it - the original's text,
 * "floating point over/under flow- assembly aborted" and its linefeed,
 * then ", line n"; exit status 4 as before.
 *
 * The rule log: each overflow - "met" in the original mode, "applied" in
 * the corrected mode (line= the source line).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

void
rule_as_03(void)
{
	mutos_rulelog("as", "AS-03", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "line=%d", RI(LINENO));
	if (as_mode != MUTOS_CORRECTED)
		return;
	as_fpe_si(as_ro("", 1));
	onfpe();
}
