#include "speedconv.h"
#include "pickupmanager.h"
#include "gamemanager.h"
#include "pickup.h"

#include "descinit.h"
#include "unk679e34.h"

// Static initialisers: 0x481030 (2 pi, maths.h), 0x481050 and 0x481210 (the descriptions below).

// GLOBAL: LEGORACERS2 0x533498
const float g_unk0x533498 = 5.0f;


// GLOBAL: LEGORACERS2 0x572fc0
sInitLegoWeapon DefaultWeaponInit = sInitLegoWeapon(sInitGeneralMobile(sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sFileName("game data\\common\\models\\pickups\\pickup.md2"), 0), "Weapon slizer");

// GLOBAL: LEGORACERS2 0x5730b0
sInitLegoWeapon DefaultLegoWeaponInit = sInitLegoWeapon(sInitGeneralMobile(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sFileName("game data\\common\\pickups\\pickup.md2"), 1), "Weapon slizer");

// FUNCTION: LEGORACERS2 0x4813c0
cLegoWeapon::cLegoWeapon(sInitLegoWeapon* p_desc) : cGeneralMobile(11, p_desc), m_state(tWeaponStateInactive)
{
}

// FUNCTION: LEGORACERS2 0x481410
void cLegoWeapon::InitialiseObject()
{
	cGeneralMobile::InitialiseObject();
	m_state = tWeaponStateInactive;
	m_ownerRacer = 0;
	GetControl().SetUpdateSleep(1);

	SleepWeaponCollision();
}

// FUNCTION: LEGORACERS2 0x481450
void cLegoWeapon::SleepWeaponCollision()
{
	if (m_pCollObject) {
		cCollisionSystem::DisableCollisions((cCollisionObject*) GetCollisionObject());
	}
}

// FUNCTION: LEGORACERS2 0x481460
void cLegoWeapon::WakeWeaponCollision()
{
	if (m_pCollObject) {
		cCollisionSystem::EnableCollisions(GetCollisionObject());
	}
}

// the original shares one thunk (0x451be0) with cThePits and cWeaponSensor
// FUNCTION: LEGORACERS2 0x451be0 FOLDED
void cLegoWeapon::ShutDownObject()
{
	cGeneralMobile::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x481470
int cLegoWeapon::UpdateObject(float p_dt)
{
	switch (m_state) {
	case tWeaponStateSelecting:
		float time = m_timer - p_dt;
		m_timer = time;
		if (time <= 0.0f) {
			m_state = tWeaponStateReady;
		}

		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4814b0
void cLegoWeapon::ActivateWeapon(cLegoRacer* p_a)
{
	m_state = tWeaponStateSelecting;
	m_timer = g_unk0x533498;
	m_ownerRacer = (cLegoRacer*) p_a;
	gTheGameManager.m_pWeaponsManager->WeaponIsActive(this, (cLegoRacer*) p_a);
	GetControl().SetUpdateSleep(0);
}

// FUNCTION: LEGORACERS2 0x4814f0
void cLegoWeapon::SelectWeapon()
{
	m_state = tWeaponStateReady;
}

// FUNCTION: LEGORACERS2 0x481500
void cLegoWeapon::DeactivateWeapon()
{
	m_state = tWeaponStateInactive;
	gTheGameManager.m_pWeaponsManager->WeaponIsInactive(this, (cLegoRacer*) m_ownerRacer);
	GetControl().SetUpdateSleep(1);

	SleepWeaponCollision();
}

// FUNCTION: LEGORACERS2 0x481540
int cLegoWeapon::StealWeapon()
{
	if (m_state != tWeaponStateReady) {
		return 0;
	}

	m_state = tWeaponStateStolen;
	gTheGameManager.m_pWeaponsManager->WeaponIsStolen(this, (cLegoRacer*) m_ownerRacer);
	return 1;
}

// FUNCTION: LEGORACERS2 0x481570
void cLegoWeapon::StealWeaponFinish(cLegoRacer* p_a)
{
	if (m_state == tWeaponStateStolen) {
		m_state = tWeaponStateReady;
		m_ownerRacer = (cLegoRacer*) p_a;
		gTheGameManager.m_pWeaponsManager->GiveRacerStolenWeapon(this, (cLegoRacer*) p_a);
	}
}

// Out of line: an inline body folds into a different shared group in our link.
// FUNCTION: LEGORACERS2 0x4ba130 FOLDED
float cLegoWeapon::GetTotalWeaponEffectTime()
{
	return 0;
}

// Empty: used by the weapons that do not override it, and called by cWeaponBloodhound::UseWeapon.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cLegoWeapon::UseWeapon()
{
}
