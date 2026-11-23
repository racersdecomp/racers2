// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x531038
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "flare.h"

// Parameters of a cFlare in its description (overlaying sPlacementDesc::m_rot).
struct sFlareParams {
	float m_size;        // 0x40
	unsigned char m_r;   // 0x44
	unsigned char m_g;   // 0x45
	unsigned char m_b;   // 0x46
	unsigned char m_a;   // 0x47
	int m_unk0x48;       // 0x48
};

// Parameters of a cFlareCircle in its description.
struct sFlareCircleParams {
	float m_radius;      // 0x40
	int m_count;         // 0x44
	float m_size;        // 0x48
	unsigned char m_r;   // 0x4c
	unsigned char m_g;   // 0x4d
	unsigned char m_b;   // 0x4e
	unsigned char m_a;   // 0x4f
	int m_unk0x50;       // 0x50
};

// Static initialisers: 0x43c5b0/0x43c5c0 (2 pi, from maths.h), 0x43c5d0/0x43c5e0 (cFlare
// factory), 0x43c720/0x43c730 (cFlareCircle factory).


// GLOBAL: LEGORACERS2 0x56ccf0
cRegisterFlare g_flareFactory = cRegisterFlare("cFlare");

// FUNCTION: LEGORACERS2 0x43c600
cObject* cRegisterFlare::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cFlare(p_desc);
}

// FUNCTION: LEGORACERS2 0x43c650
void cFlare::InitialiseObject()
{
	if (m_handle == -1) {
		sFlareDesc flare;
		sObjectDesc* desc = m_desc;
		sFlareParams* params = (sFlareParams*) &desc->m_placement.m_rot;
		flare.m_pos = desc->m_placement.m_pos;
		flare.m_size = params->m_size;
		flare.m_color.m_bytes.m_r = params->m_r;
		flare.m_color.m_bytes.m_g = params->m_g;
		flare.m_color.m_bytes.m_b = params->m_b;
		flare.m_color.m_bytes.m_a = params->m_a;
		flare.m_texture = params->m_unk0x48;
		cEffectFlares* list = g_unk0x55449c->m_unk0x84;
		m_handle = list->StartFlare(&flare);
	}

	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x43c6e0
void cFlare::ShutDownObject()
{
	cObject::ShutDownObject();

	if (m_handle != -1) {
		cUnk0x55449c* owner = g_unk0x55449c;
		if (owner) {
			cEffectFlares* list = owner->m_unk0x84;
			if (list) {
				list->StopFlare(m_handle);
			}
		}

		m_handle = -1;
	}
}

// GLOBAL: LEGORACERS2 0x56ccd0
cRegisterFlareCircle g_flareCircleFactory = cRegisterFlareCircle("cFlareCircle");

// FUNCTION: LEGORACERS2 0x43c750
cObject* cRegisterFlareCircle::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cFlareCircle(p_desc);
}

// FUNCTION: LEGORACERS2 0x43c7a0
void cFlareCircle::InitialiseObject()
{
	if (m_handles[0] == -1) {
		sObjectDesc* desc = m_desc;
		sFlareCircleParams* params = (sFlareCircleParams*) &desc->m_placement.m_rot;
		sFlareDesc flare;
		flare.m_size = params->m_size;
		flare.m_color.m_bytes.m_r = params->m_r;
		flare.m_color.m_bytes.m_g = params->m_g;
		flare.m_color.m_bytes.m_b = params->m_b;
		flare.m_color.m_bytes.m_a = params->m_a;
		flare.m_texture = params->m_unk0x50;

		int count = params->m_count;
		m_count = count;
		if (gpRenderer->m_unk0x4d0 < 7) {
			m_count = FUN_inline_FloatToInt((float) (gpRenderer->m_unk0x4d0 + 3) * count * 0.1f);
		}

		float step = (c_pi + c_pi) / m_count;
		float angle = 0.0f;
		for (int i = 0; i < m_count; i++, angle += step) {
			flare.m_pos = desc->m_placement.m_pos;
			flare.m_pos.m_x += cos(angle) * params->m_radius;
			flare.m_pos.m_z += sin(angle) * params->m_radius;
			cEffectFlares* list = g_unk0x55449c->m_unk0x84;
			m_handles[i] = list->StartFlare(&flare);
		}
	}

	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x43c8d0
void cFlareCircle::ShutDownObject()
{
	cObject::ShutDownObject();

	if (m_handles[0] != -1 && g_unk0x55449c && g_unk0x55449c->m_unk0x84) {
		for (int i = 0; i < m_count; i++) {
			g_unk0x55449c->m_unk0x84->StopFlare(m_handles[i]);
			m_handles[i] = -1;
		}
	}
}

// GLOBAL: LEGORACERS2 0x54220c
cObjectFactory* g_unk0x54220c = &g_flareFactory;

// GLOBAL: LEGORACERS2 0x542210
cObjectFactory* g_unk0x542210 = &g_flareCircleFactory;
