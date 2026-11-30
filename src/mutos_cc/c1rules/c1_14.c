/*
 * C1-14 - a relation compared with 0 by < or >= drops its side effects
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-14; docs/RULES.md).
 *
 * Hook: optim() (c1port/c12.c), the relations: a relation whose left
 * operand is a relation and whose right is the constant 0 is replaced -
 * "== 0" and "<= 0" by the inner relation reversed, "!= 0" and "> 0" by
 * the inner relation, "< 0" by the constant 0 (czero) and ">= 0" by 1
 * (cone). A relation's value is 0 or 1, so the constants are right, but
 * the inner relation is not evaluated: an assignment, ++ or --, or a call
 * in it is lost ("t = ((u = 6) != 7) < 0" leaves u). v7's c1 has the same
 * lines.
 *
 * The correction (the corrected mode): when the inner relation has a side
 * effect (c1_sideeffect(), as C1-02's test), it is kept before the
 * constant as a comma expression - "((u = 6) != 7) < 0" is "((u = 6) !=
 * 7, 0)", a SEQNC node as c0 writes for a comma (c1_seqnc()) -, which c1
 * compiles as it compiles that comma in C: the relation computed for its
 * effects, then the constant. A relation without a side effect still folds
 * to the constant, as in the original.
 *
 * The rule log: such a relation - "met" in the original mode (the
 * constant alone), "applied" in the corrected mode (op=< or op=>=).
 *
 * State: active.
 */
#include "../c1port/c1.h"

struct tnode *
rule_c1_14(struct tnode *rel, struct tnode *con, int op)
{
	const char *name = op == LESS ? "<" : ">=";

	if (!c1_sideeffect(rel))
		return con;
	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-14", 0, NULL, NULL, "op=%s", name);
		return con;
	}
	c1_rule("C1-14", 1, NULL, NULL, "op=%s", name);
	return c1_seqnc(rel, con);
}
