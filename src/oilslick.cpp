#include "oilslick.h"

#include "maths.h"
#include "flare.h" // FUN_inline_FloatToInt

// Unit 0x4888a0-0x489060. 0x4888a0/0x4888b0 are the maths.h initialiser; 0x4888c0 (g_noName),
// 0x4888e0, 0x488910 and 0x488940 are further dynamic initialisers.

// GLOBAL: LEGORACERS2 0x5758e8
static sName24 g_noName("noname");

static const float k_unk0x548ae4 = 0.5f;
static const float k_unk0x53390c = 0.25f;

// GLOBAL: LEGORACERS2 0x5758dc
static float g_unk0x5758dc = 1.0f / k_unk0x548ae4;

// GLOBAL: LEGORACERS2 0x5758e0
static float g_unk0x5758e0 = 1.0f / k_unk0x53390c;

// GLOBAL: LEGORACERS2 0x533910
static const float k_unk0x533910 = 20.0f;

// GLOBAL: LEGORACERS2 0x533914
static const float k_unk0x533914 = 10.0f;

// GLOBAL: LEGORACERS2 0x533918
static const float k_unk0x533918 = 3.5f;

// GLOBAL: LEGORACERS2 0x5758d8
static float g_unk0x5758d8 = k_unk0x533918 * k_unk0x533918;

// FUNCTION: LEGORACERS2 0x488970
cOilSlick::cOilSlick(sGeneralMobileDesc* p_desc)
	: cPickup(p_desc)
{
	m_unk0x180 = 8;
}

// FUNCTION: LEGORACERS2 0x4889e0
int cOilSlick::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x4889f0
void cOilSlick::FUN_004a2f10()
{
	if (!(m_flags & 0x800000)) {
		m_unk0x194 = g_unk0x549dfc->FUN_004c0b70("game data\\common\\effects\\common\\textures\\oilslick.tga", 0, -1, 1, 1);
	}

	cPickup::FUN_004a2f10();
	sOilColour col;
	col.m_r = col.m_g = col.m_b = col.m_a = FUN_inline_FloatToInt(255.0f);
	m_quad.m_unk0x0c = m_unk0x194;
	m_quad.m_v[1].m_uv[0].m_x = 1.0f;
	m_quad.m_v[3].m_uv[0].m_x = 1.0f;
	m_quad.m_v[2].m_uv[0].m_y = 1.0f;
	m_quad.m_v[3].m_uv[0].m_y = 1.0f;
	m_quad.m_v[0].m_uv[0].m_x = 0;
	m_quad.m_v[2].m_uv[0].m_x = 0;
	m_quad.m_v[0].m_uv[0].m_y = 0;
	m_quad.m_v[1].m_uv[0].m_y = 0;
	m_quad.m_unk0x04 = 5;
	m_quad.m_v[0].m_colour = col;
	m_quad.m_v[1].m_colour = col;
	m_quad.m_v[2].m_colour = col;
	m_quad.m_v[3].m_colour = col;

	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}

	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}

	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
}

// FUNCTION: LEGORACERS2 0x488b00
void cOilSlick::VTable0x58(int p_a)
{
	cPickup::VTable0x58(p_a);
	m_state = 3;
}

// FUNCTION: LEGORACERS2 0x488b20
void cOilSlick::VTable0x5c()
{
	m_state = 4;
	m_unk0x188 = 1;
	if (m_flags & 4) {
		m_flags &= ~4;
	}

	if (m_flags & 8) {
		m_flags &= ~8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}

	if (!FUN_00488d90()) {
		VTable0x60();
	}
}

// FUNCTION: LEGORACERS2 0x488b70
void cOilSlick::VTable0x60()
{
	cPickup::VTable0x60();
	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}

	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
}

