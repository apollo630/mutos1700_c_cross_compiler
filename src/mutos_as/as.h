/*
 * as.h - the MUTOS 1700 assembler, ported from the original binary.
 *
 * This is the original MUTOS 1700 as (mutos/mutos_bin/as.golden.base64.txt,
 * 0411, text 26,944 bytes, data 27,564, BSS 2,220, stripped of its
 * symbols). It has no v7 counterpart: v7's as is PDP-11 assembler. The
 * binary is a C program built around a yacc parser - yyparse() is v7's
 * yaccpar on tables the binary holds (tests/realbin/astables.py prints them
 * and the grammar they encode), its 150 actions emit an intermediate file
 * (pass 1); a second function reads that file back and writes the object
 * (pass 2). The port follows the method of the earlier ports
 * (docs/C0_PORT_PLAN.md): the binary is the specification, the emulated
 * original the oracle. tests/realbin/asmap.txt maps every function to its
 * text offset; the names are the port's own (the binary has none).
 *
 * HOST REPRESENTATION: A MEMORY IMAGE. The original keeps its state at
 * fixed addresses and runs past several of its buffers: a statement of
 * more than 100 bytes runs the listing buffer into the line pointer and
 * the line, a third indexed operand runs the operand pool into the line,
 * a long name runs the name buffer into stdout's buffer, a symbol whose
 * name hashes negative reads a word below the hash table. So the port
 * keeps the original's 64K data segment as an image, am[], with the
 * original's layout: the binary's initialized data at address 0
 * (asdata.c, generated from the binary), every global at its address,
 * the heap from the original's break (v7's malloc() on the image: the
 * symbols, the expressions, the stdio buffers), 16-bit pointers and ints
 * that wrap where the original's wrap, chars that are signed (cbw).
 * libc's stdio runs on the image too - the FILE structures at their
 * addresses, the buffers where the original's malloc() puts them.
 *
 * The libc the binary was linked with is an older one than the tree's
 * libc.a (every function calls chkstk; fprintf() has no _stbuf()); the
 * port follows the binary's, aslib.c.
 *
 * What the image does not model is refused (astrap()): the stack (but
 * for the few frames whose addresses the original passes - a small stack
 * area below the argument words), memory past the break, a heap that
 * would reach the stack, a jump through a table with an index past its
 * end. Where the original crashes or never ends the port refuses (the
 * cases are docs/MUTOS_ORIGINAL_BUGS.md's AS-06, AS-09, AS-14).
 */
#ifndef MUTOS_AS_AS_H
#define MUTOS_AS_AS_H

#include <stdint.h>

/* ---- the memory image ------------------------------------------- */

#define	AS_DSIZE	27564		/* the binary's initialized data */
#define	AS_BSS		0x6bac		/* its BSS: crt0's environ, then as's */
#define	AS_END		0x7458		/* data + BSS: the initial break (_end) */

extern	uint8_t	am[65536];		/* the image */
extern	uint8_t	aa[65536];		/* what each byte of it is */
extern	const unsigned char as_data[AS_DSIZE];

/* aa[] */
#define	A_NONE	0	/* not modelled: any access is refused */
#define	A_MEM	1	/* modelled memory */
#define	A_RO	3	/* read only: the port's own table of -1 (asrules/) */

#if defined(__GNUC__)
#define	NORETURN __attribute__((noreturn))
#else
#define	NORETURN
#endif

NORETURN void	astrap(const char *what);
NORETURN void	astrap_at(uint16_t a, int write);

/* a byte: read as a (signed) char, as the original's cbw does */
static inline int16_t
rb(uint16_t a)
{
	uint8_t t = aa[a];

	if (t != A_MEM && t != A_RO)
		astrap_at(a, 0);
	return (int16_t)(signed char)am[a];
}

/* the same byte, unsigned (the original's "sub dh,dh") */
#define	UB(a)	((uint16_t)(uint8_t)rb((uint16_t)(a)))

static inline void
wb(uint16_t a, int c)
{
	if (aa[a] != A_MEM)
		astrap_at(a, 1);
	am[a] = (uint8_t)c;
}

