/*
 * C1-13 - a relation of two long constants: cmp of two immediates
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-13; docs/RULES.md).
 *
 * Hook: optim() (c1port/c12.c), at its label "constant": a relation
 * whose left operand is a long constant (LCON) and whose right one an int
 * constant (CON) - the long constant's ITOL dropped by optim() just
 * before, as for every nonnegative constant on the right of a relation.
 * Neither c0 nor c1 folds a relation of two long constants, and c1's long
 * comparison takes both as operands it can address: half by half, high
 * words first, each half of each constant printed as an immediate -
 * "if (-70000L < 100L)" is "cmp *-2.,*0" ... "cmp #-4464.,*100.". The
 * 8086 has no comparison of two immediates; the original as reports
 * "syntax error" for each such line (as mutos_as does), no message from
 * c1. The other forms of two long constants compile right: a long
 * constant on the right that is an LCON (a negative one, or one above
 * 32767) or an ITOL of a constant on the left is loaded into registers
 * first; the rule leaves them as the original does.
 *
 * The correction (the corrected mode): the relation folded as C computes
 * it - a node of its own, the int constant 1 or 0 (c1_relfold(): the
 * long values compared signed, as unsigned ones for the operators of
 * unsigned values and pointers, <p ...). The right constant is a long as
 * lconst() takes a CON: sign-extended for an int, zero-extended for an
 * unsigned - the ITOL dropped was of a value from 0 to 32767, so either
 * gives it. The operator is the one in the tree, after optim()'s swap
 * ("5 < -70000L" is "-70000L > 5").
 *
 * The rule log: such a relation - "met" in the original mode, "applied" in
 * the corrected mode (op= the operator, value= the constant, and the
 * accounting's labels=1: the long comparison numbers the labels it makes
 * from c1's counter, isn, and so do the statements after it - without it
 * theirs are numbered otherwise, docs/RULES.md, "The accounting").
 *
 * State: active.
 */
#include "../c1port/c1.h"

struct tnode *
rule_c1_13(struct tnode *tree)
{
	int32_t l, r;
	int v;

	if (tree->tr1->op != LCON || tree->tr2->op != CON)
		return 0;
	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-13", 0, NULL, NULL, "op=%s", c1_relname(tree->op));
		return 0;
	}
	l = lvalue(tree->tr1);
	if (tree->tr2->type == INT)
		r = tree->tr2->value;
	else
		r = (uint16_t)tree->tr2->value;
	v = c1_relfold(tree->op, l, r, 32);
	c1_rule("C1-13", 1, NULL, NULL, "op=%s value=%d labels=1",
	    c1_relname(tree->op), v);
	return tconst(v, INT);
}
