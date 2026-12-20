/*
 * fltconst.h - decimal text -> MUTOS 1700 floating constant: 4 bytes
 * (the ".float" directive) or 8 bytes (".double").
 *
 * FORMAT. MUTOS 1700's floating format, as the real toolchain's own data
 * bytes show it (tests/mutos1700_libc: atof.o's 2**56 is 00 00 00 b9,
 * ecvt.o's 10.0 is 00 00 20 84, 1.0 is 00 00 00 81, atof.o's 5.0 is
 * 00 00 20 83) and as its software floating-point runtime handles it
 * (stkmath.o's fneg flips bit 7 of a double's byte 6, which is a float's
 * byte 2 - stacks.o's flds loads a float into a double's high four
 * bytes): the value is 0.1mmm...(binary) * 2**(e - 128), stored
 * little-endian as a whole - the excess-128 exponent e in the HIGHEST
 * byte, the sign in the top bit of the byte below it, then the mantissa
 * bits after the leading 1, which is not stored: 23 of them in a float,
 * 55 in a double (24 and 56 significant bits). e == 0 is zero. NOT
 * PDP-11 word order (see CLAUDE.md rule 5). Double layout confirmed by
 * tests/mutos_as/float_coverage/fltdbl.o.golden (1 + 2**-32 ->
 * 00 00 80 00 00 00 00 81).
 *
 * ACCEPTED TEXT (MUTOS1700_Assembler_as.pdf sect. 3.2: a float constant
 * is "0f" followed by "Zeichen ..., die atof als Floating-Point-Zahl
 * akzeptiert"; a double constant starts with "0d" instead and marks its
 * exponent with d or D):
 *
 *     .float:  [0f|0F] [+|-] digits [. [digits]] [(e|E) [+|-] digits]
 *              [0f|0F] [+|-] . digits [(e|E) [+|-] digits]
 *     .double: the same without a prefix, or with 0d|0D in place of 0f,
 *              and then (d|D) in place of (e|E)
 *
 * The bare form is what the real compiler writes (tests/mutos_cc/
 * 08_float's .s goldens: ".float 3.50000000000000000e+00") and what the
 * real assembler accepts for .double; the prefixed forms are the
 * manual's constant spellings. Nothing may follow the number.
 *
 * CONVERSION MODEL. The real assembler converts with v7 libc atof()'s
 * algorithm on the 56-bit double, and a .float is the HIGH FOUR BYTES of
 * that double - truncated, not rounded. Every confirmed constant fits
 * this (38 in tests/mutos_as/float_coverage/'s goldens), and libc.a's
 * own atof.o - v7's algorithm, compiled - run on libc.a's own
 * floating-point runtime under an 8086 emulator gives the real bytes of
 * every nonzero one of them; only zeros come out differently (below):
 *
 *   - digits: fl = 10*fl + digit while fl < 2**56 (atof's "big" -
 *     also a constant in libc's own atof.o), a fraction digit lowering
 *     the decimal exponent; after that an integer digit raises the
 *     exponent and a fraction digit is dropped;
 *   - flexp = 5**k, k = |decimal exponent|, by repeated squaring;
 *   - fl /= flexp (negative exponent) or fl *= flexp; ldexp(fl, exponent);
 *     negated for a leading '-';
 *   - with nd digits, nd - k < -39 (LOGHUGE) makes atof() give up;
 *   - .float 0.10000000000000000e+00 -> cc cc 4c 7d (fltopen IN): the
 *     high half of the double for 0.1 - correct rounding would give cd.
 *
 * ROUNDING (fltmode.o.golden, fltmul.o.golden). Every double operation
 * rounds to nearest, ties to even - what libc.a's dmath.o implements (a
 * guard byte with sticky bits); the division's tie rule never matters,
 * since atof()'s one division cannot tie. The multiplication rounds the
 * product libc.a's dmath.o forms: a*b plus (a0*b1 - a0*b2) * 2**32
 * (a0..b2 the mantissas' 16-bit words - one partial product loads the
 * wrong word), not the exact one. That changes atof()'s fl * flexp for
 * k >= 4 (a positive decimal exponent, counting digits dropped past
 * 2**56: "%.17e" text from e+20 up) and flexp itself for k = 50..54
 * (from e-33 down), e.g. .float 1.26765060022822940e+30 (2**100) is
 * ff ff 7f e4, one unit below the value (fltmul P2). flt_encode() still
 * runs the conversion under every combination left (ddiv's two tie
 * rules) and accepts a constant only if all give the same bytes, which
 * they always do.
 *
 * ZERO. The real arithmetic, given a zero operand, does not clear its
 * accumulator fac as libc.a's does: it zeroes only fac's exponent byte
 * and leaves the rest as the previous operation left it - libc.a's
 * runtime changed in just that way reproduces all eight real zeros with
 * k >= 1. For k >= 1 the previous operation built flexp, so the result
 * is flexp's mantissa with exponent byte 0 on either path (ldexp()
 * leaves an exponent byte of 0 alone), the sign applied afterwards by
 * fneg, which flips bit 7 of byte 6:
 *
 *     ".float 0.0" -> 00 00 20 00 (5**1, fltopen Z1),
 *     ".float 0.00000000000000000e+00" -> bc a2 31 00 (5**17, fltzero -
 *     and every zero compiled into atof.o/ecvt.o),
 *     ".double 0.00000000000000000e+00" -> 00 00 c5 2e bc a2 31 00
 *     (fltopen Z3), "-0.00000000000000000e+00" -> bc a2 b1 00 (fltopen
 *     Z2), ".float 0.0e+05" -> 00 40 1c 00 (5**4 on the multiplication
 *     path, fltmode Z4), ".double 0.0000000000000000000000000" ->
 *     85 14 40 61 51 59 04 00 (the rounded 5**25, fltmode Z25),
 *     ".double 0.00000000000000000e-37" -> 45 4e a6 40 3c 0c 27 00
 *     (5**54 as libc.a's product builds it, fltmul Z54).
 *
 * For k = 0 nothing builds flexp, and fac holds what the digit loop
 * left there. With every digit 0 that is 00 00 00 00 ff ff ff (fltmode
 * Z0 with 18 digits, fltmul K1 with one, K2 as a .double; K3 negated:
 * ff ff 7f 00) - libc.a's runtime leaves -2**56 instead, so one of the
 * real runtime's operations on zeros differs in a way these bytes do not
 * pin down, but they depend on neither the digit count nor the constant
 * before. LOGHUGE (nd - k < -39) makes atof() set fl = 0 and the
 * exponent 0, i.e. a k = 0 zero: if the last digit was accumulated, fac
 * holds fl (".double 1e-41" -> eight 0 bytes, 1.0's mantissa, fltmul
 * LH); after a dropped digit it holds fcmp's difference, never observed
 * - FLT_UNKNOWN.
 *
 * RANGE (fltovf.o.golden, float_open/fltsig.s). Two different things
 * happen when the conversion leaves the format's exponent range:
 *
 *   - the last step, ldexp(), wraps the exponent byte: libc.a's ldexp.o
 *     adds the exponent as a 16-bit sum, checks only for a signed
 *     16-bit overflow and stores the low byte. ".float
 *     2.00000000000000000e+38" -> 99 76 16 00 (exponent byte 256 -> 0),
 *     ".double 1.0e+50" -> ... 27 (295 -> 39), ".double 1.0e-39" ->
 *     ... ff (-1 -> 255) - written without any diagnostic;
 *   - an operation of the arithmetic that overflows - flexp = 5**k from
 *     k = 55 on, i.e. "%.17e" text from e-38 down, although such a
 *     value may fit, or fl * flexp (".double 9.9e+54") - makes the
 *     runtime raise SIGFPE
 *     (libc.a's __ovfl: errno = ERANGE, kill(getpid(), 8)), and the
 *     real assembler stops: "***ERROR*** floating point over/under
 *     flow- assembly aborted", exit status 4, no object. mutos_as
 *     refuses such a constant (FLT_RANGE) and writes no object either.
 */

