/*
 * C1-20 - 0 <= (a > b): a relation compared with 0 from the left folds by
 * the operator before the swap (docs/MUTOS_ORIGINAL_BUGS.md, C1-20;
 * docs/RULES.md).
 *
 * Hook: optim() (c1port/c12.c), the relations: the operator by which a
 * relation compared with the constant 0 is folded (C1-14's lines). optim()
 * puts the operand of the higher degree left - the constant 0 goes right
 * - and mirrors the operator in the tree (maprel[]: "0 <= r" is "r >= 0"),
 * but keeps the operator it read before in op, and the fold of a relation
 * compared with 0 switches on op. So "0 <= (a > b)" folds as "r <= 0",
 * to the relation reversed, a <= b, where C says 1; "0 > r" as "r > 0", to
 * r, where C says 0; "0 < r" as "r < 0", to 0 (C1-14's fold), where C says
 * r; "0 >= r" as "r >= 0", to 1, where C says !r. No message; with the
 * constant right, and for == and != (their own mirror), the fold is right.
 *
 * The correction (the corrected mode): the fold by the operator in the
 * tree, the mirrored one - C1-14's rule then keeps the relation's side
 * effects for "0 > r" and "0 <= r" as it does for "r < 0" and "r >= 0".
 *
 * The rule log: such a fold - "met" in the original mode, "applied" in the
 * corrected mode (op= the operator as written, folded= the one folded by).
 *
 * State: active.
 */
#include "../c1port/c1.h"

static const char *
relname(int op)
{
	switch (op) {
	case LESS:	return "<";
	case LESSEQ:	return "<=";
	case GREAT:	return ">";
	case GREATEQ:	return ">=";
	case LESSP:	return "<p";
	case LESSEQP:	return "<=p";
	case GREATP:	return ">p";
	case GREATQP:	return ">=p";
	}
	return "?";
}

int
rule_c1_20(int op, int now)
{
	if (op == now)
		return op;
	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-20", 0, NULL, NULL, "op=%s folded=%s", relname(op),
		    relname(now));
		return op;
	}
	c1_rule("C1-20", 1, NULL, NULL, "op=%s folded=%s", relname(op),
	    relname(now));
	return now;
}
