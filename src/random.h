#ifndef RANDOM_H
#define RANDOM_H

#include "controller.h"
#include "stubs.h"

// Unit 0x4b9920 - 0x4b9a10: linear congruential random number generators (multiplier 0x19660d,
// increment 0x3c6ef35f), seeded from gpControlInterface->GetRealTimeInputFrame(). The names are guesses from
// behaviour.

// SIZE 0x14
class cRandomFloat {
public:
	cRandomFloat();
	float rand(); // next value in [0, 1)

	// Next value in [1, 2): random mantissa bits under m_scale's exponent.
	float FUN_inline_Next()
	{
		m_seed = m_mul * m_seed + m_add;
		unsigned int bits = (m_seed & m_mask) | *(unsigned int*) &m_scale;
		return *(float*) &bits;
	}

	// The same step with the seed and the multiplier read into locals first (minifig.cpp; a distinct body: as
	// the one Next above it drops 6 other rows, hst3).
	float FUN_inline_NextL()
	{
		unsigned int seed = m_seed;
		unsigned int mul = m_mul;
		m_seed = seed * mul + m_add;
		unsigned int bits = (m_seed & m_mask) | *(unsigned int*) &m_scale;
		return *(float*) &bits;
	}

	// Next value in [0, 1) (the same step minus 1; clouds.cpp).
	float FUN_inline_Next01()
	{
		m_seed = m_mul * m_seed + m_add;
		unsigned int bits = (m_seed & m_mask) | *(unsigned int*) &m_scale;
		return *(float*) &bits - 1.0f;
	}

	// A value in [0, p_scale) (PS2 cRandqfloat::GetScaledRand(float), inline).
	float GetScaledRand(float p_scale) { return FUN_inline_Next01() * p_scale; }

	// A value in [p_lo, p_hi).
	float FUN_inline_Range(float p_lo, float p_hi) { return FUN_inline_Next01() * (p_hi - p_lo) + p_lo; }

	// A value in [-p_sub, p_mul - p_sub) through the out-of-line rand() (fxclients).
	float FUN_inline_ScaledSub(float p_mul, float p_sub) { return rand() * p_mul - p_sub; }

	// A value in [-p_scale, p_scale) over the inline step (windfx).
	float FUN_inline_SignedScale(float p_scale)
	{
		float r = (FUN_inline_Next() - 1.0f) * p_scale;
		return 2.0f * r - p_scale;
	}

	// A value in [p_add, p_mul + p_add). No caller since fpu3: unk4337b0 writes the expression out, because a named
	// const passed as the by-value p_mul becomes a stack variable (`fmul [slot]`) where the original has `fmul [g]`.
	// match-only COUNT-ONLY: kept only for its G10 declaration count (fpu4 measured: removing it drops gameflow.cpp
	// 0x4297d0 100 -> 99.85, nothing else; not 0x450e70). Replace by the real missing declaration when one is found.
	float FUN_inline_ScaledOffset(float p_mul, float p_add) { return (FUN_inline_Next() - 1.0f) * p_mul + p_add; }

	unsigned int m_mul;  // 0x00
	unsigned int m_add;  // 0x04
	float m_scale;       // 0x08 1.0f
	unsigned int m_mask; // 0x0c 0x7fffff
	unsigned int m_seed; // 0x10
};

// SIZE 0x0c
class cRandomInt {
public:
	cRandomInt();

	unsigned int FUN_inline_Next()
	{
		m_seed = m_mul * m_seed + m_add;
		return m_seed;
	}

	unsigned int m_mul;  // 0x00
	unsigned int m_add;  // 0x04
	unsigned int m_seed; // 0x08
};

// Function-local static of GetRandomWrapper (at 0x679e48, guard 0x679e40). Callers also use
// +0x40, +0x44 and +0x48, which the constructor leaves alone.
// SIZE 0x4c
class cRandom {
public:
	cRandom() {}
	~cRandom() {}

	// A value in [0, p_max) from the second float generator (shockwave.cpp 0x47f560: the generator pointer is
	// evaluated first, then the argument, then the out-of-line 0x43bcb0).
	float FUN_inline_Scaled(float p_max) { return m_float1.rand() * p_max; }

	// A value in [p_lo, p_hi) from the second float generator (shootingstars).
	float FUN_inline_Range(float p_lo, float p_hi) { return (p_hi - p_lo) * m_float1.rand() + p_lo; }

	// A value in [0, 1) from the cosmetic ("non-critical") float stream (PS2 cRandomWrapper::GetNonCriticalRandFloat(),
	// inline, 80 bytes, returns the value). The step is written on the wrapper's fields, so callers address them from
	// the wrapper pointer (`imul [eax + 0x14]`, no `add eax, 0x14`).
	float GetNonCriticalRandFloat()
	{
		m_float1.m_seed = m_float1.m_mul * m_float1.m_seed + m_float1.m_add;
		unsigned int bits = (m_float1.m_seed & m_float1.m_mask) | *(unsigned int*) &m_float1.m_scale;
		return *(float*) &bits - 1.0f;
	}

