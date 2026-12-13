/*
 * main.c - mutos_cc's entry: the image is set up as crt0 and main()'s
 * prologue leave it (cc_init()), then the original's main() runs; it
 * ends in dexit() - exit() with the status cc has come to. EXTENSION:
 * the mode is found first, for the rules (ccrules/ccrules.h).
 */
#include "cc.h"
#include "../ccrules/ccrules.h"

int
main(int argc, char **argv)
{
	cc_mode_init(argc, argv);	/* EXTENSION: the mode, for the rules */
	cc_init(argc, argv);
	ccmain();
	return 0;
}
