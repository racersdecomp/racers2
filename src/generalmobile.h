#ifndef GENERALMOBILE_H
#define GENERALMOBILE_H

#include "modelinstance.h"

#include "pausemode.h" // first: it includes modelinstance.h before stubs.h
#include "mobilebody.h"

// Unit 0x4bcd90 - 0x4bd088: cGeneralMobile, its factory, the slot 0x30 function of a subclass
// (cUnk0x5308d0) and the static object gTheReplayChecker.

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

// Description of a cGeneralMobile (PS2: sInitGeneralMobile). It ends at 0xf0 (stack-built copies,
// descinit.h); every subclass adds its own fields from 0xf0 (sCarDesc, sWheelDesc, sSkeletonDesc,
// sThrusterMobileDesc, legobrick.cpp's sBrickDesc). Typeaudit SIZE row, ta2.
// SIZE 0xf0
struct sGeneralMobileDesc : public sObjectDesc {
	char m_unk0x60[0x6c - 0x60]; // 0x60
	sFileName m_model;           // 0x6c
	unsigned int m_mobileFlags;  // 0xec
};

// The object FUN_004bcf30 calls is the occlusion map (occlusion.h).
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
	cGeneralMobile(cTypeId p_type, sGeneralMobileDesc* p_desc);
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
class cUnk0x5308d0 : public cGeneralMobile {
public:
	// Inline; the copy the compiler emits where it does not expand it is 0x43f8d0 (PS2: no out-of-line constructor).
	// FUNCTION: LEGORACERS2 0x43f8d0
	cUnk0x5308d0(cTypeId p_type, sGeneralMobileDesc* p_desc)
		: cGeneralMobile(p_type, p_desc), m_fadeValue(0), m_renderInAllCameras(1), m_pRenderCam(0)
	{
	}

	// The original inlines this empty destructor everywhere (0x42f3a0 is the folded scalar deleting destructor of
	// the classes without their own) except in the cLegoCar unit, where it is out of line (0x440980) and
	// cLegoCar's scalar deleting destructor (0x440960) calls it. legocar.cpp reproduces that by defining
	// LR2_DTOR_5308D0_OUTOFLINE before its includes. match-only: one definition seen two ways (VC6 accepts it).
#ifdef LR2_DTOR_5308D0_OUTOFLINE
	~cUnk0x5308d0();
#else
	~cUnk0x5308d0() {}
#endif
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

		return new cGeneralMobile(9, (sGeneralMobileDesc*) p_desc);
	}
};

// Static object at 0x67a090: PS2 cGeneralMobileReplayChecker (cObjectList::MoveAllObjects calls DoMobileReplayCheck). The
// destructor is the shared empty function 0x479030. Provisional.
class cUnk0x67a090 {
public:
	cUnk0x67a090();
	~cUnk0x67a090();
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

extern cUnk0x67a090 gTheReplayChecker;

extern cObjectFactory* g_unk0x54a430;

#endif // GENERALMOBILE_H
