/*
 * v30.c - the switch -1: the 80186/V30 instructions (docs/TOOLCHAIN_PLAN.md,
 * section 4 and decision 9; the forms mutos_as had until the port, kept).
 *
 * The original as has none of them: it reads pusha as a symbol, push *5
 * as an error. With -1 the port has
 *
 *   - nine words more (lookop(), as3.c, finds them after the table) - the
 *     80186's: pusha, popa, leave, insb, insw, outsb, outsw (no operands),
 *     bound (as lea), enter; imul has a token of its own (IMUL) for its
 *     forms with a constant. (Until step F4b, 2026-12-02, eight spellings
 *     of the re-implementation came with them - inb, outb, movsw, scas,
 *     scasb, repe, repne, bloss -; the original has each of those
 *     instructions under its own name, and nothing in the tree writes
 *     them, so -1 has the 80186/V30's words alone);
 *   - the grammar's rules after 152 (the parser's tables v30tab.c, made by
 *     tests/realbin/astables.py --v30 and checked to take the original's
 *     steps on everything else), their actions here:
 *         push *n, push #n                       6A ib, 68 iw
 *         imul r,*n / #n / n                     6B /r ib, 69 /r iw
 *         imul r,r2|m,*n / #n / n                the same with r2 or m
 *         enter n,m (each n, *n or #n)           C8 iw ib (an operand
 *                                                of its own, eop)
 *   - a shift or rotate by a constant other than 1 (rules 50 and 52, which
 *     refuse it without -1): C0, C1 /x ib - the count an absolute value
 *     known in pass 1 (else "Value error", as without -1: the length of
 *     the instruction is decided there) and 0 to 31, the counts with which
 *     the 80186, which masks the count to five bits, and the V30, which
 *     does not, give the same result (step F4b, decided 2026-12-02; c1
 *     writes 3 to 15) - another count is an error;
 *   - a byte constant *n of push and imul must be -128 to 127 (the 80186
 *     extends it; decided 2026-11-14): an error, checked in pass 1 for a
 *     number and in pass 2 for a value known only then (as_byte_check(),
 *     asrules/, which the rule AS-18 uses too);
 *   - the report (decision 16): one line on stderr at the end, the 80186/
 *     V30 instructions written outside .bss, by kind.
 *
 * Without -1 every hook here does nothing and the original's tables are
 * used: the port is the original.
 */
#include "v30.h"
#include "../as.h"
#include "../asrules/asrules.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define	ENTER	320
#define	IMUL	321

/* ---- the words --------------------------------------------------------- */

static const struct {
	const char *name;
	int16_t tok, op, x;
} WORDS[] = {
	/* the 80186/V30's */
	{ "bound", 272, 0x62, 0 },
	{ "enter", ENTER, 0xc8, 0 },
	{ "insb", 282, 0x6c, 0 },
	{ "insw", 282, 0x6d, 0 },
	{ "leave", 282, 0xc9, 0 },
	{ "outsb", 282, 0x6e, 0 },
	{ "outsw", 282, 0x6f, 0 },
	{ "popa", 282, 0x61, 0 },
	{ "pusha", 282, 0x60, 0 },
};
#define	NWORDS	(sizeof(WORDS) / sizeof(WORDS[0]))

static uint16_t entry[NWORDS];	/* their entries in the image */
static uint16_t imul_entry;
static uint16_t s_range, s_shift, s_empty;

static uint16_t
ro_word(uint16_t name, int16_t tok, int16_t op, int16_t x)
{
	uint8_t e[8];

	e[0] = (uint8_t)name;
	e[1] = (uint8_t)(name >> 8);
	e[2] = (uint8_t)tok;
	e[3] = (uint8_t)((uint16_t)tok >> 8);
	e[4] = (uint8_t)op;
	e[5] = (uint8_t)((uint16_t)op >> 8);
	e[6] = (uint8_t)x;
	e[7] = (uint8_t)((uint16_t)x >> 8);
	return as_ro(e, 8);
}

static uint16_t
ro_str(const char *s)
{
	return as_ro(s, (uint16_t)(strlen(s) + 1));
}

/* the table and the messages in the image */
void
as_v30_setup(void)
{
	size_t i;

	if (imul_entry)
		return;
	for (i = 0; i < NWORDS; i++)
		entry[i] = ro_word(ro_str(WORDS[i].name), WORDS[i].tok,
		    WORDS[i].op, WORDS[i].x);
	imul_entry = ro_word(ro_str("imul"), IMUL, 2, 5);
	s_range = ro_str("Value out of range for a byte constant *n (-128 to 127)");
	s_shift = ro_str("Value out of range for a shift count (0 to 31)");
	s_empty = ro_str("");
}

