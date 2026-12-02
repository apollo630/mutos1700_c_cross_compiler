/*
 * C1-12 - a relation of two int constants: "C error: const"
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-12; docs/RULES.md).
 *
 * Hook: optim() (c1port/c12.c), at its label "constant", where a binary
 * operator of two int constants (CON) is folded by const_(). c0 folds a
 * relation of two constants itself, so v7's c1 never meets one, and
 * const_() has no case for a relation: it reports "C error: const" and
 * leaves the left constant, which optim() returns in place of the
 * relation. A relation of two constants reaches it all the same where c1
 * makes an operand a constant that c0 did not: (int)100L, an LTOI of a
 * long constant (unoptim()), and x * 0 (acommute(), C1-02's path) - "x =
 * ((int)100L <= 13)" stores 100, "if ((x * 0) == 0)" tests the 0. The
 * message gives c1 the exit status 1; the .s is written whole.
 *
 * The correction (the corrected mode): the relation folded as C computes
 * it - a node of its own, the int constant 1 or 0 (c1_relfold(): the two
 * values compared as ints, as unsigned ones for the operators of unsigned
 * values and pointers, <p ...). Not the left operand changed in place, as
 * const_() does: that node may be one another tree uses (C1-16). optim()
 * puts no constant left of another (a swap needs a name or a higher
 * degree), so the operator in the tree is the one read.
 *
 * The rule log: such a relation - "met" in the original mode, "applied" in
 * the corrected mode (op= the operator, value= the constant).
 *
 * State: active.
 */
#include "../c1port/c1.h"

struct tnode *
rule_c1_12(struct tnode *tree)
{
	int v = c1_relfold(tree->op, tree->tr1->value, tree->tr2->value, 16);

	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-12", 0, NULL, NULL, "op=%s", c1_relname(tree->op));
		return 0;
	}
	c1_rule("C1-12", 1, NULL, NULL, "op=%s value=%d", c1_relname(tree->op), v);
	return tconst(v, INT);
}
