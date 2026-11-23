#include "speedconv.h"
#include "maths.h"
#include "sharedchars.h"
#include "descinit.h"
#include "minifig.h"

struct sVec3SC : public Vector {
	sVec3SC(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

struct sQuatSC : public Quaternion {
	sQuatSC(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

inline void FUN_inline_Place(cCharacter* p_c, const Vector& p_pos, const Quaternion& p_rot)
{
	*(Vector*) &p_c->m_unk0xbc = p_pos;
	*(Quaternion*) &p_c->m_unk0xc8 = p_rot;
}

// Static initialisers: 0x47b4f0/0x47b500 (2 pi, from maths.h), 0x47b510/0x47b520 (g_noName),
// 0x47b530/0x47b540, 0x47b560/0x47b570, 0x47b7a0/0x47b7b0, 0x47b960/0x47b970, 0x47bab0/0x47bac0,
// 0x47bc00/0x47bc10, 0x47be40/0x47be50 (the descriptions). The static destructor stub 0x47b5d0
// belongs to the instance in Instance.

// GLOBAL: LEGORACERS2 0x572a48
String24 g_noName = String24("noname");

// GLOBAL: LEGORACERS2 0x547aa8
float g_unk0x547aa8 = 0.5f;

// GLOBAL: LEGORACERS2 0x572740
float g_unk0x572740 = 1.0f / g_unk0x547aa8;

// GLOBAL: LEGORACERS2 0x5331a4
const float g_unk0x5331a4 = 0.25f;

// GLOBAL: LEGORACERS2 0x572a40
float g_unk0x572a40 = 1.0f / g_unk0x5331a4;

// FUNCTION: LEGORACERS2 0x47b590
cActorFactory* cActorFactory::Instance()
{
	static cActorFactory instance;
	return &instance;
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
void* cActorFactory::NewActor(int p_which)
{
	switch (p_which) {
	case 2:
		return NewBossMech();
	case 1:
		return (void*) NewSparky();
	case 3:
		return (void*) NewAlienQueen();
	case 4:
		return (void*) NewRocketRacer();
	case 5:
		return NewBerg();
	case 6:
		return (void*) NewSanister();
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
			m_obj1->ShutDownObject();
			delete m_obj1;
			m_obj1 = 0;
		}
		break;
	case 4:
		if (--m_count4 == 0) {
			m_obj4->ShutDownObject();
			delete m_obj4;
			m_obj4 = 0;
		}
		break;
	case 3:
		if (--m_count3 == 0) {
			m_obj3->ShutDownObject();
			delete m_obj3;
			m_obj3 = 0;
		}
		break;
	case 2:
		if (--m_count2 == 0) {
			m_obj2->ShutDownObject();
			delete m_obj2;
			m_obj2 = 0;
		}
		break;
	case 5:
		if (--m_count5 == 0) {
			m_obj5->ShutDownObject();
			delete m_obj5;
			m_obj5 = 0;
		}
		break;
	case 6:
		if (--m_count6 == 0) {
			m_obj6->ShutDownObject();
			delete m_obj6;
			m_obj6 = 0;
		}
		break;
	}
}

// GLOBAL: LEGORACERS2 0x572780
sCharDesc InitSparky(0, 6, 0, 0, 0, g_noName);

// FUNCTION: LEGORACERS2 0x47b7d0
int cActorFactory::NewSparky()
{
	if (!m_obj1) {
		cBodypartManager* table = g_unk0x554494;
		int local;
		InitSparky.m_unk0x3c = table->GetHeadID("sparky", &local);
		InitSparky.m_unk0x40 = InitSparky.m_unk0x3c;
		InitSparky.m_unk0x44 = table->GetTorsoID("sparky", &local);
		InitSparky.m_unk0x48 = table->GetLegsID("sparky");
		m_obj1 = new cCharacter(&InitSparky);
		m_obj1->m_flags |= 0x400000;
		FUN_inline_Place(m_obj1, sVec3SC(0.0f, 0.0f, 0.0f), sQuatSC(sVec3SC(0.0f, 0.0f, 0.0f), 1.0f));
		m_obj1->InitialiseObject();
	}

	m_count1++;
	return (int) m_obj1->m_unk0x64;
}

// FUNCTION: LEGORACERS2 0x47b8f0
cStaticChar* cActorFactory::NewBossMech()
{
	if (!m_obj2) {
		m_obj2 = new cStaticChar((sSkeletonDesc*) &g_unk0x56e2a0);
		m_obj2->m_flags |= 0x400000;
		m_obj2->InitialiseObject();
		unsigned int& flags = m_obj2->m_flags;
		if ((flags & 2) != 2) {
			flags |= 2;
		}
	}

	m_count2++;
	return m_obj2;
}

// GLOBAL: LEGORACERS2 0x572ac8
sCharDesc InitAlienQueen(0, 6, 0, 0, 0, g_noName);

// FUNCTION: LEGORACERS2 0x47b990
int cActorFactory::NewAlienQueen()
{
	if (!m_obj3) {
		cBodypartManager* table = g_unk0x554494;
		int local;
		InitAlienQueen.m_unk0x3c = table->GetHeadID("rigel", &local);
		InitAlienQueen.m_unk0x44 = table->GetTorsoID("rigel", &local);
		InitAlienQueen.m_unk0x40 = -1;
		m_obj3 = new cCharacter(&InitAlienQueen);
		m_obj3->m_flags |= 0x400000;
		FUN_inline_Place(m_obj3, sVec3SC(0.0f, 0.0f, 0.0f), sQuatSC(sVec3SC(0.0f, 0.0f, 0.0f), 1.0f));
		m_obj3->InitialiseObject();
	}

	m_count3++;
	return (int) m_obj3->m_unk0x64;
}

// GLOBAL: LEGORACERS2 0x572a60
sCharDesc InitRocketRacer(0, 6, 0, 0, 0, g_noName);

// FUNCTION: LEGORACERS2 0x47bae0
int cActorFactory::NewRocketRacer()
{
	if (!m_obj4) {
		cBodypartManager* table = g_unk0x554494;
		int local;
		InitRocketRacer.m_unk0x3c = table->GetHeadID("rocket racer", &local);
		InitRocketRacer.m_unk0x40 = InitRocketRacer.m_unk0x3c;
		InitRocketRacer.m_unk0x44 = table->GetTorsoID("rocket racer", &local);
		InitRocketRacer.m_unk0x48 = table->GetLegsID("rocket racer");
		m_obj4 = new cCharacter(&InitRocketRacer);
		m_obj4->m_flags |= 0x400000;
		FUN_inline_Place(m_obj4, sVec3SC(0.0f, 0.0f, 0.0f), sQuatSC(sVec3SC(0.0f, 0.0f, 0.0f), 1.0f));
		m_obj4->InitialiseObject();
	}

	m_count4++;
	return (int) m_obj4->m_unk0x64;
}

// The description of the static character in slot 5 (filled by the static initialiser 0x47bc10): a
// character body description with the martian skeleton and the Berg's animation files.
// GLOBAL: LEGORACERS2 0x572850
sBodyDescInit InitBerg = sBodyDescInit(
	sMobileDescInit(sObjectDescHeader(2, String24("NoName"), String24(g_unk0x553888)),
		sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
			5.0f, 0.3f, 0.0f), 100.0f, sDescVec3(0.01f, 0.01f, 0.01f)),
		sDescFileName("game data\\animation\\theberg\\theberg.md2"), 1),
	sDescFileName("game data\\animation\\theberg\\theberg.bsb"),
	sDescFileName("game data\\animation\\martian\\martian.skn"));

// FUNCTION: LEGORACERS2 0x47bdf0
cStaticChar* cActorFactory::NewBerg()
{
	if (!m_obj5) {
		m_obj5 = new cStaticChar((sSkeletonDesc*) &InitBerg);
		m_obj5->InitialiseObject();
		unsigned int& flags = m_obj5->m_flags;
		flags |= 0x400000;
	}

	m_count5++;
	return m_obj5;
}

// GLOBAL: LEGORACERS2 0x5727e8
sCharDesc InitSanister(0, 6, 0, 0, 0, g_noName);

// FUNCTION: LEGORACERS2 0x47be70
int cActorFactory::NewSanister()
{
	if (!m_obj6) {
		cBodypartManager* table = g_unk0x554494;
		int local;
		InitSanister.m_unk0x3c = table->GetHeadID("sam sanister", &local);
		InitSanister.m_unk0x40 = InitSanister.m_unk0x3c;
		InitSanister.m_unk0x44 = table->GetTorsoID("sam sanister", &local);
		InitSanister.m_unk0x48 = table->GetLegsID("sam sanister");
		m_obj6 = new cCharacter(&InitSanister);
		m_obj6->m_flags |= 0x400000;
		FUN_inline_Place(m_obj6, sVec3SC(0.0f, 0.0f, 0.0f), sQuatSC(sVec3SC(0.0f, 0.0f, 0.0f), 1.0f));
		m_obj6->InitialiseObject();
	}

	m_count6++;
	return (int) m_obj6->m_unk0x64;
}
