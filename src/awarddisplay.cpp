#include "awarddisplay.h"
#include "generalmobile.h"

// Static initialisers: 0x439070/0x439080 (2 pi, from maths.h), 0x439090/0x4390a0 and
// 0x4390c0/0x4390d0 (the two values below), 0x4390f0/0x439100 (the factory).

// GLOBAL: LEGORACERS2 0x530ac8
static const float g_unkEight = 0.8f;
static float g_unkBlend = g_unkEight * 3.0f - g_unkEight;
// GLOBAL: LEGORACERS2 0x530acc
static const float g_unkQuarter = 0.25f;
static float g_unkInvQuarter = 1.0f / g_unkQuarter;

// GLOBAL: LEGORACERS2 0x56c2f0
cAwardDisplayFactory g_awardDisplayFactory = cAwardDisplayFactory("cAwardDisplay");

// GLOBAL: LEGORACERS2 0x541b64
cObjectFactory* g_unk0x541b64 = &g_awardDisplayFactory;

// FUNCTION: LEGORACERS2 0x439120
cObject* cAwardDisplayFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cAwardDisplay(p_desc);
}

// SYNTHETIC: LEGORACERS2 0x4391c0
// cAwardDisplay::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4391b0
int cAwardDisplay::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x4391e0
void cAwardDisplay::FUN_004a2f10()
{
	if (!(m_flags & 0x800000)) {
		m_model1 = cModel::FUN_004a7d40((const char*) &m_name1, 1, 0, 0);
		m_model2 = cModel::FUN_004a7d40((const char*) &m_name2, 1, 0, 0);
	}

	cGeneralStatic::FUN_004a2f10();

	if (FUN_004392d0()) {
		m_unk0x1c0 = 1;
		m_unk0x48->m_unk0x08 = (sUnk0x48Inner*) m_model2;
	}
}

// FUNCTION: LEGORACERS2 0x439250
void cAwardDisplay::FUN_004a2fe0()
{
	m_unk0x48->m_unk0x08 = (sUnk0x48Inner*) m_model1;
	((cGeneralMobile*) this)->cGeneralMobile::FUN_004a2fe0(); // the original shares 0x4bcef0 with cGeneralMobile
	g_modelCache.FUN_004a7a70(m_model2);
	g_modelCache.FUN_004a7a70(m_model1);
}

// FUNCTION: LEGORACERS2 0x439290
int cAwardDisplay::VTable0x18(float p_time)
{
	int result = 0;

	if (m_unk0x1c0 == 0 && FUN_004392d0()) {
		result = 1;
		m_unk0x1c0 = result;
		m_unk0x48->m_unk0x08 = (sUnk0x48Inner*) m_model2;
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4392d0
int cAwardDisplay::FUN_004392d0()
{
	sUnlocks first = g_unk0x554484->m_unlocks;

	switch (m_type) {
	case 0:
	case 1:
	case 2:
	case 3:
		return first.FUN_00410d70(g_unk0x53e3c0->m_unk0x0c, m_type + 1);
	case 4:
	case 5:
	case 6:
		return first.FUN_00410dc0(g_unk0x53e3c0->m_unk0x0c, m_type - 4);
	case 7:
		break;
	default:
		return 0;
	}

	if (g_unk0x53e3c0->m_unk0x0c == 4) {
		return g_unk0x554484->m_unk0x1e00;
	}

	return g_unk0x554484->m_medals.FUN_00410eb0(g_unk0x53e3c0->m_unk0x0c);
}
