#include "speedconv.h"
#include "gamestatics.h"
#include "oilslick.h"
#include "unk447190.h"

#include "maths.h"
#include "objflags.h"
#include "flare.h" // FloatToInt
#include "terrain2.h"
#include "terrain.h"

// Unit 0x4888a0-0x489060. 0x4888a0/0x4888b0 are the maths.h initialiser; 0x4888c0 (NoName),
// 0x4888e0, 0x488910 and 0x488940 are further dynamic initialisers.

// GLOBAL: LEGORACERS2 0x533910
const float cWeaponOilslick::m_MaxOilTime = 20.0f;

// GLOBAL: LEGORACERS2 0x533914
const float cWeaponOilslick::m_FadeDownTime = 10.0f;

// GLOBAL: LEGORACERS2 0x533918
float cWeaponOilslick::m_SplatSize = 3.5f; // external linkage: stores through pointers may alias it, so `s` is read once

// GLOBAL: LEGORACERS2 0x5758d8
float cWeaponOilslick::m_SplatSizeSQ = cWeaponOilslick::m_SplatSize * cWeaponOilslick::m_SplatSize;


// Same code as cWeaponIcespikes::ShutDownObject (0x485f90), which the original's vtable shares.
// FUNCTION: LEGORACERS2 0x485f90 FOLDED
void cWeaponOilslick::ShutDownObject()
{
	cLegoWeapon::ShutDownObject();
	gpRenderer->UnloadTexture(m_unk0x194, 1);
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
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		m_unk0x194 = gpRenderer->LoadTexture("game data\\common\\effects\\common\\textures\\oilslick.tga", 0, -1, 1, 1);
	}

	cLegoWeapon::InitialiseObject();
	sOilColour col;
	col.m_r = col.m_g = col.m_b = col.m_a = FloatToInt(255.0f);
	sOilQuad& q = m_quad; // UNSURE-REF: reference local reproduces original order; author intent unverified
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

	m_flags.FUN_inline_SetFlagNotify(8);

	m_flags.FUN_inline_SetFlag(4);

	m_flags.FUN_inline_SetFlag(2);
}

// FUNCTION: LEGORACERS2 0x488b00 FOLDED
void cWeaponOilslick::ActivateWeapon(cLegoRacer* p_a)
{
	cLegoWeapon::ActivateWeapon(p_a);
	m_state = 3;
}

// FUNCTION: LEGORACERS2 0x488b20
void cWeaponOilslick::UseWeapon()
{
	m_state = 4;
	m_unk0x188 = 1;
	m_flags.FUN_inline_ClearFlag(4);

	m_flags.FUN_inline_ClearFlagNotify(8);

	if (!DropASplat()) {
		DeactivateWeapon();
	}
}

// FUNCTION: LEGORACERS2 0x488b70
void cWeaponOilslick::DeactivateWeapon()
{
	cLegoWeapon::DeactivateWeapon();
	m_flags.FUN_inline_SetFlag(4);

	m_flags.FUN_inline_SetFlagNotify(8);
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
			if (p_dt > cWeaponOilslick::m_MaxOilTime - cWeaponOilslick::m_FadeDownTime) {
				sOilColour col;
				float fade = 1.0f - (1.0f / cWeaponOilslick::m_MaxOilTime) * (p_dt - cWeaponOilslick::m_FadeDownTime);
				col.m_r = col.m_g = col.m_b = col.m_a = FloatToInt(fade * 255.0f);
				FUN_inline_SetQuadColour(&m_quad, col);
				if (m_timer >= cWeaponOilslick::m_MaxOilTime) {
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
				cLegoRacer* kart = gpRaceData->m_players[i];
				cLegoRacer* owner = (cLegoRacer*) m_unk0x190;
				if (kart->m_unk0xdc == 1 && kart != owner) {
					cGeneralMobile* mobile = (cGeneralMobile*) kart->GetCurrentMobile();
					Vector p = *mobile->GetPos();
					p -= m_unk0x208;
					float distSq = p.GetLengthSquared();
					if (distSq <= cWeaponOilslick::m_SplatSizeSQ && kart->m_unk0x110 < 1.0f) {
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
		gpRenderer->m_caches[0]->Add(tPolygon, 0, &m_quad, 100);
	}
}

// r = a x b as a file-local function (not the Vector member): with the member form the second cross keeps the
// splat frame in another order (obo20, 96.08 -> 97.06). UNSURE: the original helper spelling is unknown.
static inline void FUN_inline_OilCross(Vector& p_out, const Vector& p_a, const Vector& p_b)
{
	float x = (p_a.m_y * p_b.m_z) - (p_a.m_z * p_b.m_y);
	float y = (p_a.m_z * p_b.m_x) - (p_a.m_x * p_b.m_z);
	p_out.m_z = (p_a.m_x * p_b.m_y) - (p_a.m_y * p_b.m_x);
	p_out.m_x = x;
	p_out.m_y = y;
}

// FUNCTION: LEGORACERS2 0x488d90
int cWeaponOilslick::DropASplat()
{
	Vector n;
	Vector hit;
	Vector from = *m_unk0x190->GetPosition();
	hit = from;
	Vector u;
	Vector w;
	if (m_unk0x190->m_unk0x64 != 1 && m_unk0x190->m_unk0x64 != 5) {
		return 0;
	}

	if (!(((cOilOwnerPart*) ((cLegoNormalRacer*) m_unk0x190)->m_unk0x1f8)->m_unk0x214 & 8)) {
		return 0;
	}

	if (!gpRaceData->m_unk0x48) {
		return 0;
	}

	gpRaceData->m_unk0x48->GetSupportPoint(from, hit, n);

	Vector* pos = &m_unk0x208;
	*pos = n;
	m_unk0x208 *= 0.1f;
	m_unk0x208 += hit;
	w.m_x = 0.0f;
	w.m_z = 1.0f;
	w.m_y = 0.0f;
	m_unk0x214 = n;
	if (n.m_y == 0.0f) {
		w.m_y = 1.0f;
		w.m_z = 0.0f;
	}

	FUN_inline_OilCross(u, w, n);
	FUN_inline_OilCross(w, n, u);
	w *= cWeaponOilslick::m_SplatSize;
	u *= cWeaponOilslick::m_SplatSize;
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
