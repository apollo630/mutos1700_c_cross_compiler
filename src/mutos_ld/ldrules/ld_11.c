/*
 * LD-11 - an object that ends where one of its parts begins
 * (docs/MUTOS_ORIGINAL_BUGS.md, LD-11; docs/RULES.md).
 *
 * Hook: readhdr() (ld.c, text 1f34), an object's header just read - in
 * pass 1, for each object and each archive member looked at, before
 * anything of the object is used. ld reads each part of an object - the
 * text, the data, their relocation, the symbols - through dseek() (text
 * 188a), which reads the 512-byte block the part starts in; when the file
 * ends at or before that place the read gives no word for it, and dseek()
 * sets the stream's size to 0 ("if ((sp->nibuf = p->nibuf - o) <= 0)
 * sp->size = 0"), so that the loops of load1(), load2() and load2td() read
 * nothing. get() says "Premature EOF" only when a stream runs out after it
 * began. So an object cut where one of its parts begins - the 16 bytes of
 * its header alone, say - links without a message: its text and data are
 * missing from the output, its symbols from the table. v7's own code.
 * (dseek() may not report it itself: ld finds the end of an archive and
 * of a file of no words that way.)
 *
 * The correction (the corrected mode): the parts the header names - each
 * of a size other than 0, at the places load2() reads them, the
 * relocation only where the header does not say there is none - are
 * compared with the file's length; one that starts at or past its last
 * word is "Premature EOF", as a part cut short is: error level 2, exit
 * status 4, no output left. A part that starts before the end and is cut
 * short is the original's "Premature EOF" already.
 *
 * The rule log: each object with such a part - "met" in the original mode,
 * "applied" in the corrected one (part= the first such part, words= the
 * file's length in words).
 *
 * State: active.
 */
#include "ldrules.h"
#include "../ld.h"

int
rule_ld_11(int32_t loc)
{
	static const char *const names[] = {
		"text", "data", "text-relocation", "data-relocation", "symbols"
	};
	int32_t t = (int16_t)f_tsize, d = (int16_t)f_dsize, at[5];
	uint16_t size[5];
	int32_t words, len;
	int i, noreloc = (f_relflg & RELFLG) == 1;	/* the header says none */

	len = sys_fstat_size(infil);
	if (len < 0)
		return 0;
	words = len >> 1;
	loc += HDRSZ / 2;			/* in words, as load2() counts */
	at[0] = loc;
	size[0] = f_tsize;
	at[1] = loc + (int32_t)(int16_t)((uint16_t)f_tsize >> 1 & 077777);
	size[1] = f_dsize;
	at[2] = loc + (int32_t)(int16_t)((uint16_t)(f_tsize + f_dsize) >> 1 & 077777);
	size[2] = f_tsize;
	at[3] = loc + t + (int32_t)(int16_t)((uint16_t)f_dsize >> 1 & 077777);
	size[3] = f_dsize;
	at[4] = loc + t + d;
	size[4] = f_ssize;
	for (i = 0; i < 5; i++) {
		if (noreloc && (i == 2 || i == 3))
			continue;
		if (size[i] != 0 && at[i] >= words)
			break;
	}
	if (i == 5)
		return 0;
	mutos_rulelog("ld", "LD-11", ld_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "part=%s words=%ld", names[i], (long)words);
	return ld_mode == MUTOS_CORRECTED;
}
