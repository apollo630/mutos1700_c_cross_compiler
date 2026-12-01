/*
 * C1-09 - the register "after" AX
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-09; docs/RULES.md).
 *
 * Hook: rcexpr() (c1port/c10.c), on entry: the tree, the table and the
 * register it is to be compiled with. c1 hands out registers downwards -
 * rcexpr(tree, table, r) may use the registers r down to AX, the ones
 * above may hold values of the expression around it (or are register
 * variables, above nreg) - and a long is a pair: R, the high word, and
 * the register below it, the low word ("R+" in the tables; R1 in the
 * conversion's rows). Where a template is given AX and needs the register
 * below it - a long loaded or tested (the most common: "l ? a : b" in a
 * function with two register variables, where DX and AX are all there
 * is), an unsigned converted to a long ("F1!", row 3c30), a char
 * converted, a value taken over from AX by a template that then names
 * R1 - the original prints
 * regname[-1], the word before the table: 118 bytes of libc.a's _ctype_
 * as a register name, which the assembler rejects. The port refuses there
 * (c1lib.c's rname()). The registers come to AX from a few places: the
 * operand of the conversion to a long ("F1d", "F1!": into R1, which is AX
 * when R is DX), the second arm of ?: (the register the first arm left
 * its value in - AX after a product, a call, a floating operation), a
 * template that takes over the register its operand came back in, and a
 * function with register variables, which leaves DX and AX.
 *
 * The correction (the corrected mode): where the original would print a
 * register outside regname[], the tree is compiled with a higher register
 * instead, the registers between saved. rcexpr()'s tree is compiled under
 * an attempt (c1rules.c): what c1 writes, its counters and the tree can be
 * taken back. When the compilation reaches a register outside regname[],
 * the innermost attempt takes it all back, and its rule compiles the tree
 * with r2 = r+1, r+2, ... up to nreg: "push" of the registers r+1 to r2
 * (they may hold values of the expression around it), the tree with r2,
 * its value moved down to r (r:r-1 for a long) where a pop would
 * overwrite it, "pop" of the registers - through sptab the value is
 * pushed after the pops, a floating one from the floating-point stack.
 * Where that fails too, the next attempt out tries; with none left, the
 * port refuses as before. An attempt is taken where an alternative exists:
 * r below nreg, not through cctab (a long relation's branches leave the
 * tree, a pop after them would not be reached), and for a long value
 * through regtab, cregtab or sptab only with r from DX on (the pair r:r-1
 * must exist). So the output differs from the original's only where the
 * original prints a register outside regname[] - everywhere else the
 * attempt ends as the original's compilation does, byte for byte. The
 * saved registers may hold nothing (the operand of a conversion to a
 * long, whose DX is free): two instructions too many, not a wrong value.
 * The form of step F4's first correction - row 3c30 with R being AX - is
 * one of these: "push dx" / the conversion with DX:AX / "pop dx".
 *
 * The rule log: in the corrected mode, every tree compiled with a higher
 * register ("applied", reg= the register given, to= the one used). In the
 * original mode nothing: the port refuses where the rule would apply.
 *
 * State: active.
 */
#include "../c1port/c1.h"

/* the tree rcexpr() is entered with by this rule itself */
static struct tnode *self;

static int
isfltype(struct tnode *t)
{
	return t->type == FLOAT || t->type == DOUBLE;
}

/* the register rcexpr() is given as reg */
static int
decode(int reg)
{
	if (reg >= 0)
		return reg;
	return ~reg >= 020 ? ~reg - 020 : ~reg;
}

/* reg as rcexpr() is given it: ~r for recurf, 020 more for recurf 2 */
static int
encode(int reg, int r)
{
	if (reg >= 0)
		return r;
	return ~reg >= 020 ? ~(r + 020) : ~r;
}

/*
 * The tree computed with register r2 instead of r: the registers r+1 to
 * r2 pushed before and popped after, the value moved down into r
 * (r:r-1 for a long) where a pop would overwrite it; through sptab, the
 * value is pushed after that.
 */
static int
higher(struct tnode *tree, struct table *table, int reg, int r, int r2)
{
	struct table *t = table == sptab ? regtab : table;
	int i, res;

	for (i = r + 1; i <= r2; i++) {
		printf("push\t%s\n", regname[i]);
		nstack++;
	}
	self = tree;
	res = rcexpr(tree, t, encode(reg, r2));
	if (t != efftab && t != cctab && !isfltype(tree) && res > r) {
		movreg(res, r, tree);
		res = r;
	}
	for (i = r2; i > r; i--) {
		printf("pop\t%s\n", regname[i]);
		nstack--;
	}
	if (table == sptab) {
		if (tree->type == LONG) {
			printf("push\t%s\n", rname(res - 1));
			printf("push\t%s\n", rname(res));
			nstack += 2;
		} else if (isfltype(tree)) {
			printf("sub\tsp,*8\nmov\tax,sp\ncall\tfstdp\n");
			fpdepth--;
			nstack += 4;
		} else {
			printf("push\t%s\n", rname(res));
			nstack++;
		}
	}
	if (res > r)
		res = r;
	return res;
}

int
rule_c1_09(struct tnode *tree, struct table *table, int reg, int *rp)
{
	struct c1_attempt a;
	volatile int r2;
	const int r = decode(reg);

	if (c1_mode != MUTOS_CORRECTED || tree == 0)
		return 0;
	if (tree == self) {
		self = 0;
		return 0;
	}
	if (r >= nreg || r < 0 || table == cctab)
		return 0;
	if (tree->type == LONG && table != efftab && r < 1)
		return 0;
	c1_attempt_begin(&a, tree);
	if (setjmp(a.jb) == 0) {
		self = tree;
		*rp = rcexpr(tree, table, reg);
		c1_attempt_end(&a);
		return 1;
	}
	for (r2 = r + 1; r2 <= nreg; r2++) {
		c1_attempt_undo(&a);
		if (setjmp(a.jb) == 0) {
			*rp = higher(tree, table, reg, r, r2);
			c1_attempt_end(&a);
			c1_rule("C1-09", 1, NULL, NULL, "reg=%d to=%d", r, r2);
			return 1;
		}
	}
	c1_attempt_undo(&a);
	c1_attempt_end(&a);
	c1_badreg(a.reg);
	return 0;
}
