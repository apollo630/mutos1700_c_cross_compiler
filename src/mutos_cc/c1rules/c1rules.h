/*
 * c1rules.h - mutos_c1's mode, its switch -1 and its rules
 * (docs/TOOLCHAIN_PLAN.md, section 7; the list is docs/RULES.md).
 *
 * Each rule of c1 - the correction of one bug of the original
 * (docs/MUTOS_ORIGINAL_BUGS.md) or one 80186/V30 code rule - is a file of
 * its own in this directory, named after the rule (C1-03: c1_03.c), with
 * one function rule_<name>(), called from one line in the ported code: its
 * hook. Taking a rule out is deleting its file, its hook and its line in
 * docs/RULES.md; scripts/check_rules.py checks that the three agree.
 * c1rules.c holds what the rules share: the mode, -1, and the rule log.
 *
 * Included by c1port/c1.h, after the trees and the tables are declared.
 */
#ifndef MUTOS_C1RULES_H
#define MUTOS_C1RULES_H

#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include "../../h/mutos_mode.h"

/* MUTOS_ORIGINAL or MUTOS_CORRECTED (MUTOS_MODE, set by cc's -F, -H) */
extern	int	c1_mode;
/* the argument "-1": 80186/V30 code (decision 15) */
extern	int	c1_v30;
/* the file c1 writes (its third argument), read back by c1_rule_mark() */
extern	const char *c1_outname;

/*
 * c1_rule - a rule's hook has been passed: the original's path taken
 * where the rule is hooked ("met", applied 0), or the rule's own
 * (applied 1). The entry is noted with the source line now (line) and
 * goes to the rule log (src/h/mutos_mode.h) at the next c1_rule_mark()
 * that ends an operation, with out= the bytes c1 wrote for the
 * intermediate-code operations that were being compiled: the whole
 * statement, so that every byte a rule changes lies in its range. check,
 * when not NULL, is asked then whether the entry counts (0: it is
 * dropped) - with ctx, the rule's own pointer (a tree node, say, whose
 * fate the rule must see once the statement is compiled), and with those
 * bytes as text (NULL when they cannot be read back); it may write keys
 * of its own into keys (nkeys bytes). fmt, when not NULL, gives keys at
 * once. Nothing is done when the rule log is off.
 */
typedef	int	c1_rule_check(const void *ctx, const char *text, size_t n,
		char *keys, size_t nkeys);
void	c1_rule(const char *rule, int applied, c1_rule_check *check,
		const void *ctx, const char *fmt, ...);

/*
 * c1_rule_mark - at the top of getree()'s loop and at its EOFC: the
 * operation compiled since the last mark is done; its entries go to the
 * log, and the next operation's output starts here. building, when not
 * 0, says that a tree is being built on getree()'s stack: the operations
 * that read its leaves and operators and the one that compiles it count
 * as one - its entries wait, and its output goes on -, so that a rule
 * met while a leaf is read (L-05: a floating constant converted) has the
 * range, and the line, of the statement that writes it.
 */
void	c1_rule_mark(int building);

/* ---- attempts (C1-09) ------------------------------------------------ */

struct	tnode;
struct	table;

/*
 * An attempt: a stretch of code generation that can be taken back
 * (C1-09, c1_09.c). It keeps what is needed to put c1 back where it was
 * when the attempt began: where its output stood (stdout, a file, is
 * cut back there), the counters of the code generator, the rule log's
 * entries, the messages held since (error() and werror() hold theirs
 * while an attempt is on, c1_release() writes them), and every node of
 * the tree the attempt compiles, with its contents - the code generator
 * rewrites nodes in place. An attempt fails when c1 is about to print a
 * register outside regname[] (rname(): c1_badreg()): the innermost one's
 * owner gets control back through its jmp_buf, as from setjmp() with 1.
 * Attempts nest; each is ended by c1_attempt_end(), whatever happened.
 */
struct c1_attempt {
	jmp_buf		jb;
	struct c1_attempt *outer;
	long		outpos;
	size_t		nheld;
	int		npending;
	int		reg;		/* the register number that failed it */
	int16_t		isn, nstack, nfloat, fpdepth, fpkeep, nerror;
	int16_t		xlab1, xlab2, xop, xzero;
	int32_t		totspace;
	int16_t		nreg;		/* lowered while a pin is on (C1-11) */
	struct tnode	**node;		/* the nodes at the start */
	struct tnode	*was;		/* and what they held */
	int		nnodes;
};

/* begins an attempt to compile tree; setjmp(a->jb) comes right after */
void	c1_attempt_begin(struct c1_attempt *a, struct tnode *tree);
/* puts everything back as it was at the attempt's beginning */
void	c1_attempt_undo(struct c1_attempt *a);
/* ends the attempt (the innermost); with none left, held messages go out */
void	c1_attempt_end(struct c1_attempt *a);
/*
 * rname(): register r is outside regname[] - with an attempt on, back to
 * the innermost one's setjmp(); returns when there is none
 */
