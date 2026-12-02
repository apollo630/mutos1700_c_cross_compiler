/*
 * C1-11 - bit-field *=, /=, %=, <<=, >>=
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-11; docs/RULES.md).
 *
 * Hook: optim() (c1port/c12.c), a binary tree whose left operand is a
 * bit-field, right before optim() hands an assignment operator on a field
 * to lvfield(). A field s.f is FSEL(w, (width, shift)), w the word that
 * holds it (c0 types it unsigned); lvfield() compiles an assignment
 * operator on it into an operation on w itself: = through FSELA (the
 * field's bits cleared, the value's or-ed in), +=, -=, &=, |=, ^=, ++ and
 * -- by the operator on w with the value shifted into place (FSELR). For
 * *= and <<= it has no such form and reports "Unimplemented field
 * operator" (twice: optim() meets the tree again when it is compiled),
 * then "No code table for op: =*" ("=<<"); /=, %= and >>= never reach
 * it - optim() has made them the unsigned ASUDIV, ASUMOD, ASULSH (the
 * field is unsigned), whose opdope[] has no LVALUE - and the code tables
 * have no row for them: "No code table for op 118" ("op 120", "op: >>"
 * - by 2**n a shift already). Exit status 1.
 *
 * The correction (the corrected mode): s.f op= x is compiled as
 * s.f = s.f op x - lvfield()'s = with the field read as c0 writes a
 * field's value (FSEL), op the operator without the assignment (the
 * unsigned one where optim() made it unsigned), the type the tree's. The
 * value is the field's new value, as of every assignment to a field.
 * w is read and written: where its address has no side effect, the
 * field read is a copy of w (c1_copy()); where it has one (p++->f,
 * f()->f), the address is computed once into a register - a pin
 * (c1rules.c): SI or DI, one the tree does not name - and both the read
 * and the write go through it. A function whose two register variables
 * are both named in the tree leaves no register for a pin: there the
 * original's messages stay (logged "met").
 *
 * The rule log: such an operator on a field - "met" in the original mode
 * (op=, pin=1 where the address has a side effect; at each optim() of the
 * tree), "applied" in the corrected mode (op=, pin=1 where the address
 * is pinned); "met" in the corrected mode where no register is left for
 * a pin (op=, pin=none).
 *
 * State: active.
 */
#include "../c1port/c1.h"

/* the operator without the assignment (0: none of this rule's), its name */
static int
plainop(int op, const char **name)
{
	switch (op) {
	case ASTIMES:	*name = "*=";	return TIMES;
	case ASDIV:	*name = "/=";	return DIVIDE;
	case ASUDIV:	*name = "/=u";	return UDIV;
	case ASMOD:	*name = "%=";	return MOD;
	case ASUMOD:	*name = "%=u";	return UMOD;
	case ASLSH:	*name = "<<=";	return LSHIFT;
	case ASRSH:	*name = ">>=";	return RSHIFT;
	case ASULSH:	*name = ">>=u";	return ULSH;
	}
	return 0;
}

/*
 * The field of f (FSEL) in the word w: getree()'s FSEL - a unary node
 * whose tr2 is the (width, shift) pair, here a copy of f's
 */
static struct tnode *
field(struct tnode *f, struct tnode *w)
{
	struct tnode *t = tnode(FSEL, f->type, w, 0);

	t->tr2 = c1_copy(f->tr2);
	return t;
}

struct tnode *
rule_c1_11(struct tnode *t)
{
	const char *name = "";
	int op = plainop(t->op, &name);
	struct tnode *f, *w, *rd, *wr, *p, *a;
	int pin;

	if (op == 0)
		return 0;
	f = t->tr1;
	w = f->tr1;
	pin = c1_sideeffect(w);
	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-11", 0, NULL, NULL, "op=%s%s", name, pin ? " pin=1" : "");
		return 0;
	}
	if (pin && (w->op != STAR || !c1_pinnable(t))) {
		c1_rule("C1-11", 0, NULL, NULL, "op=%s pin=none", name);
		return 0;
	}
	c1_rule("C1-11", 1, NULL, NULL, "op=%s%s", name, pin ? " pin=1" : "");
	if (!pin) {
		/* s.f = s.f op x */
		rd = field(f, c1_copy(w));
		return optim(tnode(ASSIGN, t->type, f,
		    tnode(op, t->type, rd, t->tr2)));
	}
	/* (P = a, (*P).f = (*P).f op x) */
	a = w->tr1;
	p = c1_pinname(a->type);
	wr = field(f, tnode(STAR, w->type, c1_pinname(a->type), 0));
	rd = field(f, tnode(STAR, w->type, c1_pinname(a->type), 0));
	t = optim(tnode(ASSIGN, t->type, wr, tnode(op, t->type, rd, t->tr2)));
	/* lvfield()'s FSELT(FSELA(...), (width, shift)): the pin inside it */
	if (t->op != FSELT)
		c1trap("C1-11: a field's assignment is not FSELT");
	t->tr1 = c1_pinned(p, a, t->tr1);
	return t;
}
