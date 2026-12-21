/*
 * as2.c - main(), the code, the listing, the expressions and pass 2 of
 * the original as (text 2030 to 3a1c; tests/realbin/asmap.txt).
 *
 * Pass 1 (yyparse(), as1.c) writes an intermediate file, a record for
 * every byte or word of the object: a type byte and a byte, a word, or
 * the address of what pass 2 is to resolve - a symbol (type 3) or an
 * expression kept in the heap (type 1) -, 0x20 added for a word relative
 * to the location, 0x30 for a byte so; 0x80 ends a statement, 0x81 ..
 * 0x83 switch to .text, .data, .bss, 0x84 is .end. Pass 2 (pass2())
 * reads it back and writes the object through four FILEs on the output -
 * the text, the data and the two relocation parts, each from its place.
 */
#include "as.h"
#include "asrules/asrules.h"
#include "v30/v30.h"

/* onintr() (text 2030): SIGINT, SIGHUP */
void
onintr(void)
{
	c_fclose(rw(TMPF));
	c_unlink(rw(TMPNAME));
	as_exit(4);
}

/*
 * onfpe() (text 2056): SIGFPE, which the floating-point runtime raises
 * when an operation overflows. It calls error() with one argument: the
 * second string is the word above it on the stack - the SI of the
 * interrupted code, which points into atof()'s frame (aslib.c,
 * atof_range(), passes the text there).
 */
static uint16_t fpe_si;

void
as_fpe_si(uint16_t si)
{
	fpe_si = si;
}

void
onfpe(void)
{
	error(0x313d, fpe_si);	/* "floating point over/under flow- assembly
				   aborted\n" */
	as_exit(4);
}

/* main() (text 2072) */
static int16_t
as_main(int16_t argc, uint16_t argv)
{
	uint16_t out = 0, in = 0, lname, p, q;
	int16_t c, n;
	uint16_t a[2];

	WI(HASHTAB + 2 * 46, DOT);		/* "." hashes to 46 */
	WI(LISTF, STDOUT);
	wb(LISTING, 0xff);
	while (--argc > 0) {
		argv += 2;
		p = rw(argv);
		if (rb(p) != '-') {
			if (in == 0) {
				in = rw(argv);
				continue;
			}
			a[0] = in;
			c_fprintf(STDERR, 0x31a7, a, 1);	/* "More than one
								   input, %s used.\n" */
			continue;
		}
		for (;;) {
			p++;
			if (rb(p) == 0)
				break;
			c = rb(p);
			switch (c) {
			case 'C':
				wb(CFLAG, 1);
				break;
			case 'e':
				wb(EFLAG, 1);
				break;
			case 'g':
				wb(GFLAG, 1);
				break;
			case 'l':
				wb(LISTING, 1);
				break;
			case 'n':
				p++;
				switch (rb(p)) {
				case 'e':
					wb(EFLAG, 0);
					break;
				case 'g':
					wb(GFLAG, 0);
					break;
				case 'l':
					wb(LISTING, 0xff);
					break;
				default:
					a[0] = (uint16_t)rb(p);
					c_fprintf(STDERR, 0x316f, a, 1);
					break;
				}
				break;
			case 'o':
				argv += 2;
				out = rw(argv);
				argc--;
				break;
			default:
				if (as_option(c)) /* EXTENSION: -1, -F, -H (asrules/) */
					break;
				a[0] = (uint16_t)rb(p);
				c_fprintf(STDERR, 0x318b, a, 1);	/* "Unknown option
									   %c ignored.\n" */
				break;
			}
		}
	}
	as_options_done();			/* EXTENSION (asrules/) */
	if (in == 0)
		WI(INF, STDIN);
	else {
		WI(INF, c_fopen(in, 0x31c6));		/* "r" */
		if (rw(INF) == 0) {
			a[0] = in;
			c_fprintf(STDERR, 0x31c8, a, 1);	/* "Cannot open input
								   %s\n" */
			as_exit(4);
		}
	}
	if (!rb(CFLAG)) {
		n = (int16_t)c_strlen(in);
		if (rb((uint16_t)(in + n - 1)) != 's'
		    || rb((uint16_t)(in + n - 2)) != '.') {
			a[0] = in;
			c_fprintf(STDERR, 0x31de, a, 1);	/* "Warning input file
								   %s does not end in .s\n" */
		}
	}
	if (out == 0) {
		out = c_malloc((uint16_t)(c_strlen(in) + 1));
		p = in;
		q = out;
		while (rb(p) != 0) {
			if (rb(p) == '/') {
				p++;
				q = out;
			}
			wb(q++, rb(p));
			p++;
		}
		wb(q, 0);
		wb((uint16_t)(out + c_strlen(out) - 1), 'o');
	}
	if (rb(LISTING) > 0) {
		lname = c_malloc((uint16_t)(c_strlen(out) + 1));
		c_strcpy(lname, out);
		wb((uint16_t)(lname + c_strlen(lname) - 1), 'L');
		WI(LISTF, c_fopen(lname, 0x3208));	/* "w" */
		if (rw(LISTF) == 0) {
			a[0] = lname;
			c_fprintf(STDERR, 0x320a, a, 1);	/* "Cannot create listing
								   file %s\n" */
			as_exit(4);
		}
	}
	as_signals();
	WI(TMPF, c_fopen(c_mktemp(rw(TMPNAME)), 0x3229));	/* "w+" */
	WI(INPUT, 1);
	wb(PASS, 1);
	yyparse();
	wb(PASS, 2);
	pass2(out);
	c_fclose(rw(TMPF));
	c_unlink(rw(TMPNAME));
	as_report();				/* EXTENSION: -1's report (asrules/) */
	if (RI(NERR) != 0) {
		rule_as_17(out);	/* AS-17: no object after an error (asrules/) */
		a[0] = in;
		a[1] = rw(NERR);
		c_fprintf(STDERR, 0x322c, a, 2);	/* "%s: %d errors.\n" */
		as_exit(2);
	}
	as_exit(0);
}

