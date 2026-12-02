/*
 * fltconst.c - decimal text -> MUTOS 1700 floating constant, 4 bytes
 * (.float) or 8 bytes (.double). See fltconst.h for the format, the
 * accepted syntax, the conversion model and why a constant is refused.
 *
 * Method: the real assembler's conversion is re-enacted step by step -
 * v7 libc atof()'s algorithm on the MUTOS 56-bit double (digits
 * accumulated while below 2**56, flexp = 5**k by repeated squaring, one
 * division or multiplication, ldexp), then .float = the high four bytes
 * of the double. Every double operation rounds to nearest, ties to even
 * (float_coverage/fltmode.o.golden; the division's tie rule is left
 * open but never matters), and the multiplication rounds the product
 * libc.a's own dmath.o forms, one partial product taken from the wrong
 * word (float_coverage/fltmul.o.golden - see dbl_mul()). The conversion
 * is run once for each combination still consistent with the real
 * bytes (MODES_MUL, MODES_ADD, MODES_DIV below) and a constant is
 * accepted only if every run gives the same bytes - which they always
 * do now. All arithmetic is exact integer arithmetic on 64-bit words;
 * no host floating point is involved anywhere.
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "fltconst.h"

/* Significant bits of a MUTOS double (the leading 1 included). */
#define SIG 56

/* Guards the digit and exponent counters against overflow on absurd
 * input: more digits than this is FLT_UNKNOWN, a longer exponent is
 * capped here (an overflow of 5**k either way). */
#define COUNT_LIMIT  100000L

/* v7 atof()'s LOGHUGE (libc.a's atof.o compares with -39): with nd
 * digits and a decimal exponent of -k, nd - k < -LOGHUGE makes atof()
 * give up - fl = 0 and the exponent 0 - so the result is a zero (see the
 * zero rule in convert()), whatever the digits. */
#define LOGHUGE 39

/* What the digit loop leaves in the runtime's accumulator fac when every
 * digit is 0, as a double image: 00 00 00 00 ff ff ff (exponent byte
 * cleared). Real constants: ".float 0.00000000000000000e+17" -> ff ff ff
 * 00 (fltmode.o.golden Z0, 18 digits), ".float 0e0" -> ff ff ff 00
 * (fltmul.o.golden K1, one digit), ".double 0.00000000000000000e+17" ->
 * 00 00 00 00 ff ff ff 00 (K2). libc.a's runtime leaves -2**56 there
 * instead (fcmp's difference); which of the real runtime's operations
 * differs is not known, but the bytes do not depend on the digit count
 * or on the constant before. */
static const unsigned char ZERO_LOOP_FAC[8] = { 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x00 };

/* ------------------------------------------------------------------ */
/* The emulated MUTOS double.                                          */
/* ------------------------------------------------------------------ */

typedef enum {
    RM_TRUNC,       /* toward zero (the magnitude is truncated) */
    RM_NEAR_EVEN,   /* to nearest, ties to even */
    RM_NEAR_AWAY,   /* to nearest, ties away from zero */
    RM_AWAY,        /* away from zero on any nonzero remainder */
    RM_LIBC_MUL,    /* dmul only: libc.a dmath.o's product (dbl_mul()),
                     * rounded to nearest, ties to even */
    RM_COUNT
} RoundMode;

/* A nonzero double: value = m * 2**e, 2**55 <= m < 2**56. */
typedef struct {
    uint64_t m;
    long     e;
} Dbl;

/* The MUTOS exponent of d: d = 0.1mmm...(binary) * 2**x. */
static long dbl_x(Dbl d)
{
    return d.e + SIG;
}

/* The format's exponent byte is excess-128, 1..255 for a nonzero value. */
static bool x_in_range(long x)
{
    return x >= -127 && x <= 127;
}

static int bitlen64(uint64_t v)
{
    int n = 0;
    while (v) {
        v >>= 1;
        n++;
    }
    return n;
}

