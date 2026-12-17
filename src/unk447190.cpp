#include "speedconv.h"
#include "gamestatics.h"
#include "startlights.h"
#include "pickupmanager.h"
#include "unk447190.h"

#include "maths.h"

#include <string.h>
#include "mobilebody.h"
#include "terrain2.h"
#include "terrain.h"
#include "aicontroller.h"
#include "aicommon.h"
#include "eventnames.h"
#include "pickup.h"
#include "legocar.h"
#include "minifig.h"
#include "camera.h"

// cLegoRacer::m_racerType = sInitRacerData::m_racerType: eRacerType (gamemanager.h).

// The data of a tornado hit (HitRacerWithWeapon, tWeaponTornado): the record tornado.cpp fills (its sTorForce).
struct sRacerHitForce {
	int m_kind;   // 0x00 0 = push along m_dir, 1 = throw up
	float m_mag;  // 0x04
	Vector m_dir; // 0x08
};

// Unit 0x447190 - 0x4483b0. 0x447190 / 0x4471a0 are the maths.h initialiser; the following
// 5-byte-thunk + initialiser pairs (0x4471b0 ... 0x4472a0) are dynamic initialisers of the globals
// below. The next unit's initialiser pair starts at 0x4483b0.

// The object names, arrays of this unit (the pooled literals belong to carai.cpp / bonusai.cpp, D14).
// GLOBAL: LEGORACERS2 0x542c58
char g_unk0x542c58[] = "cCarAIObject";
// GLOBAL: LEGORACERS2 0x542c68
char g_unk0x542c68[] = "cBonusAIObject";

// GLOBAL: LEGORACERS2 0x531808
const float cLegoNormalRacer::m_WheelieUpTime = 0.5f;

// GLOBAL: LEGORACERS2 0x531804
const float cLegoNormalRacer::m_MaxWheelieTime = 5.0f;

// GLOBAL: LEGORACERS2 0x531800
const float cLegoNormalRacer::m_MaxWheelieAngle = 0.2f;

// shared pool constant at 0x5317f8; the original's float argument is a load from the pool
// GLOBAL: LEGORACERS2 0x5317f8
static const float k_unk0x5317f8 = 8.0f;

// 0x5317fc / 0x531894 (20.0) and 0x531890 (0.029297162) are source literals in 0x447e50.

// GLOBAL: LEGORACERS2 0x56eb50
float cLegoNormalRacer::m_WheelieInvUpTime = 1.0f / cLegoNormalRacer::m_WheelieUpTime;

// FUNCTION: LEGORACERS2 0x4472c0
cLegoNormalRacer::cLegoNormalRacer(sInitLegoRacer* p_desc)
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
	if (!(GetControl().GetMemAlloced())) {
		sInitLegoMiniFig desc(this, 1, 0, 0, 0, NoName);
		m_unk0x1f4 = new cLegoMiniFig(desc);
		char name[24];
		strcpy(name, m_name.m_name);
		strcat(name, " Car");
		Vector pos;
		pos.m_x = 0.0f;
		pos.m_y = 0.0f;
		pos.m_z = 7.0f;
		cObject* car = cLegoCar::CreateALegoCar(this, name, pos);
		m_unk0x1f8 = (cLegoCar*) car;
		m_currentMobile = (cGeneralMobile*) car;
	}
	m_unk0x1f4->InitialiseObject();
	cObjectControl& flags1 = m_unk0x1f4->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags1.SetNoAutoDelete(1);
	m_unk0x1f8->InitialiseObject();
	cObjectControl& flags2 = m_unk0x1f8->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags2.SetNoAutoDelete(1);
	cObjectControl& flags3 = m_unk0x1f8->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags3.SetAIData(tAIDataRacerCar);
	m_unk0x1f8->m_skidFade = 0.0f;
	m_currentMobile = m_unk0x1f8;
	m_unk0x1fc = 0;
	m_unk0x200 = 0;
	if (m_racerType == tRacerTypeNormal || m_racerType == tRacerTypeDinoBoss || m_racerType == tRacerTypeXalaxBoss) {
		String24 name(g_unk0x542c58);
		m_aiObjectClass = name;
	} else if (m_racerType == tRacerTypeBonusGame) {
		String24 name(g_unk0x542c68);
		m_aiObjectClass = name;
	}
	cLegoRacer::InitialiseObject();
	SetDefaultMode();
}