int
main(int argc, char **argv)
{
	uint16_t mutos_argv;

	as_init(argc, argv, &mutos_argv);
	as_main((int16_t)argc, mutos_argv);
	return 0;
}

/* ---- the code ---------------------------------------------------------- */

#define	OPC(e)	RI((uint16_t)(e) + 4)	/* a word's opcode field */

/* emit_rr() (text 239e): mov between memory and a register (d: the
   register is the destination); the accumulator and an address: A0..A3 */
void
emit_rr(uint16_t opc, int16_t d, uint16_t mrm, int16_t reg)
{
	int16_t w;

	w = (OPC(opc) == 2 && rb((uint16_t)(C_REGSZ + reg)) == 0x10) ? 1 : 0;
	chkreg(reg, w);
	d = (int16_t)(d << 1);
	if (rb((uint16_t)(C_REGNO + reg)) == 0 && RI(mrm + M_RM) == 6) {
		emit_byte((int16_t)((w | 0xa2) ^ d));
		emit_vword(rw(mrm + M_DISP));
	} else {
		emit_byte((int16_t)(w | d | 0x88));
		emit_modrm(mrm, rb((uint16_t)(C_REGNO + reg)));
	}
}

/* emit_seg() (text 241e): mov with a segment register */
void
emit_seg(int16_t isreg, int16_t d, uint16_t mrm, int16_t reg, int16_t sreg)
{
	d = (int16_t)(d << 1);
	emit_byte((int16_t)(d | 0x8c));
	if (isreg) {
		chkreg(reg, 1);
		emit_byte((int16_t)((sreg << 3) | rb((uint16_t)(C_REGNO + reg)) | 0xc0));
	} else
		emit_modrm(mrm, sreg);
}

/*
 * chkreg() (text 2476): a word instruction with a byte register, or a byte
 * one with a word register - but for the four whose numbers are 0 to 3
 * (al, cl, dl, bl and ax .. bx), which pass either way (incb bx is bl).
 */
void
chkreg(int16_t reg, int16_t word)
{
	if (word) {
		if (rb((uint16_t)(C_REGSZ + reg)) != 0x10
		    && rb((uint16_t)(C_REGNO + reg)) > 3)
			error(0x323c, rw((uint16_t)(C_REGNAME + 2 * reg)));
					/* "Word instruction cannot use " */
	} else {
		if (rb((uint16_t)(C_REGSZ + reg)) != 8
		    && rb((uint16_t)(C_REGNO + reg)) > 3)
			error(0x3259, rw((uint16_t)(C_REGNAME + 2 * reg)));
					/* "Byte instruction cannot use " */
	}
}

/* chkst() (text 24ce): st(n), 0 to 7 */
void
chkst(int16_t n)
{
	if (n < 0 || n > 7)
		error(0x3276, 0x32a3);	/* "Illegal floating point stack register
					   index " */
}

/* emit_modrm() (text 24f2): the ModRM byte and its displacement */
void
emit_modrm(uint16_t mrm, int16_t reg)
{
	int16_t mod;

	emit_byte((int16_t)(((reg & 7) << 3) | RI(mrm + M_RM)));
	mod = (int16_t)(RI(mrm + M_RM) & 0xc0);
	if (mod == 0x40)
		emit_vbyte(rw(mrm + M_DISP));
	else if (mod == 0x80 || RI(mrm + M_RM) == 6)
		emit_vword(rw(mrm + M_DISP));
}

/*
 * The listing's bytes of the statement: lbytes[] has 100 and no check -
 * a longer statement writes on, over the line pointer and the line.
 */