uint16_t
as_lookop_ext(uint16_t name)
{
	size_t i, k;
	char nm[8];

	if (!as_v30)
		return 0;
	for (k = 0; k < sizeof(nm) - 1 && rb((uint16_t)(name + k)) != 0; k++)
		nm[k] = (char)rb((uint16_t)(name + k));
	if (rb((uint16_t)(name + k)) != 0)
		return 0;
	nm[k] = '\0';
	for (i = 0; i < NWORDS; i++)
		if (strcmp(nm, WORDS[i].name) == 0)
			return entry[i];
	return 0;
}

uint16_t
as_lookop_found(uint16_t p)
{
	if (!as_v30 || RI(p + 2) != 281 || RI(p + 4) != 2 || RI(p + 6) != 5)
		return p;			/* not imul */
	return imul_entry;
}

/* ---- the tables ---------------------------------------------------------- */

extern const int16_t v30_exca[], v30_act[], v30_pact[], v30_pgo[], v30_r1[],
    v30_r2[], v30_chk[], v30_def[];
extern const int16_t v30_last;

int
as_v30_tables(const int16_t **exca, const int16_t **act, const int16_t **pact,
    const int16_t **pgo, const int16_t **r1, const int16_t **r2,
    const int16_t **chk, const int16_t **def, int16_t *last)
{
	if (!as_v30)
		return 0;
	*exca = v30_exca;
	*act = v30_act;
	*pact = v30_pact;
	*pgo = v30_pgo;
	*r1 = v30_r1;
	*r2 = v30_r2;
	*chk = v30_chk;
	*def = v30_def;
	*last = v30_last;
	return 1;
}

/* ---- the report ---------------------------------------------------------- */

static const struct {
	uint8_t op;
	const char *kind;
} KIND[] = {
	{ 0x68, "push" }, { 0x6a, "push" },
	{ 0xc0, "shift" }, { 0xc1, "shift" },
	{ 0x69, "imul" }, { 0x6b, "imul" },
	{ 0x60, "pusha" }, { 0x61, "popa" }, { 0x62, "bound" },
	{ 0x6c, "insb" }, { 0x6d, "insw" }, { 0x6e, "outsb" }, { 0x6f, "outsw" },
	{ 0xc8, "enter" }, { 0xc9, "leave" },
};
#define	NKIND	(sizeof(KIND) / sizeof(KIND[0]))
static long count[NKIND];

/* an instruction of the 80186/V30 written: counted unless in .bss (where
   nothing is written) */
static void
counted(int op)
{
	size_t k;

	if (RI(DOT) == 6)
		return;
	for (k = 0; k < NKIND; k++)
		if (KIND[k].op == (uint8_t)op) {
			count[k]++;
			return;
		}
}

void
as_v30_word(uint16_t opc)
{
	size_t i;

	if (!as_v30)
		return;
	for (i = 0; i < NWORDS; i++)
		if (opc == entry[i] && entry[i] != 0) {
			counted(WORDS[i].op);
			return;
		}
}

void
as_report(void)
{
	char line[300];
	long total = 0;
	size_t k, j;
	int n, first = 1;

	if (!as_v30)
		return;
	for (k = 0; k < NKIND; k++)
		total += count[k];
	if (total == 0)
		n = snprintf(line, sizeof(line), "as: -1: no 80186/V30 instructions\n");
	else {
		n = snprintf(line, sizeof(line), "as: -1: %ld 80186/V30 instruction%s:",
		    total, total == 1 ? "" : "s");
		/* each kind once, in the table's order */
		for (k = 0; k < NKIND; k++) {
			long c = 0;

			for (j = 0; j < k; j++)
				if (strcmp(KIND[j].kind, KIND[k].kind) == 0)
					break;
			if (j < k)
				continue;
			for (j = k; j < NKIND; j++)
				if (strcmp(KIND[j].kind, KIND[k].kind) == 0)
					c += count[j];
			if (c == 0)
				continue;
			n += snprintf(line + n, sizeof(line) - (size_t)n, "%s %s %ld",
			    first ? "" : ",", KIND[k].kind, c);
			first = 0;
		}
		n += snprintf(line + n, sizeof(line) - (size_t)n, "\n");
	}
	/* stderr is unbuffered in the image: nothing of it is pending */
	if (write(2, line, (size_t)n) < 0)
		return;
}

/* ---- the actions ---------------------------------------------------------- */

#define	V(o)	rw((uint16_t)(pvt - (o)))
#define	REGNO(r) rb((uint16_t)(G_REGNO + (r)))

/* the check of pass 2 (as_byte_check()): a byte constant out of range */
static void
range_error(int16_t v, int16_t lo, int16_t hi)
{
	(void)v;
	(void)lo;
	(void)hi;
	error(s_range, s_empty);
}

/*
 * A byte constant *n of push or imul: emit_vbyte(), the number checked now,
 * a value known only in pass 2 flagged for its check there
 * (as_byte_check(), asrules/). Returns 0 if a number out of range was
 * found (the error given).
 */