// FUNCTION: LEGORACERS2 0x488bb0
int cOilSlick::VTable0x18(float p_dt)
{
	int result = cPickup::VTable0x18(p_dt);
	if (m_state >= 4) {
		switch (m_unk0x188) {
		case 2:
			p_dt = p_dt + m_timer;
			m_timer = p_dt;
			if (p_dt > k_unk0x533910 - k_unk0x533914) {
				sOilColour col;
				p_dt = (1.0f - (1.0f / k_unk0x533910) * (p_dt - k_unk0x533914)) * 255.0f;
				col.m_r = col.m_g = col.m_b = col.m_a = FUN_inline_FloatToInt(p_dt);
				m_quad.m_v[0].m_colour = col;
				m_quad.m_v[1].m_colour = col;
				m_quad.m_v[2].m_colour = col;
				m_quad.m_v[3].m_colour = col;
				if (m_timer >= k_unk0x533910) {
					VTable0x60();
				}
			}
			break;
		default:
			m_timer = 0;
			m_unk0x188 = 2;
		}

		int count = g_unk0x53e3c0->m_unk0x18;
		if (count > 0) {
			int i;
			for (i = 0; i < count; i++) {
				cBonusKart* kart = g_unk0x53e3c0->m_unk0x28[i];
				if (kart->m_unk0xdc == 1 && (int) kart != m_unk0x190) {
					sVec3 p = *kart->m_unk0x1e8->m_body.VTable0x14();
					float dx = p.m_x - m_unk0x208.m_x;
					float dy = p.m_y - m_unk0x208.m_y;
					p.m_z -= m_unk0x208.m_z;
					if ((p.m_z * p.m_z) + ((dy * dy) + (dx * dx)) <= g_unk0x5758d8 && kart->m_unk0x110 < 1.0f) {
						kart->m_unk0x110 = 1.0f;
					}
				}
			}
		}

		result = 1;
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x488d60
void cOilSlick::VTable0x30()
{
	if (m_state == 4 && m_unk0x188 != 1) {
		g_unk0x549dfc->m_unk0x7c->VTable0x00(3, 0, &m_quad, 100);
	}
}

// GLOBAL: LEGORACERS2 0x52f2f0
static const float k_zero = 0.0f;

// GLOBAL: LEGORACERS2 0x52f3c8
static const float k_unk0x52f3c8 = 0.1f;

// FUNCTION: LEGORACERS2 0x488d90
int cOilSlick::FUN_00488d90()
{
	cOilOwner* owner = (cOilOwner*) m_unk0x190;
	sVec3 from = *owner->VTable0x54();
	if (owner->m_unk0x64 != 1 && owner->m_unk0x64 != 5) {
		return 0;
	}

	if (!(owner->m_unk0x1f8->m_unk0x214 & 8)) {
		return 0;
	}

	if (!g_unk0x53e3c0->m_unk0x48) {
		return 0;
	}

	sVec3 to = from;
	sVec3 n;
	FUN_004c4200(&from, &to, &n);

	m_unk0x208 = n;
	m_unk0x208.m_x *= k_unk0x52f3c8;
	m_unk0x208.m_y *= k_unk0x52f3c8;
	m_unk0x208.m_z *= k_unk0x52f3c8;
	m_unk0x208.m_x = to.m_x + m_unk0x208.m_x;
	m_unk0x208.m_y = to.m_y + m_unk0x208.m_y;
	m_unk0x208.m_z = to.m_z + m_unk0x208.m_z;
	float t = 1.0f;
	float f = k_zero;
	m_unk0x214 = n;
	if (n.m_y == k_zero) {
		t = 0;
		f = 1.0f;
	}

	float a = -(n.m_x * f);
	float b = f * n.m_z - t * n.m_y;
	float c = n.m_x * t;
	float x = (a * n.m_y - c * n.m_z) * k_unk0x533918;
	float y = k_unk0x533918 * (n.m_z * b - a * n.m_x);
	float z = k_unk0x533918 * (c * n.m_x - b * n.m_y);
	m_quad.m_v[3].m_x = x;
	m_quad.m_v[3].m_y = y;
	m_quad.m_v[3].m_z = z;
	m_quad.m_v[0].m_x = x * -1.0f;
	m_quad.m_v[0].m_y = y * -1.0f;
	m_quad.m_v[0].m_z = z * -1.0f;
	m_quad.m_v[2].m_x = b * k_unk0x533918;
	m_quad.m_v[2].m_y = c * k_unk0x533918;
	m_quad.m_v[2].m_z = a * k_unk0x533918;
	m_quad.m_v[1].m_x = b * k_unk0x533918 * -1.0f;
	m_quad.m_v[1].m_y = c * k_unk0x533918 * -1.0f;
	m_quad.m_v[1].m_z = a * k_unk0x533918 * -1.0f;

	int i;
	for (i = 0; i < 4; i++) {
		m_quad.m_v[i].m_x = m_quad.m_v[i].m_x + m_unk0x208.m_x;
		m_quad.m_v[i].m_y = m_unk0x208.m_y + m_quad.m_v[i].m_y;
		m_quad.m_v[i].m_z = m_quad.m_v[i].m_z + m_unk0x208.m_z;
	}

	return 1;
}
