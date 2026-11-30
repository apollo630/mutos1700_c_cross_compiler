/*
 * C1-05 - hoisted += values left on the floating-point stack
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-05; docs/RULES.md).
 *
 * Hook: sreorder() (c1port/c10.c), where an operand that is an assignment
 * operator on a name - "d += ++w + ++y" in "x = (d += ++w + ++y) > 2.0" -
 * is hoisted: compiled for its effect (efftab) ahead of the expression,
 * and replaced in the tree by the name. The value of the hoisted
 * statement is not used: the expression reads the name again. A floating
 * store ends in the code tables' "fstB1<R>": the letter R makes it a
 * store with a pop (fstdp, fstsp) only while fpkeep, rcexpr()'s nesting
 * counter, is 0 - otherwise the value stays on the floating-point stack
 * (fstd, fsts) for an enclosing expression to use. A hoist from inside an
 * evaluation - a relation whose value is taken goes through cexpr() and
 * cbranch() into rcexpr() again, with fpkeep raised - keeps the value,
 * and nothing pops it: one slot of the runtime's floating-point stack
 * (eight of them, stacks.o) per execution, and one level of c1's model
 * of it per statement compiled ("Floating point stack overflow; simplify
 * expression" from the eighth).
 *
 * The correction (the corrected mode): a floating hoist is compiled as a
 * statement is, with fpkeep 0 - the store pops; fpkeep is restored after
 * it. What the hoisted statement's own operands keep for its computation
 * is kept as before (their rcexpr() raises fpkeep again).
 *
 * The rule log: a floating += or -= hoisted with fpkeep raised - "met" in
 * the original mode where its compilation left values on c1's model of
 * the stack (model= how many levels; the code keeps one value per store
 * of a row ending in R), "applied" in the corrected mode (op=+= or -=).
 * Which row the store takes is cexpr()'s choice, made inside: a row that
 * stores with a pop of its own ("d += w", the operand in memory) is the
 * same in both modes, and is logged "applied" all the same.
 *
 * State: active.
 */
#include "../c1port/c1.h"

void
rule_c1_05(struct tnode *p, int reg)
{
	int16_t keep = fpkeep, depth = fpdepth;
	const char *op = p->op == ASPLUS ? "+=" : "-=";

	if (keep == 0 || !isfloat(p) || (p->op != ASPLUS && p->op != ASMINUS)) {
		rcexpr(p, efftab, reg);
		return;
	}
	if (c1_mode != MUTOS_CORRECTED) {
		rcexpr(p, efftab, reg);
		if (fpdepth > depth)
			c1_rule("C1-05", 0, NULL, NULL, "op=%s model=%d", op,
			    fpdepth - depth);
		return;
	}
	fpkeep = 0;
	rcexpr(p, efftab, reg);
	fpkeep = keep;
	c1_rule("C1-05", 1, NULL, NULL, "op=%s", op);
}