void	c1_badreg(int r);
/*
 * error() and werror(): their message ("<line>: " and kind before s) is
 * held while an attempt is on - 1 then, 0 if it is to be written now
 */
int	c1_hold(const char *kind, const char *s, va_list ap);
/* writes the held messages to stderr (c1trap() before it stops c1) */
void	c1_release(void);

/* ---- pinned addresses (C1-11, C1-21) --------------------------------- */

/*
 * A pin: an address computed once and kept in a register while a tree
 * uses it more than once - C1-11 and C1-21 read and write a bit-field's
 * word whose address has a side effect (p++->f *= 2, p++->f += 2), and c1
 * has no other place for a value than a register. A rule builds, in optim(),
 * SEQNC(ASSIGN(P, a), body), P a pin's name: a register name (class REG)
 * whose register, 8, is none; the body uses the address as other names
 * of the pin (c1_pinname() each). The register is chosen when the tree
 * is compiled - rcexpr()'s SEQNC case calls c1_pin(): SI or DI, one the
 * tree does not name (DI if it can), saved by a push and restored by a
 * pop unless it is rcexpr()'s own free register; the pin's names become
 * that register (STAR of it then an OFFS name, as of a register
 * variable), "r = a" is compiled, then the body, with the registers
 * below r and nreg lowered below r meanwhile - C1-09's attempts, which
 * go up to nreg, leave r alone; an attempt's undo puts nreg back. A
 * name of the pin that reached the output unchanged would be register 8,
 * which rname() refuses.
 */
/* a name of a pin: a register name of the type, its register none yet */
struct	tnode *c1_pinname(int type);
/*
 * whether the tree leaves a register for a pin - SI or DI, not named in
 * it (a register variable); a rule builds a pin only then
 */
int	c1_pinnable(struct tnode *t);
/* the pin: SEQNC(ASSIGN(p, a), body), its operands optimized */
struct	tnode *c1_pinned(struct tnode *p, struct tnode *a, struct tnode *body);
/*
 * rcexpr()'s SEQNC tree, table and register (decoded): 1 when the tree
 * is a pin and has been compiled, the register of its value in *rp
 */
int	c1_pin(struct tnode *tree, struct table *table, int reg, int *rp);

/* ---- the rules (docs/RULES.md) --------------------------------------- */

/* what more than one rule uses (c1rules.c) */
/* whether evaluating the tree changes anything but a register */
int	c1_sideeffect(struct tnode *t);
/* (e, rest): a comma (SEQNC) node with optim()'s degree */
struct	tnode *c1_seqnc(struct tnode *e, struct tnode *rest);
/* a copy of the tree, every node its own */
struct	tnode *c1_copy(struct tnode *t);
/* a relation's operator as C writes it ("<", "<=p" ...) */
const char *c1_relname(int op);
/*
 * the relation op of the constants l and r, 1 or 0 - the unsigned
 * operators comparing them as unsigned numbers of the width bits (16 or
 * 32); -1 for another op
 */
int	c1_relfold(int op, int32_t l, int32_t r, int bits);

/* C1-01: cexpr()'s template, once matched (c10.c) - returns the template */
char	*rule_c1_01(struct tnode *tree, struct table *table, char *tabstring);
/* C1-02: acommute()'s product or AND with 0 (c12.c) - returns the tree */
struct	tnode *rule_c1_02(struct tnode *zero, int op, struct tnode **ops, int n);
/* C1-03: delay() before the tree without its postfix ++/-- (c10.c) */
void	rule_c1_03(struct tnode *incdec);
/*
 * C1-11: optim()'s tree whose left operand is a bit-field, before
 * lvfield() (c12.c) - the tree to return instead, or 0
 */
struct	tnode *rule_c1_11(struct tnode *t);
/*
 * C1-04: rcexpr()'s second try, through regtab, of a tree for the table
 * (c10.c) - compiles it as cexpr(tree, regtab, reg) does, and returns the
 * register
 */
int	rule_c1_04(struct tnode *tree, struct table *table, int reg);
/*
 * C1-05: sreorder()'s hoist (c10.c) - compiles the hoisted assignment
 * operator for its effect, as rcexpr(p, efftab, reg) does
 */
void	rule_c1_05(struct tnode *p, int reg);
/*
 * C1-08: cbranch()'s long comparison (c11.c) - calls longrel() with its
 * arguments
 */
void	rule_c1_08(struct tnode *tree, int lbl, int cond, int reg);
/*
 * C1-09: rcexpr()'s tree, table and register (c10.c) - 1 when the rule has
 * compiled the tree, the register in *rp
 */
