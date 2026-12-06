#include "speedconv.h"
#include "gamestatics.h"
#include "oilslick.h"

#include "maths.h"
#include "objflags.h"
#include "flare.h" // FUN_inline_FloatToInt

// Unit 0x4888a0-0x489060. 0x4888a0/0x4888b0 are the maths.h initialiser; 0x4888c0 (NoName),
// 0x4888e0, 0x488910 and 0x488940 are further dynamic initialisers.

// GLOBAL: LEGORACERS2 0x533910
static const float k_unk0x533910 = 20.0f;

// GLOBAL: LEGORACERS2 0x533914
static const float k_unk0x533914 = 10.0f;

// GLOBAL: LEGORACERS2 0x533918
float k_unk0x533918 = 3.5f; // external linkage: stores through pointers may alias it, so `s` is read once

// GLOBAL: LEGORACERS2 0x5758d8
static float g_unk0x5758d8 = k_unk0x533918 * k_unk0x533918;


// Same code as cWeaponIcespikes::ShutDownObject (0x485f90), which the original's vtable shares.
// FUNCTION: LEGORACERS2 0x485f90 FOLDED
void cWeaponOilslick::ShutDownObject()
{
	cLegoWeapon::ShutDownObject();
	g_renderer->UnloadTexture(m_unk0x194, 1);
}
// FUNCTION: LEGORACERS2 0x488970
cWeaponOilslick::cWeaponOilslick(sGeneralMobileDesc* p_desc)
	: cLegoWeapon(p_desc)
{
	m_unk0x180 = 8;
}

// FUNCTION: LEGORACERS2 0x4889f0
void cWeaponOilslick::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		m_unk0x194 = g_renderer->LoadTexture("game data\\common\\effects\\common\\textures\\oilslick.tga", 0, -1, 1, 1);
	}

	cLegoWeapon::InitialiseObject();
	sOilColour col;
	col.m_r = col.m_g = col.m_b = col.m_a = FUN_inline_FloatToInt(255.0f);
	sOilQuad& q = m_quad;
	q.m_unk0x0c = m_unk0x194;
	q.m_v[1].m_uv[0].m_x = 1.0f;
	q.m_v[3].m_uv[0].m_x = 1.0f;
	q.m_v[2].m_uv[0].m_y = 1.0f;
	q.m_v[3].m_uv[0].m_y = 1.0f;
	q.m_v[0].m_uv[0].m_x = 0;
	q.m_v[2].m_uv[0].m_x = 0;
	q.m_v[0].m_uv[0].m_y = 0;
	q.m_v[1].m_uv[0].m_y = 0;
	q.m_unk0x04 = 5;
	q.m_v[0].m_colour = col;
	q.m_v[1].m_colour = col;
	q.m_v[2].m_colour = col;
	q.m_v[3].m_colour = col;

	FUN_inline_SetFlagNotify(&m_flags, 8);

	FUN_inline_SetFlag(&m_flags, 4);

	FUN_inline_SetFlag(&m_flags, 2);
}

// FUNCTION: LEGORACERS2 0x488b00 FOLDED
void cWeaponOilslick::ActivateWeapon(int p_a)
{
	cLegoWeapon::ActivateWeapon(p_a);
	m_state = 3;
}

// FUNCTION: LEGORACERS2 0x488b20
void cWeaponOilslick::UseWeapon()
{
	m_state = 4;
	m_unk0x188 = 1;
	FUN_inline_ClearFlag(&m_flags, 4);

	FUN_inline_ClearFlagNotify(&m_flags, 8);

	if (!DropASplat()) {
		DeactivateWeapon();
	}
}

