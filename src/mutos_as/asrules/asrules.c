/*
 * asrules.c - what as's extensions and rules share (asrules.h): the mode
 * and -1, set from the option letters main() does not know (-1, -F, -H)
 * and MUTOS_MODE.
 */
#include "asrules.h"
#include "../v30/v30.h"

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
