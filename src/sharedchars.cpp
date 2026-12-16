#include "speedconv.h"
#include "gamestatics.h"
#include "maths.h"
#include "sharedchars.h"
#include "descinit.h"
#include "minifig.h"
#include "chardb.h"
#include "mech.h"



inline void SetPlacement(cCharacter* p_c, const Vector& p_pos, const Quaternion& p_rot)
{
	p_c->m_unk0xbc.Vector::operator=(p_pos);
	p_c->m_unk0xc8.Quaternion::operator=(p_rot);
}

// Static initialisers: 0x47b4f0/0x47b500 (2 pi, from maths.h), 0x47b510/0x47b520 (NoName),
// 0x47b530/0x47b540, 0x47b560/0x47b570, 0x47b7a0/0x47b7b0, 0x47b960/0x47b970, 0x47bab0/0x47bac0,
// 0x47bc00/0x47bc10, 0x47be40/0x47be50 (the descriptions). The static destructor stub 0x47b5d0
// belongs to the instance in Instance.

// FUNCTION: LEGORACERS2 0x47b590
cActorFactory* cActorFactory::Instance()
{
	static cActorFactory instance;
	return &instance;
}

// FUNCTION: LEGORACERS2 0x47b5e0
cActorFactory::cActorFactory()
{
	m_sparky = 0;
	m_sparkyCount = 0;
	m_bossMech = 0;
	m_bossMechCount = 0;
	m_alienQueen = 0;
	m_alienQueenCount = 0;
	m_rocketRacer = 0;
	m_rocketRacerCount = 0;
	m_berg = 0;
	m_bergCount = 0;
	m_sanister = 0;
	m_sanisterCount = 0;
}

// FUNCTION: LEGORACERS2 0x47b610
cSkeleton* cActorFactory::NewActor(int p_which)
{
	switch (p_which) {
	case tActorBossMech:
		return NewBossMech();
	case tActorSparky:
		return NewSparky();
	case tActorAlienQueen:
		return NewAlienQueen();
	case tActorRocketRacer:
		return NewRocketRacer();
	case tActorBerg:
		return NewBerg();
	case tActorSanister:
		return NewSanister();
	default:
		return 0;
	}
}

// FUNCTION: LEGORACERS2 0x47b670
void cActorFactory::DeleteActor(int p_which)
{
	switch (p_which) {
	case tActorSparky:
		if (--m_sparkyCount == 0) {
			m_sparky->ShutDownObject();
			delete m_sparky;
			m_sparky = 0;
		}
		break;
	case tActorRocketRacer:
		if (--m_rocketRacerCount == 0) {
			m_rocketRacer->ShutDownObject();
			delete m_rocketRacer;
			m_rocketRacer = 0;
		}
		break;
	case tActorAlienQueen:
		if (--m_alienQueenCount == 0) {
			m_alienQueen->ShutDownObject();
			delete m_alienQueen;
			m_alienQueen = 0;
		}
		break;
	case tActorBossMech:
		if (--m_bossMechCount == 0) {
			m_bossMech->ShutDownObject();
			delete m_bossMech;
			m_bossMech = 0;
		}
		break;
	case tActorBerg:
		if (--m_bergCount == 0) {
			m_berg->ShutDownObject();
			delete m_berg;
			m_berg = 0;
		}
		break;
	case tActorSanister:
		if (--m_sanisterCount == 0) {
			m_sanister->ShutDownObject();
			delete m_sanister;
			m_sanister = 0;
		}
		break;
	}
}

// GLOBAL: LEGORACERS2 0x572780
sCharDesc InitSparky(0, 6, 0, 0, 0, NoName);

// FUNCTION: LEGORACERS2 0x47b7d0
cSkeleton* cActorFactory::NewSparky()
{
	if (!m_sparky) {
		cBodypartManager* table = gTheGameManager.m_pBodypartManager;
		int local;
		InitSparky.m_unk0x3c = table->GetHeadID("sparky", local);
		InitSparky.m_unk0x40 = InitSparky.m_unk0x3c;
		InitSparky.m_unk0x44 = table->GetTorsoID("sparky", local);
		InitSparky.m_unk0x48 = table->GetLegsID("sparky");
		m_sparky = new cCharacter(InitSparky);
		m_sparky->GetControl().SetNoAutoDelete(1);
		SetPlacement(m_sparky, Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f));
		m_sparky->InitialiseObject();
	}

	m_sparkyCount++;
	return m_sparky->m_unk0x64;
}

