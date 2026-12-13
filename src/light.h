#ifndef LIGHT_H
#define LIGHT_H

#include "modelinstance.h"

#include "objectlist.h"
#include "maths.h"
#include "rgba.h"

// Four floats (an RGBA colour, or a vector with a fourth component). The name is a guess.
struct sVec4 {
	sVec4() {}
	sVec4(float p_x, float p_y, float p_z, float p_w) : m_x(p_x), m_y(p_y), m_z(p_z), m_w(p_w) {}
	float m_x; // 0x00
	float m_y; // 0x04
	float m_z; // 0x08
	float m_w; // 0x0c
};

// Light object descriptions are read through the object description passed to the factories; only
// the first 0x34 bytes are the common header. The names are guesses.
struct sLightDesc {
	cObjectControl m_flags;   // 0x00
	String24 m_name;         // 0x04
	String24 m_parentName;   // 0x1c
	sVec4 m_ambient;        // 0x34 (D3DLIGHT8 Ambient, see FUN_004beef0)
	sVec4 m_diffuse;        // 0x44
	sVec4 m_specular;       // 0x54
	Vector m_unk0x64;        // 0x64
	sVec4 m_unk0x70;        // 0x70
	Vector m_unk0x80;        // 0x80
	Vector m_unk0x8c;        // 0x8c
	char m_model[4];        // 0x98
};

// Second base class of every light object (at 0x58, 0x3c bytes); the constructor is inline. The name is a guess.
class cLightData {
public:
	cLightData(sLightDesc* p_desc)
		: m_ambient(p_desc->m_ambient), m_diffuse(p_desc->m_diffuse), m_specular(p_desc->m_specular)
	{
		m_unk0x30 = 0;
		m_unk0x38 = -1;
	}
	// The front end's lights are built from an init block (w/g38, inlined at 0x4297d0).
	cLightData(const struct sLightInit* p_init);
	~cLightData(); // 0x4bed00

	void CreateLight();
	void SwitchLight(int p_enable);

	sVec4 m_ambient;  // 0x00
	sVec4 m_diffuse;  // 0x10
	sVec4 m_specular; // 0x20
	int m_unk0x30;    // 0x30
	int m_unk0x34;    // 0x34
	int m_unk0x38;    // 0x38
};

struct _D3DLIGHT8;
void FUN_004beef0(_D3DLIGHT8* p_light, cLightData* p_data); // fills a light from the colours of a light object

// cObject (objectlist.h) declares all 20 of its virtual slots; the light classes add slot 20 on.

// VTABLE: LEGORACERS2 0x530534 cDirectionalLight
class cDirectionalLight : public cObject, public cLightData {
public:
	cDirectionalLight(sObjectDesc* p_desc)
		: cObject(tGeneral, p_desc, 0), cLightData((sLightDesc*) p_desc), m_direction(((sLightDesc*) p_desc)->m_unk0x64)
	{
		m_direction.Normalise();
	}
	cDirectionalLight(sObjectDesc* p_desc, const struct sLightInit* p_init);

	void InitialiseObject(); // 0x42a2e0 (slot 4; in the game flow unit)

	void SetLightInfo(); // 0x4bef60

	Vector m_direction;  // 0x94
};

// A directional light's settings as the builder scenes store them (tables at 0x5714e8 and 0x570d88): the
// three colours in the order of cLightData, then the direction. The tables are built with by-value
// temporaries passed to this inline constructor (dynamic initialisers 0x4677c0 / 0x463ca0).
// SIZE 0x3c
struct sLightInit {
	sLightInit(const sVec4& p_ambient, const sVec4& p_diffuse, const sVec4& p_specular, const Vector& p_direction)
	{
		m_ambient = p_ambient;
		m_diffuse = p_diffuse;
		m_specular = p_specular;
		m_direction = p_direction;
	}

	sVec4 m_ambient;    // 0x00 -> cLightData 0x00
	sVec4 m_diffuse;    // 0x10 -> 0x10
	sVec4 m_specular;   // 0x20 -> 0x20
	Vector m_direction; // 0x30 -> cDirectionalLight 0x94
};

inline cLightData::cLightData(const sLightInit* p_init)
	: m_ambient(p_init->m_ambient), m_diffuse(p_init->m_diffuse), m_specular(p_init->m_specular)
{
	m_unk0x30 = 0;
	m_unk0x38 = -1;
}

inline cDirectionalLight::cDirectionalLight(sObjectDesc* p_desc, const sLightInit* p_init)
	: cObject(tGeneral, p_desc, 0), cLightData(p_init), m_direction(p_init->m_direction)
{
	m_direction.Normalise();
}

// VTABLE: LEGORACERS2 0x52f914 cPointLight
class cPointLight : public cObject, public cLightData {
public:
	cPointLight(sObjectDesc* p_desc)
		: cObject(tGeneral, p_desc, 0), cLightData((sLightDesc*) p_desc), m_position(((sLightDesc*) p_desc)->m_unk0x64),
		  m_unk0xa0(((sLightDesc*) p_desc)->m_unk0x70)
	{
	}

