#ifndef SHAREDCHARS_H
#define SHAREDCHARS_H

#include "objectlist.h"
#include "minifigfactory.h"
#include "skeleton.h"

// Unit 0x47b4f0 - 0x47bf90: a reference-counted cache of six shared objects (four animated
// characters, "sparky", "rigel", "rocket racer" and "sam sanister", and two static ones built from
// static descriptions). All names below are guesses.

// Object lookup table at 0x554494: cBodypartManager (minifigfactory.h).

#ifndef FUN_INLINE_QUAT4
#define FUN_INLINE_QUAT4 // also in sharedchars.h / unk447190.h
inline sQuat FUN_inline_Quat(float p_x, float p_y, float p_z, float p_w)
{
	sQuat q;
	q.m_x = p_x;
	q.m_y = p_y;
	q.m_z = p_z;
	q.m_w = p_w;
	return q;
}
#endif

// The animated character and its description are cLegoMiniFig / sMiniFigDesc (minifigfactory.h,
// constructors 0x44f450 / 0x44e420). The cache fills in the description's 0x3c - 0x48.
typedef sMiniFigDesc sCharDesc;
typedef cLegoMiniFig cCharacter;

// Static description used by cStaticChar (0xf0 bytes, a general mobile description).
struct sUnk0x56e2a0 {
	char m_unk0x00[0xf0];
};

struct sBodyDescInit;
extern sBodyDescInit g_unk0x56e2a0; // the blue mech body description (mech.cpp, 0x56e2a0)

// Second object kind, 0x2a4 bytes (constructor 0x4c1ee0): cSkeleton (skeleton.h).
typedef cSkeleton cStaticChar;

// The cache. Slot n holds the object (+0) and its reference count (+4). Static instance inside
// FUN_0047b590.
// SIZE 0x30
class cActorFactory {
public:
	cActorFactory();
	~cActorFactory() {}

	static cActorFactory* FUN_0047b590(); // GetInstance

	void* FUN_0047b610(int p_which); // acquire
	void FUN_0047b670(int p_which);  // release
	int FUN_0047b7d0();              // slot 1: sparky
	cStaticChar* FUN_0047b8f0();     // slot 2
	int FUN_0047b990();              // slot 3: rigel
	int FUN_0047bae0();              // slot 4: rocket racer
	cStaticChar* FUN_0047bdf0();     // slot 5
	int FUN_0047be70();              // slot 6: sam sanister

	cCharacter* m_obj1; // 0x00
	int m_count1;      // 0x04
	cStaticChar* m_obj2; // 0x08
	int m_count2;      // 0x0c
	cCharacter* m_obj3; // 0x10
	int m_count3;      // 0x14
	cCharacter* m_obj4; // 0x18
	int m_count4;      // 0x1c
	cStaticChar* m_obj5; // 0x20
	int m_count5;      // 0x24
	cCharacter* m_obj6; // 0x28
	int m_count6;      // 0x2c
};

#endif // SHAREDCHARS_H
