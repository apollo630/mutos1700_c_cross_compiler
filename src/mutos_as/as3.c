/*
 * as3.c - the lexer, the messages and the symbol table of the original as
 * (text 3a1c to 4288; tests/realbin/asmap.txt). Every function here works
 * on the memory image (as.h): the line buffer, the name buffer, the
 * symbols in the heap.
 */
#include "as.h"
#include "asrules/asrules.h"
#include "v30/v30.h"

/*
 * yylex() (text 3a1c). A character's kind (cclass[], ASCII only - a byte
 * of 0200 and up is read as its low seven bits: AS-14) chooses: 0 a name
 * - at the start of a statement a directive or a word of the table, else
 * a register or a symbol; 1 a number, or a local label n$; 2 a character
 * that is its own token ('|' starts a comment: the line is done, '\n' is
 * returned); 3 '/' and '^', a hexadecimal or octal number where an
 * operand is expected, else an operator; 4 '<' or '>', '<<' or '>>'
 * doubled; 5 a character constant. While .insrt's name is read (the
 * string mode), each character is a token of its own and the delimiter
 * its end.
 */
int16_t
yylex(void)
{
	int16_t c, t, n;
	uint16_t p, buf;

	if (rb(STRMODE)) {
		c = GETCH();
		if (c == rb(DELIM))
			return T_SDELIM;
		if (c == '\n' || c == -1) {
			WI(YYLVAL, c);
			wb(BOL, 1);
			wb(NEEDLINE, 1);
			return c;
		}
		WI(YYLVAL, c);
		return T_SCHAR;
	}
	c = skipblank();
	c = rule_as_14(c);	/* AS-14: a byte of 0200 or more in code (asrules/) */
	switch (rb((uint16_t)(CCLASS + (c & 0x7f)))) {
	case 0:			/* a name */
		if (getname(c) != ':' && rb(BOL)) {
			t = lookdir();
			if (t != -1) {
				WI(YYLVAL, 0);
			} else {
				p = lookop();
				if (p == 0) {
					t = T_NAME;
					WI(YYLVAL, lookup(NAME));
					wb(OPND, 0);
					wb(BOL, 0);
					return t;
				}
				t = RI(p + 2);
				WI(YYLVAL, p);
			}
			wb(OPND, 1);
			wb(BOL, 0);
			return t;
		}
		t = lookreg();
		if (t == -1) {
			WI(YYLVAL, lookup(NAME));
			wb(OPND, 0);
			return T_NAME;
		}
		WI(YYLVAL, t);
		return RI(REGTOKS + 2 * t);
	case 1:			/* a number */
		WI(YYLVAL, decnum(c));
		c = GETCH();
		if (c == '$') {
			WI(YYLVAL, local(RI(YYLVAL)));
			wb(OPND, 0);
			return T_LOCAL;
		}
		if (c != '.')
			ungetch();
		wb(OPND, 0);
		return T_NUM;
	case 3:			/* '/' or '^' */
		if (rb(OPND)) {
			WI(YYLVAL, c == '/' ? hexnum() : octnum());
			t = T_NUM;
		} else {
			t = c;
			WI(YYLVAL, t);
		}
		wb(OPND, rb(OPND) ^ 1);
		return t;
	case 4:			/* '<' or '>' */
		if (GETCH() == c) {
			t = c == '<' ? T_SHL : T_SHR;
			WI(YYLVAL, t);
		} else {
			t = c;
			WI(YYLVAL, t);
			ungetch();
		}
		wb(OPND, 1);
		return t;
	case 5:			/* a character constant */
		buf = as_push(2);
		n = 0;
		for (;;) {
			c = GETCH();
			if (c == '\'' || n >= 2)
				break;
			if (c == -1) {
				/* the message's fprintf() leaves its value
				   in AX, which yylex() returns: 0, the end */
				t = (int16_t)yyerror(0x55bc);	/* "unexpected end of file" */
				WI(YYLVAL, c);
				as_pop(2);
				return t;
			}
			if (c == '\n') {
				yyerror(0x55d3);	/* "unexpected newline" */
				as_pop(2);
				goto newline;
			}
			if (c == '\\') {
				c = GETCH();
				switch (c) {
				case '\n':
					yyerror(0x55e6);	/* "unexpected newline" */
					as_pop(2);
					goto newline;
				case 'b': c = 8; break;
				case 'f': c = 0xc; break;
				case 'n': c = 0xa; break;
				case 'r': c = 0xd; break;
				case 't': c = 9; break;
				}
			}
			wb((uint16_t)(buf + n), c);
			n++;
		}
		if (c != '\'')
			yyerror(0x55f9);	/* "illegal character constant" */
		if (n == 0)	/* AS-16: an empty constant (asrules/) */
			rule_as_16(buf);
		if (n == 1)
			t = rb(buf);
		else
			t = (int16_t)((uint16_t)rb(buf) << 8 | (uint16_t)rb(buf + 1));
		as_pop(2);
		WI(YYLVAL, t);
		return T_NUM;
	case 2:			/* a character of its own */
	newline:
		if (c == '\n' || c == '|') {
			c = '\n';
			wb(BOL, 1);
			wb(NEEDLINE, 1);
		}
		WI(YYLVAL, c);
		wb(OPND, 1);
		return c;
	}
	astrap("a character kind past the table");
}