void
lbyte(int16_t b)
{
	uint16_t i = rw(NLIST);

	WI(NLIST, i + 1);
	wb((uint16_t)(LBYTES + i), b & 0xff);
}

/* emit_byte() (text 2546): an absolute byte */
void
emit_byte(int16_t b)
{
	PUTC(0x10, rw(TMPF));
	PUTC(b, rw(TMPF));
	lbyte(b);
	INCW(LOC);
}

/*
 * emit_vbyte() (text 25b4): a byte of a value - absolute, or the address
 * of a symbol or an expression for pass 2; a value of a segment is an
 * error here (and nothing follows the type byte in the file).
 */
void
emit_vbyte(uint16_t v)
{
	int16_t b = 0;

	PUTC(RI(v + V_TYPE) | 0x10, rw(TMPF));
	switch (RI(v + V_TYPE) & 0xff) {
	case 0:
		PUTC(RI(v + V_VAL), rw(TMPF));
		b = RI(v + V_VAL);
		break;
	case 1:
	case 3:
		c_putw(RI(v + V_VAL), rw(TMPF));
		break;
	default:
		error(0x32a4, 0x32c3);	/* "Relocatable values not allowed" */
		break;
	}
	lbyte(b);
	INCW(LOC);
}

/* emit_vword() (text 2664): a word of a value */
void
emit_vword(uint16_t v)
{
	uint16_t w = 0;

	PUTC(RI(v + V_TYPE), rw(TMPF));
	switch (RI(v + V_TYPE) & 0xff) {
	case 1:
	case 3:
		c_putw(RI(v + V_VAL), rw(TMPF));
		break;
	default:
		c_putw(RI(v + V_VAL), rw(TMPF));
		w = rw(v + V_VAL);
		break;
	}
	lbyte((int16_t)w);
	lbyte((int16_t)(w >> 8));
	ww(LOC, (uint16_t)(rw(LOC) + 2));
}

/* emit_rel() (text 2708): a word relative to the location (call, jmp,
   and the long branches) */
void
emit_rel(uint16_t v)
{
	uint16_t w;

	ww(LOC, (uint16_t)(rw(LOC) + 2));
	switch (RI(v + V_TYPE) & 0xff) {
	case 1:
	case 3:
		PUTC(RI(v + V_TYPE) | 0x20, rw(TMPF));
		c_putw(RI(v + V_VAL), rw(TMPF));
		w = 0;
		break;
	default:
		PUTC(0, rw(TMPF));
		if ((RI(v + V_TYPE) & 0xff) != RI(DOT)) {
			w = 0;
			c_putw(0, rw(TMPF));
			error(0x32c4, 0x32de);	/* "Illegal intersegment jump" */
		} else {
			w = (uint16_t)(rw(v + V_VAL) - rw(LOC));
			c_putw((int16_t)w, rw(TMPF));
		}
		break;
	}
	lbyte((int16_t)w);
	lbyte((int16_t)(w >> 8));
}

/* emit_rel8() (text 2812): a byte relative to the location (j, je ..) */
void
emit_rel8(uint16_t v)
{
	int16_t si;

	INCW(LOC);
	switch (RI(v + V_TYPE) & 0xff) {
	case 1:
	case 3:
		PUTC(RI(v + V_TYPE) | 0x30, rw(TMPF));
		c_putw(RI(v + V_VAL), rw(TMPF));
		si = 0;
		break;
	default:
		if ((RI(v + V_TYPE) & 0xff) != RI(DOT)) {
			si = 0;
			error(0x32df, 0x32f9);	/* "Illegal intersegment jump" */
		} else {
			si = (int16_t)(rw(v + V_VAL) - rw(LOC));
			if (si < -0x80 || si > 0x7f)
				error(0x32fa, 0x330d);	/* "Value out of range" */
		}
		PUTC(0x10, rw(TMPF));
		PUTC(si, rw(TMPF));
		break;
	}
	lbyte(si);
}

/*
 * do_string() (text 2910): .ascii's text, between the first character
 * after the blanks and the next one like it; a backslash takes
 * do_escape().
 */
void
do_string(void)
{
	int16_t delim, c;

	delim = (int16_t)(signed char)skipblank();
	for (;;) {
		c = (int16_t)(signed char)GETCH();
		if (c == delim)
			break;
		if (RI(INPUT) == 0)
			break;
		if (c == '\n') {
			ungetch();
			yyerror(0x330e);	/* "newline in string" */
			return;
		}
		if (c == '\\')
			do_escape();
		else
			emit_byte(c);
	}
	if (RI(INPUT) == 0)
		yyerror(0x3320);		/* "EOF in string" */
}