/* a word, little-endian; the 8086 reads one at any address */
static inline uint16_t
rw(uint16_t a)
{
	return (uint16_t)(UB(a) | (UB((uint16_t)(a + 1)) << 8));
}

static inline void
ww(uint16_t a, uint16_t v)
{
	uint16_t b = (uint16_t)(a + 1);

	if (aa[a] != A_MEM)
		astrap_at(a, 1);
	if (aa[b] != A_MEM)
		astrap_at(b, 1);
	am[a] = (uint8_t)v;
	am[b] = (uint8_t)(v >> 8);
}

#define	RI(a)	((int16_t)rw((uint16_t)(a)))		/* an int */
#define	WI(a, v) ww((uint16_t)(a), (uint16_t)(v))
#define	INCW(a)	ww((uint16_t)(a), (uint16_t)(rw((uint16_t)(a)) + 1))
#define	DECW(a)	ww((uint16_t)(a), (uint16_t)(rw((uint16_t)(a)) - 1))

/* the 8086's shifts by CL: the count is not masked, 16 or more gives 0
   (a sar gives the sign) */
static inline uint16_t
shl16(uint16_t v, unsigned cnt)
{
	cnt &= 0xff;
	return cnt >= 16 ? 0 : (uint16_t)(v << cnt);
}

static inline int16_t
sar16(int16_t v, unsigned cnt)
{
	cnt &= 0xff;
	if (cnt >= 16)
		return v < 0 ? -1 : 0;
	return (int16_t)(v >> cnt);
}

/* ---- the stack area ------------------------------------------------ */

/*
 * The frames whose addresses the original passes on (expr()'s node and
 * operand words, eval()'s two results) live in a small stack area of the
 * image below the argument words: as_push(n) gives n bytes of it,
 * as_pop(n) gives them back.
 */
uint16_t	as_push(uint16_t n);
uint16_t	as_ro(const void *p, uint16_t n);
void		as_pop(uint16_t n);

/* ---- the data segment (tests/realbin/asmap.txt) ------------------ */

/* initialized data: yyparse()'s tables and its own register tables */
#define	YYEXCA		0x0938		/* int yyexca[6] */
#define	YYACT		0x0944		/* int yyact[YYLAST] */
#define	YYPACT		0x1190		/* int yypact[254] */
#define	YYPGO		0x138c		/* int yypgo[22] */
#define	YYR1		0x13b8		/* int yyr1[153] */
#define	YYR2		0x14ea		/* int yyr2[153] */
#define	YYCHK		0x161c		/* int yychk[254] */
#define	YYDEF		0x1818		/* int yydef[254] */
#define	YYLAST		0x426
#define	YYFLAG		(-1000)
#define	YYERRCODE	256
#define	YYMAXDEPTH	150
#define	YYCHAR		0x1a14		/* int yychar */
#define	YYNERRS		0x1a16		/* int yynerrs */
#define	YYERRFLAG	0x1a18		/* int yyerrflag */
#define	G_SHIFT		0x089a		/* int[]: the shift group's ModRM bits
					   by the word's extra field (d0 ..) */
#define	G_SHIFTI	0x08ac		/* int[]: the same, for a count in CL */
#define	G_REGNO		0x0912		/* char[]: a register's number */
#define	G_REGSZ		0x0928		/* char[]: its size, 16 or 8 */
/* the code helpers' own copies of the register tables */
#define	C_REGNAME	0x2af4		/* char *[]: the names */
#define	C_REGNO		0x2b48		/* char[]: the numbers */
#define	C_REGSZ		0x2b5e		/* char[]: the sizes */
/* the lexer's tables */
#define	OPTAB		0x455c		/* struct { char *name; int tok, op, x; }
					   optab[0x112], sorted (but for AS-05) */
