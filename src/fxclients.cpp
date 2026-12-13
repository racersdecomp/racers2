#include "speedconv.h"
#include "fxclients.h"
#include "mathmacros.h"

#include "engineconsts.h"
#include "maths.h"

#include "profile.h"
#include "random.h"

#include <math.h>
#include "objflags.h"
#include "camera.h"
#include "overlay.h"
#include "rgba.h"
#include "soundmanager.h"
#include "unk679e34.h"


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
	gParticleManager.FreeParticle(m_node);
	m_node = 0;
}

// FUNCTION: LEGORACERS2 0x4711b0
int cExplosionFireball::Update()
{
	cTextureRect tex;
	tex.m_page = 0;
	cParticle* node = m_node;
	if (node == 0) {
		return 0;
	}

	m_age++;
	if (m_age == m_life) {
		gParticleManager.FreeParticle(node);
		m_node = 0;
		return 0;
	}

	m_phase += m_step;
	if (m_phase >= m_limit) {
		m_phase -= m_limit;
	}

	tex.m_page = m_tex;
	tex.m_uv[0].m_x = (float) ((m_phase >> 16) & 3) * 0.25f;
	tex.m_uv[0].m_y = 1.0f - (float) (m_phase >> 18) * 0.25f;
	tex.m_uv[1].m_x = tex.m_uv[0].m_x + 0.25f;
	tex.m_uv[1].m_y = tex.m_uv[0].m_y - 0.25f;
	node->m_texture = tex;
	return 1;
}

// FUNCTION: LEGORACERS2 0x471280
void cExplosionFireball::Render()
{
	if (m_node != 0) {
		int key = gpRenderer->GetZOrder(&m_pos);
		gpRenderer->m_caches[0]->Add(tParticle, 0, m_node, key);
	}
}

