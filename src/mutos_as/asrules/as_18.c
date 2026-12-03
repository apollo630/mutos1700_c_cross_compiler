/*
 * AS-18 - a byte constant out of range is cut without a message
 * (docs/MUTOS_ORIGINAL_BUGS.md, AS-18; docs/RULES.md).
 *
 * Hook: as1.c's imm8(), which the five actions that write an immediate
 * as a byte call with the range of their form: rules 42 and 44 (add, or,
 * adc, sbb, and, sub, xor, cmp, test) - -128 to 127 where *n is
 * sign-extended into a word operand (83 /x ib), -128 to 255 with a byte
 * operand -, rules 17 and 21 (mov of a byte, -128 to 255) and rule 72 (int,
 * 0 to 255). The original writes the value's low byte, or for a value
 * known only in pass 2 lets pass 2 write it, without a check: add bx,*200.
 * is add bx,-56, mov al,*300. is mov al,44, int *300. is int 44.
 *
 * Only the byte constant *n is checked. A constant #n in a byte form is
 * cut to its low byte as C converts an int to a char, and c1 writes it so:
 * "parm |= 040000" of a char is "orb *23.(bx),#16384." - the low byte, 0 -
 * in the kernel's amx.c, "&= ~0200" of a char "andb *7.(bx),#-129." in
 * dlock.c and slp.c; an error there would refuse the compiler's output.
 *
 * The correction (the corrected mode): a value of *n outside the form's
 * range an error - in pass 1 for a value known there, in pass 2 for one
 * known only then (the byte's record flagged for the check,
 * as_byte_check(); in both modes, so that the original mode logs it). The
 * byte is written all the same. The message is -1's for push and imul
 * where the form sign-extends ("Value out of range for a byte constant *n
 * (-128 to 127)"), with the form's range else.
 *
 * The rule log: each value out of its form's range - "met" in the
 * original mode, "applied" in the corrected mode (line= the source line,
 * value= the value, range= the form's).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

static uint16_t s_sx, s_byte, s_int, s_empty;

static void
out_of_range(int16_t v, int16_t lo, int16_t hi)
{
	int corrected = as_mode == MUTOS_CORRECTED;

	mutos_rulelog("as", "AS-18", corrected ? "applied" : "met",
	    "line=%d value=%d range=%d..%d", RI(LINENO), v, lo, hi);
	if (!corrected)
		return;
	if (s_sx == 0) {
		s_sx = as_ro("Value out of range for a byte constant *n (-128 to 127)",
		    56);
		s_byte = as_ro("Value out of range for a byte constant (-128 to 255)",
		    53);
		s_int = as_ro("Value out of range for a byte constant (0 to 255)", 50);
		s_empty = as_ro("", 1);
	}
	error(hi == 127 ? s_sx : lo == 0 ? s_int : s_byte, s_empty);
}

int
rule_as_18(uint16_t v, int16_t lo, int16_t hi)
{
	int16_t t = RI(v + V_TYPE) & 0xff, val = RI(v + V_VAL);

	if (rb(IMMKIND) != 8)		/* #n: C's conversion, c1's own */
		return 0;
	if (t == 0) {
		if (val < lo || val > hi)
			out_of_range(val, lo, hi);
		return 0;
	}
	if (t == 1 || t == 3) {
		as_byte_check(v, out_of_range, lo, hi);
		return 1;
	}
	return 0;
}
