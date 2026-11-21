#include "oilslick.h"

#include "maths.h"
#include "flare.h" // FUN_inline_FloatToInt

// Unit 0x4888a0-0x489060. 0x4888a0/0x4888b0 are the maths.h initialiser; 0x4888c0 (g_noName),
// 0x4888e0, 0x488910 and 0x488940 are further dynamic initialisers.

// GLOBAL: LEGORACERS2 0x5758e8
static sName24 g_noName = sName24("noname");

// GLOBAL: LEGORACERS2 0x548ae4
static const float k_unk0x548ae4 = 0.5f;
// GLOBAL: LEGORACERS2 0x53390c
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
float k_unk0x533918 = 3.5f; // external linkage: stores through pointers may alias it, so `s` is read once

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
		m_unk0x194 = g_renderer->FUN_004c0b70("game data\\common\\effects\\common\\textures\\oilslick.tga", 0, -1, 1, 1);
	}

	cPickup::FUN_004a2f10();
	sOilColour col;
	col.m_r = col.m_g = col.m_b = col.m_a = FUN_inline_FloatToInt(255.0f);
	m_quad.m_unk0x0c = m_unk0x194;
	m_quad.m_v[1].m_uv[0].m_x = 1.0f;
	m_quad.m_v[3].m_uv[0].m_x = 1.0f;
	m_quad.m_v[2].m_uv[0].m_y = 1.0f;
	m_quad.m_v[3].m_uv[0].m_y = 1.0f;
	m_quad.m_v[2].m_uv[0].m_x = 0;
	m_quad.m_v[0].m_uv[0].m_x = 0;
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

// Same code as cIceCrystal::FUN_004a2fe0 (0x485f90), which the original's vtable shares.
void cOilSlick::FUN_004a2fe0()
{
	cPickup::FUN_004a2fe0();
	g_renderer->FUN_004c0ee0(m_unk0x194, 1);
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

		int count = g_unk0x53e3c0->m_count;
		if (count > 0) {
			int i;
			for (i = 0; i < count; i++) {
				cBonusKart* kart = g_unk0x53e3c0->m_karts[i];
				if (kart->m_unk0xdc == 1 && (int) kart != (int) m_unk0x190) {
					sVec3 p = *kart->m_unk0x1e8->GetPos();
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
void cOilSlick::FUN_004aa790()
{
	if (m_state == 4 && m_unk0x188 != 1) {
		g_renderer->m_unk0x7c->VTable0x00(3, 0, (sModelMesh*) &m_quad, 100);
	}
}

// FUNCTION: LEGORACERS2 0x488d90
int cOilSlick::FUN_00488d90()
{
	sVec3 n;
	sVec3 hit;
	sVec3 from = *((cOilOwner*) m_unk0x190)->VTable0x54();
	hit = from;
	sVec3& u = from;
	sVec3& w = hit;
	if (((cOilOwner*) m_unk0x190)->m_unk0x64 != 1 && ((cOilOwner*) m_unk0x190)->m_unk0x64 != 5) {
		return 0;
	}

	if (!(((cOilOwner*) m_unk0x190)->m_unk0x1f8->m_unk0x214 & 8)) {
		return 0;
	}

	if (!g_unk0x53e3c0->m_unk0x48) {
		return 0;
	}

	((cUnk0x4c4200*) g_unk0x53e3c0->m_unk0x48)->FUN_004c4200(&from, &hit, &n);

	sVec3* pos = &m_unk0x208;
	*pos = n;
	pos->m_x = pos->m_x * 0.1f;
	pos->m_y = pos->m_y * 0.1f;
	pos->m_z = pos->m_z * 0.1f;
	pos->m_x = hit.m_x + pos->m_x;
	pos->m_y = hit.m_y + pos->m_y;
	pos->m_z = hit.m_z + pos->m_z;
	hit.m_z = 1.0f;
	float f = 0.0f;
	m_unk0x214 = n;
	if (n.m_y == 0.0f) {
		hit.m_z = 0;
		f = 1.0f;
	}

	u.m_z = -(n.m_x * f);
	u.m_x = f * n.m_z - hit.m_z * n.m_y;
	u.m_y = n.m_x * hit.m_z;
	w.FUN_inline_Cross(n, u);
	float s = k_unk0x533918;
	w *= s;
	m_quad.m_v[3].m_pos = w;
	u *= s;
	w *= -1.0f;
	m_quad.m_v[0].m_pos = w;
	m_quad.m_v[2].m_pos = u;
	u *= -1.0f;
	m_quad.m_v[1].m_pos = u;

	int i;
	for (i = 0; i < 4; i++) {
		m_quad.m_v[i].m_pos.m_x = m_quad.m_v[i].m_pos.m_x + pos->m_x;
		m_quad.m_v[i].m_pos.m_y = pos->m_y + m_quad.m_v[i].m_pos.m_y;
		m_quad.m_v[i].m_pos.m_z = m_quad.m_v[i].m_pos.m_z + pos->m_z;
	}

	return 1;
}
