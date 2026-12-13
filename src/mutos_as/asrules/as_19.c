/*
 * AS-19 - the temporary file is left when the assembly is abandoned
 * (docs/MUTOS_ORIGINAL_BUGS.md, AS-19; docs/RULES.md).
 *
 * Hook: aslib.c's as_exit(), libc.a's exit(), before it closes the FILEs:
 * every way the assembler ends passes it. Pass 1 writes its intermediate
 * file, /tmp/ASXXXXXX made unique by mktemp(), and the original removes it
 * at the end of pass 2, in onintr() and in fatal(). Two ways out do not:
 * pass2() when it cannot open the output ("cannot open output file", text
 * 2f88, exit status 4 - an output in a directory that is not there, or a
 * source read from the standard input without -o, whose output's name is
 * then empty), and onfpe() when a floating constant overflows atof()
 * ("floating point over/under flow- assembly aborted", text 2056, exit
 * status 4: L-07, AS-03). The file stays in /tmp - in the MUTOS root's
 * tmp/ here, in /tmp itself for an installed root.
 *
 * The correction (the corrected mode): on the way out, an intermediate
 * file that is still there is closed and removed, as onintr() and fatal()
 * do it. Nothing the assembler writes or says changes; it leaves no file
 * behind.
 *
 * The rule log: each exit that leaves the file - "met" in the original
 * mode, "applied" in the corrected mode (status= the exit status).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

void
rule_as_19(int16_t status)
{
	/* TMPF is set once, by the fopen() of the name mktemp() made */
	if (rw(TMPF) == 0 || !as_file_exists(rw(TMPNAME)))
		return;
	mutos_rulelog("as", "AS-19", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "status=%d", status);
	if (as_mode != MUTOS_CORRECTED)
		return;
	c_fclose(rw(TMPF));
	c_unlink(rw(TMPNAME));
}
