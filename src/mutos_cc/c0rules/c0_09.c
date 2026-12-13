/*
 * C0-09 - a long "# line" file name runs over filename
 * (docs/MUTOS_ORIGINAL_BUGS.md, C0-09; docs/RULES.md).
 *
 * Hook: symbol()'s "#" case (c0port/c00.c, text 0440), the loop that
 * copies the file name of a line cpp writes ("# 1 \"dir/x.c\"") into
 * filename[64] (data 0b40) - without a bound, as v7's does. cc gives cpp
 * the source's name as it stands on its command line, and cpp puts it
 * into its "#" lines whole; so a source named by a path of 64 characters
 * or more writes past filename: its 0 into symbuf, then over hshused and
 * the first entries of hshtab. A valid program then fails ("Symbol table
 * overflow" from a path of 77 characters), and every later message starts
 * with what the overrun left in filename.
 *
 * The correction (the corrected mode): the name stops at filename + 63,
 * where its 0 goes - the rest of it is read and dropped, so that messages
 * name the source by its first 63 characters.
 *
 * The rule log: each name of 64 characters or more - "met" in the
 * original mode, "applied" in the corrected mode (line= the line c0 was
 * at).
 *
 * State: active.
 */
#include "../c0port/c0.h"

int
rule_c0_09(uint16_t sp)
{
	static int noted;	/* this name's entry written */

	if (sp < FILENAME + 63) {
		noted = 0;
		return 1;
	}
	if (!noted) {
		const char *src = getenv(MUTOS_RULELOG_SRC_ENV);

		noted = 1;
		mutos_rulelog("c0", "C0-09", c0_mode == MUTOS_CORRECTED ? "applied" : "met",
		    "%s%s%sline=%d", src ? "src=" : "", src ? src : "", src ? " " : "",
		    (int)line);
	}
	return c0_mode != MUTOS_CORRECTED;
}