static int
emit_s8(uint16_t v)
{
	int16_t t = RI(v + V_TYPE), val = RI(v + V_VAL);

	if ((t & 0xff) == 0) {
		if (val < -128 || val > 127) {
			error(s_range, s_empty);
			emit_vbyte(v);
			return 0;
		}
		emit_vbyte(v);
		return 1;
	}
	if ((t & 0xff) == 1 || (t & 0xff) == 3) {
		as_byte_check(v, range_error, -128, 127);
		return 1;
	}
	emit_vbyte(v);		/* a relocatable value: its error */
	return 1;
}

/* push of a constant: rule 153 */
static void
push_imm(void)
{
	uint16_t v = rw(IMMED);

	if (rb(IMMKIND) == 8) {
		emit_byte(0x6a);
		if (emit_s8(v))
			counted(0x6a);
	} else {
		emit_byte(0x68);
		emit_vword(v);
		counted(0x68);
	}
}

/*
 * imul r,x,c: rules 156 to 161 - x a register (rr >= 0), or memory (mrm),
 * the constant a byte (*n: kind 8), or a word (#n, or an expression: cv).
 */
static void
imul_imm(int16_t r, int16_t rr, uint16_t mrm, uint16_t cv, int byte)
{
	chkreg(r, 1);
	emit_byte(byte ? 0x6b : 0x69);
	if (mrm != 0)
		emit_modrm(mrm, REGNO(r));
	else
		emit_byte(0xc0 | (REGNO(r) << 3) | REGNO(rr));
	if (byte) {
		if (emit_s8(cv))
			counted(0x6b);
	} else {
		emit_vword(cv);
		counted(0x69);
	}
}

int
as_v30_action(int16_t rule, uint16_t pvt)
{
	int16_t w;

	switch (rule) {
	case 153:		/* PUSH imm */
		push_imm();
		break;
	case 154:		/* IMUL m: rule 48's */
		w = RI(V(2) + 4) == 2 ? 1 : 0;
		WI(WBIT, w);
		emit_byte(w | 0xf6);
		emit_modrm(V(0), RI(V(2) + 6));
		break;
	case 155:		/* IMUL REG: rule 49's */
		w = (RI(V(2) + 4) == 2 && rb((uint16_t)(G_REGSZ + V(0))) == 0x10) ? 1 : 0;
		WI(WBIT, w);
		chkreg(RI(pvt), w);
		emit_byte(w | 0xf6);
		emit_byte(REGNO(V(0)) | (RI(V(2) + 6) << 3) | 0xc0);
		break;
	case 156:		/* IMUL REG ',' imm */
		imul_imm(RI(pvt - 4), RI(pvt - 4), 0, rw(IMMED), rb(IMMKIND) == 8);
		break;
	case 157:		/* IMUL REG ',' e */
		imul_imm(RI(pvt - 4), RI(pvt - 4), 0, V(0), 0);
		break;
	case 158:		/* IMUL REG ',' REG ',' imm */
		imul_imm(RI(pvt - 8), RI(pvt - 4), 0, rw(IMMED), rb(IMMKIND) == 8);
		break;
	case 159:		/* IMUL REG ',' REG ',' e */
		imul_imm(RI(pvt - 8), RI(pvt - 4), 0, V(0), 0);
		break;
	case 160:		/* IMUL REG ',' m ',' imm */
		imul_imm(RI(pvt - 8), -1, V(4), rw(IMMED), rb(IMMKIND) == 8);
		break;
	case 161:		/* IMUL REG ',' m ',' e */
		imul_imm(RI(pvt - 8), -1, V(4), V(0), 0);
		break;
	case 162:		/* ENTER eop ',' eop */
		emit_byte(0xc8);
		emit_vword(V(4));
		emit_vbyte(V(0));
		counted(0xc8);
		break;
	case 164:		/* eop: imm - its value */
		WI(YYVAL, rw(IMMED));
		break;
	}
	return 0;
}

/*
 * Rules 50 and 52, a count other than 1: with -1 C0/C1 /x ib. mrm is the
 * memory operand (rule 50), or 0 and reg the register (rule 52); w is in
 * WBIT. The count must be an absolute value known in pass 1 - a symbol
 * defined further down, an expression of one, a relocatable value: 0
 * returned, the original's "Value error" as without -1 - and 0 to 31: any
 * other is an error, the instruction written all the same (its length is
 * that of the form) and not counted for the report, as push's and imul's
 * byte constant out of range.
 */
int
as_v30_shift(uint16_t opc, uint16_t mrm, int16_t reg)
{
	int16_t x = RI(opc + 6);
	uint16_t v = rw(IMMED);
	int16_t n;

	if (!as_v30 || RI(v + V_TYPE) != 0)
		return 0;
	n = RI(v + V_VAL);
	if (n < 0 || n > 31)
		error(s_shift, s_empty);
	emit_byte(RI(WBIT) ? 0xc1 : 0xc0);
	if (mrm != 0)
		emit_modrm(mrm, x);
	else
		emit_byte(REGNO(reg) | (x << 3) | 0xc0);
	emit_vbyte(v);
	if (n >= 0 && n <= 31)
		counted(RI(WBIT) ? 0xc1 : 0xc0);
	return 1;
}
