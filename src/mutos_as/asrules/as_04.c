/*
 * AS-04 - aam assembles to D6 0A (docs/MUTOS_ORIGINAL_BUGS.md, AS-04;
 * docs/RULES.md).
 *
 * Hook: as1.c's action(), rule 38 (a word without operands, NOARG): the
 * opcode of the word's table entry written. The original's table
 * (optab[], data 456c) has D6 for aam; the 8086's AAM is D4 0A (D6 is no
 * 8086 instruction - the V30 reads it as SALC). aad, D5 0A, is right.
 *
 * The correction (the corrected mode): aam's opcode written as D4.
 *
 * The rule log: each aam - "met" in the original mode, "applied" in the
 * corrected mode (line= the source line).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

int16_t
rule_as_04(uint16_t opc)
{
	int16_t op = RI(opc + 4);

	if (op != 0xd6 || RI(opc + 6) != 0x0a || !as_name_is(rw(opc), "aam"))
		return op;
	mutos_rulelog("as", "AS-04", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "line=%d", RI(LINENO));
	return as_mode == MUTOS_CORRECTED ? 0xd4 : op;
}
