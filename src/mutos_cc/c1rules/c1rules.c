/*
 * c1rules.c - what mutos_c1's rules share (c1rules.h): the mode, -1, the
 * rule log's entries, which wait for the end of the operation they were
 * met in, the attempts of C1-09 and the pinned addresses of C1-11 and
 * C1-21.
 */
#define _POSIX_C_SOURCE 200809L	/* fileno(), ftruncate() */

#include "../c1port/c1.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int	c1_mode = MUTOS_MODE_DEFAULT;
int	c1_v30;
const char *c1_outname;

/* entries wait for the end of their statement, all of its leaves read */
#define	NPENDING	256

static struct pending {
	const char	*rule;
	int		applied;
	int		line;
	c1_rule_check	*check;
	const void	*ctx;
	char		keys[160];
} pending[NPENDING];
static	int	npending;
static	int	logon = -1;	/* -1: not looked at yet */
static	long	opstart;	/* where the current operation's output starts */

void
c1_rule(const char *rule, int applied, c1_rule_check *check, const void *ctx,
    const char *fmt, ...)
{
	struct pending *e;

	if (logon < 0)
		logon = mutos_rulelog_on();
	if (!logon || npending >= NPENDING)
		return;
	e = &pending[npending++];
	e->rule = rule;
	e->applied = applied;
	e->line = line;
	e->check = check;
	e->ctx = ctx;
	e->keys[0] = '\0';
	if (fmt != NULL) {
		va_list ap;

		va_start(ap, fmt);
		vsnprintf(e->keys, sizeof e->keys, fmt, ap);
		va_end(ap);
	}
}

/*
 * The bytes c1 has written from opstart to end, for a check: stdout is
 * flushed (its contents do not change) and the file read back by name.
 * NULL if they cannot be read.
 */
static char *
outtext(long end, size_t *n)
{
	FILE *f;
	char *buf;

	if (c1_outname == NULL || end < opstart || fflush(stdout) != 0)
		return NULL;
	if ((f = fopen(c1_outname, "rb")) == NULL)
		return NULL;
	*n = (size_t)(end - opstart);
	if ((buf = malloc(*n + 1)) == NULL || fseek(f, opstart, SEEK_SET) != 0
	 || fread(buf, 1, *n, f) != *n) {
		free(buf);
		fclose(f);
		return NULL;
	}
	buf[*n] = '\0';
	fclose(f);
	return buf;
}

void
c1_rule_mark(int building)
{
	long end;
	char *text = NULL;
	size_t n = 0;
	int i, textread = 0;
	const char *src = getenv(MUTOS_RULELOG_SRC_ENV);

	if (logon < 0)
		logon = mutos_rulelog_on();
	if (!logon)
		return;
	if (building) {
		/* noted while a leaf was read: the statement's line, which
		 * the operation that compiles it reads, is not known yet */
		for (i = 0; i < npending; i++)
			pending[i].line = -1;
		return;
	}
	end = ftell(stdout);
	for (i = 0; i < npending; i++) {
		struct pending *e = &pending[i];
		char keys[160];

		keys[0] = '\0';
		if (e->check != NULL) {
			if (!textread) {
				text = outtext(end, &n);
				textread = 1;
			}
			if (!e->check(e->ctx, text, n, keys, sizeof keys))
				continue;
		}
		mutos_rulelog("c1", e->rule, e->applied ? "applied" : "met",
		    "%s%s%sline=%d out=%ld-%ld%s%s%s%s", src ? "src=" : "",
		    src ? src : "", src ? " " : "", e->line >= 0 ? e->line : line, opstart, end,
		    e->keys[0] ? " " : "", e->keys, keys[0] ? " " : "", keys);
	}
	free(text);
	npending = 0;
	opstart = end;
}

/*
 * Whether evaluating the tree changes anything but a register: an
 * assignment, ++ or --, a call (C1-02, C1-14).
 */