/*
 * do_escape() (text 298c): \n \t \b \f \r, an octal number of up to three
 * digits (stopping below 32 before a third), any other character itself;
 * a digit 8 or 9 after the octal digits is taken and dropped.
 */
void
do_escape(void)
{
	int16_t c, n, cnt;

	c = (int16_t)(signed char)GETCH();
	switch ((uint16_t)c) {
	case 'n':
		emit_byte(0xa);
		return;
	case 'b':
		emit_byte(8);
		return;
	case 'r':
		emit_byte(0xd);
		return;
	case 'f':
		emit_byte(0xc);
		return;
	case 't':
		emit_byte(9);
		return;
	case '0': case '1': case '2': case '3':
	case '4': case '5': case '6': case '7':
		break;
	default:
		emit_byte(c);
		return;
	}
	n = (int16_t)(c - '0');
	cnt = 3;
	while (--cnt != 0) {
		if (n >= 0x20)
			break;
		c = (int16_t)(signed char)GETCH();
		if (c < '0' || c > '7')
			break;
		n = (int16_t)((n << 3) + c - '0');
	}
	if (cnt != 0 && (c < '0' || c > '9'))
		ungetch();
	emit_byte(n & 0xff);
}

/*
 * do_float() (text 2abc): the characters of a number (the first whatever
 * it is, then digits, '.', 'e', 'E', '+', '-') into a buffer of 64 - a
 * longer text runs into the frame, refused -, atof(), and the double's
 * last size bytes (a .float is its high half).
 */
void
do_float(int16_t size)
{
	uint16_t buf = as_push(0x48);
	uint8_t dbl[8];
	int16_t c, i, n = 0;

	c = skipblank();
	for (;;) {
		if (n >= 0x40)
			astrap("a floating constant longer than the original's "
			    "buffer (it runs into the frame)");
		wb((uint16_t)(buf + n++), c);
		c = (int16_t)(signed char)GETCH();
		if (!(c == '.' || c == 'e' || c == 'E' || c == '+' || c == '-'
		    || (c >= '0' && c <= '9')))
			break;
	}
	wb((uint16_t)(buf + n), 0);
	ungetch();
	c_atof(buf, n, dbl);
	as_pop(0x48);
	for (i = size < 8 ? size : 0; i < (size < 8 ? 2 * size : size); i++)
		emit_byte(dbl[i]);
}

/*
 * endstmt() (text 2b6a): the end of a statement - the pools emptied, the
 * listing line (with -l), the bytes the location moved over without code
 * as zeros (not in .bss), the end mark, the next line.
 */
void
endstmt(void)
{
	uint16_t a[3];
	int16_t i, k, n;

	WI(MRMPTR, MRMPOOL);
	WI(VALPTR, VALPOOL);
	wb(STRMODE, 0);
	if (rb(LISTING) == 1) {
		a[0] = rw(LINENO);
		a[1] = rw(DOTVAL);
		c_fprintf(rw(LISTF), 0x332e, a, 2);	/* "%5d    %04x   " */
		i = 0;
		while (RI(NLIST) != 0) {
			if (i >= 6)
				break;
			a[0] = UB(LBYTES + i++);
			c_fprintf(rw(LISTF), 0x333d, a, 1);	/* "%02x " */
			DECW(NLIST);
		}
		a[0] = (uint16_t)(0x3349 + 3 * i);
		a[1] = LINE;
		c_fprintf(rw(LISTF), 0x3343, a, 2);	/* "%s\t%s" */
		while (RI(NLIST) != 0) {
			c_fputs(0x335c, rw(LISTF));
			k = 6;
			while (RI(NLIST) != 0) {
				if (k-- == 0)
					break;
				a[0] = UB(LBYTES + i++);
				c_fprintf(rw(LISTF), 0x336d, a, 1);
				DECW(NLIST);
			}
			PUTC('\n', rw(LISTF));
		}
	} else {
		i = RI(NLIST);
		WI(NLIST, 0);
	}
	if (RI(DOT) != 6) {
		n = (int16_t)(rw(LOC) - rw(DOTVAL) - (uint16_t)i);
		while (n >= 2) {
			PUTC(0, rw(TMPF));
			c_putw(0, rw(TMPF));
			n -= 2;
		}
		if (n != 0) {
			PUTC(0x10, rw(TMPF));
			PUTC(0, rw(TMPF));
		}
	}
	PUTC(0x80, rw(TMPF));
	WI(DOTVAL, rw(LOC));
	INCW(LINENO);
}

/*
 * mkmodrm() (text 2d44): an operand's ModRM from the next entry of the
 * pool (two of them; a third statement operand runs into the line) - the
 * index registers' r/m, and the displacement: none for (reg) but (bp),
 * which gets a byte 0 written into the last value made (AS-10); a byte
 * for an absolute value from -128 to 127 behind '*', '#' or an
 * expression, else a word; an address alone is r/m 6.
 */
