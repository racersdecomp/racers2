#include "speedconv.h"
#include "gamestatics.h"
#include "oilslick.h"
#include "unk447190.h"

#include "maths.h"
#include "objflags.h"
#include "flare.h" // FloatToInt
#include "terrain2.h"
#include "terrain.h"

// Unit 0x4888a0-0x489060. It starts with the maths.h initialiser and further dynamic initialisers.

// GLOBAL: LEGORACERS2 0x533910
const float cWeaponOilslick::m_MaxOilTime = 20.0f;

// GLOBAL: LEGORACERS2 0x533914
const float cWeaponOilslick::m_FadeDownTime = 10.0f;

// GLOBAL: LEGORACERS2 0x533918
const float cWeaponOilslick::m_SplatSize = 3.5f;

// GLOBAL: LEGORACERS2 0x5758d8
float cWeaponOilslick::m_SplatSizeSQ = cWeaponOilslick::m_SplatSize * cWeaponOilslick::m_SplatSize;


// Same code as cWeaponIcespikes::ShutDownObject, which the original's vtable shares.
// FUNCTION: LEGORACERS2 0x485f90 FOLDED
void cWeaponOilslick::ShutDownObject()
{
	cLegoWeapon::ShutDownObject();
	gpRenderer->UnloadTexture(m_Texture, 1);
}
// FUNCTION: LEGORACERS2 0x488970
cWeaponOilslick::cWeaponOilslick(sInitLegoWeapon* p_desc)
	: cLegoWeapon(p_desc)
{
	m_Kind = tWeaponOilSlick;
}

// FUNCTION: LEGORACERS2 0x4889f0
void cWeaponOilslick::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		m_Texture = gpRenderer->LoadTexture("game data\\common\\effects\\common\\textures\\oilslick.tga", tMapTypeBase, -1, 1, 1);
	}

	cLegoWeapon::InitialiseObject();
	sOilColour col;
	col.m_R = col.m_G = col.m_B = col.m_A = FloatToInt(255.0f);
	sOilQuad& q = m_Quad; // UNSURE-REF: reference local reproduces original order; author intent unverified
	q.m_Texture = m_Texture;
	q.m_V[1].m_Uv[0].m_X = 1.0f;
	q.m_V[3].m_Uv[0].m_X = 1.0f;
	q.m_V[2].m_Uv[0].m_Y = 1.0f;
	q.m_V[3].m_Uv[0].m_Y = 1.0f;
	q.m_V[0].m_Uv[0].m_X = 0;
	q.m_V[2].m_Uv[0].m_X = 0;
	q.m_V[0].m_Uv[0].m_Y = 0;
	q.m_V[1].m_Uv[0].m_Y = 0;
	q.m_Blend = 5;
	q.m_V[0].m_Colour = col;
	q.m_V[1].m_Colour = col;
	q.m_V[2].m_Colour = col;
	q.m_V[3].m_Colour = col;

	GetControl().SetRenderSleep(1);

	GetControl().SetUpdateSleep(1);

	GetControl().SetPhysicsSleep(1);
}

// FUNCTION: LEGORACERS2 0x488b00 FOLDED
void cWeaponOilslick::ActivateWeapon(cLegoRacer* p_a)
{
	cLegoWeapon::ActivateWeapon(p_a);
	m_State = tWeaponStateReady;
}

// FUNCTION: LEGORACERS2 0x488b20
void cWeaponOilslick::UseWeapon()
{
	m_State = tWeaponStateReleased;
	m_SubState = tOilSlickDropping;
	GetControl().SetUpdateSleep(0);

	GetControl().SetRenderSleep(0);

	if (!DropASplat()) {
		DeactivateWeapon();
	}
}

// FUNCTION: LEGORACERS2 0x488b70
void cWeaponOilslick::DeactivateWeapon()
{
	cLegoWeapon::DeactivateWeapon();
	GetControl().SetUpdateSleep(1);

	GetControl().SetRenderSleep(1);
}

