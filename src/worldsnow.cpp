#include "maths.h"

#include "worldsnow.h"

#include "memmanager.h"
#include "model.h"
#include "profile.h" // cUnk0x40b840
#include "random.h"
#include "reverb.h"

#include <math.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x46d7d0 / 0x46d7e0, g_twoPi at 0x571b98).

extern float g_unk0x579128; // frame time scale (mobilebody.cpp)

static const float c_snowPi = 3.1415927f;

// Next random value in [1, 2) from the second generator of the global random object.
inline float FUN_inline_Rand()
{
	return FUN_004b99b0()->m_float1.FUN_inline_Next();
}

// 0x43bcb0 (goldenbrick.cpp): random value in [0, 1) from a cRandomFloat. Called out of line here.
inline float FUN_inline_Rand0()
{
	return FUN_004b99b0()->m_float1.FUN_0043bcb0();
}

// The camera's body (cMobileBody base at +0x58), without the null test of a base-class conversion.
inline cMobileBody* FUN_inline_SnowBody(cCamera* p_camera)
{
	return (cMobileBody*) ((char*) p_camera + 0x58);
}

// Length from three components passed by value (the original keeps them on the FPU).
inline float FUN_inline_SnowLength(float p_x, float p_y, float p_z)
{
	return (float) sqrt((p_x * p_x + p_y * p_y) + p_z * p_z);
}


// 4 copies of one byte (the colour of a flake or a lens sprite).
inline unsigned int FUN_inline_Grey(unsigned char p_value)
{
	unsigned int color;
	((unsigned char*) &color)[0] = p_value;
	((unsigned char*) &color)[1] = p_value;
	((unsigned char*) &color)[2] = p_value;
	((unsigned char*) &color)[3] = p_value;
	return color;
}

// sOverlaySprite::FUN_004b3060 stores one 4-byte value (here a rotation in radians).
inline void FUN_inline_SetSpriteSpin(sOverlaySprite* p_sprite, float p_spin)
{
	p_sprite->FUN_004b3060(p_spin);
}

// The spin currently stored in a sprite.
inline float FUN_inline_GetSpriteSpin(sOverlaySprite* p_sprite)
{
	return *(float*) ((char*) p_sprite + 0x44);
}

// FUNCTION: LEGORACERS2 0x46d7f0
float sSnowSlot::FUN_0046d7f0()
{
	float r = FUN_inline_Rand() - 1.0f;
	return (r - 0.1f) * 1.2f;
}

// FUNCTION: LEGORACERS2 0x46d830
cSnow::cSnow(sWorldSnowDesc* p_desc, cObject* p_owner) : m_flakes(0), m_numFlakes(0)
{
	m_numFlakes = p_desc->m_numFlakes & ~1;
	m_mode = p_desc->m_mode;
	m_owner = (cCamera*) p_owner;
}

// FUNCTION: LEGORACERS2 0x46d880
void sSnowSlot::FUN_0046d880(float p_aspect)
{
	float size = (FUN_inline_Rand() - 1.0f) * 0.03f + 0.05f;
	float y = FUN_0046d7f0();
	float x = FUN_0046d7f0();
	sVec2 pos(x, y);
	m_sprite->FUN_004b2e40(&pos);

	sVec2 extent(size, size * p_aspect);
	m_sprite->FUN_004b2f30(&extent);

	float twoPi = c_snowPi + c_snowPi;
	FUN_inline_SetSpriteSpin(m_sprite, (FUN_inline_Rand() - 1.0f) * twoPi);

	m_life = FUN_inline_FloatToInt((FUN_inline_Rand() - 1.0f) * 100.0f + 150.0f);
	m_cur = 0;
	m_age = 0;
	m_target = 0;
	float r = FUN_inline_Rand() - 1.0f;
	m_spin = (r + r) - 1.0f;
}

// FUNCTION: LEGORACERS2 0x46d9e0
float cSnow::FUN_0046d9e0()
{
	float r = FUN_inline_Rand() - 1.0f;
	return (r - 0.5f) * 50.0f;
}

