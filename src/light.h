#ifndef LIGHT_H
#define LIGHT_H

#include "modelinstance.h"

#include "objectlist.h"
#include "maths.h"
#include "rgba.h"

// Four floats (an RGBA colour, or a vector with a fourth component). The name is a guess.
struct sColour {
	sColour() {}
	sColour(float p_x, float p_y, float p_z, float p_w) : m_x(p_x), m_y(p_y), m_z(p_z), m_w(p_w) {}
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
	sColour m_ambient;        // 0x34 (D3DLIGHT8 Ambient, see FUN_004beef0)
	sColour m_diffuse;        // 0x44
	sColour m_specular;       // 0x54
	Vector m_unk0x64;        // 0x64
	sColour m_unk0x70;        // 0x70
	Vector m_unk0x80;        // 0x80
	Vector m_unk0x8c;        // 0x8c
	char m_model[4];        // 0x98
};

// Second base class of every light object (at 0x58, 0x3c bytes); the constructor is inline. Name and layout: PS2 DWARF cLight.
class cLight {
public:
	cLight(sLightDesc* p_desc)
		: m_ambient(p_desc->m_ambient), m_diffuse(p_desc->m_diffuse), m_specular(p_desc->m_specular)
	{
		m_switchedOn = 0;
		m_internalID = -1;
	}
	// The front end's lights are built from an init block (w/g38, inlined at 0x4297d0).
	cLight(const struct sLightInit* p_init);
	~cLight(); // 0x4bed00

	void CreateLight();
	void SwitchLight(int p_enable);

	sColour m_ambient;  // 0x00
	sColour m_diffuse;  // 0x10
	sColour m_specular; // 0x20
	int m_switchedOn;   // 0x30 PS2 cLight::SwitchedOn
	int m_pertinent;    // 0x34 PS2 cLight::Pertinent
	int m_internalID;   // 0x38 PS2 cLight::InternalID (unsigned int on PS2)
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void DeleteLight(); // PS2-DECL: cLight::DeleteLight()
};

struct _D3DLIGHT8;
void FUN_004beef0(_D3DLIGHT8* p_light, cLight* p_data); // fills a light from the colours of a light object

// cObject (objectlist.h) declares all 20 of its virtual slots; the light classes add slot 20 on.

// VTABLE: LEGORACERS2 0x530534 cDirectionalLight
class cDirectionalLight : public cObject, public cLight {
public:
	cDirectionalLight(sObjectDesc* p_desc)
		: cObject(tGeneral, p_desc, 0), cLight((sLightDesc*) p_desc), m_direction(((sLightDesc*) p_desc)->m_unk0x64)
	{
		m_direction.Normalise();
	}
	cDirectionalLight(sObjectDesc* p_desc, const struct sLightInit* p_init);

	void InitialiseObject(); // 0x42a2e0 (slot 4; in the game flow unit)

	void SetLightInfo(); // 0x4bef60

	Vector m_direction;  // 0x94
};

// A directional light's settings as the builder scenes store them (tables at 0x5714e8 and 0x570d88): the
// three colours in the order of cLight, then the direction. The tables are built with by-value
// temporaries passed to this inline constructor (dynamic initialisers 0x4677c0 / 0x463ca0).
// SIZE 0x3c
struct sLightInit {
	sLightInit(const sColour& p_ambient, const sColour& p_diffuse, const sColour& p_specular, const Vector& p_direction)
	{
		m_ambient = p_ambient;
		m_diffuse = p_diffuse;
		m_specular = p_specular;
		m_direction = p_direction;
	}

	sColour m_ambient;    // 0x00 -> cLight 0x00
	sColour m_diffuse;    // 0x10 -> 0x10
	sColour m_specular;   // 0x20 -> 0x20
	Vector m_direction; // 0x30 -> cDirectionalLight 0x94
};

inline cLight::cLight(const sLightInit* p_init)
	: m_ambient(p_init->m_ambient), m_diffuse(p_init->m_diffuse), m_specular(p_init->m_specular)
{
	m_switchedOn = 0;
	m_internalID = -1;
}

inline cDirectionalLight::cDirectionalLight(sObjectDesc* p_desc, const sLightInit* p_init)
	: cObject(tGeneral, p_desc, 0), cLight(p_init), m_direction(p_init->m_direction)
{
	m_direction.Normalise();
}

// VTABLE: LEGORACERS2 0x52f914 cPointLight
class cPointLight : public cObject, public cLight {
public:
	cPointLight(sObjectDesc* p_desc)
		: cObject(tGeneral, p_desc, 0), cLight((sLightDesc*) p_desc), m_position(((sLightDesc*) p_desc)->m_unk0x64),
		  m_unk0xa0(((sLightDesc*) p_desc)->m_unk0x70)
	{
	}

	void InitialiseObject(); // vtable+0x10: 0x40f740 (startlights.cpp, g16's cStartLightSource)
	void SetLightInfo();

	Vector m_position;   // 0x94
	sColour m_unk0xa0;    // 0xa0
};

// VTABLE: LEGORACERS2 0x537364 cSpotLight
class cSpotLight : public cObject, public cLight {
public:
	cSpotLight(sObjectDesc* p_desc)
		: cObject(tGeneral, p_desc, 0), cLight((sLightDesc*) p_desc), m_position(((sLightDesc*) p_desc)->m_unk0x64),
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
		if (!(GetControl().GetMemAlloced())) {
			CreateLight();
		}

		cObject::InitialiseObject();
		SetLightInfo();
		SwitchLight(!(GetControl().GetRenderSleep() | GetControl().EditorSleepAll));
	}

	Vector m_position;   // 0x94
	Vector m_direction;  // 0xa0
	sColour m_unk0xac;    // 0xac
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
// PS2 sInitAmbientLight: the object description head plus the colour.
struct sInitAmbientLight : public sInitCObject {
	sInitAmbientLight(const String24& p_name, const String24& p_parentName, cRGBA p_colour)
		: sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &p_name, &p_parentName), m_colour(p_colour)
	{
	}

	cRGBA m_colour; // 0x34 (object 0x8c)
};

// VTABLE: LEGORACERS2 0x530584 cAmbientLight
class cAmbientLight : public cObject {
public:
	void SetLightInfo(); // 0x4bedb0: the display's ambient colour from m_desc.m_colour
	cAmbientLight(sObjectDesc* p_desc)
		: cObject(tGeneral, p_desc, 0), m_desc(*(sInitAmbientLight*) p_desc)
	{
	}

	void InitialiseObject(); // 0x42a360

	sInitAmbientLight m_desc; // 0x58
};

class cObjectFactory;
extern cObjectFactory* g_unk0x54b9d8;
extern cObjectFactory* g_unk0x54b9e0;
extern cObjectFactory* g_unk0x54b9dc;
extern cObjectFactory* g_unk0x54b9e4;

#endif // LIGHT_H