// FUNCTION: LEGORACERS2 0x488bb0
int cWeaponOilslick::UpdateObject(float p_dt)
{
	int result = cLegoWeapon::UpdateObject(p_dt);
	if (m_State >= tWeaponStateReleased) {
		switch (m_SubState) {
		case tOilSlickOnGround:
			p_dt = p_dt + m_Timer;
			m_Timer = p_dt;
			if (p_dt > cWeaponOilslick::m_MaxOilTime - cWeaponOilslick::m_FadeDownTime) {
				sOilColour col;
				float fade = 1.0f - (1.0f / cWeaponOilslick::m_MaxOilTime) * (p_dt - cWeaponOilslick::m_FadeDownTime);
				col.m_R = col.m_G = col.m_B = col.m_A = FloatToInt(fade * 255.0f);
				m_Quad.SetColour(col);
				if (m_Timer >= cWeaponOilslick::m_MaxOilTime) {
					DeactivateWeapon();
				}
			}
			break;
		default:
			m_Timer = 0;
			m_SubState = tOilSlickOnGround;
		}

		int count = gpRaceData->NumberOfRacers;
		if (count > 0) {
			int i;
			for (i = 0; i < count; i++) {
				cLegoRacer* kart = gpRaceData->m_pRacer[i];
				cLegoRacer* owner = (cLegoRacer*) m_pOwnerRacer;
				if (kart->m_Mode == tRacerModeDriving && kart != owner) {
					cGeneralMobile* mobile = (cGeneralMobile*) kart->GetCurrentMobile();
					Vector p = *mobile->GetPos();
					p -= m_Centre;
					float distSq = p.GetLengthSquared();
					if (distSq <= cWeaponOilslick::m_SplatSizeSQ && kart->m_GripLoss < 1.0f) {
						kart->m_GripLoss = 1.0f;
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
	if (m_State == tWeaponStateReleased && m_SubState != tOilSlickDropping) {
		gpRenderer->Caches[0]->Add(tPolygon, 0, &m_Quad, 100);
	}
}

// UNSURE-NAME file-local cross product; writing it out at the site does not reproduce the original.
static inline void OilCross(Vector& p_out, const Vector& p_a, const Vector& p_b) // HELPER-FIT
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
	Vector from = *m_pOwnerRacer->GetPosition();
	hit = from;
	Vector u;
	Vector w;
	if (m_pOwnerRacer->m_RacerType != tRacerTypeNormal && m_pOwnerRacer->m_RacerType != tRacerTypeDinoBoss) {
		return 0;
	}

	if (!(((cOilOwnerPart*) ((cLegoNormalRacer*) m_pOwnerRacer)->m_pCar)->m_CarFlags & 8)) {
		return 0;
	}

	if (!gpRaceData->m_pBaseTerrain) {
		return 0;
	}

	gpRaceData->m_pBaseTerrain->GetSupportPoint(from, hit, n);

	Vector* pos = &m_Centre;
	*pos = n;
	m_Centre *= 0.1f;
	m_Centre += hit;
	w.m_x = 0.0f;
	w.m_z = 1.0f;
	w.m_y = 0.0f;
	m_unk0x214 = n;
	if (n.m_y == 0.0f) {
		w.m_y = 1.0f;
		w.m_z = 0.0f;
	}

	u.Cross(w, n);
	OilCross(w, n, u);
	w *= cWeaponOilslick::m_SplatSize;
	u *= cWeaponOilslick::m_SplatSize;
	m_Quad.m_V[3].m_Pos = w;
	w *= -1.0f;
	m_Quad.m_V[0].m_Pos = w;
	m_Quad.m_V[2].m_Pos = u;
	u *= -1.0f;
	m_Quad.m_V[1].m_Pos = u;

	int i;
	for (i = 0; i < 4; i++) {
		m_Quad.m_V[i].m_Pos += *pos;
	}

	return 1;
}