	void InitialiseObject(); // vtable+0x10: 0x40f740 (startlights.cpp, g16's cStartLightSource)
	void SetLightInfo();

	Vector m_position;   // 0x94
	sVec4 m_unk0xa0;    // 0xa0
};

// VTABLE: LEGORACERS2 0x537364 cSpotLight
class cSpotLight : public cObject, public cLightData {
public:
	cSpotLight(sObjectDesc* p_desc)
		: cObject(tGeneral, p_desc, 0), cLightData((sLightDesc*) p_desc), m_position(((sLightDesc*) p_desc)->m_unk0x64),
		  m_direction(((sLightDesc*) p_desc)->m_unk0x80), m_unk0xac(((sLightDesc*) p_desc)->m_unk0x70),
		  m_unk0xbc(((sLightDesc*) p_desc)->m_unk0x8c)
	{
		m_direction.Normalise();
	}

	void SetLightInfo();

	// FUNCTION: LEGORACERS2 0x4ffd40
	virtual void SetDirection(Vector& p_direction) // vtable+0x50
	{
		m_direction = p_direction;
	}

	// FUNCTION: LEGORACERS2 0x4ffd60
	virtual void InitialiseObject()
	{
		if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
			CreateLight();
		}

		cObject::InitialiseObject();
		SetLightInfo();
		SwitchLight(!((m_flags.FUN_inline_Bits() & 8) | ((m_flags.FUN_inline_Bits() >> 1) & 8)));
	}

	Vector m_position;   // 0x94
	Vector m_direction;  // 0xa0
	sVec4 m_unk0xac;    // 0xac
	Vector m_unk0xbc;    // 0xbc
};

// Quaternion with an inline (vector, w) constructor (maths.h's Quaternion has none).
struct sLightQuat : public Quaternion {
	sLightQuat(const Vector& p_vector, float p_w)
	{
		*(Vector*) this = p_vector;
		m_w = p_w;
	}
};

// VTABLE: LEGORACERS2 0x5373c8 cModelAndSpotLight
class cModelAndSpotLight : public cSpotLight {
public:
	cModelAndSpotLight(sObjectDesc* p_desc)
		: cSpotLight(p_desc), m_rotation(Vector(0.0f, 0.0f, 0.0f), 1.0f)
	{
		CreateRenderObject(*(sFileName*) ((sLightDesc*) p_desc)->m_model, &m_position, &m_rotation, 0);
	}
	virtual ~cModelAndSpotLight() { DeleteRenderObject(); }

	// FUNCTION: LEGORACERS2 0x4fff70
	virtual void SetDirection(Vector& p_direction)
	{
		m_direction = p_direction;
		m_rotation.CreateDirectionOri(m_direction, m_up, 0);
		m_pRenderObject->SetOrientation(m_rotation);
	}

	// FUNCTION: LEGORACERS2 0x4fffc0
	virtual void InitialiseObject()
	{
		if (m_direction.m_x <= 0.5f) {
			m_up = Vector(1.0f, 0.0f, 0.0f);
		}
		else {
			m_up = Vector(0.0f, 1.0f, 0.0f);
		}

		m_rotation.CreateDirectionOri(m_direction, m_up, 0);
		m_pRenderObject->SetPosition(m_position);
		m_pRenderObject->SetOrientation(m_rotation);
		m_pRenderObject->Initialise();
		cSpotLight::InitialiseObject();
	}

	// An in-class (inline) definition: the PS2 map has it multidef in Lighting.cpp. Being an inline COMDAT,
	// it is not folded with the identical out-of-line cGeneralMobile::ShutDownObject 0x4bcef0 (lay5 LINK rule 1).
	// FUNCTION: LEGORACERS2 0x5000c0
	virtual void ShutDownObject()
	{
		cObject::ShutDownObject();
		m_pRenderObject->ShutDown();
	}

	sLightQuat m_rotation; // 0xc8
	Vector m_up;       // 0xd8
};

// 0x38 bytes (PS2 sInitAmbientLight: sInitCObject + cRGBA Colour).
struct sAmbientLightDesc {
	sAmbientLightDesc(const String24& p_name, const String24& p_parentName, cRGBA p_colour)
		: m_flags(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), m_name(p_name), m_parentName(p_parentName), m_colour(p_colour)
	{
	}

	cObjectControl m_flags; // 0x00
	String24 m_name;       // 0x04
	String24 m_parentName; // 0x1c
	cRGBA m_colour;        // 0x34 (object 0x8c)
};

// VTABLE: LEGORACERS2 0x530584 cAmbientLight
class cAmbientLight : public cObject {
public:
	void SetLightInfo(); // 0x4bedb0: the display's ambient colour from m_desc.m_colour
	cAmbientLight(sObjectDesc* p_desc)
		: cObject(tGeneral, p_desc, 0), m_desc(*(sAmbientLightDesc*) p_desc)
	{
	}

	void InitialiseObject(); // 0x42a360

	sAmbientLightDesc m_desc; // 0x58
};

extern char g_unk0x553888[]; // ""

#endif // LIGHT_H
