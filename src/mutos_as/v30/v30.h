/*
 * v30.h - the switch -1: the 80186/V30 instructions of mutos_as
 * (docs/TOOLCHAIN_PLAN.md, section 4 and decision 9). v30.c has them -
 * an extension of the original's language, reached through one hook each
 * in the ported code (as1.c, as2.c, as3.c); v30tab.c the parser's tables
 * of the grammar with the 80186/V30 forms (tests/realbin/astables.py
 * --v30). Without -1 every hook does nothing.
 */
#ifndef MUTOS_AS_V30_H
#define MUTOS_AS_V30_H

#include <stdint.h>

/* -1 given: asrules.c, from the option letters */
extern	int	as_v30;

/* with -1: the port's word table and messages put into the image */
void		as_v30_setup(void);

/* lookop() found nothing: with -1 a word of the 80186/V30, an entry of
   the port's table; else 0 */
uint16_t	as_lookop_ext(uint16_t name);

/* lookop() found p: with -1, imul's entry of the port's table (a token of
   its own, for its forms with a constant); else p */
uint16_t	as_lookop_found(uint16_t p);

/* with -1, the parser's tables of the grammar with the 80186/V30 forms;
   0 without */
int		as_v30_tables(const int16_t **exca, const int16_t **act,
		    const int16_t **pact, const int16_t **pgo, const int16_t **r1,
		    const int16_t **r2, const int16_t **chk, const int16_t **def,
		    int16_t *last);

/* the action of a rule after 152 (-1's grammar): 0, or 1 for YYERROR */
int		as_v30_action(int16_t rule, uint16_t pvt);

/* rules 50 and 52 with a count other than 1: with -1, a shift by a
   constant known in pass 1 (mrm the memory operand, or reg the register
   when mrm is 0), a count outside 0..31 an error; 1 if written, 0 for the
   original's "Value error" */
int		as_v30_shift(uint16_t opc, uint16_t mrm, int16_t reg);

/* rules 38 and 39 (a word without operands, lea's kind): with -1, a word
   of the 80186/V30 counted for the report */
void		as_v30_word(uint16_t opc);

/* an error counted (yyerror(), error(), warning(), symval()'s undefined
   local symbol), in either pass: with -1, its line's instructions are left
   out of the report */
void		as_v30_error(void);

/* the report of -1 (decision 16): one line on stderr, at the end - the
   80186/V30 instructions written on lines without an error */
void		as_report(void);

#endif /* MUTOS_AS_V30_H */
