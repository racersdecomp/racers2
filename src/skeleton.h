#ifndef SKELETON_H
#define SKELETON_H

#include "generalmobile.h"
#include "objectfactory.h"

class cRenderSkin;
class cAnimMaster;

// Unit 0x4c1d80 - 0x4c2e00: cSkeleton ("skeleton buffer space"), its factory and the static factory
// object g_skeletonFactory (0x67a3f8).

// The object at cSkeleton+0x284 (provisional; 0x4e8090 and 0x4e82b0 are in the engine).
class cUnk0x284 {
public:
	// = cRenderSkin (model.h, engine)
	void ProcessBlendVertices() { ((cRenderSkin*) this)->ProcessBlendVertices(); }
	void UpdateModel() { ((cRenderSkin*) this)->UpdateModel(); }

	int m_unk0x00;
	int m_unk0x04;
	int m_unk0x08;
	int m_unk0x0c;
	int m_unk0x10;
	int m_unk0x14; // 0x14
};

// Singleton at 0x4f5d60: slot 1 takes a cUnk0x284.
class cUnk0x4f5d60 {
public:
	virtual void VTable0x00();
	virtual int SkeletalPreRender(cUnk0x284* p_object);

	static cUnk0x4f5d60* GetPlatformSpecificAccelerator();
};

// Header of the skeleton file (loaded into "skeleton buffer space").
struct sSkelFileHeader {
	char m_unk0x00[0x10];
	int m_numBones;   // 0x10
	int m_boneOffset; // 0x14 offset of the bone table (0x20 bytes per entry)
	char m_unk0x18[8];
	int m_root;       // 0x20 index of the controlled bone
};

class cSkeleton;

// One bone entry of a skeleton file (PS2 name).
struct sInitBone {
	short m_index;
	short m_parentIndex;
	Quaternion m_rot;
	Vector m_offset;
};

// A bone (0x48 bytes). The constructor is empty and out of line (0x460680, shared with other
// classes by the linker).
struct cBone {
	cBone(); // the shared empty constructor 0x409190 (skeleton.cpp)
	void Initialise(sInitBone* p_entry, cSkeleton* p_owner); // init from a file entry
	void CalcBonePos();                                          // compute the world rotation / position

	cSkeleton* m_owner;   // 0x00
	cBone* m_parent;  // 0x04
	int m_index;          // 0x08
	int m_parentIndex;    // 0x0c -1 = the root of the skeleton
	Vector m_offset;       // 0x10 offset from the parent
	Quaternion m_rot;          // 0x1c local rotation
	Quaternion m_worldRot;     // 0x2c
	Vector m_worldPos;     // 0x3c
	void CalcWRPosFromBRPos(Vector& p_pos); // PS2, unreferenced (no PC code) (hdr28)
	void CalcWRPosFromBRPos(Vector& p_in, Vector& p_out); // PS2, unreferenced (no PC code) (hdr28)
};

// Tail of the description (copied into the object at 0x204).
struct sSkeletonParams {
	int m_data[0x20];
};

// Description of a cSkeleton: sGeneralMobileDesc plus 0x80 bytes at 0xf0.
struct sSkeletonDesc : public sGeneralMobileDesc {
	sSkeletonParams m_unk0xf0; // 0xf0
	sSkeletonParams* FUN_inline_Params() { return &m_unk0xf0; }
};

// Engine constant 0x530c58 (1 / 180), defined in another unit.

// SIZE 0x2a4
// VTABLE: LEGORACERS2 0x536550 cObject
// VTABLE: LEGORACERS2 0x536500 cMobilePhysics
class cSkeleton : public cUnk0x5308d0 {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int CanBePutToSleep() { return 0; }
	cSkeleton(sSkeletonDesc& p_desc); // 0x4c1ee0, out of line

	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	int ReInitialisable() { return 1; } // VTable0x14: 0x403920
	int UpdateObject(float p_time); // VTable0x18
	void InitialiseObject();
	void ShutDownObject();
	int UpdatePhysics();
	int PreparePhysics();
	void PreRenderFunc();
	int GetCameraMode(); // VTable0x40: 0x4c8150 (out of line, PS2 cSkeleton::GetCameraMode global in skeleton.cpp; folds with cCar's)

	void SetSkeletonDisplayOff(int p_on);
	void RefreshSkeletonForNewFrame();
	void SetExternalForce(Vector& p_vec);
	void FUN_004c2770(float p_angle);
	void HeadOverride(int p_a);
	void GetHeadPosAndOrient(Vector& p_pos, Quaternion& p_rot);
	void CalculateHeadPoint(float p_time);
	// The head's look-at target point, blended in from the start (inline in the original: always expanded,
	// so the PS2 map has no name for it; used by the minifig's builder and look-around code).
	void FUN_inline_SetHeadTarget(const Vector& p_target)
	{
		m_unk0x19c = p_target;
		m_unk0x1cc = 1.0f;
	}

	// Slot 20 (0x4c1f40): size getter
	virtual int GetObjectSize(); // VTable0x50

	unsigned int m_skeletonDisplayOff;     // 0x18c flags
	int m_unk0x190;              // 0x190 number of bones
	cBone* m_unk0x194;       // 0x194 bones (array of 0x48 byte entries) PS2? HeadPosAndOrient
	int m_unk0x198;              // 0x198 index of the controlled bone, -1 = none
	Vector m_unk0x19c;            // 0x19c target point PS2? HeadTarget
	Vector m_unk0x1a8;            // 0x1a8 up vector for the look-at
	int m_unk0x1b4;              // 0x1b4 look-at enabled
	float m_unk0x1b8;            // 0x1b8 cos of the look-at limit angle
	Quaternion m_unk0x1bc;            // 0x1bc last orientation of the controlled bone
	float m_unk0x1cc;            // 0x1cc blend time
	unsigned int m_unk0x1d0;     // 0x1d0 bit 0: restart the blend
	Quaternion m_unk0x1d4;            // 0x1d4
	cAnimMaster* m_unk0x1e4;     // 0x1e4 the animation master (made by slot 4)
	int m_unk0x1e8;              // 0x1e8
	Vector m_unk0x1ec;            // 0x1ec position offset of the root bone
	Vector m_unk0x1f8;            // 0x1f8 velocity (in the body frame)
	sSkeletonParams m_params;    // 0x204
	cUnk0x284* m_unk0x284;       // 0x284
	Vector m_unk0x288;            // 0x288
	int m_unk0x294;              // 0x294
	Vector m_unk0x298;            // 0x298
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void SetHeadMaxViewAngle(float); // PS2-DECL: cSkeleton::SetHeadMaxViewAngle(float)
};

// VTABLE: LEGORACERS2 0x5365a4
class cRegisterSkeleton : public cObjectFactory {
public:
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	int GetVersionNum() { return 1; }
	cRegisterSkeleton(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4c2d90
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cSkeleton(*(sSkeletonDesc*) p_desc); }
	// FUNCTION: LEGORACERS2 0x4c2dc0
	int ConvertInitDataToNewFormat(void* p_aV, unsigned int& p_bV, int p_c, unsigned int p_dV)
	{
		int p_a = (int) p_aV;
		int p_b = (int) &p_bV;
		int p_d = (int) p_dV;
		if (p_c == 0) {
			if (*(int*) p_b == 0x1f8) {
				*(int*) p_b = 0x1f0;
				return 1;
			}

			if (*(int*) p_b == 0x1f0) {
				return 1;
			}
		}

		return 0;
	}
};

extern cObjectFactory* g_unk0x54a620;

extern cRegisterSkeleton g_skeletonFactory;

#endif // SKELETON_H