/* Full 64 x 64 -> 128-bit product, as (hi, lo). */
static void mul64(uint64_t a, uint64_t b, uint64_t *hi, uint64_t *lo)
{
    uint64_t a0 = a & 0xFFFFFFFFu, a1 = a >> 32;
    uint64_t b0 = b & 0xFFFFFFFFu, b1 = b >> 32;
    uint64_t p00 = a0 * b0, p01 = a0 * b1, p10 = a1 * b0, p11 = a1 * b1;
    uint64_t mid = (p00 >> 32) + (p01 & 0xFFFFFFFFu) + (p10 & 0xFFFFFFFFu);
    *lo = (p00 & 0xFFFFFFFFu) | (mid << 32);
    *hi = p11 + (p01 >> 32) + (p10 >> 32) + (mid >> 32);
}

/* Rounds the exact value (hi:lo + f) * 2**e - f in (0,1) when sticky,
 * else 0; hi:lo nonzero - to SIG bits with the given mode. Callers pass
 * at least SIG + 1 bits whenever sticky is set, and at most 2 * SIG
 * bits, so the discarded tail always lies within lo. Returns false if
 * the result is outside the format's exponent range (the real
 * arithmetic's overflow behaviour is unknown). */
static bool round_dbl(uint64_t hi, uint64_t lo, bool sticky, long e, RoundMode mode, Dbl *out)
{
    int len = hi ? 64 + bitlen64(hi) : bitlen64(lo);
    uint64_t keep;
    int s;

    if (len <= SIG) {
        s = SIG - len;                  /* exact: hi == 0, sticky clear */
        keep = lo << s;
        out->m = keep;
        out->e = e - s;
        return x_in_range(dbl_x(*out));
    }
    s = len - SIG;                      /* 1..56: products have <= 112 bits */
    keep = (hi << (64 - s)) | (lo >> s);
    uint64_t tail = lo & ((UINT64_C(1) << s) - 1);
    uint64_t half = UINT64_C(1) << (s - 1);
    bool up;
    switch (mode) {
        case RM_TRUNC:     up = false; break;
        case RM_NEAR_EVEN:
        case RM_LIBC_MUL:  up = tail > half || (tail == half && (sticky || (keep & 1))); break;
        case RM_NEAR_AWAY: up = tail >= half; break;
        default:           up = tail != 0 || sticky; break;
    }
    if (up) {
        keep++;
        if (keep == (UINT64_C(1) << SIG)) {
            keep >>= 1;
            s++;
        }
    }
    out->m = keep;
    out->e = e + s;
    return x_in_range(dbl_x(*out));
}

static bool dbl_from_u64(uint64_t v, RoundMode mode, Dbl *out)
{
    return round_dbl(0, v, false, 0, mode, out);
}

/* The integer value of a double known to be a (nonnegative) integer
 * below 2**64 - the digit accumulator, always below 2**60. */
static uint64_t dbl_int(Dbl d)
{
    return d.e >= 0 ? d.m << d.e : d.m >> -d.e;
}

/* a * b, where a is the operand the runtime's fmuld addresses (dmul's
 * [si]) and b the one on its floating-point stack ([di]) - the order
 * atof() multiplies in: fl * 10, flexp * exp5, exp5 * exp5, fl * flexp.
 *
 * RM_LIBC_MUL forms the product the way libc.a's dmath.o does (pmuld,
 * text 0x2e4..0x425, read from the real object and checked against it
 * under an 8086 emulator): sixteen 16-bit partial products of the
 * mantissas' words a0..a3, b0..b3 (a3/b3 the top byte with the leading
 * 1), except that the one for a0*b2 loads b1's word ("mov dx,2[di]" at
 * 0x352 where "4[di]" was meant). The product is therefore
 * a*b + (a0*b1 - a0*b2) * 2**32 - between 2**110 and 2**112 like the
 * exact one - then rounded to nearest, ties to even, from all of its
 * bits (guard byte plus sticky). It equals the exact product whenever
 * a0 is 0 or b1 == b2, which covers every multiplication any real
 * constant so far has needed. */