uint16_t
mkmodrm(uint16_t disp, int16_t ix)
{
	uint16_t p = rw(MRMPTR);
	int16_t rm, v;

	WI(MRMPTR, p + 4);
	WI(p + M_DISP, disp);
	if (ix != 0) {
		rm = rb((uint16_t)(IXCOMB + ix));
		if (rm == -1) {
			error(0x3373, 0x3396);	/* "Invalid index register
						   combination" */
		} else if (rb(IMMKIND) == 0) {
			if (rm == 6) {
				rm |= 0x40;
				WI(disp + V_VAL, 0);
				WI(disp + V_TYPE, 0);
			}
		} else if (RI(disp + V_TYPE) == 0
		    && (v = RI(disp + V_VAL)) >= -0x80 && v <= 0x7f)
			rm |= 0x40;
		else
			rm |= 0x80;
	} else
		rm = 6;
	WI(p + M_RM, rm);
	return p;
}

/*
 * declare() (text 2dd0): .globl and .comm - an undefined symbol made
 * global, and numbered now if lookup() did not (-e, or -C and an L name:
 * numbered again for each declaration).
 */
void
declare(uint16_t sym)
{
	uint16_t num;

	if (RI(sym + S_TYPE) != 3) {
		error(0x3397, (uint16_t)(sym + S_NAME));	/* "Illegal redeclaration
								   of symbol " */
		return;
	}
	wb(sym + S_FLAGS, 1);
	if (!rb(EFLAG) && !(rb(CFLAG) && rb(sym + S_NAME) == 'L'))
		return;
	num = rw(NSYM);
	WI(NSYM, num + 1);
	WI(sym + S_NUM, num);
	if (num == 0)
		WI(SYMHEAD, sym);
	else
		WI(rw(SYMTAIL) + S_LNEXT, sym);
	WI(SYMTAIL, sym);
	WI(sym + S_LNEXT, 0);
}

/* setseg() (text 2e30): .text, .data, .bss, .end - the segment's size kept,
   the location from the next one's, its mark into the file */
void
setseg(uint16_t loc, int16_t seg, int16_t rec)
{
	switch (RI(DOT)) {
	case 2:
		WI(TSIZE, rw(LOC));
		break;
	case 4:
		WI(DSIZE, rw(LOC));
		break;
	case 6:
		WI(BSIZE, rw(LOC));
		break;
	}
	WI(LOC, rw(loc));
	WI(DOTVAL, rw(loc));
	WI(DOT, seg);
	PUTC(rec, rw(TMPF));
	WI(LOCALS, 0);
}

/*
 * expr() (text 2eb6): l op r into l - computed (eval()), or in pass 1 with
 * an operand not known yet a node in the heap for pass 2. The node is
 * made in expr()'s frame (the port's stack area): eval() writes into it.
 */
int16_t
expr(int16_t op, uint16_t l, uint16_t r)
{
	uint16_t node = as_push(10), val = as_push(2), type = as_push(2), p;
	int16_t res;

	WI(node + N_OP, op);
	WI(node + N_LTYPE, rw(l + V_TYPE));
	WI(node + N_LVAL, rw(l + V_VAL));
	WI(node + N_RTYPE, rw(r + V_TYPE));
	WI(node + N_RVAL, rw(r + V_VAL));
	res = eval(node, val, type);
	if (res == -1) {
		as_pop(14);
		return -1;
	}
	if (res == 1) {
		p = c_malloc(10);
		if (p == 0)
			fatal(0x33b8);		/* "No space for expression work
						   area!!" */
		for (int i = 0; i < 10; i++)
			wb((uint16_t)(p + i), rb((uint16_t)(node + i)));
		WI(l + V_TYPE, 1);
		WI(l + V_VAL, p);
	} else {
		WI(l + V_TYPE, rw(type));
		WI(l + V_VAL, rw(val));
	}
	as_pop(14);
	return 0;
}

/* deflabel() (text 2f54): a label - an undefined symbol gets the
   statement's location and segment */
void
deflabel(uint16_t sym)
{
	if (RI(sym + S_TYPE) == 3) {
		WI(sym + S_VAL, rw(DOTVAL));
		WI(sym + S_TYPE, rw(DOT));
		wb(sym + S_FLAGS, rb(sym + S_FLAGS) | 2);
	} else
		error(0x33dc, (uint16_t)(sym + S_NAME));	/* "Multilply defined
								   symbol " */
}

/* ---- pass 2 ------------------------------------------------------------ */

