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
static char AIName[] = "cCarAIObject";
// GLOBAL: LEGORACERS2 0x542c68
static char AIName2[] = "cBonusAIObject";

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
	: cLegoRacer(p_desc), m_WheelieTime(0), m_WheelieAmount(0), m_pHeadlight(0)
{
}

// FUNCTION: LEGORACERS2 0x447300
void cLegoNormalRacer::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		sInitLegoMiniFig desc(this, 1, 0, 0, 0, NoName);
		m_pMiniFig = new cLegoMiniFig(desc);
		char name[24];
		strcpy(name, Name.Name);
		strcat(name, " Car");
		Vector pos;
		pos.m_x = 0.0f;
		pos.m_y = 0.0f;
		pos.m_z = 7.0f;
		cObject* car = cLegoCar::CreateALegoCar(this, name, pos);
		m_pCar = (cLegoCar*) car;
		m_pCurrentMobile = (cGeneralMobile*) car;
	}
	m_pMiniFig->InitialiseObject();
	cObjectControl& flags1 = m_pMiniFig->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags1.SetNoAutoDelete(1);
	m_pCar->InitialiseObject();
	cObjectControl& flags2 = m_pCar->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags2.SetNoAutoDelete(1);
	cObjectControl& flags3 = m_pCar->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags3.SetAIData(tAIDataRacerCar);
	m_pCar->m_SkidFade = 0.0f;
	m_pCurrentMobile = m_pCar;
	m_WheelieTime = 0;
	m_WheelieAmount = 0;
	if (m_RacerType == tRacerTypeNormal || m_RacerType == tRacerTypeDinoBoss || m_RacerType == tRacerTypeXalaxBoss) {
		String24 name(AIName);
		m_AiObjectClass = name;
	} else if (m_RacerType == tRacerTypeBonusGame) {
		String24 name(AIName2);
		m_AiObjectClass = name;
	}
	cLegoRacer::InitialiseObject();
	SetDefaultMode();
}


// FUNCTION: LEGORACERS2 0x4474d0
void cLegoNormalRacer::ShutDownObject()
{
	cLegoRacer::ShutDownObject();
	if (m_pHeadlight) {
		m_pHeadlight->SwitchLight(0);
		delete m_pHeadlight;
		m_pHeadlight = 0;
	}
	m_pCar->ShutDownObject();
	m_pMiniFig->ShutDownObject();
	delete m_pCar;
	delete m_pMiniFig;
}

