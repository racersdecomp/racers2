#include "maths.h"
#include "sharedchars.h"
#include "descinit.h"
#include "minifig.h"

struct sVec3SC : public sVec3 {
	sVec3SC(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

struct sQuatSC : public sQuat {
	sQuatSC(const sVec3& p_v, float p_w)
	{
		*(sVec3*) this = p_v;
		m_w = p_w;
	}
};

inline void FUN_inline_Place(cCharacter* p_c, const sVec3& p_pos, const sQuat& p_rot)
{
	*(sVec3*) &p_c->m_unk0xbc = p_pos;
	*(sQuat*) &p_c->m_unk0xc8 = p_rot;
}

// Static initialisers: 0x47b4f0/0x47b500 (2 pi, from maths.h), 0x47b510/0x47b520 (g_noName),
// 0x47b530/0x47b540, 0x47b560/0x47b570, 0x47b7a0/0x47b7b0, 0x47b960/0x47b970, 0x47bab0/0x47bac0,
// 0x47bc00/0x47bc10, 0x47be40/0x47be50 (the descriptions). The static destructor stub 0x47b5d0
// belongs to the instance in FUN_0047b590.

// GLOBAL: LEGORACERS2 0x572a48
sName24 g_noName = sName24("noname");

// GLOBAL: LEGORACERS2 0x547aa8
float g_unk0x547aa8 = 0.5f;

// GLOBAL: LEGORACERS2 0x572740
float g_unk0x572740 = 1.0f / g_unk0x547aa8;

// GLOBAL: LEGORACERS2 0x5331a4
const float g_unk0x5331a4 = 0.25f;

// GLOBAL: LEGORACERS2 0x572a40
float g_unk0x572a40 = 1.0f / g_unk0x5331a4;

// FUNCTION: LEGORACERS2 0x47b590
cActorFactory* cActorFactory::FUN_0047b590()
{
	static cActorFactory s_instance;
	return &s_instance;
}

// FUNCTION: LEGORACERS2 0x47b5e0
cActorFactory::cActorFactory()
{
	m_obj1 = 0;
	m_count1 = 0;
	m_obj2 = 0;
	m_count2 = 0;
	m_obj3 = 0;
	m_count3 = 0;
	m_obj4 = 0;
	m_count4 = 0;
	m_obj5 = 0;
	m_count5 = 0;
	m_obj6 = 0;
	m_count6 = 0;
}

// FUNCTION: LEGORACERS2 0x47b610
void* cActorFactory::FUN_0047b610(int p_which)
{
	switch (p_which) {
	case 2:
		return FUN_0047b8f0();
	case 1:
		return (void*) FUN_0047b7d0();
	case 3:
		return (void*) FUN_0047b990();
	case 4:
		return (void*) FUN_0047bae0();
	case 5:
		return FUN_0047bdf0();
	case 6:
		return (void*) FUN_0047be70();
	default:
		return 0;
	}
}

// FUNCTION: LEGORACERS2 0x47b670
void cActorFactory::FUN_0047b670(int p_which)
{
	switch (p_which) {
	case 1:
		if (--m_count1 == 0) {
			m_obj1->FUN_004a2fe0();
			delete m_obj1;
			m_obj1 = 0;
		}
		break;
	case 4:
		if (--m_count4 == 0) {
			m_obj4->FUN_004a2fe0();
			delete m_obj4;
			m_obj4 = 0;
		}
		break;
	case 3:
		if (--m_count3 == 0) {
			m_obj3->FUN_004a2fe0();
			delete m_obj3;
			m_obj3 = 0;
		}
		break;
	case 2:
		if (--m_count2 == 0) {
			m_obj2->FUN_004a2fe0();
			delete m_obj2;
			m_obj2 = 0;
		}
		break;
	case 5:
		if (--m_count5 == 0) {
			m_obj5->FUN_004a2fe0();
			delete m_obj5;
			m_obj5 = 0;
		}
		break;
	case 6:
		if (--m_count6 == 0) {
			m_obj6->FUN_004a2fe0();
			delete m_obj6;
			m_obj6 = 0;
		}
		break;
	}
}

// GLOBAL: LEGORACERS2 0x572780
sCharDesc g_unk0x572780(0, 6, 0, 0, 0, g_noName);

// FUNCTION: LEGORACERS2 0x47b7d0
int cActorFactory::FUN_0047b7d0()
{
	if (!m_obj1) {
		cBodypartManager* table = g_unk0x554494;
		int local;
		g_unk0x572780.m_unk0x3c = table->FUN_0044db00("sparky", &local);
		g_unk0x572780.m_unk0x40 = g_unk0x572780.m_unk0x3c;
		g_unk0x572780.m_unk0x44 = table->FUN_0044dcf0("sparky", &local);
		g_unk0x572780.m_unk0x48 = table->FUN_0044dec0("sparky");
		m_obj1 = new cCharacter(&g_unk0x572780);
		m_obj1->m_flags |= 0x400000;
		FUN_inline_Place(m_obj1, sVec3SC(0.0f, 0.0f, 0.0f), sQuatSC(sVec3SC(0.0f, 0.0f, 0.0f), 1.0f));
		m_obj1->FUN_004a2f10();
	}

	m_count1++;
	return (int) m_obj1->m_unk0x64;
}

// FUNCTION: LEGORACERS2 0x47b8f0
cStaticChar* cActorFactory::FUN_0047b8f0()
{
	if (!m_obj2) {
		m_obj2 = new cStaticChar((sSkeletonDesc*) &g_unk0x56e2a0);
		m_obj2->m_flags |= 0x400000;
		m_obj2->FUN_004a2f10();
		unsigned int& flags = m_obj2->m_flags;
		if ((flags & 2) != 2) {
			flags |= 2;
		}
	}

	m_count2++;
	return m_obj2;
}

// GLOBAL: LEGORACERS2 0x572ac8
sCharDesc g_unk0x572ac8(0, 6, 0, 0, 0, g_noName);

// FUNCTION: LEGORACERS2 0x47b990
int cActorFactory::FUN_0047b990()
{
	if (!m_obj3) {
		cBodypartManager* table = g_unk0x554494;
		int local;
		g_unk0x572ac8.m_unk0x3c = table->FUN_0044db00("rigel", &local);
		g_unk0x572ac8.m_unk0x44 = table->FUN_0044dcf0("rigel", &local);
		g_unk0x572ac8.m_unk0x40 = -1;
		m_obj3 = new cCharacter(&g_unk0x572ac8);
		m_obj3->m_flags |= 0x400000;
		FUN_inline_Place(m_obj3, sVec3SC(0.0f, 0.0f, 0.0f), sQuatSC(sVec3SC(0.0f, 0.0f, 0.0f), 1.0f));
		m_obj3->FUN_004a2f10();
	}

	m_count3++;
	return (int) m_obj3->m_unk0x64;
}

// GLOBAL: LEGORACERS2 0x572a60
sCharDesc g_unk0x572a60(0, 6, 0, 0, 0, g_noName);

// FUNCTION: LEGORACERS2 0x47bae0
int cActorFactory::FUN_0047bae0()
{
	if (!m_obj4) {
		cBodypartManager* table = g_unk0x554494;
		int local;
		g_unk0x572a60.m_unk0x3c = table->FUN_0044db00("rocket racer", &local);
		g_unk0x572a60.m_unk0x40 = g_unk0x572a60.m_unk0x3c;
		g_unk0x572a60.m_unk0x44 = table->FUN_0044dcf0("rocket racer", &local);
		g_unk0x572a60.m_unk0x48 = table->FUN_0044dec0("rocket racer");
		m_obj4 = new cCharacter(&g_unk0x572a60);
		m_obj4->m_flags |= 0x400000;
		FUN_inline_Place(m_obj4, sVec3SC(0.0f, 0.0f, 0.0f), sQuatSC(sVec3SC(0.0f, 0.0f, 0.0f), 1.0f));
		m_obj4->FUN_004a2f10();
	}

	m_count4++;
	return (int) m_obj4->m_unk0x64;
}

// The description of the static character in slot 5 (filled by the static initialiser 0x47bc10): a
// character body description with the martian skeleton and the Berg's animation files.
// GLOBAL: LEGORACERS2 0x572850
sBodyDescInit g_unk0x572850 = sBodyDescInit(
	sMobileDescInit(sObjectDescHeader(2, sName24("NoName"), sName24(g_unk0x553888)),
		sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
			5.0f, 0.3f, 0.0f), 100.0f, sDescVec3(0.01f, 0.01f, 0.01f)),
		sDescFileName("game data\\animation\\theberg\\theberg.md2"), 1),
	sDescFileName("game data\\animation\\theberg\\theberg.bsb"),
	sDescFileName("game data\\animation\\martian\\martian.skn"));

