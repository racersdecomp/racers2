#include "speedconv.h"
#include "pickupmanager.h"
#include "generalmobile.h"
#include "weaponpickup.h"
#include "descinit.h"
#include "eventnames.h"
#include "gamemanager.h"
#include "terrain.h"
#include "soundmanager.h"
#include "aicontroller.h"
#include <math.h>

// Static initialisers: 0x489070 (2 pi, from maths.h), 0x489090 (builds the brick's description
// MyInitSpinBrickGM, descinit.h), 0x4899b0 (the factory),
// 0x489a20 (a second copy of the 2 pi initialiser).
// 0x489590 / 0x4895a0 are the atexit destructors of the two function-local statics in 0x4892a0.

// Seconds spent in states 1 and 3.
// GLOBAL: LEGORACERS2 0x5339e0
const float cWeaponPickup::m_SpawnTime = 2.0f;
// GLOBAL: LEGORACERS2 0x5339e4
const float cWeaponPickup::m_WaitTime = 10.0f;

// 0x577078: g_hitAPickup (eventnames.cpp).

// Defined further down, where the original has its initialiser 0x4899b0: its name string follows the
// strings of the functions before it (D14).

// GLOBAL: LEGORACERS2 0x575920
sInitGeneralMobile MyInitSpinBrickGM = sInitGeneralMobile(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("PowerupBrick"), &String24(g_emptyName)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sDescFileName("game data\\common\\models\\pickups\\yellow_brick.md2"), 0, 0, 0);

// FUNCTION: LEGORACERS2 0x489220
cWeaponPickup::cWeaponPickup(sInitGeneralStatic* p_desc)
	: cGeneralStatic(9, p_desc)
{
}

// SYNTHETIC: LEGORACERS2 0x489260
// cWeaponPickup::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x489280
cWeaponPickup::~cWeaponPickup()
{
}

// The description of the brick model child (the original is 0xf0 bytes: an sInitGeneralMobile up to its
// m_mobileFlags). Built at start-up by 0x489090 (no callers: a compiler-generated dynamic
// initialiser): flags 2, name "PowerupBrick", no parent, placement at the origin facing straight,
// scale 1.
// Creates the brick model (a cGeneralMobile made from the description above) and the pickup sound
// the first time, registers the pickup with the pickup manager, and starts in state 2 (hidden,
// waiting) - or state 0 in the "race" game state.
// FUNCTION: LEGORACERS2 0x4892a0
void cWeaponPickup::InitialiseObject()
{
	int zero = 0;
	if (!(GetControl().GetMemAlloced())) {
		m_child = new cGeneralMobile(8, &MyInitSpinBrickGM);
		m_child->GetControl().SetNoAutoDelete(1);
		cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
		static String24 String1 = String24("Rev");
		static sFileName Filename1 = sFileName("Game Data\\sounds\\common\\weppick.vag");
		sInitSoundEffect desc(String1, Filename1, m_name);
		sound->SfxAddSound(&desc, this, zero);
		m_sound = sound->SfxGetSound(this, &String1);
		m_sound->SetVol(1.0f, 1.0f);
		m_sound->SetPitch(1.0f);
		m_sound->SetFlags(0x80);
		m_sound->StopSound();
		Vector* p = GetPos();
		Vector pos;
		pos.m_x = p->m_x;
		pos.m_y = p->m_y;
		pos.m_z = p->m_z;
		pos.m_y = pos.m_y + 0.5f;
		SetPos(pos);
	}

	cGeneralStatic::InitialiseObject();
	cObject::m_radius = 1.0f;
	gTheGameManager.m_pWeaponsManager->RegisterPickup(this);
	GetControl().SetAIData(tAIDataPickup);
	m_child->InitialiseObject();
	cCollisionSystem::DisableCollisions(m_child->m_pCollObject);
	m_unk0xbc = zero;
	m_unk0xc4 = (float) zero;
	m_unk0xc8 = (float) zero;
	if (gpRaceData->m_raceType == tRaceTypeTimeAttack) {
		SetStatus(zero);
	}
	else {
		SetStatus(tWeaponPickupAvailable);
	}
}

// FUNCTION: LEGORACERS2 0x4895b0
void cWeaponPickup::ShutDownObject()
{
	cCollisionSystem::DisableCollisions((cCollisionObject*) GetCollisionObject());
	m_child->ShutDownObject();
	((cGeneralMobile*) this)->cGeneralMobile::ShutDownObject(); // the original shares 0x4bcef0 with cGeneralMobile
	cSoundInterface::GetSoundSystem(1)->SfxRemoveSound(m_sound);
	if (m_child) {
		delete m_child;
	}
}

