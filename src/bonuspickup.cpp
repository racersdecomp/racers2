// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x534470
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "bonuspickup.h"
#include "descinit.h"

#include "bonusgame.h"
#include "pickupmanager.h"
#include "collisiongrid.h"
#include "eventnames.h"
#include "maths.h"
#include "memmanager.h"
#include "unk679e34.h"

#include <math.h>

// Unit 0x495a10-0x4964d0. 0x495a10/0x495a20 are the maths.h initialiser; the following
// 5-byte-thunk + initialiser pairs (0x495a30 ... 0x495af0) are dynamic initialisers of the globals
// below (not annotated). 0x495b90 + 0x495ba0 is the dynamic initialiser of myGenMobInit.

// The description of the pickup's child objects (the model name is set when it is used).
// GLOBAL: LEGORACERS2 0x5781d8
static String24 g_noName = String24("noname");

// GLOBAL: LEGORACERS2 0x549330
static const float k_unk0x549330 = 0.5f;
// GLOBAL: LEGORACERS2 0x53447c
static const float k_unk0x53447c = 0.25f;

// GLOBAL: LEGORACERS2 0x534480
static const float k_unk0x534480 = 0.75f;

// GLOBAL: LEGORACERS2 0x534484
static const float k_unk0x534484 = 0.2f;

// GLOBAL: LEGORACERS2 0x534488
static const float k_unk0x534488 = 1.0f;

// GLOBAL: LEGORACERS2 0x53448c
static const float k_unk0x53448c = 3.0f;

// GLOBAL: LEGORACERS2 0x5780d4
static float g_unk0x5780d4 = 1.0f / k_unk0x549330;

// GLOBAL: LEGORACERS2 0x5780d8
static float g_unk0x5780d8 = 1.0f / k_unk0x53447c;

// GLOBAL: LEGORACERS2 0x5781f0
static float g_unk0x5781f0 = 1.0f / k_unk0x534480;

// GLOBAL: LEGORACERS2 0x5780d0
static float g_unk0x5780d0 = 1.0f / k_unk0x534488;

// FUNCTION: LEGORACERS2 0x495b10
cBonusPickup::cBonusPickup(sObjectDesc* p_desc)
	: cGeneralMobile(10, (sGeneralMobileDesc*) p_desc)
{
	m_unk0x180 = 0;
	m_unk0x184 = 0;
}

// The deleting destructor 0x495b50 is compiler-generated.
// SYNTHETIC: LEGORACERS2 0x495b50
// cBonusPickup::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x495b70
cBonusPickup::~cBonusPickup()
{
}

// GLOBAL: LEGORACERS2 0x5780e0
sMobileDescBitsInit myGenMobInit = sMobileDescBitsInit(sObjectDescHeader(2, String24("NoName"), String24(g_unk0x553888)),
	sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0.0f), 1.0f, sDescVec3(1.0f, 1.0f, 1.0f)),
	sDescFileName(g_unk0x553888), 0);

inline void FUN_inline_SetBit8(unsigned int* p_flags)
{
	if ((*p_flags & 8) != 8) {
		*p_flags |= 8;
		if (!(*p_flags & 8)) {
			*p_flags |= 0x2000000;
		}
	}
}

inline void FUN_inline_ClearBit8(unsigned int* p_flags)
{
	if (*p_flags & 8) {
		*p_flags &= ~8;
		if (!(*p_flags & 8)) {
			*p_flags |= 0x2000000;
		}
	}
}

inline void FUN_inline_SetBit2(unsigned int* p_flags)
{
	if ((*p_flags & 2) != 2) {
		*p_flags |= 2;
	}
}

inline void FUN_inline_ClearBit2(unsigned int* p_flags)
{
	if (*p_flags & 2) {
		*p_flags &= ~2;
	}
}

// FUNCTION: LEGORACERS2 0x495d30
void cBonusPickup::InitialiseObject()
{
	Vector tmp;
	if (!(m_flags & 0x800000)) {
		sFileName name(g_unk0x5544b4->m_unk0xdc);
		myGenMobInit.m_model = name;

		cGeneralMobile* child = new cGeneralMobile(8, (sGeneralMobileDesc*) &myGenMobInit);
		m_unk0x184 = child;
		child->m_flags |= 0x400000;

		tmp = *GetPos();
		tmp.m_y += 0.5f;
		SetPos(&tmp);
	}

	m_unk0x184->InitialiseObject();
	FUN_004b9830((cCollisionObject*) m_unk0x184->m_unk0x08);
	m_unk0x188 = 0;
	m_unk0x190 = 0;
	m_unk0x18c = 0;
	m_unk0x180 = 0;
	cGeneralMobile::InitialiseObject();

	cUnk0x4c4140* bounds = (cUnk0x4c4140*) gpRaceData->m_unk0x48;
	m_unk0x1ac = *bounds->GetPmin(&tmp);
	m_unk0x1b8 = *bounds->GetPmax(&tmp);
}

// FUNCTION: LEGORACERS2 0x495e80
void cBonusPickup::ShutDownObject()
{
	cGeneralMobile::ShutDownObject();
	m_unk0x184->ShutDownObject();
	delete m_unk0x184;
}

// FUNCTION: LEGORACERS2 0x495eb0
int cBonusPickup::VTable0x18(float p_time)
{
	switch (m_unk0x180) {
	case 1:
	case 4:
		StateActive(p_time);
		return 1;
	case 3:
		StateInAir(p_time);
		return 1;
	default:
		return 0;
	}
}