#define	NOPTAB		0x112
#define	REGNAMES	0x4e10		/* char *regnames[21]: ax .. st, 0 */
#define	REGTOKS		0x4e3a		/* int regtoks[21] */
#define	CCLASS		0x4e8a		/* char cclass[128]: a character's kind */
#define	DIRNAMES	0x4f0a		/* char *dirnames[]: .text .., 0 */
#define	DIRTOKS		0x4f36		/* int dirtoks[] */
#define	S_END		0x5614		/* ".end\n" */
/* the globals */
#define	IXRM		0x6026		/* char[8]: an index register's bits */
#define	IXCOMB		0x602e		/* char[16]: their combination's r/m */
#define	VALPTR		0x603e		/* the value pool's next entry */
#define	MRMPTR		0x6040		/* the operand pool's next entry */
#define	TSIZE		0x6042		/* the size of .text (pass 1) */
#define	DSIZE		0x6044		/* .data */
#define	BSIZE		0x6046		/* .bss */
#define	ENTRY		0x6048		/* the start address (.end) */
#define	LOC		0x604a		/* the location counter */
#define	LINENO		0x604c		/* the line number */
#define	NSYM		0x604e		/* the number of symbols written */
#define	NLIST		0x6050		/* the listing's bytes of the statement */
#define	NINS		0x6052		/* the depth of .insrt */
#define	TMPNAME		0x6054		/* char *: the temporary file's name */
#define	BOL		0x6056		/* char: at the start of a line */
#define	NEEDLINE	0x6058		/* char: the line is used up */
#define	OPND		0x605a		/* char: an operand is expected */
#define	ATEND		0x605c		/* char: .end or the end of the input */
#define	STRMODE		0x605e		/* char: .insrt's name is read */
#define	LISTING		0x6060		/* char: -l (1), -nl (-1) */
#define	EFLAG		0x6062		/* char: -e */
#define	CFLAG		0x6064		/* char: -C */
#define	GFLAG		0x6066		/* char: -g */
#define	NERR		0x6068		/* int: the errors */
#define	INPUT		0x606a		/* int: input is left */
#define	DOT		0x606c		/* struct symbol ".": its type is the
					   segment (2, 4, 6) */
#define	DOTVAL		0x6070		/* its value: the location of the
					   statement */
#define	HASHTAB		0x607c		/* struct symbol *hash[419] */
#define	NHASH		419
#define	LOCALS		0x63c2		/* the local labels' list */
#define	S_TMP		0x6993		/* "/tmp/ASXXXXXX" */
/* libc's data */
#define	STDIN		0x69fa		/* _iob[0] */
#define	STDOUT		0x6a02		/* _iob[1] */
#define	STDERR		0x6a0a		/* _iob[2] */
#define	LASTBUF		0x6a9a		/* _lastbuf = &_iob[20] */
#define	ALLOCT		0x6a9c		/* malloc()'s arena start */
#define	ALLOCP		0x6a9e		/* its search pointer */
#define	S_SLASH		0x6ad4		/* mktemp()'s failure, "/" */
#define	CTYPE		0x6ad7		/* _ctype[] + 1 */
#define	CURBRK		0x6b84		/* sbrk()'s break */
#define	S_NULL		0x69f2		/* "(null)" */
/* BSS */
#define	ENVIRON		0x6bac		/* crt0's environ */
#define	YYLVAL		0x6bae		/* int yylval */
#define	YYVAL		0x6bb0		/* int yyval */
#define	YYV		0x6bb2		/* int yyv[YYMAXDEPTH] */
#define	TMPF		0x6cde		/* FILE *: the intermediate file */
#define	INSPTR		0x6ce0		/* char *: into insname */
#define	INSNAME		0x6ce2		/* char insname[128] */
#define	DELIM		0x6d62		/* char: .insrt's delimiter */
#define	INF		0x6d64		/* FILE *: the input */
#define	INSSTK		0x6d66		/* FILE *insstk[10] */
#define	IMMED		0x6d7a		/* struct value *: the immediate */
#define	WBIT		0x6d7c		/* int: the w bit (and more) */
#define	IMMKIND		0x6d7e		/* char: 8 '*', 0x10 '#', 0 */
#define	BMOD		0x6d80		/* a branch's operand's mod */
#define	BSKIP		0x6d82		/* the bytes the branch skips */
#define	VALPOOL		0x6d84		/* struct value valpool[20] */
#define	LASTVAL		0x6dd4		/* the last value made */
#define	LISTF		0x6dd6		/* FILE *: the listing (stdout) */
#define	PASS		0x6dd8		/* char: 1, 2 */
#define	LBYTES		0x6dda		/* char lbytes[100]: the listing's
					   bytes of the statement */