/*
 * pass2() (text 2f88): the object. The output opened four times - "w"
 * for the text and the header, "a" for the data and each relocation
 * part, each FILE put at its part's offset (offsets from the pass-1
 * sizes, sign-extended: a part of 32K or more puts them before the
 * file); the intermediate file read back record by record, every value
 * resolved, a relocation word for every word of text or data; padding
 * for an odd text or data size (not when the last segment was .bss:
 * AS-07); the symbols; the header again if pass 2 numbered more symbols.
 */
void
pass2(uint16_t outname)
{
	uint16_t curloc = TSIZE, txt, dat, trel, drel, cur, currel;
	uint16_t hdr = as_push(16), val = as_push(2), type = as_push(2);
	int16_t seg = 2, c, si = 0, rtype = 0;
	uint16_t base = 0, sym, node, hsyms;
	uint16_t a[1];

	/* eval()'s results are pass2()'s locals, which an error in an
	   expression leaves unset (the type) - where yyparse()'s frame was:
	   chkstk's far call to grow the stack, its return address 6752 and
	   the code segment, 1000 under the emulator */
	WI(type, 0x6752);
	WI(val, 0x1000);
	WI(TSIZE, (rw(TSIZE) + 1) & ~1);
	WI(DSIZE, (rw(DSIZE) + 1) & ~1);
	WI(BSIZE, (rw(BSIZE) + 1) & ~1);
	txt = cur = c_fopen(outname, 0x42f3);	/* "w" */
	dat = c_fopen(outname, 0x42f5);		/* "a" */
	trel = currel = c_fopen(outname, 0x42f7);
	drel = c_fopen(outname, 0x42f9);
	if (cur == 0 || dat == 0) {
		a[0] = outname;
		c_fprintf(STDERR, 0x42fb, a, 1);	/* "cannot open output file
							   %s\n" */
		as_exit(4);
	}
	c_fseek(dat, (int32_t)RI(TSIZE) + 16, 0);
	c_fseek(trel, (int32_t)RI(TSIZE) + RI(DSIZE) + 16, 0);
	c_fseek(drel, 2 * (int32_t)RI(TSIZE) + RI(DSIZE) + 16, 0);
	WI(hdr + 0, 0x107);
	WI(hdr + 2, rw(TSIZE));
	WI(hdr + 4, rw(DSIZE));
	WI(hdr + 6, rw(BSIZE));
	hsyms = (uint16_t)(RI(NSYM) * 12);
	WI(hdr + 8, hsyms);
	WI(hdr + 10, rw(ENTRY));
	WI(hdr + 12, 0);
	WI(hdr + 14, 0);
	c_fwrite(hdr, 16, 1, txt);
	c_rewind(rw(TMPF));
	WI(LINENO, 1);
	WI(BSIZE, 0);
	WI(DSIZE, 0);
	WI(TSIZE, 0);
	for (;;) {
		c = GETC(rw(TMPF));
		if (c == 0x84 || c == -1)
			break;
		if (c >= 0x80) {
			if (c == 0x80) {
				INCW(LINENO);
				continue;
			}
			if (c == 0x81 && seg != 2) {
				curloc = TSIZE;
				seg = 2;
				base = rw(curloc) & ~1;
				cur = txt;
				currel = trel;
			} else if (c == 0x82 && seg != 4) {
				curloc = DSIZE;
				seg = 4;
				base = rw(curloc) & ~1;
				cur = dat;
				currel = drel;
			} else if (c == 0x83 && seg != 6) {
				curloc = BSIZE;
				seg = 6;
				base = rw(curloc) & ~1;
			}
			continue;
		}
		switch (c & 0xf) {
		case 0:
			if (c & 0x10)
				si = GETC(rw(TMPF));
			else
				si = c_getw(rw(TMPF));
			rtype = 0;
			break;
		case 2:
		case 4:
		case 6:
			si = c_getw(rw(TMPF));
			rtype = (int16_t)(c & 0xf);
			break;
		case 3:
			sym = (uint16_t)c_getw(rw(TMPF));
			symval(sym);
			if (RI(sym + S_TYPE) & 8)
				si = 0;
			else
				si = RI(sym + S_VAL);
			rtype = RI(sym + S_TYPE);
			break;
		case 1:
			node = (uint16_t)c_getw(rw(TMPF));
			eval(node, val, type);
			si = RI(val);
			rtype = RI(type);
			break;
		default:	/* 5, 7 .. 15: nothing read, the last value */
			break;
		}
		if (c & 0x20) {			/* relative */
			if (rtype != seg && !(rtype & 8)) {
				error(0x4317, 0x4333);	/* "Illegal jump out of
							   segment" */
				if (c & 0x10) {
					if (seg != 6)
						PUTC(0, cur);
					INCW(curloc);
				} else {
					if (seg != 6)
						c_putw(0, cur);
					ww(curloc, (uint16_t)(rw(curloc) + 2));
				}
				rtype = 0;
			} else if (c & 0x10) {
				INCW(curloc);
				si = (int16_t)(si - RI(curloc));
				if (rtype & 8)
					error(0x4334, 0x4357);	/* "Short jump to external
								   not allowed" */
				else if (si < -0x80 || si > 0x7f)
					error(0x4358, 0x4370);	/* "Short jump out of
								   range" */
				rtype = 0;
				if (seg != 6)
					PUTC(si, cur);
			} else {
				ww(curloc, (uint16_t)(rw(curloc) + 2));
				si = (int16_t)(si - RI(curloc));
				if (rtype & 8)
					rtype |= 1;
				else
					rtype = 0;
				if (seg != 6)
					c_putw(si, cur);
			}
		} else if (c & 0x10) {		/* a byte */
			as_byte_checked(c, si, rtype);	/* EXTENSION: -1, AS-18 */
			INCW(curloc);
			if (seg != 6)
				PUTC(si, cur);
			if (rtype != 0) {
				error(0x4371, 0x439a);	/* "Relocatable values not
							   allowed for bytes" */
				rtype = 0;
			}
		} else {			/* a word */
			ww(curloc, (uint16_t)(rw(curloc) + 2));
			if (seg != 6)
				c_putw(si, cur);
		}
		if ((int16_t)(rw(curloc) - base) > 1) {
			if ((rw(curloc) & 1) && rtype != 0)
				rtype = (int16_t)(rtype | 0x8000);
			if (seg != 6)
				c_putw(rtype, currel);
			base = rw(curloc) & ~1;
		}
	}
	seg = rule_as_07(seg);		/* AS-07: padded after .bss (asrules/) */
	if (rw(TSIZE) & 1) {
		if (seg != 6)
			PUTC(0, txt);
		if (seg != 6)
			c_putw(0, trel);
	}
	if (rw(DSIZE) & 1) {
		if (seg != 6)
			PUTC(0, dat);
		if (seg != 6)
			c_putw(0, drel);
	}
	c_fclose(txt);
	c_fclose(dat);
	c_fclose(trel);
	symout(drel);
	if ((uint16_t)(RI(NSYM) * 12) != hsyms) {
		WI(hdr + 8, (uint16_t)(RI(NSYM) * 12));
		c_rewind(drel);
		c_fwrite(hdr, 16, 1, drel);
	}
	c_fclose(drel);
	as_pop(20);
}

