#ifndef GENERALMOBILE_H
#define GENERALMOBILE_H

#include "modelinstance.h"

#include "pausemode.h" // first: it includes modelinstance.h before stubs.h
#include "mobilebody.h"

// Unit 0x4bcd90 - 0x4bd088: cGeneralMobile, its factory, the slot 0x30 function of a subclass
// (cGeneralMobileFadable) and the static object gTheReplayChecker.

// cAtomPhysics (stubs.h) with slot 0x14 typed: it returns the position (0x403940 in cAtomPhysics's own
// vtable: return &m_pos). Fold into cAtomPhysics when merging.
class cUnk0x54Pos {
public:
	virtual int IsMobile(int);
	virtual void GetPhysicsGroup();
	virtual void CanBePutToSleep();
	virtual void GetSurfacePropsAtPos();
	virtual void CollisionEffectCallBack();
	virtual Vector* GetPos(); // position
};

// Taking a reference (not a pointer) keeps the derived-to-base conversion free of a null check.
inline Vector* FUN_inline_GetPos(cAtomPhysics& p_body)
{
	return ((cUnk0x54Pos&) p_body).GetPos();
}

// The physical part of a cGeneralMobile, at +0x58: cMobilePhysics (mobilebody.h).

// Fade setter for the model instance (cRenderObject is in modelinstance.h); passing the value through a
// float parameter is what makes the original copy it with fld / fstp.
inline void FUN_inline_SetFade(cRenderObject* p_model, float p_fade)
{
	p_model->m_fade = p_fade;
}

// The mobile flags word (description + 0xec), like cObjectControl: a bit-field constructor and a whole-word one.
// A description built with the bit form gets the read-modify-write sequence of the original (0x44e6b0:
// `and al,0xfe; xor eax,1; and al,0xfd; and eax,3`: a signed-bit-field store form, op143 - with the unsigned m_bit0 the
// reader needs, ours gives `or al,1` there: no source lever found (UNVERIFIED); 0x489090 the same without the xor); the word form is one
// store (0x44e4c0 `mov [desc+0xec], 1`, the body / weapon / brick / wheel descriptions).
struct sDescMobileFlags {
	sDescMobileFlags(unsigned int p_word) { *(unsigned int*) this = p_word; }
	sDescMobileFlags(unsigned int p_bit0, unsigned int p_bit1, unsigned int p_rest)
	{
		m_bit0 = p_bit0;
		m_bit1 = p_bit1;
		m_rest = p_rest;
	}

	unsigned int m_bit0 : 1; // the model flag cGeneralMobile passes to CreateRenderObject (0x4bce10 `and edx,1`; PS2 lbu + andi 1)
	unsigned int m_bit1 : 1;
	unsigned int m_rest : 30;
};

// PS2 sInitGeneralMobile (cGeneralMobile::cGeneralMobile(eObjType, sInitGeneralMobile*) [0x4bce10 HIGH],
// cBonusPickup::cBonusPickup(sInitGeneralMobile*)): the object head, the physics description, the model file name
// and the mobile flags. No PS2 DWARF layout: the head is the sInitCObject base by the sInitAmbientLight DWARF
// pattern (like sObjectDesc, sInitSkeleton). The one description type of every mobile: the stack / static-built
// descriptions (was sMobileDescInit, effectspawner sBoulderDesc, hud sHudArrowDesc, legobrick sBrickDescHead, legocar
// sLcWheelHead; lint2) and the reader's view (was sGeneralMobileDesc : sObjectDesc; op143). Subclass descriptions add
// their fields from 0xf0 (sCarDesc, sWheelDesc, sInitSkeleton, sThrusterMobileDesc, legobrick.cpp's sBrickDesc).
// SIZE 0xf0
struct sInitGeneralMobile : public sInitCObject {
	sInitGeneralMobile(const sInitCObject& p_head, const sInitMobilePhysics& p_body, const sFileName& p_model,
		const sDescMobileFlags& p_mobileFlags = 0)
		: sInitCObject(p_head), m_body(p_body), m_model(p_model), m_mobileFlags(p_mobileFlags)
	{
	}
	// The flag bits set in place (the descriptions built straight into a global or a local: 0x44e6b0, 0x489090).
	sInitGeneralMobile(const sInitCObject& p_head, const sInitMobilePhysics& p_body, const sFileName& p_model,
		unsigned int p_bit0, unsigned int p_bit1, unsigned int p_rest)
		: sInitCObject(p_head), m_body(p_body), m_model(p_model), m_mobileFlags(p_bit0, p_bit1, p_rest)
	{
	}

