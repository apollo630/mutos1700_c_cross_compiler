/*
 * C1-04 - an assignment passed as a floating argument pops twice
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-04; docs/RULES.md).
 *
 * Hook: rcexpr() (c1port/c10.c), its second try: a tree that cexpr()
 * could not compile through the table asked for is compiled through
 * regtab, and the value then put where the table wants it ("fixup") -
 * for sptab, which pushes every argument of a call (comarg()), a
 * floating value is stored from the floating-point stack into the
 * argument's place with a pop ("sub sp,*8 / mov ax,sp / call fstdp").
 * The first try runs with fpkeep, rcexpr()'s nesting counter, raised;
 * the second does not. A floating assignment operator's row ends in the
 * code tables' "fstB1<R>", a store that pops (fstdp, fstsp) while fpkeep
 * is 0 and leaves the value on the stack (fstd, fsts) otherwise. So an
 * assignment pushed as an argument at the outermost level - "f =
 * half(d = 3.0)", "half(t[i] += 1.0)", "half(*p *= 2.0)" - stores with a
 * pop and pushes from the stack again: one value popped twice, the
 * argument whatever lay below it. c1's own model of the stack reports
 * "floating point stack underflow" where it goes below 0, not always
 * ("half(d = 3.0);" as a statement has no message); with an enclosing
 * evaluation (a conversion, "x = half(d = 3.0)", an operand) fpkeep is
 * raised and the code is right. An assignment to a name by += or -= is
 * hoisted out (sreorder(), C1-05's place) and the name pushed: right too.
 *
 * The correction (the corrected mode): the second try of a floating
 * assignment operator for sptab with fpkeep raised, as the first try -
 * the store keeps the value for the push ("fstd"), and c1's model counts
 * it. Every row whose store ends in R stores last, so its value is the
 * one on the stack; a row without R is not changed by fpkeep.
 *
 * The rule log: such a second try with fpkeep 0, compiled by a row -
 * "met" in the original mode, "applied" in the corrected mode (op= the
 * operator).
 *
 * State: active.
 */
#include "../c1port/c1.h"

static const char *
opname(int op)
{
	switch (op) {
	case ASSIGN:	return "=";
	case ASPLUS:	return "+=";
	case ASMINUS:	return "-=";
	case ASTIMES:	return "*=";
	case ASDIV:	return "/=";
	}
	return "?";
}

int
rule_c1_04(struct tnode *tree, struct table *table, int reg)
{
	int r;

	if (table != sptab || fpkeep != 0
	 || (tree->type != FLOAT && tree->type != DOUBLE)
	 || (opdope[tree->op] & ASSGOP) == 0)
		return cexpr(tree, regtab, reg);
	if (c1_mode != MUTOS_CORRECTED) {
		r = cexpr(tree, regtab, reg);
		if (r >= 0)
			c1_rule("C1-04", 0, NULL, NULL, "op=%s", opname(tree->op));
		return r;
	}
	fpkeep++;
	r = cexpr(tree, regtab, reg);
	fpkeep--;
	if (r >= 0)
		c1_rule("C1-04", 1, NULL, NULL, "op=%s", opname(tree->op));
	return r;
}
