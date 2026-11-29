#include "speedconv.h"
#include "maths.h"

#include "worldsnow.h"

#include "memmanager.h"
#include "model.h"
#include "profile.h" // cUnk0x40b840
#include "random.h"
#include "reverb.h"

#include <math.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x46d7d0 / 0x46d7e0, DOUBLE_PI at 0x571b98).

extern float g_unk0x579128; // frame time scale (mobilebody.cpp)

static const float c_snowPi = 3.1415927f;

// The same step as FUN_inline_Rand, spelled through the wrapper pointer (b331: the spin draw of 0x46d880 reads the
// generator fields at [wrapper + 0x14 + k] directly; the member-function form adds `add eax, 0x14` first).
inline float FUN_inline_RandDirect()
{
	cRandom* r = GetRandomWrapper();
	r->m_float1.m_seed = r->m_float1.m_seed * r->m_float1.m_mul + r->m_float1.m_add;
	unsigned int bits = (r->m_float1.m_seed & r->m_float1.m_mask) | *(unsigned int*) &r->m_float1.m_scale;
	return *(float*) &bits;
}

// Next random value in [1, 2) from the second generator of the global random object.
inline float FUN_inline_Rand()
{
	return GetRandomWrapper()->m_float1.FUN_inline_Next();
}

// 0x43bcb0 (goldenbrick.cpp): random value in [0, 1) from a cRandomFloat. Called out of line here.
// PS2: cRandomWrapper::GetNonCriticalRandFloat(), a wrapper member. The wrapper is bound to a symbol (the
// member's `this`; here the local r), so &r->m_float1 is an address: `lea ecx, [eax + 0x14]` (res11 AM1).
inline float FUN_inline_Rand0()
{
	cRandom* r = GetRandomWrapper();
	return r->m_float1.rand();
}

// The camera's body (cMobilePhysics base at +0x58), without the null test of a base-class conversion.
inline cMobilePhysics* FUN_inline_SnowBody(cCamera* p_camera)
{
	return (cMobilePhysics*) ((char*) p_camera + 0x58);
}

// Vector sum with the first operand copied by value (the original copies it into a temporary first).
inline Vector FUN_inline_SnowAdd(Vector p_a, const Vector& p_b)
{
	p_a += p_b;
	return p_a;
}

