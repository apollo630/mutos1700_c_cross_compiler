/*
 * C1-16 - a folded relation's 0 or 1 is c1's one node of that constant
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-16; docs/RULES.md).
 *
 * Hook: optim() (c1port/c12.c), the relations: where a relation compared
 * with 0 by < or >= is folded to 0 or 1 (C1-14's hook, whose result this
 * rule is given), the original returns the address of c1's static node
 * of the constant - czero or cone (c10.c) - into the tree. The rest of the
 * statement's optimization changes constant nodes in place (const_() folds
 * "c1 op c2" into the left one's value, a conversion or ~ of a constant
 * rewrites its node), and so the one 0 or 1 of c1 can be something else
 * from then on: cexpr() writes a relation's value with rcexpr(&czero) and
 * rcexpr(&cone), and optim() makes a shift by 2 into two shifts by &cone,
 * to the end of the file.
 *
 * The correction (the corrected mode): the tree gets a node of its own
 * with the constant - the constant itself, or the constant after C1-14's
 * comma - and czero and cone stay 0 and 1.
 *
 * The rule log: in the original mode "met" when, once the statement is
 * compiled, the static node is no longer its constant (now= its value) -
 * every statement from there on may be compiled with the changed node; in
 * the corrected mode "applied" when the node of its own has been changed
 * by then (the original's would have been), and always after C1-14's comma
 * (comma=1: in the original mode that statement folded the bare static
 * node, which the corrected tree no longer shows). The applied entry's
 * range runs to the end of c1's output (tail=1, docs/RULES.md, "The
 * accounting"): what the original's changed node does lies in the
 * statements after it.
 *
 * State: active.
 */
#include "../c1port/c1.h"

/* a constant node and the value it was made with */
struct watch {
	struct tnode *node;
	int16_t	value;
};

static	struct watch wzero = { &czero, 0 };
static	struct watch wone = { &cone, 1 };

/* whether the node is no longer the int constant it was made as */
static int
changed(const void *ctx, const char *text, size_t n, char *keys, size_t nkeys)
{
	const struct watch *w = ctx;
	const struct tnode *p = w->node;

	(void)text;
	(void)n;
	if (p->op == CON && p->type == INT && p->value == w->value)
		return 0;
	snprintf(keys, nkeys, "now=%s%d", p->op == CON ? "" : "op:",
	    p->op == CON ? p->value : p->op);
	return 1;
}

struct tnode *
rule_c1_16(struct tnode *t, int op)
{
	struct watch *w = op == LESS ? &wzero : &wone;
	struct tnode *copy;

	if (c1_mode != MUTOS_CORRECTED) {
		/* C1-14 returns the static node itself in the original mode */
		c1_rule("C1-16", 0, changed, w, "op=%s", op == LESS ? "<" : ">=");
		return t;
	}
	copy = getblk(sizeof(*copy));
	*copy = *w->node;
	copy->op = CON;
	copy->type = INT;
	copy->value = w->value;
	if (t == w->node) {
		w = getblk(sizeof(*w));
		w->node = copy;
		w->value = copy->value;
		c1_rule("C1-16", 1, changed, w, "op=%s tail=1",
		    op == LESS ? "<" : ">=");
		return copy;
	}
	/* C1-14's comma: (relation, constant) */
	if (t->op == SEQNC && t->tr2 == w->node)
		t->tr2 = copy;
	c1_rule("C1-16", 1, NULL, NULL, "op=%s comma=1 tail=1",
	    op == LESS ? "<" : ">=");
	return t;
}
