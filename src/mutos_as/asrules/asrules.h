/*
 * asrules.h - as's extensions and rules (docs/TOOLCHAIN_PLAN.md, section 4
 * and section 7; the list is docs/RULES.md).
 *
 * The port of the original as (as.h) has the original's behaviour; what
 * it adds is reached through one hook each in the ported code:
 *
 *   - the switches -1, -F and -H (main()'s option letters, hook in as2.c)
 *     and MUTOS_MODE: asrules.c;
 *   - -1, the 80186/V30 instructions (docs/TOOLCHAIN_PLAN.md, section 4):
 *     an extension of the language, not a rule - ../v30/v30.h;
 *   - the rules of the corrected mode, one file each, named after the
 *     rule (L-05: l_05.c, hooked in c_atof(), aslib.c).
 *
 * Taking a rule out is deleting its file, its hook and its line in
 * docs/RULES.md; scripts/check_rules.py checks that the three agree.
 */
#ifndef MUTOS_ASRULES_H
#define MUTOS_ASRULES_H

#include <stddef.h>
#include <stdint.h>

#include "../fltconst.h"
#include "../../h/mutos_mode.h"

/*
 * MUTOS_ORIGINAL or MUTOS_CORRECTED: -F or -H (the last one given counts),
 * else MUTOS_MODE - set when main() has read the options.
 */
extern	int	as_mode;

/* -1 given (the 80186/V30 instructions: ../v30/v30.h) */
extern	int	as_v30;

/* ---- the options (asrules.c) ---------------------------------------- */

/* an option letter main() does not know: 1 if it is -1, -F or -H (taken) */
int		as_option(int c);

/* the options are read: the mode from MUTOS_MODE if no -F or -H */
void		as_options_done(void);

/* ---- the rules ------------------------------------------------------- */

/*
 * L-05: atof() of a floating constant's text t[0..n) - on the binary's
 * runtime in the original mode, on the corrected copy of libc.a's in the
 * corrected mode; logged where the two differ. out[] gets the double's
 * eight bytes.
 */
FltStatus	rule_l_05(const char *t, size_t n, unsigned char out[8],
		    FltFault *fault);

#endif /* MUTOS_ASRULES_H */
