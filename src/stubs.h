#ifndef STUBS_H
#define STUBS_H

// Declarations of classes and functions that are called by decompiled code but not decompiled
// yet. Their placeholder bodies (with // STUB: addresses) are in stubs.cpp. When a unit is
// decompiled, move its declarations from here into that unit's header.

class cObject;

// Names (sName24, sFileName) are decompiled: see name.h.
#include "name.h"

// Application object (cApp, cLR2App, FUN_0049a760, FUN_0049ada0): decompiled, see app.h.
#include "app.h"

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

// The model instance (cObject::m_unk0x48): decompiled, see modelinstance.h.
class cUnk0x48;

// Data part of cUnk0x54. Its constructor copies the placement before cUnk0x54's vtable pointer
// is stored, as the original does (cGeneralStatic's constructor, 0x4a3cd0).
struct sUnk0x54Data {
	sUnk0x54Data(cObject* p_owner, sPlacementDesc* p_desc)
		: m_owner(p_owner), m_unk0x08(0)
	{
		m_unk0x0c.m_bit0 = 0;
		m_rot = p_desc->m_rot;
		m_pos = p_desc->m_pos;
		m_unk0x50 = p_desc->m_unk0x1c;
		m_unk0x54 = p_desc->m_unk0x20;
		m_unk0x58 = p_desc->m_unk0x24;
		m_unk0x0c.m_bit1 = 0;
	}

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

// Physical part of an object; cObject::m_unk0x54 points at one.
// VTABLE: LEGORACERS2 0x531c3c
class cUnk0x54 : public sUnk0x54Data {
public:
	cUnk0x54(cObject* p_owner, sPlacementDesc* p_desc) : sUnk0x54Data(p_owner, p_desc)
	{
		m_rot.FUN_004a5310();
		m_matrix.FUN_004a4d30(&m_rot);
	}
	// Slot order from the vtables at 0x531c3c (cUnk0x54) and 0x52f318 / 0x53529c. The inline
	// bodies are the trivial functions the original linker folded (0x4038d0 - 0x403960).
	virtual int VTable0x00(int) { return 0; }        // 0x00: 0x403900
	virtual int VTable0x04() { return 0; }           // 0x04: 0x403910
	virtual int VTable0x08() { return 1; }           // 0x08: 0x403920
	virtual void VTable0x0c();                       // 0x0c: 0x4a6460
	virtual void VTable0x10(int) {}                  // 0x10: 0x403930
	// FUNCTION: LEGORACERS2 0x403940
	virtual sVec3* VTable0x14() { return &m_pos; }   // 0x14: 0x403940
	// FUNCTION: LEGORACERS2 0x403950
	virtual sMatrix33* VTable0x18() { return &m_matrix; } // 0x18: 0x403950
	// FUNCTION: LEGORACERS2 0x403960
	virtual sQuat* VTable0x1c() { return &m_rot; }   // 0x1c: 0x403960
	virtual void VTable0x20(const sVec3* p_pos);     // 0x20: 0x4a63b0
	virtual void VTable0x24();                       // 0x24: 0x4a63f0
	virtual int VTable0x28() { return 0; }           // 0x28: 0x403910
	virtual int VTable0x2c() { return 0; }           // 0x2c: 0x403910
	virtual int VTable0x30() { return 0; }           // 0x30: 0x403910
	virtual int VTable0x34(int) { return 0; }        // 0x34: 0x403900
	virtual void VTable0x38(int) {}                  // 0x38: 0x403930
	virtual void VTable0x3c(int, int) {}             // 0x3c: 0x4038e0
	virtual void VTable0x40() {}                     // 0x40: 0x4038d0
	virtual int VTable0x44(int, int) { return 0; }   // 0x44: 0x4038f0
	virtual ~cUnk0x54() {}                           // 0x48: 0x451600 (scalar deleting)
	virtual void VTable0x4c() {}                     // 0x4c: 0x4038d0