int
c1_sideeffect(struct tnode *t)
{
	if (t == 0)
		return 0;
	switch (t->op) {
	case AUTOI:
	case AUTOD:
	case INCBEF:
	case DECBEF:
	case INCAFT:
	case DECAFT:
	case ASULSH:
	case ASPLUS:
	case ASMINUS:
	case ASTIMES:
	case ASDIV:
	case ASMOD:
	case ASRSH:
	case ASLSH:
	case ASAND:
	case ASOR:
	case ASXOR:
	case ASSIGN:
	case ASANDN:
	case LASTIMES:
	case LASDIV:
	case LASMOD:
	case ASLSHL:
	case CALL1:
	case CALL2:
	case CALL:
	case MCALL:
	case STRASG:
	case STRSET:
	case ASUDIV:
	case ASUMOD:
		return 1;
	}
	if (t->op < 0 || (opdope[t->op] & LEAF) != 0)
		return 0;
	if ((opdope[t->op] & BINARY) != 0 && c1_sideeffect(t->tr2))
		return 1;
	return c1_sideeffect(t->tr1);
}

/*
 * (e, rest): a SEQNC node - c0's comma - with the degree optim() gives a
 * binary node (c12.c's last lines); e's operands are optimized already
 * (C1-02, C1-14).
 */
struct tnode *
c1_seqnc(struct tnode *e, struct tnode *rest)
{
	struct tnode *t = tnode(SEQNC, rest->type, e, rest);
	int d1 = max(degree(e), islong(t->type));
	int d2 = max(degree(rest), 0);

	t->degree = (int16_t)(d1 == d2 ? d1 + islong(t->type) : max(d1, d2));
	return t;
}

/*
 * A copy of the tree, every node its own (C1-11: a bit-field's word read
 * and written by two trees, which optim() and the code generator each
 * rewrite in place).
 */
struct tnode *
c1_copy(struct tnode *t)
{
	struct tnode *c;

	if (t == 0)
		return 0;
	c = getblk(sizeof(*c));
	*c = *t;
	if (t->op >= 0 && t->op <= FSTAR && (opdope[t->op] & LEAF) == 0) {
		/* a unary node's tr2 is 0 but FSEL's: its (width, shift) */
		c->tr1 = c1_copy(t->tr1);
		c->tr2 = c1_copy(t->tr2);
	} else
		c->tr1 = c->tr2 = 0;
	return c;
}

/*
 * A relation's operator as C writes it, the unsigned ones (of unsigned
 * values and pointers) with a "p" (C1-12, C1-13, C1-20).
 */
const char *
c1_relname(int op)
{
	switch (op) {
	case EQUAL:	return "==";
	case NEQUAL:	return "!=";
	case LESS:	return "<";
	case LESSEQ:	return "<=";
	case GREAT:	return ">";
	case GREATEQ:	return ">=";
	case LESSP:	return "<p";
	case LESSEQP:	return "<=p";
	case GREATP:	return ">p";
	case GREATQP:	return ">=p";
	}
	return "?";
}

/*
 * The relation op of two constants, l and r, as C computes it - 1 or 0:
 * signed, but for the unsigned operators (<p ...), which compare l and r
 * as unsigned numbers of the width bits (C1-12: 16, int constants; C1-13:
 * 32, long ones).
 */
int
c1_relfold(int op, int32_t l, int32_t r, int bits)
{
	uint32_t m = bits < 32 ? ((uint32_t)1 << bits) - 1 : 0xffffffffu;
	uint32_t ul = (uint32_t)l & m, ur = (uint32_t)r & m;

	switch (op) {
	case EQUAL:	return ul == ur;
	case NEQUAL:	return ul != ur;
	case LESS:	return l < r;
	case LESSEQ:	return l <= r;
	case GREAT:	return l > r;
	case GREATEQ:	return l >= r;
	case LESSP:	return ul < ur;
	case LESSEQP:	return ul <= ur;
	case GREATP:	return ul > ur;
	case GREATQP:	return ul >= ur;
	}
	return -1;
}

/* ---- attempts (C1-09) ------------------------------------------------ */

static	struct c1_attempt *attempt;	/* the innermost one */
static	char	*held;			/* messages held while one is on */
static	size_t	nheld, heldsize;

/*
 * The nodes of the tree, each once: the tree pointers of a leaf are 0 (its
 * block is cleared when handed out, c12.c's getblk()) or point to nodes,
 * as those of a node made into another kind in place do.
 */
