/*
 * C1-18 - a long *=, /=, %= of an element or a member reached by an
 * addition: no code table
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-18; docs/RULES.md).
 *
 * Hook: unoptim()'s AMPER case (c1port/c12.c), the address of a tree
 * optim() has made already. A long *=, /= or %= is a call of almul, aldiv
 * or alrem with the left operand's address: hardlongs() (text 5a68) wraps
 * the operand in & and optimizes it again - and unoptim() folds &*p to p.
 * But the operand has been through unoptim() before: an indirection
 * through an addition of a constant or of an external's address - an
 * element of an external array with a computed index, *(i * 4 + &a), an
 * element at a constant index through a pointer that is no register
 * variable, *(lp + 4), a long member through such a pointer, *(sp + 2) -
 * has become op 89 (STARC), the PLUS node itself typed as the element,
 * which the code tables address as "#(R)" with the name or the constant
 * as displacement. & of op 89 is neither folded nor in any code table:
 * "No code table for op: &" (exit status 1), and the call is written with
 * its first argument missing.
 *
 * The correction (the corrected mode): & of op 89 is the addition it was
 * made of - the node made PLUS again, typed as the address (the & node's
 * type, LONG + PTR) - which the code tables compute ("add di,#_a") and
 * push as the call's first argument. The node is the one unoptim() turned
 * into op 89, its operands optimized then; no other tree holds it.
 *
 * The rule log: each & of op 89 - "met" in the original mode, "applied" in
 * the corrected mode (the statement's out= range).
 *
 * State: active.
 */
#include "../c1port/c1.h"

int
rule_c1_18(struct tnode *amper, struct tnode *starc)
{
	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-18", 0, NULL, NULL, NULL);
		return 0;
	}
	c1_rule("C1-18", 1, NULL, NULL, NULL);
	starc->op = PLUS;
	starc->type = amper->type;
	return 1;
}