/* decnum() (text 3d3a): decimal digits; a following '.' is the caller's */
int16_t
decnum(int16_t c)
{
	int16_t n = c;

	for (;;) {
		n = (int16_t)(n - '0');
		c = GETCH();
		if (!(rb((uint16_t)(CTYPE + c)) & 4))
			break;
		n = (int16_t)((uint16_t)n * 10 + (uint16_t)c);
	}
	ungetch();
	return n;
}

/* hexnum() (text 3d82): the digits after '/' */
int16_t
hexnum(void)
{
	uint16_t n = 0;
	int16_t c, d;

	for (;;) {
		c = GETCH();
		if (rb((uint16_t)(CTYPE + c)) & 4)
			d = (int16_t)(c - '0');
		else if (c >= 'a' && c <= 'f')
			d = (int16_t)(c - 0x57);
		else if (c >= 'A' && c <= 'F')
			d = (int16_t)(c - 0x37);
		else
			break;
		n = (uint16_t)((n << 4) + (uint16_t)d);
	}
	ungetch();
	return (int16_t)n;
}

/* octnum() (text 3de0): the digits after '^' */
int16_t
octnum(void)
{
	uint16_t n = 0;
	int16_t c;

	for (;;) {
		c = GETCH();
		if (c < '0' || c > '7')
			break;
		n = (uint16_t)((n << 3) + (uint16_t)c - '0');
	}
	ungetch();
	return (int16_t)n;
}

/*
 * getname() (text 3e1e): the name into name[] (no limit: a name of more
 * than 127 characters runs into stdout's buffer), and the first
 * character after the blanks that follow it, put back.
 */
int16_t
getname(int16_t c)
{
	uint16_t p = NAME;
	int16_t k;

	do {
		wb(p++, c);
		c = GETCH();
		k = rb((uint16_t)(CCLASS + (c & 0x7f)));
	} while (k == 0 || k == 1);
	ungetch();
	c = skipblank();
	ungetch();
	wb(p, 0);
	return c;
}

/* lookdir() (text 3e80): a directive's token, or -1 */
int16_t
lookdir(void)
{
	uint16_t p;

	if (rb(NAME) != '.')
		return -1;
	for (p = DIRNAMES; rw(p) != 0; p += 2)
		if (c_strcmp(rw(p), NAME) == 0)
			return RI(DIRTOKS + (p - DIRNAMES));
	return -1;
}

/*
 * lookop() (text 3eca): a word of the table, or 0. The search halves its
 * step from 137 down to 1 whatever it finds, moving the low end past the
 * entry it compared when that entry is smaller: a word the steps do not
 * reach is not found (AS-05: hlt, fcomsp).
 */