// FUNCTION: LEGORACERS2 0x47b8f0
cStaticChar* cActorFactory::NewBossMech()
{
	if (!m_bossMech) {
		m_bossMech = new cStaticChar(MechInit);
		m_bossMech->GetControl().SetNoAutoDelete(1);
		m_bossMech->InitialiseObject();
		cObjectControl& flags = m_bossMech->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
		flags.SetPhysicsSleep(1);
	}

	m_bossMechCount++;
	return m_bossMech;
}

// GLOBAL: LEGORACERS2 0x572ac8
sCharDesc InitAlienQueen(0, 6, 0, 0, 0, NoName);

// FUNCTION: LEGORACERS2 0x47b990
cSkeleton* cActorFactory::NewAlienQueen()
{
	if (!m_alienQueen) {
		cBodypartManager* table = gTheGameManager.m_pBodypartManager;
		int local;
		InitAlienQueen.m_unk0x3c = table->GetHeadID("rigel", local);
		InitAlienQueen.m_unk0x44 = table->GetTorsoID("rigel", local);
		InitAlienQueen.m_unk0x40 = -1;
		m_alienQueen = new cCharacter(InitAlienQueen);
		m_alienQueen->GetControl().SetNoAutoDelete(1);
		SetPlacement(m_alienQueen, Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f));
		m_alienQueen->InitialiseObject();
	}

	m_alienQueenCount++;
	return m_alienQueen->m_unk0x64;
}

// GLOBAL: LEGORACERS2 0x572a60
sCharDesc InitRocketRacer(0, 6, 0, 0, 0, NoName);

// FUNCTION: LEGORACERS2 0x47bae0
cSkeleton* cActorFactory::NewRocketRacer()
{
	if (!m_rocketRacer) {
		cBodypartManager* table = gTheGameManager.m_pBodypartManager;
		int local;
		InitRocketRacer.m_unk0x3c = table->GetHeadID("rocket racer", local);
		InitRocketRacer.m_unk0x40 = InitRocketRacer.m_unk0x3c;
		InitRocketRacer.m_unk0x44 = table->GetTorsoID("rocket racer", local);
		InitRocketRacer.m_unk0x48 = table->GetLegsID("rocket racer");
		m_rocketRacer = new cCharacter(InitRocketRacer);
		m_rocketRacer->GetControl().SetNoAutoDelete(1);
		SetPlacement(m_rocketRacer, Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f));
		m_rocketRacer->InitialiseObject();
	}

	m_rocketRacerCount++;
	return m_rocketRacer->m_unk0x64;
}

// The description of the static character in slot 5 (filled by the static initialiser 0x47bc10): a
// character body description with the martian skeleton and the Berg's animation files.
// GLOBAL: LEGORACERS2 0x572850
sInitSkeleton InitBerg = sInitSkeleton(
	sInitGeneralMobile(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
		sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
			5.0f, 0.3f, 0), 100.0f, MatDiag(0.01f, 0.01f, 0.01f)),
		sDescFileName("game data\\animation\\theberg\\theberg.md2"), 1),
	sDescFileName("game data\\animation\\theberg\\theberg.bsb"),
	sDescFileName("game data\\animation\\martian\\martian.skn"));

// FUNCTION: LEGORACERS2 0x47bdf0
cStaticChar* cActorFactory::NewBerg()
{
	if (!m_berg) {
		m_berg = new cStaticChar(InitBerg);
		m_berg->InitialiseObject();
		cObjectControl& flags = m_berg->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
		flags.SetNoAutoDelete(1);
	}

	m_bergCount++;
	return m_berg;
}

// GLOBAL: LEGORACERS2 0x5727e8
sCharDesc InitSanister(0, 6, 0, 0, 0, NoName);

// FUNCTION: LEGORACERS2 0x47be70
cSkeleton* cActorFactory::NewSanister()
{
	if (!m_sanister) {
		cBodypartManager* table = gTheGameManager.m_pBodypartManager;
		int local;
		InitSanister.m_unk0x3c = table->GetHeadID("sam sanister", local);
		InitSanister.m_unk0x40 = InitSanister.m_unk0x3c;
		InitSanister.m_unk0x44 = table->GetTorsoID("sam sanister", local);
		InitSanister.m_unk0x48 = table->GetLegsID("sam sanister");
		m_sanister = new cCharacter(InitSanister);
		m_sanister->GetControl().SetNoAutoDelete(1);
		SetPlacement(m_sanister, Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f));
		m_sanister->InitialiseObject();
	}

	m_sanisterCount++;
	return m_sanister->m_unk0x64;
}