#ifndef MUTOS_AS_FLTCONST_H
#define MUTOS_AS_FLTCONST_H

#include <stddef.h>

/* Which directive's format: its size and its prefix. */
typedef enum {
    FP_FLOAT = 0,   /* .float:  4 bytes, the double's high half, 0f prefix */
    FP_DOUBLE       /* .double: 8 bytes, 0d prefix */
} FpKind;

typedef enum {
    FLT_OK = 0,
    FLT_SYNTAX,     /* not a number in the accepted syntax */
    FLT_ROUNDING,   /* the bytes depend on an unconfirmed rounding (see above) */
    FLT_RANGE,      /* an operation of the conversion overflows: the real
                     * assembler aborts (see above) */
    FLT_UNKNOWN     /* the real bytes are not known: LOGHUGE after a dropped
                     * digit, or a text too long */
} FltStatus;

/* Whose runtime the conversion runs on (docs/RULES.md, L-05): libc.a's,
 * whose dmul forms the inexact product described above - what the real
 * assembler and the real c1 compute -, or the corrected copy of libc.a
 * that the corrected mode links (src/libc_fixed/, decision 14), whose dmul
 * rounds the exact product to nearest, ties to even. Nothing else of the
 * conversion differs between them: the copy corrects neither ldexp()'s
 * wrapped exponent (L-06) nor the overflow of 5**k (L-07), and a zero is
 * made as above - flexp's mantissa for k >= 1, which the copy's product
 * builds (5**50 .. 5**54 differ), the digit loop's leftover for k = 0. */
