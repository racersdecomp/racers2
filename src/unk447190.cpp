#include "speedconv.h"
#include "gamestatics.h"
#include "racestart.h"
#include "pickupmanager.h"
#include "unk447190.h"

#include "maths.h"

#include <string.h>
#include "mobilebody.h"
#include "terrain2.h"
#include "terrain.h"
#include "aicommon.h"
#include "eventnames.h"

// Unit 0x447190 - 0x4483b0. 0x447190 / 0x4471a0 are the maths.h initialiser; the following
// 5-byte-thunk + initialiser pairs (0x4471b0 ... 0x4472a0) are dynamic initialisers of the globals
// below. The next unit's initialiser pair starts at 0x4483b0.

// The object names, arrays of this unit (the pooled literals belong to carai.cpp / bonusai.cpp, D14).
// GLOBAL: LEGORACERS2 0x542c58
char g_unk0x542c58[] = "cCarAIObject";
// GLOBAL: LEGORACERS2 0x542c68
char g_unk0x542c68[] = "cBonusAIObject";

// GLOBAL: LEGORACERS2 0x531808
static const float k_unk0x531808 = 0.5f;

// GLOBAL: LEGORACERS2 0x531804
static const float k_unk0x531804 = 5.0f;

// GLOBAL: LEGORACERS2 0x531800
static const float k_unk0x531800 = 0.2f;

// shared pool constant at 0x5317f8; the original's float argument is a load from the pool
// GLOBAL: LEGORACERS2 0x5317f8
static const float k_unk0x5317f8 = 8.0f;

// 0x5317fc / 0x531894 (20.0) and 0x531890 (0.029297162) are source literals in 0x447e50.

// GLOBAL: LEGORACERS2 0x56eb50
static float g_unk0x56eb50 = 1.0f / k_unk0x531808;

// FUNCTION: LEGORACERS2 0x4472c0
cLegoNormalRacer::cLegoNormalRacer(sObjectDesc* p_desc)
	: cLegoRacer(p_desc), m_unk0x1fc(0), m_unk0x200(0), m_unk0x204(0)
{
}

// FUNCTION: LEGORACERS2 0x4472f0
int cLegoNormalRacer::GetObjectSize()
{
	return 0x208;
}

// FUNCTION: LEGORACERS2 0x447300
void cLegoNormalRacer::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		sMiniFigDesc desc((int) this, 1, 0, 0, 0, NoName);
		m_unk0x1f4 = (cUnk0x1f4Obj*) new cLegoMiniFig(&desc);
		char name[24];
		strcpy(name, m_name.m_name);
		strcat(name, " Car");
		Vector pos;
		pos.m_x = 0.0f;
		pos.m_y = 0.0f;
		pos.m_z = 7.0f;
		cObject* car = FUN_00443360((sLegoCarParams*) this, name, &pos);
		m_unk0x1f8 = (cUnk0x1f8Obj*) car;
		m_unk0x1e8 = car;
	}
	m_unk0x1f4->InitialiseObject();
	unsigned int& flags1 = m_unk0x1f4->m_flags;
	flags1 = flags1 | 0x400000;
	m_unk0x1f8->InitialiseObject();
	unsigned int& flags2 = m_unk0x1f8->m_flags;
	flags2 = flags2 | 0x400000;
	unsigned int& flags3 = m_unk0x1f8->m_flags;
	flags3 = (flags3 & 0xffe07fff) | 0x6000;
	*(int*) ((char*) m_unk0x1f8 + 0x264) = 0;
	m_unk0x1e8 = m_unk0x1f8;
	m_unk0x1fc = 0;
	m_unk0x200 = 0;
	if (m_unk0x64 == 1 || m_unk0x64 == 5 || m_unk0x64 == 6) {
		String24 name(g_unk0x542c58);
		m_unk0x90 = name;
	} else if (m_unk0x64 == 3) {
		String24 name(g_unk0x542c68);
		m_unk0x90 = name;
	}
	cLegoRacer::InitialiseObject();
	SetDefaultMode();
}