// FUNCTION: LEGORACERS2 0x495ef0
void cBonusPickup::StateActive(float p_time)
{
	if (m_unk0x190 > 0.0f) {
		m_unk0x190 -= p_time;
		if (m_unk0x190 < 0.0f) {
			m_unk0x190 = 0;
			SetState(1, 0, 0);
		}
	}

	m_unk0x188 += p_time;
	if (m_unk0x188 > 0.05f) {
		m_unk0x188 -= 0.05f;
	}

	m_unk0x18c += p_time;
	if (m_unk0x18c > k_unk0x534480) {
		m_unk0x18c -= k_unk0x534480;
	}

	Vector pos = m_pos;
	pos.m_y = (float) sin(((g_unk0x5781f0 * g_pi) * m_unk0x18c) * 2.0f) * k_unk0x534484 + pos.m_y;
	m_unk0x184->SetPos(&pos);
}

// FUNCTION: LEGORACERS2 0x495ff0
void cBonusPickup::StateInAir(float p_time)
{
	m_unk0x188 = p_time + m_unk0x188;

	if (m_unk0x188 > k_unk0x534488) {
		SetState(0, 0, 0);
		g_unk0x5543f8.FUN_00496120()->FUN_00496130()->InitiateHotFragments(m_unk0x184->GetPos(), 0.75f, 3.0f, 0x50, 0xffff00, 1.0f);
		return;
	}

	float t = m_unk0x188 * g_unk0x5780d0;
	Vector pos = m_unk0x194;
	Vector vel = m_unk0x1a0;
	vel.m_x = vel.m_x * t;
	vel.m_y = vel.m_y * t;
	vel.m_z = vel.m_z * t;
	vel.m_y = (float) sin(t * g_pi) * k_unk0x53448c + vel.m_y;
	pos += vel;
	m_unk0x184->SetPos(&pos);
}

// Inline, defined after its one caller (0x495ff0), so that caller keeps the call and the body is a
// COMDAT the link folds with cMobilePhysics::VTable0x28 (the original's cMobilePhysics slot 0x28 is 0x496120).
// FUNCTION: LEGORACERS2 0x496120 FOLDED
inline cUnk0x496120* cGameManager::FUN_00496120()
{
	return (cUnk0x496120*) m_unk0xa4; // the "Effects Manager"
}

// FUNCTION: LEGORACERS2 0x496130
cUnk0x496130* cUnk0x496120::FUN_00496130()
{
	return m_unk0x64;
}

// FUNCTION: LEGORACERS2 0x496140
void cBonusPickup::Render()
{
	if (IsVisible()) {
		g_unk0x5544a4->RenderBonusPickup(this);
	}
}

// FUNCTION: LEGORACERS2 0x496160
int cBonusPickup::VTable0x34(sContact* p_contact)
{
	cObject* other = p_contact->m_shapeA->m_owner;
	if (this == other) {
		other = p_contact->m_shapeB->m_owner;
	}

	if (other->m_unk0x54->VTable0x00(0)) {
		other->VTable0x3c(&g_hitABonusPickup, this);
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4961b0
int cBonusPickup::VTable0x20()
{
	int result = cMobilePhysics::StandardUpdatePhysics();

	float lo = m_unk0x1ac.m_x + 3.0f;
	if (lo > m_pos.m_x) {
		m_pos.m_x = lo;
	}
	else {
		float hi = m_unk0x1b8.m_x - 3.0f;
		if (hi < m_pos.m_x) {
			m_pos.m_x = hi;
		}
	}

	lo = m_unk0x1ac.m_z + 3.0f;
	if (lo > m_pos.m_z) {
		m_pos.m_z = lo;
	}
	else {
		float hi = m_unk0x1b8.m_z - 3.0f;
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
	case 0:
	case 2:
		FUN_inline_SetBit8(&m_flags);
		FUN_inline_SetBit2(&m_flags);
		FUN_004b9830((cCollisionObject*) m_unk0x08);
		FUN_inline_SetBit8(&m_unk0x184->m_flags);
		break;
	case 1:
		FUN_inline_ClearBit8(&m_flags);
		FUN_inline_ClearBit2(&m_flags);
		FUN_004b9850(m_unk0x08);
		FUN_inline_ClearBit8(&m_unk0x184->m_flags);
		break;
	case 3:
		m_unk0x194 = *p_a;
		m_unk0x1a0 = *p_b;
		m_unk0x1a0 -= m_unk0x194;
		FUN_inline_SetBit8(&m_flags);
		FUN_inline_SetBit2(&m_flags);
		FUN_004b9830((cCollisionObject*) m_unk0x08);
		FUN_inline_ClearBit8(&m_unk0x184->m_flags);
		break;
	case 4:
		FUN_inline_SetBit8(&m_flags);
		FUN_inline_ClearBit2(&m_flags);
		FUN_004b9850(m_unk0x08);
		FUN_inline_ClearBit8(&m_unk0x184->m_flags);
		m_unk0x190 = 2.0f;
		break;
	}

	m_unk0x180 = p_mode;
}

// FUNCTION: LEGORACERS2 0x496430
int cBonusPickup::IgnoreRacerCollision()
{
	return m_unk0x190 > 0.0f;
}

// Object factory registered under the class name; the compiler-generated dynamic initialiser
// (0x496480 thunk, 0x496490) constructs it.
// VTABLE: LEGORACERS2 0x534530
class cRegisterBonusPickup : public cObjectFactory {
public:
	cRegisterBonusPickup() : cObjectFactory("cBonusPickup") {}
	virtual cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc);
};

// FUNCTION: LEGORACERS2 0x496450
cObject* cRegisterBonusPickup::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cBonusPickup(p_desc);
}

// GLOBAL: LEGORACERS2 0x5781f8
static cRegisterBonusPickup g_bonusPickupFactory;

// GLOBAL: LEGORACERS2 0x549334
cObjectFactory* g_unk0x549334 = &g_bonusPickupFactory;
