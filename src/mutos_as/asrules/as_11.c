/*
 * AS-11 - a conditional branch to an indirect address writes EA for FF
 * (docs/MUTOS_ORIGINAL_BUGS.md, AS-11; docs/RULES.md).
 *
 * Hook: as1.c's action(), before its switch: rules 69, 70 and 71 - a
 * branch (beq, bne, ble, bhis, ...) to an indirect address, "@m", "@reg"
 * or "reg". A branch is a short conditional jump over a jmp (the manual:
 * "beq lab" is "jne *3; jmp lab"); for a direct target rule 68 writes the
 * jmp as E9 rel16. For an indirect one the actions write the jmp's ModRM
 * byte with the right /4 and the skip over it right, but its opcode as EA
 * - the 8086's far jump to an immediate address, which takes the ModRM
 * byte and what follows for an offset and a segment - where "jmp @cx"
 * (rules 55 to 57) has FF.
 *
 * The correction (the corrected mode): the three actions made here with
 * FF for the jmp; everything else as the original's.
 *
 * The rule log: each such branch - "met" in the original mode, "applied"
 * in the corrected mode (line= the source line, rule= 69, 70 or 71).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

#define	V(o)	rw((uint16_t)(pvt - (o)))
#define	OPC(e)	RI((uint16_t)(e) + 4)
#define	REGNO(r) rb((uint16_t)(G_REGNO + (r)))

int
rule_as_11(int16_t rule, uint16_t pvt)
{
	uint16_t p;

	if (rule < 69 || rule > 71)
		return 0;
	mutos_rulelog("as", "AS-11", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "line=%d rule=%d", RI(LINENO), rule);
	if (as_mode != MUTOS_CORRECTED)
		return 0;
	switch (rule) {
	case 69:		/* BRANCH '@' m */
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
		emit_byte(0xff);
		emit_modrm(V(0), 4);
		break;
	case 70:		/* BRANCH '@' REG */
	case 71:		/* BRANCH REG */
		chkreg(RI(pvt), 1);
		emit_byte(OPC(V(rule == 70 ? 4 : 2)));
		emit_byte(2);
		emit_byte(0xff);
		emit_byte(REGNO(V(0)) | 0xe0);
		break;
	}
	return 1;
}
