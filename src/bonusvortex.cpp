#include "speedconv.h"
#include "startlights.h"
#include "maths.h"
#include "generalmobile.h"

#include "bonusvortex.h"
#include "eventnames.h"
#include "gameprogress.h"
#include "model.h"
#include "random.h"
#include "collisiongrid.h"

#include <math.h>
#include <string.h>

// Unit 0x439380 - 0x43a0d0. Static initialisers (in this order): 0x439380/0x439390 (DOUBLE_PI, 0x56c348,
// from maths.h), 0x4393a0/0x4393b0, 0x4393d0/0x4393e0, 0x439400 - 0x439520 (the colours),
// 0x439520/0x439530, 0x439550/0x439560 (the factory). 0x43a0a0 / 0x43a0b0 / 0x43a0c0 are the
// empty destructors of three function-local statics in FUN_00439bd0.

// This unit's own constants (.rdata 0x530b90 - 0x530b98; loaded, not folded). 0x530b9c (0.0625) is shared and a literal. 0x530c54 (2.6),
// 0x530c58 (1/180) and 0x530c5c (1.2) are shared with other units and are left as literals.
// GLOBAL: LEGORACERS2 0x530b98
const float c_unk0x530b98 = 1.0f;


// GLOBAL: LEGORACERS2 0x56cb70
sVortexColour cBonusVortex::VortexColourHard = sVortexColour(0xa0, 0xa0, 0xff, 0x46);
// GLOBAL: LEGORACERS2 0x56c310
sVortexColour cBonusVortex::VortexColourEasy = sVortexColour(0xa0, 0xff, 0xa0, 0x46);
// GLOBAL: LEGORACERS2 0x56c33c
sVortexColour cBonusVortex::VortexColourUndetermined = sVortexColour(0xff, 0xa0, 0xa0, 0x46);
// GLOBAL: LEGORACERS2 0x56c334
sVortexColour cBonusVortex::VortexCircleColourHard = sVortexColour(0xff, 0xff, 0x00, 0x80);
// PS2 cBonusVortex::VortexCircleColourEasy (PS2 __sinit_Bonus Vortex.cpp stores (ff, 00, ff, 80) into it).
// GLOBAL: LEGORACERS2 0x56cb20
sVortexColour cBonusVortex::VortexCircleColourEasy = sVortexColour(0xff, 0x00, 0xff, 0x80);
// GLOBAL: LEGORACERS2 0x56c344
sVortexColour cBonusVortex::VortexCircleColourUndetermined = sVortexColour(0x00, 0xff, 0xff, 0x80);

// GLOBAL: LEGORACERS2 0x56c340
float cBonusVortex::m_WhorlCircleAngle = (g_pi + g_pi) * 0.0625f;

// GLOBAL: LEGORACERS2 0x56c318
cRegisterBonusVortex RegisterBonusVortex = cRegisterBonusVortex("cBonusVortex");

// GLOBAL: LEGORACERS2 0x541b78
cObjectFactory* pRegisterBonusVortex = &RegisterBonusVortex;

// TEMP-HEADER-PAD: 5 (neo1: was 14; splitting quadprim.h out of oilslick.h and trimming occlusion.h from terrain2.h
// dropped 31 extraneous $S statics from bonusvortex.h, moving $S122 -> $S91, so +5 reaches valid $S96 between
// WhorlPoints and VortexColourEasy).
struct sBvPad { static int s0, s1, s2, s3, s4; };

// Scratch geometry of FUN_00439bd0: function-local statics there (PS2: WhorlCentreLevels, WhorlPoints,
// CirclePoints, each with its own init guard): the six points of the centre line, the six rings of
// 16 points around them, and the five cones of 7 (point, point raised) pairs. Their element types have
// empty destructors: the original registers one atexit destructor per array (0x43a0c0, 0x43a0b0,
// 0x43a0a0, each a bare ret). PS2 calls the element class Vector (Vector::Vector() in the symbols); the
// three arrays are Vector[6], Vector[6][16] and Vector[35][2] (840 bytes, as on PS2). With class Vector
// and these dimensions the keys put the statics and $S40 in the original .bss order at counter shift 0;
// [5][7][2] and struct Vector do not. Unit-local stand-in: the engine type is now Vector (maths.h) but has no
// destructor (it is a union member, terrain2.h), so the element type stays distinct (hdr2).
class cVortexVector : public Vector {
public:
	~cVortexVector() {}
};