static bool dbl_mul(Dbl a, Dbl b, RoundMode mode, Dbl *out)
{
    uint64_t hi, lo;
    mul64(a.m, b.m, &hi, &lo);          /* 111 or 112 bits */
    if (mode == RM_LIBC_MUL) {
        uint64_t a0 = a.m & 0xFFFFu;
        uint64_t add = (a0 * ((b.m >> 16) & 0xFFFFu)) << 32;   /* < 2**64 */
        uint64_t sub = (a0 * ((b.m >> 32) & 0xFFFFu)) << 32;
        lo += add;
        if (lo < add)
            hi++;
        if (lo < sub)
            hi--;
        lo -= sub;
    }
    return round_dbl(hi, lo, false, a.e + b.e, mode, out);
}

static bool dbl_div(Dbl a, Dbl b, RoundMode mode, Dbl *out)
{
    /* q = floor(a.m * 2**62 / b.m) by restoring division: a.m / b.m is
     * in (1/2, 2), so q has 62 or 63 bits - at least SIG + 6. */
    uint64_t r = a.m, q = 0;
    if (r >= b.m) {
        r -= b.m;
        q = 1;
    }
    for (int i = 0; i < 62; i++) {
        r <<= 1;                        /* r < b.m < 2**56: no overflow */
        q <<= 1;
        if (r >= b.m) {
            r -= b.m;
            q |= 1;
        }
    }
    return round_dbl(0, q, r != 0, a.e - b.e - 62, mode, out);
}

/* ------------------------------------------------------------------ */
/* The conversion (v7 atof()) for one rounding-mode combination.       */
/* ------------------------------------------------------------------ */

/* The parsed text: a digit span with at most one '.', a sign and the
 * explicit decimal exponent. */
typedef struct {
    const char *digits;     /* digits and '.', [digits, digits_end) */
    const char *digits_end;
    bool        neg;
    long        eexp;
} FltText;

/* CV_OK: out[0..8) is the double image. CV_RANGE: an operation of the
 * arithmetic leaves the format's exponent range - the real runtime
 * raises SIGFPE and the real assembler aborts (float_open/fltsig.s).
 * CV_UNKNOWN: the real bytes are not known (LOGHUGE after a dropped
 * digit). */
typedef enum { CV_OK, CV_RANGE, CV_UNKNOWN } ConvResult;

/* Writes a positive double image: the low 55 bits of m (the leading 1
 * is not stored), the exponent byte xbyte. */
static void put_image(uint64_t m, unsigned xbyte, unsigned char out[8])
{
    uint64_t mant = m & ((UINT64_C(1) << (SIG - 1)) - 1);
    for (int i = 0; i < 7; i++)
        out[i] = (unsigned char)((mant >> (8 * i)) & 0xFF);
    out[7] = (unsigned char)xbyte;
}

/* v7 atof(): one run with dmul rounding mode_m, dadd rounding mode_a and
 * ddiv rounding mode_d. */
/* The image fstdp stores of a positive nonzero double: put_image() with
 * the exponent byte of its MUTOS exponent. */
static void dbl_image(Dbl d, unsigned char out[8])
{
    put_image(d.m, (unsigned)(dbl_x(d) + 128), out);
}

/* A CV_RANGE of convert() at site, with atof()'s three doubles (the
 * operands before the product): into *f if f is not NULL. */
static ConvResult range_at(FltFault *f, FltSite site, Dbl exp5, Dbl flexp,
                           const unsigned char fl_img[8])
{
    if (f != NULL) {
        f->site = site;
        dbl_image(exp5, f->exp5);
        dbl_image(flexp, f->flexp);
        memcpy(f->fl, fl_img, 8);
    }
    return CV_RANGE;
}

