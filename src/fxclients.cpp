// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x532d3c
static const float c_fxPi = 3.1415927f;
#define LR2_UNIT_PI c_fxPi

#include "speedconv.h"
#include "fxclients.h"
#include "mathmacros.h"

#include "engineconsts.h"
#include "maths.h"

#include "profile.h"
#include "random.h"

#include <math.h>
#include "objflags.h"


// A float rounded with the FPU's current mode (hand-written fistp, which gives the callers an
// ebp frame).
inline int FUN_inline_FxFloatToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// The next value of a cRandomFloat generator, in [1, 2).
inline float FUN_inline_FxNextFloat(cRandomFloat* p_rf)
{
	p_rf->m_seed = p_rf->m_seed * p_rf->m_mul + p_rf->m_add;
	unsigned int bits = (p_rf->m_seed & p_rf->m_mask) | *(unsigned int*) &p_rf->m_scale;
	return *(float*) &bits;
}

// A random value scaled by p_scale, 0 while the generator is disabled.
inline float FUN_inline_FxRandScaled(float p_scale)
{
	cRandom* r = GetRandomWrapper();
	if (r->m_unk0x48 == 0) {
		return 0.0f;
	}

	return r->m_float0.rand() * p_scale;
}

// The same with the generator as an argument (the getter call then comes before the scale).
inline float FUN_inline_FxRandScaled2(float p_scale, cRandom* p_rnd)
{
	if (p_rnd->m_unk0x48 == 0) {
		return 0.0f;
	}

	return p_rnd->m_float0.rand() * p_scale;
}

// Own-unit constants.
// GLOBAL: LEGORACERS2 0x532d54
const float c_fxSixtieth = 1.0f / 60.0f;

// The camera at gpCurrentCamera as far as the sprites need it.
struct sFxCamera {
	char m_unk0x00[0x58];
	cFxHostPart pParticles; // 0x58
	char m_unk0x5c[0x1cc - 0x5c];
	int m_unk0x1cc;     // 0x1cc
};

// Compiler-generated: the maths.h 2 pi initialiser pair (0x471160 thunk, 0x471170).

// FUNCTION: LEGORACERS2 0x471180
void cExplosionFireball::Initialise()
{
	m_node = 0;
}

// FUNCTION: LEGORACERS2 0x471190
void cExplosionFireball::Reinitialise()
{
	g_unk0x67a318.FreeParticle(m_node);
	m_node = 0;
}

// FUNCTION: LEGORACERS2 0x4711b0
int cExplosionFireball::Update()
{
	sFxTex tex;
	tex.m_tex = 0;
	cParticle* node = m_node;
	if (node == 0) {
		return 0;
	}

	m_age++;
	if (m_age == m_life) {
		g_unk0x67a318.FreeParticle(node);
		m_node = 0;
		return 0;
	}

	m_phase += m_step;
	if (m_phase >= m_limit) {
		m_phase -= m_limit;
	}

	tex.m_tex = m_tex;
	tex.m_u0 = (float) ((m_phase >> 16) & 3) * 0.25f;
	tex.m_v0 = 1.0f - (float) (m_phase >> 18) * 0.25f;
	tex.m_u1 = tex.m_u0 + 0.25f;
	tex.m_v1 = tex.m_v0 - 0.25f;
	*(sFxTex*) &node->m_unk0x20 = tex;
	return 1;
}

// FUNCTION: LEGORACERS2 0x471280
void cExplosionFireball::Render()
{
	if (m_node != 0) {
		int key = ((cRenderer*) gpRenderer)->FUN_004bdf00(&m_pos);
		((cRenderer*) gpRenderer)->m_unk0x7c->VTable0x00(2, 0, (cRenderGroup*) m_node, key);
	}
}

// FUNCTION: LEGORACERS2 0x4712c0
void cExplosionFireball::Initiate(Vector* p_pos, float p_speed, int p_frames, int p_tex)
{
	m_age = 0;
	m_pos = *p_pos;
	int life = FUN_inline_FxFloatToInt(((p_speed * (float) p_frames) * 0.001f) * (int) g_unk0x579140);
	m_phase = 0;
	m_life = life;
	int step;
	if (p_speed > 0.0f) {
		step = FUN_inline_FxFloatToInt((g_unk0x579114 / p_speed) * 65536.0f);
	} else {
		step = 0;
	}

	m_step = step;
	m_limit = p_frames << 16;
	m_tex = p_tex;
	m_node = g_unk0x67a318.GetParticle();
	if (m_node != 0) {
		m_node->m_unk0x34 = 2.0f;
		cParticle* node = m_node;
		node->m_unk0x38 = 5.0f;
		node->m_unk0x3c = 5.0f;
		float white = 255.0f;
		int c = FUN_inline_FxFloatToInt(white);
		unsigned char col[4];
		col[3] = (unsigned char) c;
		col[0] = (unsigned char) c;
		col[1] = (unsigned char) c;
		col[2] = (unsigned char) c;
		m_node->m_unk0x1c = *(int*) col;
		m_node->m_unk0x10 = *(Vector*) &m_pos;
		sVec2 b(1.0f, 0.0f);
		sVec2 a(0.0f, 1.0f);
		sFxTex tex;
		tex.m_tex = -1;
		*(sVec2*) &tex.m_u0 = a;
		*(sVec2*) &tex.m_u1 = b;
		*(sFxTex*) &m_node->m_unk0x20 = tex;
		m_node->m_unk0x48 = 4;
		sFxVec3 zero(0.0f, 0.0f, 0.0f);
		m_node->m_unk0x00 = *(Vector*) &zero;
		*(float*) &m_node->m_unk0x44 = -0.005f;
		Update();
	}
}

