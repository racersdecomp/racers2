#ifndef MOBILEBODY_H
#define MOBILEBODY_H

#include "objectlist.h"

// The physical body of moving objects (cGeneralMobile, cCamera ...), merged from the camera
// worker's cUnk0x535398 and the provisional cMobileBody of the general mobile unit. Provisional:
// the class (0x4a6070 - ~0x4a7200) is not decompiled.

// Description passed to the constructor of cMobileBody (0x4a6070).
// SIZE 0x38
struct sUnk0x535398Desc {
	sUnk0x535398Desc() {}
	sUnk0x535398Desc(const sPlacementDesc& p_placement, float p_a, const sVec3& p_b)
	{
		m_placement = p_placement;
		m_unk0x28 = p_a;
		m_unk0x2c = p_b;
	}

	sPlacementDesc m_placement; // 0x00
	float m_unk0x28;            // 0x28
	sVec3 m_unk0x2c;            // 0x2c
};

// Physical body derived from cUnk0x54 (constructor 0x4a6070, vtable 0x535398, 0x128 bytes). Not
// decompiled yet; declared here independently of cUnk0x54 because the stubs.h declaration of
// cUnk0x54 does not have the right signatures (slots 5 - 9 return / take pointers, slot 18 is the
// virtual destructor). The inline functions are the copies at 0x42f190 - 0x42f350, which the camera
// constructor inlines. cObject::m_unk0x54 of other objects points at bodies like this one.
// SIZE 0x128
class cMobileBody {
public:
	cMobileBody(cObject* p_owner, sUnk0x535398Desc* p_desc); // 0x4a6070

	virtual int VTable0x00(int p_a);                 // 0x00: 0x42f210
	virtual int VTable0x04();                        // 0x04: 0x42f230 (returns m_unk0x9c)
	virtual int VTable0x08();                        // 0x08: 0x403920
	virtual void VTable0x0c(int p_a, int p_b, int p_c); // 0x0c: 0x4a6460
	virtual void VTable0x10(int p_a);                // 0x10: 0x403930
	// FUNCTION: LEGORACERS2 0x42f2b0
	virtual sVec3* GetPos()                          // 0x14: 0x42f2b0
	{
		if (!m_unk0xa4) {
			return &m_pos;
		}
		return FUN_004a6e00();
	}
	// FUNCTION: LEGORACERS2 0x42f2d0
	virtual sMatrix33* GetMatrix()                   // 0x18: 0x42f2d0
	{
		if (!m_unk0xa4) {
			return &m_matrix;
		}
		return FUN_004a6ff0();
	}
	// FUNCTION: LEGORACERS2 0x42f2f0
	virtual sQuat* GetRot()                          // 0x1c: 0x42f2f0
	{
		if (!m_unk0xa4) {
			return &m_rot;
		}
		return FUN_004a7040();
	}
	// FUNCTION: LEGORACERS2 0x42f310
	virtual void SetPos(const sVec3* p_pos)          // 0x20: 0x42f310
	{
		if (!m_unk0xa4) {
			m_pos = *p_pos;
		}
		else {
			FUN_004a70c0(p_pos);
		}
	}
	// FUNCTION: LEGORACERS2 0x42f350
	virtual void SetRot(const sQuat* p_rot)          // 0x24: 0x42f350
	{
		if (!m_unk0xa4) {
			m_rot = *p_rot;
			m_matrix.FUN_004a4d30(&m_rot);
		}
		else {
			FUN_004a7130(p_rot);
		}
	}
	virtual int VTable0x28();                        // 0x28: 0x496120
	// Same name as cObject's slot 8 so that one override (cCamera::VTable0x20) covers both.
	virtual int VTable0x20();                        // 0x2c: 0x403910
	// Same name as cObject's slot 9 (cGeneralMobile overrides both with one function).
	virtual int VTable0x24();                        // 0x30: 0x403910
	virtual int VTable0x34(struct sContact* p_contact); // 0x34: 0x403900, collision response (collisiongrid.h)
	virtual void VTable0x38(int p_a);                // 0x38: 0x403930
	virtual void VTable0x3c(int p_a, int p_b);       // 0x3c: 0x4038e0
	// FUNCTION: LEGORACERS2 0x42f190
	virtual void FUN_0042f190()                      // 0x40: 0x42f190, store the current state
	{
		m_unk0x5c = *GetPos();
		m_unk0x68 = *GetRot();
	}
	virtual int VTable0x44(sVec3* p_pos, sQuat* p_rot); // 0x44: 0x42f1d0
	virtual ~cMobileBody() {}                       // 0x48
	virtual void VTable0x4c();                       // 0x4c: 0x42f240

	void FUN_004a61d0(cObject* p_owner);
	int FUN_004a6620();
	int FUN_004a67b0();
	sVec3* FUN_004a6e00();
	sMatrix33* FUN_004a6ff0();
	sQuat* FUN_004a7040();
	void FUN_004a70c0(const sVec3* p_pos);
	void FUN_004a7130(const sQuat* p_rot);

	sVec3* FUN_inline_GetPos() { return !m_unk0xa4 ? &m_pos : FUN_004a6e00(); }
	sQuat* FUN_inline_GetRot() { return !m_unk0xa4 ? &m_rot : FUN_004a7040(); }

	cObject* m_owner;                   // 0x04
	int m_unk0x08;                      // 0x08
	unsigned int m_unk0x0c;             // 0x0c
	sQuat m_rot;                        // 0x10
	sVec3 m_pos;                        // 0x20
	sMatrix33 m_matrix;                 // 0x2c
	float m_unk0x50;                    // 0x50
	float m_unk0x54;                    // 0x54
	float m_unk0x58;                    // 0x58
	sVec3 m_unk0x5c;                    // 0x5c position stored by VTable0x40
	sQuat m_unk0x68;                    // 0x68 rotation stored by VTable0x40
	char m_unk0x78[0x9c - 0x78];        // 0x78
	int m_unk0x9c;                      // 0x9c
	int m_unk0xa0;                      // 0xa0
	cMobileBody* m_unk0xa4;            // 0xa4 parent body?
	sVec3 m_unk0xa8;                    // 0xa8
	sVec3 m_unk0xb4;                    // 0xb4
	sVec3 m_unk0xc0;                    // 0xc0 velocity
	sVec3 m_unk0xcc;                    // 0xcc
	char m_unk0xd8[0x128 - 0xd8];       // 0xd8
};

#endif // MOBILEBODY_H
