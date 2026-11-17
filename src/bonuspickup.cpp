#include "bonuspickup.h"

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
// below (not annotated). 0x495b90 + 0x495ba0 is the dynamic initialiser of g_unk0x5780e0.

// The description of the pickup's child objects (the model name is set when it is used).
struct sBonusPickupDesc : public sGeneralMobileDesc {
	sBonusPickupDesc()
	{
		m_flags = 2;
		m_name = sName24("NoName");
		m_parentName = sName24(g_unk0x553888);
		m_placement.m_pos.m_x = 0.0f;
		m_placement.m_pos.m_y = 0.0f;
		m_placement.m_pos.m_z = 0.0f;
		m_placement.m_rot.m_x = 0.0f;
		m_placement.m_rot.m_y = 0.0f;
		m_placement.m_rot.m_z = 0.0f;
		m_placement.m_rot.m_w = 1.0f;
		m_placement.m_unk0x1c = 0.5f;
		m_placement.m_unk0x20 = 0.5f;
		m_placement.m_unk0x24 = 0.0f;
		((float*) m_unk0x5c)[0] = 1.0f;
		((float*) m_unk0x60)[0] = 1.0f;
		((float*) m_unk0x60)[1] = 1.0f;
		((float*) m_unk0x60)[2] = 1.0f;
		m_mobileFlags = 0;
	}
};

// GLOBAL: LEGORACERS2 0x5780e0
sBonusPickupDesc g_unk0x5780e0;

// GLOBAL: LEGORACERS2 0x5781d8
static sName24 g_noName = sName24("noname");

static const float k_unk0x549330 = 0.5f;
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
void cBonusPickup::FUN_004a2f10()
{
	sVec3 tmp;
	if (!(m_flags & 0x800000)) {
		sFileName name(g_unk0x5544b4->m_unk0xdc);
		g_unk0x5780e0.m_model = name;

		cGeneralMobile* child = new cGeneralMobile(8, &g_unk0x5780e0);
		m_unk0x184 = child;
		child->m_flags |= 0x400000;

		tmp = *GetPos();
		tmp.m_y += 0.5f;
		SetPos(&tmp);
	}

	m_unk0x184->FUN_004a2f10();
	FUN_004b9830((cUnk0x4d7eb0*) m_unk0x184->m_unk0x08);
	m_unk0x188 = 0;
	m_unk0x190 = 0;
	m_unk0x18c = 0;
	m_unk0x180 = 0;
	cGeneralMobile::FUN_004a2f10();

	cUnk0x4c4140* bounds = (cUnk0x4c4140*) g_unk0x53e3c0->m_unk0x48;
	m_unk0x1ac = *bounds->FUN_004c4140(&tmp);
	m_unk0x1b8 = *bounds->FUN_004c41a0(&tmp);
}

// FUNCTION: LEGORACERS2 0x495e80
void cBonusPickup::FUN_004a2fe0()
{
	cGeneralMobile::FUN_004a2fe0();
	m_unk0x184->FUN_004a2fe0();
	delete m_unk0x184;
}

// FUNCTION: LEGORACERS2 0x495eb0
int cBonusPickup::VTable0x18(float p_time)
{
	switch (m_unk0x180) {
	case 1:
	case 4:
		FUN_00495ef0(p_time);
		return 1;
	case 3:
		FUN_00495ff0(p_time);
		return 1;
	default:
		return 0;
	}
}

// FUNCTION: LEGORACERS2 0x495ef0
void cBonusPickup::FUN_00495ef0(float p_time)
{
	if (m_unk0x190 > 0.0f) {
		m_unk0x190 -= p_time;
		if (m_unk0x190 < 0.0f) {
			m_unk0x190 = 0;
			FUN_00496250(1, 0, 0);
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

	sVec3 pos = m_pos;
	pos.m_y = (float) sin(((g_unk0x5781f0 * 3.1415927f) * m_unk0x18c) * 2.0f) * k_unk0x534484 + pos.m_y;
	m_unk0x184->SetPos(&pos);
}

// FUNCTION: LEGORACERS2 0x495ff0
void cBonusPickup::FUN_00495ff0(float p_time)
{
	m_unk0x188 += p_time;

	if (m_unk0x188 > k_unk0x534488) {
		FUN_00496250(0, 0, 0);

		cMobileBody& body = *m_unk0x184;
		g_unk0x5543f8.FUN_00496120()->FUN_00496130()->FUN_00473fb0(body.GetPos(), 0.75f, 3.0f, 0x50, 0xffff00, 1.0f);
		return;
	}

	float t = m_unk0x188 * g_unk0x5780d0;
	sVec3 pos;
	pos.m_x = m_unk0x194.m_x + m_unk0x1a0.m_x * t;
	pos.m_y = m_unk0x194.m_y + (float) sin(t * 3.1415927f) * k_unk0x53448c + m_unk0x1a0.m_y * t;
	pos.m_z = m_unk0x194.m_z + m_unk0x1a0.m_z * t;
	cMobileBody& body = *m_unk0x184;
	body.SetPos(&pos);
}

// Inline, defined after its one caller (0x495ff0), so that caller keeps the call and the body is a
// COMDAT the link folds with cMobileBody::VTable0x28 (the original's cMobileBody slot 0x28 is 0x496120).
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
void cBonusPickup::FUN_004aa790()
{
	if (FUN_004aa540()) {
		g_unk0x5544a4->FUN_004917c0(this);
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
	int result = cMobileBody::FUN_004a67b0();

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
void cBonusPickup::FUN_00496250(int p_mode, sVec3* p_a, sVec3* p_b)
{
	switch (p_mode) {
	case 0:
	case 2:
		FUN_inline_SetBit8(&m_flags);
		FUN_inline_SetBit2(&m_flags);
		FUN_004b9830((cUnk0x4d7eb0*) m_unk0x08);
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
		m_unk0x1a0.m_x -= m_unk0x194.m_x;
		m_unk0x1a0.m_y -= m_unk0x194.m_y;
		m_unk0x1a0.m_z -= m_unk0x194.m_z;
		FUN_inline_SetBit8(&m_flags);
		FUN_inline_SetBit2(&m_flags);
		FUN_004b9830((cUnk0x4d7eb0*) m_unk0x08);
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
int cBonusPickup::FUN_00496430()
{
	return m_unk0x190 > 0.0f;
}

// Object factory registered under the class name; the compiler-generated dynamic initialiser
// (0x496480 thunk, 0x496490) constructs it.
// VTABLE: LEGORACERS2 0x534530
class cBonusPickupFactory : public cObjectFactory {
public:
	cBonusPickupFactory() : cObjectFactory("cBonusPickup") {}
	virtual cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// FUNCTION: LEGORACERS2 0x496450
cObject* cBonusPickupFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cBonusPickup(p_desc);
}

// GLOBAL: LEGORACERS2 0x5781f8
static cBonusPickupFactory g_bonusPickupFactory;

// GLOBAL: LEGORACERS2 0x549334
cObjectFactory* g_unk0x549334 = &g_bonusPickupFactory;