static ConvResult convert(const FltText *t, RoundMode mode_m, RoundMode mode_a,
                          RoundMode mode_d, unsigned char out[8], FltFault *fault)
{
    Dbl fl = { 0, 0 };
    /* fl as atof()'s frame holds it, for a CV_RANGE (FltFault): what the
     * digit loop stored last - fl's image, or the loop's leftover while
     * every digit was 0 -, or the 0.0 atof() starts with (flds of a float
     * zero, never left there: a text has a digit) */
    unsigned char fl_img[8] = { 0 };
    Dbl one, five;
    bool fl_zero = true;
    bool frac = false;
    (void)dbl_from_u64(1, RM_TRUNC, &one);
    (void)dbl_from_u64(5, RM_TRUNC, &five);
    bool last_acc = true;       /* the last digit was accumulated into fl */
    long exp10 = 0, nd = 0;

    /* Digits: while fl < 2**56 ("big"), fl = 10*fl + digit - a dmul and
     * a dadd - and a fraction digit lowers the exponent; after that an
     * integer digit raises the exponent and a fraction digit is
     * dropped. A double below 2**56 is exactly one with e <= 0. The
     * product 10*fl is formed exactly under every dmul mode (10.0's
     * mantissa words b1, b2 are 0, see dbl_mul()) and rounded here. */
    for (const char *p = t->digits; p < t->digits_end; p++) {
        if (*p == '.') {
            frac = true;
            continue;
        }
        if (fl_zero || fl.e <= 0) {
            uint64_t v = 0;
            if (!fl_zero) {
                Dbl ten_fl;
                if (!dbl_from_u64(dbl_int(fl) * 10, mode_m, &ten_fl))
                    return range_at(fault, FLT_AT_OTHER, five, one, fl_img);
                v = dbl_int(ten_fl);
            }
            v += (uint64_t)(*p - '0');
            if (v) {
                if (!dbl_from_u64(v, mode_a, &fl))
                    return range_at(fault, FLT_AT_OTHER, five, one, fl_img);
                fl_zero = false;
                dbl_image(fl, fl_img);
            } else {
                memcpy(fl_img, ZERO_LOOP_FAC, 8);
            }
            if (frac)
                exp10--;
            last_acc = true;
        } else {
            if (!frac)
                exp10++;
            last_acc = false;
        }
        nd++;
    }
    exp10 += t->eexp;
    long k = exp10 < 0 ? -exp10 : exp10;

    /* LOGHUGE: atof() sets fl = 0 and the exponent to 0, so the result is
     * the k = 0 zero below, with whatever the digit loop left in fac:
     * fl itself if the last digit was accumulated (the last operation
     * was the fadd that built it - fltmul.o.golden LH, ".double 1e-41" ->
     * 1.0's mantissa, eight 0 bytes), the all-zero loop's leftover if
     * every digit was 0. After a dropped digit it is fcmp's difference
     * fl - 2**56, never observed: refused (the value is below the
     * format's range anyway). */
    bool zero = fl_zero;
    if (exp10 < 0 && nd - k < -LOGHUGE) {
        if (!fl_zero && !last_acc)
            return CV_UNKNOWN;
        exp10 = 0;
        k = 0;
        zero = true;
    }

    /* flexp = 5**k: flexp *= exp5 for every set bit of k, exp5 squared
     * in between - v7's loop, including its last squaring rule. For
     * k >= 1 the loop ends with a flexp *= exp5, so the runtime's
     * accumulator fac holds flexp afterwards (the zero rule below). */
    Dbl flexp = one, exp5 = five, r;
    for (long kk = k;;) {
        if (kk & 1) {
            if (!dbl_mul(flexp, exp5, mode_m, &r))
                return range_at(fault, FLT_AT_FLEXP, exp5, flexp, fl_img);
            flexp = r;
        }
        kk >>= 1;
        if (kk == 0)
            break;
        if (!dbl_mul(exp5, exp5, mode_m, &r))
            return range_at(fault, FLT_AT_EXP5, exp5, flexp, fl_img);
        exp5 = r;
    }

    /* Zero. The real arithmetic, given a zero operand, clears only the
     * exponent byte of its accumulator fac and leaves the rest of fac as
     * the previous operation left it (fltconst.h). For k >= 1 that is
     * flexp - the divisor or the multiplier - so the result is flexp's
     * mantissa with exponent byte 0 (fltopen.o.golden, fltmode.o.golden,
     * fltmul.o.golden: k = 1, 4, 17, 25, 54). For k = 0 no
     * multiplication builds flexp, and fac holds what the digit loop
     * left there: ZERO_LOOP_FAC, or fl after LOGHUGE. ldexp() leaves an
     * exponent byte of 0 alone; fneg then flips bit 7 of byte 6
     * (fltmul.o.golden K3: ff ff 7f 00). */
    if (zero) {
        if (k >= 1)
            put_image(flexp.m, 0, out);
        else if (fl_zero)
            memcpy(out, ZERO_LOOP_FAC, 8);
        else
            put_image(fl.m, 0, out);
        if (t->neg)
            out[6] ^= 0x80;
        return CV_OK;
    }

    if (exp10 < 0) {
        if (!dbl_div(fl, flexp, mode_d, &r))
            return range_at(fault, FLT_AT_OTHER, exp5, flexp, fl_img);
    } else if (!dbl_mul(fl, flexp, mode_m, &r)) {
        return range_at(fault, FLT_AT_FL, exp5, flexp, fl_img);
    }
    fl = r;
    /* ldexp(fl, exp10). libc.a's ldexp.o adds the exponent to fac's
     * exponent byte as a 16-bit sum, checks only for a signed 16-bit
     * overflow and stores the low byte, so a result outside the range
     * WRAPS the exponent byte, silently (float_coverage/fltovf.o.golden:
     * 2.0e38 -> exponent byte 256 -> 0, 1.0e-39 -> -1 -> 255). |exp10| is
     * at most 54 here (flexp = 5**k is in range), so the 16-bit sum never
     * overflows. */
    long x = dbl_x(fl);                                 /* in range */
    unsigned xbyte = (unsigned)((x + 128 + exp10) & 0xFF);

    put_image(fl.m, xbyte, out);
    if (t->neg)
        out[6] ^= 0x80;                                 /* fl = -fl: fneg */
    return CV_OK;
}

