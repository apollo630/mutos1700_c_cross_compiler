/*
 * AS-15 - a name with a negative hash sum is hashed below the table
 * (docs/MUTOS_ORIGINAL_BUGS.md, AS-15; docs/RULES.md).
 *
 * Hook: as3.c's lookup(), the sum of a name's characters made a bucket.
 * lookup() (text 4138) sums each signed character times its place in an
 * int, which wraps for a long name, and takes the sum modulo 419 - a
 * negative sum gives a negative bucket, one of the 418 words below
 * hash[] (data 607c): what that word holds is taken for the first symbol of
 * the chain, and the new symbol's address is written over it.
 *
 * The correction (the corrected mode): the sum taken unsigned, so that
 * every bucket is one of the table's. A name whose sum is not negative has
 * the bucket it had.
 *
 * The rule log: each lookup whose bucket the original takes below the
 * table - "met" in the original mode, "applied" in the corrected mode
 * (sum= the sum, bucket= the original's). Whether the word below the
 * table changes the object depends on what it holds: the log has every
 * name hashed there.
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

int16_t
rule_as_15(int16_t h)
{
	int16_t b = (int16_t)(h % NHASH);

	if (b >= 0)
		return b;
	mutos_rulelog("as", "AS-15", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "line=%d sum=%d bucket=%d", RI(LINENO), h, b);
	return as_mode == MUTOS_CORRECTED ? (int16_t)((uint16_t)h % NHASH) : b;
}
