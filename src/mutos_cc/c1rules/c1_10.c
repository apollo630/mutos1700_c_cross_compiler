/*
 * C1-10 - the SIGFPE handler is not re-armed
 * (docs/MUTOS_ORIGINAL_BUGS.md, C1-10; docs/RULES.md).
 *
 * Hook: c1port/c1lib.c's c1_atof(), where libc.a's atof() of a floating
 * constant's text overflows (L-07: from 5**55 on its scale overflows, so
 * that "1.00000000000000000e-38" cannot be converted) and raises SIGFPE.
 * main() (text 00d6) installs fpeintr() (text 00b6) once with
 * signal(SIGFPE, fpeintr); v7's kernel resets a caught signal to its
 * default, and fpeintr() does not call signal() again. So the first
 * overflow of a compilation is "floating point over or under flow" and the
 * constant 1.0, and the second kills c1: no message, its .s cut to the
 * whole 512-byte buffers stdio had written, the exit by the signal - cc
 * then says "Fatal error in /lib/c1" where the original runs (the port
 * exits with 128 + SIGFPE).
 *
 * The correction (the corrected mode): the handler re-armed, as
 * signal(SIGFPE, fpeintr) in fpeintr() would do it - every overflow is the
 * message and the constant 1.0, and c1 writes its .s whole and ends with
 * the status of its errors, 1.
 *
 * The rule log: each overflow after the first - "met" in the original
 * mode, written at once, as c1 dies right after it; "applied" in the
 * corrected mode, with out= from where the original's file ends (the
 * buffers written so far, ftell() rounded down to 512) and tail=1: from
 * there on the original wrote nothing (line= the source line).
 *
 * State: active.
 */
#include "../c1port/c1.h"

int
rule_c1_10(void)
{
	const char *src = getenv(MUTOS_RULELOG_SRC_ENV);
	long pos = ftell(stdout);

	if (pos < 0)
		pos = 0;
	if (c1_mode != MUTOS_CORRECTED) {
		mutos_rulelog("c1", "C1-10", "met", "%s%s%sline=%d", src ? "src=" : "",
		    src ? src : "", src ? " " : "", line);
		return 0;
	}
	mutos_rulelog("c1", "C1-10", "applied", "%s%s%sline=%d out=%ld-%ld tail=1",
	    src ? "src=" : "", src ? src : "", src ? " " : "", line, pos & ~511L, pos);
	return 1;
}
