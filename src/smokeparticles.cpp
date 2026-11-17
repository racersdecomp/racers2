// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x532c4c
static const float c_smokePi = 3.1415927f;
#define LR2_UNIT_PI c_smokePi

#include "smokeparticles.h"

#include "boulderspitter.h"
#include "flare.h" // g_unk0x55449c

#include <math.h>

// Static initialisers: 0x4700f0/0x470100 (2 pi, from maths.h).


// State of a particle, overlaying sUnk0x67a318Node::m_unk0x4c.
struct sSmokeNodeState {
	float m_time;     // 0x4c time left in the current phase
	float m_duration; // 0x50
	int m_phase;      // 0x54 1: waiting, 2: fading
};

// Inline wrapper: its float parameters are stored from the FPU before being pushed.
inline void FUN_inline_SetTexture(int p_texture, int p_unk, float p_a, float p_b)
{
	((cUnk0x549dfcEffectView*) g_unk0x549dfc)->VTable0x144(p_texture, p_unk, p_a, p_b);
}

// sUnk0x67a318Tex without constructors (the original builds it from plain temporaries).
struct sSmokeUv {
	float m_u;
	float m_v;
};

struct sSmokeTex {
	int m_texture;
	sSmokeUv m_uv[2];
};

inline sSmokeUv FUN_inline_Uv(float p_u, float p_v)
{
	sSmokeUv uv;
	uv.m_u = p_u;
	uv.m_v = p_v;
	return uv;
}

