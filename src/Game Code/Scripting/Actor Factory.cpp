#include "Engine/Core/Speed Conversion.h"
#include "Game Code/Game Objects/Game Statics.h"
#include "Engine/Core/maths.h"
#include "Game Code/Scripting/Actor Factory.h"
#include "Engine/Core/Description Init.h"
#include "Game Code/Game Objects/Minifigs.h"
#include "Game Code/Game Objects/Minifig Bodyparts.h"
#include "Game Code/Game Objects/Lego Mech Racer.h"

// match-only GUARD-PAD (rules D35, D37): 1 unused class-static declaration moves the guard of this unit to the original
// .bss place. Likely stands in for class statics the original headers declared; remove when header work finds them.
struct sGuardPad {
	static int s_pad00;
};



inline void SetPlacement(cCharacter* p_c, const Vector& p_pos, const Quaternion& p_rot)
{
	p_c->m_StartPos.Vector::operator=(p_pos);
	p_c->m_StartRot.Quaternion::operator=(p_rot);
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
	m_pSparky = 0;
	m_SparkyCount = 0;
	m_pBossMech = 0;
	m_BossMechCount = 0;
	m_pAlienQueen = 0;
	m_AlienQueenCount = 0;
	m_pRocketRacer = 0;
	m_RocketRacerCount = 0;
	m_pBerg = 0;
	m_BergCount = 0;
	m_pSanister = 0;
	m_SanisterCount = 0;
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
		if (--m_SparkyCount == 0) {
			m_pSparky->ShutDownObject();
			delete m_pSparky;
			m_pSparky = 0;
		}
		break;
	case tActorRocketRacer:
		if (--m_RocketRacerCount == 0) {
			m_pRocketRacer->ShutDownObject();
			delete m_pRocketRacer;
			m_pRocketRacer = 0;
		}
		break;
	case tActorAlienQueen:
		if (--m_AlienQueenCount == 0) {
			m_pAlienQueen->ShutDownObject();
			delete m_pAlienQueen;
			m_pAlienQueen = 0;
		}
		break;
	case tActorBossMech:
		if (--m_BossMechCount == 0) {
			m_pBossMech->ShutDownObject();
			delete m_pBossMech;
			m_pBossMech = 0;
		}
		break;
	case tActorBerg:
		if (--m_BergCount == 0) {
			m_pBerg->ShutDownObject();
			delete m_pBerg;
			m_pBerg = 0;
		}
		break;
	case tActorSanister:
		if (--m_SanisterCount == 0) {
			m_pSanister->ShutDownObject();
			delete m_pSanister;
			m_pSanister = 0;
		}
		break;
	}
}

// GLOBAL: LEGORACERS2 0x572780
sCharDesc InitSparky(0, 6, 0, 0, 0, NoName);

// FUNCTION: LEGORACERS2 0x47b7d0
cSkeleton* cActorFactory::NewSparky()
{
	if (!m_pSparky) {
		cBodypartManager* table = gTheGameManager.pBodypartManager;
		int local;
		InitSparky.m_HeadID = table->GetHeadID("sparky", local);
		InitSparky.m_FaceID = InitSparky.m_HeadID;
		InitSparky.m_TorsoID = table->GetTorsoID("sparky", local);
		InitSparky.m_LegsID = table->GetLegsID("sparky");
		m_pSparky = new cCharacter(InitSparky);
		m_pSparky->GetControl().SetNoAutoDelete(1);
		SetPlacement(m_pSparky, Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f));
		m_pSparky->InitialiseObject();
	}

	m_SparkyCount++;
	return m_pSparky->m_pBody;
}

// FUNCTION: LEGORACERS2 0x47b8f0
cStaticChar* cActorFactory::NewBossMech()
{
	if (!m_pBossMech) {
		m_pBossMech = new cStaticChar(MechInitSkel);
		m_pBossMech->GetControl().SetNoAutoDelete(1);
		m_pBossMech->InitialiseObject();
		cObjectControl& flags = m_pBossMech->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
		flags.SetPhysicsSleep(1);
	}

	m_BossMechCount++;
	return m_pBossMech;
}