// FUNCTION: LEGORACERS2 0x488b70
void cWeaponOilslick::DeactivateWeapon()
{
	cLegoWeapon::DeactivateWeapon();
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

// Colours the four corners of the slick's quad (through the quad's own pointer, Q6).
static inline void FUN_inline_SetQuadColour(sOilQuad* p_quad, sOilColour p_col)
{
	p_quad->m_v[0].m_colour = p_col;
	p_quad->m_v[1].m_colour = p_col;
	p_quad->m_v[2].m_colour = p_col;
	p_quad->m_v[3].m_colour = p_col;
}

// FUNCTION: LEGORACERS2 0x488bb0
int cWeaponOilslick::UpdateObject(float p_dt)
{
	int result = cLegoWeapon::UpdateObject(p_dt);
	if (m_state >= 4) {
		switch (m_unk0x188) {
		case 2:
			p_dt = p_dt + m_timer;
			m_timer = p_dt;
			if (p_dt > k_unk0x533910 - k_unk0x533914) {
				sOilColour col;
				p_dt = (1.0f - (1.0f / k_unk0x533910) * (p_dt - k_unk0x533914)) * 255.0f;
				col.m_r = col.m_g = col.m_b = col.m_a = FUN_inline_FloatToInt(p_dt);
				FUN_inline_SetQuadColour(&m_quad, col);
				if (m_timer >= k_unk0x533910) {
					DeactivateWeapon();
				}
			}
			break;
		default:
			m_timer = 0;
			m_unk0x188 = 2;
		}

		int count = gpRaceData->m_count;
		if (count > 0) {
			int i;
			for (i = 0; i < count; i++) {
				cBonusKart* kart = gpRaceData->m_karts[i];
				if (kart->m_unk0xdc == 1 && (int) kart != (int) m_unk0x190) {
					Vector p = *kart->m_unk0x1e8->GetPos();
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
void cWeaponOilslick::Render()
{
	if (m_state == 4 && m_unk0x188 != 1) {
		g_renderer->m_unk0x7c->VTable0x00(3, 0, (cRenderGroup*) &m_quad, 100);
	}
}

// FUNCTION: LEGORACERS2 0x488d90
int cWeaponOilslick::DropASplat()
{
	Vector n;
	Vector hit;
	cOilOwner* src = (cOilOwner*) m_unk0x190;
	Vector from = *src->VTable0x54();
	hit = from;
	Vector& u = from;
	Vector w;
	cOilOwner* owner = (cOilOwner*) m_unk0x190; // match-only: only the first state read goes through the copy (IL search, b366)
	if (owner->m_unk0x64 != 1 && ((cOilOwner*) m_unk0x190)->m_unk0x64 != 5) {
		return 0;
	}

	if (!(((cOilOwner*) m_unk0x190)->m_unk0x1f8->m_unk0x214 & 8)) {
		return 0;
	}

	if (!gpRaceData->m_unk0x48) {
		return 0;
	}

	((cUnk0x4c4200*) gpRaceData->m_unk0x48)->GetSupportPoint(&from, &hit, &n);

	Vector* pos = &m_unk0x208;
	*pos = n;
	m_unk0x208 *= 0.1f;
	m_unk0x208 += hit;
	w.m_z = 1.0f;
	w.m_y = 0.0f;
	m_unk0x214 = n;
	if (n.m_y == 0.0f) {
		w.m_y = 1.0f;
		w.m_z = 0.0f;
	}

	u.m_z = -(n.m_x * w.m_y);
	float wz = w.m_z;
	float wy = w.m_y;
	float nz = n.m_z; // match-only: wz / wy / nz / src renumber X16 symbol ids (rsm1, ilsolve)
	u.m_x = wy * nz - wz * n.m_y;
	u.m_y = n.m_x * w.m_z;
	w.FUN_inline_Cross(n, u);
	w *= k_unk0x533918;
	u *= k_unk0x533918;
	m_quad.m_v[3].m_pos = w;
	w *= -1.0f;
	m_quad.m_v[0].m_pos = w;
	m_quad.m_v[2].m_pos = u;
	u *= -1.0f;
	m_quad.m_v[1].m_pos = u;

	int i;
	for (i = 0; i < 4; i++) {
		m_quad.m_v[i].m_pos += *pos;
	}

	return 1;
}
