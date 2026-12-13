/*
 * AS-20 - bc and bnc branch on the opposite carry
 * (docs/MUTOS_ORIGINAL_BUGS.md, AS-20; docs/RULES.md).
 *
 * Hook: as1.c's action(), before its switch and before AS-11's hook:
 * rules 68 to 71, a long conditional branch (BRANCH e, BRANCH '@' m,
 * BRANCH '@' REG, BRANCH REG). A branch is a short jump on the opposite
 * condition over a jmp (the manual: "beq lab" is "jne *3; jmp lab"), and
 * the word table (optab[], data 455c) holds that short jump's opcode:
 * beq 75 (jne), blo 73 (jae), bhis 72 (jb). For bc it holds 72 and for
 * bnc 73 - the opcodes of jc and jnc themselves, not of their opposites -,
 * so that "bc lab" (72 03 E9 ..) reaches lab when the carry is clear, as
 * bhis does, and "bnc lab" when it is set, as blo does. Whether that is
 * meant is not known: the manual's table of branches lists neither word,
 * and nothing in the tree writes one.
 *
 * The correction (the corrected mode, the owner's choice of 2026-12-13):
 * bc and bnc an error, nothing written - "bc would branch when the carry
 * is clear (blo: when set, bhis: when clear)", bnc's message alike. Not
 * the other opcode: a source would then branch one way here and the other
 * way under the original as on the machine. blo and bhis write the same
 * bytes in either mode.
 *
 * The rule log: each bc or bnc - "met" in the original mode, "applied" in
 * the corrected mode (line= the source line, word= bc or bnc, rule= 68 to
 * 71).
 *
 * State: active.
 */
#include "asrules.h"
#include "../as.h"

#define	V(o)	rw((uint16_t)(pvt - (o)))

#define	MSG_BC	"bc would branch when the carry is clear " \
		"(blo: when set, bhis: when clear)"
#define	MSG_BNC	"bnc would branch when the carry is set " \
		"(bhis: when clear, blo: when set)"

static uint16_t s_bc, s_bnc, s_empty;

int
rule_as_20(int16_t rule, uint16_t pvt)
{
	uint16_t e;
	int bc;

	if (rule < 68 || rule > 71)
		return 0;
	e = V(rule == 69 || rule == 70 ? 4 : 2);	/* the word's entry */
	if (as_name_is(rw(e), "bc"))
		bc = 1;
	else if (as_name_is(rw(e), "bnc"))
		bc = 0;
	else
		return 0;
	mutos_rulelog("as", "AS-20", as_mode == MUTOS_CORRECTED ? "applied" : "met",
	    "line=%d word=%s rule=%d", RI(LINENO), bc ? "bc" : "bnc", rule);
	if (as_mode != MUTOS_CORRECTED)
		return 0;
	if (s_empty == 0) {
		s_bc = as_ro(MSG_BC, sizeof MSG_BC);
		s_bnc = as_ro(MSG_BNC, sizeof MSG_BNC);
		s_empty = as_ro("", 1);
	}
	error(bc ? s_bc : s_bnc, s_empty);
	return 1;
}
