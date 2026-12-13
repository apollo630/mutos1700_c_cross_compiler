/*
 * LD-10 - -D without -i pads the data by the text's size too little
 * (docs/MUTOS_ORIGINAL_BUGS.md, LD-10; docs/RULES.md).
 *
 * Hook: endload() (ld.c), pass 2's -D: the zero words that make the data
 * as long as -D's number. Pass 1 takes the number as the size of the data
 * so far (main(), text 031e..0344: dsize = num); pass 2 (text 0540..0568)
 * writes zero words while dorigin < num - but dorigin is the address of
 * the next data byte, which starts at the end of the text without -i
 * (middle(), text 0d05: dorigin = tsize). So pass 2 writes the text's size
 * fewer bytes than pass 1 counted: the data of the objects after -D is
 * written that much early, and their data symbols, defined in pass 1 at
 * the right place, no longer match what pass 2 computes ("Multiply
 * defined", exit status 1); after the last object the output is the
 * text's size shorter than its header says. v7's own code; its manual and
 * MUTOS's ld(1) mean the size. With -i (and with -r, this port's
 * extension) the data starts at 0 and the two agree.
 *
 * The correction (the corrected mode): the pad ends where the data so far
 * - dorigin less the data's origin, as middle() set it - reaches the
 * number, compared unsigned: data addresses after a text of 32K or more
 * are no negative numbers. The hook gets the number and returns where
 * dorigin is to end; the original's end is worked out the original's
 * way, word by word, so that the original mode pads as it always did.
 *
 * The rule log: each -D whose pad the correction changes - "met" in the
 * original mode, "applied" in the corrected one (D= the number, text= the
 * data's origin, pad= the bytes the original writes, size= the bytes
 * written in the corrected mode). In the corrected mode the output's
 * bytes change: the pad, and every data byte and address after it
 * (bytes=1).
 *
 * State: active.
 */
#include "ldrules.h"
#include "../ld.h"

uint16_t
rule_ld_10(int16_t num)
{
	uint16_t orig = dorigin, fixed = dorigin, origin;

	/* the original's loop: while ((int16_t)dorigin < num) dorigin += 2 */
	while ((int16_t)orig < num)
		orig = (uint16_t)(orig + 2);
	/* the data's origin, as middle() set it */
	origin = (x_rflag || iflag) ? 0 : tsize;
	if (nflag && !x_rflag && !iflag)
		origin = (uint16_t)((tsize + 07777) & ~07777);
	while ((uint16_t)(fixed - origin) < (uint16_t)num)
		fixed = (uint16_t)(fixed + 2);
	if (orig == fixed)
		return orig;
	mutos_rulelog("ld", "LD-10", ld_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "D=%d text=%u pad=%u size=%u%s", num, (unsigned)origin,
	    (unsigned)(uint16_t)(orig - dorigin), (unsigned)(uint16_t)(fixed - dorigin),
	    ld_mode == MUTOS_CORRECTED ? " bytes=1" : "");
	return ld_mode == MUTOS_CORRECTED ? fixed : orig;
}