#define	LP		0x6e3e		/* char *: into line */
#define	MRMPOOL		0x6e40		/* struct modrm mrmpool[2] */
#define	LINE		0x6e48		/* char line[128] */
#define	SYMHEAD		0x6ec8		/* the symbols written, a list */
#define	SYMTAIL		0x6eca
#define	NAME		0x6ecc		/* char name[128] */
#define	SOBUF		0x6f4c		/* char _sobuf[512] */
#define	ERRNO		0x714c		/* int errno */
#define	SMALLBUF	0x7358		/* char smallbuf[20] (unbuffered reads) */
#define	ALLOCS		0x7402		/* malloc()'s first word */
#define	ALLOCX		0x7404		/* the word realloc() would need */
#define	MTEMP		0x7406		/* malloc()'s static temp */

/* struct symbol (malloc'd, 13 bytes and the name) */
#define	S_TYPE		0	/* 0 abs, 1 expression, 2 text, 4 data,
				   6 bss, 3 undefined; 8|n<<4 external */
#define	S_NUM		2	/* its number in the object's table */
#define	S_VAL		4
#define	S_HNEXT		6	/* the hash chain */
#define	S_LNEXT		8	/* the list of the symbols written */
#define	S_FLAGS		10	/* 1 global, 2 defined by a label,
				   4 being evaluated, 8 a local label */
#define	S_NAME		12	/* the name (a local label: its number) */

/* struct value (4 bytes): a type as a symbol's and a value or a pointer */
#define	V_TYPE		0
#define	V_VAL		2

/* struct node (10 bytes): an expression kept for pass 2 */
#define	N_OP		0
#define	N_LTYPE		2
#define	N_LVAL		4
#define	N_RTYPE		6
#define	N_RVAL		8

/* struct modrm (4 bytes): the mod and r/m bits and the displacement */
#define	M_RM		0
#define	M_DISP		2	/* struct value * */

/* FILE (v7's) */
#define	F_PTR		0
#define	F_CNT		2
#define	F_BASE		4
#define	F_FLAG		6
#define	F_FILE		7
#define	IO_READ		0x01
#define	IO_WRT		0x02
#define	IO_NBF		0x04
#define	IO_MYBUF	0x08
#define	IO_EOF		0x10
#define	IO_ERR		0x20
#define	IO_STRG		0x40
#define	IO_RW		0x80

/* the tokens (the grammar: tests/realbin/astables.py --grammar) */
#define	T_REG		310	/* ax .. dh */
#define	T_SREG		311	/* cs .. ss */
#define	T_NUM		312
#define	T_SHR		313	/* >> */
#define	T_SHL		314	/* << */
#define	T_SCHAR		315	/* a character of .insrt's name */
#define	T_SDELIM	316	/* its delimiter */
#define	T_ST		317	/* st */
#define	T_NAME		318
#define	T_LOCAL		319	/* n$ */

/* ---- aslib.c: the machine and the library ------------------------- */