/*
 * symval() (text 356e): a symbol's value for pass 2 - one defined by an
 * expression evaluated (a loop is an error), an undefined one made an
 * external (made global: -ng makes it an error instead), an undefined
 * local label reported.
 */
int16_t
symval(uint16_t sym)
{
	uint16_t v, t;
	int16_t r;
	uint16_t a[2];

	if (RI(sym + S_TYPE) == 1) {
		if (rb(sym + S_FLAGS) & 4) {
			error(0x439b, (uint16_t)(sym + S_NAME));	/* "Reference loop in
								   definition of symbol " */
			return -1;
		}
		wb(sym + S_FLAGS, rb(sym + S_FLAGS) | 4);
		v = as_push(2);
		t = as_push(2);
		r = eval(rw(sym + S_VAL), v, t);
		wb(sym + S_FLAGS, rb(sym + S_FLAGS) & ~4);
		if (r == -1) {
			as_pop(4);
			WI(sym + S_VAL, 0);
			WI(sym + S_TYPE, 0);
			return -1;
		}
		WI(sym + S_VAL, rw(v));
		WI(sym + S_TYPE, rw(t));
		as_pop(4);
		return 0;
	}
	if (RI(sym + S_TYPE) == 3) {
		if (!(rb(sym + S_FLAGS) & 8)) {
			if (!rb(GFLAG)) {
				error(0x43c3, (uint16_t)(sym + S_NAME));	/* "Undefined
									   symbol " */
				return 0;
			}
			if (!(rb(sym + S_FLAGS) & 1))
				declare(sym);
			WI(sym + S_TYPE, (rw(sym + S_NUM) << 4) | 8);
			return 0;
		}
		a[0] = rw(sym + S_NAME);
		a[1] = rw(LINENO);
		c_fprintf(rw(LISTF), 0x43d5, a, 2);	/* "Undefined local symbol
							   #%d, line %d!\n" */
		INCW(NERR);
		as_v30_error();		/* EXTENSION: -1's report (v30/) */
	}
	return 0;
}

/*
 * eval() (text 3640): a node's operation - its operands resolved first
 * (operand(): in pass 1 one not known gives 1); the arithmetic in 16 bits
 * without precedence; a sum needs an absolute side, a difference an
 * absolute right side or two values of one segment, the rest two
 * absolute values. A division by zero (or of -32768 by -1) traps the
 * 8086: the original dies there (AS-09), the port refuses.
 */
