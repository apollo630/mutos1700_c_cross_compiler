/*
 * AS-05 - hlt is not found in the keyword table
 * (docs/MUTOS_ORIGINAL_BUGS.md, AS-05; docs/RULES.md).
 *
 * Hook: as3.c's lookop(), when its search found no word. lookop() (text
 * 3eca) searches the table (optab[], data 455c, 0x112 entries) by halving
 * its step, and the table is in alphabetical order but for three entries:
 * hlt stands between divb and f16add, fcomsp before fcoms, fstsp before
 * fstpt. A word the steps do not pass is not found: hlt and fcomsp are
 * missed, and each is then a name - a word of data referring to an
 * undefined external (AS-02). Robotron's kernel writes hlt as ".byte /f4"
 * in mch.s.
 *
 * The correction (the corrected mode): a word the search missed looked
 * for in the whole table, as if its entries stood in their places - hlt
 * is F4, fcomsp the 8087's word of the table.
 *
 * The rule log: each word of the table the search misses - "met" in the
 * original mode, "applied" in the corrected mode (line= the source line,
 * word= the word).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

uint16_t
rule_as_05(void)
{
	uint16_t p;
	char w[8];
	int i;

	for (p = OPTAB; p < OPTAB + 8 * NOPTAB; p += 8)
		if (c_strcmp(rw(p), NAME) == 0)
			break;
	if (p >= OPTAB + 8 * NOPTAB)
		return 0;
	for (i = 0; i < 7 && rb((uint16_t)(NAME + i)) != 0; i++)
		w[i] = (char)rb((uint16_t)(NAME + i));
	w[i] = '\0';
	mutos_rulelog("as", "AS-05", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "line=%d word=%s", RI(LINENO), w);
	return as_mode == MUTOS_CORRECTED ? p : 0;
}