// FUNCTION: LEGORACERS2 0x4474d0
void cLegoNormalRacer::ShutDownObject()
{
	cLegoRacer::ShutDownObject();
	if (m_unk0x204) {
		m_unk0x204->FUN_inline_Sub()->FUN_004bed30(0);
		delete m_unk0x204;
		m_unk0x204 = 0;
	}
	m_unk0x1f8->ShutDownObject();
	m_unk0x1f4->ShutDownObject();
	delete m_unk0x1f8;
	delete m_unk0x1f4;
}

// FUNCTION: LEGORACERS2 0x447540
int cLegoNormalRacer::UpdateObject(float p_time)
{
	int lit = 0;
	cLegoRacer::UpdateObject(p_time);
	UpdateWheelie(p_time);
	switch (m_unk0xdc) { // `sub eax,2; je`: a switch (LS9); the default body is laid out first
	// The body object at mover+0x58 is reached as a member here, not via the inline accessor: the accessor binds
	// the mover to a one-use temp, both arms then start with `lea edi` and c2 head-merges it above the branch.
	// Each arm re-reads its mover and does the rotation copy itself; c2 cross-jumps the identical tails (from the
	// body's vtable load on), so only the mover reloads stay in the arms (the default arm's reload is the extra
	// round-robin step knot.py asked for).
	case 2: {
		cUnk0x1f8Obj* mover = (cUnk0x1f8Obj*) m_unk0x1f4->m_unk0x64;
		Vector* dst = &m_unk0x14c;
		Vector* pos = ((cUnk0x58Body*) &mover->m_unk0x58)->VTable0x14();
		*dst = *pos;
		dst->m_x = m_unk0x130.m_x + dst->m_x;
		dst->m_y = m_unk0x130.m_y + dst->m_y;
		dst->m_z = m_unk0x130.m_z + dst->m_z;
		mover = (cUnk0x1f8Obj*) m_unk0x1f4->m_unk0x64;
		Quaternion* dstRot = &m_unk0x158;
		Quaternion* rot = ((cUnk0x58Body*) &mover->m_unk0x58)->VTable0x1c();
		*dstRot = *rot;
		dstRot->FUN_004a5500(m_unk0x13c);
		break;
	}
	default: {
		cUnk0x1f8Obj* mover = m_unk0x1f8;
		Vector* dst = &m_unk0x14c;
		Vector* pos = ((cUnk0x58Body*) &mover->m_unk0x58)->VTable0x14();
		*dst = *pos;
		dst->m_x = m_unk0x130.m_x + dst->m_x;
		dst->m_y = m_unk0x130.m_y + dst->m_y;
		dst->m_z = m_unk0x130.m_z + dst->m_z;
		mover = m_unk0x1f8;
		Quaternion* dstRot = &m_unk0x158;
		Quaternion* rot = ((cUnk0x58Body*) &mover->m_unk0x58)->VTable0x1c();
		*dstRot = *rot;
		dstRot->FUN_004a5500(m_unk0x13c);
		break;
	}
	}
	if (FUN_inline_At<int>(m_unk0x1f8, 0x298) != 0) {
		if (m_unk0xdc != 4 && m_unk0x88) {
			cAIDriver* driver = (cAIDriver*) m_unk0x88->GetAIObject(m_unk0x1e8);
			cAIWorld* world = g_unk0x5544b8;
			if (world) {
				Vector* pos = ((cUnk0x1f8Obj*) m_unk0x1e8)->FUN_inline_Body()->VTable0x14();
				if (world->TestPosition(pos)) {
					driver->VTable0x60();
				}
			}
			cTerrain2* terrain = (cTerrain2*) gpRaceData->m_unk0x48;
			if (terrain) {
				int xMin;
				int zMin;
				int xMax;
				int zMax;
				if (!terrain->GetTerrainCoverage(((cUnk0x1f8Obj*) m_unk0x1e8)->FUN_inline_Body()->VTable0x14(), 6.0f, &xMin, &zMin, &xMax, &zMax)) {
					driver->VTable0x60();
				}
			}
		}
		int state = m_unk0xdc;
		if (state != 2) {
			if (state <= 3 || state > 5) {
				p_time = FUN_inline_At<float>(m_unk0x1f8, 0x230);
				if (p_time != 0.0f) {
					Vector dir;
					m_unk0x1f4->FUN_inline_Fig()->TellMiniFigAboutCarHit(&dir);
					FUN_inline_At<float>(m_unk0x1f8, 0x230) = 0.0f;
					m_unk0x1f8->FUN_inline_Car()->DamageCar(p_time);
					m_unk0x1f8->FUN_inline_Car()->m_unk0x1bc->TriggerShield(0.0f);
					UpdateRage(0.2f);
				}
				if (GetEdgeControlData(0)->m_unk0x04 & 8) {
					FUN_inline_AIEvents()->VTable0x3c(&LRMSG_PlayerFiresWeapon, this);
					SetWeaponFiredTimer();
				}
				if (GetControlData(0)->m_flags & 0x10) {
					m_unk0x198 = 1.0f;
				}
				if (FUN_inline_At<float>(m_unk0x1f8, 0x2bc) / FUN_inline_At<float>(m_unk0x1f8, 0x2b0) == 0.0f) {
					SetModeOnFoot();
				}
				lit = 1;
			}
		} else {
			// back into the car once it is repaired (ratio non-zero; rt8: was == 0, so an ejected driver got
			// straight back in on the next frame)
			if (FUN_inline_At<float>(m_unk0x1f8, 0x2bc) / FUN_inline_At<float>(m_unk0x1f8, 0x2b0) != 0.0f) {
				SetModeDriving();
			}
			if (GetControlData(0)->m_flags & 0x10) {
				m_unk0x198 = 1.0f;
			}
		}
		if (m_unk0x204) {
			Matrix m;
			m.FUN_004a4d30(GetOrientation());
			Vector aim;
			aim.m_x = 0.0f;
			aim.m_y = -0.39f;
			aim.m_z = 0.91f;
			Vector pos;
			pos.m_x = 0.0f;
			pos.m_y = 0.0f;
			pos.m_z = 3.0f;
			aim.FUN_004a4e00(m);
			((cSpotLight*) m_unk0x204)->SetDirection(&aim);
			pos.FUN_004a4e00(m);
			Vector* base = GetPosition();
			pos.m_x = pos.m_x + base->m_x;
			pos.m_y = pos.m_y + base->m_y;
			pos.m_z = pos.m_z + base->m_z;
			((cSpotLight*) m_unk0x204)->m_position = pos;
			((cSpotLight*) m_unk0x204)->FUN_004befe0();
			((cSpotLight*) m_unk0x204)->FUN_004bed30(lit);
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x447920
void cLegoNormalRacer::SetDefaultMode()
{
	SetModeDriving();
}

// FUNCTION: LEGORACERS2 0x447930
void cLegoNormalRacer::SetModeOnFoot()
{
	m_unk0x1f8->DisableCar();
	m_unk0x1f4->ChangeMiniFigMode(2);
	m_unk0xdc = 2;
	ChangeCurrentMobile((cGeneralMobile*) m_unk0x1e8, (cGeneralMobile*) m_unk0x1f4->m_unk0x64);
	if (m_unk0xa8) {
		((sUnk0xa8*) m_unk0xa8)->m_unk0x180 = m_unk0x1f4;
	}
}

// FUNCTION: LEGORACERS2 0x447990
void cLegoNormalRacer::SetModeDriving()
{
	m_unk0x1f8->RepairChassis(1.0f);
	m_unk0x1f8->EnableCar();
	m_unk0x1f4->ChangeMiniFigMode(1);
	ChangeCurrentMobile((cGeneralMobile*) m_unk0x1e8, (cGeneralMobile*) m_unk0x1f8);
	m_unk0xdc = 1;
	if (m_unk0xa8) {
		((sUnk0xa8*) m_unk0xa8)->m_unk0x180 = m_unk0x1f8;
	}
}

// FUNCTION: LEGORACERS2 0x447a00
void cLegoNormalRacer::SetModeStanding()
{
	m_unk0x1f4->ChangeMiniFigMode(6);
	m_unk0xdc = 4;
	ChangeCurrentMobile((cGeneralMobile*) m_unk0x1e8, (cGeneralMobile*) m_unk0x1f4->m_unk0x64);
}

// FUNCTION: LEGORACERS2 0x447a40
void cLegoNormalRacer::SetPosition(Vector* p_pos, int p_b)
{
	m_unk0x1f8->FUN_inline_Body()->VTable0x20(p_pos);
	m_unk0x1f4->ForceMinifigPosition(p_pos);
	if (p_b) {
		Vector* dst = &m_unk0x14c;
		Vector* pos = m_unk0x1f8->FUN_inline_Body()->VTable0x14();
		*dst = *pos;
		dst->m_x = m_unk0x130.m_x + dst->m_x;
		dst->m_y = m_unk0x130.m_y + dst->m_y;
		dst->m_z = m_unk0x130.m_z + dst->m_z;
	}
}

// FUNCTION: LEGORACERS2 0x447ac0
void cLegoNormalRacer::SetOrientation(Quaternion* p_rot, int p_b)
{
	m_unk0x1f8->FUN_inline_Body()->VTable0x24(p_rot);
	if (p_b) {
		Quaternion* dst = &m_unk0x158;
		Quaternion* rot = m_unk0x1f8->FUN_inline_Body()->VTable0x1c();
		*dst = *rot;
		dst->FUN_004a5500(m_unk0x13c);
	}
}

// Sets or clears the flag bits p_mask of the car.
static inline void SetCarFlag(cUnk0x1f8Obj* p_car, unsigned int p_mask, int p_on)
{
	if (p_on) {
		p_car->m_unk0x1ac |= p_mask;
	}
	else {
		p_car->m_unk0x1ac &= ~p_mask;
	}
}

// FUNCTION: LEGORACERS2 0x447b20
void cLegoNormalRacer::StopPlayerMoving(int p_on)
{
	SetCarFlag(m_unk0x1f8, 2, p_on);
	SetCarFlag(m_unk0x1f8, 4, p_on);
}

// FUNCTION: LEGORACERS2 0x447b70
void cLegoNormalRacer::KillPlayerMotion()
{
	m_unk0x1f8->DamageChassis(g_unk0x5790d0 * 4.0f);
}

// FUNCTION: LEGORACERS2 0x447b90
void cLegoNormalRacer::RepairRacer()
{
	if (m_unk0xdc != 1) {
		SetModeDriving();
	}
	m_unk0x1f8->RepairTheCarTotally();
}

// FUNCTION: LEGORACERS2 0x447bb0
void cLegoNormalRacer::TurboBoost(float p_boost)
{
	cUnk0x1f8Obj* car = m_unk0x1f8;
	car->m_unk0x1f4 = p_boost + car->m_unk0x1f4;
	if (car->m_unk0x1f4 > 1.0f) {
		car->m_unk0x1f4 = 1.0f;
	}
	m_unk0x1f8->SpeedBoost(p_boost);
	FUN_00447c50(k_unk0x531804 * p_boost);
}

// FUNCTION: LEGORACERS2 0x447c10
void cLegoNormalRacer::HitThePits(float p_amount)
{
	m_unk0x1f8->NotifyPitFix(p_amount);
	if (m_unk0x1a4 == 0.0f) {
		m_unk0x1a4 = 3.0f;
	}
}

// FUNCTION: LEGORACERS2 0x447c50
void cLegoNormalRacer::FUN_00447c50(float p_a)
{
	m_unk0x1fc = p_a;
}

// FUNCTION: LEGORACERS2 0x447c60
void cLegoNormalRacer::DoWheelie(float p_a)
{
	m_unk0x1fc = p_a + m_unk0x1fc;
}

// Constant temporaries (file-local): an identity rotation is a vector temporary copied into the
// quaternion, then w (see skelbone.cpp).
struct sBotVec3 : public Vector {
	sBotVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};
struct sBotQuat : public Quaternion {
	sBotQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

// FUNCTION: LEGORACERS2 0x447c80
void cLegoNormalRacer::UpdateWheelie(float p_dt)
{
	cUnk0x1f8Obj* car = m_unk0x1f8;
	Vector offset = car->m_unk0x208;
	offset.FUN_004a4e00(*car->FUN_inline_Body()->VTable0x18());
	(Vector&) m_unk0x130 = offset;
	if (m_unk0x200 != 0.0f || m_unk0x1fc != 0.0f) {
		float amount = g_unk0x56eb50 * p_dt;
		if (m_unk0x1fc > 0.0f) {
			p_dt = m_unk0x1fc - p_dt;
			m_unk0x1fc = p_dt;
			if (p_dt < 0.0f) {
				m_unk0x1fc = 0.0f;
			}
			amount = amount + m_unk0x200;
			m_unk0x200 = amount;
			if (amount > 1.0f) {
				m_unk0x200 = 1.0f;
			}
		} else {
			amount = m_unk0x200 - amount;
			m_unk0x200 = amount;
			if (amount < 0.0f) {
				(Quaternion&) m_unk0x13c = sBotQuat(sBotVec3(0.0f, 0.0f, 0.0f), 1.0f);
				m_unk0x200 = 0.0f;
			}
		}
		Quaternion* tilt = &m_unk0x13c;
		*tilt = sBotQuat(sBotVec3(-(k_unk0x531800 * m_unk0x200), 0.0f, 0.0f), 0.9f);
		tilt->Normalise();
		m_unk0x1f8->CalcWheeliePosOffset(&m_unk0x130, tilt);
	}
}

// The sound object at +0x1f0 (only slot 0x40 is used here; the name is a guess).
class cAIEngineSound {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40(float p_a, float p_b, float p_c);
};

// Sets the momentum of the body from a velocity (momentum = velocity * mass), then derives the velocities.
static inline void FUN_inline_SetVelocity(cMobilePhysics* p_body, const Vector& p_vel)
{
	p_body->m_unk0xa8 = p_vel;
	p_body->m_unk0xa8 *= p_body->m_unk0x120;
	p_body->UpdateVelAndw();
}

// Applies an impulse to the car (p_a is the kind of event; p_c is its data: for kind 1 the first int
// is a mode, the floats from +4 are a scale and a direction). The momentum is velocity * mass.
// FUNCTION: LEGORACERS2 0x447e50
void cLegoNormalRacer::HitRacerWithWeapon(int p_a, float p_b, int* p_c)
{
	if (m_unk0x19c <= 0.0f) {
		switch (p_a) {
		case 1: {
			cUnk0x1f8Obj* car = m_unk0x1f8;
			if (m_unk0x1e8 == car) {
				switch (p_c[0]) {
				default: {
					Vector vel = FUN_inline_At<Vector>(car, 0x118);
					Vector dir = *(Vector*) (p_c + 2);
					dir *= ((float*) p_c)[1];
					vel += dir;
					FUN_inline_SetVelocity((cMobilePhysics*) ((char*) car + 0x58), vel);
					return;
				}
				case 1: {
					Vector vel = FUN_inline_At<Vector>(car, 0x118);
					vel *= 0.5f;
					vel.m_y += 20.0f;
					FUN_inline_SetVelocity((cMobilePhysics*) ((char*) car + 0x58), vel);
					m_unk0x19c = m_unk0x19c + 2.0f;
					m_unk0xd8 |= 2;
					return;
				}
				}
			}
			break;
		}
		case 3:
		case 4:
		case 6:
			if (m_unk0x1f0) {
				((cAIEngineSound*) m_unk0x1f0)->VTable0x40(80.0f, 1.0f, 1.0f);
			}
			if (m_unk0x1e8 == m_unk0x1f8) {
				cUnk0x1f8Obj* car = m_unk0x1f8;
				p_b = p_b * 0.029297162f;
				Vector vel = FUN_inline_At<Vector>(car, 0x118);
				car->FUN_inline_Car()->DamageCar(p_b);
				m_unk0x1f8->FUN_inline_Car()->m_unk0x1bc->TriggerShield(0.0f);
				vel.m_x = vel.m_x * 0.5f;
				cMobilePhysics* body = (cMobilePhysics*) ((char*) m_unk0x1f8 + 0x58);
				vel.m_y = (p_b + p_b) + vel.m_y;
				vel.m_z = vel.m_z * 0.5f;
				m_unk0x19c = m_unk0x19c + 2.0f;
				FUN_inline_SetVelocity(body, vel);
				return;
			}
			break;
		case 9:
			if (m_unk0x1e8 == m_unk0x1f8) {
				cUnk0x1f8Obj* car = m_unk0x1f8;
				Vector vel = FUN_inline_At<Vector>(car, 0x118);
				p_b = p_b * 0.029297162f;
				car->FUN_inline_Car()->DamageCar(p_b * 0.1f);
				m_unk0x1f8->FUN_inline_Car()->m_unk0x1bc->TriggerShield(0.0f);
				vel.m_x = vel.m_x * 0.5f;
				cMobilePhysics* body = (cMobilePhysics*) ((char*) m_unk0x1f8 + 0x58);
				vel.m_y = (p_b + p_b) + vel.m_y;
				vel.m_z = vel.m_z * 0.5f;
				m_unk0x19c = m_unk0x19c + 2.0f;
				FUN_inline_SetVelocity(body, vel);
				return;
			}
			break;
		case 5:
			if (m_unk0x1e8 == m_unk0x1f8) {
				cUnk0x1f8Obj* car = m_unk0x1f8;
				Vector vel = FUN_inline_At<Vector>(car, 0x118);
				car->FUN_inline_Car()->DamageCar(k_unk0x5317f8);
				m_unk0x1f8->FUN_inline_Car()->m_unk0x1bc->TriggerShield(0.0f);
				vel.m_x = vel.m_x * 0.5f;
				cMobilePhysics* body = (cMobilePhysics*) ((char*) m_unk0x1f8 + 0x58);
				vel.m_z = vel.m_z * 0.5f;
				vel.m_y = vel.m_y + 20.0f;
				FUN_inline_SetVelocity(body, vel);
				m_unk0x19c = m_unk0x19c + 2.0f;
				m_unk0xd8 |= 2;
				return;
			}
			break;
		default:
			if (m_unk0x1e8 == m_unk0x1f8) {
				m_unk0x1f8->FUN_inline_Car()->DamageCar(1.0f);
			}
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x448330
void cLegoNormalRacer::SetWeaponFiredTimer()
{
	sUnk0x490130* weapon = (sUnk0x490130*) g_unk0x5544a4->DoesRacerHaveAWeapon((cObject*) this);
	if (!weapon) {
		m_unk0x1a0 = 0.0f;
		return;
	}
	switch (weapon->m_unk0x180) {
	case 6:
		m_unk0x1a0 = 7.0f;
		return;
	case 2:
		m_unk0x1a0 = 5.0f;
		return;
	case 5:
		m_unk0x1a0 = 1.0f;
		return;
	default:
		m_unk0x1a0 = 3.0f;
		return;
	case 7:
		m_unk0x1a0 = 0.0f;
		return;
	}
}
