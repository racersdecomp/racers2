#ifndef STUBS_H
#define STUBS_H

// Declarations of classes and functions that are called by decompiled code but not decompiled
// yet. Their placeholder bodies (with // STUB: addresses) are in stubs.cpp. When a unit is
// decompiled, move its declarations from here into that unit's header.

class cObject;

// Names (sName24, sFileName) are decompiled: see name.h.
#include "name.h"

// ---------------------------------------------------------------------------
// Application object returned by FUN_0049a760. The name cApp is a guess.
// ---------------------------------------------------------------------------

class cApp {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void __cdecl VTable0x10(sName24* p_name);
	virtual int VTable0x14();
	virtual void VTable0x18();
	virtual int VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual int VTable0x4c(); // heap size for cMemManager
	virtual void VTable0x50();
	virtual void VTable0x54();
	virtual void VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual int VTable0x64();
	virtual int VTable0x68();
};

cApp* FUN_0049a760();
int FUN_0049ada0();

// Error / log output.
void FUN_004ab2a0(const char* p_format, ...); // Fatal (debug.h)
void FUN_004ab3b0(const char* p_format, ...); // MyPrintf (debug.h)

// Aligned allocation used for the cMemManager heap.
void* FUN_004e7b90(unsigned int p_size, unsigned int p_align);

// Maths (sVec3, sQuat, sMatrix33): decompiled, see maths.h
#include "maths.h"

// ---------------------------------------------------------------------------
// Object support classes
// ---------------------------------------------------------------------------

// Object type id; the constructor at 0x401410 stores p_category << 8. The name is a guess.
class cTypeId {
public:
	cTypeId(int p_category);

	unsigned int m_id; // 0x00
};

// Placement part of an object description.
struct sPlacementDesc {
	sVec3 m_pos;     // 0x00
	sQuat m_rot;     // 0x0c
	float m_unk0x1c; // 0x1c
	float m_unk0x20; // 0x20
	float m_unk0x24; // 0x24
};

struct sUnk0x54Flags {
	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
};

struct sUnk0x48Inner {
	char m_unk0x00[0x40];
	int m_unk0x40; // 0x40
};

class cUnk0x48 {
public:
	void FUN_004a9880();
	void FUN_004a9d90(int);
	void FUN_004a9ff0(int);
	void FUN_004aa360(int);

	int m_unk0x00;            // 0x00
	int m_unk0x04;            // 0x04
	sUnk0x48Inner* m_unk0x08; // 0x08
};

// Physical part of an object; cObject::m_unk0x54 points at one.
// VTABLE: LEGORACERS2 0x531c3c
class cUnk0x54 {
public:
	cUnk0x54(cObject* p_owner, sPlacementDesc* p_desc)
		: m_owner(p_owner), m_unk0x08(0)
	{
		m_unk0x0c.m_bit0 = 0;
		m_rot = p_desc->m_rot;
		m_unk0x0c.m_bit1 = 0;
		m_pos = p_desc->m_pos;
		m_unk0x50 = p_desc->m_unk0x1c;
		m_unk0x54 = p_desc->m_unk0x20;
		m_unk0x58 = p_desc->m_unk0x24;
		m_rot.FUN_004a5310();
		m_matrix.FUN_004a4d30(&m_rot);
	}
	~cUnk0x54() {}

	virtual int VTable0x00(int);
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();

	void FUN_004a6bb0(cUnk0x54* p_other, int p_flag);
	void FUN_004a6c30(int p_flag);

	cObject* m_owner;        // 0x04
	int m_unk0x08;           // 0x08
	sUnk0x54Flags m_unk0x0c; // 0x0c
	sQuat m_rot;             // 0x10
	sVec3 m_pos;             // 0x20
	sMatrix33 m_matrix;      // 0x2c
	float m_unk0x50;         // 0x50
	float m_unk0x54;         // 0x54
	float m_unk0x58;         // 0x58
};

// Returned by FUN_004af2f0 (sound?).
class cUnk0x4af2f0 {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c(int);
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40(cObject* p_object);
};

cUnk0x4af2f0* FUN_004af2f0(int);

class cUnk0x54a330 {
public:
	void FUN_004b7c70(int);
	void FUN_004b8520(unsigned int* p_sec, unsigned int* p_usec, void* p_unk);
};

class cUnk0x549dfc {
public:
	void FUN_004c0910();
};

class cUnk0x679f88 {
public:
	void FUN_004bb850();
};

class cUnk0x4b2960 {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
};

cUnk0x4b2960* FUN_004b2960();
int FUN_004b9810(int p_a, cUnk0x54* p_b);
void FUN_004b9850(int p_a);
void FUN_004b9870(int* p_a);
void FUN_004a6190();
void FUN_004e7080();
void FUN_0049a490();
void FUN_004e7b10();
int FUN_004e71c0(const sName24& p_name); // profiler: start timing
void FUN_004e77f0(int p_handle);         // profiler: stop timing

struct sObjectDesc;

// Base of the object factories ("cGeneralStatic", "cMergedGeneralStatic", ...).
class cObjectFactory {
public:
	cObjectFactory(const char* p_name); // 0x4bd200
	virtual void VTable0x00();
	virtual cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

extern unsigned int g_unk0x579140;
extern int g_unk0x5790d0;
extern int g_unk0x679fe0;
extern cUnk0x54a330* g_unk0x54a330;
extern cApp* g_unk0x679e34;
extern cUnk0x549dfc* g_unk0x549dfc;
extern cUnk0x679f88 g_unk0x679f88;

#endif // STUBS_H
