/*
 * c0rules.h - mutos_c0's rules (docs/TOOLCHAIN_PLAN.md, section 7; the
 * list is docs/RULES.md).
 *
 * Each rule of c0 - the correction of one bug of the original
 * (docs/MUTOS_ORIGINAL_BUGS.md) - is a file of its own in this directory,
 * named after the rule (C0-09: c0_09.c), with one function rule_<name>(),
 * called from one line in the ported code (c0port/): its hook. Taking a
 * rule out is deleting its file, its hook and its line in docs/RULES.md;
 * scripts/check_rules.py checks that the three agree. The mode is
 * c0port/c0lib.c's c0_mode, which c0's main() takes from MUTOS_MODE (cc
 * puts -F's or -H's there); c0 has no switch of its own.
 *
 * Included by c0port/c0.h, after the image is declared.
 */
#ifndef MUTOS_C0RULES_H
#define MUTOS_C0RULES_H

#include <stdint.h>

#include "../../h/mutos_mode.h"

/* ---- the rules (docs/RULES.md) --------------------------------------- */

/*
 * C0-09: symbol()'s "#" line copies a character of the file name to sp
 * (c00.c) - 1 if it is stored, 0 if it is dropped (the corrected mode:
 * past filename[63], where the name's 0 must go)
 */
int	rule_c0_09(uint16_t sp);

#endif /* MUTOS_C0RULES_H */