int	rule_c1_09(struct tnode *tree, struct table *table, int reg, int *rp);
/*
 * C1-07: lconst()'s shift of a long constant by r (c12.c) - the number of
 * one-bit shifts, or -1 where the original jumps into an instruction
 */
long	rule_c1_07(int op, int32_t r);
/* C1-06: cexpr()'s template, once matched (c10.c) - returns the template */
char	*rule_c1_06(char *tabstring);
/*
 * C1-12: optim()'s relation of two int constants, before const_() folds
 * it (c12.c) - the tree to return instead, or 0
 */
struct	tnode *rule_c1_12(struct tnode *tree);
/*
 * C1-13: optim()'s relation, before the int constants are folded (c12.c) -
 * for a long constant compared with an int one, the tree to return
 * instead; else 0
 */
struct	tnode *rule_c1_13(struct tnode *tree);
/*
 * C1-14: optim()'s relation compared with 0 by < or >= (c12.c), which
 * folds to the constant con - returns the tree
 */
struct	tnode *rule_c1_14(struct tnode *rel, struct tnode *con, int op);
/*
 * C1-15: cbranch()'s relation (c11.c), before rcexpr() compiles it through
 * cctab - returns 1 when the rule has compiled its left operand and the
 * test itself
 */
int	rule_c1_15(struct tnode *tree, int reg);
/*
 * C1-16: the same fold, C1-14's result t (c12.c) - returns the tree, in
 * the corrected mode with a node of its own for the constant
 */
struct	tnode *rule_c1_16(struct tnode *t, int op);
/*
 * C1-17: cexpr()'s tree and template, once matched (c10.c) - returns the
 * template
 */
char	*rule_c1_17(struct tnode *tree, char *tabstring);
/*
 * C1-21: lvfield()'s operator on a field's word, t, and the field's
 * (width, shift), ws (c12.c) - the tree to return instead, or 0
 */
struct	tnode *rule_c1_21(struct tnode *t, struct tnode *ws);
/*
 * C1-22: cexpr()'s tree and template, once matched (c10.c) - returns the
 * template
 */
char	*rule_c1_22(struct tnode *tree, char *tabstring);
/*
 * C1-23: lvfield()'s operator on a field's word, t, and the field's
 * (width, shift), ws (c12.c)
 */
void	rule_c1_23(struct tnode *t, struct tnode *ws);
/*
 * C1-24: cexpr()'s tree and template, once matched (c10.c) - returns the
 * template
 */
char	*rule_c1_24(struct tnode *tree, char *tabstring);
/*
 * C1-10: c1_atof()'s overflow after the first (c1lib.c) - 1 when fpeintr()
 * is to answer it (the corrected mode: the handler re-armed), 0 when the
 * signal kills c1, as in the original
 */
int	rule_c1_10(void);
/*
 * C1-18: unoptim()'s & of op 89 (STARC), an address hardlongs() asks for
 * (c12.c) - 1 when the rule has made starc the address (PLUS), which
 * unoptim() returns; else 0
 */
int	rule_c1_18(struct tnode *amper, struct tnode *starc);
/*
 * C1-19: rcexpr()'s byte count of a call's arguments, its floating value
 * pushed (c10.c) - returns the register rcexpr() returns
 */
int	rule_c1_19(int r);
/*
 * C1-20: optim()'s operator read before the swap and the one in the tree
 * of a relation compared with 0 (c12.c) - returns the one to fold by
 */
int	rule_c1_20(int op, int now);
/* V30-SHIFT: cexpr()'s template, once matched (c10.c) - returns the template */
char	*rule_v30_shift(struct tnode *tree, char *tabstring);
/* V30-IMUL: cexpr()'s template, once matched (c10.c) - returns the template */
char	*rule_v30_imul(struct tnode *tree, char *tabstring);
/*
 * The re-enactments of libc.a's routines (c1lib.c, c12.c) that the
 * corrected copy of libc.a corrects (docs/RULES.md, "The corrected copy
 * of libc.a"): in the corrected mode c1 folds as that copy computes.
 */
/* L-01: c1_itod() has made the double d of the int v as itod does */
void	rule_l_01(int v, unsigned char *d);
/* L-03: c1_dtoi() of a double from 2**15 to 2**16 in magnitude - the int */
int	rule_l_03(const unsigned char *d);
/*
 * L-04: lconst() has folded op (/ or %, among others) of the left operand
 * lp and r into l - returns the result
 */
int32_t	rule_l_04(int op, struct tnode *lp, int32_t r, int32_t l);
/*
 * L-05: c1_atof() of a constant's text into d - returns flt_encode()'s
 * FltStatus (src/mutos_as/fltconst.h)
 */
int	rule_l_05(const char *text, unsigned char *d);
/* L-11: c1_ftol() of a double from 2**30 in magnitude - the long */
int32_t	rule_l_11(const unsigned char *d);

#endif /* MUTOS_C1RULES_H */
