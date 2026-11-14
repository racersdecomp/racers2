#ifndef LIGHT_H
#define LIGHT_H

#include "objectlist.h"

// Four floats (an RGBA colour, or a vector with a fourth component). The name is a guess.
struct sVec4 {
	float m_x; // 0x00
	float m_y; // 0x04
	float m_z; // 0x08
	float m_w; // 0x0c
};

// Light object descriptions are read through the object description passed to the factories; only
// the first 0x34 bytes are the common header. The names are guesses.
struct sLightDesc {
	unsigned int m_flags;   // 0x00
	sName24 m_name;         // 0x04
	sName24 m_parentName;   // 0x1c
	sVec4 m_diffuse;        // 0x34
	sVec4 m_specular;       // 0x44
	sVec4 m_ambient;        // 0x54
	sVec3 m_unk0x64;        // 0x64
	sVec4 m_unk0x70;        // 0x70
	sVec3 m_unk0x80;        // 0x80
	sVec3 m_unk0x8c;        // 0x8c
	char m_model[4];        // 0x98
};

// Second base class of every light object (at 0x58, 0x3c bytes); the constructor is inline. The name is a guess.
class cLightData {
public:
	cLightData(sLightDesc* p_desc)
		: m_diffuse(p_desc->m_diffuse), m_specular(p_desc->m_specular), m_ambient(p_desc->m_ambient)
	{
		m_unk0x30 = 0;
		m_unk0x38 = -1;
	}
	~cLightData(); // 0x4bed00 (released in the display's light table)

	void FUN_004bece0();
	void FUN_004bed30(int p_enable);

	sVec4 m_diffuse;  // 0x00
	sVec4 m_specular; // 0x10
	sVec4 m_ambient;  // 0x20
	int m_unk0x30;    // 0x30
	int m_unk0x34;    // 0x34
	int m_unk0x38;    // 0x38
};

struct _D3DLIGHT8;
void FUN_004beef0(_D3DLIGHT8* p_light, cLightData* p_data); // fills a light from the colours of a light object

// The real cObject has 20 virtual slots; slots 8-19 are trivial except 12 (0x4aa790) and 18
// (0x4a30e0). Only slots 0-7 are declared in objectlist.h, so each light class declares the rest
// itself (a shared intermediate class stops the constructors being inlined into the factories).
#define LIGHT_OBJECT_SLOTS \
	virtual int VTable0x20() { return 0; } \
	virtual int VTable0x24() { return 0; } \
	virtual void VTable0x28() {} \
	virtual void VTable0x2c() {} \
	virtual void VTable0x30() {} \
	virtual void VTable0x34(int) {} \
	virtual int VTable0x38() { return 0; } \
	virtual void VTable0x3c(int, int) {} \
	virtual int VTable0x40() { return 0; } \
	virtual void VTable0x44() {} \
	virtual void VTable0x48() {} \
	virtual void VTable0x4c(int) {}

// VTABLE: LEGORACERS2 0x530534 cDirectionalLight
class cDirectionalLight : public cObject, public cLightData {
public:
	LIGHT_OBJECT_SLOTS
	cDirectionalLight(sObjectDesc* p_desc)
		: cObject(9, p_desc, 0), cLightData((sLightDesc*) p_desc), m_direction(((sLightDesc*) p_desc)->m_unk0x64)
	{
		m_direction.FUN_004a4c80();
	}

	void FUN_004bef60();

	sVec3 m_direction;  // 0x94
};

// VTABLE: LEGORACERS2 0x52f914 cPointLight
class cPointLight : public cObject, public cLightData {
public:
	LIGHT_OBJECT_SLOTS
	cPointLight(sObjectDesc* p_desc)
		: cObject(9, p_desc, 0), cLightData((sLightDesc*) p_desc), m_position(((sLightDesc*) p_desc)->m_unk0x64),
		  m_unk0xa0(((sLightDesc*) p_desc)->m_unk0x70)
	{
	}

	void FUN_004bee30();

	sVec3 m_position;   // 0x94
	sVec4 m_unk0xa0;    // 0xa0
};

// VTABLE: LEGORACERS2 0x537364 cSpotLight
class cSpotLight : public cObject, public cLightData {
public:
	LIGHT_OBJECT_SLOTS
	cSpotLight(sObjectDesc* p_desc)
		: cObject(9, p_desc, 0), cLightData((sLightDesc*) p_desc), m_position(((sLightDesc*) p_desc)->m_unk0x64),
		  m_direction(((sLightDesc*) p_desc)->m_unk0x80), m_unk0xac(((sLightDesc*) p_desc)->m_unk0x70),
		  m_unk0xbc(((sLightDesc*) p_desc)->m_unk0x8c)
	{
		m_direction.FUN_004a4c80();
	}

	void FUN_004befe0();

	// 0x4ffd60 (not annotated here)
	virtual void FUN_004a2f10()
	{
		if (!(m_flags & 0x800000)) {
			FUN_004bece0();
		}

		cObject::FUN_004a2f10();
		FUN_004befe0();
		FUN_004bed30(!((m_flags & 8) | ((m_flags >> 1) & 8)));
	}

	virtual void SetDirection(const sVec3* p_direction); // vtable+0x50

	sVec3 m_position;   // 0x94
	sVec3 m_direction;  // 0xa0
	sVec4 m_unk0xac;    // 0xac
	sVec3 m_unk0xbc;    // 0xbc
};

// cModelAndSpotLight (0x5373c8) is declared in the s5 branch version of this header; it needs
// maths additions that are not in this tree and is not used by this unit.

// 0x38 bytes.
struct sAmbientLightDesc {
	sAmbientLightDesc(const sName24& p_name, const sName24& p_parentName, unsigned int p_unk0x34)
		: m_flags(0), m_name(p_name), m_parentName(p_parentName), m_unk0x34(p_unk0x34)
	{
	}

	unsigned int m_flags; // 0x00
	sName24 m_name;       // 0x04
	sName24 m_parentName; // 0x1c
	int m_unk0x34;        // 0x34
};

// VTABLE: LEGORACERS2 0x530584 cAmbientLight
class cAmbientLight : public cObject {
public:
	LIGHT_OBJECT_SLOTS
	cAmbientLight(sObjectDesc* p_desc)
		: cObject(9, p_desc, 0), m_desc(*(sAmbientLightDesc*) p_desc)
	{
	}

	sAmbientLightDesc m_desc; // 0x58
};

// Scene resource (created at 0x429220, not decompiled here); its ambient colour is four bytes at 0x8c.
class cSceneAmbient {
public:
	void FUN_004bedb0(); // sets the display's ambient colour

	char m_unk0x00[0x8c];
	unsigned char m_ambient[4]; // 0x8c r, g, b, a
};

#endif // LIGHT_H