// FUNCTION: LEGORACERS2 0x4712c0
void cExplosionFireball::Initiate(const Vector& p_pos, float p_speed, int p_frames, int p_tex)
{
	m_age = 0;
	m_pos = p_pos;
	int life = FloatToInt(((p_speed * (float) p_frames) * 0.001f) * (int) cAtomPhysics::PhysicsFPS);
	m_phase = 0;
	m_life = life;
	int step;
	if (p_speed > 0.0f) {
		step = FloatToInt((cAtomPhysics::PhysicsDeltaMS / p_speed) * 65536.0f);
	} else {
		step = 0;
	}

	m_step = step;
	m_limit = p_frames << 16;
	m_tex = p_tex;
	m_node = gParticleManager.GetParticle();
	if (m_node != 0) {
		m_node->FUN_inline_SetSize(5.0f, 5.0f);
		m_node->m_maxSize = 2.0f;
		int c = FloatToInt(255.0f);
		cBGRA col;
		col.m_alpha = (unsigned char) c;
		col.m_blue = (unsigned char) c;
		col.m_green = (unsigned char) c;
		col.m_red = (unsigned char) c;
		m_node->m_colour = col;
		m_node->GetPosition() = m_pos;
		m_node->m_texture = cTextureRect(-1, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
		m_node->m_transparency = tSaturativeColour;
		m_node->GetVelocity() = Vector(0.0f, 0.0f, 0.0f);
		m_node->m_zBias = -0.005f;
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
		gParticleManager.FreeParticle(*node);
		*node = 0;
	}

	m_count = 0;
}


// FUNCTION: LEGORACERS2 0x4714d0
int cExplosionHotFragments::Update()
{
	m_time = m_time + 1.0f;
	if (m_time >= m_duration) {
		cParticle** freeNode = m_nodes;
		for (int j = 0; j < m_count; j++, freeNode++) {
			gParticleManager.FreeParticle(*freeNode);
			*freeNode = 0;
		}

		m_count = 0;
		return 0;
	}

	cParticle** node = m_nodes;
	for (int i = 0; i < m_count; i++, node++) {
		(*node)->m_position += (*node)->GetVelocity();
		(*node)->m_velocity *= 0.99f;
		(*node)->m_velocity -= Vector(0.0f, 0.0005f, 0.0f);
	}

	m_phase = m_phaseStep + m_phase;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4715d0
void cExplosionHotFragments::Render()
{
	if (m_count > 0) {
		const Vector& pos = m_pos; // UNSURE-REF: reference local reproduces original order; author intent unverified
		Vector delta = pos;
		cParticle* node = m_nodes[0];
		delta -= node->GetPosition();
		float size = __max(node->FUN_inline_GetXSize(), node->m_ySize);
		float radius = -(delta.GetLength() + size);
		cCullingPlanes* frustum = &gpCurrentCamera->m_transCullingPlanes; // world space
		for (Vector* normal = frustum->m_normals; normal < frustum->m_normalsEnd; normal++) {
			Vector* point = normal + 6;
			float dist = (pos.m_x - point->m_x) * normal->m_x;
			dist += (pos.m_y - point->m_y) * normal->m_y;
			dist += (pos.m_z - point->m_z) * normal->m_z;
			if (dist <= radius) {
				return;
			}
		}

		int key = gpRenderer->GetZOrder(&m_pos);
		gpRenderer->m_caches[0]->Add(tEffectRenderer, 0, this, key);
	}
}

// FUNCTION: LEGORACERS2 0x4716e0
void cExplosionHotFragments::RenderDirectly(void* p_a)
{
	cBGRA colours[16];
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
		float wave = sinf(phase);
		colours[i] = m_color;
		float level = ((((0.5f * wave) + 0.5f) * pulse) + glow) * 255.0f;
		unsigned int scale8 = FloatToInt(level);
		if (scale8 & 0x80000000) {
			scale8 = 0;
		}
		else if (scale8 > 0xff) {
			scale8 = 0xff;
		}

		colours[i].m_red = (unsigned char) (colours[i].m_red * scale8 >> 8);
		colours[i].m_green = (unsigned char) (colours[i].m_green * scale8 >> 8);
		colours[i].m_blue = (unsigned char) (colours[i].m_blue * scale8 >> 8);
		colours[i].m_alpha = (unsigned char) (colours[i].m_alpha * scale8 >> 8);
		phase = (g_pi + g_pi) * 0.0625f + phase;
	}

	gpRenderer->SetRenderPipeline(tParticleRendering);
	cParticle** node = m_nodes;
	gpRenderer->SetupParticleRendering((*node)->m_texture.m_page, (*node)->m_transparency, (*node)->FUN_inline_GetXSize(), (*node)->FUN_inline_GetMaxSize());
	for (int idx = 0; idx < m_count; idx++) {
		cBGRA colour = colours[idx & 0xf];
		m_nodes[idx]->m_colour = colour;
		gpRenderer->RenderParticle(*m_nodes[idx]);
	}

	gpRenderer->SetRenderPipeline(tUndoParticleRendering);
}

inline void FUN_inline_FxAdd(Vector& p_v, float p_x, float p_y, float p_z)
{
	p_v.m_x += p_x;
	p_v.m_y += p_y;
	p_v.m_z += p_z;
}

// FUNCTION: LEGORACERS2 0x4718c0
void cExplosionHotFragments::Shutdown()
{
	Reinitialise();
}

// FUNCTION: LEGORACERS2 0x4718d0
void cExplosionHotFragments::Initiate(const Vector& p_pos, float p_a, float p_b, int p_tex, int p_d, cBGRA p_colour, float p_f)
{
	float speed = p_a * 0.2f;
	p_f = p_f * 0.25f;
	m_pos = p_pos;
	m_duration = p_b;
	m_color = p_colour;
	m_color.m_alpha = 0xff;
	*(int*) &m_time = 0;
	*(int*) &m_phase = 0;
	m_phaseStep = (g_pi * 4.0f) * cAtomPhysics::PhysicsDeltaTime;
	int detail = gpRenderer->m_detailLevel;
	if (detail < 8) {
		p_d = FloatToInt((1.0f - (float) (8 - detail) * 0.09f) * (float) p_d);
	}

	if (p_d > 1000) {
		p_d = 1000;
	}

	int i;
	for (i = 0; i < p_d; i++) {
		m_nodes[i] = gParticleManager.GetParticle();
		if (m_nodes[i] == 0) {
			break;
		}

		Vector vel;
		cRandom::GetRandomWrapper()->FUN_inline_RandVec(vel, speed);
		m_nodes[i]->FUN_inline_SetSize(p_f, p_f);
		m_nodes[i]->m_maxSize = 0.05f;
		m_nodes[i]->GetPosition() = m_pos;
		m_nodes[i]->m_texture = cTextureRect(p_tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
		m_nodes[i]->m_transparency = tSaturativeColour;
		float t1 = FUN_inline_NonCriticalScaled(g_pi + g_pi);
		float t2 = FUN_inline_NonCriticalScaled(g_pi + g_pi);
		Vector dir; // PS2 calls sinf(t2) twice: no shared local (op47)
		dir.m_x = sinf(t1) * sinf(t2) * p_a;
		dir.m_y = -cosf(t2) * p_a;
		dir.m_z = cosf(t1) * sinf(t2) * p_a;
		dir += vel;
		// match-only REF-LOCAL: the velocity getter read directly is one inline site over the loop's budget
		// (its first NonCritical goes out of line, 89.45); through a named reference the original's cut holds
		// (96.08, same as a direct member write). The position getter alone is within budget.
		Vector& velocity = m_nodes[i]->GetVelocity(); // UNSURE-REF: reference local reproduces original order; author intent unverified
		velocity = dir;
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
	float angleStep = (g_pi + g_pi) * 0.041666668f;
	float total = m_unk0xa9c + m_unk0xa94;
	Vector* vertex = points;
	int tex = ((int*) m_unk0xab8)[m_unk0xaac >> 16];
	float half = m_unk0xa98 * 0.5f;
	if (m_unk0xac4 != 0) {
		FX_TRAIL_POS = *m_unk0xac4;
	}

	// 25 inner / outer point pairs round the ring. The offsets are whole vectors (z rounded to a float
	// before the add; the 0.0 y term is what leaves the original's y self-copy).
	float angle = 0.0f;
	for (int n = 25; n != 0; n--) {
		// DOUBLE-AUTHOR (user 2026-12-08): VC6-era double copy feeding sin/cos and the angle update; float forms ruled out (sva18, sva23).
		double ang = angle;
		float sinA = (float) sin(ang);
		*vertex = FX_TRAIL_POS;
		float cosA = (float) cos(ang);
		*vertex += Vector(sinA * m_unk0xa94, 0.0f, cosA * m_unk0xa94);
		vertex++;
		*vertex = FX_TRAIL_POS;
		*vertex += Vector(sinA * total, 0.0f, cosA * total);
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

	unsigned char col1[4];
	unsigned char col2[4];
	*(unsigned int*) col1 = m_unk0xabc;
	*(unsigned int*) col2 = m_unk0xac0;
	unsigned int scale8 = FloatToInt(fade * 255.0f);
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
	scale8 = FloatToInt(fade * 255.0f);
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

		int key = gpRenderer->GetZOrder(&quad->m_v[0].m_pos);
		gpRenderer->m_caches[0]->Add(tPolygon, 0, quad, key);
	}
}

// The zero colour as a packed value: one by-value temporary per use (the orig builds it twice, in p_a's slot).
static inline unsigned int FUN_inline_FxZeroColor()
{
	cRGBA c(0, 0, 0, 0);
	return *(unsigned int*) &c;
}

// FUNCTION: LEGORACERS2 0x471f40
void cExplosionBlastRing::Initiate(const Vector& p_pos, float p_a, float p_b, float p_c, float p_d, float p_e, int p_f, int* p_g,
							cBGRA p_col1, cBGRA p_col2, const Vector* p_follow)
{
	m_unk0xac4 = (Vector*) p_follow;
	if (p_follow == 0) {
		p_follow = &p_pos;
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
		step = FloatToInt((cAtomPhysics::PhysicsDeltaMS / p_e) * 65536.0f);
	} else {
		step = 0;
	}

	m_unk0xab0 = step;
	m_unk0xab4 = p_f << 16;
	m_unk0xab8 = (int) p_g;
	if (*(unsigned int*) &p_col1 == FUN_inline_FxZeroColor() && *(unsigned int*) &p_col2 == FUN_inline_FxZeroColor()) {
		cRandomFloat* rf = &cRandom::GetRandomWrapper()->m_float1;
		int n = FloatToInt((rf->FUN_inline_Next() - 1.0f) * 4.0f);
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
		m_unk0xabc = *(unsigned int*) &p_col1;
		m_unk0xac0 = *(unsigned int*) &p_col2;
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
		gParticleManager.FreeParticle(m_nodes[i]);
		m_nodes[i] = 0;
	}

	cObjectControl* flags = &m_host->m_flags;
	if ((flags->FUN_inline_Bits() & 1) != 1) {
		flags->FUN_inline_SetBits((flags->FUN_inline_Bits() & 0xfffffffe) ^ 1);
	}

	m_host->InitialiseObject();
	cBoulderObject* host = m_host;
	host->m_unk0x180 = 0;
	host->m_unk0x184 = 0;
	flags = &m_host->m_flags;
	flags->FUN_inline_SetBits(flags->FUN_inline_Bits() | 0x400000);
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
		if (m_newParticle != 0) {
			Vector pos = *HostPart(m_host)->GetPos();
			a = pos.m_x - m_unk0x1e8.m_x;
			b = pos.m_y - m_unk0x1e8.m_y;
			float dz = pos.m_z - m_unk0x1e8.m_z;
			if (a * a + b * b + dz * dz > 0.25f) {
				GetNewParticle();
				m_unk0x1e8 = *m_host->FUN_inline_GetPos();
			}
		}
		else {
			m_unk0x1d0 = cAtomPhysics::PhysicsDeltaMS + m_unk0x1d0;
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
				gParticleManager.FreeParticle(*freeNode);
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
			node->m_userInts[0]++;
			int count = node->m_userInts[0];
			if (count >= 0x1e) {
				gParticleManager.FreeParticle(*np);
				*np = 0;
			}
			else {
				if (m_newParticle == 0) {
					node->GetPosition() += node->GetVelocity();
					node->GetVelocity().m_y = node->GetVelocity().m_y - 0.001f;
				}
				else {
					node->m_userInts[2] = (node->m_userInts[3] + node->m_userInts[2]) & m_unk0x1e0;
				}

				int ramp;
				int life = node->m_userInts[0];
				if (life < 3) {
					ramp = (life * 0x5500) >> 8;
				}
				else if (life < 0xf) {
					ramp = 0x100;
				}
				else {
					ramp = 0x100 - (((life - 0xf) * 0x1100) >> 8);
				}

				cBGRA colour = m_unk0x1d4;
				unsigned int level = (node->m_userInts[1] * ramp) >> 8;
				colour.m_red = (unsigned char) (colour.m_red * level >> 8);
				colour.m_green = (unsigned char) (colour.m_green * level >> 8);
				colour.m_blue = (unsigned char) (colour.m_blue * level >> 8);
				colour.m_alpha = (unsigned char) (colour.m_alpha * level >> 8);
				node->m_colour = colour;
			}
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x472490
void cExplosionSmokingDebris::Render()
{
	int key = gpRenderer->GetZOrder(m_host->FUN_inline_GetPos());
	gpRenderer->m_caches[0]->Add(tEffectRenderer, 0, this, key);
}

// FUNCTION: LEGORACERS2 0x4724d0
void cExplosionSmokingDebris::RenderDirectly(void* p_a)
{
	gpRenderer->SetRenderPipeline(tParticleRendering);
	int i = 0;
	cParticle** node = m_nodes;
	while (i < 110) {
		if (*node != 0) {
			cParticle* first = *node;
			gpRenderer->SetupParticleRendering(m_unk0x1e4, first->m_transparency, first->FUN_inline_GetXSize(), first->FUN_inline_GetMaxSize());
			break;
		}

		i++;
		node++;
	}

	if (m_newParticle == 0) {
		if (i < 110) {
			int left = 110 - i;
			do {
				if (*node != 0) {
					gpRenderer->RenderParticle(**node);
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
				gpRenderer->RenderParticle(**node);
			}

			node++;
			left--;
		} while (left != 0);
	}

	gpRenderer->SetRenderPipeline(tUndoParticleRendering);
}

// FUNCTION: LEGORACERS2 0x4725a0
void cExplosionSmokingDebris::Shutdown()
{
	for (int i = 0; i < 110; i++) {
		gParticleManager.FreeParticle(m_nodes[i]);
		m_nodes[i] = 0;
	}
}

// The cMobilePhysics of a hosted effect's object (at +0x58; no null test in the original).
// Sets the body's angular momentum from an angular velocity given in world space.
inline void FUN_inline_FxSetSpin(cMobilePhysics* p_body, const Vector& p_spin)
{
	p_body->m_l = p_spin;
	Matrix inverse;
	inverse.Invert(p_body->m_invI);
	p_body->m_l *= inverse;
	p_body->UpdateVelAndw();
}

// A random offset: x and y drawn by the caller, z drawn last from a generator fetched before both (as the last
// argument the getter call comes first; the original's order: getter, draw y, draw x, draw z).
inline Vector FUN_inline_FxRandOff(float p_x, float p_y, cRandom* p_rnd, float p_mul, float p_sub)
{
	return Vector(p_x, p_y, p_rnd->m_float1.FUN_inline_ScaledSub(p_mul, p_sub));
}

// Launches a hosted object: the given velocity and a random spin of up to p_spin about each axis.
inline void FUN_inline_FxLaunch(cExplosionSmokingDebris* p_fx, const Vector& p_vel, float p_spin)
{
	FUN_inline_BodyOf(p_fx->m_host)->SetVelocity(p_vel);
	// The draws are z, y, x in that order: the first goes to z, the second to y (0x4725d0 copies them
	// from the slots written by the second and first call).
	float spinZ = FUN_inline_ScaledRandFloatCall(p_spin);
	float spinY = FUN_inline_ScaledRandFloatCall(p_spin);
	float spinX = FUN_inline_ScaledRandFloatCall(p_spin);
	Vector spin;
	spin.m_z = spinZ;
	spin.m_y = spinY;
	spin.m_x = spinX;
	FUN_inline_FxSetSpin(FUN_inline_BodyOf(p_fx->m_host), spin);
}

// FUNCTION: LEGORACERS2 0x4725d0
void cExplosionSmokingDebris::Initiate(const Vector& p_pos, cModel* p_model, float p_b, int p_c, int p_tex, float p_d, float p_e)
{
	float scale = p_d * 0.2f;
	m_unk0x1d8 = 0;
	int rate;
	if (p_b > 0.0f) {
		p_b = (cAtomPhysics::PhysicsDeltaMS / p_b) * 65536.0f;
		rate = FloatToInt(p_b);
	}
	else {
		rate = 0;
	}

	m_newParticle = rate;
	m_unk0x1e0 = (p_c << 16) - 1;
	m_unk0x1e4 = p_tex;
	m_unk0x1c0 = 0.0f;
	*(int*) &m_unk0x1c8 = 0;
	*(int*) &m_unk0x1d0 = 0;
	if (rate != 0) {
		m_unk0x1cc = 50.0f;
		*(unsigned int*) &m_unk0x1d4 = 0xffffffff;
		m_unk0x1c4 = (float) (int) cAtomPhysics::PhysicsFPS * 20.0f;
		m_sound->StartSound();
	}
	else {
		m_unk0x1cc = 10.0f;
		*(unsigned int*) &m_unk0x1d4 = 0xffff8000;
		m_unk0x1c4 = (float) (int) cAtomPhysics::PhysicsFPS * 10.0f;
	}

	float a = FUN_inline_ScaledRandFloatCall(g_pi + g_pi);
	float pitch = FUN_inline_ScaledRandFloatCall(p_e) + g_pi;
	Vector rnd(FUN_inline_ScaledRandFloatCall(scale), FUN_inline_ScaledRandFloatCall(scale), FUN_inline_ScaledRandFloatCall(scale));
	// The original keeps sinf(pitch) on the FPU stack (extended precision, never rounded to a float) and
	// rounds each direction component to a float before adding the random offset (rt9: storing sinf(pitch)
	// in a float local moved a demo AI racer's collision by 1 ulp at frame 34026).
	Vector dir;
	dir.m_x = (float) (sinf(a) * sinf(pitch)) * p_d;
	dir.m_y = -(cosf(pitch) * p_d);
	dir.m_z = (float) (cosf(a) * sinf(pitch)) * p_d;
	dir.m_x = rnd.m_x + dir.m_x;
	dir.m_y = rnd.m_y + dir.m_y;
	dir.m_z = rnd.m_z + dir.m_z;
	FUN_inline_FxLaunch(this, dir, 10.0f);
	FUN_inline_BodyOf(m_host)->SetPos(p_pos);
	m_host->m_pRenderObject->m_pModel = p_model;
	float radius = m_host->m_pRenderObject->m_pModel->m_radius;
	m_host->cObject::m_radius = radius;
	ToggleDebrisObject(1);
	for (int i = 0; i < 110; i++) {
		m_nodes[i] = 0;
	}

	m_unk0x1e8 = p_pos;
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

	cParticle* node = gParticleManager.GetParticle();
	if (node == 0) {
		return 0;
	}

	m_nodes[i] = node;
	Vector off;
	cRandom* rnd;
	if (m_newParticle != 0) {
		off = FUN_inline_FxRandOff((rnd = cRandom::GetRandomWrapper())->m_float1.rand() * 0.8f - 0.4f,
								   (rnd = cRandom::GetRandomWrapper())->m_float1.rand() * 0.8f - 0.4f, cRandom::GetRandomWrapper(), 0.8f, 0.4f);
		node->m_xSize = 1.0f;
		node->m_ySize = 1.0f;
	}
	else {
		off = FUN_inline_FxRandOff((rnd = cRandom::GetRandomWrapper())->m_float1.rand() * 0.6f - 0.3f,
								   (rnd = cRandom::GetRandomWrapper())->m_float1.rand() * 0.6f - 0.3f, cRandom::GetRandomWrapper(), 0.6f, 0.3f);
		node->m_xSize = 0.25f;
		node->m_ySize = 0.25f;
	}

	off += *m_host->FUN_inline_GetPos();
	node->m_colour = cBGRA(0, 0, 0, 0);
	node->GetPosition() = off;
	node->m_maxSize = 0.5f;
	node->m_transparency = tSaturativeColour;
	cRandomFloat* rf = &cRandom::GetRandomWrapper()->m_float1;
	float random = rf->FUN_inline_Next();
	node->GetVelocity() = Vector(0.0f, -((random - 1.0f) * 0.03f), 0.0f);
	node->m_userInts[0] = 0;
	float shade = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next();
	node->m_userInts[1] = FloatToInt((shade - 1.0f) * 127.0f + 128.0f);
	node->m_userInts[2] = 0;
	node->m_userInts[3] = m_newParticle;
	SetupParticleTexture(node);
	return node;
}

// FUNCTION: LEGORACERS2 0x472b70
void cExplosionSmokingDebris::SetupParticleTexture(cParticle* p_node)
{
	cTextureRect tex;
	if (m_newParticle != 0) {
		tex.m_page = m_unk0x1e4;
		int packed = p_node->m_userInts[2];
		tex.m_uv[0].m_x = (float) ((packed >> 16) & 3) * 0.25f;
		tex.m_uv[0].m_y = 1.0f - (float) (packed >> 18) * 0.5f;
		tex.m_uv[1].m_x = tex.m_uv[0].m_x + 0.25f;
		tex.m_uv[1].m_y = tex.m_uv[0].m_y - 0.5f;
		p_node->m_texture = tex;
		float age = (float) p_node->m_userInts[0] * c_fxSixtieth;
		float size = 1.5f - age;
		p_node->m_xSize = size;
		p_node->m_ySize = size;
	} else {
		sVec2 uv0 = sVec2(0.0f, 1.0f);
		sVec2 uv1 = sVec2(1.0f, 0.0f);
		tex.m_page = m_unk0x1e4;
		tex.m_uv[0] = uv0;
		tex.m_uv[1] = uv1;
		p_node->m_texture = tex;
	}
}

// FUNCTION: LEGORACERS2 0x472c80
void cExplosionSmokingDebris::ToggleDebrisObject(int p_on)
{
	cBoulderObject* host = m_host;
	cCollisionObject* id = host->GetCollisionObject();
	unsigned int flags = host->m_flags.FUN_inline_Bits();
	if (p_on == 1) {
		host->m_flags.FUN_inline_ClearFlagNotify(8);

		cObjectControl* ptr = &m_host->m_flags;
		flags = ptr->FUN_inline_Bits();
		if ((flags & 4) != 0) {
			ptr->FUN_inline_SetBits(flags & 0xfffffffb);
		}

		ptr = &m_host->m_flags;
		flags = ptr->FUN_inline_Bits();
		if ((flags & 2) != 0) {
			ptr->FUN_inline_SetBits(flags & 0xfffffffd);
		}

		FUN_004b9850(id);
		host = m_host;
		host->m_unk0x180 = 0;
		host->m_unk0x184 = 0;
		return;
	}

	host->m_flags.FUN_inline_SetFlagNotify(8);

	cObjectControl* ptr = &m_host->m_flags;
	flags = ptr->FUN_inline_Bits();
	if ((flags & 4) != 4) {
		ptr->FUN_inline_SetBits(flags | 4);
	}

	ptr = &m_host->m_flags;
	flags = ptr->FUN_inline_Bits();
	if ((flags & 2) != 2) {
		ptr->FUN_inline_SetBits(flags | 2);
	}

	FUN_004b9830(id);
}

// FUNCTION: LEGORACERS2 0x472d60
void cBoulderObject::Render()
{
	if (IsVisible() == 1) {
		cUnk0x48View* inst = (cUnk0x48View*) m_pRenderObject;
		float opacity = *(float*) &m_unk0x184;
		*(float*) &inst->m_unk0xc0 = opacity;
		cUnk0x48View* view = (cUnk0x48View*) m_pRenderObject;
		float distance = view->m_unk0xb8;
		float radius = view->m_model->m_radius;
		view->m_unk0xbc = gpRenderer->GetProjectedSize(radius, distance);
		((cUnk0x48View*) m_pRenderObject)->m_unk0xd4.m_lightMask = -1;
		if (*(float*) &m_unk0x184 == 0.0f) {
			RenderDirectly(0);
		} else {
			int key = gpRenderer->GetZOrder(FUN_inline_GetPos());
			gpRenderer->m_caches[0]->Add(tGenericObject, 0, this, key);
		}
	}
}

// FUNCTION: LEGORACERS2 0x472e20
void cBoulderObject::RenderDirectly(void* p_a)
{
	m_pRenderObject->m_pModel->RenderDirectly(*m_pRenderObject);
}

// FUNCTION: LEGORACERS2 0x472e30
void cExplosionScreenFlash::Initialise()
{
	sOverlayProps desc;
	desc.m_color = 0xffff8000;
	desc.m_mode = 0;
	desc.m_viewport = tOverlayCameraWorldView;
	desc.m_texture = cTextureRect(-1, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
	desc.m_rect[0] = sVec2(0.0f, 0.0f);
	desc.m_rect[1] = sVec2(1.0f, 1.0f);
	desc.m_transparency = tSaturativeAlpha;
	m_sprite = g_overlayManager.GetOverlay(desc);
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
		m_sprite->SetAlpha((unsigned char) FloatToInt(m_alpha * 255.0f));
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

		Vector* from = camera->pParticles.GetPos();
		Vector delta = *from;
		delta -= m_pos;
		float length;
		if ((length = delta.GetLengthSquared()) > 0.01f) {
			length = sqrtf(length);
		} else {
			length = 0.0f;
		}

		float alpha = (1.0f - length / m_range) * m_alpha;
		if (alpha > 0.0f) {
			m_sprite->SetAlpha((unsigned char) FloatToInt(alpha * 255.0f));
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
void cExplosionScreenFlash::Initiate(cBGRA p_color, float p_alpha, float p_fade, const Vector* p_pos, float p_range)
{
	m_sprite->SetColour(p_color);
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

// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cExplosionBlastRing::Shutdown()
{
}
