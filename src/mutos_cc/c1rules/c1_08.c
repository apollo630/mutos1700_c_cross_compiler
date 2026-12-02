/*
 * C1-08 - longrel() overwrites the saved xzero
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-08; docs/RULES.md).
 *
 * Hook: cbranch() (c1port/c11.c), its call of longrel() for a long value
 * or a relation of longs - the rule makes the call. longrel() keeps the
 * long comparison's state for xlongrel() - xlab1, xlab2, xop and xzero
 * (whether the right operand is the constant 0) - in globals, which it
 * saves on entry and restores on return, since a long comparison's
 * operands may hold one of their own ("l > ((l & m) ? m : 7L)": the ?:'s
 * condition is compiled while the outer comparison's row computes its
 * operands). Where cctab has no row for the tree - a long value tested,
 * such as "l & m" - longrel() tests the value word by word and makes a
 * label for it, and the original keeps that label's number in the
 * variable that holds the saved xzero (text 2f83). So xzero comes back as
 * a label number, and the enclosing comparison's row, whose operands are
 * computed before its branches ('X'), has xlongrel() index lrtab[] with
 * it, far outside the table: the original reads c1's data segment there,
 * the port refuses ("xlongrel() reads outside lrtab[]"). An enclosing
 * comparison without a row (longrel()'s word-by-word test itself) reads
 * no xzero, and longrel() sets xzero anew on entry, so the label is read
 * nowhere else - a long relation's 'X' outside longrel() has xop 0, which
 * the port refuses in either mode.
 *
 * The correction (the corrected mode): xzero restored after longrel() to
 * what it was before the call - what longrel() restores itself where it
 * makes no label, and what its saved copy held before the label overwrote
 * it. Nested comparisons are corrected each at its own call.
 *
 * The rule log: a comparison compiled by a row while one inside it left a
 * label in xzero - "met" in the original mode, "applied" in the corrected
 * mode (label= the number). The original's row reads the label there and
 * the port refuses - before the statement's entries are written, so that
 * a "met" entry is seen only where the row has no branch of xlongrel()
 * after the label was left (a long value tested, "x ^= ..." - seen once
 * in 4,000 programs of tests/realbin/c1fuzz.py's generator); the code is
 * the same in both modes there. A label left where no row of an enclosing
 * comparison follows changes nothing, and is not logged.
 *
 * State: active.
 */
#include "../c1port/c1.h"

/* labels left in xzero by longrel() so far, and the last one */
static	long	nstale;
static	int16_t	lastlabel;

void
rule_c1_08(struct tnode *tree, int lbl, int cond, int reg)
{
	int16_t saved = xzero;
	long before = nstale;

	longrel(tree, lbl, cond, reg);
	if (xzero != saved) {
		/* a label of longrel()'s own, read by an enclosing comparison */
		nstale++;
		lastlabel = xzero;
		if (c1_mode == MUTOS_CORRECTED)
			xzero = saved;
		return;
	}
	if (nstale == before)
		return;
	/* this comparison's row read xzero after one inside it left a label */
	c1_rule("C1-08", c1_mode == MUTOS_CORRECTED, NULL, NULL, "label=%d",
	    lastlabel);
}
