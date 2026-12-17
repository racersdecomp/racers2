#ifndef ATOMPHYSICS_H
#define ATOMPHYSICS_H

// PS2 cAtomPhysics (Rigid Physics.cpp) and its init data sInitAtomPhysics: the physical part of every game object
// (cObject::m_unk0x54, PS2 pPhysicsObject) and the base of cMobilePhysics (mobilebody.h). Was cUnk0x54 in stubs.h.

#include "maths.h"

class cPhysicsCollInfo;

class cObject;
class cCollisionObject;
struct sSurface; // surfacemanager.h
struct cCollisionInfo;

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
		: m_pos(p_pos), m_rot(p_rot), m_coF(p_coF), m_coR(p_coR), m_surfaceIndex(p_surfaceIndex)
	{
	}

	Vector m_pos;     // 0x00
	Quaternion m_rot; // 0x0c
	float m_coF;  // 0x1c CoF
	float m_coR;  // 0x20 CoR
	int m_surfaceIndex;    // 0x24 SurfaceIndex
};
typedef sInitAtomPhysics sPlacementDesc;

// Physical part of an object; cObject::m_unk0x54 points at one. Base class of cMobilePhysics
// (mobilebody.h): cMobilePhysics's constructor 0x4a6070 inlines this constructor (vtable 0x531c3c,
// then 0x535398). The slot names are cMobilePhysics's: GetPos .. SetRot for 0x14 - 0x24, and the
// slots 0x08 / 0x2c / 0x30 / 0x3c are named so that a class deriving from cObject and a body
// overrides cObject's slot 8 / 9 together with body slot 0x2c / 0x30 (cGeneralMobile), but
// cObject's slot 2 / 15 apart from body slot 0x08 / 0x3c.
// VTABLE: LEGORACERS2 0x531c3c
class cAtomPhysics {
public:
	cAtomPhysics() : m_owner(0), m_pCollObject(0)
	{
		m_pathedMobile = 0;
		m_foundContact = 0;
	}
	// The placement is copied in the init list (before the vtable pointer store, which the
	// original makes after these members: 0x4a3cd0, 0x4a6070); members of one class so that
	// &m_rot is one value for the copy and both calls.
	cAtomPhysics(cObject* p_owner, sPlacementDesc* p_desc)
		: m_owner(p_owner), m_pCollObject(0),
		  m_flagWord(m_flagWord & ~1), // match-only: bit 0 cleared before the vtable pointer store, bit 1 after
		  m_rot(p_desc->m_rot), m_pos(p_desc->m_pos), m_coF(p_desc->m_coF),
		  m_coR(p_desc->m_coR), m_surfaceIndex(p_desc->m_surfaceIndex)
	{
		m_foundContact = 0;
		m_rot.Normalise();
		m_matrix = m_rot;
	}
	// Slot order from the vtables at 0x531c3c (cAtomPhysics) and 0x52f318 / 0x53529c. The inline
	// bodies are the trivial functions the original linker folded (0x4038d0 - 0x403960).
	// FUNCTION: LEGORACERS2 0x403900 FOLDED
	virtual int IsMobile(int) { return 0; }        // 0x00: 0x403900
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int GetPhysicsGroup() { return 0; }           // 0x04: 0x403910
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	virtual int CanBePutToSleep() { return 1; }             // 0x08: 0x403920
	// PS2 GetSurfacePropsAtPos(sPhysicalSurfaceProps&, const Vector&, float); the base version copies the
	// surface m_surfaceIndex and ignores the position and radius.
	virtual void GetSurfacePropsAtPos(sSurface& p_out, const Vector& p_pos, float p_radius); // 0x0c: 0x4a6460 (mobilebody.cpp)
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void CollisionEffectCallBack(cCollisionInfo*) {}                  // 0x10: 0x403930
	// FUNCTION: LEGORACERS2 0x403940
	virtual Vector* GetPos() const { return (Vector*) &m_pos; }       // 0x14: 0x403940
	// FUNCTION: LEGORACERS2 0x403950
	virtual Matrix* GetMatrix() const { return (Matrix*) &m_matrix; } // 0x18: 0x403950
	// FUNCTION: LEGORACERS2 0x403960
	virtual Quaternion* GetRot() const { return (Quaternion*) &m_rot; }       // 0x1c: 0x403960
	virtual void SetPos(const Vector& p_pos);         // 0x20: 0x4a63b0
	virtual void SetRot(const Quaternion& p_rot);         // 0x24: 0x4a63f0
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual cAtomPhysics* GetpParentPhysics() { return 0; }           // 0x28: 0x403910 (cMobilePhysics: the parent body)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int UpdatePhysics() { return 0; }           // 0x2c: 0x403910 (same name as cObject's slot 8)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int PreparePhysics() { return 0; }           // 0x30: 0x403910 (same name as cObject's slot 9)
	// FUNCTION: LEGORACERS2 0x403900 FOLDED
	virtual int PreventCollisionImpulse(struct cCollisionInfo* p_contact) { return 0; } // 0x34: 0x403900, collision response (collisiongrid.h)
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void StoreSpecialContact(cCollisionInfo*) {}                  // VTable0x38: 0x38: 0x403930
	// FUNCTION: LEGORACERS2 0x4038e0 FOLDED
	virtual void CollisionCallBack(cCollisionInfo* p_info, cPhysicsCollInfo& p_phys) {}               // 0x3c: 0x4038e0
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void StoreOldPQ() {}                   // 0x40: 0x4038d0 (cMobilePhysics: store the current state)
	// FUNCTION: LEGORACERS2 0x4038f0 FOLDED
	virtual int GetOldPQ(Vector*, Quaternion*) { return 0; } // 0x44: 0x4038f0
	virtual ~cAtomPhysics() {}                           // 0x48: 0x451600 (scalar deleting)
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void ZeroKineticEnergy() {}                     // 0x4c: 0x4038d0