// FUNCTION: LEGORACERS2 0x47bdf0
cStaticChar* cActorFactory::FUN_0047bdf0()
{
	if (!m_obj5) {
		m_obj5 = new cStaticChar((sSkeletonDesc*) &g_unk0x572850);
		m_obj5->FUN_004a2f10();
		unsigned int& flags = m_obj5->m_flags;
		flags |= 0x400000;
	}

	m_count5++;
	return m_obj5;
}

// GLOBAL: LEGORACERS2 0x5727e8
sCharDesc g_unk0x5727e8(0, 6, 0, 0, 0, g_noName);

// FUNCTION: LEGORACERS2 0x47be70
int cActorFactory::FUN_0047be70()
{
	if (!m_obj6) {
		cBodypartManager* table = g_unk0x554494;
		int local;
		g_unk0x5727e8.m_unk0x3c = table->FUN_0044db00("sam sanister", &local);
		g_unk0x5727e8.m_unk0x40 = g_unk0x5727e8.m_unk0x3c;
		g_unk0x5727e8.m_unk0x44 = table->FUN_0044dcf0("sam sanister", &local);
		g_unk0x5727e8.m_unk0x48 = table->FUN_0044dec0("sam sanister");
		m_obj6 = new cCharacter(&g_unk0x5727e8);
		m_obj6->m_flags |= 0x400000;
		FUN_inline_Place(m_obj6, sVec3SC(0.0f, 0.0f, 0.0f), sQuatSC(sVec3SC(0.0f, 0.0f, 0.0f), 1.0f));
		m_obj6->FUN_004a2f10();
	}

	m_count6++;
	return (int) m_obj6->m_unk0x64;
}