	void FUN_004a6bb0(cUnk0x54* p_other, int p_flag);
	void FUN_004a6a60();
	void FUN_004a6ec0(sVec3* p_out);
	void FUN_004a6c30(int p_flag);
};

// The sound manager (FUN_004af2f0): decompiled, see soundmanager.h.
#include "soundmanager.h"
typedef cSoundManager cUnk0x4af2f0;

#include "controller.h" // cUnk0x54a330 (controller manager), decompiled in controller.cpp

class cUnk0x549dfc {
public:
	void FUN_004c0910();

	char m_unk0x00[0x4d0]; // 0x00
	int m_unk0x4d0;        // 0x4d0 detail level? (cFlareCircle uses fewer flares below 7)
};

// The pause mode object g_unk0x679f88: decompiled, see pausemode.h.
class cUnk0x679f88;
#include "timer.h" // cTimer, FUN_004b2960 (decompiled in timer.cpp)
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

// Base of the object factories ("cGeneralStatic", "cMergedGeneralStatic", ...), 0x1c bytes.
// Being decompiled in objectfactory.cpp (not integrated yet; the constructor is a stub). Slot 1 is pure (_purecall in the base vtable); each
// factory class overrides it with its create function.
// VTABLE: LEGORACERS2 0x536318
class cObjectFactory {
public:
	cObjectFactory(const char* p_name); // 0x4bd200
	virtual const char* GetName() { return m_name.m_name; }                     // 0x40ec90
	virtual cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc) = 0;        // create
	virtual int VTable0x08() { return 0; }                                      // 0x403910
	virtual int VTable0x0c(int p_a, int p_b, int p_c, int p_d) { return 0; }    // 0x40eca0

	sName24 m_name; // 0x04
};

extern unsigned int g_unk0x579140;
int FUN_004f6310();  // set up the display (not decompiled)
void FUN_004f6360(); // shut down the display

extern float g_unk0x5790d0; // frame time
extern int g_unk0x679fe0;
extern cUnk0x54a330* g_unk0x54a330;
class cUnk0x535fa0;
extern cUnk0x535fa0* g_unk0x679e34; // the collision interface (collision.h)
extern cUnk0x549dfc* g_unk0x549dfc;
extern cUnk0x679f88 g_unk0x679f88;

// ---------------------------------------------------------------------------
// Transform and strided-array classes used by the visualisation code (0x5028d0 - 0x502cc0).
// Names are guesses.
// ---------------------------------------------------------------------------

// Position, rotation and scale, 0x3c bytes.
struct sTransform {
	sTransform(sVec3* p_pos, sMatrix33* p_rot, sVec3* p_scale); // 0x502b30
	void FUN_00502b80(sVec3* p_pos, sMatrix33* p_rot);          // transform a position and rotation by this
	void FUN_00502bf0(sVec3* p_pos);                            // world to local, in place
	void FUN_00502c40(sVec3* p_pos);                            // local to world, in place

	sVec3 m_pos;      // 0x00
	sMatrix33 m_rot;  // 0x0c
	sVec3 m_scale;    // 0x30
};

// Strided view of a vertex or index array, 0x10 bytes.
class cUnk0x5028d0 {
public:
	cUnk0x5028d0();                                           // 0x5029f0
	void FUN_005028d0(int p_count, void* p_data, int p_stride);
	void FUN_00502a10(void* p_unk);                           // stores this+8
	void FUN_00502a20(int p_a, int p_b, int p_c);
	void FUN_005028f0(int p_first, int p_colour, sTransform* p_view, sTransform* p_transform); // write transformed vertices
	int FUN_00502c90(int p_count);                            // nonzero if p_count more vertices do not fit
	int FUN_00502cc0(int p_count);                            // nonzero if p_count more triangles do not fit

	void* m_data;    // 0x00
	int m_stride;    // 0x04
	void* m_unk0x08; // 0x08
	int m_count;     // 0x0c
};

#endif // STUBS_H