uint16_t
lookop(void)
{
	uint16_t lo = OPTAB, p;
	int16_t n = NOPTAB, r;

	do {
		n = (int16_t)(n / 2);
		p = (uint16_t)(lo + 8 * n);
		r = c_strcmp(rw(p), NAME);
		if (r == 0)
			return as_lookop_found(p);	/* EXTENSION: -1 */
		if (r < 0)
			lo = (uint16_t)(p + 8);
	} while (n != 0);
	if ((p = rule_as_05()) != 0)	/* AS-05: hlt, fcomsp (asrules/) */
		return p;
	return as_lookop_ext(NAME);	/* EXTENSION: -1's words (asrules/) */
}

/* lookreg() (text 3f28): a register's index (regnames[]), or -1 */
int16_t
lookreg(void)
{
	uint16_t p;

	if (c_strlen(NAME) != 2)
		return -1;
	for (p = REGNAMES; rw(p) != 0; p += 2)
		if (c_strcmp(rw(p), NAME) == 0)
			return (int16_t)((p - REGNAMES) / 2);
	return -1;
}

/* skipblank() (text 3f72) */
int16_t
skipblank(void)
{
	int16_t c;

	do
		c = GETCH();
	while (c == ' ' || c == '\t');
	return c;
}

/*
 * getch() (text 3fa0): a line when the last is used up - fgets() of 128,
 * so a longer line is read in pieces (AS-13) - from the input, the file of
 * an .insrt done going back to the one before; the end of the input is a
 * line ".end".
 */
int16_t
getch(void)
{
	uint16_t p;

	if (rb(NEEDLINE)) {
		if (rb(ATEND))
			return -1;
		while (c_fgets(LINE, 0x80, rw(INF)) == 0) {
			if (RI(NINS) == 0) {
				WI(INPUT, 0);
				c_strcpy(LINE, S_END);
				break;
			}
			c_fclose(rw(INF));
			DECW(NINS);
			WI(INF, rw((uint16_t)(INSSTK + 2 * RI(NINS))));
		}
		wb(NEEDLINE, 0);
		WI(LP, LINE);
		rule_as_13();	/* AS-13: a line longer than the buffer (asrules/) */
	}
	p = rw(LP);
	WI(LP, p + 1);
	return rb(p);
}

/* ungetch() (text 4020): one back, not before the line */
void
ungetch(void)
{
	DECW(LP);
	if (rw(LP) < LINE)
		WI(LP, LINE);
}

/* fprintf()'s value: 0, or -1 when the FILE has had an error */
static int16_t
ferr(uint16_t iop)
{
	return (rb((uint16_t)(iop + F_FLAG)) & IO_ERR) ? -1 : 0;
}

/*
 * yyerror() (text 403a): the message to the listing (stdout unless -l)
 * and, if that is not stderr, to stderr; an error counted. It returns
 * what the last fprintf() returned (yylex() passes it on).
 */
int16_t
yyerror(uint16_t s)
{
	uint16_t a[2];
	int16_t r;

	a[0] = s;
	a[1] = rw(LINENO);
	c_fprintf(rw(LISTF), 0x561a, a, 2);	/* "***ERROR*** %s, line %d\n" */
	r = ferr(rw(LISTF));
	if (rw(LISTF) != STDERR) {
		a[1] = rw(LINENO);
		c_fprintf(STDERR, 0x5633, a, 2);
		r = ferr(STDERR);
	}
	INCW(NERR);
	as_v30_error();		/* EXTENSION: -1's report (v30/) */
	return r;
}

