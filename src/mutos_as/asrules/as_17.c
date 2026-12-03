/*
 * AS-17 - after an error in an expression pass 2 writes a stale type
 * (docs/MUTOS_ORIGINAL_BUGS.md, AS-17; docs/RULES.md).
 *
 * Hook: as2.c's main(), after pass 2, where the errors are counted. The
 * original writes the object in pass 2 whatever pass 1 or pass 2 reported
 * and leaves it behind with exit status 2: an object nothing should use,
 * which make takes for current (it is newer than its source), and in which
 * a sum or difference that was "Illegal relocatable expression" in pass 2
 * is relocated by the type of the expression before it, or by 6752 - a
 * word the stack held - before the first (eval() does not write the type
 * on that path).
 *
 * The correction (the corrected mode): no object after an error - the
 * output removed, so that nothing takes it for current and the stale type
 * reaches no file. (The listing of -l stays: it shows the errors.)
 *
 * The rule log: each assembly with errors that leaves an object - "met" in
 * the original mode, "applied" in the corrected mode (errors= their count).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

void
rule_as_17(uint16_t out)
{
	mutos_rulelog("as", "AS-17", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "errors=%d", RI(NERR));
	if (as_mode == MUTOS_CORRECTED)
		c_unlink(out);
}
