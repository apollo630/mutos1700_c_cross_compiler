/*
 * C1-22 - a field assignment's value: the row pops the value into the
 * address's register (docs/MUTOS_ORIGINAL_BUGS.md, C1-22; docs/RULES.md).
 *
 * Hook: cexpr() (c1port/c10.c), once a row is matched: the row's template
 * goes through the rule. A value assigned to a bit-field whose word is
 * reached through a computed address (an element t[i].f, p->f with p in
 * memory), the assignment's value used - x = (t[i].f = y + 1), an
 * argument, an operand -, matches regtab's row "%n*,n" of the field
 * assignment (FSELA, 35e8's third row): "KC" (the value, shifted into
 * place, pushed), "GB" (the word's address into R*), "and #(R*),~mask",
 * then "pop bx" / "or #(R*),bx" / "mov R,bx". R* is BX unless R is SI or
 * DI (cexpr()'s "R*: a base register other than SI or DI goes to BX"):
 * then the pop overwrites the address, and the value is or-ed into the
 * word at the value's own address - "pop bx" / "or _t(bx),bx". No
 * message; the field is left cleared, a word elsewhere changed. In a
 * function with register variables (R from DX down) every such value
 * meets it; the efftab row (3e40's "%n*,n") pops into AX and is right.
 *
 * The correction (the corrected mode): the row pops into AX, as the
 * efftab row does - "pop ax" / "or #(R*),ax" / "mov R,ax". AX is free
 * there: below R, or R itself when R* is BX (the address moved out of
 * it); with R* being R (SI or DI) R's value goes to AX's place as before.
 * The row is recognised by its text.
 *
 * The rule log: every match of the row - "met" in the original mode,
 * "applied" in the corrected mode (row=n*,n; where R* is SI or DI the
 * original's code was right and the corrected one is "pop ax" all the
 * same).
 *
 * State: active.
 */
#include "../c1port/c1.h"

#include <string.h>

/*
 * The row as c1tab.c holds it (s1742) and the corrected form: \243, \311,
 * \341 and \342 are '#', 'I', 'a' and 'b' after a tab (the 0200 bit); "KC"
 * is the value pushed, "GB" F*, "IB" R*, "IA" R, "Z" the field's mask.
 */
static const char row[] =
	"KCGBandC\243(IB),Z\npop\342x\norC\243(IB),bx\nmov\311A,bx\n";
static char fixed[] =
	"KCGBandC\243(IB),Z\npop\341x\norC\243(IB),ax\nmov\311A,ax\n";

char *
rule_c1_22(struct tnode *tree, char *tabstring)
{
	if (tree->op != FSELA || strcmp(tabstring, row) != 0)
		return tabstring;
	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-22", 0, NULL, NULL, "row=n*,n");
		return tabstring;
	}
	c1_rule("C1-22", 1, NULL, NULL, "row=n*,n");
	return fixed;
}
