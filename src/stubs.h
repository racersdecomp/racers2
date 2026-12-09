#ifndef STUBS_H
#define STUBS_H

// Declarations of classes and functions that are called by decompiled code but not decompiled
// yet. Their placeholder bodies (with // STUB: addresses) are in stubs.cpp. When a unit is
// decompiled, move its declarations from here into that unit's header.

class cObject;

// Names (String24, sFileName) are decompiled: see name.h.
#include "name.h"

// Application object (cApplication, cLegoRacer2Application, GetApp, UserFunc_GetFileSysMode): decompiled, see app.h.
#include "app.h"

// Error / log output.
void Fatal(const char* p_format, ...); // Fatal (debug.h)
void MyPrintf(const char* p_format, ...); // MyPrintf (debug.h)

// Aligned allocation used for the cMemorySystem heap.
void* FUN_004e7b90(unsigned int p_size, unsigned int p_align);

// Maths (Vector, Quaternion, Matrix): decompiled, see maths.h
#include "maths.h"

// ---------------------------------------------------------------------------
// Object support classes
// ---------------------------------------------------------------------------

// Object type id; the constructor at 0x401410 stores p_category << 8. The name is a guess.
class cTypeId {
public:
	// FUNCTION: LEGORACERS2 0x401410
	cTypeId(int p_category) { m_id = p_category << 8; }

	unsigned int m_id; // 0x00
};

// Placement part of an object description: PS2 sInitAtomPhysics (Pos, Q, CoF, CoR, SurfaceIndex) with its
// constructor sInitAtomPhysics(const Vector&, const Quaternion&, float, float, int) (PS2 Lego Car.cpp).
// Inline; carbuilderwheel.cpp's copy is the out-of-line one at 0x404210. The empty default constructor is
// not in the PS2 symbols (an empty inline one never is) but descriptions that leave the placement unset
// (boulderspitter.h sObjectDescMember) need it.
// SIZE 0x28
struct sInitAtomPhysics {
	sInitAtomPhysics() {}
	// FUNCTION: LEGORACERS2 0x404210
	sInitAtomPhysics(const Vector& p_pos, const Quaternion& p_rot, float p_coF, float p_coR, int p_surfaceIndex)
	{
		m_pos = p_pos;
		m_rot = p_rot;
		m_unk0x1c = p_coF;
		m_unk0x20 = p_coR;
		m_unk0x24 = p_surfaceIndex;
	}

	Vector m_pos;     // 0x00
	Quaternion m_rot; // 0x0c
	float m_unk0x1c;  // 0x1c CoF
	float m_unk0x20;  // 0x20 CoR
	int m_unk0x24;    // 0x24 SurfaceIndex
};
typedef sInitAtomPhysics sPlacementDesc;

// PS2 MatDiag: a diagonal 3x3 matrix (float Diag[3]); constructor MatDiag(float, float, float) (PS2 Lego Car.cpp).
// SIZE 0xc
struct MatDiag {
	MatDiag(float p_x, float p_y, float p_z)
	{
		m_diag[0] = p_x;
		m_diag[1] = p_y;
		m_diag[2] = p_z;
	}

	float m_diag[3]; // 0x00
};

// PS2 sInitMobilePhysics: the physics part of a mobile description (description + 0x34, the argument of
// cMobilePhysics's constructor 0x4a6070); constructor sInitMobilePhysics(const sInitAtomPhysics&, float,
// const MatDiag&) (PS2 Weapon Slizer.cpp).
// SIZE 0x38
struct sInitMobilePhysics {
	sInitMobilePhysics(const sInitAtomPhysics& p_initAtomPhys, float p_mass, const MatDiag& p_unitInvIBody)
		: m_placement(p_initAtomPhys), m_mass(p_mass), m_unitInvIBody(p_unitInvIBody)
	{
	}

	sInitAtomPhysics m_placement; // 0x00 InitAtomPhys
	float m_mass;                 // 0x28 Mass
	MatDiag m_unitInvIBody;       // 0x2c UnitInvIBody (the scale)
};

struct sUnk0x54Flags {
	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
};

// The model instance (cObject::m_unk0x48): decompiled, see modelinstance.h.
class cRenderObject;

struct sSurface; // surfacemanager.h