// FUNCTION: LEGORACERS2 0x471450
void cExplosionHotFragments::Initialise()
{
	cParticle** node = m_nodes;
	for (int i = 0; i < m_count; i++, node++) {
		*node = 0;
	}

	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x471480
void cExplosionHotFragments::Reinitialise()
{
	cParticle** node = m_nodes;
	for (int i = 0; i < m_count; i++, node++) {
		g_unk0x67a318.FreeParticle(*node);
		*node = 0;
	}

	m_count = 0;
}

struct sFxVec : Vector {
	sFxVec(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// FUNCTION: LEGORACERS2 0x4714d0
int cExplosionHotFragments::Update()
{
	m_time = m_time + 1.0f;
	if (m_time >= m_duration) {
		cParticle** freeNode = m_nodes;
		for (int j = 0; j < m_count; j++, freeNode++) {
			g_unk0x67a318.FreeParticle(*freeNode);
			*freeNode = 0;
		}

		m_count = 0;
		return 0;
	}

	cParticle** node = m_nodes;
	for (int i = 0; i < m_count; i++, node++) {
		(*node)->m_unk0x10 += (*node)->m_unk0x00;
		(*node)->m_unk0x00 *= 0.99f;
		(*node)->m_unk0x00 -= sFxVec(0.0f, 0.0005f, 0.0f);
	}

	m_phase = m_phaseStep + m_phase;
	return 1;
}

// Length of (x, a, b): the second and third components are double parameters (they stay on the FPU stack).
static inline float FUN_inline_FxLen3(float p_x, double p_a, double p_b)
{
	return (float) sqrt(p_x * p_x + (p_a * p_a + p_b * p_b));
}

// FUNCTION: LEGORACERS2 0x4715d0
void cExplosionHotFragments::Render()
{
	if (m_count > 0) {
		const Vector& pos = m_pos;
		Vector delta = pos;
		cParticle* node = m_nodes[0];
		delta -= node->m_unk0x10;
		float size = __max(node->m_unk0x38, node->m_unk0x3c);
		float radius = -(FUN_inline_FxLen3(delta.m_x, delta.m_z, delta.m_y) + size);
		sCameraFrustum* frustum = &gpCurrentCamera->m_unk0x270[0]; // world space
		for (Vector* normal = frustum->m_normals; normal < frustum->m_normalsEnd; normal++) {
			Vector* point = normal + 6;
			float dist = (pos.m_x - point->m_x) * normal->m_x;
			dist += (pos.m_y - point->m_y) * normal->m_y;
			dist += (pos.m_z - point->m_z) * normal->m_z;
			if (dist <= radius) {
				return;
			}
		}

		int key = ((cRenderer*) gpRenderer)->FUN_004bdf00(&m_pos);
		((cRenderer*) gpRenderer)->m_unk0x7c->VTable0x00(4, 0, (cRenderGroup*) this, key);
	}
}

// A D3DCOLOR seen as its bytes (blue first in memory).
struct sFxColour {
	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
};

// FUNCTION: LEGORACERS2 0x4716e0
void cExplosionHotFragments::RenderDirectly(int p_a)
{
	sFxColour colours[16];
	float half = m_duration * 0.25f;
	float phase = m_phase;
	float pulse;
	float glow;
	float scale;
	float fade;
	if (half > m_time) {
		pulse = m_time / half;
		scale = 1.0f;
		fade = 1.0f - pulse;
	}
	else {
		float holdEnd = m_duration * 0.65f;
		if (holdEnd > m_time) {
			fade = 0.0f;
			pulse = 1.0f;
		}
		else {
			scale = 0.0f;
			fade = (m_time - holdEnd) / (m_duration * 0.35f);
			pulse = 1.0f - fade;
		}
	}

	glow = fade * scale;
	for (int i = 0; i < 16; i++) {
		float wave = (float) sin(phase);
		*(int*) &colours[i] = m_color;
		float level = ((((0.5f * wave) + 0.5f) * pulse) + glow) * 255.0f;
		unsigned int scale8 = FUN_inline_FxFloatToInt(level);
		if (scale8 & 0x80000000) {
			scale8 = 0;
		}
		else if (scale8 > 0xff) {
			scale8 = 0xff;
		}

		colours[i].m_r = (unsigned char) (colours[i].m_r * scale8 >> 8);
		colours[i].m_g = (unsigned char) (colours[i].m_g * scale8 >> 8);
		colours[i].m_b = (unsigned char) (colours[i].m_b * scale8 >> 8);
		colours[i].m_a = (unsigned char) (colours[i].m_a * scale8 >> 8);
		phase = (c_fxPi + c_fxPi) * 0.0625f + phase;
	}

	((cRenderer*) gpRenderer)->VTable0x124(5);
	cParticle** node = m_nodes;
	float sb = (*node)->m_unk0x38;
	float sc = (*node)->m_unk0x34;
	((cRenderer*) gpRenderer)->VTable0x144(*(int*) &(*node)->m_unk0x20, (*node)->m_unk0x48, sb, sc);
	for (int idx = 0; idx < m_count; idx++) {
		sFxColour colour = colours[idx & 0xf];
		m_nodes[idx]->m_unk0x1c = *(unsigned int*) &colour;
		((cRenderer*) gpRenderer)->VTable0x148(m_nodes[idx]);
	}

	((cRenderer*) gpRenderer)->VTable0x124(6);
}

// The texture block of a pool node built as one temporary: the handle and two corners.
// SIZE 0x14
struct sFxNodeTex {
	sFxNodeTex(int p_tex, const sVec2& p_uv0, const sVec2& p_uv1) : m_tex(p_tex)
	{
		m_uv0 = p_uv0;
		m_uv1 = p_uv1;
	}

	int m_tex;   // 0x00
	sVec2 m_uv0; // 0x04
	sVec2 m_uv1; // 0x0c
};

inline void FUN_inline_FxAdd(Vector& p_v, float p_x, float p_y, float p_z)
{
	p_v.m_x += p_x;
	p_v.m_y += p_y;
	p_v.m_z += p_z;
}

// A random value in [0, p_scale).
inline float FUN_inline_FxRand(float p_scale, cRandom* p_rnd)
{
	return (p_rnd->m_float1.FUN_inline_Next() - 1.0f) * p_scale;
}

static inline void FUN_inline_FxRandVec(Vector& p_v, float p_scale)
{
	cRandom* rnd = GetRandomWrapper();
	cRandom* r0 = GetRandomWrapper();
	float y = r0->m_float1.rand() * p_scale;
	cRandom* r1 = GetRandomWrapper();
	float x = r1->m_float1.rand() * p_scale;
	p_v.FUN_inline_Set(x, y, rnd->m_float1.rand() * p_scale);
}

// FUNCTION: LEGORACERS2 0x4718d0
void cExplosionHotFragments::Initiate(Vector* p_pos, float p_a, float p_b, int p_tex, int p_d, int p_e, float p_f)
{
	float speed = p_a * 0.2f;
	p_f = p_f * 0.25f;
	m_pos = *p_pos;
	m_duration = p_b;
	m_color = p_e;
	((unsigned char*) &m_color)[3] = 0xff;
	*(int*) &m_time = 0;
	*(int*) &m_phase = 0;
	m_phaseStep = FCAST((c_fxPi * 4.0f) * g_unk0x5790d0); // match-only DOUBLE-PAREN: macro guess
	int detail = ((cRenderer*) gpRenderer)->m_unk0x4d0;
	if (detail < 8) {
		p_d = FUN_inline_FxFloatToInt((1.0f - (float) (8 - detail) * 0.09f) * (float) p_d);
	}

	if (p_d > 1000) {
		p_d = 1000;
	}

	float c;
	float t1;
	int i;
	for (i = 0; i < p_d; i++) {
		m_nodes[i] = g_unk0x67a318.GetParticle();
		if (m_nodes[i] == 0) {
			break;
		}

		Vector vel;
		FUN_inline_FxRandVec(vel, speed);
		m_nodes[i]->FUN_inline_SetSize(p_f, p_f);
		m_nodes[i]->m_unk0x34 = 0.05f;
		m_nodes[i]->m_unk0x10 = m_pos;
		*(sFxNodeTex*) &m_nodes[i]->m_unk0x20 = sFxNodeTex(p_tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
		m_nodes[i]->m_unk0x48 = 4;
		t1 = FUN_inline_FxRand(c_fxPi + c_fxPi, GetRandomWrapper());
		// match-only: a chain of copies of t1 (fe1 IL copy edit 91.63 -> 94.09; b353 ilsolve copy x2 94.09 -> 95.07).
		// Probably the parameter copies of an inline helper the original used for the angle; the helpers tried
		// (sphere direction, random angle) do not reproduce it.
		float angle = (c = t1);
		float c2 = angle;
		float t2 = FUN_inline_FxRand(c_fxPi + c_fxPi, GetRandomWrapper());
		float s2 = (float) sin(t2);
		Vector dir;
		dir.m_x = (float) sin(c2) * s2 * p_a;
		dir.m_y = -((float) cos(t2) * p_a);
		dir.m_z = (float) cos(c2) * s2 * p_a;
		dir += vel;
		m_nodes[i]->m_unk0x00 = dir;
	}

	m_count = i;
	Update();
}

// FUNCTION: LEGORACERS2 0x473b80
cExplosionBlastRing::cExplosionBlastRing()
{
}

// FUNCTION: LEGORACERS2 0x471b80
void cExplosionBlastRing::Initialise()
{
	for (int i = 0; i < 24; i++) {
		sFxTrailQuad* quad = &m_quads[i];
		quad->m_tex = -1;
		quad->m_v[0].m_u = 0.0f;
		quad->m_v[1].m_u = 1.0f;
		quad->m_v[2].m_u = 0.0f;
		quad->m_v[3].m_u = 1.0f;
		quad->m_v[0].m_v = 0.0f;
		quad->m_v[1].m_v = 0.0f;
		quad->m_v[2].m_v = 1.0f;
		quad->m_v[3].m_v = 1.0f;
		quad->m_unk0x04 = 4;
	}
}

// FUNCTION: LEGORACERS2 0x471bc0
int cExplosionBlastRing::Update()
{
	m_unk0xa94 = m_unk0xaa0 + m_unk0xa94;
	m_unk0xaac += m_unk0xab0;
	m_unk0xaa4 = m_unk0xaa8 + m_unk0xaa4;
	if (m_unk0xaac >= m_unk0xab4) {
		m_unk0xaac -= m_unk0xab4;
	}

	if (m_unk0xa94 >= m_unk0xa98) {
		return 0;
	}

	return 1;
}

// The ring centre: the 12 bytes after the 24 quads (0xa88), written by 0x471f40.
#define FX_TRAIL_POS (*(Vector*) ((char*) this + 0xa88))

// FUNCTION: LEGORACERS2 0x471c30
void cExplosionBlastRing::Render()
{
	Vector points[50];
	float angleStep = (c_fxPi + c_fxPi) * 0.041666668f;
	float total = m_unk0xa9c + m_unk0xa94;
	Vector* vertex = points;
	int tex = ((int*) m_unk0xab8)[m_unk0xaac >> 16];
	float half = m_unk0xa98 * 0.5f;
	if (m_unk0xac4 != 0) {
		FX_TRAIL_POS = *m_unk0xac4;
	}

	// 25 inner / outer point pairs round the ring. The offsets are whole vectors (z rounded to ang float
	// before the add; the 0.0 y term is what leaves the original'sinA y self-copy).
	float angle = 0.0f;
	for (int n = 25; n != 0; n--) {
		double ang = angle;
		float sinA = (float) sin(ang);
		*vertex = FX_TRAIL_POS;
		float cosA = (float) cos(ang);
		*vertex += sFxVec(sinA * m_unk0xa94, 0.0f, cosA * m_unk0xa94);
		vertex++;
		*vertex = FX_TRAIL_POS;
		*vertex += sFxVec(sinA * total, 0.0f, cosA * total);
		vertex++;
		angle = angleStep + ang;
	}

	float fade;
	if (m_unk0xa94 < half) {
		fade = 1.0f;
	}
	else {
		fade = 1.0f - (m_unk0xa94 - half) / half;
	}

	fade = fade * 255.0f;
	unsigned char col1[4];
	unsigned char col2[4];
	*(unsigned int*) col1 = m_unk0xabc;
	*(unsigned int*) col2 = m_unk0xac0;
	const float& fadeRef = fade; // match-only: keeps fade in its own slot, copied to the helper'sinA argument (S18)
	unsigned int scale8 = FUN_inline_FxFloatToInt(fadeRef);
	if ((scale8 & 0x80000000) != 0) {
		scale8 = 0;
	}
	else if (scale8 > 0xff) {
		scale8 = 0xff;
	}

	col1[2] = (unsigned char) (col1[2] * scale8 >> 8);
	col1[1] = (unsigned char) (col1[1] * scale8 >> 8);
	col1[0] = (unsigned char) (col1[0] * scale8 >> 8);
	col1[3] = (unsigned char) (col1[3] * scale8 >> 8);
	scale8 = FUN_inline_FxFloatToInt(fadeRef);
	if ((scale8 & 0x80000000) != 0) {
		scale8 = 0;
	}
	else if (scale8 > 0xff) {
		scale8 = 0xff;
	}

	col2[2] = (unsigned char) (col2[2] * scale8 >> 8);
	col2[1] = (unsigned char) (col2[1] * scale8 >> 8);
	col2[0] = (unsigned char) (col2[0] * scale8 >> 8);
	col2[3] = (unsigned char) (col2[3] * scale8 >> 8);
	sFxTrailQuad* quad = m_quads;
	Vector* pair = points;
	for (int i = 24; i != 0; i--, pair += 2, quad++) {
		quad->m_v[0].m_pos = pair[1];
		quad->m_v[1].m_pos = pair[3];
		quad->m_v[2].m_pos = pair[0];
		quad->m_v[3].m_pos = pair[2];
		quad->m_tex = tex;
		for (unsigned int j = 0; (int) j < 4; j++) {
			quad->m_v[j].m_colour = *(unsigned int*) ((j & 2) ? col1 : col2);
		}

		int key = ((cRenderer*) gpRenderer)->FUN_004bdf00(&quad->m_v[0].m_pos);
		((cRenderer*) gpRenderer)->m_unk0x7c->VTable0x00(3, 0, (cRenderGroup*) quad, key);
	}
}

// The zero colour as a packed value: one by-value temporary per use (the orig builds it twice, in p_a's slot).
static inline unsigned int FUN_inline_FxZeroColor()
{
	sColor c(0, 0, 0, 0);
	return *(unsigned int*) &c;
}

// FUNCTION: LEGORACERS2 0x471f40
void cExplosionBlastRing::Initiate(Vector* p_pos, float p_a, float p_b, float p_c, float p_d, float p_e, int p_f, int p_g,
							unsigned int p_col1, unsigned int p_col2, Vector* p_follow)
{
	m_unk0xac4 = p_follow;
	if (p_follow == 0) {
		p_follow = p_pos;
	}

	*(Vector*) ((char*) this + 0xa88) = *p_follow;
	m_unk0xaa4 = 0;
	*(int*) &m_unk0xa98 = *(int*) &p_a;
	*(int*) &m_unk0xa9c = *(int*) &p_b;
	m_unk0xaac = 0;
	m_unk0xaa0 = p_a / p_c;
	m_unk0xaa8 = p_d;
	m_unk0xa94 = p_b * 0.1f;
	int step;
	if (p_e > 0.0f) {
		step = FUN_inline_FxFloatToInt((g_unk0x579114 / p_e) * 65536.0f);
	} else {
		step = 0;
	}

	m_unk0xab0 = step;
	m_unk0xab4 = p_f << 16;
	m_unk0xab8 = p_g;
	if (p_col1 == FUN_inline_FxZeroColor() && p_col2 == FUN_inline_FxZeroColor()) {
		cRandomFloat* rf = &GetRandomWrapper()->m_float1;
		int n = FUN_inline_FxFloatToInt((FUN_inline_FxNextFloat(rf) - 1.0f) * 4.0f);
		switch (n) {
		case 0:
			m_unk0xabc = 0xffff0000;
			m_unk0xac0 = 0xffffff00;
			break;
		case 1:
			m_unk0xabc = 0xff00ff00;
			m_unk0xac0 = 0xffffff00;
			break;
		case 2:
			m_unk0xabc = 0xff0000ff;
			m_unk0xac0 = 0xffff00ff;
			break;
		default:
			m_unk0xabc = 0xff0000ff;
			m_unk0xac0 = 0xffffff00;
			break;
		}
	}
	else {
		m_unk0xabc = p_col1;
		m_unk0xac0 = p_col2;
	}
	Update();
}
// FUNCTION: LEGORACERS2 0x472110
void cExplosionSmokingDebris::Initialise()
{
	for (int i = 0; i < 110; i++) {
		m_nodes[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x472120
void cExplosionSmokingDebris::Reinitialise()
{
	for (int i = 0; i < 110; i++) {
		g_unk0x67a318.FreeParticle(m_nodes[i]);
		m_nodes[i] = 0;
	}

	unsigned int* flags = &m_host->m_flags;
	if ((*flags & 1) != 1) {
		*flags = (*flags & 0xfffffffe) ^ 1;
	}

	m_host->InitialiseObject();
	cBoulderObject* host = m_host;
	host->m_unk0x180 = 0;
	host->m_unk0x184 = 0;
	flags = &m_host->m_flags;
	*flags = *flags | 0x400000;
	ToggleDebrisObject(0);
}

// The cMobilePhysics part at 0x58 of the host.
static inline cFxHostPart* HostPart(cBoulderObject* p_host)
{
	return (cFxHostPart*) ((char*) p_host + 0x58);
}

// FUNCTION: LEGORACERS2 0x4721b0
int cExplosionSmokingDebris::Update()
{
	float a;
	float b;
	if (m_host->m_unk0x180 == 0) {
		if (m_unk0x1dc != 0) {
			Vector pos = *HostPart(m_host)->VTable0x14();
			a = pos.m_x - m_unk0x1e8.m_x;
			b = pos.m_y - m_unk0x1e8.m_y;
			float dz = pos.m_z - m_unk0x1e8.m_z;
			if (a * a + b * b + dz * dz > 0.25f) {
				GetNewParticle();
				m_unk0x1e8 = *m_host->FUN_inline_GetPos();
			}
		}
		else {
			m_unk0x1d0 = g_unk0x579114 + m_unk0x1d0;
			if (m_unk0x1c8 < m_unk0x1d0) {
				do {
					GetNewParticle();
					m_unk0x1c8 = m_unk0x1cc + m_unk0x1c8;
				} while (m_unk0x1c8 < m_unk0x1d0);
			}
		}
	}

	a = m_unk0x1c0 + 1.0f;
	m_unk0x1c0 = a;
	if (a >= m_unk0x1c4) {
		cParticle** freeNode = m_nodes;
		for (int remaining = 110; remaining != 0; remaining--, freeNode++) {
			if (*freeNode != 0) {
				g_unk0x67a318.FreeParticle(*freeNode);
				*freeNode = 0;
			}
		}

		ToggleDebrisObject(0);
		return 0;
	}

	b = m_unk0x1c4 - 60.0f;
	if (a > b) {
		*(float*) &m_host->m_unk0x184 = (a - b) * 0.016666668f;
	}

	cParticle** np = m_nodes;
	for (int n = 110; n != 0; n--, np++) {
		cParticle* node = *np;
		if (node != 0) {
			node->m_unk0x4c++;
			int count = node->m_unk0x4c;
			if (count >= 0x1e) {
				g_unk0x67a318.FreeParticle(*np);
				*np = 0;
			}
			else {
				if (m_unk0x1dc == 0) {
					node->m_unk0x10 += node->m_unk0x00;
					node->m_unk0x00.m_y = node->m_unk0x00.m_y - 0.001f;
				}
				else {
					node->m_unk0x54 = (*(int*) &node->m_unk0x58[0] + node->m_unk0x54) & m_unk0x1e0;
				}

				int ramp;
				int life = node->m_unk0x4c;
				if (life < 3) {
					ramp = (life * 0x5500) >> 8;
				}
				else if (life < 0xf) {
					ramp = 0x100;
				}
				else {
					ramp = 0x100 - (((life - 0xf) * 0x1100) >> 8);
				}

				unsigned int colour = *(unsigned int*) &m_unk0x1d4;
				unsigned int level = (*(int*) &node->m_unk0x50 * ramp) >> 8;
				unsigned char* b = (unsigned char*) &colour;
				b[2] = (unsigned char) (b[2] * level >> 8);
				b[1] = (unsigned char) (b[1] * level >> 8);
				b[0] = (unsigned char) (b[0] * level >> 8);
				b[3] = (unsigned char) (b[3] * level >> 8);
				node->m_unk0x1c = colour;
			}
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x472490
void cExplosionSmokingDebris::Render()
{
	int key = ((cRenderer*) gpRenderer)->FUN_004bdf00(m_host->FUN_inline_GetPos());
	((cRenderer*) gpRenderer)->m_unk0x7c->VTable0x00(4, 0, (cRenderGroup*) this, key);
}

// FUNCTION: LEGORACERS2 0x4724d0
void cExplosionSmokingDebris::RenderDirectly(int p_a)
{
	((cRenderer*) gpRenderer)->VTable0x124(5);
	int i = 0;
	cParticle** node = m_nodes;
	while (i < 110) {
		if (*node != 0) {
			cParticle* first = *node;
			float b = first->m_unk0x38;
			float c = first->m_unk0x34;
			((cRenderer*) gpRenderer)->VTable0x144(m_unk0x1e4, first->m_unk0x48, b, c);
			break;
		}

		i++;
		node++;
	}

	if (m_unk0x1dc == 0) {
		if (i < 110) {
			int left = 110 - i;
			do {
				if (*node != 0) {
					((cRenderer*) gpRenderer)->VTable0x148(*node);
				}

				node++;
				left--;
			} while (left != 0);
		}
	} else if (i < 110) {
		int left = 110 - i;
		do {
			if (*node != 0) {
				SetupParticleTexture(*node);
				((cRenderer*) gpRenderer)->VTable0x148(*node);
			}

			node++;
			left--;
		} while (left != 0);
	}

	((cRenderer*) gpRenderer)->VTable0x124(6);
}

// FUNCTION: LEGORACERS2 0x4725a0
void cExplosionSmokingDebris::Shutdown()
{
	for (int i = 0; i < 110; i++) {
		g_unk0x67a318.FreeParticle(m_nodes[i]);
		m_nodes[i] = 0;
	}
}

// The cMobilePhysics of a hosted effect's object (at +0x58; no null test in the original).
inline cMobilePhysics* FUN_inline_FxBody(cBoulderObject* p_host)
{
	return (cMobilePhysics*) ((char*) p_host + 0x58);
}

// Sets the body's momentum from a velocity (momentum = velocity * mass), then derives the velocities.
// match-only: the original CALLS the vector `*=` 0x43d1d0 here (a nested inline share cut, I2: about 13 more
// inline sites after this one would give it; inlprobe: share 83..94 IL). A body defined under inline_depth(0)
// is itself inlined but its own call sites stay calls (I4).
#pragma inline_depth(0)
inline void FUN_inline_FxSetVelocity(cMobilePhysics* p_body, const Vector& p_vel)
{
	p_body->m_unk0xa8 = p_vel;
	p_body->m_unk0xa8 *= p_body->m_unk0x120;
	p_body->UpdateVelAndw();
}
#pragma inline_depth()

// Sets the body's angular momentum from an angular velocity given in world space.
inline void FUN_inline_FxSetSpin(cMobilePhysics* p_body, const Vector& p_spin)
{
	p_body->m_unk0xb4 = p_spin;
	Matrix inverse;
	inverse.Invert(p_body->m_unk0xd8);
	p_body->m_unk0xb4.FUN_004a4e00(inverse);
	p_body->UpdateVelAndw();
}

// A random offset: x and y drawn by the caller, z drawn last from a generator fetched before both (as the last
// argument the getter call comes first; the original's order: getter, draw y, draw x, draw z).
inline sFxVec FUN_inline_FxRandOff(float p_x, float p_y, cRandom* p_rnd, float p_mul, float p_sub)
{
	return sFxVec(p_x, p_y, p_rnd->m_float1.rand() * p_mul - p_sub);
}

// Float sine / cosine: the original multiplies the fresh fsin / fcos result in place (matching_rules X19).
static inline float TrigSin(float p_x)
{
	return (float) sin(p_x);
}

static inline float TrigCos(float p_x)
{
	return (float) cos(p_x);
}

// FUNCTION: LEGORACERS2 0x4725d0
void cExplosionSmokingDebris::Initiate(Vector* p_pos, cModel* p_model, float p_b, int p_c, int p_tex, float p_d, float p_e)
{
	float scale = p_d * 0.2f;
	m_unk0x1d8 = 0;
	int rate;
	if (p_b > 0.0f) {
		p_b = (g_unk0x579114 / p_b) * 65536.0f;
		rate = FUN_inline_FxFloatToInt(p_b);
	}
	else {
		rate = 0;
	}

	m_unk0x1dc = rate;
	m_unk0x1e0 = (p_c << 16) - 1;
	m_unk0x1e4 = p_tex;
	m_unk0x1c0 = 0.0f;
	*(int*) &m_unk0x1c8 = 0;
	*(int*) &m_unk0x1d0 = 0;
	if (rate != 0) {
		m_unk0x1cc = 50.0f;
		*(unsigned int*) &m_unk0x1d4 = 0xffffffff;
		m_unk0x1c4 = (float) (int) g_unk0x579140 * 20.0f;
		m_sound->VTable0x34();
	}
	else {
		m_unk0x1cc = 10.0f;
		*(unsigned int*) &m_unk0x1d4 = 0xffff8000;
		m_unk0x1c4 = (float) (int) g_unk0x579140 * 10.0f;
	}

	float a = FUN_inline_FxRandScaled2(c_fxPi + c_fxPi, GetRandomWrapper());
	float pitch = FUN_inline_FxRandScaled(p_e) + c_fxPi;
	sFxVec rnd(FUN_inline_FxRandScaled(scale), FUN_inline_FxRandScaled(scale), FUN_inline_FxRandScaled(scale));
	// The original keeps TrigSin(pitch) on the FPU stack (extended precision, never rounded to a float) and
	// rounds each direction component to a float before adding the random offset (rt9: storing TrigSin(pitch)
	// in a float local moved a demo AI racer's collision by 1 ulp at frame 34026).
	Vector dir;
	dir.m_x = (float) (TrigSin(a) * TrigSin(pitch)) * p_d;
	dir.m_y = -(TrigCos(pitch) * p_d);
	dir.m_z = (float) (TrigCos(a) * TrigSin(pitch)) * p_d;
	dir.m_x = rnd.m_x + dir.m_x;
	dir.m_y = rnd.m_y + dir.m_y;
	dir.m_z = rnd.m_z + dir.m_z;
	FUN_inline_FxSetVelocity(FUN_inline_FxBody(m_host), dir);
	a = FUN_inline_FxRandScaled(10.0f);
	float spinY = FUN_inline_FxRandScaled(10.0f);
	float spinX = FUN_inline_FxRandScaled(10.0f);
	dir.FUN_inline_Set(spinX, spinY, a);
	FUN_inline_FxSetSpin(FUN_inline_FxBody(m_host), dir);
	FUN_inline_FxBody(m_host)->SetPos(p_pos);
	m_host->m_unk0x48->m_unk0x08 = p_model;
	float radius = m_host->m_unk0x48->m_unk0x08->m_radius;
	m_host->cObject::m_unk0x50 = radius;
	ToggleDebrisObject(1);
	for (int i = 0; i < 110; i++) {
		m_nodes[i] = 0;
	}

	m_unk0x1e8 = *p_pos;
	Update();
}

// FUNCTION: LEGORACERS2 0x472900
cParticle* cExplosionSmokingDebris::GetNewParticle()
{
	int i;
	for (i = 0; i < 110; i++) {
		if (m_nodes[i] == 0) {
			break;
		}
	}

	if (i == 110) {
		return 0;
	}

	cParticle* node = g_unk0x67a318.GetParticle();
	if (node == 0) {
		return 0;
	}

	m_nodes[i] = node;
	Vector off;
	cRandom* rnd;
	if (m_unk0x1dc != 0) {
		off = FUN_inline_FxRandOff((rnd = GetRandomWrapper())->m_float1.rand() * 0.8f - 0.4f,
								   (rnd = GetRandomWrapper())->m_float1.rand() * 0.8f - 0.4f, GetRandomWrapper(), 0.8f, 0.4f);
		node->m_unk0x38 = 1.0f;
		node->m_unk0x3c = 1.0f;
	}
	else {
		off = FUN_inline_FxRandOff((rnd = GetRandomWrapper())->m_float1.rand() * 0.6f - 0.3f,
								   (rnd = GetRandomWrapper())->m_float1.rand() * 0.6f - 0.3f, GetRandomWrapper(), 0.6f, 0.3f);
		node->m_unk0x38 = 0.25f;
		node->m_unk0x3c = 0.25f;
	}

	off += *m_host->FUN_inline_GetPos();
	node->m_unk0x1c = *(unsigned int*) &sColor(0, 0, 0, 0);
	node->m_unk0x10 = off;
	node->m_unk0x34 = 0.5f;
	node->m_unk0x48 = 4;
	cRandomFloat* rf = &GetRandomWrapper()->m_float1;
	float random = FUN_inline_FxNextFloat(rf);
	node->m_unk0x00 = sFxVec(0.0f, -((random - 1.0f) * 0.03f), 0.0f);
	node->m_unk0x4c = 0;
	*(int*) &node->m_unk0x50 = FUN_inline_FxFloatToInt((FUN_inline_FxNextFloat(&GetRandomWrapper()->m_float1) - 1.0f) * 127.0f + 128.0f);
	node->m_unk0x54 = 0;
	*(int*) &node->m_unk0x58[0] = m_unk0x1dc;
	SetupParticleTexture(node);
	return node;
}

// FUNCTION: LEGORACERS2 0x472b70
void cExplosionSmokingDebris::SetupParticleTexture(cParticle* p_node)
{
	sFxTex tex;
	if (m_unk0x1dc != 0) {
		tex.m_tex = m_unk0x1e4;
		int packed = *(int*) ((char*) &p_node->m_unk0x4c + 8);
		tex.m_u0 = (float) ((packed >> 16) & 3) * 0.25f;
		tex.m_v0 = 1.0f - (float) (packed >> 18) * 0.5f;
		tex.m_u1 = tex.m_u0 + 0.25f;
		tex.m_v1 = tex.m_v0 - 0.5f;
		*(sFxTex*) &p_node->m_unk0x20 = tex;
		float age = (float) *(int*) &p_node->m_unk0x4c * c_fxSixtieth;
		float size = 1.5f - age;
		p_node->m_unk0x38 = size;
		p_node->m_unk0x3c = size;
	} else {
		sVec2 uv0 = sVec2(0.0f, 1.0f);
		sVec2 uv1 = sVec2(1.0f, 0.0f);
		tex.m_tex = m_unk0x1e4;
		*(sVec2*) &tex.m_u0 = uv0;
		*(sVec2*) &tex.m_u1 = uv1;
		*(sFxTex*) &p_node->m_unk0x20 = tex;
	}
}

// FUNCTION: LEGORACERS2 0x472c80
void cExplosionSmokingDebris::ToggleDebrisObject(int p_on)
{
	cBoulderObject* host = m_host;
	int id = host->m_unk0x08;
	unsigned int flags = host->m_flags;
	if (p_on == 1) {
		FUN_inline_ClearFlagNotify(&host->m_flags, 8);

		unsigned int* ptr = &m_host->m_flags;
		flags = *ptr;
		if ((flags & 4) != 0) {
			*ptr = flags & 0xfffffffb;
		}

		ptr = &m_host->m_flags;
		flags = *ptr;
		if ((flags & 2) != 0) {
			*ptr = flags & 0xfffffffd;
		}

		FUN_004b9850(id);
		host = m_host;
		host->m_unk0x180 = 0;
		host->m_unk0x184 = 0;
		return;
	}

	FUN_inline_SetFlagNotify(&host->m_flags, 8);

	unsigned int* ptr = &m_host->m_flags;
	flags = *ptr;
	if ((flags & 4) != 4) {
		*ptr = flags | 4;
	}

	ptr = &m_host->m_flags;
	flags = *ptr;
	if ((flags & 2) != 2) {
		*ptr = flags | 2;
	}

	FUN_004b9830((cCollisionObject*) id);
}

// FUNCTION: LEGORACERS2 0x472d60
void cBoulderObject::Render()
{
	if (IsVisible() == 1) {
		cUnk0x48View* inst = (cUnk0x48View*) m_unk0x48;
		float opacity = *(float*) &m_unk0x184;
		*(float*) &inst->m_unk0xc0 = opacity;
		cUnk0x48View* view = (cUnk0x48View*) m_unk0x48;
		float distance = view->m_unk0xb8;
		float radius = view->m_model->m_radius;
		view->m_unk0xbc = ((cRenderer*) gpRenderer)->VTable0x58(radius, distance);
		((cUnk0x48View*) m_unk0x48)->m_unk0xd4 = -1;
		if (*(float*) &m_unk0x184 == 0.0f) {
			RenderDirectly(0);
		} else {
			int key = ((cRenderer*) gpRenderer)->FUN_004bdf00(FUN_inline_GetPos());
			((cRenderer*) gpRenderer)->m_unk0x7c->VTable0x00(5, 0, (cRenderGroup*) this, key);
		}
	}
}

// FUNCTION: LEGORACERS2 0x472e20
void cBoulderObject::RenderDirectly(int p_a)
{
	cUnk0x48View* inst = (cUnk0x48View*) m_unk0x48;
	inst->m_model->RenderDirectly((cRenderObject*) inst);
}

// The texture part of a sprite description (0x2c - 0x40), assigned as one temporary.
// SIZE 0x14
struct sFxSpriteTex {
	sFxSpriteTex(int p_texture, const sVec2& p_uv0, const sVec2& p_uv1) : m_texture(p_texture)
	{
		m_uv0 = p_uv0;
		m_uv1 = p_uv1;
	}

	int m_texture; // 0x00
	sVec2 m_uv0;   // 0x04
	sVec2 m_uv1;   // 0x0c
};

// Sprite description as this unit builds it (layout of sOverlaySpriteDesc; the same shapes as
// in worldrain.cpp): the texture handle is built by the out-of-line constructor 0x40b840.
// SIZE 0x54
struct sFxSpriteDesc {
	sFxSpriteDesc() : m_color(0xffffffff)
	{
		m_unk0x40 = 0.0f;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_pos = m_size = sVec2(0.0f, 0.0f);
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
	}

	sVec2 m_pos;            // 0x00
	sVec2 m_size;           // 0x08
	sVec2 m_clip[2];        // 0x10
	float m_tileW;          // 0x20
	float m_tileH;          // 0x24
	unsigned int m_color;   // 0x28
	cUnk0x40b840 m_texture; // 0x2c
	sVec2 m_uv0;            // 0x30
	sVec2 m_uv1;            // 0x38
	float m_unk0x40;        // 0x40
	int m_unk0x44;          // 0x44
	int m_mode;             // 0x48
	int m_viewport;         // 0x4c
	int m_layer;            // 0x50
};

// FUNCTION: LEGORACERS2 0x472e30
void cExplosionScreenFlash::Initialise()
{
	sFxSpriteDesc desc;
	desc.m_color = 0xffff8000;
	desc.m_mode = 0;
	desc.m_viewport = 3;
	*(sFxSpriteTex*) &desc.m_texture = sFxSpriteTex(-1, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
	desc.m_pos = sVec2(0.0f, 0.0f);
	desc.m_size = sVec2(1.0f, 1.0f);
	desc.m_unk0x44 = 3;
	m_sprite = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
	m_sprite->SetVisibility(0);
}

// FUNCTION: LEGORACERS2 0x472f70
void cExplosionScreenFlash::Reinitialise()
{
	m_sprite->SetVisibility(0);
}

// FUNCTION: LEGORACERS2 0x472f80
int cExplosionScreenFlash::Update()
{
	if (m_alpha > 0.0f) {
		m_sprite->SetAlpha((unsigned char) FUN_inline_FxFloatToInt(m_alpha * 255.0f));
		m_sprite->SetVisibility(1);
		m_alpha = m_alpha - m_fade;
		return 1;
	}

	m_sprite->SetVisibility(0);
	return 0;
}

// FUNCTION: LEGORACERS2 0x472ff0
void cExplosionScreenFlash::Render()
{
	sFxCamera* camera = (sFxCamera*) gpCurrentCamera;
	if (camera->m_unk0x1cc != 0) {
		if (m_hasPos != 1) {
			return;
		}

		Vector* from = camera->pParticles.VTable0x14();
		Vector delta = *from;
		delta -= m_pos;
		float length;
		if ((length = delta.FUN_inline_LengthSq()) > 0.01f) {
			length = (float) sqrt(length);
		} else {
			length = 0.0f;
		}

		float alpha = (1.0f - length / m_range) * m_alpha;
		if (alpha > 0.0f) {
			m_sprite->SetAlpha((unsigned char) FUN_inline_FxFloatToInt(alpha * 255.0f));
			m_sprite->SetVisibility(1);
			return;
		}
	}

	m_sprite->SetVisibility(0);
}

// FUNCTION: LEGORACERS2 0x4730d0
void cExplosionScreenFlash::Shutdown()
{
	m_sprite->Free();
}

// FUNCTION: LEGORACERS2 0x4730e0
void cExplosionScreenFlash::Initiate(unsigned int p_color, float p_alpha, float p_fade, Vector* p_pos, float p_range)
{
	m_sprite->SetColour(&p_color);
	m_alpha = p_alpha;
	m_fade = p_fade;
	m_range = p_range;
	if (p_pos != 0) {
		m_pos = *p_pos;
		m_hasPos = 1;
	} else {
		m_hasPos = 0;
	}
}
