/*
 * C1-21 - a bit-field's +=, -=, ++ and -- carry into the bits above it
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-21; docs/RULES.md).
 *
 * Hook: lvfield() (c1port/c12.c), an assignment operator on a field
 * compiled into one on the field's word w: += and ++ (-= and --) add
 * (subtract) the value shifted into place, D = (x & m) << shift, m the
 * field's width in ones, to the whole word - "add _s,*8." for s.b++, b a
 * field of 5 bits at bit 3. Where the field's new value does not fit -
 * it wraps, as an unsigned field does (c0 types every field unsigned) -
 * the carry (the borrow) goes on into the bit above the field: the next
 * field, or the padding, changes by one. s.b = 31; s.b += 1 leaves b 0
 * and adds 1 to the field above it. No message. A field that ends at bit
 * 15 has no bit above it in the word: the carry leaves the word, and the
 * original's code is right there.
 *
 * The correction (the corrected mode), for a field below bit 15: the
 * word changes only in the field's bits - w ^= ((w + D) ^ w) & mask
 * (w - D for -= and --), mask the field's bits: the sum's bits where the
 * field is, the word's own elsewhere; no bit below the field changes
 * either, D having none there. The value is the field's new value
 * (lvfield()'s FSELT reads the field of the word the ^= leaves), for
 * x++ and x-- the old one: the field of that word minus D (plus D for
 * --) - it costs the instructions of that subtraction and of the value
 * also where nothing uses it (s.f++ as a statement), lvfield() not
 * knowing. w is read twice and written: where its address has no side
 * effect the reads are copies of w (c1_copy()); where it has one
 * (p++->f += 2), the address is computed once into a register, a pin
 * (c1rules.c, as for C1-11). A function whose two register variables are
 * both named in the tree leaves no register for a pin: there the
 * original's code stays (logged "met").
 *
 * The rule log: such an operator on a field below bit 15 - "met" in the
 * original mode (op=, pin=1 where the address has a side effect),
 * "applied" in the corrected mode (op=, pin=1 where the address is
 * pinned); "met" in the corrected mode where no register is left for a
 * pin (op=, pin=none).
 *
 * State: active.
 */
#include "../c1port/c1.h"

/* the word w, once more: a copy, or the pin's register */
static struct tnode *
word(struct tnode *w, struct tnode *a)
{
	if (a == 0)
		return c1_copy(w);
	return tnode(STAR, w->type, c1_pinname(a->type), 0);
}

struct tnode *
rule_c1_21(struct tnode *t, struct tnode *ws)
{
	int width = ws->tr1->value, shift = ws->tr2->value;
	struct tnode *w = t->tr1, *d = t->tr2, *a = 0, *p = 0, *w1, *x, *r;
	const char *name;
	int add, post, pin;
	uint16_t mask;

	switch (t->op) {
	case ASPLUS:	name = "+=";	add = 1; post = 0; break;
	case ASMINUS:	name = "-=";	add = 0; post = 0; break;
	case INCBEF:	name = "++x";	add = 1; post = 0; break;
	case DECBEF:	name = "--x";	add = 0; post = 0; break;
	case INCAFT:	name = "x++";	add = 1; post = 1; break;
	case DECAFT:	name = "x--";	add = 0; post = 1; break;
	default:
		return 0;
	}
	if (shift + width >= 16)
		return 0;
	pin = c1_sideeffect(w);
	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-21", 0, NULL, NULL, "op=%s%s", name, pin ? " pin=1" : "");
		return 0;
	}
	if (pin && (w->op != STAR || !c1_pinnable(t))) {
		c1_rule("C1-21", 0, NULL, NULL, "op=%s pin=none", name);
		return 0;
	}
	c1_rule("C1-21", 1, NULL, NULL, "op=%s%s", name, pin ? " pin=1" : "");
	mask = shl16((uint16_t)(shl16(1, width) - 1), shift);
	if (pin) {
		a = w->tr1;
		p = c1_pinname(a->type);
		w1 = word(w, a);
	} else
		w1 = w;
	/* w ^= ((w + D) ^ w) & mask */
	x = tnode(add ? PLUS : MINUS, UNSIGN, word(w, a), d);
	x = tnode(AND, UNSIGN, tnode(EXOR, UNSIGN, x, word(w, a)),
	    tconst((int16_t)mask, INT));
	x = tnode(ASXOR, t->type, w1, x);
	/* x++, x--: the old value, the field of the new word -+ D */
	if (post)
		x = tnode(add ? MINUS : PLUS, UNSIGN, x, c1_copy(d));
	r = optim(tnode(FSELT, UNSIGN, x, ws));
	if (pin)
		r->tr1 = c1_pinned(p, a, r->tr1);
	return r;
}