int16_t
eval(uint16_t node, uint16_t pval, uint16_t ptype)
{
	int16_t op, lt, lv, rt, rv;

	if (operand((uint16_t)(node + N_LTYPE)) == -1
	    || operand((uint16_t)(node + N_RTYPE)) == -1) {
		if (rb(PASS) == 1)
			return 1;
		WI(pval, 0);
		WI(ptype, 0);
		return -1;
	}
	op = RI(node + N_OP);
	lt = RI(node + N_LTYPE);
	lv = RI(node + N_LVAL);
	rt = RI(node + N_RTYPE);
	rv = RI(node + N_RVAL);
	switch (op) {
	case '+':
		WI(pval, lv + rv);
		if (lt == 0) {
			WI(ptype, rt);
			return 0;
		}
		if (rt != 0)
			goto bad;
		WI(ptype, lt);
		return 0;
	case '-':
		WI(pval, lv - rv);
		if (lt != 0 && !(rt & 8) && rt != 0) {
			if (rt != lt)
				goto bad;
			WI(ptype, 0);
			return 0;
		}
		if (rt != 0)
			goto bad;
		WI(ptype, lt);
		return 0;
	case '*':
		WI(pval, (int16_t)(lv * rv));
		WI(ptype, 0);
		break;
	case '/':
	case '^':
		if (rv == 0 || (lv == -0x8000 && rv == -1)) {
			/* AS-09: the division the 8086 traps on (asrules/) */
			if (rule_as_09(op, rv, pval, ptype))
				return -1;
			astrap("a division by zero (or of -32768 by -1) in an "
			    "expression: the original dies (AS-09)");
		}
		WI(pval, op == '/' ? lv / rv : lv % rv);
		WI(ptype, 0);
		break;
	case '&':
		WI(pval, lv & rv);
		WI(ptype, 0);
		break;
	case '!':
		WI(pval, lv | rv);
		WI(ptype, 0);
		break;
	case T_SHR:
		WI(pval, sar16(lv, (unsigned)rv));
		WI(ptype, 0);
		break;
	case T_SHL:
		WI(pval, shl16((uint16_t)lv, (unsigned)rv));
		WI(ptype, 0);
		break;
	case '~':
		WI(pval, ~lv);
		WI(ptype, 0);
		if (lt != 0)
			goto bad;
		return 0;
	default:
		return 0;
	}
	if (lt != 0 || rt != 0)
		goto bad;
	return 0;
bad:
	error(0x43fb, 0x441a);		/* "Illegal relocatable expression" */
	return -1;
}

/*
 * operand() (text 38b6): a value made known - in pass 1 a symbol not
 * defined yet or an expression gives -1; in pass 2 a symbol's value and
 * type (an external's value 0), an expression evaluated.
 */
int16_t
operand(uint16_t v)
{
	uint16_t sym, val, type;

	if (rb(PASS) == 1) {
		if (RI(v + V_TYPE) == 3 || RI(v + V_TYPE) == 1)
			return -1;
		return 0;
	}
	if (RI(v + V_TYPE) == 3) {
		sym = rw(v + V_VAL);
		if (symval(sym) == -1)
			return -1;
		WI(v + V_TYPE, rw(sym + S_TYPE));
		if (RI(sym + S_TYPE) & 8)
			WI(v + V_VAL, 0);
		else
			WI(v + V_VAL, rw(sym + S_VAL));
	} else if (RI(v + V_TYPE) == 1) {
		val = as_push(2);
		type = as_push(2);
		if (eval(rw(v + V_VAL), val, type) == -1) {
			as_pop(4);
			return -1;
		}
		WI(v + V_TYPE, rw(type));
		WI(v + V_VAL, rw(val));
		as_pop(4);
	}
	return 0;
}

/*
 * symout() (text 3932): the symbol table - each symbol's first eight
 * characters, its type (1 absolute, 2 text, 3 data, 4 bss, 0 else; 040 if
 * global) and its value - an external's own value, 0 or a .comm's size.
 */
void
symout(uint16_t iop)
{
	uint16_t sym, ent = as_push(12);
	int16_t t;

	for (sym = rw(SYMHEAD); sym != 0; sym = rw(sym + S_LNEXT)) {
		c_strncpy(ent, (uint16_t)(sym + S_NAME), 8);
		symval(sym);
		WI(ent + 10, rw(sym + S_VAL));
		t = (rb(sym + S_FLAGS) & 1) ? 0x20 : 0;
		switch ((uint16_t)RI(sym + S_TYPE)) {
		case 0:
			t |= 1;
			break;
		case 2:
			t |= 2;
			break;
		case 4:
			t |= 3;
			break;
		case 6:
			t |= 4;
			break;
		}
		WI(ent + 8, t);
		c_fwrite(ent, 12, 1, iop);
	}
	as_pop(12);
}