static void
keep(struct c1_attempt *a, struct tnode *t, int *size)
{
	int i;

	for (; t != 0; t = t->tr1) {
		for (i = 0; i < a->nnodes; i++)
			if (a->node[i] == t)
				return;
		if (a->nnodes == *size) {
			*size = *size ? 2 * *size : 32;
			a->node = realloc(a->node, (size_t)*size * sizeof(*a->node));
			a->was = realloc(a->was, (size_t)*size * sizeof(*a->was));
			if (a->node == 0 || a->was == 0) {
				error("Out of space-- c1");
				exit(1);
			}
		}
		a->node[a->nnodes] = t;
		a->was[a->nnodes++] = *t;
		keep(a, t->tr2, size);
	}
}

static void
outfail(void)
{
	fprintf(stderr, "%d: c1: cannot reposition its output file\n", line);
	exit(2);
}

void
c1_attempt_begin(struct c1_attempt *a, struct tnode *tree)
{
	int size = 0;

	if (fflush(stdout) != 0 || (a->outpos = ftell(stdout)) < 0)
		outfail();
	a->outer = attempt;
	a->nheld = nheld;
	a->npending = npending;
	a->reg = 0;
	a->isn = isn;
	a->nstack = nstack;
	a->nfloat = nfloat;
	a->fpdepth = fpdepth;
	a->fpkeep = fpkeep;
	a->nerror = nerror;
	a->xlab1 = xlab1;
	a->xlab2 = xlab2;
	a->xop = xop;
	a->xzero = xzero;
	a->totspace = totspace;
	a->nreg = nreg;
	a->node = 0;
	a->was = 0;
	a->nnodes = 0;
	/* c1's constant nodes too: the code generator reads them */
	keep(a, &czero, &size);
	keep(a, &cone, &size);
	keep(a, &sfuncr, &size);
	keep(a, tree, &size);
	attempt = a;
}

void
c1_attempt_undo(struct c1_attempt *a)
{
	int i;

	if (fflush(stdout) != 0 || ftruncate(fileno(stdout), a->outpos) != 0
	 || fseek(stdout, a->outpos, SEEK_SET) != 0)
		outfail();
	nheld = a->nheld;
	npending = a->npending;
	isn = a->isn;
	nstack = a->nstack;
	nfloat = a->nfloat;
	fpdepth = a->fpdepth;
	fpkeep = a->fpkeep;
	nerror = a->nerror;
	xlab1 = a->xlab1;
	xlab2 = a->xlab2;
	xop = a->xop;
	xzero = a->xzero;
	totspace = a->totspace;
	nreg = a->nreg;
	for (i = 0; i < a->nnodes; i++)
		*a->node[i] = a->was[i];
	attempt = a;
}

void
c1_attempt_end(struct c1_attempt *a)
{
	free(a->node);
	free(a->was);
	a->node = 0;
	a->was = 0;
	attempt = a->outer;
	if (attempt == 0)
		c1_release();
}

void
c1_badreg(int r)
{
	if (attempt == 0)
		return;
	attempt->reg = r;
	longjmp(attempt->jb, 1);
}

int
c1_hold(const char *kind, const char *s, va_list ap)
{
	static int atexitdone;
	va_list aq;
	int n, m;

	if (attempt == 0)
		return 0;
	if (!atexitdone) {
		/* held when c1 stops on its own (getblk(), "Out of space") */
		atexit(c1_release);
		atexitdone = 1;
	}
	n = snprintf(NULL, 0, "%d: %s", line, kind);
	va_copy(aq, ap);
	m = vsnprintf(NULL, 0, s, aq);
	va_end(aq);
	if (n < 0 || m < 0)
		return 0;
	if (nheld + (size_t)n + (size_t)m + 2 > heldsize) {
		heldsize = 2 * (nheld + (size_t)n + (size_t)m + 2);
		if ((held = realloc(held, heldsize)) == 0) {
			fprintf(stderr, "Out of space-- c1\n");
			exit(1);
		}
	}
	snprintf(held + nheld, (size_t)n + 1, "%d: %s", line, kind);
	vsnprintf(held + nheld + n, (size_t)m + 1, s, ap);
	nheld += (size_t)n + (size_t)m;
	held[nheld++] = '\n';
	return 1;
}

