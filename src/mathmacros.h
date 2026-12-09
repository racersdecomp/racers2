#ifndef MATHMACROS_H
#define MATHMACROS_H

// Shared float macros reconstructed from DOUBLE-PAREN / PAREN-KEEP sites.
// Standard defensive parenthesization of arguments and result emits one VC6 c1
// op_59 per float paren layer, producing c2 0x162 fp-pseudo scheduling entries
// on computed x87 values (state_of_the_art.md [ID: PAREN-KEEP], [ID: FLOAT-MACROS]).

#define FCAST(x) ((float) (x))
#define FSIN(x) ((float) sin(x))
#define FCOS(x) ((float) cos(x))
#define FSQRT(x) ((float) sqrt(x))

#define FADD(a, b) ((a) + (b))
#define FSUB(a, b) ((a) - (b))
#define FMUL(a, b) ((a) * (b))
#define FDIV(a, b) ((a) / (b))
#define FNEG(x) (-(x))
#define RECIP(x) (1.0f / (x))
#define MADD(a, b, c) ((a) * (b) + (c))
#define FSCALE_ASSIGN(x, k) ((x) *= (k))
#define HALF(x) ((x) * 0.5f)
#define RAND_RANGE(lo, hi) ((cRandom::GetRandomWrapper()->m_float1.FUN_inline_Range(lo, hi)))

#define SQR(a) ((a) * (a))
#define LEN2(x, y, z) (SQR(x) + SQR(y) + SQR(z))
#define LEN(x, y, z) FSQRT(LEN2(x, y, z))
#define DOT3(ax, ay, az, bx, by, bz) (((ax) * (bx) + (ay) * (by)) + (az) * (bz))

#define FMIN(a, b) ((a) < (b) ? (a) : (b))
#define FMAX(a, b) ((a) > (b) ? (a) : (b))
#define LERP(a, b, t) ((a) + ((b) - (a)) * (t))

#endif