// Physical part of an object; cObject::m_unk0x54 points at one. Base class of cMobilePhysics
// (mobilebody.h): cMobilePhysics's constructor 0x4a6070 inlines this constructor (vtable 0x531c3c,
// then 0x535398). The slot names are cMobilePhysics's: GetPos .. SetRot for 0x14 - 0x24, and the
// slots 0x08 / 0x2c / 0x30 / 0x3c are named so that a class deriving from cObject and a body
// overrides cObject's slot 8 / 9 together with body slot 0x2c / 0x30 (cGeneralMobile), but
// cObject's slot 2 / 15 apart from body slot 0x08 / 0x3c.
// VTABLE: LEGORACERS2 0x531c3c
class cUnk0x54 {
public:
	cUnk0x54() : m_owner(0), m_unk0x08(0)
	{
		m_unk0x0cBits.m_bit0 = 0;
		m_unk0x0cBits.m_bit1 = 0;
	}
	// The placement is copied in the init list (before the vtable pointer store, which the
	// original makes after these members: 0x4a3cd0, 0x4a6070); members of one class so that
	// &m_rot is one value for the copy and both calls.
	cUnk0x54(cObject* p_owner, sPlacementDesc* p_desc)
		: m_owner(p_owner), m_unk0x08(0),
		  m_unk0x0c(m_unk0x0c & ~1), // match-only: bit 0 cleared before the vtable pointer store, bit 1 after
		  m_rot(p_desc->m_rot), m_pos(p_desc->m_pos), m_unk0x50(p_desc->m_unk0x1c),
		  m_unk0x54(p_desc->m_unk0x20), m_unk0x58(p_desc->m_unk0x24)
	{
		m_unk0x0c &= ~2;
		m_rot.Normalise();
		m_matrix.FUN_004a4d30(&m_rot);
	}
	// Slot order from the vtables at 0x531c3c (cUnk0x54) and 0x52f318 / 0x53529c. The inline
	// bodies are the trivial functions the original linker folded (0x4038d0 - 0x403960).
	// FUNCTION: LEGORACERS2 0x403900 FOLDED
	virtual int VTable0x00(int) { return 0; }        // 0x00: 0x403900
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int VTable0x04() { return 0; }           // 0x04: 0x403910
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	virtual int Body0x08() { return 1; }             // 0x08: 0x403920
	// Callers (0x4402b0, 0x445990, 0x44b3d0, 0x451640) pass (out buffer, const Vector* point, 1.0f);
	// the base version ignores both arguments. Hidden out pointer first, ret 0xc, eax not used.
	virtual void GetSurfacePropsAtPos(sSurface* p_out, int, int); // VTable0x0c: 0x0c: 0x4a6460 (mobilebody.cpp), copy of the surface m_unk0x58
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void CollisionEffectCallBack(int) {}                  // 0x10: 0x403930
	// FUNCTION: LEGORACERS2 0x403940
	virtual Vector* GetPos() { return &m_pos; }       // 0x14: 0x403940
	// FUNCTION: LEGORACERS2 0x403950
	virtual Matrix* GetMatrix() { return &m_matrix; } // 0x18: 0x403950
	// FUNCTION: LEGORACERS2 0x403960
	virtual Quaternion* GetRot() { return &m_rot; }       // 0x1c: 0x403960
	virtual void SetPos(const Vector* p_pos);         // 0x20: 0x4a63b0
	virtual void SetRot(const Quaternion* p_rot);         // 0x24: 0x4a63f0
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int VTable0x28() { return 0; }           // 0x28: 0x403910 (cMobilePhysics: the parent body)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int VTable0x20() { return 0; }           // 0x2c: 0x403910 (same name as cObject's slot 8)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int VTable0x24() { return 0; }           // 0x30: 0x403910 (same name as cObject's slot 9)
	// FUNCTION: LEGORACERS2 0x403900 FOLDED
	virtual int VTable0x34(struct sContact* p_contact) { return 0; } // 0x34: 0x403900, collision response (collisiongrid.h)
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void StoreSpecialContact(int) {}                  // VTable0x38: 0x38: 0x403930
	// FUNCTION: LEGORACERS2 0x4038e0 FOLDED
	virtual void Body0x3c(int, int) {}               // 0x3c: 0x4038e0
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void FUN_0042f190() {}                   // 0x40: 0x4038d0 (cMobilePhysics: store the current state)
	// FUNCTION: LEGORACERS2 0x4038f0 FOLDED
	virtual int VTable0x44(Vector*, Quaternion*) { return 0; } // 0x44: 0x4038f0
	virtual ~cUnk0x54() {}                           // 0x48: 0x451600 (scalar deleting)
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x4c() {}                     // 0x4c: 0x4038d0

	cObject* m_owner;                   // 0x04
	int m_unk0x08;                      // 0x08
	union {
		unsigned int m_unk0x0c;         // 0x0c bit 0: fixed (infinite mass), bit 1: may fall asleep
		sUnk0x54Flags m_unk0x0cBits;    // 0x0c the same bits as bit fields
	};
	Quaternion m_rot;                        // 0x10
	Vector m_pos;                        // 0x20
	Matrix m_matrix;                 // 0x2c
	float m_unk0x50;                    // 0x50
	float m_unk0x54;                    // 0x54
	int m_unk0x58;                      // 0x58 SurfaceIndex (PS2 cAtomPhysics int)

