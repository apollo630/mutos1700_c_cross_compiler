/*
 * C1-24 - y = (*p += 1): the row never computes the address
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-24; docs/RULES.md).
 *
 * Hook: cexpr() (c1port/c10.c), once a row is matched: the row's template
 * goes through the rule. An assignment operator whose value is used
 * (regtab: an assignment's right side, an operand, an argument) on an
 * lvalue reached through a computed address - *p, p->m, a[i] - matches,
 * for +=, &=, |= and ^= by a constant, the rows "%nw*,c" and "%nb*,c"
 * (38cc, 38d2), for -= by an addressable operand (a constant, a name) -
 * =- has no row for a constant - "%nw*,aw", "%nb*,ab", "%nw*,ab",
 * "%nb*,aw" (39xx). All six are one template (s1dc1): "M #(R*),B" /
 * "mov R,#(R*)" - without the "F*" ("GB") that every other row of an
 * indirect operand begins with, the one that computes the address into
 * R* (R, or BX unless R is SI or DI). So the operation goes through
 * whatever R holds: y = (*p += 1) is "add (di),*1." / "mov di,(di)",
 * p never loaded. No message. The rows' neighbours ("%nw*,aw" of =+,
 * 38d8 on) have it: "F*" / "mov ax,A2" / "M #(R*),ax" / "mov R,#(R*)".
 * As a statement (efftab) or a condition (cctab) the operators take rows
 * of their own and are right.
 *
 * The correction (the corrected mode): for +=, &=, |=, ^= by a constant
 * the row with "F*" before it - "GB" / "M #(R*),B" / "mov R,#(R*)"; for
 * -= the neighbour's form, the operand through AX (a name in memory has
 * no memory-to-memory form) - "GB" / "mov ax,B" / "M #(R*),ax" /
 * "mov R,#(R*)". The template is recognised by its text.
 *
 * The rule log: every match of the template - "met" in the original mode,
 * "applied" in the corrected mode (op=, row=n*,c or n*,a).
 *
 * State: active.
 */
#include "../c1port/c1.h"

#include <string.h>

/*
 * The template as c1tab.c holds it (s1dc1) and the corrected forms - the
 * second is s1dd9, the neighbouring row's: \243, \311 and \341 are '#',
 * 'I' and 'a' after a tab (the 0200 bit); "GB" is F*, "IB" R*, "IA" R,
 * "B" the second operand's address, "M" the operator, "L" a byte's b.
 */
static const char row[] = "ML\243(IB),B\nmovL\311A,#(IB)\n";
static char byconst[] = "GBML\243(IB),B\nmovL\311A,#(IB)\n";
static char throughax[] = "GBmovL\341x,B\nML\243(IB),ax\nmovL\311A,#(IB)\n";

char *
rule_c1_24(struct tnode *tree, char *tabstring)
{
	const char *op;

	if (strcmp(tabstring, row) != 0)
		return tabstring;
	switch (tree->op) {
	case ASPLUS:	op = "+=";	break;
	case ASMINUS:	op = "-=";	break;
	case ASAND:	op = "&=";	break;
	case ASOR:	op = "|=";	break;
	case ASXOR:	op = "^=";	break;
	default:	op = "?";	break;
	}
	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-24", 0, NULL, NULL, "op=%s row=%s", op,
		    tree->op == ASMINUS ? "n*,a" : "n*,c");
		return tabstring;
	}
	c1_rule("C1-24", 1, NULL, NULL, "op=%s row=%s", op,
	    tree->op == ASMINUS ? "n*,a" : "n*,c");
	return tree->op == ASMINUS ? throughax : byconst;
}
