#ifndef FLARE_H
#define FLARE_H

#include "gamemanager.h"

#include "effectsmanager.h"
#include "flarelist.h"
#include "objectlist.h"
#include "objectfactory.h"

#include <math.h>
#include <string.h>

// sInitFlare and the flare list cEffectFlares: flarelist.h. The owner of the flare list (pointer at
// 0x55449c) is the effects manager (effectsmanager.h).
typedef cEffectsManager cUnk0x55449c;


// FloatToInt: maths.h (PS2 FloatToInt(float), a header inline).

// Description of a cFlare: the sInitCObject head, the position, then the flare's size, colour and texture where a
// placed object has its rotation. UNSURE-NAME: PS2 names no cFlare ctor or desc type, and sInitFlare is the runtime
// flare record StartFlare takes (flarelist.h). Was sObjectDesc + the sFlareParams overlay on m_placement.m_rot (op168).
// SIZE 0x4c
struct sInitFlareObject : public sInitCObject {
	Vector m_pos;        // 0x34
	float m_size;        // 0x40
	unsigned char m_r;   // 0x44
	unsigned char m_g;   // 0x45
	unsigned char m_b;   // 0x46
	unsigned char m_a;   // 0x47
	int m_texture;       // 0x48
};

// Description of a cFlareCircle: head, centre, then the ring's radius, flare count and the flare's size, colour and
// texture. UNSURE-NAME (no PS2 ctor symbol). Was sObjectDesc + the sFlareCircleParams overlay (op168).
// SIZE 0x54
struct sInitFlareCircle : public sInitCObject {
	Vector m_pos;        // 0x34 centre
	float m_radius;      // 0x40
	int m_count;         // 0x44
	float m_size;        // 0x48
	unsigned char m_r;   // 0x4c
	unsigned char m_g;   // 0x4d
	unsigned char m_b;   // 0x4e
	unsigned char m_a;   // 0x4f
	int m_texture;       // 0x50
};

// Single flare.
// SIZE 0x5c
// VTABLE: LEGORACERS2 0x531054
class cFlare : public cObject {
public:
	cFlare(sInitFlareObject* p_desc) : cObject(tGeneral, p_desc, 0), m_handle(-1) {}

	// FUNCTION: LEGORACERS2 0x43c650
	void InitialiseObject()
	{
		if (m_handle == -1) {
			sInitFlare flare;
			sInitFlareObject* desc = (sInitFlareObject*) m_desc;
			flare.m_pos = desc->m_pos;
			flare.m_size = desc->m_size;
			flare.m_color.m_red = desc->m_r;
			flare.m_color.m_green = desc->m_g;
			flare.m_color.m_blue = desc->m_b;
			flare.m_color.m_alpha = desc->m_a;
			flare.m_texture = desc->m_texture;
			cEffectFlares* list = gTheGameManager.m_pEffectsManager->m_pFXFlares;
			m_handle = list->StartFlare(flare);
		}

		cObject::InitialiseObject();
	}
	// FUNCTION: LEGORACERS2 0x43c6e0
	void ShutDownObject()
	{
		cObject::ShutDownObject();

		if (m_handle != -1) {
			cUnk0x55449c* owner = gTheGameManager.m_pEffectsManager;
			if (owner) {
				cEffectFlares* list = owner->m_pFXFlares;
				if (list) {
					list->StopFlare(m_handle);
				}
			}

			m_handle = -1;
		}
	}

	int m_handle; // 0x58
};

// Ring of flares.
// SIZE 0x25c
// VTABLE: LEGORACERS2 0x5310b4
class cFlareCircle : public cObject {
public:
	cFlareCircle(sInitFlareCircle* p_desc) : cObject(tGeneral, p_desc, 0)
	{
		for (int i = 0; i < 0x80; i++) {
			m_handles[i] = -1;
		}
	}

	// FUNCTION: LEGORACERS2 0x43c7a0
	void InitialiseObject()
	{
		if (m_handles[0] == -1) {
			sInitFlareCircle* desc = (sInitFlareCircle*) m_desc;
			sInitFlare flare;
			flare.m_size = desc->m_size;
			flare.m_color.m_red = desc->m_r;
			flare.m_color.m_green = desc->m_g;
			flare.m_color.m_blue = desc->m_b;
			flare.m_color.m_alpha = desc->m_a;
			flare.m_texture = desc->m_texture;

			int count = desc->m_count;
			m_count = count;
			if (gpRenderer->m_detailLevel < 7) {
				m_count = FloatToInt((float) (gpRenderer->m_detailLevel + 3) * count * 0.1f);
			}

			float step = (g_pi + g_pi) / m_count;
			float angle = 0.0f;
			for (int i = 0; i < m_count; i++, angle += step) {
				flare.m_pos = desc->m_pos;
				flare.m_pos.m_x += cosf(angle) * desc->m_radius;
				flare.m_pos.m_z += sinf(angle) * desc->m_radius;
				cEffectFlares* list = gTheGameManager.m_pEffectsManager->m_pFXFlares;
				m_handles[i] = list->StartFlare(flare);
			}
		}

		cObject::InitialiseObject();
	}
	// FUNCTION: LEGORACERS2 0x43c8d0
	void ShutDownObject()
	{
		cObject::ShutDownObject();

		if (m_handles[0] != -1 && gTheGameManager.m_pEffectsManager && gTheGameManager.m_pEffectsManager->m_pFXFlares) {
			for (int i = 0; i < m_count; i++) {
				gTheGameManager.m_pEffectsManager->m_pFXFlares->StopFlare(m_handles[i]);
				m_handles[i] = -1;
			}
		}
	}

	int m_count;          // 0x58
	int m_handles[0x80];  // 0x5c
};

// VTABLE: LEGORACERS2 0x531044
class cRegisterFlare : public cObjectFactory {
public:
	cRegisterFlare(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x43c600
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cFlare((sInitFlareObject*) p_desc); }
};

// VTABLE: LEGORACERS2 0x5310a4
class cRegisterFlareCircle : public cObjectFactory {
public:
	cRegisterFlareCircle(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x43c750
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cFlareCircle((sInitFlareCircle*) p_desc); }
};

extern cObjectFactory* g_unk0x54220c;
extern cObjectFactory* g_unk0x542210;

#endif // FLARE_H
