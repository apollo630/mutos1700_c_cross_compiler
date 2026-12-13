/*
 * ccrules.c - what mutos_cc's rules share (ccrules.h): the mode.
 */
#include "ccrules.h"

int	cc_mode = MUTOS_MODE_DEFAULT;

void
cc_mode_init(int argc, char **argv)
{
	int i, mode = -1;

	for (i = 1; i < argc; i++)
		if (argv[i][0] == '-' && mutos_mode_letter(argv[i][1]) >= 0)
			mode = mutos_mode_letter(argv[i][1]);
	if (mode < 0 && (mode = mutos_mode_env(NULL)) < 0)
		mode = MUTOS_MODE_DEFAULT;
	cc_mode = mode;
}