// A vector built in place (argument temporary).
struct sSnowVec3C : public Vector {
	sSnowVec3C(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// Length from three components passed by value (the original keeps them on the FPU).
inline float FUN_inline_SnowLength(float p_x, float p_y, float p_z)
{
	return (float) sqrt((p_x * p_x + p_y * p_y) + p_z * p_z);
}


// 4 copies of one byte (the colour of a flake or a lens sprite).
// A grey colour word built in place (the original stores the alpha byte first for the flakes' colour and the
// bytes in order for the lens sprites', and passes / reloads the object itself).
struct sSnowFlakeColor {
	sSnowFlakeColor(unsigned char p_v)
	{
		m_c[3] = p_v;
		m_c[0] = p_v;
		m_c[1] = p_v;
		m_c[2] = p_v;
	}
	unsigned char m_c[4];
};

struct sSnowLensColor {
	sSnowLensColor(unsigned char p_v)
	{
		m_c[0] = p_v;
		m_c[1] = p_v;
		m_c[2] = p_v;
		m_c[3] = p_v;
	}
	unsigned char m_c[4];
};

inline unsigned int FUN_inline_Grey(unsigned char p_value)
{
	unsigned int color;
	((unsigned char*) &color)[3] = p_value;
	((unsigned char*) &color)[0] = p_value;
	((unsigned char*) &color)[1] = p_value;
	((unsigned char*) &color)[2] = p_value;
	return color;
}

// cOverlay::SetAngle stores one 4-byte value (here a rotation in radians).
inline void FUN_inline_SetSpriteSpin(cOverlay* p_sprite, float p_spin)
{
	p_sprite->SetAngle(p_spin);
}

// The spin currently stored in a sprite.
inline float FUN_inline_GetSpriteSpin(cOverlay* p_sprite)
{
	return *(float*) ((char*) p_sprite + 0x44);
}


// Slot 6 is 0x46d6f0 in the rain unit (the same code serves both classes).
// FUNCTION: LEGORACERS2 0x46d6f0 FOLDED
int cWorldSnowManager::VTable0x18(float p_time)
{
	int i;
	for (i = 0; i < m_count; i++) {
		m_snow[i]->VTable0x04();
	}
	return 0;
}
// FUNCTION: LEGORACERS2 0x46d7f0
float sSnowSlot::FUN_0046d7f0()
{
	float r = FUN_inline_Rand() - 1.0f;
	return (r - 0.1f) * 1.2f;
}

// FUNCTION: LEGORACERS2 0x46d830
cWorldSnow::cWorldSnow(sWorldSnowDesc* p_desc, cObject* p_owner) : m_flakes(0), m_numFlakes(0)
{
	m_numFlakes = p_desc->m_numFlakes & ~1;
	m_mode = p_desc->m_mode;
	m_owner = (cCamera*) p_owner;
}

// FUNCTION: LEGORACERS2 0x46d880
void sSnowSlot::FUN_0046d880(float p_aspect)
{
	float rnd = FUN_inline_Rand();
	float size = (rnd - 1.0f) * 0.03f + 0.05f;
	float y = FUN_0046d7f0();
	float x = FUN_0046d7f0();
	m_sprite->SetPosition(&sVec2(x, y));
	m_sprite->SetSize(&sVec2(size, size * p_aspect));

	FUN_inline_SetSpriteSpin(m_sprite, (FUN_inline_RandDirect() - 1.0f) * (c_snowPi + c_snowPi));

	m_life = FUN_inline_FloatToInt((FUN_inline_Rand() - 1.0f) * 100.0f + 150.0f);
	float r = FUN_inline_Rand() - 1.0f;
	m_cur = 0;
	m_age = 0;
	m_target = 0;
	m_spin = (r + r) - 1.0f;
}

// FUNCTION: LEGORACERS2 0x46d9e0
float cWorldSnow::FUN_0046d9e0()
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

// match-only: one more inline level around the clip pair gives the original's vector constructor
// iterator call (see sRainClip in worldrain.cpp).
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

// FUNCTION: LEGORACERS2 0x46da20
void cWorldSnow::Initialise()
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

	m_tex1 = FUN_inline_EffectView()->LoadTexture("game data\\arctic\\textures\\snowflakes\\snowflake1.tga", 0, -1, 1, 1);
	m_tex2 = FUN_inline_EffectView()->LoadTexture("game data\\arctic\\textures\\snowflakes\\snowflake2.tga", 0, -1, 1, 1);

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_flakes = (cParticle**) mm->GetMemory(m_numFlakes * 4, "Snow particles");

	// Take the flakes from the pool; an odd number is trimmed so that both halves are equal.
	int got;
	for (got = 0; got < m_numFlakes; got++) {
		cParticle* node = g_unk0x67a318.GetParticle();
		if (node == 0) {
			break;
		}
		m_flakes[got] = node;
	}
	if (got & 1) {
		got--;
		g_unk0x67a318.FreeParticle(m_flakes[got]);
	}
	m_numFlakes = got;
	SetupParticles();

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
		m_slots[i].m_sprite = g_overlayManager.GetOverlay((sOverlaySpriteDesc*) &desc);
		m_slots[i].m_sprite->SetVisibility(0);
		m_slots[i].m_active = 0;
	}
}

// Third column of a matrix (the body's forward axis) by value.
static inline sVec3C FUN_inline_Column2(const Matrix& p_m)
{
	return sVec3C(p_m.m_m[0][2], p_m.m_m[1][2], p_m.m_m[2][2]);
}

