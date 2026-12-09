#include "speedconv.h"
#include "smokeparticles.h"

#include "boulderspitter.h"
#include "flare.h" // g_unk0x55449c

#include <math.h>

// Static initialisers: 0x4700f0/0x470100 (2 pi, from maths.h).


// FUNCTION: LEGORACERS2 0x470110
void cEffectCarSmoke::Initialise()
{
	m_texture = gpRenderer->LoadTexture("game data\\common\\effects\\common\\textures\\smoke1.tga", 0, -1, 1, 1);
	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x470140
void cEffectCarSmoke::Shutdown()
{
	cParticle** slot = m_particles;
	for (int i = m_count; i > 0; i--) {
		g_unk0x67a318.FreeParticle(*slot);
		*slot = 0;
		slot++;
	}

	m_count = 0;
	gpRenderer->UnloadTexture(m_texture, 1);
}

// FUNCTION: LEGORACERS2 0x470190
int cEffectCarSmoke::Update()
{
	cEffectWind* camera = g_unk0x55449c->m_unk0x5c;
	Vector oldPos = camera->m_OldWindVel;
	Vector newPos = camera->m_pos;

	cParticle** slot = m_particles;
	for (int i = 0; i < m_count; i++) {
		cParticle* node = *slot;

		Vector d = node->m_unk0x00;
		float grownA = node->m_unk0x38 + 0.005f;
		float grownB = node->m_unk0x3c + 0.005f;
		node->m_unk0x38 = grownA;
		node->m_unk0x3c = grownB;
		d -= oldPos;
		d += newPos;
		node->m_unk0x00 = d;

		if (node->m_userInts[2] == 1) {
			node->m_userFloats[0] = node->m_userFloats[0] - cUnk0x54::PhysicsDeltaTime;
			if (node->m_userFloats[0] <= 0.0f) {
				node->m_userInts[2] = 2;
				node->m_userFloats[0] = node->m_userFloats[1];
			}
		}
		else if (node->m_userInts[2] == 2) {
			float t = node->m_userFloats[0] - cUnk0x54::PhysicsDeltaTime;
			node->m_userFloats[0] = t;
			if (t <= 0.0f) {
				m_count--;
				*slot = m_particles[m_count];
				g_unk0x67a318.FreeParticle(node);
				continue;
			}

			sSmokeColor c;
			c.m_value = node->m_unk0x0c;
			float scaled = (t / node->m_userFloats[1]) * 255.0f;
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
void cEffectCarSmoke::Render()
{
	if (m_count != 0) {
		gpRenderer->m_caches[0]->VTable0x00(4, 0, this, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4703b0
void cEffectCarSmoke::RenderDirectly(void* p_a)
{
	cParticle** slot = m_particles;

	gpRenderer->VTable0x124(5);
	cParticle* first = *slot;
	gpRenderer->VTable0x144(first->m_unk0x20.m_page, first->m_unk0x48, first->FUN_inline_GetXSize(), first->FUN_inline_GetMaxSize());

	for (int i = 0; i < m_count; i++, slot++) {
		gpRenderer->VTable0x148(**slot);
	}

	gpRenderer->VTable0x124(6);
}

// FUNCTION: LEGORACERS2 0x470430
int cEffectCarSmoke::StartSmokeParticle(Vector* p_pos, float p_life, unsigned int p_color)
{
	int count = m_count;
	if (count == 0x100) {
		return 0;
	}

	cParticle* node = g_unk0x67a318.GetParticle();
	if (node == 0) {
		return 0;
	}

	m_particles[m_count] = node;
	m_count++;

	cRandom* random = cRandom::GetRandomWrapper();
	float size = random->m_float1.rand() * 0.5f;
	node->m_unk0x1c = p_color;
	node->m_unk0x0c = p_color;
	node->m_unk0x10 = *p_pos;
	node->m_unk0x48 = 2;
	size = size + 0.5f;
	node->m_unk0x38 = size;
	node->m_unk0x3c = size;
	node->m_unk0x34 = 1.0f / 3.0f;

	node->m_unk0x20 = cTextureRect(m_texture, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));

	cEffectsManager* effects = g_unk0x55449c;
	Vector* offset = effects->m_unk0x5c->GetGust(3.0f);
	Vector v = *offset;
	v.m_y = v.m_y + 0.01f;
	node->m_unk0x00 = v;

	if (p_life == 0.0f) {
		float r = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01();
		node->m_userFloats[1] = 3.0f;
		node->m_userInts[2] = 2;
		node->m_userFloats[0] = r * 4.0f + 2.0f;
		return 1;
	}

	node->m_userFloats[1] = p_life;
	float half = p_life * 0.5f;
	float r = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01();
	node->m_userInts[2] = 2;
	float t = r * half;
	node->m_userFloats[0] = t + half;
	return 1;
}

// FUNCTION: LEGORACERS2 0x470630
void cEffectCarSmoke::MakeSmokeCloud(Vector* p_center)
{
	float angle = 0.0f;
	float step = (g_pi + g_pi) * 0.015625f;
	for (int i = 0x40; i != 0; i--) {
		Vector pos = *p_center;
		pos.m_x = sinf(angle) * 3.0f + pos.m_x;
		pos.m_z = cosf(angle) * 3.0f + pos.m_z;
		StartSmokeParticle(&pos, 0.0f, 0x7f7f7f7f);
		angle = step + angle;
	}
}

// FUNCTION: LEGORACERS2 0x4706d0
int cEffectCarSmoke::FUN_004706d0(Vector* p_pos, float p_life, unsigned int p_color)
{
	return StartSmokeParticle(p_pos, p_life, p_color);
}
