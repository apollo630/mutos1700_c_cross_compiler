/*
 * AS-12 - jmpi X and calli X are seven bytes (docs/MUTOS_ORIGINAL_BUGS.md,
 * AS-12; docs/RULES.md).
 *
 * Hook: as1.c's action(), rule 59 (JMPI e: jmpi or calli of a plain
 * expression). The original writes the opcode (EA, 9A), the expression as
 * a word and four zero bytes - seven bytes where the 8086's far jump and
 * call have five: the next instruction is read from the fifth, and after a
 * calli the two zero bytes are executed. The far jump with its segment is
 * rule 58, "jmpi off,#seg" (or *seg), which writes the five bytes right:
 * "jmpi /20,#/fffb" is the jump to FFFB:0020 that the kernel's mch.s writes
 * as five .bytes.
 *
 * The correction (the corrected mode): rule 59 an error - "Far jump or call
 * without its segment (jmpi off,#seg)" -, nothing written. No new syntax:
 * the form with the segment is the original's own.
 *
 * The rule log: each jmpi or calli of a plain expression - "met" in the
 * original mode, "applied" in the corrected mode (line= the source line).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

int
rule_as_12(void)
{
	mutos_rulelog("as", "AS-12", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "line=%d", RI(LINENO));
	if (as_mode != MUTOS_CORRECTED)
		return 0;
	error(as_ro("Far jump or call without its segment (jmpi off,#seg)", 53),
	    as_ro("", 1));
	return 1;
}
