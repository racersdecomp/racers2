#ifndef SHAREDCHARS_H
#define SHAREDCHARS_H

#include "Game Code/Game Objects/CDF MiniFigs.h"
#include "Engine/Animation/skeleton.h"

// Unit 0x47b4f0 - 0x47bf90: a reference-counted cache of six shared objects (four animated
// characters, "sparky", "rigel", "rocket racer" and "sam sanister", and two static ones built from
// static descriptions). Class and method names are PS2 ("Actor Factory.cpp"); member names are UNSURE-NAME
// (after the New* method that fills each slot).

// Object lookup table at 0x554494: cBodypartManager (CDF MiniFigs.h).

#ifndef FUN_INLINE_QUAT4
#define FUN_INLINE_QUAT4 // also in Actor Factory.h / Lego Normal Racer.h
#endif

// The animated character and its description are cLegoMiniFig / sInitLegoMiniFig (CDF MiniFigs.h,
// constructors 0x44f450 / 0x44e420). The cache fills in the description's 0x3c - 0x48.
typedef sInitLegoMiniFig sCharDesc;
typedef cLegoMiniFig cCharacter;

// Second object kind, 0x2a4 bytes (constructor 0x4c1ee0): cSkeleton (skeleton.h).
typedef cSkeleton cStaticChar;

// UNSURE-NAME: character ids of NewActor / DeleteActor (cScriptActor::m_mode), named after the PS2 New* methods.
enum eActorType {
	tActorSparky = 1,
	tActorBossMech = 2,
	tActorAlienQueen = 3,
	tActorRocketRacer = 4,
	tActorBerg = 5,
	tActorSanister = 6,
	tActorSecondPlace = 7, // script keyword "2ND_PLACE"
	tActorThirdPlace = 8,  // script keyword "3RD_PLACE"
};

// The cache. Slot n holds the object (+0) and its reference count (+4). Static instance inside
// Instance.
// SIZE 0x30
class cActorFactory {
public:
	cActorFactory();
	~cActorFactory() {}

	static cActorFactory* Instance(); // GetMemorySys

	cSkeleton* NewActor(int p_which); // acquire
	void DeleteActor(int p_which);  // release
	cSkeleton* NewSparky();              // slot 1: sparky
	cStaticChar* NewBossMech();     // slot 2
	cSkeleton* NewAlienQueen();              // slot 3: rigel
	cSkeleton* NewRocketRacer();              // slot 4: rocket racer
	cStaticChar* NewBerg();     // slot 5
	cSkeleton* NewSanister();              // slot 6: sam sanister

	cCharacter* m_pSparky; // 0x00
	int m_SparkyCount;      // 0x04
	cStaticChar* m_pBossMech; // 0x08
	int m_BossMechCount;      // 0x0c
	cCharacter* m_pAlienQueen; // 0x10
	int m_AlienQueenCount;      // 0x14
	cCharacter* m_pRocketRacer; // 0x18
	int m_RocketRacerCount;      // 0x1c
	cStaticChar* m_pBerg; // 0x20
	int m_BergCount;      // 0x24
	cCharacter* m_pSanister; // 0x28
	int m_SanisterCount;      // 0x2c
};

#endif // SHAREDCHARS_H
