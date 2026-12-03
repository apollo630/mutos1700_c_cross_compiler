/*
 * AS-09 - a division by zero in an expression kills the assembler
 * (docs/MUTOS_ORIGINAL_BUGS.md, AS-09; docs/RULES.md).
 *
 * Hook: as2.c's eval(), the operators / and ^ (the remainder), where the
 * divisor is 0 or -32768 is divided by -1. The original divides with the
 * 8086's idiv on 16-bit operands, which traps for both - a divide
 * exception, SIGFPE on the hardware: the assembler dies without a message
 * or an object (the port refuses there).
 *
 * The correction (the corrected mode): an error of the expression, as an
 * illegal relocatable one is - "Division by zero in an expression" or
 * "Division overflow in an expression (-32768 by -1)", the value 0 of type
 * absolute, eval() returning -1: in pass 1 the statement is dropped
 * (YYERROR), in pass 2 the value written is 0.
 *
 * The rule log: each such division - "met" in the original mode, "applied"
 * in the corrected mode (line= the source line, op= / or ^).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

static uint16_t s_zero, s_ovf, s_empty;

int
rule_as_09(int16_t op, int16_t rv, uint16_t pval, uint16_t ptype)
{
	mutos_rulelog("as", "AS-09", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "line=%d op=%c", RI(LINENO), op);
	if (as_mode != MUTOS_CORRECTED)
		return 0;
	if (s_zero == 0) {
		s_zero = as_ro("Division by zero in an expression", 34);
		s_ovf = as_ro("Division overflow in an expression (-32768 by -1)", 50);
		s_empty = as_ro("", 1);
	}
	error(rv == 0 ? s_zero : s_ovf, s_empty);
	WI(pval, 0);
	WI(ptype, 0);
	return 1;
}