	// The "critical" float stream m_float0 is gated by m_unk0x48: while it is 0 the draws below return their
	// floor without stepping the generator. No PS2 names (MW inlined them everywhere); one member per distinct body.

	// A value in [0, 1), 0 while disabled (legobrick, carai).
	float FUN_inline_RandFloat()
	{
		if (m_unk0x48 == 0) {
			return 0.0f;
		}
		return m_float0.FUN_inline_Next01();
	}

	// A value in [p_min, p_max), p_min while disabled (tornado).
	float FUN_inline_RandRange(float p_min, float p_max)
	{
		if (m_unk0x48 == 0) {
			return p_min;
		}
		return (m_float0.FUN_inline_Next() - 1.0f) * (p_max - p_min) + p_min;
	}

	// A value in [0, 1) from the cosmetic stream through the out-of-line rand() (worldsnow).
	float FUN_inline_Rand() { return m_float1.rand(); }

	// A value in [1, 2) from the cosmetic stream, stepped through a named generator pointer (worldrain).
	float FUN_inline_RandNext()
	{
		cRandomFloat* r = &m_float1;
		return r->FUN_inline_Next();
	}

	// A random 3-vector with each component in [0, p_scale) from the cosmetic stream (fxclients).
	void FUN_inline_RandVec(Vector& p_v, float p_scale)
	{
		float y = m_float1.rand() * p_scale;
		float x = m_float1.rand() * p_scale;
		p_v.FUN_inline_Set(x, y, m_float1.rand() * p_scale);
	}

	// A value in [-p_sub, p_mul - p_sub), 0 while disabled (icecrystal).
	float FUN_inline_RandSigned(float p_mul, float p_sub)
	{
		if (m_unk0x48 == 0) {
			return 0.0f;
		}
		float v = m_float0.FUN_inline_Next();
		return (v - 1.0f) * p_mul - p_sub;
	}

	cRandomFloat m_float0; // 0x00
	cRandomFloat m_float1; // 0x14
	cRandomInt m_int0;     // 0x28
	cRandomInt m_int1;     // 0x34
	int m_unk0x40;         // 0x40
	int m_unk0x44;         // 0x44
	int m_unk0x48;         // 0x48
};

cRandom* GetRandomWrapper();

// The shared wrapper (PS2 gRandom(): a header inline, multidef, its out-of-line copy kept from Rain.cpp).
inline cRandom* gRandom()
{
	return GetRandomWrapper();
}

// Free draws on the critical stream with the wrapper as a defaulted LAST argument: VC6 evaluates an inlined
// call's arguments right to left, so the wrapper is fetched (0x4b99b0) before the scale is read - the order
// every caller in the original shows (icecrystal, fxclients). 0 while the stream is disabled.

// A value in [0, p_scale), stepping the generator inline (boulderspitter).
inline float FUN_inline_ScaledRandFloat(float p_scale, cRandom* p_random = gRandom())
{
	if (p_random->m_unk0x48 == 0) {
		return 0.0f;
	}
	return p_random->m_float0.FUN_inline_Next01() * p_scale;
}

// A value in [0, p_scale) through the out-of-line rand().
inline float FUN_inline_ScaledRandFloatCall(float p_scale, cRandom* p_random = gRandom())
{
	if (p_random->m_unk0x48 == 0) {
		return 0.0f;
	}
	return p_random->m_float0.rand() * p_scale;
}

// A value in [-p_scale, p_scale), stepping the generator inline.
inline float FUN_inline_SignedRandFloat(float p_scale, cRandom* p_random = gRandom())
{
	if (p_random->m_unk0x48 == 0) {
		return 0.0f;
	}
	float v = p_random->m_float0.FUN_inline_Next01() * p_scale;
	return (v + v) - p_scale;
}

// The same through the out-of-line rand().
inline float FUN_inline_SignedRandFloatCall(float p_scale, cRandom* p_random = gRandom())
{
	if (p_random->m_unk0x48 == 0) {
		return 0.0f;
	}
	float v = p_random->m_float0.rand() * p_scale;
	return (v + v) - p_scale;
}

// A value in [0, p_max) from the cosmetic stream, the wrapper fetched first (windfx, worldsnow, fxclients). A computed
// scale (`g_pi + g_pi`) is the by-value parameter: evaluated after the wrapper call, kept on the FPU and popped (fpu3).
inline float FUN_inline_NonCriticalScaled(float p_max, cRandom* p_random = gRandom())
{
	return p_random->GetNonCriticalRandFloat() * p_max;
}


#endif // RANDOM_H