// FUNCTION: LEGORACERS2 0x489600
int cWeaponPickup::UpdateObject(float p_time)
{
	switch (m_state) {
	case tWeaponPickupDisabled:
		return 0;
	case tWeaponPickupRespawning:
		p_time = m_timer - p_time;
		m_timer = p_time;
		if (p_time < 0.0f) {
			m_timer = 0.0f;
			SetStatus(tWeaponPickupAvailable);
			return 0;
		}
		break;
	case tWeaponPickupAvailable:
		UpdateFloatingBrick(p_time);
		p_time = p_time + m_timer;
		m_timer = p_time;
		if (p_time > 0.05f) {
			m_timer = p_time - 0.05f;
			return 0;
		}
		break;
	case tWeaponPickupCollected:
		p_time = m_timer - p_time;
		m_timer = p_time;
		if (p_time < 0.0f) {
			SetStatus(tWeaponPickupRespawning);
			return 0;
		}
		break;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4896e0
void cWeaponPickup::SetStatus(int p_state)
{
	cCollisionObject* handle = m_pCollObject;
	switch (p_state) {
	default:
		m_state = tWeaponPickupDisabled;
		m_timer = 0.0f;
		GetControl().SetRenderSleep(1);
		m_child->GetControl().SetRenderSleep(1);
		cCollisionSystem::DisableCollisions((cCollisionObject*) handle);
		return;
	case tWeaponPickupCollected:
		GetControl().SetRenderSleep(1);
		m_child->GetControl().SetRenderSleep(1);
		m_timer = cWeaponPickup::m_WaitTime;
		m_state = tWeaponPickupCollected;
		cCollisionSystem::DisableCollisions((cCollisionObject*) handle);
		return;
	case tWeaponPickupAvailable:
		GetControl().SetRenderSleep(0);
		m_child->GetControl().SetRenderSleep(0);
		m_timer = 0.0f;
		m_state = tWeaponPickupAvailable;
		cCollisionSystem::EnableCollisions(handle);
		UpdateFloatingBrick(0.0f);
		return;
	case tWeaponPickupRespawning:
		m_state = tWeaponPickupRespawning;
		m_timer = cWeaponPickup::m_SpawnTime;
		return;
	}
}

// FUNCTION: LEGORACERS2 0x489850
void cWeaponPickup::PlayPickupSound()
{
	m_sound->StartSound();
}

#ifndef FUN_INLINE_QUAT4
#define FUN_INLINE_QUAT4 // also in sharedchars.h / unk447190.h
#endif

struct sPickupRot {
	float m_a;
	float m_b;
	float m_c;
	float m_d;
};

// Slot 13 (0x34) of the cAtomPhysics vtable at 0x5339e8 (an override from the second base, so `this`
// arrives as the object + 0x58): tells the other party of a collision about the pickup.
// FUNCTION: LEGORACERS2 0x489860
int cWeaponPickup::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	sHitInfo* hit = (sHitInfo*) p_contact;
	cObject* other = hit->m_a->m_owner;
	if (this == other) {
		other = hit->m_b->m_owner;
	}
	other->ProcessMessage(g_hitAPickup, this);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4898a0
void cWeaponPickup::UpdateFloatingBrick(float p_dt)
{
	Vector pos = *GetPos();
	float t = p_dt + m_unk0xc8;
	m_unk0xc8 = t;
	p_dt = p_dt + m_unk0xc4;
	m_unk0xc4 = p_dt;
	pos.m_y = sinf(t * 3.0f) * 0.2f + pos.m_y;
	Quaternion rot;
	static_cast<Vector&>(rot) = Vector(0.0f, cosf(p_dt), 0.0f);
	rot.m_w = sinf(p_dt);
	m_child->SetPos(pos);
	m_child->SetRot(rot);
}

// FUNCTION: LEGORACERS2 0x489980
void cWeaponPickup::Render()
{
	if (IsVisible() != 0) {
		gTheGameManager.m_pWeaponsManager->RenderPickupBand(this);
	}
}

// GLOBAL: LEGORACERS2 0x575900
cRegisterWeaponPickup g_weaponPickupFactory = cRegisterWeaponPickup("cWeaponPickup");


// FUNCTION: LEGORACERS2 0x489970 FOLDED
void cWeaponPickup::ProcessMessage(String24& p_event, void* p_data)
{
}