// FUNCTION: LEGORACERS2 0x46dcd0
int cWorldSnow::VTable0x04()
{
	int i;
	int spawn = 0;
	Vector hi = m_pos;
	Vector lo = m_pos;
	Vector oldVel = m_vel;

	if (g_unk0x67bafc != 0) {
		m_outside = ((int*) g_unk0x67bafc)[3] != 1;
	}

	int fade = 0;
	if (m_outside == 1) {
		m_outside = g_unk0x5544bc->IsOutsideAllAreas(m_owner);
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

	sSnowFlakeColor color((unsigned char) FUN_inline_FloatToInt(m_intensity * 255.0f));

	hi.m_x += 25.0f;
	hi.m_y += 25.0f;
	hi.m_z += 25.0f;
	lo.m_x -= 25.0f;
	lo.m_y -= 25.0f;
	lo.m_z -= 25.0f;

	if (m_gustTimer == -300) {
		if (FUN_inline_Rand0() > 0.995f) {
			cRandom* r;		// one declaration for both arms (sibling twins merged; res5, ilsolve E1)
			if (m_mode == 1) {
				r = GetRandomWrapper();
				m_gust = sVec3C((FUN_inline_Rand0() - 0.5f) * 0.2f, -0.15f, (r->m_float1.rand() - 0.5f) * 0.2f);
			}
			else {
				r = GetRandomWrapper();
				m_gust = sVec3C((FUN_inline_Rand0() - 0.5f) * 0.2f, -0.1f, (r->m_float1.rand() - 0.5f) * 0.2f);
			}
			m_gust -= m_vel;
			m_gustTimer = 200;
			m_gust *= 0.005f;
		}
	}
	else {
		m_gustTimer--;
		if (0 < m_gustTimer) {
			m_vel += m_gust;
		}
	}

	// Keep the flakes in the box around the camera and move them.
	if (m_intensity > 0.0f) {
		cParticle** flake = m_flakes;
		for (i = 0; i < m_numFlakes; i++, flake++) {
			cParticle* node = *flake;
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
			node->m_unk0x00 -= oldVel;
			node->m_unk0x00 += m_vel;
			node = *flake;
			node->m_unk0x10 += node->m_unk0x00;
			(*flake)->m_unk0x1c = *(unsigned int*) &color;
		}
	}

	if (m_owner != 0) {
		Vector delta = *FUN_inline_SnowBody(m_owner)->GetPos();
		delta -= m_prevPos;
		m_prevPos = *FUN_inline_SnowBody(m_owner)->GetPos();
		float dx = delta.m_x;
		float dy = delta.m_y;
		float dz = delta.m_z;
		float speed = FUN_inline_SnowLength(dx, dy, dz);
		Matrix m = *FUN_inline_SnowBody(m_owner)->GetMatrix();
		sVec3C fwd = FUN_inline_Column2(m);

		if (speed > 0.005f) {
			if ((delta.m_y * fwd.m_y + delta.m_z * fwd.m_z) + delta.m_x * fwd.m_x > 0.0f) {
				float r = FUN_inline_Rand();
				r -= 1.0f;		// opsplit (ilsolve E11): optimizer-temp parity orders the later inline imuls (res11)
				if (r > 1.0f - (speed < 1.0f ? speed : 1.0f) * 0.5f) {
					spawn = 1;
				}
			}
		}
		else if ((fwd.m_z * m_vel.m_z + fwd.m_y * m_vel.m_y) + fwd.m_x * m_vel.m_x < 0.0f) {
			if (FUN_inline_Rand() - 1.0f > 0.95f) {
				spawn = 1;
			}
		}
	}

slots:
	for (i = 0; i < 15; i++) {
		sSnowSlot* s = &m_slots[i];
		if (s->m_active == 1) {
			fade = s->m_age;		// the age reuses `fade` (one variable in the original; res5, ilsolve E1)
			s->m_age = fade + 1;
			if (fade >= 0x1e) {
				float v = (FUN_inline_Rand() - 1.0f) * 0.8f;
				s->m_target = FUN_inline_FloatToInt(v) + 2;
				s->m_age = 0;
			}
			if (s->m_cur < s->m_target) {
				s->m_cur++;
			}
			else if (s->m_cur > s->m_target) {
				s->m_cur--;
			}

			sVec2 move(0.0f, (float) s->m_cur * 0.000125f);
			s->m_sprite->MovePosition(&move);
			FUN_inline_SetSpriteSpin(s->m_sprite,
									 (0.00390625f * (float) s->m_cur) * s->m_spin + FUN_inline_GetSpriteSpin(s->m_sprite));

			s->m_life--;
			if (s->m_life <= 0) {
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

		s->m_sprite->SetColour((unsigned int*) &sSnowLensColor((unsigned char) s->m_life));
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x46e340
void cWorldSnow::VTable0x08()
{
	int i;
	if (m_owner != gpCurrentCamera) {
		for (i = 0; i < 15; i++) {
			m_slots[i].m_sprite->SetVisibility(0);
		}
	}
	else {
		for (i = 0; i < 15; i++) {
			m_slots[i].m_sprite->SetVisibility(m_slots[i].m_active);
		}
		cUnk0x549dfcEffectView* view2 = FUN_inline_EffectView();
		view2->m_unk0x7c->VTable0x00(4, 0, this, 1);
	}
}

// FUNCTION: LEGORACERS2 0x46e3a0
void cWorldSnow::VTable0x0c(int p_a)
{
	if (0 < m_numFlakes) {
		int i;
		Matrix* matrix = FUN_inline_SnowBody(m_owner)->GetMatrix();
		sSnowVec3C ahead(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
		ahead *= 25.0f;
		Vector center = FUN_inline_SnowAdd(*FUN_inline_SnowBody(m_owner)->GetPos(), ahead);
		Vector moved = m_pos;
		m_pos = center;
		moved -= center;
		if ((float) sqrt(moved.FUN_00431ef0(moved)) > 12.5f) {
			SetupParticles();
		}

		if (m_intensity > 0.0f) {
			Quaternion identity;
			(Vector&) identity = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
			identity.m_w = 1.0f;
			g_renderer->VTable0x2c(&identity, &sSnowVec3C(0.0f, 0.0f, 0.0f));

			cParticle** flake = m_flakes;
			FUN_inline_EffectView()->VTable0x124(5);
			for (i = 0; i < 2; i++) {
				int tex;
				if (i == 0) {
					tex = m_tex1;
				}
				else {
					tex = m_tex2;
				}
				cParticle** end = flake + (m_numFlakes >> 1);
				cParticle* first = *m_flakes;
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
void cWorldSnow::VTable0x10()
{
	int i;
	for (i = 0; i < 15; i++) {
		m_slots[i].m_sprite->Free();
	}

	cParticle** flake = m_flakes;
	for (i = 0; i < m_numFlakes; i++, flake++) {
		g_unk0x67a318.FreeParticle(*flake);
	}
	m_numFlakes = 0;

	if (m_flakes != 0) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->Free(m_flakes);
	}
	m_flakes = 0;

	FUN_inline_EffectView()->UnloadTexture(m_tex2, 1);
	FUN_inline_EffectView()->UnloadTexture(m_tex1, 1);
}

// FUNCTION: LEGORACERS2 0x46e650
void cWorldSnow::FUN_0046e650(Vector* p_out)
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
void cWorldSnow::SetupParticles()
{
	int pass;
	unsigned int color = FUN_inline_Grey((unsigned char) FUN_inline_FloatToInt(m_intensity * 255.0f));

	if (g_unk0x67bafc != 0) {
		m_outside = ((int*) g_unk0x67bafc)[3] != 1;
	}
	if (m_outside == 1) {
		m_outside = g_unk0x5544bc->IsOutsideAllAreas(m_owner);
	}
	m_intensity = m_outside == 0 ? 0.0f : 1.0f;

	cParticle** flake = m_flakes;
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
				cParticle* node = *flake;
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
				flake[-1]->m_unk0x10 += sVec3C(x, y, z);
				flake[-1]->m_unk0x20 = sUnk0x67a318Tex(tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
				i++;
			} while (i < (m_numFlakes >> 1));
		}
	}
}

// FUNCTION: LEGORACERS2 0x46e920
cWorldSnowManager::cWorldSnowManager(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_count(0)
{
	m_desc = *(sWorldSnowDesc*) p_desc;
}

// FUNCTION: LEGORACERS2 0x46e9b0
void cWorldSnowManager::InitialiseObject()
{
	int i;
	int detail = FUN_inline_EffectView()->m_unk0x4d0;
	float scale = 1.0f;
	cObjectList* list = cObjectList::GetpObjList();
	cObject::InitialiseObject();

	m_count = list->GetNumWorldCameras();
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
			cWorldSnow* snow = new cWorldSnow(&m_desc, list->GetWorldCamera(i));
			m_snow[i] = snow;
			snow->Initialise();
		}
	}
}

// FUNCTION: LEGORACERS2 0x46ead0 FOLDED
void cWorldSnowManager::Render()
{
	int i;
	for (i = 0; i < m_count; i++) {
		m_snow[i]->VTable0x08();
	}
}

// FUNCTION: LEGORACERS2 0x46eb00
void cWorldSnowManager::ShutDownObject()
{
	int i;
	for (i = m_count - 1; i >= 0; i--) {
		m_snow[i]->VTable0x10();
		if (m_snow[i] != 0) {
			delete m_snow[i];
		}
	}
	cObject::ShutDownObject();
}

// 0x46eb40 / 0x46eb50: compiler-generated static initialiser of the factory below.
// GLOBAL: LEGORACERS2 0x571ba0
cRegisterWorldSnow g_worldSnowFactory = cRegisterWorldSnow("cWorldSnow");

// GLOBAL: LEGORACERS2 0x54714c
cObjectFactory* g_unk0x54714c = &g_worldSnowFactory;

