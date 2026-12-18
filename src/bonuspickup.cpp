#include "speedconv.h"
#include "gamestatics.h"
#include "bonuspickup.h"
#include "descinit.h"

#include "bonusgame.h"
#include "pickupmanager.h"
#include "collisiongrid.h"
#include "eventnames.h"
#include "maths.h"
#include "memmanager.h"
#include "objflags.h"
#include "unk679e34.h"
#include "terrain2.h"
#include "terrain.h"

#include <math.h>

// Unit 0x495a10-0x4964d0. 0x495a10/0x495a20 are the maths.h initialiser; the following
// 5-byte-thunk + initialiser pairs (0x495a30 ... 0x495af0) are dynamic initialisers of the globals
// below (not annotated). 0x495b90 + 0x495ba0 is the dynamic initialiser of myGenMobInit.

// The description of the pickup's child objects (the model name is set when it is used).

// GLOBAL: LEGORACERS2 0x534480
static const float k_unk0x534480 = 0.75f;

// GLOBAL: LEGORACERS2 0x534484
static const float k_unk0x534484 = 0.2f;

// GLOBAL: LEGORACERS2 0x534488
static const float k_unk0x534488 = 1.0f;

// GLOBAL: LEGORACERS2 0x53448c
static const float k_unk0x53448c = 3.0f;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x5781f0
static float g_bobRate = 1.0f / k_unk0x534480;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x5780d0
static float g_spinRate = 1.0f / k_unk0x534488;

// FUNCTION: LEGORACERS2 0x495b10
cBonusPickup::cBonusPickup(sInitGeneralMobile* p_desc)
	: cGeneralMobile(10, p_desc)
{
	m_pickupState = tBonusPickupStateHidden;
	m_pickupModel = 0;
}

// The deleting destructor 0x495b50 is compiler-generated.
// SYNTHETIC: LEGORACERS2 0x495b50
// cBonusPickup::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x495b70
cBonusPickup::~cBonusPickup()
{
}

// GLOBAL: LEGORACERS2 0x5780e0
sInitGeneralMobile myGenMobInit = sInitGeneralMobile(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sDescFileName(g_emptyName), 0, 0, 0);

// FUNCTION: LEGORACERS2 0x495d30
void cBonusPickup::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		sFileName name(gTheGameManager.m_pBonusGameManager->m_pickupModel);
		myGenMobInit.m_model = name;

		cGeneralMobile* child = new cGeneralMobile(8, &myGenMobInit);
		m_pickupModel = child;
		child->GetControl().SetNoAutoDelete(1);

		Vector tmp = *GetPos();
		tmp.m_y += 0.5f;
		SetPos(tmp);
	}

	m_pickupModel->InitialiseObject();
	cCollisionSystem::DisableCollisions((cCollisionObject*) m_pickupModel->GetCollisionObject());
	m_flightTime = 0;
	m_ignoreRacerTime = 0;
	m_bobTime = 0;
	m_pickupState = tBonusPickupStateHidden;
	cGeneralMobile::InitialiseObject();

	cTerrain2* bounds = gpRaceData->m_pBaseTerrain;
	m_boundsMin = bounds->GetPmin();
	m_boundsMax = bounds->GetPmax();
}

// FUNCTION: LEGORACERS2 0x495e80
void cBonusPickup::ShutDownObject()
{
	cGeneralMobile::ShutDownObject();
	m_pickupModel->ShutDownObject();
	delete m_pickupModel;
}

// FUNCTION: LEGORACERS2 0x495eb0
int cBonusPickup::UpdateObject(float p_time)
{
	switch (m_pickupState) {
	case tBonusPickupStateActive:
	case tBonusPickupStateDropped:
		StateActive(p_time);
		return 1;
	case tBonusPickupStateInAir:
		StateInAir(p_time);
		return 1;
	default:
		return 0;
	}
}

// FUNCTION: LEGORACERS2 0x495ef0
void cBonusPickup::StateActive(float p_time)
{
	if (m_ignoreRacerTime > 0.0f) {
		m_ignoreRacerTime -= p_time;
		if (m_ignoreRacerTime < 0.0f) {
			m_ignoreRacerTime = 0;
			SetState(tBonusPickupStateActive, 0, 0);
		}
	}

	m_flightTime += p_time;
	if (m_flightTime > 0.05f) {
		m_flightTime -= 0.05f;
	}

	m_bobTime += p_time;
	if (m_bobTime > k_unk0x534480) {
		m_bobTime -= k_unk0x534480;
	}

	Vector pos = m_pos;
	pos.m_y = sinf(((g_bobRate * g_pi) * m_bobTime) * 2.0f) * k_unk0x534484 + pos.m_y;
	m_pickupModel->SetPos(pos);
}

