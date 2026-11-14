#ifndef GENERALMOBILE_H
#define GENERALMOBILE_H

#include "objectlist.h"

// Unit 0x4bcd90 - 0x4bd088: cGeneralMobile, its factory, the slot 0x30 function of a subclass
// (cUnk0x5308d0) and the static object g_unk0x67a090.

// cUnk0x54 (stubs.h) with slot 0x14 typed: it returns the position (0x403940 in cUnk0x54's own
// vtable: return &m_pos). Fold into cUnk0x54 when merging.
class cUnk0x54Pos {
public:
	virtual int VTable0x00(int);
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual sVec3* VTable0x14(); // position
};

// Taking a reference (not a pointer) keeps the derived-to-base conversion free of a null check.
inline sVec3* FUN_inline_GetPos(cUnk0x54& p_body)
{
	return ((cUnk0x54Pos&) p_body).VTable0x14();
}

// The physical part of a cGeneralMobile, at +0x58: a cUnk0x54 subclass (constructor 0x4a6070,
// not in this unit). It is declared on its own rather than as a cUnk0x54 subclass because its
// slot names would clash with cObject's in cGeneralMobile; slots are named after the functions in
// cGeneralMobile's secondary vtable 0x536264. The name is a guess.
class cMobileBody {
public:
	cMobileBody(cObject* p_owner, sPlacementDesc* p_desc); // 0x4a6070
	virtual void FUN_0042f210();
	virtual void FUN_0042f230();
	virtual int FUN_00403920();
	virtual void FUN_004a6460();
	virtual void FUN_00403930(int);
	virtual sVec3* FUN_0042f2b0(); // position
	virtual sQuat* FUN_0042f2d0(); // rotation
	virtual void FUN_0042f2f0();
	virtual void FUN_0042f310(sVec3* p_pos);
	virtual void FUN_0042f350();
	virtual void FUN_00496120();
	virtual void FUN_00433480();
	virtual void FUN_00433490();
	virtual int FUN_00403900(int);
	virtual void FUN_00403930b(int);
	virtual void FUN_004038e0(int, int);
	virtual void FUN_0042f190();
	virtual void FUN_0042f1d0();
	virtual ~cMobileBody() {} // 0x48da40 (scalar deleting destructor)
	virtual void FUN_0042f240();

	void FUN_004a61d0(cObject* p_owner);
	int FUN_004a6620();
	int FUN_004a67b0();
	sVec3* FUN_004a6e00();
	sQuat* FUN_004a7040();

	sVec3* FUN_inline_GetPos() { return !m_unk0xa4 ? &m_pos : FUN_004a6e00(); }
	sQuat* FUN_inline_GetRot() { return !m_unk0xa4 ? &m_rot : FUN_004a7040(); }

	// The cUnk0x54 part.
	cObject* m_owner;            // 0x04
	int m_unk0x08;               // 0x08
	sUnk0x54Flags m_unk0x0c;     // 0x0c
	sQuat m_rot;                 // 0x10
	sVec3 m_pos;                 // 0x20
	char m_unk0x2c[0xa4 - 0x2c]; // 0x2c
	int m_unk0xa4;               // 0xa4
	sVec3 m_unk0xa8;             // 0xa8
	char m_unk0xb4[0xc0 - 0xb4]; // 0xb4
	sVec3 m_unk0xc0;             // 0xc0 velocity
	char m_unk0xcc[0x128 - 0xcc]; // 0xcc
};

// Description of a cGeneralMobile.
struct sGeneralMobileDesc : public sObjectDesc {
	char m_unk0x60[0x6c - 0x60]; // 0x60
	sFileName m_model;           // 0x6c
	unsigned int m_mobileFlags;  // 0xec
};

// The object FUN_004bcf30 calls (its argument). Provisional.
class cUnk0x4d40a0 {
public:
	void FUN_004d40a0(sVec3* p_pos, float p_a, unsigned char* p_b);
};

// Moving scenery object. Its cObject vtable is shared by the subclasses (0x532e48 ...), which
// keep slots 4, 7, 8, 9 and 0x13.
// SIZE 0x180
// VTABLE: LEGORACERS2 0x5362b4 cObject
// VTABLE: LEGORACERS2 0x536264 cMobileBody
class cGeneralMobile : public cObject, public cMobileBody {
public:
	cGeneralMobile(cTypeId p_type, sGeneralMobileDesc* p_desc);
	~cGeneralMobile();

	void FUN_004a2f10();
	void FUN_004a2fe0();
	int VTable0x20();
	int VTable0x24();
	void VTable0x4c(int p_a);

	float FUN_inline_Unk0x50() { return m_unk0x50; }

	int FUN_004aa540(); // a cObject function (not in this unit), called on this
};

// VTABLE: LEGORACERS2 0x536304
class cGeneralMobileFactory : public cObjectFactory {
public:
	cGeneralMobileFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // GENERALMOBILE_H