// FUNCTION: LEGORACERS2 0x447540
int cLegoNormalRacer::UpdateObject(float p_time)
{
	int lit = 0;
	cLegoRacer::UpdateObject(p_time);
	UpdateWheelie(p_time);
	switch (m_Mode) { // `sub eax,2; je`: a switch (LS9); the default body is laid out first
	// The body object at mover+0x58 is reached as a member here, not via the inline accessor: the accessor binds
	// the mover to a one-use temp, both arms then start with `lea edi` and c2 head-merges it above the branch.
	// Each arm re-reads its mover and does the rotation copy itself; c2 cross-jumps the identical tails (from the
	// body's vtable load on), so only the mover reloads stay in the arms (the default arm's reload is the extra
	// round-robin step knot.py asked for).
	case tRacerModeOnFoot: {
		cLegoSkeleton* mover = m_pMiniFig->m_pBody;
		Vector* dst = &m_Position;
		Vector* pos = mover->GetPos();
		*dst = *pos;
		dst->m_x = m_PositionOffset.m_x + dst->m_x;
		dst->m_y = m_PositionOffset.m_y + dst->m_y;
		dst->m_z = m_PositionOffset.m_z + dst->m_z;
		mover = m_pMiniFig->m_pBody;
		Quaternion* dstRot = &m_Orientation;
		Quaternion* rot = mover->GetRot();
		*dstRot = *rot;
		*dstRot *= m_Tilt;
		break;
	}
	default: {
		cLegoCar* mover = m_pCar;
		Vector* dst = &m_Position;
		Vector* pos = mover->GetPos();
		*dst = *pos;
		dst->m_x = m_PositionOffset.m_x + dst->m_x;
		dst->m_y = m_PositionOffset.m_y + dst->m_y;
		dst->m_z = m_PositionOffset.m_z + dst->m_z;
		mover = m_pCar;
		Quaternion* dstRot = &m_Orientation;
		Quaternion* rot = mover->GetRot();
		*dstRot = *rot;
		*dstRot *= m_Tilt;
		break;
	}
	}
	if (m_pCar->m_pBrickManager != 0) {
		if (m_Mode != tRacerModeStanding && m_pAiSupervisor) {
			cLegoAIObject* driver = (cLegoAIObject*) m_pAiSupervisor->GetAIObject(GetCurrentMobile());
			cKillSphereSupervisor* world = gTheGameManager.pKillSphereSupervisor;
			if (world) {
				Vector* pos = m_pCurrentMobile->GetPos();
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
				if (!terrain->GetTerrainCoverage(*(m_pCurrentMobile->GetPos()), 6.0f, xMin, zMin, xMax, zMax)) {
					driver->PinkMe();
				}
			}
		}
		int state = m_Mode;
		if (state != tRacerModeOnFoot) {
			if (state <= 3 || state > tRacerModeCutScene) {
				p_time = m_pCar->m_HitStrength;
				if (p_time != 0.0f) {
					Vector dir;
					m_pMiniFig->TellMiniFigAboutCarHit(&dir);
					m_pCar->m_HitStrength = 0.0f;
					m_pCar->DamageCar(p_time);
					m_pCar->m_pRacer->TriggerShield(0.0f);
					UpdateRage(0.2f);
				}
				if (GetEdgeControlData(0)->EdgeButtons & 8) {
					FUN_inline_AIEvents()->ProcessMessage(LRMSG_PlayerFiresWeapon, this);
					SetWeaponFiredTimer();
				}
				if (GetControlData(0)->m_Buttons[1] & 0x10) {
					m_RageRequested = 1.0f;
				}
				if (m_pCar->m_Health / m_pCar->m_maxHealth == 0.0f) {
					SetModeOnFoot();
				}
				lit = 1;
			}
		} else {
			// back into the car once it is repaired (ratio non-zero; rt8: was == 0, so an ejected driver got
			// straight back in on the next frame)
			if (m_pCar->m_Health / m_pCar->m_maxHealth != 0.0f) {
				SetModeDriving();
			}
			if (GetControlData(0)->m_Buttons[1] & 0x10) {
				m_RageRequested = 1.0f;
			}
		}
		if (m_pHeadlight) {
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
			m_pHeadlight->SetDirection(aim);
			pos *= m;
			Vector* base = GetPosition();
			pos.m_x = pos.m_x + base->m_x;
			pos.m_y = pos.m_y + base->m_y;
			pos.m_z = pos.m_z + base->m_z;
			m_pHeadlight->m_Position = pos;
			m_pHeadlight->SetLightInfo();
			m_pHeadlight->SwitchLight(lit);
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
	m_pCar->DisableCar();
	m_pMiniFig->ChangeMiniFigMode(2);
	m_Mode = tRacerModeOnFoot;
	ChangeCurrentMobile(m_pCurrentMobile, (cGeneralMobile*) m_pMiniFig->m_pBody);
	if (m_pCamera) {
		m_pCamera->pTarget = m_pMiniFig;
	}
}

// FUNCTION: LEGORACERS2 0x447990
void cLegoNormalRacer::SetModeDriving()
{
	m_pCar->RepairChassis(1.0f);
	m_pCar->EnableCar();
	m_pMiniFig->ChangeMiniFigMode(1);
	ChangeCurrentMobile(m_pCurrentMobile, m_pCar);
	m_Mode = tRacerModeDriving;
	if (m_pCamera) {
		m_pCamera->pTarget = m_pCar;
	}
}

// FUNCTION: LEGORACERS2 0x447a00
void cLegoNormalRacer::SetModeStanding()
{
	m_pMiniFig->ChangeMiniFigMode(6);
	m_Mode = tRacerModeStanding;
	ChangeCurrentMobile(m_pCurrentMobile, (cGeneralMobile*) m_pMiniFig->m_pBody);
}

// FUNCTION: LEGORACERS2 0x447a40
void cLegoNormalRacer::SetPosition(const Vector& p_pos, int p_b)
{
	m_pCar->SetPos(p_pos);
	m_pMiniFig->ForceMinifigPosition(p_pos);
	if (p_b) {
		Vector* dst = &m_Position;
		Vector* pos = m_pCar->GetPos();
		*dst = *pos;
		dst->m_x = m_PositionOffset.m_x + dst->m_x;
		dst->m_y = m_PositionOffset.m_y + dst->m_y;
		dst->m_z = m_PositionOffset.m_z + dst->m_z;
	}
}

// FUNCTION: LEGORACERS2 0x447ac0
void cLegoNormalRacer::SetOrientation(const Quaternion& p_rot, int p_b)
{
	m_pCar->SetRot(p_rot);
	if (p_b) {
		Quaternion* dst = &m_Orientation;
		Quaternion* rot = m_pCar->GetRot();
		*dst = *rot;
		*dst *= m_Tilt;
	}
}

// Sets or clears the flag bits p_mask of the car.
static inline void SetCarFlag(cLegoCar* p_car, unsigned int p_mask, int p_on)
{
	if (p_on) {
		p_car->m_ControlFlags |= p_mask;
	}
	else {
		p_car->m_ControlFlags &= ~p_mask;
	}
}

// FUNCTION: LEGORACERS2 0x447b20
void cLegoNormalRacer::StopPlayerMoving(int p_on)
{
	SetCarFlag(m_pCar, 2, p_on);
	SetCarFlag(m_pCar, 4, p_on);
}

// FUNCTION: LEGORACERS2 0x447b70
void cLegoNormalRacer::KillPlayerMotion()
{
	m_pCar->RequestKillMotion(cAtomPhysics::PhysicsDeltaTime * 4.0f);
}

// FUNCTION: LEGORACERS2 0x447b90
void cLegoNormalRacer::RepairRacer()
{
	if (m_Mode != tRacerModeDriving) {
		SetModeDriving();
	}
	m_pCar->RepairTheCarTotally();
}

// FUNCTION: LEGORACERS2 0x447bb0
void cLegoNormalRacer::TurboBoost(float p_boost)
{
	cLegoCar* car = m_pCar;
	car->m_TurboBoost = p_boost + car->m_TurboBoost;
	if (car->m_TurboBoost > 1.0f) {
		car->m_TurboBoost = 1.0f;
	}
	m_pCar->SpeedBoost(p_boost);
	StartWheelie(cLegoNormalRacer::m_MaxWheelieTime * p_boost);
}

// FUNCTION: LEGORACERS2 0x447c10
void cLegoNormalRacer::HitThePits(float p_amount)
{
	m_pCar->NotifyPitFix(p_amount);
	if (m_PitTimer == 0.0f) {
		m_PitTimer = 3.0f;
	}
}

// FUNCTION: LEGORACERS2 0x447c50
void cLegoNormalRacer::StartWheelie(float p_a)
{
	m_WheelieTime = p_a;
}

// FUNCTION: LEGORACERS2 0x447c60
void cLegoNormalRacer::DoWheelie(float p_a)
{
	m_WheelieTime = p_a + m_WheelieTime;
}

// Constant temporaries (file-local): an identity rotation is a vector temporary copied into the
// quaternion, then w (see skelbone.cpp).

// FUNCTION: LEGORACERS2 0x447c80
void cLegoNormalRacer::UpdateWheelie(float p_dt)
{
	cLegoCar* car = m_pCar;
	Vector offset = car->m_RenderOffset;
	offset *= *car->GetMatrix();
	m_PositionOffset = offset;
	if (m_WheelieAmount != 0.0f || m_WheelieTime != 0.0f) {
		float amount = cLegoNormalRacer::m_WheelieInvUpTime * p_dt;
		if (m_WheelieTime > 0.0f) {
			p_dt = m_WheelieTime - p_dt;
			m_WheelieTime = p_dt;
			if (p_dt < 0.0f) {
				m_WheelieTime = 0.0f;
			}
			amount = amount + m_WheelieAmount;
			m_WheelieAmount = amount;
			if (amount > 1.0f) {
				m_WheelieAmount = 1.0f;
			}
		} else {
			amount = m_WheelieAmount - amount;
			m_WheelieAmount = amount;
			if (amount < 0.0f) {
				(Quaternion&) m_Tilt = Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f);
				m_WheelieAmount = 0.0f;
			}
		}
		Quaternion* tilt = &m_Tilt;
		*tilt = Quaternion(Vector(-(cLegoNormalRacer::m_MaxWheelieAngle * m_WheelieAmount), 0.0f, 0.0f), 0.9f);
		tilt->Normalise();
		m_pCar->CalcWheeliePosOffset(m_PositionOffset, *tilt);
	}
}

// Applies an impulse to the car (p_a is the kind of event; p_c is its data: for kind 1 the first int
// is a mode, the floats from +4 are a scale and a direction). The momentum is velocity * mass.
// FUNCTION: LEGORACERS2 0x447e50
void cLegoNormalRacer::HitRacerWithWeapon(int p_a, float p_b, void* p_c)
{
	if (m_HitTimer <= 0.0f) {
		switch (p_a) {
		case tWeaponTornado: {
			cLegoCar* car = m_pCar;
			if (m_pCurrentMobile == car) {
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
					m_HitTimer = m_HitTimer + 2.0f;
					m_RacerFlags |= 2;
					return;
				}
				}
			}
			break;
		}
		case tWeaponBloodhound:
		case tWeaponCorkscrew:
		case tWeaponThunderBall:
			if (m_ForceFeedback.m_pDevice) {
				m_ForceFeedback.m_pDevice->ApplyRumble(80.0f, 1.0f, 1.0f);
			}
			if (m_pCurrentMobile == m_pCar) {
				cLegoCar* car = m_pCar;
				p_b = p_b * 0.029297162f;
				Vector vel = car->GetVel();
				car->DamageCar(p_b);
				m_pCar->m_pRacer->TriggerShield(0.0f);
				vel.m_x = vel.m_x * 0.5f;
				cLegoCar* body = m_pCar;
				vel.m_y = (p_b + p_b) + vel.m_y;
				vel.m_z = vel.m_z * 0.5f;
				m_HitTimer = m_HitTimer + 2.0f;
				body->SetVelocity(vel);
				return;
			}
			break;
		case tWeaponIceCrystal:
			if (m_pCurrentMobile == m_pCar) {
				cLegoCar* car = m_pCar;
				Vector vel = car->GetVel();
				p_b = p_b * 0.029297162f;
				car->DamageCar(p_b * 0.1f);
				m_pCar->m_pRacer->TriggerShield(0.0f);
				vel.m_x = vel.m_x * 0.5f;
				cLegoCar* body = m_pCar;
				vel.m_y = (p_b + p_b) + vel.m_y;
				vel.m_z = vel.m_z * 0.5f;
				m_HitTimer = m_HitTimer + 2.0f;
				body->SetVelocity(vel);
				return;
			}
			break;
		case tWeaponSlizerDisk:
			if (m_pCurrentMobile == m_pCar) {
				cLegoCar* car = m_pCar;
				Vector vel = car->GetVel();
				car->DamageCar(k_unk0x5317f8);
				m_pCar->m_pRacer->TriggerShield(0.0f);
				vel.m_x = vel.m_x * 0.5f;
				cLegoCar* body = m_pCar;
				vel.m_z = vel.m_z * 0.5f;
				vel.m_y = vel.m_y + 20.0f;
				body->SetVelocity(vel);
				m_HitTimer = m_HitTimer + 2.0f;
				m_RacerFlags |= 2;
				return;
			}
			break;
		default:
			if (m_pCurrentMobile == m_pCar) {
				m_pCar->DamageCar(1.0f);
			}
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x448330
void cLegoNormalRacer::SetWeaponFiredTimer()
{
	cLegoWeapon* weapon = gTheGameManager.pWeaponsManager->DoesRacerHaveAWeapon(this);
	if (!weapon) {
		m_WeaponFiredTimer = 0.0f;
		return;
	}
	switch (weapon->m_Kind) {
	case tWeaponThunderBall:
		m_WeaponFiredTimer = 7.0f;
		return;
	case tWeaponShockwave:
		m_WeaponFiredTimer = 5.0f;
		return;
	case tWeaponSlizerDisk:
		m_WeaponFiredTimer = 1.0f;
		return;
	default:
		m_WeaponFiredTimer = 3.0f;
		return;
	case tWeaponStealth:
		m_WeaponFiredTimer = 0.0f;
		return;
	}
}

// Out of line in the original: the slot points at the extern fold group shared with cLegoMechRacer (D39).
// FUNCTION: LEGORACERS2 0x446630 FOLDED
void cLegoNormalRacer::SetIgnorePlayerInputs(int p_flag)
{
	SetIgnoreControllerInputs(p_flag);
}
