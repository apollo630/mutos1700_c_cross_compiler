/*
 * AS-14 - bytes of 0200 and up in code (docs/MUTOS_ORIGINAL_BUGS.md,
 * AS-14; docs/RULES.md).
 *
 * Hook: as3.c's yylex(), where a token starts (after the blanks). The
 * lexer classes a character by its low seven bits (cclass[c & 0177]), so
 * a byte of 0200 or more is taken for the character 0200 below it - 0200
 * itself for NUL, whose token is 0, the end of the input; 0351 for 'i', a
 * name - while the reading of a name or a number goes on with the signed
 * char, in ctype[] below the table and in the name's hash, which it makes
 * negative (AS-15: 0351 alone writes over the count of symbols). In a
 * comment, a string or a character constant the byte is an ordinary
 * character.
 *
 * The correction (the corrected mode): such a byte where a token starts,
 * or in the name or number the token is (a run of the characters cclass[]
 * gives a name's or a number's kind, as getname() reads it), is an error
 * - "Illegal character (0200 or more) in code" -, once for each run of
 * them; the bytes where a token starts are skipped with the blanks after
 * them, those in a name or a number are made blanks, so that the name
 * ends there. Comments, strings and character constants are not read
 * here and keep their bytes.
 *
 * The rule log: each token that starts with or holds such bytes - "met"
 * in the original mode, "applied" in the corrected mode (line= the source
 * line, at= the first one's place in the line).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

static uint16_t s_char, s_empty;

/* the byte before LP, a character of the line of 0200 or more */
static int
high_before(void)
{
	uint16_t p = (uint16_t)(rw(LP) - 1);

	return p >= LINE && p < LINE + 128 && UB(p) >= 0x80;
}

/* a character's kind continues a name or a number */
static int
in_name(uint16_t p)
{
	int16_t k = rb((uint16_t)(CCLASS + (UB(p) & 0x7f)));

	return k == 0 || k == 1;
}

static void
report(uint16_t at)
{
	mutos_rulelog("as", "AS-14", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "line=%d at=%u", RI(LINENO), (unsigned)(at - LINE + 1));
	if (as_mode != MUTOS_CORRECTED)
		return;
	if (s_char == 0) {
		s_char = as_ro("Illegal character (0200 or more) in code", 41);
		s_empty = as_ro("", 1);
	}
	error(s_char, s_empty);
}

int16_t
rule_as_14(int16_t c)
{
	uint16_t p;
	int16_t k;
	int seen = 0;

	if (high_before()) {
		report((uint16_t)(rw(LP) - 1));
		if (as_mode != MUTOS_CORRECTED)
			return c;
		while (high_before())
			c = skipblank();
	}
	k = rb((uint16_t)(CCLASS + (c & 0x7f)));
	if (!(k == 0 || k == 1 || (k == 3 && rb(OPND))))
		return c;
	for (p = rw(LP); p < LINE + 128 && in_name(p); p++) {
		if (UB(p) < 0x80) {
			seen = 0;
			continue;
		}
		if (!seen)
			report(p);
		seen = 1;
		if (as_mode == MUTOS_CORRECTED)
			wb(p, ' ');
	}
	return c;
}
