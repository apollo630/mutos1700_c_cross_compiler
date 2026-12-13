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
 *     rule (L-05: l_05.c, hooked in c_atof(), aslib.c; the corrections of
 *     as's own bugs, step F4b: as_04.c ..., each hooked where its bug is).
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

/* ---- what the rules share (asrules.c) -------------------------------- */

/* the string at s in the image is name */
int		as_name_is(uint16_t s, const char *name);

/*
 * A byte whose value only pass 2 knows (a value of type 1 or 3), to be
 * checked there against lo..hi: its record written as emit_vbyte() writes
 * it, flagged (0x40, which pass 2 does not look at otherwise), and the
 * check queued; pass 2 runs check() for each flagged byte in turn, with
 * the value and the range, where the value is absolute and out of it.
 * -1's push and imul use it, and the rule AS-18.
 */
typedef	void	(*as_range_fn)(int16_t v, int16_t lo, int16_t hi);
void		as_byte_check(uint16_t v, as_range_fn check, int16_t lo,
		    int16_t hi);
/* pass 2, a byte record c of the value v of type rtype (as2.c's hook) */
void		as_byte_checked(int16_t c, int16_t v, int16_t rtype);

/* ---- the rules ------------------------------------------------------- */

/*
 * L-05: atof() of a floating constant's text t[0..n) - on the binary's
 * runtime in the original mode, on the corrected copy of libc.a's in the
 * corrected mode; logged where the two differ. out[] gets the double's
 * eight bytes.
 */
FltStatus	rule_l_05(const char *t, size_t n, unsigned char out[8],
		    FltFault *fault);

/* AS-03: atof() overflowed - in the corrected mode onfpe()'s message
   alone (it does not return); else nothing */
void		rule_as_03(void);

/* AS-04: the opcode to write for the word opc of rule 38 (aam's: D4 in
   the corrected mode, the table's D6 in the original's) */
int16_t		rule_as_04(uint16_t opc);

/* AS-05: lookop() found no word - the table's entry of the name, which
   the search missed, in the corrected mode (hlt, fcomsp); else 0 */
uint16_t	rule_as_05(void);

/* AS-07: the segment pass2() pads the odd text and data under - seg, the
   last one, in the original mode (none after .bss), .text in the
   corrected mode */
int16_t		rule_as_07(int16_t seg);

/* AS-08: the value val a symbol other than "." is assigned (rules 7 and
   8) - a plain undefined symbol made the expression sym+0 in the
   corrected mode */
void		rule_as_08(uint16_t val);

/* AS-09: eval()'s / or ^ (op) of a divisor rv the 8086 traps on - in the
   corrected mode an error, the value 0 written to pval/ptype (1: eval()
   returns -1); else 0 (the port refuses, as the original dies) */
int		rule_as_09(int16_t op, int16_t rv, uint16_t pval, uint16_t ptype);

/* AS-10 (and AS-06): the value rule 117 passes mkmodrm() for the operand
   of index registers ix alone - the last value made, or in the corrected
   mode for (bp) a value of its own */
uint16_t	rule_as_10(int16_t ix);

/* AS-11: rules 69 to 71, a branch to an indirect address - in the
   corrected mode made with FF for the jmp (1: done, the action skipped) */
int		rule_as_11(int16_t rule, uint16_t pvt);

/* AS-12: rule 59, jmpi or calli of a plain expression - in the corrected
   mode an error, nothing written (1: the action skipped); else 0 */
int		rule_as_12(void);

/* AS-13: a line just read - one longer than the buffer an error in the
   corrected mode, its rest dropped */
void		rule_as_13(void);

/* AS-14: c, the character a token starts with (yylex()) - in the
   corrected mode bytes of 0200 or more there skipped and in the token's
   name or number made blanks, an error for each run; the character the
   token starts with returned */
int16_t		rule_as_14(int16_t c);

/* AS-15: the bucket of a name whose characters sum to h - h % 419, below
   the table for a negative sum, in the original mode; the unsigned sum's
   in the corrected mode */
int16_t		rule_as_15(int16_t h);

/* AS-16: a character constant with no character, read into buf[2] - in
   the corrected mode an error, the value 0; the port refuses else */
void		rule_as_16(uint16_t buf);

/* AS-17: an assembly with errors, its object written to out - removed in
   the corrected mode */
void		rule_as_17(uint16_t out);

/* AS-18: an immediate v that a form writes as a byte, lo..hi its range -
   a byte constant *n checked (now, or in pass 2 for a value known only
   then: 1, the byte written); an error out of range in the corrected
   mode */
int		rule_as_18(uint16_t v, int16_t lo, int16_t hi);

/* AS-19: the assembler ends with status - an intermediate file still
   there is removed in the corrected mode */
void		rule_as_19(int16_t status);

/* AS-20: rules 68 to 71, a long conditional branch - bc or bnc an error
   in the corrected mode, nothing written (1: the action skipped); else 0 */
int		rule_as_20(int16_t rule, uint16_t pvt);

#endif /* MUTOS_ASRULES_H */
