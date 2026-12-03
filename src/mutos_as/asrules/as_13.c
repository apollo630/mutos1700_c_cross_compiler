/*
 * AS-13 - a line of 128 characters or more is cut, a comment too
 * (docs/MUTOS_ORIGINAL_BUGS.md, AS-13; docs/RULES.md).
 *
 * Hook: as3.c's getch(), after a line is read. The original reads its
 * input with fgets() into line[128] (data 6e48): 127 characters and the 0
 * at most, so the buffer holds a line of 126 characters with its
 * linefeed. A longer line comes in pieces, each a line to the lexer: the
 * tail of a comment is assembled as code, a statement is cut where the
 * piece ends - and a piece without its linefeed ends in the 0, which the
 * lexer returns as a token of its own, token 0, the end of the input: a
 * syntax error, after which the parser gives up and the rest of the file
 * is not assembled. A line of 127 characters already loses its linefeed to
 * the next piece (a comment that long comes out right, as two lines).
 *
 * The correction (the corrected mode): a piece of 127 characters without
 * its linefeed is a line too long for the buffer - an error ("Line too
 * long (more than 126 characters)"); the rest of the line is read and
 * dropped, and the piece ends with a linefeed in place of its 127th
 * character, so that the lexer ends the statement there and the next line
 * is the next line of the file.
 *
 * The rule log: each such piece - "met" in the original mode (a line of
 * n pieces meets it n - 1 times), "applied" in the corrected mode (line=
 * the source line, dropped= the characters dropped, the linefeed not
 * counted).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

static uint16_t s_long, s_empty;

void
rule_as_13(void)
{
	int16_t c;
	long n = 1;

	if (c_strlen(LINE) != 127 || rb(LINE + 126) == '\n')
		return;
	if (as_mode != MUTOS_CORRECTED) {
		mutos_rulelog("as", "AS-13", "met", "line=%d", RI(LINENO));
		return;
	}
	while ((c = c_getc(rw(INF))) != '\n' && c != -1)
		n++;
	mutos_rulelog("as", "AS-13", "applied", "line=%d dropped=%ld", RI(LINENO), n);
	wb(LINE + 126, '\n');
	if (s_long == 0) {
		s_long = as_ro("Line too long (more than 126 characters)", 41);
		s_empty = as_ro("", 1);
	}
	error(s_long, s_empty);
}
