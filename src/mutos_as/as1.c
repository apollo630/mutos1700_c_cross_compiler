/*
 * as1.c - yyparse() of the original as (text 00b6 to 2030;
 * tests/realbin/asmap.txt): v7's yaccpar on the binary's tables (in the
 * image: yyexca, yyact, yypact, yypgo, yyr1, yyr2, yychk, yydef), and the
 * grammar's actions, which write pass 1's intermediate file. The grammar,
 * read from the tables (tests/realbin/astables.py --grammar; the rule
 * numbers are yacc's, the names the port's):
 *
 *   1 file: stmts                     78 st: FNOWAIT2
 *   2 stmts: stmts line               79 st: FMEM m
 *   3 stmts: line                     80 st: FMEMNW m
 *   4 line: labels st '\n'            81 st: FARITH
 *   5 line: labels '\n'               82 st: FARITH ST ',' ST '(' NUM ')'
 *   6 line: st '\n'                   83 st: FARITH ST '(' NUM ')' ',' ST
 *   7 line: labels sym '=' e '\n'     84 st: FARITHP ST '(' NUM ')' ',' ST
 *   8 line: sym '=' e '\n'            85 st: TEXT
 *   9 line: '\n'                      86 st: DATA
 *  10 strm:                           87 st: BSS
 *  11 line: INSRT '"' strm sname '\n' 88 st: COMM NAME ',' e
 *  12 line: error '\n'                89 st: BYTE blist
 *  13 st: e                           90 st: WORD wlist
 *  14 st: imm                         91 st: DLPTR dlist
 *  15 st: MOV                         92 st: ASCIZ
 *  16 st: MOV m ',' REG               93 st: ASCII
 *  17 st: MOV m ',' imm               94 st: FLOAT
 *  18 st: MOV m ',' SREG              95 st: DOUBLE
 *  19 st: MOV REG ',' m               96 st: LIST
 *  20 st: MOV REG ',' REG             97 st: NLIST
 *  21 st: MOV REG ',' imm             98 st: EVEN
 *  22 st: MOV REG ',' SREG            99 st: GLOBL glist
 *  23 st: MOV SREG ',' m             100 st: GLOBL
 *  24 st: MOV SREG ',' REG           101 st: BLKB e
 *  25 st: PUSH m                     102 st: BLKW e
 *  26 st: PUSH REG                   103 st: END e
 *  27 st: PUSH SREG                  104 st: END
 *  28 st: POP m                      105 blist: blist ',' e
 *  29 st: POP REG                    106 blist: e
 *  30 st: POP SREG                   107 blist: blist ',' imm
 *  31 st: XCHG m ',' REG             108 blist: imm
 *  32 st: XCHG REG ',' m             109 wlist: wlist ',' e
 *  33 st: XCHG REG ',' REG           110 wlist: e
 *  34 st: IN e                       111 wlist: wlist ',' imm
 *  35 st: IN                         112 wlist: imm
 *  36 st: OUT e                      113 dlist: dlist ',' e
 *  37 st: OUT                        114 dlist: e
 *  38 st: NOARG                      115 glist: glist ',' NAME
 *  39 st: LEA REG ',' m              116 glist: NAME
 *  40 st: ARITH                      117 m: ix
 *  41 st: ARITH m ',' REG            118 m: imm ix
 *  42 st: ARITH m ',' imm            119 m: e
 *  43 st: ARITH REG ',' m            120 m: e ix
 *  44 st: ARITH REG ',' imm          121 ix: '(' REG ')'
 *  45 st: ARITH REG ',' REG          122 ix: '(' REG ')' '(' REG ')'
 *  46 st: INCDEC m                   123 e: e op t
 *  47 st: INCDEC REG                 124 e: t
 *  48 st: MULDIV m                   125 t: '+' p
 *  49 st: MULDIV REG                 126 t: '-' p
 *  50 st: SHIFT m ',' imm            127 t: '~' p
 *  51 st: SHIFT m ',' REG            128 t: p
 *  52 st: SHIFT REG ',' imm          129 p: NUM
 *  53 st: SHIFT REG ',' REG          130 p: '[' NAME ']'
 *  54 st: JMP e                      131 p: '{' NAME '}'
 *  55 st: JMP '@' m                  132 p: sym
 *  56 st: JMP '@' REG                133 op: '+'  134 op: '-'
 *  57 st: JMP REG                    135 op: '*'  136 op: '/'
 *  58 st: JMPI e ',' imm             137 op: '&'  138 op: '!'
 *  59 st: JMPI e                     139 op: '^'  140 op: SHR
 *  60 st: JMPI '@' m                 141 op: SHL
 *  61 st: JMPI '@' REG               142 imm: '*' e
 *  62 st: JMPI REG                   143 imm: '#' e
 *  63 st: RET                        144 labels: labels label
 *  64 st: RET imm                    145 labels: label
 *  65 st: RETI                       146 label: NAME ':'
 *  66 st: RETI imm                   147 label: LOCAL ':'
 *  67 st: JSHORT e                   148 sym: NAME
 *  68 st: BRANCH e                   149 sym: LOCAL
 *  69 st: BRANCH '@' m               150 sname: schars SDELIM
 *  70 st: BRANCH '@' REG             151 schars: schars SCHAR
 *  71 st: BRANCH REG                 152 schars:
 *  72 st: INT imm
 *  73 st: SEG SREG
 *  74 st: TARGREF
 *  75 st: TEXTREF
 *  76 st: FREG ST '(' NUM ')'
 *  77 st: FNOWAIT
 *
 * The tokens of the words (optab's second field): 257 ARITH, 258 BRANCH,
 * 259 JMP, 260 JMPI, 261 IN, 262 INCDEC, 263 INT, 264 FREG, 265 FNOWAIT,
 * 266 FNOWAIT2, 267 FMEM, 268 FMEMNW, 269 FARITH, 270 FARITHP, 271 JSHORT,
 * 272 LEA, 273 MOV, 274 OUT, 275 POP, 276 PUSH, 277 RET, 278 RETI,
 * 279 SEG, 280 SHIFT, 281 MULDIV, 282 NOARG, 283 XCHG; of the directives
 * 284 .targref .. 309 .double (lookdir()); 310 .. 319 as.h.
 *
 * With -1 the parser runs on the tables of the grammar with the 80186/V30
 * forms added (v30/v30tab.c), the rules after 152 being theirs
 * (v30/v30.c); without it, on the original's.
 */
