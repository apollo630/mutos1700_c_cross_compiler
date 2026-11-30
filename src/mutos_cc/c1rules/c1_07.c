/*
 * C1-07 - folding a long constant shift jumps into an instruction
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-07; docs/RULES.md).
 *
 * Hook: lconst() (c1port/c12.c), a long constant shifted by a constant:
 * the count the fold shifts by, one bit at a time. The original takes
 * the count's HIGH word for >> (text 5699: "mov cx,[bp-0xc]") and its LOW
 * word for <<; when that word is 0, its "test cx,cx" / "je" lands one byte
 * into the jmp before the switch's jump table (text 56b4), and the CPU
 * runs the table as code - a crash, a loop or garbage in the .s. For >>
 * the high word of any real count is 0: "0x12345678L >> 4" never
 * compiles. The port refuses where the original jumps (c1trap()).
 *
 * The correction (the corrected mode): both directions shift by the
 * count's low word, and a count of 0 leaves the constant as it is - the
 * jump past the loop goes where it was meant to (text 56ac/56fc). A count
 * of 32 or more shifts every bit out, as the loop does: 0 for <<, 0 or -1
 * for >>.
 *
 * Returns the number of one-bit shifts, or -1 where the original jumps
 * into the instruction (lconst() then refuses, as before).
 *
 * The rule log: such a fold - "met" in the original mode where it jumps
 * (op=<< or op=>>, n= the count's low word), "applied" in the corrected
 * mode where the count differs from the original's or the original jumps.
 *
 * State: active.
 */
#include "../c1port/c1.h"

long
rule_c1_07(int op, int32_t r)
{
	uint16_t lo = (uint16_t)r, hi = (uint16_t)((uint32_t)r >> 16);
	uint16_t orig = op == LSHIFT ? lo : hi;
	const char *name = op == LSHIFT ? "<<" : ">>";

	if (c1_mode != MUTOS_CORRECTED) {
		if (orig == 0) {
			c1_rule("C1-07", 0, NULL, NULL, "op=%s n=%u", name, lo);
			return -1;
		}
		return orig;
	}
	if (orig == 0 || orig != lo)
		c1_rule("C1-07", 1, NULL, NULL, "op=%s n=%u", name, lo);
	return lo > 32 ? 32 : lo;
}
