/*
 * C1-23 - a bit-field's &= clears the word's other bits
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-23; docs/RULES.md).
 *
 * Hook: lvfield() (c1port/c12.c), an assignment operator on a field
 * compiled into one on the field's word w: the operator on w with the
 * value shifted into place, FSELR(x, (width, shift)) - ((x & m) << shift),
 * m the field's width in ones. That is right for |= and ^= (the bits
 * outside the field get 0, which changes nothing), and it was right for
 * v7's &=, which c0 wrote as =&~ (ASANDN, the PDP-11's bic) of the
 * complement. MUTOS's c0 and c1 have =& (ASAND) instead and keep the
 * value as it is: s.f &= x is w &= (x & m) << shift - every bit outside
 * the field cleared, the other fields of the word 0. "s.a &= 6" is
 * "and _s,*6.". No message.
 *
 * The correction (the corrected mode): the value with the bits outside
 * the field set - w &= ((x & m) << shift) | ~mask, the mask
 * ((1 << width) - 1) << shift; optim() folds it with a constant x
 * ("and _s,*-2." for s.a &= 6, a field of 3 bits at 0).
 *
 * The rule log: such an &= - "met" in the original mode, "applied" in the
 * corrected mode (mask=).
 *
 * State: active.
 */
#include "../c1port/c1.h"

void
rule_c1_23(struct tnode *t, struct tnode *ws)
{
	uint16_t mask;

	if (t->op != ASAND)
		return;
	mask = shl16((uint16_t)(shl16(1, ws->tr1->value) - 1), ws->tr2->value);
	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-23", 0, NULL, NULL, "mask=/%x", mask);
		return;
	}
	c1_rule("C1-23", 1, NULL, NULL, "mask=/%x", mask);
	t->tr2 = tnode(OR, UNSIGN, t->tr2, tconst((int16_t)~mask, INT));
}