#include "as.h"
#include "asrules/asrules.h"
#include "v30/v30.h"

/* the parser's tables: the image's, or -1's (v30/v30tab.c) */
static const int16_t *t_exca, *t_act, *t_pact, *t_pgo, *t_r1, *t_r2, *t_chk,
    *t_def;
static int16_t t_last;

static int16_t img_exca[6], img_act[YYLAST], img_pact[254], img_pgo[22],
    img_r1[153], img_r2[153], img_chk[254], img_def[254];

static void
load(int16_t *t, uint16_t a, int n)
{
	int i;

	for (i = 0; i < n; i++)
		t[i] = RI(a + 2 * i);
}

static void
tables(void)
{
	if (as_v30_tables(&t_exca, &t_act, &t_pact, &t_pgo, &t_r1, &t_r2,
	    &t_chk, &t_def, &t_last))
		return;
	load(img_exca, YYEXCA, 6);
	load(img_act, YYACT, YYLAST);
	load(img_pact, YYPACT, 254);
	load(img_pgo, YYPGO, 22);
	load(img_r1, YYR1, 153);
	load(img_r2, YYR2, 153);
	load(img_chk, YYCHK, 254);
	load(img_def, YYDEF, 254);
	t_exca = img_exca;
	t_act = img_act;
	t_pact = img_pact;
	t_pgo = img_pgo;
	t_r1 = img_r1;
	t_r2 = img_r2;
	t_chk = img_chk;
	t_def = img_def;
	t_last = YYLAST;
}

/* $k of a rule of n symbols: the value stack's word (n - k) below yypvt */
#define	V(o)	rw((uint16_t)(pvt - (o)))
#define	OPC(e)	RI((uint16_t)(e) + 4)		/* a word's opcode field */
#define	OPX(e)	RI((uint16_t)(e) + 6)		/* its extra field */
#define	REGNO(r) rb((uint16_t)(G_REGNO + (r)))	/* yyparse()'s own tables */
#define	REGSZ(r) rb((uint16_t)(G_REGSZ + (r)))
#define	SETVAL(v) WI(YYVAL, (v))

/* the w bit of a word with a register: a word instruction and a word
   register */
static int16_t
wreg(uint16_t opc, int16_t reg)
{
	return (OPC(opc) == 2 && REGSZ(reg) == 0x10) ? 1 : 0;
}

/* the actions of rules 7 and 8: sym = e (sym "." moves the location,
   bytes 0 in between) */
static void
assign(uint16_t sym, uint16_t val)
{
	if (rb(sym + S_FLAGS) & 2) {
		error(0x200a, (uint16_t)(sym + S_NAME));	/* "Cannot redefine
								   symbol " */
		return;
	}
	if (sym != DOT) {
		rule_as_08(val);	/* AS-08: name = sym, sym not defined yet */
		WI(sym + S_TYPE, rw(val + V_TYPE));
		WI(sym + S_VAL, rw(val + V_VAL));
		return;
	}
	if (RI(val + V_VAL) < RI(DOTVAL)
	    && (RI(val + V_TYPE) != RI(DOT) || RI(val + V_TYPE) != 0)) {
		error(0x2022, 0x2046);	/* "Illegal location counter assignment" */
		return;
	}
	WI(sym + S_VAL, rw(val + V_VAL));
	while (rw(val + V_VAL) != rw(LOC)) {
		PUTC(0x10, rw(TMPF));
		PUTC(0, rw(TMPF));
		INCW(LOC);
	}
}