	// PS2 cAtomPhysics statics (LR2.MAP, Rigid Physics.cpp; defined in mobilebody.cpp): the physics frame rate and
	// the per-frame values derived from it (dynamically initialised), and the frame counter (.data).
	static unsigned int PhysicsFPS;      // GetApp()->GetPhysicsFPS()
	static float PhysicsDeltaTime;       // 1 / PhysicsFPS
	static float PhysicsDeltaMS;         // 1000 / PhysicsFPS
	static float Physics30FPSRatio;      // 30 / PhysicsFPS
	static unsigned int UniqueFrameID;   // frame counter

	// PS2 cAtomPhysics::pCollObject (cCollisionObject*); inline everywhere on PS2, so the accessor name is ours
	int GetCollisionObject() { return m_unk0x08; }
	// Sets bit 0 (PS2 cAtomPhysics::PathedMobile). The `!= 0` normalisation keeps a load / and / store through a
	// register even for a constant argument (a plain `m_bit0 = 0` becomes `and [m],~1`; mcn1: 0x4d7300, 0x4d65a0).
	// Inline everywhere on PS2 (no symbol), so the name is ours.
	void SetPathedMobile(int p_on) { m_unk0x0cBits.m_bit0 = p_on != 0; }
	sSurface* GetSurfaceProps();                      // mobilebody.cpp: cSurfaceManagerBase::pSurfaceManager->GetpSurface(m_unk0x58)
	void LinkToParentPhysics(cUnk0x54* p_other, int p_flag);
	void TryToSleep();
	void GetRelativeAttachedPos(Vector* p_out);
	void UnlinkFromParentPhysics(int p_flag);
};

// The sound manager (FUN_004af2f0): decompiled, see soundmanager.h.
#include "soundmanager.h"
typedef cPS2SoundInterface cUnk0x4af2f0;

#include "controller.h" // cControlInterface (controller manager), decompiled in controller.cpp

class cRenderer; // model.h

// The pause mode object gPauseMode: decompiled, see pausemode.h.
class cPauseMode;
#include "timer.h" // cMDTimer, gpTimer (decompiled in timer.cpp)
int FUN_004b9810(int p_a, cUnk0x54* p_b);
void FUN_004b9850(int p_a);
void FUN_004b9870(int* p_a);
void FUN_004e7080();
void FUN_0049a490();
void FUN_004e7b10();
int TimeBar_Start(const String24& p_name); // profiler: start timing
void TimeBar_Stop(int p_handle);         // profiler: stop timing

struct sObjectDesc;

// Base of the object factories ("cGeneralStatic", "cMergedGeneralStatic", ...), 0x1c bytes.
// Being decompiled in objectfactory.cpp (not integrated yet; the constructor is a stub). Slot 1 is pure (_purecall in the base vtable); each
// factory class overrides it with its create function.
// VTABLE: LEGORACERS2 0x536318
class cObjectFactory {
public:
	cObjectFactory(const char* p_name); // 0x4bd200
	// FUNCTION: LEGORACERS2 0x40ec90 FOLDED
	virtual const char* GetName() { return m_name.m_name; }
	virtual cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) = 0;        // create
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int GetVersionNum() { return 0; }                                      // 0x403910
	// FUNCTION: LEGORACERS2 0x40eca0
	virtual int ConvertInitDataToNewFormat(void* p_buffer, int* p_size, int p_c, unsigned int p_bufferSize) { return 0; } // fix up a description

	String24 m_name; // 0x04
};

int InitialiseEngine();  // set up the display (not decompiled)
void ShutDownEngine(); // shut down the display

extern cControlInterface* gpControlInterface;
class ciCollisionSystem;
extern ciCollisionSystem* pCollisionSystem; // the collision interface (collision.h)
extern cRenderer* gpRenderer; // PS2 cRenderer* gpRenderer (display.cpp: the display g_display)
extern cPauseMode gPauseMode;
// 0x679fe0 is not a separate global: it is gPauseMode's m_paused (0x58), the "game is paused" flag
// (pausemode.h). It used to be a generated zero stub, so nothing ever saw the game paused (bug2).
#ifndef G_UNK0x679FE0_DEFINED
#define G_UNK0x679FE0_DEFINED
#define g_unk0x679fe0 (*(int*) ((char*) &gPauseMode + 0x58))
#endif

#endif // STUBS_H