	sInitMobilePhysics m_body;      // 0x34
	sFileName m_model;              // 0x6c
	sDescMobileFlags m_mobileFlags; // 0xec
};

// The object cGeneralMobile::RelinkToOcclusion (0x4bcf30) calls is the occlusion map (occlusion.h).
class cOcclusionDeterminer;
#include "objectfactory.h"
typedef cOcclusionDeterminer cUnk0x4d40a0;

// Moving scenery object. Its cObject vtable is shared by the subclasses (0x532e48 ...), which
// keep slots 4, 7, 8, 9 and 0x13.
// SIZE 0x180
// VTABLE: LEGORACERS2 0x5362b4 cObject
// VTABLE: LEGORACERS2 0x536264 cMobilePhysics
class cGeneralMobile : public cObject, public cMobilePhysics {
public:
	cGeneralMobile(cTypeId p_type, sInitGeneralMobile* p_desc);
	~cGeneralMobile();

	void InitialiseObject();
	void ShutDownObject();
	int UpdatePhysics();
	int PreparePhysics();
	void RelinkToOcclusion(cOcclusionDeterminer* p_a); // VTable0x4c

	float FUN_inline_Unk0x50() { return cObject::m_radius; }

};

// Subclass of cGeneralMobile with an inline constructor (emitted elsewhere, e.g. 0x43f8d0) whose
// slot 0x30 is defined in this unit; most of the game's mobile classes derive from it.
// SIZE 0x18c
// VTABLE: LEGORACERS2 0x5308d0 cObject
// VTABLE: LEGORACERS2 0x530880 cMobilePhysics
class cGeneralMobileFadable : public cGeneralMobile {
public:
	// Inline; the copy the compiler emits where it does not expand it is 0x43f8d0 (PS2: no out-of-line constructor).
	// FUNCTION: LEGORACERS2 0x43f8d0
	cGeneralMobileFadable(cTypeId p_type, sInitGeneralMobile* p_desc)
		: cGeneralMobile(p_type, p_desc), m_fadeValue(0), m_renderInAllCameras(1), m_pRenderCam(0)
	{
	}

	// Inline everywhere (0x42f3a0 is the folded scalar deleting destructor of the classes without their own).
	// 0x440980 is not a copy of it: it is cLegoCar::~cLegoCar (out of line, legocar.cpp; op68).
	~cGeneralMobileFadable() {}
	void Render();

	float m_fadeValue; // 0x180 fade
	int m_renderInAllCameras;   // 0x184
	cCamera* m_pRenderCam;      // 0x188 compared with gpCurrentCamera (camera.h)
};

// VTABLE: LEGORACERS2 0x536304
class cRegisterGenMobile : public cObjectFactory {
public:
	cRegisterGenMobile(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4bd040
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		((sObjectDesc*) p_desc)->m_flags.SetUpdateSleep(1);

		return new cGeneralMobile(9, (sInitGeneralMobile*) p_desc);
	}
};

// Static object at 0x67a090 (gTheReplayChecker; cObjectList::MoveAllObjects calls DoMobileReplayCheck). PS2 class name. The
// destructor is the shared empty function 0x479030.
class cGeneralMobileReplayChecker {
public:
	cGeneralMobileReplayChecker();
	~cGeneralMobileReplayChecker();
	void SetMobileReplayCheckerMode(int p_mode); // empty on PC (shared bare ret 4 at 0x4ef550); PS2 cGeneralMobileReplayChecker
	void DoMobileReplayCheck(int p_time, int p_a); // empty on PC (shared ret 8 at 0x489970)

	// PS2 cGeneralMobileReplayChecker statics (LR2.MAP, GenMobile.cpp, dead-stripped); no PC use, never defined
	// here. Types not recorded (UNSURE: counts / flags).
	static int m_MaxChunks;
	static int m_MaxReplayMobiles;
	static int m_ReplaysAreGo;
	static int m_UseMemoryInsteadOfDisk;

	int m_unk0x00; // 0x00
	int m_unk0x04; // 0x04
	int m_unk0x08; // 0x08
	int m_unk0x0c; // 0x0c
	int m_unk0x10; // 0x10
};

extern cGeneralMobileReplayChecker gTheReplayChecker;

extern cObjectFactory* g_unk0x54a430;

#endif // GENERALMOBILE_H
