/*
 * asrules.c - what as's extensions and rules share (asrules.h): the mode
 * and -1, set from the option letters main() does not know (-1, -F, -H)
 * and MUTOS_MODE; helpers of the rules.
 */
#include "asrules.h"
#include "../as.h"
#include "../v30/v30.h"

#include <stdlib.h>

int	as_mode = MUTOS_MODE_DEFAULT;
int	as_v30;

static	int	opt_mode = -1;

int
as_option(int c)
{
	switch (c) {
	case '1':
		as_v30 = 1;
		return 1;
	case 'F':
	case 'H':
		opt_mode = mutos_mode_letter(c);
		return 1;
	}
	return 0;
}

void
as_options_done(void)
{
	as_mode = opt_mode >= 0 ? opt_mode : mutos_mode_init("as");
	if (as_v30)
		as_v30_setup();
}

int
as_name_is(uint16_t s, const char *name)
{
	size_t i;

	for (i = 0; name[i] != '\0'; i++)
		if (rb((uint16_t)(s + i)) != name[i])
			return 0;
	return rb((uint16_t)(s + i)) == 0;
}

/* ---- bytes checked in pass 2 ------------------------------------------- */

static struct pending {
	as_range_fn check;
	int16_t lo, hi;
} *pending;
static size_t npending, mpending, next_pending;

void
as_byte_check(uint16_t v, as_range_fn check, int16_t lo, int16_t hi)
{
	int16_t t = RI(v + V_TYPE);

	if (npending == mpending) {
		mpending = mpending ? 2 * mpending : 64;
		pending = realloc(pending, mpending * sizeof(*pending));
		if (pending == NULL)
			astrap("no memory for the checks of pass 2");
	}
	pending[npending].check = check;
	pending[npending].lo = lo;
	pending[npending].hi = hi;
	npending++;
	PUTC(t | 0x50, rw(TMPF));	/* emit_vbyte()'s record, flagged */
	c_putw(RI(v + V_VAL), rw(TMPF));
	lbyte(0);
	INCW(LOC);
}

void
as_byte_checked(int16_t c, int16_t v, int16_t rtype)
{
	struct pending *p;

	if (!(c & 0x40))
		return;
	if (next_pending >= npending)
		astrap("a flagged byte without its check");
	p = &pending[next_pending++];
	if (rtype == 0 && (v < p->lo || v > p->hi))
		p->check(v, p->lo, p->hi);
}
