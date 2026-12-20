/*
 * L-05 - dmath.o's multiplication uses a wrong partial product, in the
 * conversion of a floating constant (docs/MUTOS_ORIGINAL_BUGS.md, L-05;
 * docs/RULES.md).
 *
 * Hook: aslib.c's c_atof(), where do_float() converts the text of a
 * .float or .double. The original as converts with its libc's atof() on
 * its floating-point runtime, whose dmul forms its product from one wrong
 * partial product (fltconst.h); fltconst.c re-enacts it.
 *
 * The correction (the corrected mode): the conversion on the runtime of
 * the corrected copy of libc.a that the corrected mode links
 * (src/libc_fixed/, decision 14) - its dmul rounds the exact product -, so
 * that a constant assembles to what the copy's atof() gives for its text
 * at run time (flt_atof_with(..., FLT_LIBC_FIXED);
 * tests/mutos_as/float_coverage/libcatof.py copy). What the copy does not
 * correct stays: ldexp()'s wrapped exponent (L-06), the overflow of 5**k
 * (L-07), the bytes of a zero (fltconst.h).
 *
 * The rule log: for each constant whose bytes (or whose acceptance: an
 * overflow of the product) the two runtimes give differently - "met" in
 * the original mode, "applied" in the corrected mode (line= the source
 * line, const= the text atof() read). A constant both give alike is not
 * logged.
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

#include <string.h>

FltStatus
rule_l_05(const char *t, size_t n, unsigned char out[8], FltFault *fault)
{
	unsigned char orig[8], fixed[8];
	FltStatus so, sf;
	FltFault fo, ff;
	int corrected = as_mode == MUTOS_CORRECTED;

	so = flt_atof_with(t, n, orig, FLT_LIBC_ORIGINAL, &fo);
	sf = flt_atof_with(t, n, fixed, FLT_LIBC_FIXED, &ff);
	if (so != sf || (so == FLT_OK && memcmp(orig, fixed, 8) != 0))
		mutos_rulelog("as", "L-05", corrected ? "applied" : "met",
		    "line=%d const=%.*s", RI(LINENO), (int)(n > 64 ? 64 : n), t);
	if (corrected) {
		if (sf == FLT_OK)
			memcpy(out, fixed, 8);
		*fault = ff;
		return sf;
	}
	if (so == FLT_OK)
		memcpy(out, orig, 8);
	*fault = fo;
	return so;
}
