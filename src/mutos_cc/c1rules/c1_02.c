/*
 * C1-02 - e * 0 and e & 0 drop e's side effects
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-02; docs/RULES.md).
 *
 * Hook: acommute() (c1port/c12.c), where a product or an AND whose
 * constants fold to 0 returns that 0 in place of the whole list - the
 * other operands are not looked at (v7's c12.c). The original's path is
 * wrong when one of them has a side effect: an assignment, ++ or --, a
 * call.
 *
 * The correction (the corrected mode): the operands with a side effect
 * are kept, in their order, as a comma expression before the 0 - "(u =
 * 7, x) * 0" is "((u = 7, x), 0)", SEQNC nodes as c0 writes for a comma -,
 * and the operands without one are dropped, as the original drops them
 * all. A list without a side effect still folds to the 0.
 *
 * The rule log: such a list - "met" in the original mode (the 0 alone),
 * "applied" in the corrected mode (op=* or op=&).
 *
 * The test for a side effect and the comma expression are c1rules.c's
 * (c1_sideeffect(), c1_seqnc()), shared with C1-14 since step F4.
 *
 * State: active.
 */
#include "../c1port/c1.h"

struct tnode *
rule_c1_02(struct tnode *zero, int op, struct tnode **ops, int n)
{
	struct tnode *t;
	int i;

	for (i = 0; i < n; i++)
		if (c1_sideeffect(ops[i]))
			break;
	if (i == n)
		return zero;
	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-02", 0, NULL, NULL, "op=%s", op == AND ? "&" : "*");
		return zero;
	}
	t = zero;
	for (i = n - 1; i >= 0; i--)
		if (c1_sideeffect(ops[i]))
			t = c1_seqnc(ops[i], t);
	c1_rule("C1-02", 1, NULL, NULL, "op=%s", op == AND ? "&" : "*");
	return t;
}
