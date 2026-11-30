/*
 * C1-09 - the register "after" AX
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-09; docs/RULES.md).
 *
 * Hook: cexpr() (c1port/c10.c), once a row is matched: the row's template
 * goes through the rule. An unsigned converted to a long - an unsigned
 * converted to floating is LTOF of that (unoptim()) - takes regtab's row
 * 3c30 for op 58 (integer->long, "%nu,n"): "F1!" - the operand into R1,
 * the register below R, forced there - and "sub R,R", the high word 0.
 * Registers are handed out downwards and a long is the pair R1:R (R1 the
 * low word), so with R being AX (register 0) - an unsigned added to a
 * floating product, "d = (d * e) + u", gets AX for its conversion - R1 is
 * register -1, and the original prints regname[-1], the word before the
 * table: 118 bytes of libc.a's _ctype_ as a register name ("mov
 * <garbage>,ax"), which the assembler rejects. The port refuses there
 * (c1lib.c's rname()).
 *
 * The correction (the corrected mode): for that row with R being AX, the
 * pair DX:AX - "F1d" and "sub R,R", the operand into AX and DX cleared -,
 * the registers the next row (3c36, "%n,n": "F1d" / "cwd", a signed int)
 * uses for the same conversion in every context. With any other R the
 * row is left alone.
 *
 * The rule log: the row with R being AX - "met" in the original mode
 * (which then stops: the port refuses, so the entry is not written),
 * "applied" in the corrected mode.
 *
 * State: active.
 */
#include "../c1port/c1.h"

#include <string.h>

/* row 3c30 of regtab: "F1!" / "sub R,R" (\311: a tab with the 0200 bit) */
static const char unsigned_r1[] = "GI!sub\311A,IA\n";
/* the same in DX:AX: "F1d" / "sub R,R" - R is DX there */
static char unsigned_dxax[] = "GIdsub\311A,IA\n";

char *
rule_c1_09(struct tnode *tree, int reg, char *tabstring)
{
	if (tree->op != ITOL || reg != AX || strcmp(tabstring, unsigned_r1) != 0)
		return tabstring;
	if (c1_mode != MUTOS_CORRECTED) {
		c1_rule("C1-09", 0, NULL, NULL, NULL);
		return tabstring;
	}
	c1_rule("C1-09", 1, NULL, NULL, NULL);
	return unsigned_dxax;
}
