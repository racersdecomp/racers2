#ifndef SKELETON_H
#define SKELETON_H

#include "generalmobile.h"
#include "model.h"
#include "objectfactory.h"

// Unit 0x4c1d80 - 0x4c2e00: cSkeleton ("skeleton buffer space"), its factory and the static factory
// object g_skeletonFactory (0x67a3f8).

// The object at cSkeleton+0x1e4 (created in the big slot 4 function). Provisional: only slot 0
// (deleting destructor) and slot 7 (0x1c) are used here.
class cUnk0x1e4 {
public:
	virtual ~cUnk0x1e4() {}
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
};

// The object at cSkeleton+0x284 (provisional; 0x4e8090 and 0x4e82b0 are in the engine).
class cUnk0x284 {
public:
	// = cUnk0x4e7f10 (model.h, engine)
	void FUN_004e8090() { ((cUnk0x4e7f10*) this)->FUN_004e8090(); }
	void FUN_004e82b0() { ((cUnk0x4e7f10*) this)->FUN_004e82b0(); }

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
	virtual int VTable0x04(cUnk0x284* p_object);

	static cUnk0x4f5d60* FUN_004f5d60();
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

// A bone (0x48 bytes). The constructor is empty and out of line (0x460680, shared with other
// classes by the linker).
struct sSkelBone {
	sSkelBone();
	void FUN_004f60f0(const short* p_entry, cSkeleton* p_owner); // init from a file entry
	void FUN_004f61a0();                                          // compute the world rotation / position

	cSkeleton* m_owner;   // 0x00
	sSkelBone* m_parent;  // 0x04
	int m_index;          // 0x08
	int m_parentIndex;    // 0x0c -1 = the root of the skeleton
	sVec3 m_offset;       // 0x10 offset from the parent
	sQuat m_rot;          // 0x1c local rotation
	sQuat m_worldRot;     // 0x2c
	sVec3 m_worldPos;     // 0x3c
};

// Tail of the description (copied into the object at 0x204).
struct sSkeletonParams {
	int m_data[0x20];
};

// Description of a cSkeleton: sGeneralMobileDesc plus 0x80 bytes at 0xf0.
struct sSkeletonDesc : public sGeneralMobileDesc {
	sSkeletonParams* FUN_inline_Params() { return (sSkeletonParams*) &m_unk0xf0; } // 0xf0
};

// Engine constant 0x530c58 (1 / 180), defined in another unit.

// SIZE 0x2a4
// VTABLE: LEGORACERS2 0x536550 cObject
// VTABLE: LEGORACERS2 0x536500 cMobileBody
class cSkeleton : public cUnk0x5308d0 {
public:
	cSkeleton(sSkeletonDesc* p_desc); // 0x4c1ee0, out of line

	int VTable0x14() { return 1; } // 0x403920
	int VTable0x18(float p_time);
	void FUN_004a2f10();
	void FUN_004a2fe0();
	int VTable0x20();
	int VTable0x24();
	void VTable0x2c();
	int VTable0x40() { return 2; } // 0x4c8150, shared with cCar (car.cpp)

	void FUN_004c1e10(int p_on);
	void FUN_004c22c0();
	void FUN_004c24b0(const sVec3* p_vec);
	void FUN_004c2770(float p_angle);
	void FUN_004c26e0(int p_a);
	void FUN_004c2b60(sVec3* p_pos, sQuat* p_rot);
	void FUN_004c2790(float p_time);

	// Slot 20 (0x4c1f40): size getter
	virtual int VTable0x50();

	unsigned int m_unk0x18c;     // 0x18c flags
	int m_unk0x190;              // 0x190 number of bones
	sSkelBone* m_unk0x194;       // 0x194 bones (array of 0x48 byte entries)
	int m_unk0x198;              // 0x198 index of the controlled bone, -1 = none
	sVec3 m_unk0x19c;            // 0x19c target point
	sVec3 m_unk0x1a8;            // 0x1a8 up vector for the look-at
	int m_unk0x1b4;              // 0x1b4 look-at enabled
	float m_unk0x1b8;            // 0x1b8 cos of the look-at limit angle
	sQuat m_unk0x1bc;            // 0x1bc last orientation of the controlled bone
	float m_unk0x1cc;            // 0x1cc blend time
	unsigned int m_unk0x1d0;     // 0x1d0 bit 0: restart the blend
	sQuat m_unk0x1d4;            // 0x1d4
	cUnk0x1e4* m_unk0x1e4;       // 0x1e4 the cAnimMaster (animmaster.h)
	int m_unk0x1e8;              // 0x1e8
	sVec3 m_unk0x1ec;            // 0x1ec position offset of the root bone
	sVec3 m_unk0x1f8;            // 0x1f8 velocity (in the body frame)
	sSkeletonParams m_params;    // 0x204
	cUnk0x284* m_unk0x284;       // 0x284
	sVec3 m_unk0x288;            // 0x288
	int m_unk0x294;              // 0x294
	sVec3 m_unk0x298;            // 0x298
};

// VTABLE: LEGORACERS2 0x5365a4
class cSkeletonFactory : public cObjectFactory {
public:
	cSkeletonFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
	int VTable0x0c(int p_a, int p_b, int p_c, int p_d);
};

#endif // SKELETON_H
