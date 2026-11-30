/*
 * C1-15 - a signed comparison with 0 of a shift branches on an undefined
 * flag (docs/MUTOS_ORIGINAL_BUGS.md, C1-15; docs/RULES.md).
 *
 * Hook: cbranch() (c1port/c11.c), before a relation is compiled through
 * cctab. For a relation with 0, rcexpr() compiles only the left operand
 * through cctab, and for a shift that is the row of C1-01's list 40c2:
 * compute the shift (through cregtab, without a test) and branch on the
 * flags its last instruction left - right for == and != (the zero flag),
 * but <, <=, > and >= branch with blt, ble, bgt or bge on the sign flag
 * against the overflow flag, which the 8086 (and the V30) leaves undefined
 * after a shift by more than one bit: "sar di,cl" with CX 3 (or, under
 * -1, V30-SHIFT's "sar di,*3."). A shift by 1 defines the flag, a count of
 * 2 is two shifts by 1 (optim()), a count of 0 is folded, and a shift by a
 * count that is not a constant ends in "or r,r" in the corrected mode
 * already (C1-01) - what is left is a shift by a constant other than 0, 1
 * and 2.
 *
 * The correction (the corrected mode): for such a relation - <, <=, > or
 * >= of an int shift by a constant count other than 1 with 0 - the shift
 * is computed as the row computes it (rcexpr() through cregtab, the
 * register the row would use) and tested with "or r,r", the test rcexpr()
 * appends where cctab has no row, and C1-01's correction for a variable
 * count: the sign flag is the value's, the overflow flag 0. cbranch()
 * then branches as before. == and != keep the original's code.
 *
 * The rule log: such a relation - "met" in the original mode, "applied"
 * in the corrected mode (op= the relation, n= the count).
 *
 * State: active.
 */
#include "../c1port/c1.h"

int
rule_c1_15(struct tnode *tree, int reg)
{
	struct tnode *sh;
	const char *op;
	int r;

	switch (tree->op) {
	case LESS:
		op = "<";
		break;
	case LESSEQ:
		op = "<=";
		break;
	case GREAT:
		op = ">";
		break;
	case GREATEQ:
		op = ">=";
		break;
	default:
		return 0;
	}
	if (tree->tr2 == 0 || tree->tr2->op != CON || tree->tr2->value != 0)
		return 0;
	sh = tree->tr1;
	if (sh == 0 || (sh->op != LSHIFT && sh->op != RSHIFT)
	 || (sh->type != INT && sh->type != CHAR)
	 || sh->tr2 == 0 || sh->tr2->op != CON || sh->tr2->value == 1)
		return 0;
	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-15", 0, NULL, NULL, "op=%s n=%d", op, sh->tr2->value);
		return 0;
	}
	c1_rule("C1-15", 1, NULL, NULL, "op=%s n=%d", op, sh->tr2->value);
	r = rcexpr(sh, cregtab, reg);
	printf(sh->type == CHAR ? "orb" : "or");
	printf("\t%s,%s\n", rname(r), rname(r));
	return 1;
}