// FUNCTION: LEGORACERS2 0x495ff0
void cBonusPickup::StateInAir(float p_time)
{
	m_flightTime = p_time + m_flightTime;

	if (m_flightTime > k_unk0x534488) {
		SetState(tBonusPickupStateHidden, 0, 0);
		gTheGameManager.GetEffectsManager()->GetExplosionManager()->InitiateHotFragments(*m_pickupModel->GetPos(), 0.75f, 3.0f, 0x50, 0xffff00, 1.0f);
		return;
	}

	float t = m_flightTime * g_spinRate;
	Vector pos = m_flightStart;
	Vector vel = m_flightDelta;
	vel.m_x = vel.m_x * t;
	vel.m_y = vel.m_y * t;
	vel.m_z = vel.m_z * t;
	vel.m_y = sinf(t * g_pi) * k_unk0x53448c + vel.m_y;
	pos += vel;
	m_pickupModel->SetPos(pos);
}

// Inline, defined after its one caller (0x495ff0), so that caller keeps the call and the body is a
// COMDAT the link folds with cMobilePhysics::GetpParentPhysics (the original's cMobilePhysics slot 0x28 is 0x496120).
// FUNCTION: LEGORACERS2 0x496120 FOLDED
inline cEffectsManager* cGameManager::GetEffectsManager()
{
	return m_pEffectsManager; // the "Effects Manager"
}

// FUNCTION: LEGORACERS2 0x496130
cExplosionManager* cEffectsManager::GetExplosionManager()
{
	return m_pExplosionManager;
}

// FUNCTION: LEGORACERS2 0x496140
void cBonusPickup::Render()
{
	if (IsVisible()) {
		gTheGameManager.m_pWeaponsManager->RenderBonusPickup(this);
	}
}

// FUNCTION: LEGORACERS2 0x496160
int cBonusPickup::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	cObject* other = p_contact->m_objects[0]->m_owner;
	if (this == other) {
		other = p_contact->m_objects[1]->m_owner;
	}

	if (other->m_pPhysicsObject->IsMobile(0)) {
		other->ProcessMessage(g_hitABonusPickup, this);
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4961b0
int cBonusPickup::UpdatePhysics()
{
	int result = cMobilePhysics::StandardUpdatePhysics();

	float lo = m_boundsMin.m_x + 3.0f;
	if (lo > m_pos.m_x) {
		m_pos.m_x = lo;
	}
	else {
		float hi = m_boundsMax.m_x - 3.0f;
		if (hi < m_pos.m_x) {
			m_pos.m_x = hi;
		}
	}

	lo = m_boundsMin.m_z + 3.0f;
	if (lo > m_pos.m_z) {
		m_pos.m_z = lo;
	}
	else {
		float hi = m_boundsMax.m_z - 3.0f;
		if (hi < m_pos.m_z) {
			m_pos.m_z = hi;
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x496250
void cBonusPickup::SetState(int p_mode, Vector* p_a, Vector* p_b)
{
	switch (p_mode) {
	case tBonusPickupStateHidden:
	case tBonusPickupStateCarried:
		GetControl().SetRenderSleep(1);
		GetControl().SetPhysicsSleep(1);
		cCollisionSystem::DisableCollisions((cCollisionObject*) GetCollisionObject());
		m_pickupModel->GetControl().SetRenderSleep(1);
		break;
	case tBonusPickupStateActive:
		GetControl().SetRenderSleep(0);
		GetControl().SetPhysicsSleep(0);
		cCollisionSystem::EnableCollisions(GetCollisionObject());
		m_pickupModel->GetControl().SetRenderSleep(0);
		break;
	case tBonusPickupStateInAir:
		m_flightStart = *p_a;
		m_flightDelta = *p_b;
		m_flightDelta -= m_flightStart;
		GetControl().SetRenderSleep(1);
		GetControl().SetPhysicsSleep(1);
		cCollisionSystem::DisableCollisions((cCollisionObject*) GetCollisionObject());
		m_pickupModel->GetControl().SetRenderSleep(0);
		break;
	case tBonusPickupStateDropped:
		GetControl().SetRenderSleep(1);
		GetControl().SetPhysicsSleep(0);
		cCollisionSystem::EnableCollisions(GetCollisionObject());
		m_pickupModel->GetControl().SetRenderSleep(0);
		m_ignoreRacerTime = 2.0f;
		break;
	}

	m_pickupState = p_mode;
}

// FUNCTION: LEGORACERS2 0x496430
int cBonusPickup::IgnoreRacerCollision()
{
	return m_ignoreRacerTime > 0.0f;
}

// Object factory registered under the class name; the compiler-generated dynamic initialiser
// (0x496480 thunk, 0x496490) constructs it.
// VTABLE: LEGORACERS2 0x534530
class cRegisterBonusPickup : public cObjectFactory {
public:
	cRegisterBonusPickup() : cObjectFactory("cBonusPickup") {}
	virtual cObject* MakeGameObj(int p_unused, void* p_desc);
};

// FUNCTION: LEGORACERS2 0x496450
cObject* cRegisterBonusPickup::MakeGameObj(int p_unused, void* p_desc)
{
	return new cBonusPickup((sInitGeneralMobile*) p_desc);
}

// GLOBAL: LEGORACERS2 0x5781f8
static cRegisterBonusPickup theBonusPickupRegistration;

// GLOBAL: LEGORACERS2 0x549334
cObjectFactory* pRegisterBonusPickup = &theBonusPickupRegistration;