// GLOBAL: LEGORACERS2 0x572ac8
sCharDesc InitAlienQueen(0, 6, 0, 0, 0, NoName);

// FUNCTION: LEGORACERS2 0x47b990
cSkeleton* cActorFactory::NewAlienQueen()
{
	if (!m_pAlienQueen) {
		cBodypartManager* table = gTheGameManager.pBodypartManager;
		int local;
		InitAlienQueen.m_HeadID = table->GetHeadID("rigel", local);
		InitAlienQueen.m_TorsoID = table->GetTorsoID("rigel", local);
		InitAlienQueen.m_FaceID = -1;
		m_pAlienQueen = new cCharacter(InitAlienQueen);
		m_pAlienQueen->GetControl().SetNoAutoDelete(1);
		SetPlacement(m_pAlienQueen, Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f));
		m_pAlienQueen->InitialiseObject();
	}

	m_AlienQueenCount++;
	return m_pAlienQueen->m_pBody;
}

// GLOBAL: LEGORACERS2 0x572a60
sCharDesc InitRocketRacer(0, 6, 0, 0, 0, NoName);

// FUNCTION: LEGORACERS2 0x47bae0
cSkeleton* cActorFactory::NewRocketRacer()
{
	if (!m_pRocketRacer) {
		cBodypartManager* table = gTheGameManager.pBodypartManager;
		int local;
		InitRocketRacer.m_HeadID = table->GetHeadID("rocket racer", local);
		InitRocketRacer.m_FaceID = InitRocketRacer.m_HeadID;
		InitRocketRacer.m_TorsoID = table->GetTorsoID("rocket racer", local);
		InitRocketRacer.m_LegsID = table->GetLegsID("rocket racer");
		m_pRocketRacer = new cCharacter(InitRocketRacer);
		m_pRocketRacer->GetControl().SetNoAutoDelete(1);
		SetPlacement(m_pRocketRacer, Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f));
		m_pRocketRacer->InitialiseObject();
	}

	m_RocketRacerCount++;
	return m_pRocketRacer->m_pBody;
}

// The description of the static character in slot 5 (filled by the static initialiser 0x47bc10): a
// character body description with the martian skeleton and the Berg's animation files.
// GLOBAL: LEGORACERS2 0x572850
sInitSkeleton InitBerg = sInitSkeleton(
	sInitGeneralMobile(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24("")),
		sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
			5.0f, 0.3f, 0), 100.0f, MatDiag(0.01f, 0.01f, 0.01f)),
		"game data\\animation\\theberg\\theberg.md2", 1),
	"game data\\animation\\theberg\\theberg.bsb",
	"game data\\animation\\martian\\martian.skn");

// FUNCTION: LEGORACERS2 0x47bdf0
cStaticChar* cActorFactory::NewBerg()
{
	if (!m_pBerg) {
		m_pBerg = new cStaticChar(InitBerg);
		m_pBerg->InitialiseObject();
		cObjectControl& flags = m_pBerg->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
		flags.SetNoAutoDelete(1);
	}

	m_BergCount++;
	return m_pBerg;
}

// GLOBAL: LEGORACERS2 0x5727e8
sCharDesc InitSanister(0, 6, 0, 0, 0, NoName);

// FUNCTION: LEGORACERS2 0x47be70
cSkeleton* cActorFactory::NewSanister()
{
	if (!m_pSanister) {
		cBodypartManager* table = gTheGameManager.pBodypartManager;
		int local;
		InitSanister.m_HeadID = table->GetHeadID("sam sanister", local);
		InitSanister.m_FaceID = InitSanister.m_HeadID;
		InitSanister.m_TorsoID = table->GetTorsoID("sam sanister", local);
		InitSanister.m_LegsID = table->GetLegsID("sam sanister");
		m_pSanister = new cCharacter(InitSanister);
		m_pSanister->GetControl().SetNoAutoDelete(1);
		SetPlacement(m_pSanister, Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f));
		m_pSanister->InitialiseObject();
	}

	m_SanisterCount++;
	return m_pSanister->m_pBody;
}
