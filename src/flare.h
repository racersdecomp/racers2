#ifndef FLARE_H
#define FLARE_H

#include "objectlist.h"

#include <math.h>
#include <string.h>

// Flare description passed to cUnk0x477170::FUN_00477170. Constructed inline.
// SIZE 0x1c
struct sFlareDesc {
	sFlareDesc()
	{
		m_unk0x0c = 0;
		m_color.m_value = 0xffffffff;
		m_size = 0.5f;
		m_unk0x18 = 0;
	}

	sVec3 m_pos;     // 0x00
	int m_unk0x0c;   // 0x0c
	union {
		struct {
			unsigned char m_b; // 0x10
			unsigned char m_g; // 0x11
			unsigned char m_r; // 0x12
			unsigned char m_a; // 0x13
		} m_bytes;
		unsigned int m_value;
	} m_color;       // 0x10
	float m_size;    // 0x14
	int m_unk0x18;   // 0x18
};

// Flare list (cUnk0x55449c::m_unk0x84; unit around 0x477170). Provisional declaration.
class cUnk0x477170 {
public:
	int FUN_00477170(sFlareDesc* p_desc); // add a flare, returns its handle
	void FUN_00477350(int p_handle);      // remove a flare
};

// Owner of the flare list (pointer at 0x55449c). Provisional declaration.
class cUnk0x55449c {
public:
	char m_unk0x00[0x84];         // 0x00
	cUnk0x477170* m_unk0x84;      // 0x84
};

extern cUnk0x55449c* g_unk0x55449c;

// Converts with the FPU's current rounding mode (hand-written fistp, which is why the callers
// have an ebp frame).
inline int FUN_inline_FloatToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// Single flare; the description's rotation fields hold the size, the colour and one more value.
// SIZE 0x5c
// VTABLE: LEGORACERS2 0x531054
class cFlare : public cObject {
public:
	cFlare(sObjectDesc* p_desc) : cObject(9, p_desc, 0), m_handle(-1) {}

	void FUN_004a2f10();
	void FUN_004a2fe0();

	int m_handle; // 0x58
};

// Ring of flares.
// SIZE 0x25c
// VTABLE: LEGORACERS2 0x5310b4
class cFlareCircle : public cObject {
public:
	cFlareCircle(sObjectDesc* p_desc) : cObject(9, p_desc, 0) 
	{
		for (int i = 0; i < 0x80; i++) {
			m_handles[i] = -1;
		}
	}

	void FUN_004a2f10();
	void FUN_004a2fe0();

	int m_count;          // 0x58
	int m_handles[0x80];  // 0x5c
};

// VTABLE: LEGORACERS2 0x531044
class cFlareFactory : public cObjectFactory {
public:
	cFlareFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// VTABLE: LEGORACERS2 0x5310a4
class cFlareCircleFactory : public cObjectFactory {
public:
	cFlareCircleFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // FLARE_H