	cObject* m_owner;                   // 0x04
	cCollisionObject* m_pCollObject;                      // 0x08
	// 0x0c PS2 bit fields PathedMobile (bit 0), FoundContact (bit 1), Pad (DWARF). PathedMobile: the body is moved
	// along a path, not by the physics step (no forces, no update, never mobile to collisions). FoundContact: set by
	// TryToSleep when the body is slow enough to sleep, cleared by a hard collision; the next update then puts the
	// owner to sleep (0x4a6710).
	union {
		unsigned int m_flagWord;        // match-only: the raw word, only for the constructor's init-list clear of bit 0
		struct {
			unsigned int m_pathedMobile : 1; // PS2 PathedMobile
			unsigned int m_foundContact : 1; // PS2 FoundContact
			unsigned int m_pad : 30;         // PS2 Pad
		};
	};

	Quaternion m_rot;                        // 0x10
	Vector m_pos;                        // 0x20
	Matrix m_matrix;                 // 0x2c
	float m_coF;                    // 0x50
	float m_coR;                    // 0x54
	int m_surfaceIndex;                      // 0x58 SurfaceIndex (PS2 cAtomPhysics int)

	// PS2 cAtomPhysics statics (LR2.MAP, Rigid Physics.cpp; defined in mobilebody.cpp): the physics frame rate and
	// the per-frame values derived from it (dynamically initialised), and the frame counter (.data).
	static unsigned int PhysicsFPS;      // cApplication::GetApp()->GetPhysicsFPS()
	static float PhysicsDeltaTime;       // 1 / PhysicsFPS
	static float PhysicsDeltaMS;         // 1000 / PhysicsFPS
	static float Physics30FPSRatio;      // 30 / PhysicsFPS
	static unsigned int UniqueFrameID;   // frame counter
	// PS2 cAtomPhysics::RewindFrameID (LR2.MAP, dead-stripped: no code used it); no PC use, never defined here.
	// Type assumed from its sibling UniqueFrameID (UNSURE).
	static unsigned int RewindFrameID;

	// PS2 cAtomPhysics::pCollObject (cCollisionObject*); inline everywhere on PS2, so the accessor name is ours
	cCollisionObject* GetCollisionObject() { return m_pCollObject; }
	// PS2 cAtomPhysics inline accessors (multidef in Terrain Generic.cpp): forward to the virtuals.
	Vector* GetPosition() { return GetPos(); }
	Quaternion* GetQuaternion() { return GetRot(); }
	Matrix* GetRotationMat() { return GetMatrix(); }
	// Sets bit 0 (PS2 cAtomPhysics::PathedMobile). The `!= 0` normalisation keeps a load / and / store through a
	// register even for a constant argument (a plain `m_bit0 = 0` becomes `and [m],~1`; mcn1: 0x4d7300, 0x4d65a0).
	// Inline everywhere on PS2 (no symbol), so the name is ours.
	void SetPathedMobile(int p_on) { m_pathedMobile = p_on != 0; }
	void FUN_inline_SyncMobile() // UNSURE-NAME: the IsMobile -> bit 0 sequence written out at 4 sites
	{
		unsigned int on = 1;
		if (!IsMobile(0)) {
			on = 0;
		}

		m_pathedMobile = on;
	}
	sSurface* GetSurfaceProps();                      // mobilebody.cpp: cSurfaceManagerBase::pSurfaceManager->GetpSurface(m_surfaceIndex)
	int eGetSurfaceIndex(); // PS2 cAtomPhysics::eGetSurfaceIndex() (unreferenced); declaration only, no PC body; return type not attested (op126)
	void LinkToParentPhysics(cAtomPhysics* p_other, int p_flag);
	void TryToSleep();
	void GetRelativeAttachedPos(Vector& p_out);
	void UnlinkFromParentPhysics(int p_flag);
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
};

#endif // ATOMPHYSICS_H