/* The modes the real double arithmetic uses, per operation. Of the
 * combinations of truncation, nearest-even, nearest-away and
 * away-from-zero for dmul, dadd and ddiv - plus libc.a's own product
 * for dmul - only these reproduce every real constant
 * (tests/mutos_as/float_coverage/fltmodel.py survivors):
 *
 *   dadd: nearest-even (fltmode.o.golden's M1..M4 and CF);
 *   ddiv: nearest, ties even or away - fltdbl.o.golden rules out
 *         truncation, M1..M4 the rest. The tie rule never matters:
 *         atof()'s one division has the divisor 5**k, whose mantissa
 *         has an odd factor of at least 5 for every k in range, so an
 *         exact quotient has at most 54 significant bits;
 *   dmul: nearest-even of libc.a's product (RM_LIBC_MUL, see
 *         dbl_mul()): fltmul.o.golden's five constants whose bytes the
 *         product decides (P1..P4, Z54) all have libc.a's, none the
 *         exact one's. libc.a's atof run on libc.a's own runtime gives
 *         every nonzero real constant's bytes.
 *
 * With one candidate per operation apart from ddiv's tie rule, every
 * run agrees: FLT_ROUNDING cannot occur. Keep in sync with fltmodel.py's
 * EXPECTED. */
static const RoundMode MODES_MUL[] = { RM_LIBC_MUL };
static const RoundMode MODES_ADD[] = { RM_NEAR_EVEN };
static const RoundMode MODES_DIV[] = { RM_NEAR_EVEN, RM_NEAR_AWAY };

/* The corrected copy of libc.a (FLT_LIBC_FIXED, docs/RULES.md, L-05):
 * its pmuld takes the a0*b2 partial product from b2's word, so dmul
 * rounds the exact product to nearest, ties to even, as dadd and ddiv
 * round theirs (tests/libc_runtime/rtcheck.py --copy: every product of
 * the copy correctly rounded; tests/mutos_as/float_coverage/libcatof.py
 * copy: the copy's own atof() against this conversion). Its dadd is
 * corrected too (L-14), where an operand 57 binary orders below the
 * other was dropped - which the additions of atof(), of two positive
 * values, never meet. Keep in sync with fltmodel.py's FIXED. */
