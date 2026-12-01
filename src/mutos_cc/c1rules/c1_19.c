/*
 * C1-19 - a floating function value pushed: its "register" is the
 * arguments' byte count (docs/MUTOS_ORIGINAL_BUGS.md, C1-19;
 * docs/RULES.md).
 *
 * Hook: rcexpr() (c1port/c10.c), a call whose value is floating, wanted
 * on the stack (sptab): the register rcexpr() is to return. rcexpr()
 * counts the bytes of the call's arguments in r (comarg()'s returns, for
 * popstk()), and for a floating value wanted through regtab returns 0;
 * through sptab it goes to fixup - "sub sp,*8" / "mov ax,sp" / "call
 * fstdp" - and returns r, still the byte count, as the register the value
 * was in. Nearly every caller ignores what sptab returns; ?: does not
 * (cexpr()): its second arm is compiled with the register the first
 * returned. With 2 bytes of arguments that is SI - a register variable's
 * once a function has two: "c ? dh(i) : ++i" as an argument overwrites
 * it, without a message -; with 8 bytes register 8, which the original
 * prints as the bytes behind regname[] (the port refuses there, C1-09's
 * check in rname()).
 *
 * The correction (the corrected mode): 0, as for the same value through
 * regtab - the register c1 says a floating value is in.
 *
 * The rule log: in the original mode, such a call with arguments ("met",
 * bytes=) - the value matters only where a ?: takes it, which the hook
 * does not see; in the corrected mode, every one ("applied").
 *
 * State: active.
 */
#include "../c1port/c1.h"

int
rule_c1_19(int r)
{
	if (r == 0)
		return r;
	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-19", 0, NULL, NULL, "bytes=%d", r);
		return r;
	}
	c1_rule("C1-19", 1, NULL, NULL, "bytes=%d", r);
	return 0;
}
