/*
 * ccrules.h - mutos_cc's mode and its rules (docs/TOOLCHAIN_PLAN.md,
 * section 7; the list is docs/RULES.md).
 *
 * Each rule of cc - the correction of one bug of the original driver
 * (docs/MUTOS_ORIGINAL_BUGS.md) - is a file of its own in this directory,
 * named after the rule (CC-01: cc_01.c), with one function rule_<name>(),
 * called from one line in ccport/cc.c: its hook. Taking a rule out is
 * deleting its file, its hook and its line in docs/RULES.md;
 * scripts/check_rules.py checks that the three agree. ccrules.c holds the
 * mode.
 *
 * cc's own mode is the one it gives its passes (ccport/cclib.c,
 * cc_x_mode()): -F or -H, the last one given, else MUTOS_MODE. The rules
 * act while the options are still being read (CC-01: copy(), which every
 * source's name goes through), so the mode is found before - wherever the
 * switch stands, as the passes get it.
 */
#ifndef MUTOS_CCRULES_H
#define MUTOS_CCRULES_H

#include <stdint.h>

#include "../../h/mutos_mode.h"

/*
 * MUTOS_ORIGINAL or MUTOS_CORRECTED: an argument -F or -H anywhere on the
 * command line (the letter after the '-' decides, as in the original's
 * switch; the last one counts), else MUTOS_MODE - cc_mode_init(), before
 * the original's main() reads its arguments. A bad MUTOS_MODE counts as
 * the default here; cc_x_mode() reports it after the options, before any
 * pass runs, as it always has.
 */
extern	int	cc_mode;
void	cc_mode_init(int argc, char **argv);

/* ---- the rules (docs/RULES.md) --------------------------------------- */

/*
 * CC-01: copy() is about to copy the name at as to tsp (cc.c) - in the
 * corrected mode a name that would run past its block gets a new block
 * first; 1 when malloc() has none (copy()'s "no space for file names"),
 * else 0
 */
int	rule_cc_01(uint16_t as);

#endif /* MUTOS_CCRULES_H */
