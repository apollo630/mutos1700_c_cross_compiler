/*
 * C1-17 - *p <<= e and *lp >>= 1: the rows name a register they never set
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-17; docs/RULES.md).
 *
 * Hook: cexpr() (c1port/c10.c), once a row is matched: the row's template
 * goes through the rule. Five rows of the shift assignments through a
 * pointer use a register their own first lines did not compute into:
 *   - "%n*,e" of =<< and =>> in regtab (rows 3b1c, 3bae) and in efftab
 *     and cctab (3e32, one list for both operators): "F*" (the address
 *     into R*), "S" (the count into R), then "mov cx,R1" - the count is
 *     read from R1, which nothing set, and S has overwritten R, the base
 *     where that is SI or DI. *p <<= i + j: "mov di,_p" / "mov di,_i" /
 *     "add di,_j" / "mov cx,si" / "sal (di),cl" - no message, wrong code.
 *     The row before (3b16, "%n*,e*") has "S*1" and "#2(R*1)": S1 is
 *     meant.
 *   - "%nl*,1" of =<< and =>> in regtab (3b40, 3bcc), a long shifted by
 *     1 through a pointer, as a value: "F*" (the address into R*), the
 *     shift on #1(R*), then the long read back through #1(R*1) - R1 is
 *     not set either: "mov di,(dx)" with R being DI, which the original
 *     as refuses ("Invalid index register"), register -1 with R being DX
 *     (C1-09's refusal). The rows after (3be4 on, "%nl*,c") compute the
 *     address with "F*1" and use R*1 throughout - meant here too: with
 *     the address in R* the first load would overwrite it.
 *
 * The correction (the corrected mode): the same rows with "S1" for "S",
 * and with "F*1" for "F*" and R*1 for R* in the shift - the forms of
 * their neighbours. The rows are recognised by their text.
 *
 * The rule log: every match of one of the five rows - "met" in the
 * original mode, "applied" in the corrected mode (op=, row=).
 *
 * State: active.
 */
#include "../c1port/c1.h"

#include <string.h>

/*
 * The rows as c1tab.c holds them, and the corrected forms: \243, \311 and
 * \343 are '#', 'I' and 'c' after a tab (the 0200 bit); "GB" is F*, "GJ"
 * F*1, "KA" S, "KI" S1, "IB" R*, "IJ" R*1, "II" R1, "IA" R.
 */
static const struct {
	const char	*row;
	const char	*name;
	char		*fixed;
} rows[] = {
	{ "GBKAmovD\343x,II\nMC\243(IB),cl\nmovC\311A,#(IB)\n", "n*,e",
	  (char *)"GBKImovD\343x,II\nMC\243(IB),cl\nmovC\311A,#(IB)\n" },
	{ "GBKAmovD\343x,II\nMC\243(IB),cl\n", "n*,e",
	  (char *)"GBKImovD\343x,II\nMC\243(IB),cl\n" },
	{ "GBM\243+2(IB),*1\nM'\243(IB),*1\nmov\311A,#(IJ)\nmov\311A+,#+2(IJ)\n",
	  "nl*,1",
	  (char *)"GJM\243+2(IJ),*1\nM'\243(IJ),*1\nmov\311A,#(IJ)\nmov\311A+,#+2(IJ)\n" },
	{ "GBM\243(IB),*1\nM'\243+2(IB),*1\nmov\311A,#(IJ)\nmov\311A+,#+2(IJ)\n",
	  "nl*,1",
	  (char *)"GJM\243(IJ),*1\nM'\243+2(IJ),*1\nmov\311A,#(IJ)\nmov\311A+,#+2(IJ)\n" },
};

char *
rule_c1_17(struct tnode *tree, char *tabstring)
{
	const char *op = tree->op == ASRSH ? ">>=" : "<<=";
	size_t i;

	for (i = 0; i < sizeof rows / sizeof rows[0]; i++) {
		if (strcmp(tabstring, rows[i].row) != 0)
			continue;
		if (c1_mode != MUTOS_CORRECTED) {
			c1_rule("C1-17", 0, NULL, NULL, "op=%s row=%s", op,
			    rows[i].name);
			return tabstring;
		}
		c1_rule("C1-17", 1, NULL, NULL, "op=%s row=%s", op, rows[i].name);
		return rows[i].fixed;
	}
	return tabstring;
}
