/*
 * AS-16 - an empty character constant takes a byte of the stack
 * (docs/MUTOS_ORIGINAL_BUGS.md, AS-16; docs/RULES.md).
 *
 * Hook: as3.c's yylex(), a character constant read with no character in
 * it (''). The lexer reads a constant into a buffer of two bytes on its
 * stack and makes its value from them - for '', from bytes no character
 * was written to, which the calls before left there. The port does not
 * model the stack's leftovers and refuses there.
 *
 * The correction (the corrected mode): an error, "Empty character
 * constant", and the value 0.
 *
 * The rule log: each empty constant - "met" in the original mode (and the
 * port refuses), "applied" in the corrected mode (line= the source line).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

void
rule_as_16(uint16_t buf)
{
	mutos_rulelog("as", "AS-16", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "line=%d", RI(LINENO));
	if (as_mode != MUTOS_CORRECTED)
		astrap("an empty character constant (the original's value "
		    "is the stack's leftover)");
	wb(buf, 0);
	wb((uint16_t)(buf + 1), 0);
	error(as_ro("Empty character constant", 25), as_ro("", 1));
}