static const RoundMode MODES_MUL_FIXED[] = { RM_NEAR_EVEN };

#define NELEM(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* ------------------------------------------------------------------ */

static bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

/* ASCII letter to lower case; anything else unchanged. */
static char to_lower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

size_t flt_size(FpKind kind)
{
    return kind == FP_DOUBLE ? 8 : 4;
}

FltStatus flt_encode(FpKind kind, const char *s, size_t len, unsigned char *out)
{
    return flt_encode_with(kind, s, len, out, FLT_LIBC_ORIGINAL);
}

FltStatus flt_encode_with(FpKind kind, const char *s, size_t len, unsigned char *out,
                          FltLibc libc)
{
    const RoundMode *modes_mul = libc == FLT_LIBC_FIXED ? MODES_MUL_FIXED : MODES_MUL;
    int nmul = libc == FLT_LIBC_FIXED ? NELEM(MODES_MUL_FIXED) : NELEM(MODES_MUL);
    FltText t;
    size_t i = 0;
    char exp_letter = 'e';   /* atof's exponent letter: the bare form's */
    char prefix = (kind == FP_DOUBLE) ? 'd' : 'f';

    /* Optional "0f"/"0F" (.float) or "0d"/"0D" (.double) constant prefix
     * - the manual's spelling; after "0d" the exponent letter is d/D. */
    if (len >= 2 && s[0] == '0' && to_lower(s[1]) == prefix) {
        i = 2;
        if (kind == FP_DOUBLE)
            exp_letter = 'd';
    }
    t.neg = false;
    if (i < len && (s[i] == '+' || s[i] == '-')) {
        t.neg = (s[i] == '-');
        i++;
    }

    /* Digits with at most one '.', at least one digit. */
    t.digits = s + i;
    long ndigits = 0;
    bool dot = false;
    for (; i < len; i++) {
        if (s[i] == '.') {
            if (dot)
                break;
            dot = true;
            continue;
        }
        if (!is_digit(s[i]))
            break;
        if (++ndigits > COUNT_LIMIT)
            return FLT_UNKNOWN;
    }
    t.digits_end = s + i;
    if (ndigits == 0)
        return FLT_SYNTAX;

    /* Optional exponent. */
    t.eexp = 0;
    if (i < len && to_lower(s[i]) == exp_letter) {
        bool eneg = false;
        i++;
        if (i < len && (s[i] == '+' || s[i] == '-')) {
            eneg = (s[i] == '-');
            i++;
        }
        if (i >= len || !is_digit(s[i]))
            return FLT_SYNTAX;
        for (; i < len && is_digit(s[i]); i++) {
            if (t.eexp < COUNT_LIMIT)
                t.eexp = t.eexp * 10 + (s[i] - '0');
        }
        if (eneg)
            t.eexp = -t.eexp;
    }
    if (i != len)
        return FLT_SYNTAX;

    /* Every rounding-mode combination still possible; accepted only if
     * all agree on the bytes this directive stores (a .float stores the
     * high four bytes of the double - float_coverage/fltopen.o.golden). */
    size_t size = flt_size(kind);
    size_t from = 8 - size;
    unsigned char first[8], cur[8];
    bool have = false;
    for (int a = 0; a < nmul; a++) {
        for (int b = 0; b < NELEM(MODES_ADD); b++) {
            for (int c = 0; c < NELEM(MODES_DIV); c++) {
                ConvResult r = convert(&t, modes_mul[a], MODES_ADD[b], MODES_DIV[c], cur, NULL);
                if (r == CV_RANGE)
                    return FLT_RANGE;
                if (r == CV_UNKNOWN)
                    return FLT_UNKNOWN;
                if (!have) {
                    memcpy(first, cur, 8);
                    have = true;
                } else if (memcmp(first + from, cur + from, size) != 0) {
                    return FLT_ROUNDING;
                }
            }
        }
    }
    memcpy(out, first + from, size);
    return FLT_OK;
}

