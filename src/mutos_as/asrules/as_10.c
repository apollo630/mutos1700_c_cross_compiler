/*
 * AS-10 - (bp) with an immediate gets a stale displacement byte, and with
 * it AS-06 - (bp) followed by the first .float or .double crashes
 * (docs/MUTOS_ORIGINAL_BUGS.md, AS-10 and AS-06; docs/RULES.md).
 *
 * Hook: as1.c's action(), rule 117 (an operand that is index registers
 * alone, "(bx)", "(bp)(si)"): the value mkmodrm() is to give the operand
 * for its displacement. The 8086 has no [bp] without one, so mkmodrm()
 * (text 2d44) makes (bp) mod 01 with a displacement byte 0 - written into
 * the value rule 117 passes, which is the last value made (LASTVAL), not
 * one of the operand's own. The pool of values starts again with every
 * statement, so that value can be one of the statement before whose slot
 * this statement makes a value in again - the immediate of "sub (bp),#16."
 * after "mov ax,10(bx)": the displacement is then that value (AS-10). And
 * before the first value of the file the pointer is 0: the zero goes over
 * crt0's far pointer at data 0, and the first atof() calls through it
 * (AS-06; the port refuses there, aslib.c's c_atof()).
 *
 * The correction (the corrected mode): for (bp) alone, a value of its own
 * from the pool, as rule 129 makes one - the displacement 0 stays 0, and
 * nothing outside the pool is written.
 *
 * The rule log: each (bp) without a displacement - "met" in the original
 * mode, "applied" in the corrected mode (line= the source line; null=1
 * where the last value is none, AS-06). Whether the stale value is made
 * again later in the statement is decided after the hook: the log has
 * every operand that takes the original's path.
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

uint16_t
rule_as_10(int16_t ix)
{
	uint16_t v = rw(LASTVAL);

	if (rb((uint16_t)(IXCOMB + ix)) != 6)
		return v;
	mutos_rulelog("as", "AS-10", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "line=%d%s", RI(LINENO), v == 0 ? " null=1" : "");
	if (as_mode != MUTOS_CORRECTED)
		return v;
	v = rw(VALPTR);
	WI(LASTVAL, v);
	WI(VALPTR, v + 4);
	return v;
}