// FUNCTION: LEGORACERS2 0x4395b0
cBonusVortex::cBonusVortex(sObjectDesc* p_desc)
	: cGeneralStatic(9, p_desc), m_unk0xb4(*(int*) ((char*) p_desc + 0xdc)), m_unk0xb8(-2), m_active(0)
{
}

// FUNCTION: LEGORACERS2 0x439670
int cBonusVortex::GetObjectSize()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x439680
void cBonusVortex::InitialiseObject()
{
	int i;
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		char nameA[] = "game data\\common\\effects\\common\\textures\\tornado\\test01.tga";
		for (i = 0; i < 16; i++) {
			nameA[53] = (char) ((i + 1) / 10) + '0';
			nameA[54] = (char) ((i + 1) % 10) + '0';
			m_funnelTex[i] = gpRenderer->LoadTexture(nameA, 0, -1, 1, 1);
		}

		char nameB[] = "game data\\common\\effects\\common\\textures\\tornado\\whisp01.tga";
		for (i = 0; i < 6; i++) {
			nameB[54] = (char) ((i + 1) / 10) + '0';
			nameB[55] = (char) ((i + 1) % 10) + '0';
			m_coneTex[i] = gpRenderer->LoadTexture(nameB, 0, -1, 1, 1);
		}
	}

	cGeneralStatic::InitialiseObject();

	int r = ((cStoryManager*) g_unk0x554484)->FUN_004112b0(this);
	int active = r != -2;
	m_unk0xb8 = r;

	unsigned int colA;
	unsigned int colB;
	switch (r) {
	case 1:
		colB = *(unsigned int*) &cBonusVortex::VortexCircleColourUndetermined;
		colA = *(unsigned int*) &cBonusVortex::VortexColourUndetermined;
		break;
	case 0:
		colA = *(unsigned int*) &cBonusVortex::VortexColourEasy;
		colB = *(unsigned int*) &cBonusVortex::VortexCircleColourEasy;
		break;
	default:
		colA = *(unsigned int*) &cBonusVortex::VortexColourHard;
		colB = *(unsigned int*) &cBonusVortex::VortexCircleColourHard;
		break;
	}

	// The same colour with alpha 0 (the outer edge of the funnel).
	unsigned int colAClear = colA;
	((sOilColour*) &colAClear)->m_a = 0;

	int ring;
	int n;
	for (ring = 0; ring < 5; ring++) {
		for (n = 0; n < 16; n++) {
			m_funnel[ring * 16 + n].m_unk0x0c = m_funnelTex[0];
			m_funnel[ring * 16 + n].m_v[0].m_uv[0].m_x = 0.0f;
			m_funnel[ring * 16 + n].m_v[1].m_uv[0].m_x = 1.0f;
			m_funnel[ring * 16 + n].m_v[2].m_uv[0].m_x = 0.0f;
			m_funnel[ring * 16 + n].m_v[3].m_uv[0].m_x = 1.0f;
			m_funnel[ring * 16 + n].m_v[0].m_uv[0].m_y = 0.0f;
			m_funnel[ring * 16 + n].m_v[1].m_uv[0].m_y = 0.0f;
			m_funnel[ring * 16 + n].m_v[2].m_uv[0].m_y = 1.0f;
			m_funnel[ring * 16 + n].m_v[3].m_uv[0].m_y = 1.0f;
			m_funnel[ring * 16 + n].m_unk0x04 = 1;
			*(unsigned int*) &m_funnel[ring * 16 + n].m_v[0].m_colour = colA;
			*(unsigned int*) &m_funnel[ring * 16 + n].m_v[1].m_colour = colA;
			*(unsigned int*) &m_funnel[ring * 16 + n].m_v[2].m_colour = colA;
			*(unsigned int*) &m_funnel[ring * 16 + n].m_v[3].m_colour = colA;
		}
	}

	// The outermost ring fades out.
	for (i = 64; i < 80; i++) {
		*(unsigned int*) &m_funnel[i].m_v[3].m_colour = colAClear;
		*(unsigned int*) &m_funnel[i].m_v[2].m_colour = colAClear;
	}

	sOilColour clear;
	unsigned char zero = (unsigned char) FloatToInt(0.0f);
	clear.m_r = clear.m_g = clear.m_b = clear.m_a = zero;

	for (ring = 0; ring < 5; ring++) {
		sOilQuad* q = &m_cone[ring * 6];
		for (i = 0; i < 6; i++, q++) {
			q->m_unk0x0c = m_coneTex[i];
			memset(&q->m_v[0].m_uv[0], 0, 8);
			q->m_v[1].m_uv[0].m_x = 1.0f;
			q->m_v[2].m_uv[0].m_x = 0.0f;
			q->m_v[3].m_uv[0].m_x = 1.0f;
			q->m_v[1].m_uv[0].m_y = 0.0f;
			q->m_v[2].m_uv[0].m_y = 1.0f;
			q->m_v[3].m_uv[0].m_y = 1.0f;
			q->m_unk0x04 = 2;
			*(unsigned int*) &q->m_v[0].m_colour = colB;
			*(unsigned int*) &q->m_v[1].m_colour = colB;
			*(unsigned int*) &q->m_v[2].m_colour = colB;
			*(unsigned int*) &q->m_v[3].m_colour = colB;
			if (i == 0) {
				q->m_v[2].m_colour = clear;
				q->m_v[0].m_colour = clear;
			}
			else if (i == 5) {
				q->m_v[3].m_colour = clear;
				q->m_v[1].m_colour = clear;
			}
		}
	}

	Vector* pos = ((cAtomPhysics*) ((char*) this + 0x58))->GetPos();
	m_pos = *pos;
	m_pos.m_y = m_pos.m_y - 3.5f;
	m_scale = c_unk0x530b98;
	m_phase = 0.0f;
	m_frame = 0;
	m_angleA = 0.0f;
	m_angleB = 0.0f;
	m_angleC = 0.0f;

	for (i = 4; i >= 0; i--) {
		cRandom* rnd = cRandom::GetRandomWrapper();
		m_whisp[i] = rnd->m_float1.GetScaledRand(g_pi + g_pi);
	}

	SwitchVisOnOff(active);
	if (active != 0) {
		m_active = 1;
	}
	else {
		m_active = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4399d0
void cBonusVortex::ShutDownObject()
{
	((cGeneralMobile*) this)->cGeneralMobile::ShutDownObject(); // the original shares 0x4bcef0 with cGeneralMobile

	int* tex = &m_coneTex[5];
	int i = 6;
	do {
		gpRenderer->UnloadTexture(*tex, 1);
		tex--;
		i--;
	} while (i != 0);

	tex = &m_funnelTex[15];
	i = 16;
	do {
		gpRenderer->UnloadTexture(*tex, 1);
		tex--;
		i--;
	} while (i != 0);
}

// FUNCTION: LEGORACERS2 0x439a20
int cBonusVortex::UpdateObject(float p_time)
{
	if (m_active) {
		m_angleB = p_time + p_time + m_angleB;
		m_angleA = p_time * 0.5f + m_angleA;
		m_angleC = p_time * 2.6f + m_angleC;
		m_phase = p_time * 60.0f + m_phase;
		if (m_phase > 1.0f) {
			m_phase = m_phase - 1.0f;
			m_frame++;
			if (m_frame >= 16) {
				m_frame = 0;
			}
		}

		int i = 4;
		float* w = &m_whisp[4];
		do {
			float sign;
			if (i & 1) {
				sign = 1.0f;
			}
			else {
				sign = -1.0f;
			}

			int k = i + 3;
			i--;
			*w = (float) k * sign * p_time + *w;
			w--;
		} while (i >= 0);
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x439b10
int cBonusVortex::PreventCollisionImpulse(sContact* p_contact)
{
	if (m_active == 1) {
		cObject* other = p_contact->m_shapeA->m_owner;
		if (this == other) {
			other = p_contact->m_shapeB->m_owner;
		}

		other->ProcessMessage(g_hitABonusVortex, this);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x439b50
void cObject::SwitchVisOnOff(int p_param)
{
	unsigned int set = (p_param == 0);
	unsigned int& flags = m_flags.FUN_inline_BitsRef(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	if (((flags >> 1) & 1) != set) {
		flags = ((set & 1) << 1) | (flags & ~2u);
	}

	if (((flags >> 3) & 1) != set) {
		flags = ((set & 1) << 3) | (flags & ~8u);
		if ((flags & 8) == 0) {
			flags |= 0x2000000;
		}
	}

	if (((flags >> 2) & 1) != set) {
		flags = ((set & 1) << 2) | (flags & ~4u);
	}
}


// FUNCTION: LEGORACERS2 0x439bd0
void cBonusVortex::Render()
{
	if (m_active && (m_pRenderObject == 0 || IsVisible())) {
		Vector centre = m_pos;

		static cVortexVector WhorlCentreLevels[6];
		static cVortexVector WhorlPoints[6][16];
		static cVortexVector CirclePoints[5 * 7][2];

		// The centre line: a spiral of six points rising with the scale.
		int i;
		for (i = 0; i < 6; i++) {
			float fi = (float) i;
			float r = (float) (i + 1) * 0.2f;
			float a = fi * 0.6f + m_angleA;
			WhorlCentreLevels[i].m_x = cosf(a) * r;
			WhorlCentreLevels[i].m_z = sinf(a) * r;
			WhorlCentreLevels[i].m_y = fi * m_scale * 0.8f;
			WhorlCentreLevels[i] += centre;
		}

		// Around each point a ring of 16 points; around the first five also a cone.
		float scale = m_scale;
		for (i = 0; i < 6; i++) {
			Vector* c = &WhorlCentreLevels[i];
			float* w = &m_whisp[i];
			float radius = scale * 1.5f;
			scale = scale * 1.2f;
			float aB = m_angleB;
			float aC = m_angleC;
			Vector* p = WhorlPoints[i];
			int n;
			for (n = 0; n < 16; n++) {
				p->m_x = cosf(aB) * radius + c->m_x;
				p->m_y = cosf(aC) * radius * 0.1f + c->m_y;
				p->m_z = sinf(aB) * radius + c->m_z;
				p++;
				aB = cBonusVortex::m_WhorlCircleAngle + aB;
				aC = aC + cBonusVortex::m_WhorlCircleAngle;
			}

			if (i != 5) {
				Vector* p = CirclePoints[i * 7];
				float r2 = radius * 1.1f + 0.2f;
				float aW = *w;
				float aY = m_angleC;
				float lift = r2 * 0.2f;
				float step = (g_pi * (1.0f / 180.0f)) * 15.0f;
				for (n = 0; n < 7; n++) {
					p->m_x = cosf(aW) * r2 * 1.1f + c->m_x;
					p->m_y = cosf(aY) * r2 * 0.1f + c->m_y;
					p->m_z = sinf(aW) * r2 * 1.1f + c->m_z;
					p++;
					*p = p[-1];
					p->m_y = lift + p->m_y;
					p++;
					aW = step + aW;
					aY = step + aY;
				}
			}
		}

		// The funnel: five bands of 16 quads between neighbouring rings.
		int r;
		for (r = 0; r < 5; r++) {
			sOilQuad* quad = &m_funnel[r * 16];
			for (int j = 0; j < 16; j++, quad++) {
				int next = j + 1;
				if (next >= 16) {
					next = 0;
				}
				quad->m_v[0].m_pos = WhorlPoints[r][j];
				quad->m_v[2].m_pos = WhorlPoints[r + 1][j];
				quad->m_v[1].m_pos = WhorlPoints[r][next];
				quad->m_v[3].m_pos = WhorlPoints[r + 1][next];
				quad->m_unk0x0c = m_funnelTex[(m_frame + r) % 16];
				cRenderer* renderer = gpRenderer;
				renderer->m_caches[0]->Add(3, 0, quad, 100);
			}
		}

		// The whisps: five cones of six quads.
		for (r = 0; r < 5; r++) {
			Vector* p = CirclePoints[r * 7];
			sOilQuad* quad = &m_cone[r * 6];
			for (int j = 0; j < 6; j++) {
				quad->m_v[0].m_pos = p[0];
				quad->m_v[1].m_pos = p[2];
				quad->m_v[2].m_pos = p[1];
				quad->m_v[3].m_pos = p[3];
				cRenderer* renderer = gpRenderer;
				renderer->m_caches[0]->Add(3, 0, quad, 100);
				quad++;
				p += 2;
			}
		}
	}
}

// Shared pool constant 0x530b9c (0.0625f; tbweapon.cpp loads it), not annotated.
extern const float g_u23_0x530b9c;
const float g_u23_0x530b9c = 0.0625f;
