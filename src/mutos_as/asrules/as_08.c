/*
 * AS-08 - name = sym before sym is defined (docs/MUTOS_ORIGINAL_BUGS.md,
 * AS-08; docs/RULES.md).
 *
 * Hook: as1.c's assign() (rules 7 and 8), before a symbol other than "."
 * takes the value of the expression on the right. A plain name there that
 * is not defined yet is a value of type 3 - undefined - whose value is the
 * address of its symbol (rule 132), and the original copies both: name is
 * an undefined symbol with that address for a value, which pass 2 makes an
 * external of the name's own (symval()), so that a use of name refers to
 * an external "name" and the object's symbol table has the address. An
 * expression of the same symbol - sym+0 - is kept as a node and evaluated
 * in pass 2 (expr(), eval()): name gets sym's value and type there.
 *
 * The correction (the corrected mode): a plain undefined symbol on the
 * right made the expression sym+0 by the original's expr(), so that it is
 * evaluated in pass 2 like any other - name is sym's value; for a sym
 * that stays undefined, a reference to name is one to sym's external.
 *
 * The rule log: each such assignment - "met" in the original mode,
 * "applied" in the corrected mode (line= the source line).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

void
rule_as_08(uint16_t val)
{
	uint16_t zero;

	if (RI(val + V_TYPE) != 3)
		return;
	mutos_rulelog("as", "AS-08", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "line=%d", RI(LINENO));
	if (as_mode != MUTOS_CORRECTED)
		return;
	zero = as_push(4);
	WI(zero + V_TYPE, 0);
	WI(zero + V_VAL, 0);
	expr('+', val, zero);
	as_pop(4);
}
