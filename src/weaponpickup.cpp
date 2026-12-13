#include "speedconv.h"
#include "pickupmanager.h"
#include "generalmobile.h"
#include "weaponpickup.h"
#include "descinit.h"
#include "engineconsts.h"
#include "eventnames.h"
#include "gamemanager.h"
#include "terrain.h"
#include "soundmanager.h"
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

// Show/hide flag handling used on the pickup and on its child object.
inline void FUN_inline_SetShown(cObjectControl* p_flags)
{
	p_flags->FUN_inline_SetFlagNotify(8);
}

inline void FUN_inline_SetHidden(cObjectControl* p_flags)
{
	p_flags->FUN_inline_ClearFlagNotify(8);
}

// 0x577078: g_hitAPickup (eventnames.cpp).

// Defined further down, where the original has its initialiser 0x4899b0: its name string follows the
// strings of the functions before it (D14).
extern cRegisterWeaponPickup g_weaponPickupFactory;

// GLOBAL: LEGORACERS2 0x575920
sInitGeneralMobile MyInitSpinBrickGM = sInitGeneralMobile(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("PowerupBrick"), &String24(g_unk0x553888)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sDescFileName("game data\\common\\models\\pickups\\yellow_brick.md2"), 0, 0, 0);

// FUNCTION: LEGORACERS2 0x489220
cWeaponPickup::cWeaponPickup(sObjectDesc* p_desc)
	: cGeneralStatic(9, p_desc)
{
}

// SYNTHETIC: LEGORACERS2 0x489260
// cWeaponPickup::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x489280
cWeaponPickup::~cWeaponPickup()
{
}

// The description of the brick model child (the original is 0xf0 bytes: an sGeneralMobileDesc up to its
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
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		m_child = new cGeneralMobile(8, (sGeneralMobileDesc*) &MyInitSpinBrickGM);
		m_child->m_flags.NoAutoDelete = 1;
		cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
		static String24 s_name = String24("Rev");
		static sFileName s_file = sFileName("Game Data\\sounds\\common\\weppick.vag");
		sInitSoundEffect desc(s_name, s_file, m_name);
		sound->SfxAddSound(&desc, this, zero);
		m_sound = sound->SfxGetSound(this, &s_name);
		m_sound->SetVol(1.0f, 1.0f);
		m_sound->SetPitch(1.0f);
		m_sound->SetFlags(0x80);
		m_sound->StopSound();
		Vector* p = ((cAtomPhysics*) ((char*) this + 0x58))->GetPos();
		Vector pos;
		pos.m_x = p->m_x;
		pos.m_y = p->m_y;
		pos.m_z = p->m_z;
		pos.m_y = pos.m_y + 0.5f;
		((cAtomPhysics*) ((char*) this + 0x58))->SetPos(pos);
	}

	cGeneralStatic::InitialiseObject();
	cObject::m_radius = 1.0f;
	gTheGameManager.m_pWeaponsManager->RegisterPickup(this);
	m_flags.FUN_inline_SetBits((m_flags.FUN_inline_Bits() & 0xffe05fff) | 0x4000);
	m_child->InitialiseObject();
	FUN_004b9830((cCollisionObject*) *(int*) ((char*) m_child + 0x60));
	m_unk0xbc = zero;
	m_unk0xc4 = (float) zero;
	m_unk0xc8 = (float) zero;
	if (gpRaceData->m_raceType == tRaceTypeTimeAttack) {
		SetStatus(zero);
	}
	else {
		SetStatus(2);
	}
}

// FUNCTION: LEGORACERS2 0x4895b0
void cWeaponPickup::ShutDownObject()
{
	FUN_004b9830((cCollisionObject*) GetCollisionObject());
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
	case 0:
		return 0;
	case 1:
		p_time = m_timer - p_time;
		m_timer = p_time;
		if (p_time < 0.0f) {
			m_timer = 0.0f;
			SetStatus(2);
			return 0;
		}
		break;
	case 2:
		UpdateFloatingBrick(p_time);
		p_time = p_time + m_timer;
		m_timer = p_time;
		if (p_time > 0.05f) {
			m_timer = p_time - 0.05f;
			return 0;
		}
		break;
	case 3:
		p_time = m_timer - p_time;
		m_timer = p_time;
		if (p_time < 0.0f) {
			SetStatus(1);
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
		m_state = 0;
		m_timer = 0.0f;
		FUN_inline_SetShown(&m_flags);
		FUN_inline_SetShown(&m_child->m_flags);
		FUN_004b9830((cCollisionObject*) handle);
		return;
	case 3:
		FUN_inline_SetShown(&m_flags);
		FUN_inline_SetShown(&m_child->m_flags);
		m_timer = cWeaponPickup::m_WaitTime;
		m_state = 3;
		FUN_004b9830((cCollisionObject*) handle);
		return;
	case 2:
		FUN_inline_SetHidden(&m_flags);
		FUN_inline_SetHidden(&m_child->m_flags);
		m_timer = 0.0f;
		m_state = 2;
		FUN_004b9850(handle);
		UpdateFloatingBrick(0.0f);
		return;
	case 1:
		m_state = 1;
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
int cWeaponPickup::PreventCollisionImpulse(sContact* p_contact)
{
	sHitInfo* hit = (sHitInfo*) p_contact;
	cObject* other = hit->m_a->m_owner;
	if (this == other) {
		other = hit->m_b->m_owner;
	}
	other->ProcessMessage(g_hitAPickup, this);
	return 1;
}

// The child's body (cAtomPhysics at +0x58) with slot 0x24 typed: it sets the rotation (stubs.h
// declares cAtomPhysics::PreparePhysics without a parameter).
class cPickupBodyView {
public:
	virtual void IsMobile();
	virtual void GetPhysicsGroup();
	virtual void CanBePutToSleep();
	virtual void GetSurfacePropsAtPos();
	virtual void CollisionEffectCallBack();
	virtual void GetPos();
	virtual void GetMatrix();
	virtual void GetRot();
	virtual void SetPos();
	virtual void SetRot(const void* p_rot);
};


// FUNCTION: LEGORACERS2 0x4898a0
void cWeaponPickup::UpdateFloatingBrick(float p_dt)
{
	Vector pos = *((cAtomPhysics*) ((char*) this + 0x58))->GetPos();
	float t = p_dt + m_unk0xc8;
	m_unk0xc8 = t;
	p_dt = p_dt + m_unk0xc4;
	m_unk0xc4 = p_dt;
	pos.m_y = sinf(t * 3.0f) * 0.2f + pos.m_y;
	Quaternion rot;
	(Vector&) rot = Vector(0.0f, cosf(p_dt), 0.0f);
	rot.m_w = sinf(p_dt);
	((cAtomPhysics*) ((char*) m_child + 0x58))->SetPos(pos);
	((cPickupBodyView*) ((char*) m_child + 0x58))->SetRot(&rot);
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
