/*
	C library - ascii to floating
*/

/*
 * MUTOS 1700's atof.o, reconstructed: v7's atof.c with two lines written
 * otherwise (exp += eexp; and the shift tested in the if) and two
 * functions added - _fltu3(), whose name stacks.o asks for, and fltrd(),
 * doscan.o's conversion of a floating input. Compiled by "cc -O -c" it is
 * libc.a's atof.o byte for byte (tests/mutos_cc/libc_recon/README.md).
 */

/*
 * Only its name is used: stacks.o, which every program that computes in
 * floating point links, refers to __fltu3, so that such a link takes this
 * object - and with it this fltrd() - rather than fkatof.o's.
 */
_fltu3()
{
}

#include <math.h>
#include <ctype.h>

double
atof(p)
register char *p;
{
	register c;
	double fl, flexp, exp5;
	double big = 72057594037927936.;  /*2^56*/
	double ldexp();
	int nd;
	register eexp, exp, neg, negexp, bexp;

	neg = 1;
	while((c = *p++) == ' ')
		;
	if (c == '-')
		neg = -1;
	else if (c=='+')
		;
	else
		--p;

	exp = 0;
	fl = 0;
	nd = 0;
	while ((c = *p++), isdigit(c)) {
		if (fl<big)
			fl = 10*fl + (c-'0');
		else
			exp++;
		nd++;
	}

	if (c == '.') {
		while ((c = *p++), isdigit(c)) {
			if (fl<big) {
				fl = 10*fl + (c-'0');
				exp--;
			}
		nd++;
		}
	}

	negexp = 1;
	eexp = 0;
	if ((c == 'E') || (c == 'e')) {
		if ((c= *p++) == '+')
			;
		else if (c=='-')
			negexp = -1;
		else
			--p;

		while ((c = *p++), isdigit(c)) {
			eexp = 10*eexp+(c-'0');
		}
		if (negexp<0)
			eexp = -eexp;
		exp += eexp;
	}

	negexp = 1;
	if (exp<0) {
		negexp = -1;
		exp = -exp;
	}


	if((nd+exp*negexp) < -LOGHUGE){
		fl = 0;
		exp = 0;
	}
	flexp = 1;
	exp5 = 5;
	bexp = exp;
	for (;;) {
		if (exp&01)
			flexp *= exp5;
		if ((exp >>= 1) == 0)
			break;
		exp5 *= exp5;
	}
	if (negexp<0)
		fl /= flexp;
	else
		fl *= flexp;
	fl = ldexp(fl, negexp*bexp);
	if (neg<0)
		fl = -fl;
	return(fl);
}

/*
 * scanf's floating conversion: doscan.o's _innum() calls it with its
 * pointer into the arguments, the number's text and a flag - the value is
 * stored as a double where the flag is not 0, else as a float.
 */
fltrd(ptr, numbuf, size)
int **ptr;
char *numbuf;
{
	double atof();

	if (size)
		**(double **)ptr = atof(numbuf);
	else
		**(float **)ptr = atof(numbuf);
}