// The sprite description as the weather effects build it (see worldrain.cpp, whose init has the
// same shapes): the clip rectangle is a struct of its own (vector constructor iterator), the
// texture handle is built by the out-of-line constructor 0x40b840, and the texture part is
// assigned as one 20-byte temporary.
// SIZE 0x14
struct sSnowSpriteTex {
	sSnowSpriteTex(int p_texture, const sVec2& p_uv0, const sVec2& p_uv1) : m_texture(p_texture)
	{
		m_uv0 = p_uv0;
		m_uv1 = p_uv1;
	}

	int m_texture; // 0x00
	sVec2 m_uv0;   // 0x04
	sVec2 m_uv1;   // 0x0c
};

// SIZE 0x10
struct sSnowClip {
	sVec2 m_v[2];
};

// SIZE 0x54
struct sSnowSpriteDesc {
	sSnowSpriteDesc() : m_color(0xffffffff)
	{
		m_unk0x40 = 0.0f;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_pos = m_size = sVec2(0.0f, 0.0f);
		m_clip.m_v[0] = sVec2(0.0f, 0.0f);
		m_clip.m_v[1] = sVec2(1.0f, 1.0f);
	}

	sVec2 m_pos;            // 0x00
	sVec2 m_size;           // 0x08 bottom right corner
	sSnowClip m_clip;       // 0x10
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

// Vector assignment through an inline helper that returns the destination (the shape of a
// user-defined operator=; see worldrain.cpp).
inline sVec3& FUN_inline_SnowCopy(sVec3& p_dst, const sVec3& p_src)
{
	p_dst = p_src;
	return p_dst;
}

// FUNCTION: LEGORACERS2 0x46da20
void cSnow::VTable0x00()
{
	int i;
	sSnowSpriteDesc desc;

	m_pos = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_prevPos = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_gustTimer = -300;
	m_mode = 0;
	m_outside = 1;
	m_intensity = 1.0f;
	m_vel = FUN_inline_Vec3(0.0f, -0.1f, 0.0f);
	m_aspect = (float) m_owner->m_viewport.m_width / (float) m_owner->m_viewport.m_height;

	m_tex1 = FUN_inline_EffectView()->FUN_004c0b70("game data\\arctic\\textures\\snowflakes\\snowflake1.tga", 0, -1, 1, 1);
	m_tex2 = FUN_inline_EffectView()->FUN_004c0b70("game data\\arctic\\textures\\snowflakes\\snowflake2.tga", 0, -1, 1, 1);

	cMemManager* mm = cMemManager::GetInstance();
	m_flakes = (sUnk0x67a318Node**) mm->Alloc(m_numFlakes * 4, "Snow particles");

	// Take the flakes from the pool; an odd number is trimmed so that both halves are equal.
	int got;
	for (got = 0; got < m_numFlakes; got++) {
		sUnk0x67a318Node* node = g_unk0x67a318.FUN_004bd4f0();
		if (node == 0) {
			break;
		}
		m_flakes[got] = node;
	}
	if (got & 1) {
		got--;
		g_unk0x67a318.FUN_004bd590(m_flakes[got]);
	}
	m_numFlakes = got;
	FUN_0046e770();

	// The lens sprites, hidden until a flake lands.
	desc.m_color = 0xffffffff;
	desc.m_mode = 0;
	desc.m_unk0x44 = 2;
	desc.m_viewport = 3;
	*(sSnowSpriteTex*) &desc.m_texture = sSnowSpriteTex(m_tex1, sVec2(0.0f, 0.0f), sVec2(1.0f, 1.0f));
	for (i = 0; i < 15; i++) {
		desc.m_pos = desc.m_size = sVec2(0.0f, 0.0f);
		desc.m_size += sVec2(0.05f, 0.05f); // VC6 folds x (0 + 0.05) and keeps the y add
		desc.m_unk0x40 = 0.0f;
		m_slots[i].m_sprite = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
		m_slots[i].m_sprite->FUN_004b2e20(0);
		m_slots[i].m_active = 0;
	}
}

// FUNCTION: LEGORACERS2 0x46dcd0
int cSnow::VTable0x04()
{
	int i;
	int spawn = 0;
	sVec3 hi = m_pos;
	sVec3 lo = m_pos;
	sVec3 oldVel = m_vel;

	if (g_unk0x67bafc != 0) {
		m_outside = ((int*) g_unk0x67bafc)[3] != 1;
	}

	int fade = 0;
	if (m_outside == 1) {
		m_outside = g_unk0x5544bc->FUN_0043d830(m_owner);
		if (m_outside != 1) {
			fade = 1;
		}
		else {
			m_intensity = g_unk0x579128 * 0.008333334f + m_intensity;
			if (m_intensity > 1.0f) {
				m_intensity = 1.0f;
			}
		}
	}
	else {
		fade = 1;
	}

	if (fade) {
		m_intensity = m_intensity - g_unk0x579128 * 0.06666667f;
		if (m_intensity < 0.0f) {
			m_intensity = 0.0f;
		}
	}

	unsigned int color = FUN_inline_Grey((unsigned char) FUN_inline_FloatToInt(m_intensity * 255.0f));

	hi.m_x += 25.0f;
	hi.m_y += 25.0f;
	hi.m_z += 25.0f;
	lo.m_x -= 25.0f;
	lo.m_y -= 25.0f;
	lo.m_z -= 25.0f;

	if (m_gustTimer == -300) {
		if (FUN_inline_Rand0() > 0.995f) {
			if (m_mode == 1) {
				cRandom* r = FUN_004b99b0();
				m_gust = sVec3C((FUN_inline_Rand0() - 0.5f) * 0.2f, -0.15f, (r->m_float1.FUN_0043bcb0() - 0.5f) * 0.2f);
			}
			else {
				cRandom* r = FUN_004b99b0();
				m_gust = sVec3C((FUN_inline_Rand0() - 0.5f) * 0.2f, -0.1f, (r->m_float1.FUN_0043bcb0() - 0.5f) * 0.2f);
			}
			m_gust -= m_vel;
			m_gustTimer = 200;
			m_gust *= 0.005f;
		}
	}
	else {
		m_gustTimer--;
		if (0 < m_gustTimer) {
			m_vel.m_x = m_gust.m_x + m_vel.m_x;
			m_vel.m_y = m_gust.m_y + m_vel.m_y;
			m_vel.m_z = m_gust.m_z + m_vel.m_z;
		}
	}

	// Keep the flakes in the box around the camera and move them.
	if (m_intensity > 0.0f) {
		sUnk0x67a318Node** flake = m_flakes;
		for (i = 0; i < m_numFlakes; i++, flake++) {
			sUnk0x67a318Node* node = *flake;
			if (node->m_unk0x10.m_x > hi.m_x) {
				node->m_unk0x10.m_x = node->m_unk0x10.m_x - 50.0f;
			}
			else if (node->m_unk0x10.m_x < lo.m_x) {
				node->m_unk0x10.m_x = node->m_unk0x10.m_x + 50.0f;
			}
			node = *flake;
			if (node->m_unk0x10.m_y > hi.m_y) {
				node->m_unk0x10.m_y = node->m_unk0x10.m_y - 50.0f;
			}
			else if (node->m_unk0x10.m_y < lo.m_y) {
				node->m_unk0x10.m_y = node->m_unk0x10.m_y + 50.0f;
			}
			node = *flake;
			if (node->m_unk0x10.m_z > hi.m_z) {
				node->m_unk0x10.m_z = node->m_unk0x10.m_z - 50.0f;
			}
			else if (node->m_unk0x10.m_z < lo.m_z) {
				node->m_unk0x10.m_z = node->m_unk0x10.m_z + 50.0f;
			}

			// Replace the old wind in the flake's velocity with the new one, then move it.
			node = *flake;
			float vx = node->m_unk0x00.m_x;
			node->m_unk0x00.m_x = vx - oldVel.m_x;
			float vy = node->m_unk0x00.m_y - oldVel.m_y;
			node->m_unk0x00.m_y = vy;
			float vz = node->m_unk0x00.m_z - oldVel.m_z;
			node->m_unk0x00.m_z = vz;
			node->m_unk0x00.m_x = (vx - oldVel.m_x) + m_vel.m_x;
			node->m_unk0x00.m_y = vy + m_vel.m_y;
			node->m_unk0x00.m_z = vz + m_vel.m_z;
			node = *flake;
			node->m_unk0x10.m_x = node->m_unk0x00.m_x + node->m_unk0x10.m_x;
			node->m_unk0x10.m_y = node->m_unk0x00.m_y + node->m_unk0x10.m_y;
			node->m_unk0x10.m_z = node->m_unk0x00.m_z + node->m_unk0x10.m_z;
			(*flake)->m_unk0x1c = color;
		}
	}

	if (m_owner != 0) {
		sVec3 delta = *FUN_inline_SnowBody(m_owner)->GetPos();
		delta -= m_prevPos;
		m_prevPos = *FUN_inline_SnowBody(m_owner)->GetPos();
		float speed = FUN_inline_SnowLength(delta.m_x, delta.m_y, delta.m_z);
		sMatrix33 m = *FUN_inline_SnowBody(m_owner)->GetMatrix();

		if (speed > 0.005f) {
			if ((delta.m_y * m.m_m[1][2] + delta.m_z * m.m_m[2][2]) + delta.m_x * m.m_m[0][2] > 0.0f) {
				if (FUN_inline_Rand() - 1.0f > 1.0f - (speed < 1.0f ? speed : 1.0f) * 0.5f) {
					spawn = 1;
				}
			}
		}
		else if ((m.m_m[1][2] * m_vel.m_y + m.m_m[2][2] * m_vel.m_z) + m.m_m[0][2] * m_vel.m_x < 0.0f) {
			if (FUN_inline_Rand() - 1.0f > 0.95f) {
				spawn = 1;
			}
		}
	}

slots:
	for (i = 0; i < 15; i++) {
		sSnowSlot* s = &m_slots[i];
		if (s->m_active == 1) {
			int age = s->m_age;
			s->m_age = age + 1;
			if (0x1d < age) {
				float v = (FUN_inline_Rand() - 1.0f) * 0.8f;
				s->m_target = FUN_inline_FloatToInt(v) + 2;
				s->m_age = 0;
			}
			if (s->m_cur < s->m_target) {
				s->m_cur++;
			}
			else if (s->m_target < s->m_cur) {
				s->m_cur--;
			}

			sVec2 move(0.0f, (float) s->m_cur * 0.000125f);
			s->m_sprite->FUN_004b2f00(&move);
			FUN_inline_SetSpriteSpin(s->m_sprite,
									 (0.00390625f * (float) s->m_cur) * s->m_spin + FUN_inline_GetSpriteSpin(s->m_sprite));

			s->m_life--;
			if (s->m_life < 1) {
				s->m_active = 0;
			}
		}
		else if (spawn == 1) {
			spawn = 0;
			if (m_outside == 1) {
				s->FUN_0046d880(m_aspect);
				s->m_active = 1;
			}
		}

		unsigned int lensColor = FUN_inline_Grey((unsigned char) s->m_life);
		s->m_sprite->FUN_004b3040(&lensColor);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x46e340
void cSnow::VTable0x08()
{
	int i;
	if (m_owner != g_unk0x679ef0) {
		for (i = 0; i < 15; i++) {
			m_slots[i].m_sprite->FUN_004b2e20(0);
		}
	}
	else {
		for (i = 0; i < 15; i++) {
			m_slots[i].m_sprite->FUN_004b2e20(m_slots[i].m_active);
		}
		cUnk0x549dfcEffectView* view2 = FUN_inline_EffectView();
		view2->m_unk0x7c->VTable0x00(4, 0, this, 1);
	}
}

// FUNCTION: LEGORACERS2 0x46e3a0
void cSnow::VTable0x0c(int p_a)
{
	if (0 < m_numFlakes) {
		int i;
		cMobileBody* body = m_owner;
		sMatrix33* matrix = body->GetMatrix();
		float ahead[3];
		ahead[0] = matrix->m_m[0][2] * 25.0f;
		ahead[1] = matrix->m_m[1][2] * 25.0f;
		ahead[2] = matrix->m_m[2][2] * 25.0f;

		cMobileBody* body2 = m_owner;
		sVec3* camPos = body2->GetPos();
		sVec3 center;
		center.m_x = camPos->m_x + ahead[0];
		center.m_y = camPos->m_y + ahead[1];
		center.m_z = camPos->m_z + ahead[2];

		sVec3 moved;
		moved.m_x = m_pos.m_x - center.m_x;
		float oldZ = m_pos.m_z;
		m_pos.m_x = center.m_x;
		moved.m_y = m_pos.m_y - center.m_y;
		m_pos.m_y = center.m_y;
		m_pos.m_z = center.m_z;
		moved.m_z = oldZ - center.m_z;
		if (12.5f < (float) sqrt(moved.FUN_00431ef0(moved))) {
			FUN_0046e770();
		}

		if (0.0f < m_intensity) {
			sQuat identity;
			identity.m_x = 0.0f;
			identity.m_y = 0.0f;
			identity.m_z = 0.0f;
			identity.m_w = 1.0f;
			sVec3 zero = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
			g_renderer->VTable0x2c(&identity, &zero);

			sUnk0x67a318Node** flake = m_flakes;
			FUN_inline_EffectView()->VTable0x124(5);
			for (i = 0; i < 2; i++) {
				int tex;
				if (i == 0) {
					tex = m_tex1;
				}
				else {
					tex = m_tex2;
				}
				sUnk0x67a318Node** end = flake + (m_numFlakes >> 1);
				sUnk0x67a318Node* first = *m_flakes;
				FUN_inline_EffectView()->FUN_inline_SetSprite(tex, first->m_unk0x48, first->m_unk0x38, first->m_unk0x34);
				for (; flake < end; flake++) {
					FUN_inline_EffectView()->VTable0x148(*flake);
				}
			}
			FUN_inline_EffectView()->VTable0x124(6);
		}
	}
}

// FUNCTION: LEGORACERS2 0x46e5c0
void cSnow::VTable0x10()
{
	int i;
	for (i = 0; i < 15; i++) {
		m_slots[i].m_sprite->FUN_004b2e00();
	}

	sUnk0x67a318Node** flake = m_flakes;
	for (i = 0; i < m_numFlakes; i++, flake++) {
		g_unk0x67a318.FUN_004bd590(*flake);
	}
	m_numFlakes = 0;

	if (m_flakes != 0) {
		cMemManager* mm = cMemManager::GetInstance();
		mm->Free(m_flakes);
	}
	m_flakes = 0;

	FUN_inline_EffectView()->FUN_004c0ee0(m_tex2, 1);
	FUN_inline_EffectView()->FUN_004c0ee0(m_tex1, 1);
}

// FUNCTION: LEGORACERS2 0x46e650
void cSnow::FUN_0046e650(sVec3* p_out)
{
	if (m_mode == 1) {
		*p_out = sVec3C(0.0f, -0.1f, 0.0f);
		return;
	}
	float z = (FUN_inline_Rand() - 1.0f - 0.5f) * 0.1f;
	float y = (FUN_inline_Rand() - 1.0f - 0.5f) * 0.05f - 0.1f;
	float x = (FUN_inline_Rand() - 1.0f - 0.5f) * 0.1f;
	*p_out = sVec3C(x, y, z);
}

// FUNCTION: LEGORACERS2 0x46e770
void cSnow::FUN_0046e770()
{
	int pass;
	unsigned int color = FUN_inline_Grey((unsigned char) FUN_inline_FloatToInt(m_intensity * 255.0f));

	if (g_unk0x67bafc != 0) {
		m_outside = ((int*) g_unk0x67bafc)[3] != 1;
	}
	if (m_outside == 1) {
		m_outside = g_unk0x5544bc->FUN_0043d830(m_owner);
	}
	if (m_outside == 0) {
		m_intensity = 0.0f;
	}
	else {
		m_intensity = 1.0f;
	}

	sUnk0x67a318Node** flake = m_flakes;
	for (pass = 0; pass < 2; pass++) {
		int tex;
		if (pass == 0) {
			tex = m_tex1;
		}
		else {
			tex = m_tex2;
		}
		int i = 0;
		if ((m_numFlakes & ~1) > 0) {
			do {
				sUnk0x67a318Node* node = *flake;
				FUN_0046e650(&node->m_unk0x00);
				(*flake)->m_unk0x1c = color;
				(*flake)->m_unk0x48 = 2;
				float z = FUN_0046d9e0();
				float y = FUN_0046d9e0();
				float x = FUN_0046d9e0();
				node = *flake;
				node->m_unk0x10 = m_pos;
				flake++;
				node = flake[-1];
				node->m_unk0x38 = 0.5f;
				node->m_unk0x3c = 0.5f;
				flake[-1]->m_unk0x34 = 0.04f;
				node = flake[-1];
				node->m_unk0x20 = sUnk0x67a318Tex(tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
				node->m_unk0x10.m_x = x + node->m_unk0x10.m_x;
				node->m_unk0x10.m_y = y + node->m_unk0x10.m_y;
				node->m_unk0x10.m_z = z + node->m_unk0x10.m_z;
				i++;
			} while (i < (m_numFlakes >> 1));
		}
	}
}

// FUNCTION: LEGORACERS2 0x46e920
cWorldSnow::cWorldSnow(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_count(0)
{
	m_desc = *(sWorldSnowDesc*) p_desc;
}

// FUNCTION: LEGORACERS2 0x46e9b0
void cWorldSnow::FUN_004a2f10()
{
	int i;
	int detail = FUN_inline_EffectView()->m_unk0x4d0;
	float scale = 1.0f;
	cObjectList* list = cObjectList::FUN_004a2dd0();
	cObject::FUN_004a2f10();

	m_count = list->FUN_004ab1c0();
	if (m_count > 4) {
		m_count = 4;
	}

	if (m_count != 0) {
		int perCamera = m_desc.m_numFlakes / m_count;
		m_desc.m_numFlakes = perCamera;
		if (detail <= 6) {
			scale = 1.0f - (float) (6 - detail) * 0.15f;
		}
		else if (detail >= 8) {
			scale = (float) (detail - 8) * 0.2f + 1.0f;
		}
		m_desc.m_numFlakes = FUN_inline_FloatToInt((float) perCamera * scale);

		for (i = 0; i < m_count; i++) {
			cSnow* snow = new cSnow(&m_desc, list->FUN_004ab220(i));
			m_snow[i] = snow;
			snow->VTable0x00();
		}
	}
}

// Slot 6 is 0x46d6f0 in the rain unit (the same code serves both classes).
int cWorldSnow::VTable0x18(float p_time)
{
	int i;
	for (i = 0; i < m_count; i++) {
		m_snow[i]->VTable0x04();
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x46ead0
void cWorldSnow::FUN_004aa790()
{
	int i;
	for (i = 0; i < m_count; i++) {
		m_snow[i]->VTable0x08();
	}
}

// FUNCTION: LEGORACERS2 0x46eb00
void cWorldSnow::FUN_004a2fe0()
{
	int i;
	for (i = m_count - 1; i >= 0; i--) {
		m_snow[i]->VTable0x10();
		if (m_snow[i] != 0) {
			delete m_snow[i];
		}
	}
	cObject::FUN_004a2fe0();
}

// 0x46eb40 / 0x46eb50: compiler-generated static initialiser of the factory below.
// GLOBAL: LEGORACERS2 0x571ba0
cWorldSnowFactory g_worldSnowFactory = cWorldSnowFactory("cWorldSnow");

// GLOBAL: LEGORACERS2 0x54714c
cObjectFactory* g_unk0x54714c = &g_worldSnowFactory;

// FUNCTION: LEGORACERS2 0x46eb70
cObject* cWorldSnowFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cWorldSnow(p_desc);
}