/*
 * flt_atof_with() - atof() of text[0..len), the prefix of a buffer atof()
 * reads (src/mutos_as/aslib.c's c_atof() cuts it): an optional sign,
 * digits with at most one '.', an optional exponent 'e' with a sign and
 * digits (its value already wrapped to 16 bits as atof()'s int). out[] gets
 * the double's eight bytes. A text without digits is FLT_UNKNOWN (what the
 * runtime's zero leaves then is not measured). FLT_RANGE: *fault says
 * where (fltconst.h, FltFault) - the first run of the modes that
 * overflows; they differ only in the division, after every operation
 * that can.
 */
FltStatus flt_atof_with(const char *s, size_t len, unsigned char *out, FltLibc libc,
                        FltFault *fault)
{
    const RoundMode *modes_mul = libc == FLT_LIBC_FIXED ? MODES_MUL_FIXED : MODES_MUL;
    int nmul = libc == FLT_LIBC_FIXED ? NELEM(MODES_MUL_FIXED) : NELEM(MODES_MUL);
    FltText t;
    size_t i = 0;
    long ndigits = 0;
    unsigned char first[8], cur[8];
    bool have = false;

    t.neg = false;
    if (i < len && (s[i] == '+' || s[i] == '-')) {
        t.neg = (s[i] == '-');
        i++;
    }
    t.digits = s + i;
    for (; i < len && (is_digit(s[i]) || s[i] == '.'); i++)
        if (is_digit(s[i]) && ++ndigits > COUNT_LIMIT)
            return FLT_UNKNOWN;
    t.digits_end = s + i;
    if (ndigits == 0)
        return FLT_UNKNOWN;
    t.eexp = 0;
    if (i < len && s[i] == 'e') {
        bool eneg = false;
        i++;
        if (i < len && (s[i] == '+' || s[i] == '-')) {
            eneg = (s[i] == '-');
            i++;
        }
        for (; i < len && is_digit(s[i]); i++)
            t.eexp = t.eexp * 10 + (s[i] - '0');
        if (eneg)
            t.eexp = -t.eexp;
    }
    if (i != len)
        return FLT_SYNTAX;
    for (int a = 0; a < nmul; a++) {
        for (int b = 0; b < NELEM(MODES_ADD); b++) {
            for (int c = 0; c < NELEM(MODES_DIV); c++) {
                ConvResult r = convert(&t, modes_mul[a], MODES_ADD[b], MODES_DIV[c], cur,
                                       fault);
                if (r == CV_RANGE)
                    return FLT_RANGE;
                if (r == CV_UNKNOWN)
                    return FLT_UNKNOWN;
                if (!have) {
                    memcpy(first, cur, 8);
                    have = true;
                } else if (memcmp(first, cur, 8) != 0) {
                    return FLT_ROUNDING;
                }
            }
        }
    }
    memcpy(out, first, 8);
    return FLT_OK;
}

const char *flt_status_text(FltStatus st, FpKind kind)
{
    bool dbl = (kind == FP_DOUBLE);
    switch (st) {
        case FLT_OK:       return "ok";
        case FLT_SYNTAX:   return "not a floating-point number";
        case FLT_ROUNDING:
            return "the real assembler's result depends on how its double division breaks a tie, "
                   "which is unconfirmed";
        case FLT_RANGE:
            return "a step of the real assembler's conversion overflows (such as the power 5**k it "
                   "builds, from k = 55 on, k being the decimal exponent counted from the last digit); "
                   "the real assembler aborts here: \"***ERROR*** floating point over/under flow- "
                   "assembly aborted\"";
        case FLT_UNKNOWN:
            return dbl ? "the real assembler's bytes for this double are not known (a digit past "
                         "2**56 and a decimal exponent below -39 minus the digit count, or a text too long)"
                       : "the real assembler's bytes for this float are not known (a digit past "
                         "2**56 and a decimal exponent below -39 minus the digit count, or a text too long)";
    }
    return "invalid";
}