/* the value of an index register: its bits, or an error */
static int16_t
ixreg(int16_t reg)
{
	return rb((uint16_t)(IXRM + REGNO(reg)));
}

/*
 * EXTENSION (the rule AS-18, asrules/as_18.c): the immediate written as a
 * byte by the actions of the forms that do - lo..hi the range of the form
 * (rules 17, 21, 42, 44, 72). Without the rule it is emit_vbyte().
 */
static void
imm8(int16_t lo, int16_t hi)
{
	if (rule_as_18(rw(IMMED), lo, hi))	/* AS-18: out of the form's range */
		return;
	emit_vbyte(rw(IMMED));
}

/* a new value from the pool */
static uint16_t
newval(void)
{
	uint16_t v = rw(VALPTR);

	WI(LASTVAL, v);
	WI(VALPTR, v + 4);
	SETVAL(v);
	return v;
}

/*
 * The actions. A rule's action returns 0, or 1 for YYERROR (yaccpar's
 * yyerrlab). tmp is yyparse()'s local at bp-0x13e (R11's FILE, R42's
 * extra field), which the actions share.
 */
static int
action(int16_t rule, uint16_t pvt)
{
	int16_t w, x, a, b;
	uint16_t p, f;
	uint16_t args[1];

	if (rule_as_20(rule, pvt))	/* AS-20: bc, bnc (asrules/) */
		return 0;
	if (rule_as_11(rule, pvt))	/* AS-11: a branch to @m, @reg (asrules/) */
		return 0;
	switch (rule) {
	case 2:
	case 3:
		endstmt();
		break;
	case 7:
	case 8:
		assign(V(6), V(2));
		break;
	case 10:
		wb(STRMODE, 1);
		WI(INSPTR, INSNAME);
		wb(DELIM, '"');
		break;
	case 11:
		f = c_fopen(INSNAME, 0x2084);			/* "r" */
		if (f == 0) {
			error(0x2086, INSNAME);	/* "Cannot open insert file " */
			args[0] = INSNAME;
			c_fprintf(STDERR, 0x209f, args, 1);
		} else if (RI(NINS) >= 10) {
			error(0x20bb, 0x20d3);	/* "Too many nested inserts" */
			c_fprintf(STDERR, 0x20d4, args, 0);
			c_fclose(f);
		} else {
			WI(INSSTK + 2 * RI(NINS), rw(INF));
			INCW(NINS);
			WI(INF, f);
		}
		break;
	case 12:
		WI(YYERRFLAG, 0);
		WI(YYCHAR, -1);
		break;
	case 13:
		emit_vword(V(0));
		break;
	case 14:
		emit_vword(rw(IMMED));
		break;
	case 15:
		if (OPC(V(0)) == 1)
			emit_byte(0xa4);
		else
			error(0x20ed, 0x20fa);	/* "syntax error" */
		break;
	case 16:
		emit_rr(V(6), 0, V(4), RI(pvt));
		break;
	case 17:
		w = OPC(V(6)) == 2 ? 1 : 0;
		WI(WBIT, w);
		emit_byte(w | 0xc6);
		emit_modrm(V(4), 0);
		if (RI(WBIT))
			emit_vword(rw(IMMED));
		else
			imm8(-128, 255);	/* EXTENSION: emit_vbyte(), AS-18 */
		break;
	case 18:
		emit_seg(0, 0, V(4), 0, REGNO(V(0)));
		break;
	case 19:
		emit_rr(V(6), 1, V(0), RI(pvt - 4));
		break;
	case 20:
		w = wreg(V(6), RI(pvt - 4));
		WI(WBIT, w);
		chkreg(RI(pvt - 4), w);
		chkreg(RI(pvt), w);
		emit_byte(w | 0x8a);
		emit_byte(REGNO(V(0)) | (REGNO(V(4)) << 3) | 0xc0);
		break;
	case 21:
		w = (int16_t)(wreg(V(6), RI(pvt - 4)) << 3);
		WI(WBIT, w);
		chkreg(RI(pvt - 4), w);
		emit_byte(REGNO(V(4)) | w | 0xb0);
		if (RI(WBIT))
			emit_vword(rw(IMMED));
		else
			imm8(-128, 255);	/* EXTENSION: emit_vbyte(), AS-18 */
		break;
	case 22:
		emit_seg(1, 0, 0, RI(pvt - 4), REGNO(V(0)));
		break;
	case 23:
		emit_seg(0, 1, V(0), 0, REGNO(V(4)));
		break;
	case 24:
		emit_seg(1, 1, 0, RI(pvt), REGNO(V(4)));
		break;
	case 25:
		emit_byte(0x1ff);
		emit_modrm(V(0), 6);
		break;
	case 26:
		chkreg(RI(pvt), 1);
		emit_byte(REGNO(V(0)) | 0x50);
		break;
	case 27:
		emit_byte((REGNO(V(0)) << 3) | 6);
		break;
	case 28:
		emit_byte(0x8f);
		emit_modrm(V(0), 0);
		break;
	case 29:
		chkreg(RI(pvt), 1);
		emit_byte(REGNO(V(0)) | 0x58);
		break;
	case 30:
		emit_byte((REGNO(V(0)) << 3) | 7);
		break;
	case 31:
		w = wreg(V(6), RI(pvt));
		WI(WBIT, w);
		chkreg(RI(pvt), w);
		emit_byte(w | 0x86);
		emit_modrm(V(4), REGNO(V(0)));
		break;
	case 32:
		w = wreg(V(6), RI(pvt - 4));
		WI(WBIT, w);
		chkreg(RI(pvt - 4), w);
		emit_byte(w | 0x86);
		emit_modrm(V(0), REGNO(V(4)));
		break;
	case 33:
		w = wreg(V(6), RI(pvt - 4));
		WI(WBIT, w);
		chkreg(RI(pvt - 4), w);
		chkreg(RI(pvt), w);
		if (RI(WBIT) && REGNO(V(4)) == 0)
			emit_byte(REGNO(V(0)) | 0x90);
		else if (RI(WBIT) && REGNO(V(0)) == 0)
			emit_byte(REGNO(V(4)) | 0x90);
		else {
			emit_byte(RI(WBIT) | 0x86);
			emit_byte(REGNO(V(0)) | (REGNO(V(4)) << 3) | 0xc0);
		}
		break;
	case 34:
		w = OPC(V(2)) == 2 ? 1 : 0;
		WI(WBIT, w);
		emit_byte(w | 0xe4);
		emit_vbyte(V(0));
		break;
	case 35:
		w = OPC(V(0)) == 2 ? 1 : 0;
		WI(WBIT, w);
		emit_byte(w | 0xec);
		break;
	case 36:
		w = OPC(V(2)) == 2 ? 1 : 0;
		WI(WBIT, w);
		emit_byte(w | 0xe6);
		emit_vbyte(V(0));
		break;
	case 37:
		w = OPC(V(0)) == 2 ? 1 : 0;
		WI(WBIT, w);
		emit_byte(w | 0xee);
		break;
	case 38:
		as_v30_word(V(0));		/* EXTENSION: -1's report */
		emit_byte(rule_as_04(V(0)));	/* AS-04: aam's opcode (asrules/) */
		if (OPX(V(0)) != 0)
			emit_byte(OPX(V(0)));
		break;
	case 39:
		as_v30_word(V(6));		/* EXTENSION: -1's report */
		chkreg(RI(pvt - 4), 1);
		emit_byte(OPC(V(6)));
		emit_modrm(V(0), REGNO(V(4)));
		break;
	case 40:
		if (OPX(V(0)) == 7 && OPC(V(0)) == 1)
			emit_byte(0xa6);
		else
			error(0x20fb, 0x2108);	/* "syntax error" */
		break;
	case 41:
		w = wreg(V(6), RI(pvt));
		WI(WBIT, w);
		chkreg(RI(pvt), w);
		emit_byte(RI(G_SHIFT + 2 * OPX(V(6))) | w);
		emit_modrm(V(4), REGNO(V(0)));
		break;
	case 42:
		if (OPC(V(6)) == 1)
			w = 0;
		else {
			x = OPX(V(6));
			if (rb(IMMKIND) == 8 && x != 1 && x != 4 && x != 6 && x != 8)
				w = 3;
			else
				w = 1;
		}
		WI(WBIT, w);
		emit_byte((OPX(V(6)) == 8 ? 0xf6 : 0x80) | w);
		emit_modrm(V(4), OPX(V(6)) & 7);
		if (RI(WBIT) == 1)
			emit_vword(rw(IMMED));
		else			/* EXTENSION: emit_vbyte(), AS-18 */
			imm8(-128, RI(WBIT) == 3 ? 127 : 255);
		break;
	case 43:
		w = wreg(V(6), RI(pvt - 4));
		WI(WBIT, w);
		chkreg(RI(pvt - 4), w);
		if (OPX(V(6)) != 8)
			WI(WBIT, RI(WBIT) | 2);
		emit_byte(RI(G_SHIFT + 2 * OPX(V(6))) | RI(WBIT));
		emit_modrm(V(0), REGNO(V(4)));
		break;
	case 44:
		if (OPC(V(6)) == 1 || REGSZ(V(4)) == 8)
			w = 0;
		else {
			x = OPX(V(6));
			if (rb(IMMKIND) == 8 && x != 1 && x != 4 && x != 6 && x != 8)
				w = 3;
			else
				w = 1;
		}
		WI(WBIT, w);
		chkreg(RI(pvt - 4), w);
		if (REGNO(V(4)) == 0) {
			WI(WBIT, RI(WBIT) & 1);
			emit_byte(RI(G_SHIFTI + 2 * OPX(V(6))) | RI(WBIT));
		} else {
			emit_byte((OPX(V(6)) == 8 ? 0xf6 : 0x80) | RI(WBIT));
			emit_byte(REGNO(V(4)) | (OPX(V(6)) << 3) | 0xc0);
		}
		if (RI(WBIT) == 1)
			emit_vword(rw(IMMED));
		else			/* EXTENSION: emit_vbyte(), AS-18 */
			imm8(-128, RI(WBIT) == 3 ? 127 : 255);
		break;
	case 45:
		w = wreg(V(6), RI(pvt - 4));
		WI(WBIT, w);
		chkreg(RI(pvt - 4), w);
		chkreg(RI(pvt), w);
		if (OPX(V(6)) != 8)
			WI(WBIT, RI(WBIT) | 2);
		emit_byte(RI(G_SHIFT + 2 * OPX(V(6))) | RI(WBIT));
		emit_byte(REGNO(V(0)) | (REGNO(V(4)) << 3) | 0xc0);
		break;
	case 46:
		w = OPC(V(2)) == 2 ? 1 : 0;
		WI(WBIT, w);
		emit_byte(w | 0x1fe);
		emit_modrm(V(0), OPX(V(2)) == 1 ? 0 : 1);
		break;
	case 47:
		if (OPC(V(2)) == 1 || REGSZ(V(0)) == 8) {
			chkreg(RI(pvt), 0);
			emit_byte(0x1fe);
			emit_byte(REGNO(V(0)) | (OPX(V(2)) == 1 ? 0 : 8) | 0xc0);
		} else {
			chkreg(RI(pvt), 1);
			emit_byte(REGNO(V(0)) | (OPX(V(2)) == 1 ? 0x40 : 0x48));
		}
		break;
	case 48:
		w = OPC(V(2)) == 2 ? 1 : 0;
		WI(WBIT, w);
		emit_byte(w | 0xf6);
		emit_modrm(V(0), OPX(V(2)));
		break;
	case 49:
		w = wreg(V(2), RI(pvt));
		WI(WBIT, w);
		chkreg(RI(pvt), w);
		emit_byte(w | 0xf6);
		emit_byte(REGNO(V(0)) | (OPX(V(2)) << 3) | 0xc0);
		break;
	case 50:
		w = OPC(V(6)) == 2 ? 1 : 0;
		WI(WBIT, w);
		if (RI(rw(IMMED) + V_VAL) != 1) {
			if (as_v30_shift(V(6), V(4), -1))	/* EXTENSION: -1 */
				break;
			error(0x2109, 0x2115);	/* "Value error" */
		} else {
			emit_byte(RI(WBIT) | 0xd0);
			emit_modrm(V(4), OPX(V(6)));
		}
		break;
	case 51:
		w = OPC(V(6)) == 2 ? 1 : 0;
		WI(WBIT, w);
		if (REGNO(V(0)) != 1)
			error(0x2116, 0x2122);	/* "Value error" */
		else {
			emit_byte(RI(WBIT) | 0xd2);
			emit_modrm(V(4), OPX(V(6)));
		}
		break;
	case 52:
		w = wreg(V(6), RI(pvt - 4));
		WI(WBIT, w);
		chkreg(RI(pvt - 4), w);
		if (RI(rw(IMMED) + V_VAL) != 1) {
			if (as_v30_shift(V(6), 0, RI(pvt - 4)))	/* EXTENSION */
				break;
			error(0x2123, 0x212f);	/* "Value error" */
		} else {
			emit_byte(RI(WBIT) | 0xd0);
			emit_byte(REGNO(V(4)) | (OPX(V(6)) << 3) | 0xc0);
		}
		break;
	case 53:
		w = wreg(V(6), RI(pvt - 4));
		WI(WBIT, w);
		chkreg(RI(pvt - 4), w);
		if (REGNO(V(0)) != 1)
			error(0x2130, 0x213c);	/* "Value error" */
		else {
			emit_byte(RI(WBIT) | 0xd2);
			emit_byte(REGNO(V(4)) | (OPX(V(6)) << 3) | 0xc0);
		}
		break;
	case 54:
		emit_byte(OPC(V(2)) == 1 ? 0xe8 : 0xe9);
		emit_rel(V(0));
		break;
	case 55:
		emit_byte(0x1ff);
		emit_modrm(V(0), OPC(V(4)) == 1 ? 2 : 4);
		break;
	case 56:
		chkreg(RI(pvt), 1);
		emit_byte(0x1ff);
		emit_byte(REGNO(V(0)) | (OPC(V(4)) == 1 ? 0xd0 : 0xe0));
		break;
	case 57:
		chkreg(RI(pvt), 1);
		emit_byte(0x1ff);
		emit_byte(REGNO(V(0)) | (OPC(V(2)) == 1 ? 0xd0 : 0xe0));
		break;
	case 58:
		emit_byte(OPC(V(6)) == 1 ? 0x9a : 0xea);
		emit_vword(V(4));
		emit_vword(rw(IMMED));
		break;
	case 59:
		if (rule_as_12())	/* AS-12: jmpi, calli without a segment */
			break;
		emit_byte(OPC(V(2)) == 1 ? 0x9a : 0xea);
		emit_vword(V(0));
		emit_byte(0);
		emit_byte(0);
		emit_byte(0);
		emit_byte(0);
		break;
	case 60:
		emit_byte(0x1ff);
		emit_modrm(V(0), OPC(V(4)) == 1 ? 3 : 5);
		break;
	case 61:
		chkreg(RI(pvt), 1);
		emit_byte(0x1ff);
		emit_byte(REGNO(V(0)) | (OPC(V(4)) == 1 ? 0xd8 : 0xe8));
		break;
	case 62:
		chkreg(RI(pvt), 1);
		emit_byte(0x1ff);
		emit_byte(REGNO(V(0)) | (OPC(V(2)) == 1 ? 0xd8 : 0xe8));
		break;
	case 63:
		emit_byte(0xc3);
		break;
	case 64:
		emit_byte(0xc2);
		emit_vword(rw(IMMED));
		break;
	case 65:
		emit_byte(0xcb);
		break;
	case 66:
		emit_byte(0xca);
		emit_vword(rw(IMMED));
		break;
	case 67:
		emit_byte(OPC(V(2)));
		emit_rel8(V(0));
		break;
	case 68:
		emit_byte(OPC(V(2)));
		emit_byte(3);
		emit_byte(0xe9);
		emit_rel(V(0));
		break;
	case 69:
		p = V(0);
		if (RI(p + M_RM) == 6)
			WI(BSKIP, 4);
		else {
			WI(BMOD, sar16(RI(p + M_RM), 6) & 3);
			if (RI(BMOD) == 2)
				WI(BSKIP, 4);
			else if (RI(BMOD) == 1)
				WI(BSKIP, 3);
			else
				WI(BSKIP, 2);
		}
		emit_byte(OPC(V(4)));
		emit_byte(RI(BSKIP));
		emit_byte(0xea);
		emit_modrm(V(0), 4);
		break;
	case 70:
		chkreg(RI(pvt), 1);
		emit_byte(OPC(V(4)));
		emit_byte(2);
		emit_byte(0xea);
		emit_byte(REGNO(V(0)) | 0xe0);
		break;
	case 71:
		chkreg(RI(pvt), 1);
		emit_byte(OPC(V(2)));
		emit_byte(2);
		emit_byte(0xea);
		emit_byte(REGNO(V(0)) | 0xe0);
		break;
	case 72:
		if (RI(rw(IMMED) + V_TYPE) == 0 && RI(rw(IMMED) + V_VAL) == 3)
			emit_byte(0xcc);
		else {
			emit_byte(0xcd);
			imm8(0, 255);	/* EXTENSION: emit_vbyte(), AS-18 */
		}
		break;
	case 73:
		emit_byte((REGNO(V(0)) << 3) | 0x26);
		break;
	case 74:
	case 75:
		break;
	case 76:
		chkst(RI(pvt - 2));
		emit_byte(OPC(V(8)));
		emit_byte(OPX(V(8)) | RI(pvt - 2));
		break;
	case 77:
	case 78:
		emit_byte(OPC(V(0)));
		emit_byte(OPX(V(0)));
		break;
	case 79:
	case 80:
		emit_byte(OPC(V(2)));
		emit_modrm(V(0), OPX(V(2)));
		break;
	case 81:
		emit_byte(OPC(V(0)) | 4);
		emit_byte(OPX(V(0)) | 1);
		break;
	case 82:
		chkst(RI(pvt - 2));
		emit_byte(OPC(V(0xc)));
		emit_byte(OPX(V(0xc)) | RI(pvt - 2));
		break;
	case 83:
		chkst(RI(pvt - 6));
		emit_byte(OPC(V(0xc)) | 4);
		emit_byte(OPX(V(0xc)) | RI(pvt - 6));
		break;
	case 84:
		chkst(RI(pvt - 6));
		emit_byte(OPC(V(0xc)));
		emit_byte(OPX(V(0xc)) | RI(pvt - 6));
		break;
	case 85:
		setseg(TSIZE, 2, 0x81);
		break;
	case 86:
		setseg(DSIZE, 4, 0x82);
		break;
	case 87:
		setseg(BSIZE, 6, 0x83);
		break;
	case 88:
		declare(V(4));
		if (RI(V(0) + V_TYPE) != 0)
			error(0x213d, 0x2154);	/* "Illegal value for COMM" */
		else
			WI(V(4) + S_VAL, rw(V(0) + V_VAL));
		break;
	case 92:
		do_string();
		emit_byte(0);
		break;
	case 93:
		do_string();
		break;
	case 94:
		do_float(4);
		break;
	case 95:
		do_float(8);
		break;
	case 96:
		if (rb(LISTING) == 0)
			wb(LISTING, 1);
		break;
	case 97:
		if (rb(LISTING) == 1)
			wb(LISTING, 0);
		break;
	case 98:
		WI(LOC, (rw(LOC) + 1) & ~1);
		break;
	case 101:
		if (RI(V(0) + V_TYPE) == 0)
			WI(LOC, rw(LOC) + rw(V(0) + V_VAL));
		else
			error(0x2155, 0x217d);	/* "Invalid expression for block
						   allocation" */
		break;
	case 102:
		if (RI(V(0) + V_TYPE) == 0)
			WI(LOC, rw(LOC) + 2 * rw(V(0) + V_VAL));
		else
			error(0x217e, 0x21a6);
		break;
	case 103:
		setseg(TSIZE, 2, 0x84);
		if (RI(V(0) + V_TYPE) == 2)
			WI(ENTRY, rw(V(0) + V_VAL));
		else {
			WI(ENTRY, 0);
			error(0x21a7, 0x21bd);	/* "Invalid start address" */
		}
		wb(ATEND, 1);
		break;
	case 104:
		setseg(TSIZE, 2, 0x84);
		WI(ENTRY, 0);
		wb(ATEND, 1);
		break;
	case 105:
	case 106:
		emit_vbyte(V(0));
		WI(VALPTR, VALPOOL);
		break;
	case 107:
	case 108:
		emit_vbyte(rw(IMMED));
		WI(VALPTR, VALPOOL);
		break;
	case 109:
	case 110:
		emit_vword(V(0));
		WI(VALPTR, VALPOOL);
		break;
	case 111:
	case 112:
		emit_vword(rw(IMMED));
		WI(VALPTR, VALPOOL);
		break;
	case 113:
		emit_vword(V(0));
		emit_byte(0);
		emit_byte(0);
		warning(0x21be, 0x21da);	/* "long pointers not supported" */
		break;
	case 114:
		emit_vword(V(0));
		emit_byte(0);
		emit_byte(0);
		warning(0x21db, 0x21f7);
		break;
	case 115:
	case 116:
		declare(V(0));
		break;
	case 117:
		wb(IMMKIND, 0);
		/* AS-10, AS-06: (bp)'s displacement in a value of its own (asrules/) */
		SETVAL(mkmodrm(rule_as_10(RI(pvt)), RI(pvt)));
		break;
	case 118:
		SETVAL(mkmodrm(rw(IMMED), RI(pvt)));
		break;
	case 119:
		SETVAL(mkmodrm(V(0), 0));
		break;
	case 120:
		wb(IMMKIND, 0x10);
		SETVAL(mkmodrm(V(2), RI(pvt)));
		break;
	case 121:
		a = ixreg(RI(pvt - 2));
		SETVAL(a);
		if (a == 0) {
			error(0x21f8, 0x220f);	/* "Invalid index register" */
			return 1;
		}
		break;
	case 122:
		a = ixreg(RI(pvt - 8));
		if (a == 0) {
			error(0x2210, 0x2227);
			return 1;
		}
		b = ixreg(RI(pvt - 2));
		if (b == 0) {
			error(0x2228, 0x223f);
			return 1;
		}
		SETVAL(a | b);
		break;
	case 123:
		if (expr(RI(pvt - 2), V(4), V(0)) != 0)
			return 1;
		SETVAL(V(4));
		WI(VALPTR, rw(VALPTR) - 4);
		break;
	case 124:
	case 125:
		SETVAL(V(0));
		break;
	case 126:
		p = rw(VALPTR);
		WI(p + V_VAL, 0);
		WI(p + V_TYPE, 0);
		if (expr(RI(pvt - 2), p, V(0)) != 0)
			return 1;
		WI(V(0) + V_VAL, rw(rw(VALPTR) + V_VAL));
		SETVAL(V(0));
		break;
	case 127:
		if (expr(RI(pvt - 2), V(0), V(0)) != 0)
			return 1;
		SETVAL(V(0));
		break;
	case 128:
		SETVAL(V(0));
		break;
	case 129:
		p = newval();
		WI(p + V_VAL, V(0));
		WI(p + V_TYPE, 0);
		break;
	case 130:
	case 131:
		p = newval();
		WI(p + V_TYPE, RI(V(2) + S_TYPE) | (rule == 130 ? 0x100 : 0x200));
		WI(p + V_VAL, V(2));
		break;
	case 132:
		p = newval();
		WI(p + V_TYPE, rw(V(0) + S_TYPE));
		if (RI(V(0) + S_TYPE) == 3)
			WI(p + V_VAL, V(0));
		else
			WI(p + V_VAL, rw(V(0) + S_VAL));
		break;
	case 133: case 134: case 135: case 136: case 137:
	case 138: case 139: case 140: case 141:
		SETVAL(V(0));
		break;
	case 142:
		WI(IMMED, V(0));
		wb(IMMKIND, 8);
		break;
	case 143:
		WI(IMMED, V(0));
		wb(IMMKIND, 0x10);
		break;
	case 146:
		deflabel(V(2));
		WI(LOCALS, 0);
		break;
	case 147:
		deflabel(V(2));
		break;
	case 148:
	case 149:
		SETVAL(V(0));
		break;
	case 150:
		wb(rw(INSPTR), 0);
		wb(STRMODE, 0);
		break;
	case 151:
		wb(rw(INSPTR), RI(pvt));
		INCW(INSPTR);
		break;
	default:
		if (rule > 152)
			return as_v30_action(rule, pvt);	/* EXTENSION: -1 */
		break;
	}
	return 0;
}