void
c1_release(void)
{
	if (nheld)
		fwrite(held, 1, nheld, stderr);
	nheld = 0;
}

/* ---- pinned addresses (C1-11, C1-21) --------------------------------- */

/* the register of a pin's names until c1_pin() gives them one: none */
#define	PINREG	8

/* whether the tree names register r: a register variable, a base */
static int
refers(struct tnode *t, int r)
{
	if (t == 0 || t->op < 0 || t->op > FSTAR)
		return 0;
	if (t->op == NAME)
		return (t->class == REG && t->nloc == r)
		    || ((t->class == OFFS || t->class == XOFFS
		      || t->class == SOFFS) && t->regno == r);
	if ((opdope[t->op] & LEAF) != 0)
		return 0;
	if ((opdope[t->op] & BINARY) != 0 && refers(t->tr2, r))
		return 1;
	return refers(t->tr1, r);
}

/* whether t is a pin: SEQNC(ASSIGN(P, a), body), P a pin's name */
static int
ispin(struct tnode *t)
{
	return t != 0 && t->op == SEQNC && t->tr1 != 0 && t->tr1->op == ASSIGN
	    && t->tr1->tr1 != 0 && t->tr1->tr1->op == NAME
	    && t->tr1->tr1->class == REG && t->tr1->tr1->nloc == PINREG;
}

/* the names of the pin: register r (a pin inside keeps its own) */
static void
setpin(struct tnode *t, int r, struct tnode *self)
{
	if (t == 0 || t->op < 0 || t->op > FSTAR || (t != self && ispin(t)))
		return;
	if (t->op == NAME) {
		if (t->class == REG && t->nloc == PINREG)
			t->nloc = (int16_t)r;
		return;
	}
	if ((opdope[t->op] & LEAF) != 0)
		return;
	if ((opdope[t->op] & BINARY) != 0)
		setpin(t->tr2, r, self);
	setpin(t->tr1, r, self);
}

struct tnode *
c1_pinname(int type)
{
	struct tnode *p = getblk(sizeof(*p));

	p->op = NAME;
	p->type = (int16_t)type;
	p->class = REG;
	p->nloc = PINREG;
	return p;
}

int
c1_pinnable(struct tnode *t)
{
	return !refers(t, DI) || !refers(t, SI);
}

struct tnode *
c1_pinned(struct tnode *p, struct tnode *a, struct tnode *body)
{
	return c1_seqnc(optim(tnode(ASSIGN, p->type, p, a)), body);
}

int
c1_pin(struct tnode *tree, struct table *table, int reg, int *rp)
{
	struct tnode *set;
	struct table *t;
	int r, ireg, push, res, ns;
	int16_t onreg, fd;

	if (!ispin(tree))
		return 0;
	if (refers(tree, DI)) {
		if (refers(tree, SI) || reg > SI)
			c1trap("no register to keep a bit-field's address in "
			    "(C1-11, C1-21: the rule makes sure there is one)");
		r = SI;
	} else
		r = DI;
	if (tree->type == LONG || isfloat(tree))
		c1trap("a pin's value is not a word (C1-11, C1-21)");
	push = r != reg;
	ireg = push ? reg : reg - 1;
	set = tree->tr1;
	setpin(tree, r, tree);
	tree->tr2 = optim(tree->tr2);
	onreg = nreg;
	if (nreg > r - 1)
		nreg = (int16_t)(r - 1);
	if (push) {
		printf("push\t%s\n", regname[r]);
		nstack++;
	}
	ns = nstack;
	fd = fpdepth;
	rcexpr(set, efftab, ireg);
	nstack = (int16_t)ns;
	fpdepth = fd;
	t = table == sptab ? regtab : table;
	res = rcexpr(tree->tr2, t, ireg);
	nreg = onreg;
	if (push) {
		printf("pop\t%s\n", regname[r]);
		nstack--;
	}
	if (table == sptab) {
		printf("push\t%s\n", rname(res));
		nstack++;
	}
	*rp = res;
	return 1;
}
