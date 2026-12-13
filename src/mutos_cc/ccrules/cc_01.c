/*
 * CC-01 - a source's name runs past ts[] or its malloc() block
 * (docs/MUTOS_ORIGINAL_BUGS.md, CC-01; docs/RULES.md).
 *
 * Hook: copy() (ccport/cc.c, text 0eb2), before it copies a name. copy()
 * keeps the names cc makes - setsuf() copies every source's whole path,
 * once for the list of objects and once for each assembly; the temporary
 * names - in a buffer of CHSPACE + 50 = 1050 bytes, ts[] (data 22e8) or a
 * block from malloc(), and starts a new block only when, after a copy, tsp
 * has passed tsa + CHSPACE. So a name of 50 characters or more that starts
 * near the end runs past the buffer: out of ts[] into av[] (2702), where
 * the arguments of the next pass overwrite it - ld then gets a wrong name
 * ("!" where b.o belongs) -, then into clist[]; out of a block into the
 * header word of the block after it, which malloc() (text 189c) follows.
 * v7's own code.
 *
 * The correction (the corrected mode): a name that would not fit into
 * what is left of its buffer (its 0 included) gets a new block before the
 * copy - CHSPACE + 50 bytes as the original's, or the name's length if it
 * is longer. The check after the copy stays the original's, so that cc
 * takes its blocks as the original does wherever no name runs past one.
 *
 * The rule log: each such name - "met" in the original mode, "applied" in
 * the corrected one (len= the name's length, room= the bytes left).
 *
 * State: active.
 */
#include "../ccport/cc.h"
#include "ccrules.h"

int
rule_cc_01(uint16_t as)
{
	uint32_t n = 0, end = (uint32_t)rw(tsa) + CHSPACE + 50, size;
	uint16_t a;

	while (rb((uint16_t)(as + n)) != 0)
		n++;
	if ((uint32_t)rw(tsp) + n + 1 <= end)
		return 0;
	mutos_rulelog("cc", "CC-01", cc_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "len=%lu room=%ld", (unsigned long)n, (long)end - (long)rw(tsp));
	if (cc_mode != MUTOS_CORRECTED)
		return 0;
	size = n + 1 > CHSPACE + 50 ? n + 1 : CHSPACE + 50;
	if (size > 0xffff || (a = cc_malloc((uint16_t)size)) == 0)
		return 1;
	ww(tsa, a);
	ww(tsp, a);
	return 0;
}