typedef enum {
    FLT_LIBC_ORIGINAL = 0,  /* libc.a's dmul (L-05) */
    FLT_LIBC_FIXED          /* the corrected copy's: the exact product */
} FltLibc;

/* Size in bytes of one constant of this kind: 4 or 8. */
size_t flt_size(FpKind kind);

/* Converts the decimal text text[0..len) (no surrounding blanks) into
 * the flt_size(kind) bytes of a MUTOS floating constant, lowest address
 * first, in out[]. Returns FLT_OK on success; on any other status out[]
 * is untouched. The conversion of libc.a: flt_encode_with(...,
 * FLT_LIBC_ORIGINAL). */
FltStatus flt_encode(FpKind kind, const char *text, size_t len, unsigned char *out);

/* flt_encode() on the runtime libc names (FltLibc). */
FltStatus flt_encode_with(FpKind kind, const char *text, size_t len, unsigned char *out,
                          FltLibc libc);

/* Where atof()'s arithmetic left the range (FLT_RANGE), for the original
 * as's message (src/mutos_as/aslib.c): the runtime raises SIGFPE in the
 * fmuld of atof() that overflowed, whose SI then points at the operand
 * in atof()'s frame - exp5 (-0x1c(bp), in exp5 *= exp5), flexp (-0x14,
 * in flexp *= exp5) or fl (-0x0c, in fl *= flexp), each below the next
 * (libc.a's atof.o; as's text 468e) -, and the three doubles as they
 * stand there: the operands before the product, positive, as fstdp
 * stored them. FLT_AT_OTHER: another operation (none known to overflow:
 * 10 * fl and the digit's addition stay below 2**60, fl / flexp is at
 * least 1 / flexp). */
typedef enum {
    FLT_AT_OTHER = 0,
    FLT_AT_EXP5,
    FLT_AT_FLEXP,
    FLT_AT_FL
} FltSite;

typedef struct {
    FltSite       site;
    unsigned char exp5[8], flexp[8], fl[8];
} FltFault;

/* atof() of text[0..len) - a sign, digits with at most one '.', an
 * exponent "e[+-]digits" -, the double's 8 bytes, lowest address first,
 * on the runtime libc names: the original as's .float and .double
 * (src/mutos_as/aslib.c). FLT_UNKNOWN for a text without digits. With
 * FLT_RANGE, *fault (if fault is not NULL) says where. */
FltStatus flt_atof_with(const char *text, size_t len, unsigned char *out, FltLibc libc,
                        FltFault *fault);

/* A short English description of a non-OK status, for diagnostics. */
const char *flt_status_text(FltStatus st, FpKind kind);

#endif /* MUTOS_AS_FLTCONST_H */
