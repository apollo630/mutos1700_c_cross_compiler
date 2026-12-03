/*
 * AS-07 - an odd .data followed by .bss gives a short object
 * (docs/MUTOS_ORIGINAL_BUGS.md, AS-07; docs/RULES.md).
 *
 * Hook: as2.c's pass2(), where the text and the data are padded to a
 * word when their sizes are odd - each a byte of the segment and a word of
 * its relocation table. The original pads only when the last segment of
 * the source was not .bss (seg, the segment pass 2 ended in; nothing is
 * written in .bss, and the test is the one its writes are under). After a
 * .bss the pads are missing: the text's byte and the text's relocation
 * word become holes where something is written further on, the data's
 * relocation word is missing from the FILE that writes the symbols after
 * it - they start two bytes early -, and with nothing written further on
 * the object ends short.
 *
 * The correction (the corrected mode): the pads written whatever segment
 * came last - the segment returned is the text's, under which they are.
 *
 * The rule log: where the original's object differs - .bss last and an odd
 * data, or an odd text with no data and no symbol after it - "met" in the
 * original mode, "applied" in the corrected mode (text= and data= the
 * sizes, syms= the symbols).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

int16_t
rule_as_07(int16_t seg)
{
	uint16_t t = rw(TSIZE), d = rw(DSIZE);
	int16_t n = RI(NSYM);

	if (seg != 6 || !((d & 1) || ((t & 1) && d == 0 && n == 0)))
		return seg;
	mutos_rulelog("as", "AS-07", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "text=%u data=%u syms=%d", t, d, n);
	return as_mode == MUTOS_CORRECTED ? 2 : seg;
}