// FUNCTION: LEGORACERS2 0x4474d0
void cLegoNormalRacer::ShutDownObject()
{
	cLegoRacer::ShutDownObject();
	if (m_unk0x204) {
		m_unk0x204->SwitchLight(0);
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
	switch (m_mode) { // `sub eax,2; je`: a switch (LS9); the default body is laid out first
	// The body object at mover+0x58 is reached as a member here, not via the inline accessor: the accessor binds
	// the mover to a one-use temp, both arms then start with `lea edi` and c2 head-merges it above the branch.
	// Each arm re-reads its mover and does the rotation copy itself; c2 cross-jumps the identical tails (from the
	// body's vtable load on), so only the mover reloads stay in the arms (the default arm's reload is the extra
	// round-robin step knot.py asked for).
	case tRacerModeOnFoot: {
		cLegoSkeleton* mover = m_unk0x1f4->m_body;
		Vector* dst = &m_position;
		Vector* pos = mover->GetPos();
		*dst = *pos;
		dst->m_x = m_positionOffset.m_x + dst->m_x;
		dst->m_y = m_positionOffset.m_y + dst->m_y;
		dst->m_z = m_positionOffset.m_z + dst->m_z;
		mover = m_unk0x1f4->m_body;
		Quaternion* dstRot = &m_orientation;
		Quaternion* rot = mover->GetRot();
		*dstRot = *rot;
		*dstRot *= m_tilt;
		break;
	}
	default: {
		cLegoCar* mover = m_unk0x1f8;
		Vector* dst = &m_position;
		Vector* pos = mover->GetPos();
		*dst = *pos;
		dst->m_x = m_positionOffset.m_x + dst->m_x;
		dst->m_y = m_positionOffset.m_y + dst->m_y;
		dst->m_z = m_positionOffset.m_z + dst->m_z;
		mover = m_unk0x1f8;
		Quaternion* dstRot = &m_orientation;
		Quaternion* rot = mover->GetRot();
		*dstRot = *rot;
		*dstRot *= m_tilt;
		break;
	}
	}
	if (m_unk0x1f8->m_brickManager != 0) {
		if (m_mode != tRacerModeStanding && m_aiSupervisor) {
			cLegoAIObject* driver = (cLegoAIObject*) m_aiSupervisor->GetAIObject(GetCurrentMobile());
			cKillSphereSupervisor* world = gTheGameManager.m_pKillSphereSupervisor;
			if (world) {
				Vector* pos = m_currentMobile->GetPos();
				if (world->TestPosition(*pos)) {
					driver->PinkMe();
				}
			}
			cTerrain2* terrain = gpRaceData->m_pBaseTerrain;
			if (terrain) {
				int xMin;
				int zMin;
				int xMax;
				int zMax;
				if (!terrain->GetTerrainCoverage(*(m_currentMobile->GetPos()), 6.0f, xMin, zMin, xMax, zMax)) {
					driver->PinkMe();
				}
			}
		}
		int state = m_mode;
		if (state != tRacerModeOnFoot) {
			if (state <= 3 || state > tRacerModeCutScene) {
				p_time = m_unk0x1f8->m_hitStrength;
				if (p_time != 0.0f) {
					Vector dir;
					m_unk0x1f4->TellMiniFigAboutCarHit(&dir);
					m_unk0x1f8->m_hitStrength = 0.0f;
					m_unk0x1f8->DamageCar(p_time);
					m_unk0x1f8->m_racer->TriggerShield(0.0f);
					UpdateRage(0.2f);
				}
				if (GetEdgeControlData(0)->m_pressed & 8) {
					FUN_inline_AIEvents()->ProcessMessage(LRMSG_PlayerFiresWeapon, this);
					SetWeaponFiredTimer();
				}
				if (GetControlData(0)->m_buttons[1] & 0x10) {
					m_rageRequested = 1.0f;
				}
				if (m_unk0x1f8->m_health / m_unk0x1f8->m_maxHealth == 0.0f) {
					SetModeOnFoot();
				}
				lit = 1;
			}
		} else {
			// back into the car once it is repaired (ratio non-zero; rt8: was == 0, so an ejected driver got
			// straight back in on the next frame)
			if (m_unk0x1f8->m_health / m_unk0x1f8->m_maxHealth != 0.0f) {
				SetModeDriving();
			}
			if (GetControlData(0)->m_buttons[1] & 0x10) {
				m_rageRequested = 1.0f;
			}
		}
		if (m_unk0x204) {
			Matrix m;
			m = *GetOrientation();
			Vector aim;
			aim.m_x = 0.0f;
			aim.m_y = -0.39f;
			aim.m_z = 0.91f;
			Vector pos;
			pos.m_x = 0.0f;
			pos.m_y = 0.0f;
			pos.m_z = 3.0f;
			aim *= m;
			m_unk0x204->SetDirection(aim);
			pos *= m;
			Vector* base = GetPosition();
			pos.m_x = pos.m_x + base->m_x;
			pos.m_y = pos.m_y + base->m_y;
			pos.m_z = pos.m_z + base->m_z;
			m_unk0x204->m_position = pos;
			m_unk0x204->SetLightInfo();
			m_unk0x204->SwitchLight(lit);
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
	m_mode = tRacerModeOnFoot;
	ChangeCurrentMobile(m_currentMobile, (cGeneralMobile*) m_unk0x1f4->m_body);
	if (m_camera) {
		m_camera->m_pTarget = m_unk0x1f4;
	}
}

// FUNCTION: LEGORACERS2 0x447990
void cLegoNormalRacer::SetModeDriving()
{
	m_unk0x1f8->RepairChassis(1.0f);
	m_unk0x1f8->EnableCar();
	m_unk0x1f4->ChangeMiniFigMode(1);
	ChangeCurrentMobile(m_currentMobile, m_unk0x1f8);
	m_mode = tRacerModeDriving;
	if (m_camera) {
		m_camera->m_pTarget = m_unk0x1f8;
	}
}

// FUNCTION: LEGORACERS2 0x447a00
void cLegoNormalRacer::SetModeStanding()
{
	m_unk0x1f4->ChangeMiniFigMode(6);
	m_mode = tRacerModeStanding;
	ChangeCurrentMobile(m_currentMobile, (cGeneralMobile*) m_unk0x1f4->m_body);
}

// FUNCTION: LEGORACERS2 0x447a40
void cLegoNormalRacer::SetPosition(const Vector& p_pos, int p_b)
{
	m_unk0x1f8->SetPos(p_pos);
	m_unk0x1f4->ForceMinifigPosition(p_pos);
	if (p_b) {
		Vector* dst = &m_position;
		Vector* pos = m_unk0x1f8->GetPos();
		*dst = *pos;
		dst->m_x = m_positionOffset.m_x + dst->m_x;
		dst->m_y = m_positionOffset.m_y + dst->m_y;
		dst->m_z = m_positionOffset.m_z + dst->m_z;
	}
}

// FUNCTION: LEGORACERS2 0x447ac0
void cLegoNormalRacer::SetOrientation(const Quaternion& p_rot, int p_b)
{
	m_unk0x1f8->SetRot(p_rot);
	if (p_b) {
		Quaternion* dst = &m_orientation;
		Quaternion* rot = m_unk0x1f8->GetRot();
		*dst = *rot;
		*dst *= m_tilt;
	}
}

// Sets or clears the flag bits p_mask of the car.
static inline void SetCarFlag(cLegoCar* p_car, unsigned int p_mask, int p_on)
{
	if (p_on) {
		p_car->m_controlFlags |= p_mask;
	}
	else {
		p_car->m_controlFlags &= ~p_mask;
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
	m_unk0x1f8->RequestKillMotion(cAtomPhysics::PhysicsDeltaTime * 4.0f);
}

// FUNCTION: LEGORACERS2 0x447b90
void cLegoNormalRacer::RepairRacer()
{
	if (m_mode != tRacerModeDriving) {
		SetModeDriving();
	}
	m_unk0x1f8->RepairTheCarTotally();
}

// FUNCTION: LEGORACERS2 0x447bb0
void cLegoNormalRacer::TurboBoost(float p_boost)
{
	cLegoCar* car = m_unk0x1f8;
	car->m_turboBoost = p_boost + car->m_turboBoost;
	if (car->m_turboBoost > 1.0f) {
		car->m_turboBoost = 1.0f;
	}
	m_unk0x1f8->SpeedBoost(p_boost);
	StartWheelie(cLegoNormalRacer::m_MaxWheelieTime * p_boost);
}

// FUNCTION: LEGORACERS2 0x447c10
void cLegoNormalRacer::HitThePits(float p_amount)
{
	m_unk0x1f8->NotifyPitFix(p_amount);
	if (m_pitTimer == 0.0f) {
		m_pitTimer = 3.0f;
	}
}

// FUNCTION: LEGORACERS2 0x447c50
void cLegoNormalRacer::StartWheelie(float p_a)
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

// FUNCTION: LEGORACERS2 0x447c80
void cLegoNormalRacer::UpdateWheelie(float p_dt)
{
	cLegoCar* car = m_unk0x1f8;
	Vector offset = car->m_renderOffset;
	offset *= *car->GetMatrix();
	m_positionOffset = offset;
	if (m_unk0x200 != 0.0f || m_unk0x1fc != 0.0f) {
		float amount = cLegoNormalRacer::m_WheelieInvUpTime * p_dt;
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
				(Quaternion&) m_tilt = Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f);
				m_unk0x200 = 0.0f;
			}
		}
		Quaternion* tilt = &m_tilt;
		*tilt = Quaternion(Vector(-(cLegoNormalRacer::m_MaxWheelieAngle * m_unk0x200), 0.0f, 0.0f), 0.9f);
		tilt->Normalise();
		m_unk0x1f8->CalcWheeliePosOffset(m_positionOffset, *tilt);
	}
}

// Applies an impulse to the car (p_a is the kind of event; p_c is its data: for kind 1 the first int
// is a mode, the floats from +4 are a scale and a direction). The momentum is velocity * mass.
// FUNCTION: LEGORACERS2 0x447e50
void cLegoNormalRacer::HitRacerWithWeapon(int p_a, float p_b, void* p_c)
{
	if (m_hitTimer <= 0.0f) {
		switch (p_a) {
		case tWeaponTornado: {
			cLegoCar* car = m_unk0x1f8;
			if (m_currentMobile == car) {
				switch (((sRacerHitForce*) p_c)->m_kind) {
				default: {
					Vector vel = car->GetVel();
					Vector dir = ((sRacerHitForce*) p_c)->m_dir;
					dir *= ((sRacerHitForce*) p_c)->m_mag;
					vel += dir;
					car->SetVelocity(vel);
					return;
				}
				case 1: {
					Vector vel = car->GetVel();
					vel *= 0.5f;
					vel.m_y += 20.0f;
					car->SetVelocity(vel);
					m_hitTimer = m_hitTimer + 2.0f;
					m_racerFlags |= 2;
					return;
				}
				}
			}
			break;
		}
		case tWeaponBloodhound:
		case tWeaponCorkscrew:
		case tWeaponThunderBall:
			if (m_forceFeedback.m_device) {
				m_forceFeedback.m_device->ApplyRumble(80.0f, 1.0f, 1.0f);
			}
			if (m_currentMobile == m_unk0x1f8) {
				cLegoCar* car = m_unk0x1f8;
				p_b = p_b * 0.029297162f;
				Vector vel = car->GetVel();
				car->DamageCar(p_b);
				m_unk0x1f8->m_racer->TriggerShield(0.0f);
				vel.m_x = vel.m_x * 0.5f;
				cLegoCar* body = m_unk0x1f8;
				vel.m_y = (p_b + p_b) + vel.m_y;
				vel.m_z = vel.m_z * 0.5f;
				m_hitTimer = m_hitTimer + 2.0f;
				body->SetVelocity(vel);
				return;
			}
			break;
		case tWeaponIceCrystal:
			if (m_currentMobile == m_unk0x1f8) {
				cLegoCar* car = m_unk0x1f8;
				Vector vel = car->GetVel();
				p_b = p_b * 0.029297162f;
				car->DamageCar(p_b * 0.1f);
				m_unk0x1f8->m_racer->TriggerShield(0.0f);
				vel.m_x = vel.m_x * 0.5f;
				cLegoCar* body = m_unk0x1f8;
				vel.m_y = (p_b + p_b) + vel.m_y;
				vel.m_z = vel.m_z * 0.5f;
				m_hitTimer = m_hitTimer + 2.0f;
				body->SetVelocity(vel);
				return;
			}
			break;
		case tWeaponSlizerDisk:
			if (m_currentMobile == m_unk0x1f8) {
				cLegoCar* car = m_unk0x1f8;
				Vector vel = car->GetVel();
				car->DamageCar(k_unk0x5317f8);
				m_unk0x1f8->m_racer->TriggerShield(0.0f);
				vel.m_x = vel.m_x * 0.5f;
				cLegoCar* body = m_unk0x1f8;
				vel.m_z = vel.m_z * 0.5f;
				vel.m_y = vel.m_y + 20.0f;
				body->SetVelocity(vel);
				m_hitTimer = m_hitTimer + 2.0f;
				m_racerFlags |= 2;
				return;
			}
			break;
		default:
			if (m_currentMobile == m_unk0x1f8) {
				m_unk0x1f8->DamageCar(1.0f);
			}
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x448330
void cLegoNormalRacer::SetWeaponFiredTimer()
{
	cLegoWeapon* weapon = gTheGameManager.m_pWeaponsManager->DoesRacerHaveAWeapon(this);
	if (!weapon) {
		m_weaponFiredTimer = 0.0f;
		return;
	}
	switch (weapon->m_unk0x180) {
	case tWeaponThunderBall:
		m_weaponFiredTimer = 7.0f;
		return;
	case tWeaponShockwave:
		m_weaponFiredTimer = 5.0f;
		return;
	case tWeaponSlizerDisk:
		m_weaponFiredTimer = 1.0f;
		return;
	default:
		m_weaponFiredTimer = 3.0f;
		return;
	case tWeaponStealth:
		m_weaponFiredTimer = 0.0f;
		return;
	}
}