void		as_init(int argc, char **argv, uint16_t *mutos_argv);
NORETURN void	as_exit(int16_t status);
int16_t		c_getc(uint16_t iop);
int16_t		c_putc(int16_t c, uint16_t iop);
int16_t		c_getw(uint16_t iop);
int16_t		c_putw(int16_t w, uint16_t iop);
uint16_t	c_fopen(uint16_t name, uint16_t mode);
int16_t		c_fclose(uint16_t iop);
int16_t		c_fseek(uint16_t iop, int32_t off, int16_t whence);
void		c_rewind(uint16_t iop);
uint16_t	c_fwrite(uint16_t ptr, uint16_t size, uint16_t n, uint16_t iop);
uint16_t	c_fgets(uint16_t s, int16_t n, uint16_t iop);
int16_t		c_fputs(uint16_t s, uint16_t iop);
void		c_fprintf(uint16_t iop, uint16_t fmt, const uint16_t *args, int nargs);
uint16_t	c_malloc(uint16_t n);
uint16_t	c_mktemp(uint16_t s);
int16_t		c_strcmp(uint16_t s1, uint16_t s2);
uint16_t	c_strcpy(uint16_t s1, uint16_t s2);
uint16_t	c_strncpy(uint16_t s1, uint16_t s2, uint16_t n);
uint16_t	c_strlen(uint16_t s);
int16_t		c_unlink(uint16_t name);
int		as_file_exists(uint16_t name);	/* EXTENSION: AS-19 */
void		as_signals(void);
uint16_t	as_hoststr(const char *s);
void		as_hoststr_free(void);
/* atof() and the floating stack: the 8 bytes of the double for buf[],
   which do_float() filled with n characters */
void		c_atof(uint16_t buf, int16_t n, uint8_t out[8]);

/* putc() as the original's macro writes it: the count, then the store */
#define	PUTC(c, iop)	c_putc((int16_t)(c), (uint16_t)(iop))
#define	GETC(iop)	c_getc((uint16_t)(iop))

/* ---- the original's functions (asmap.txt) -------------------------- */

/* as1.c: yyparse() and its actions */
int16_t		yyparse(void);

/* as2.c: main(), the code, the listing, the expressions, pass 2 */
void		onintr(void);
NORETURN void	onfpe(void);
void		as_fpe_si(uint16_t si);
void		emit_rr(uint16_t opc, int16_t d, uint16_t mrm, int16_t reg);
void		emit_seg(int16_t isreg, int16_t d, uint16_t mrm, int16_t reg, int16_t sreg);
void		chkreg(int16_t reg, int16_t word);
void		chkst(int16_t n);
void		emit_modrm(uint16_t mrm, int16_t reg);
void		emit_byte(int16_t b);
void		lbyte(int16_t b);
void		emit_vbyte(uint16_t v);
void		emit_vword(uint16_t v);
void		emit_rel(uint16_t v);
void		emit_rel8(uint16_t v);
void		do_string(void);
void		do_escape(void);
void		do_float(int16_t size);
void		endstmt(void);
uint16_t	mkmodrm(uint16_t disp, int16_t ix);
void		declare(uint16_t sym);
void		setseg(uint16_t loc, int16_t seg, int16_t rec);
int16_t		expr(int16_t op, uint16_t l, uint16_t r);
void		deflabel(uint16_t sym);
void		pass2(uint16_t outname);
int16_t		symval(uint16_t sym);
int16_t		eval(uint16_t node, uint16_t pval, uint16_t ptype);
int16_t		operand(uint16_t v);
void		symout(uint16_t iop);

/* as3.c: the lexer, the messages, the symbol table */
int16_t		yylex(void);
int16_t		decnum(int16_t c);
int16_t		hexnum(void);
int16_t		octnum(void);
int16_t		getname(int16_t c);
int16_t		lookdir(void);
uint16_t	lookop(void);
int16_t		lookreg(void);
int16_t		skipblank(void);
int16_t		getch(void);
void		ungetch(void);
int16_t		yyerror(uint16_t s);
void		error(uint16_t s, uint16_t t);
void		warning(uint16_t s, uint16_t t);
NORETURN void	fatal(uint16_t s);
uint16_t	lookup(uint16_t name);
uint16_t	local(int16_t n);

/* getch() as the original inlines it: a new line when the old one is used
   up, else the next character of it */
static inline int16_t
GETCH(void)
{
	uint16_t p;
	int16_t c;

	if (rb(NEEDLINE))
		return getch();
	p = rw(LP);
	c = rb(p);
	ww(LP, (uint16_t)(p + 1));
	return c;
}

#endif /* MUTOS_AS_AS_H */
