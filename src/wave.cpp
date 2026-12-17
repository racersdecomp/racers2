// This unit's copies of maths.h's pi and 2 pi (maths.h's g_pi / DOUBLE_PI are made aliases of them, rule D3).
// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x533120
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi
// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x572734
static const float c_twoPi = c_pi * 2.0f;
#define LR2_UNIT_TWOPI c_twoPi

#include "speedconv.h"
#include "wave.h"
#include "mathmacros.h"
#include "random.h"

#include <math.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x47ad60/0x47ad70) and the scalar deleting
// destructor 0x47aed0 (identical for cWave and all subclasses, folded).

// FUNCTION: LEGORACERS2 0x47ad80
cWave* FUN_0047ad80(const sWaveDesc* p_desc)
{
	switch (p_desc->m_type) {
	case tWaveTypeTriangle:
		return new cWaveTriangle(p_desc);
	case tWaveTypeSquare:
		return new cWaveSquare(p_desc);
	case tWaveTypeSawUp:
		return new cWaveSawUp(p_desc);
	case tWaveTypeSawDown:
		return new cWaveSawDown(p_desc);
	case tWaveTypeNoisySine:
		return new cWaveNoisySine(p_desc);
	default:
		return new cWaveSine(p_desc);
	}
}

// FUNCTION: LEGORACERS2 0x47aef0
float cWaveSine::Evaluate(float p_time)
{
	return sin(FUN_inline_SetPhase(p_time) * DOUBLE_PI) * m_amplitude + m_offset;
}

// FUNCTION: LEGORACERS2 0x47af30
float cWaveSine::PhaseEvaluate(float p_offset)
{
	return sin((p_offset + m_current) * DOUBLE_PI) * m_amplitude + m_offset;
}

// FUNCTION: LEGORACERS2 0x47af50
float cWaveTriangle::Evaluate(float p_time)
{
	float phase = FUN_inline_SetPhase(p_time);
	if (phase < 0.5) {
		return (phase * 2.0f - 1.0f) * m_amplitude + m_offset;
	}
	return (1.0f - phase * 2.0f) * m_amplitude + m_offset;
}

// FUNCTION: LEGORACERS2 0x47afb0
float cWaveTriangle::PhaseEvaluate(float p_offset)
{
	float phase = p_offset + m_current;
	if (phase < 0.5) {
		return (phase * 2.0f - 1.0f) * m_amplitude + m_offset;
	}
	return (1.0f - phase * 2.0f) * m_amplitude + m_offset;
}

// FUNCTION: LEGORACERS2 0x47aff0
float cWaveSquare::Evaluate(float p_time)
{
	return (FUN_inline_SetPhase(p_time) < 0.5f ? -1.0f : 1.0f) * m_amplitude + m_offset;
}

// FUNCTION: LEGORACERS2 0x47b050
float cWaveSquare::PhaseEvaluate(float p_offset)
{
	return (p_offset + m_current < 0.5f ? -1.0f : 1.0f) * m_amplitude + m_offset;
}

// FUNCTION: LEGORACERS2 0x47b090
float cWaveSawUp::Evaluate(float p_time)
{
	return (FUN_inline_SetPhase(p_time) * 2.0f - 1.0f) * m_amplitude + m_offset;
}

// FUNCTION: LEGORACERS2 0x47b0d0
float cWaveSawUp::PhaseEvaluate(float p_offset)
{
	return ((p_offset + m_current) * 2.0f - 1.0f) * m_amplitude + m_offset;
}

// FUNCTION: LEGORACERS2 0x47b0f0
float cWaveSawDown::Evaluate(float p_time)
{
	return (1.0f - FUN_inline_SetPhase(p_time) * 2.0f) * m_amplitude + m_offset;
}

// FUNCTION: LEGORACERS2 0x47b130
float cWaveSawDown::PhaseEvaluate(float p_offset)
{
	return (1.0f - (p_offset + m_current) * 2.0f) * m_amplitude + m_offset;
}

// FUNCTION: LEGORACERS2 0x47b150
float cWaveNoisySine::Evaluate(float p_time)
{
	float value = sin(FUN_inline_SetPhase(p_time) * DOUBLE_PI) * m_amplitude + m_offset;
	return (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * value;
}

// FUNCTION: LEGORACERS2 0x47b1c0
float cWaveNoisySine::PhaseEvaluate(float p_offset)
{
	float value = sin((p_offset + m_current) * DOUBLE_PI) * m_amplitude + m_offset;
	return (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * value;
}

// SYNTHETIC: LEGORACERS2 0x47aed0
// cWaveNoisySine::`scalar deleting destructor'