// FUNCTION: LEGORACERS2 0x470110
void cSmokeParticles::VTable0x00()
{
	m_texture = ((cUnk0x549dfcEffectView*) g_unk0x549dfc)->FUN_004c0b70("game data\\common\\effects\\common\\textures\\smoke1.tga", 0, -1, 1, 1);
	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x470140
void cSmokeParticles::VTable0x10()
{
	sUnk0x67a318Node** slot = m_particles;
	for (int i = m_count; i > 0; i--) {
		g_unk0x67a318.FUN_004bd590(*slot);
		*slot = 0;
		slot++;
	}

	m_count = 0;
	((cUnk0x549dfcEffectView*) g_unk0x549dfc)->FUN_004c0ee0(m_texture, 1);
}

// FUNCTION: LEGORACERS2 0x470190
int cSmokeParticles::VTable0x04()
{
	cUnk0x47b230* camera = g_unk0x55449c->m_unk0x5c;
	sVec3 oldPos = camera->m_oldPos;
	sVec3 newPos = camera->m_pos;

	sUnk0x67a318Node** slot = m_particles;
	for (int i = 0; i < m_count; i++) {
		sUnk0x67a318Node* node = *slot;
		sSmokeNodeState* state = (sSmokeNodeState*) &node->m_unk0x4c;

		sVec3 d = node->m_unk0x00;
		node->m_unk0x38 = node->m_unk0x38 + 0.005f;
		node->m_unk0x3c = node->m_unk0x3c + 0.005f;
		d -= oldPos;
		d += newPos;
		node->m_unk0x00 = d;

		if (state->m_phase == 1) {
			state->m_time = state->m_time - g_unk0x5790d0;
			if (state->m_time <= 0.0f) {
				state->m_phase = 2;
				state->m_time = state->m_duration;
			}
		}
		else if (state->m_phase == 2) {
			float t = state->m_time - g_unk0x5790d0;
			state->m_time = t;
			if (t <= 0.0f) {
				m_count--;
				*slot = m_particles[m_count];
				g_unk0x67a318.FUN_004bd590(node);
				continue;
			}

			sSmokeColor c;
			c.m_value = node->m_unk0x0c;
			float scaled = (t / state->m_duration) * 255.0f;
			int a;
			__asm fld scaled
			__asm fistp a
			unsigned int alpha = a;
			if (alpha & 0x80000000) {
				alpha = 0;
			}
			else if (alpha > 0xff) {
				alpha = 0xff;
			}

			c.m_bytes[2] = (c.m_bytes[2] * alpha) >> 8;
			c.m_bytes[1] = (c.m_bytes[1] * alpha) >> 8;
			c.m_bytes[0] = (c.m_bytes[0] * alpha) >> 8;
			c.m_bytes[3] = (c.m_bytes[3] * alpha) >> 8;
			node->m_unk0x1c = c.m_value;
		}

		slot++;
		node->m_unk0x10.m_x = node->m_unk0x00.m_x + node->m_unk0x10.m_x;
		node->m_unk0x10.m_y = node->m_unk0x00.m_y + node->m_unk0x10.m_y;
		node->m_unk0x10.m_z = node->m_unk0x00.m_z + node->m_unk0x10.m_z;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x470390
void cSmokeParticles::VTable0x08()
{
	if (m_count != 0) {
		((cUnk0x549dfcEffectView*) g_unk0x549dfc)->m_unk0x7c->VTable0x00(4, 0, this, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4703b0
void cSmokeParticles::VTable0x0c(int p_a)
{
	sUnk0x67a318Node** slot = m_particles;

	((cUnk0x549dfcEffectView*) g_unk0x549dfc)->VTable0x124(5);
	sUnk0x67a318Node* first = *slot;
	FUN_inline_SetTexture(first->m_unk0x20.m_unk0x00, first->m_unk0x48, first->m_unk0x38, first->m_unk0x34);

	for (int i = 0; i < m_count; i++, slot++) {
		((cUnk0x549dfcEffectView*) g_unk0x549dfc)->VTable0x148(*slot);
	}

	((cUnk0x549dfcEffectView*) g_unk0x549dfc)->VTable0x124(6);
}

// FUNCTION: LEGORACERS2 0x470430
int cSmokeParticles::FUN_00470430(sVec3* p_pos, float p_life, unsigned int p_color)
{
	if (m_count == 0x100) {
		return 0;
	}

	sUnk0x67a318Node* node = g_unk0x67a318.FUN_004bd4f0();
	if (node == 0) {
		return 0;
	}

	m_particles[m_count] = node;
	m_count++;

	cRandom* random = FUN_004b99b0();
	float size = random->m_float1.FUN_0043bcb0() * 0.5f;
	node->m_unk0x1c = p_color;
	node->m_unk0x0c = p_color;
	node->m_unk0x48 = 2;
	node->m_unk0x10 = *p_pos;
	size = size + 0.5f;
	node->m_unk0x38 = size;
	node->m_unk0x3c = size;
	node->m_unk0x34 = 1.0f / 3.0f;

	sSmokeTex tex;
	tex.m_texture = m_texture;
	sSmokeUv uv0 = FUN_inline_Uv(0.0f, 1.0f);
	sSmokeUv uv1 = FUN_inline_Uv(1.0f, 0.0f);
	tex.m_uv[0] = uv0;
	tex.m_uv[1] = uv1;
	*(sSmokeTex*) &node->m_unk0x20 = tex;

	sVec3* offset = g_unk0x55449c->m_unk0x5c->FUN_0047b400(3.0f);
	sVec3 v = *offset;
	v.m_y = v.m_y + 0.01f;
	sVec3* dst = &node->m_unk0x00; // match-only
	*dst = v;

	sSmokeNodeState* state = (sSmokeNodeState*) &node->m_unk0x4c;
	if (p_life == 0.0f) {
		float r = FUN_inline_RandomFloat(&FUN_004b99b0()->m_float1);
		state->m_duration = 3.0f;
		state->m_phase = 2;
		state->m_time = r * 4.0f + 2.0f;
		return 1;
	}

	state->m_duration = p_life;
	float half = p_life * 0.5f;
	float r = FUN_inline_RandomFloat(&FUN_004b99b0()->m_float1);
	state->m_phase = 2;
	state->m_time = (r * half) + half;
	return 1;
}

// FUNCTION: LEGORACERS2 0x470630
void cSmokeParticles::FUN_00470630(sVec3* p_center)
{
	float angle = 0.0f;
	float step = (c_smokePi + c_smokePi) * 0.015625f;
	for (int i = 0x40; i != 0; i--) {
		sVec3 pos = *p_center;
		pos.m_x = sin(angle) * g_unk0x52f440 + pos.m_x;
		pos.m_z = cos(angle) * g_unk0x52f440 + pos.m_z;
		FUN_00470430(&pos, 0.0f, 0x7f7f7f7f);
		angle = step + angle;
	}
}

// FUNCTION: LEGORACERS2 0x4706d0
int cSmokeParticles::FUN_004706d0(sVec3* p_pos, float p_life, unsigned int p_color)
{
	return FUN_00470430(p_pos, p_life, p_color);
}