/*
 * yyparse() (text 00b6): yaccpar. yys[] is the frame's (151 states:
 * the 151st goes where the frame saves SI); yyv[] is the image's - at
 * a depth of 151 its last word is the intermediate file's FILE pointer.
 */
int16_t
yyparse(void)
{
	int16_t yys[YYMAXDEPTH + 2];
	int yyps;
	uint16_t yypv, yypvt;
	int16_t yystate, yyn, yyj, yym;
	int16_t r;
	const int16_t *xi;

	tables();
	yystate = 0;
	WI(YYCHAR, -1);
	WI(YYNERRS, 0);
	WI(YYERRFLAG, 0);
	yyps = -1;
	yypv = YYVAL;

yystack:
	if (++yyps > YYMAXDEPTH) {
		yyerror(0x1fe9);		/* "yacc stack overflow" */
		return 1;
	}
	yys[yyps] = yystate;
	yypv += 2;
	ww(yypv, rw(YYVAL));

yynewstate:
	yyn = t_pact[yystate];
	if (yyn <= YYFLAG)
		goto yydefault;
	if (RI(YYCHAR) < 0) {
		WI(YYCHAR, yylex());
		if (RI(YYCHAR) < 0)
			WI(YYCHAR, 0);
	}
	yyn = (int16_t)(yyn + RI(YYCHAR));
	if (yyn < 0 || yyn >= t_last)
		goto yydefault;
	yyn = t_act[yyn];
	if (t_chk[yyn] == RI(YYCHAR)) {		/* a shift */
		WI(YYCHAR, -1);
		WI(YYVAL, rw(YYLVAL));
		yystate = yyn;
		if (RI(YYERRFLAG) > 0)
			DECW(YYERRFLAG);
		goto yystack;
	}

yydefault:
	yyn = t_def[yystate];
	if (yyn == -2) {
		if (RI(YYCHAR) < 0) {
			WI(YYCHAR, yylex());
			if (RI(YYCHAR) < 0)
				WI(YYCHAR, 0);
		}
		for (xi = t_exca; xi[0] != -1 || xi[1] != yystate; xi += 2)
			;
		while (*(xi += 2) >= 0)
			if (*xi == RI(YYCHAR))
				break;
		yyn = xi[1];
		if (yyn < 0)
			return 0;
	}
	if (yyn == 0) {				/* an error */
		switch (RI(YYERRFLAG)) {
		case 0:
			yyerror(0x1ffd);	/* "syntax error" */
			/* FALLTHROUGH */
		yyerrlab:
			INCW(YYNERRS);
			/* FALLTHROUGH */
		case 1:
		case 2:
			WI(YYERRFLAG, 3);
			while (yyps >= 0) {
				yyn = (int16_t)(t_pact[yys[yyps]] + YYERRCODE);
				if (yyn >= 0 && yyn < t_last
				    && t_chk[t_act[yyn]] == YYERRCODE) {
					yystate = t_act[yyn];
					goto yystack;
				}
				yyn = t_pact[yys[yyps]];
				yyps--;
				yypv -= 2;
			}
			return 1;
		case 3:
			if (RI(YYCHAR) == 0)
				return 1;
			WI(YYCHAR, -1);
			goto yynewstate;
		default:
			break;		/* rule 0 */
		}
	}

	/* a reduction by rule yyn */
	yyps -= t_r2[yyn];
	yypvt = yypv;
	yypv = (uint16_t)(yypv - 2 * t_r2[yyn]);
	WI(YYVAL, rw((uint16_t)(yypv + 2)));
	yym = yyn;
	yyn = t_r1[yyn];
	yyj = (int16_t)(t_pgo[yyn] + yys[yyps] + 1);
	if (yyj >= t_last || t_chk[yystate = t_act[yyj]] != -yyn)
		yystate = t_act[t_pgo[yyn]];
	r = (int16_t)action(yym, yypvt);
	if (r)
		goto yyerrlab;
	goto yystack;
}