/* error() (text 4078): the same with a second string */
void
error(uint16_t s, uint16_t t)
{
	uint16_t a[3];

	a[0] = s;
	a[1] = t;
	a[2] = rw(LINENO);
	c_fprintf(rw(LISTF), 0x564c, a, 3);	/* "***ERROR*** %s%s, line %d\n" */
	if (rw(LISTF) != STDERR) {
		a[2] = rw(LINENO);
		c_fprintf(STDERR, 0x5667, a, 3);
	}
	INCW(NERR);
	as_v30_error();		/* EXTENSION: -1's report (v30/) */
}

/* warning() (text 40bc): error() again, its own copy of the formats -
   an error as well ("long pointers not supported") */
void
warning(uint16_t s, uint16_t t)
{
	uint16_t a[3];

	a[0] = s;
	a[1] = t;
	a[2] = rw(LINENO);
	c_fprintf(rw(LISTF), 0x5682, a, 3);
	if (rw(LISTF) != STDERR) {
		a[2] = rw(LINENO);
		c_fprintf(STDERR, 0x569d, a, 3);
	}
	INCW(NERR);
	as_v30_error();		/* EXTENSION: -1's report (v30/) */
}

/* fatal() (text 4100): the message, the intermediate file closed and
   removed, exit status 5 */
void
fatal(uint16_t s)
{
	uint16_t a[1];

	a[0] = s;
	c_fprintf(STDERR, 0x56b8, a, 1);	/* "%s\n" */
	c_fclose(rw(TMPF));
	c_unlink(rw(TMPNAME));
	as_exit(5);
}

/*
 * lookup() (text 4138): the symbol of a name, made if it is new - hashed
 * by the sum of each signed character times its place, modulo 419 (a
 * negative sum gives a negative index: a word below the table), and
 * numbered for the object's table unless -e, or -C and the name starts
 * with an L (declare() numbers those named by .globl or .comm).
 */
uint16_t
lookup(uint16_t name)
{
	int16_t h = 0, i = 0;
	uint16_t p;

	while (rb((uint16_t)(name + i)) != 0) {
		h = (int16_t)((uint16_t)h + (uint16_t)((i + 1) * rb((uint16_t)(name + i))));
		i++;
	}
	h = rule_as_15(h);	/* AS-15: h % 419, a bucket below the table */
	for (p = rw((uint16_t)(HASHTAB + 2 * h)); p != 0; p = rw(p + S_HNEXT))
		if (c_strcmp(name, (uint16_t)(p + S_NAME)) == 0)
			return p;
	p = c_malloc((uint16_t)(i + 13));
	if (p == 0)
		fatal(0x56bc);			/* "No symbol table space left!!!" */
	ww(p + S_HNEXT, rw((uint16_t)(HASHTAB + 2 * h)));
	ww((uint16_t)(HASHTAB + 2 * h), p);
	WI(p + S_TYPE, 3);
	wb(p + S_FLAGS, 0);
	WI(p + S_VAL, 0);
	c_strcpy((uint16_t)(p + S_NAME), name);
	if (rb(EFLAG) || (rb(CFLAG) && rb(name) == 'L')) {
		WI(p + S_NUM, 0);
	} else {
		uint16_t num = rw(NSYM);

		WI(NSYM, num + 1);
		WI(p + S_NUM, num);
		if (num == 0)
			WI(SYMHEAD, p);
		else
			WI(rw(SYMTAIL) + S_LNEXT, p);
		WI(SYMTAIL, p);
		WI(p + S_LNEXT, 0);
	}
	return p;
}

/* local() (text 4232): the local label n$ of the current segment's run */
uint16_t
local(int16_t n)
{
	uint16_t p;

	for (p = rw(LOCALS); p != 0; p = rw(p + S_HNEXT))
		if (n == RI(p + S_NAME))
			return p;
	p = c_malloc(14);
	if (p == 0)
		fatal(0x56da);			/* "No symbol table space left!!!" */
	WI(p + S_HNEXT, rw(LOCALS));
	WI(LOCALS, p);
	WI(p + S_TYPE, 3);
	wb(p + S_FLAGS, 8);
	WI(p + S_VAL, 0);
	WI(p + S_NAME, n);
	return p;
}
