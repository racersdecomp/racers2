#ifndef FLARE_H
#define FLARE_H

#include "gamemanager.h"

#include "effectsmanager.h"
#include "flarelist.h"
#include "objectlist.h"
#include "objectfactory.h"

#include <math.h>
#include <string.h>

// sFlareDesc and the flare list cEffectFlares: flarelist.h. The owner of the flare list (pointer at
// 0x55449c) is the effects manager (effectsmanager.h).
typedef cEffectsManager cUnk0x55449c;


// FloatToInt: maths.h (PS2 FloatToInt(float), a header inline).

// Parameters of a cFlare in its description (overlaying sPlacementDesc::m_rot).
struct sFlareParams {
	float m_size;        // 0x40
	unsigned char m_r;   // 0x44
	unsigned char m_g;   // 0x45
	unsigned char m_b;   // 0x46
	unsigned char m_a;   // 0x47
	int m_unk0x48;       // 0x48
};

// Parameters of a cFlareCircle in its description.
struct sFlareCircleParams {
	float m_radius;      // 0x40
	int m_count;         // 0x44
	float m_size;        // 0x48
	unsigned char m_r;   // 0x4c
	unsigned char m_g;   // 0x4d
	unsigned char m_b;   // 0x4e
	unsigned char m_a;   // 0x4f
	int m_unk0x50;       // 0x50
};

// Single flare; the description's rotation fields hold the size, the colour and one more value.
// SIZE 0x5c
// VTABLE: LEGORACERS2 0x531054
class cFlare : public cObject {
public:
	cFlare(sObjectDesc* p_desc) : cObject(tGeneral, p_desc, 0), m_handle(-1) {}

	// FUNCTION: LEGORACERS2 0x43c650
	void InitialiseObject()
	{
		if (m_handle == -1) {
			sFlareDesc flare;
			sObjectDesc* desc = (sObjectDesc*) m_desc;
			sFlareParams* params = (sFlareParams*) &desc->m_placement.m_rot;
			flare.m_pos = desc->m_placement.m_pos;
			flare.m_size = params->m_size;
			flare.m_color.m_bytes.m_r = params->m_r;
			flare.m_color.m_bytes.m_g = params->m_g;
			flare.m_color.m_bytes.m_b = params->m_b;
			flare.m_color.m_bytes.m_a = params->m_a;
			flare.m_texture = params->m_unk0x48;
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
	cFlareCircle(sObjectDesc* p_desc) : cObject(tGeneral, p_desc, 0) 
	{
		for (int i = 0; i < 0x80; i++) {
			m_handles[i] = -1;
		}
	}

	// FUNCTION: LEGORACERS2 0x43c7a0
	void InitialiseObject()
	{
		if (m_handles[0] == -1) {
			sObjectDesc* desc = (sObjectDesc*) m_desc;
			sFlareCircleParams* params = (sFlareCircleParams*) &desc->m_placement.m_rot;
			sFlareDesc flare;
			flare.m_size = params->m_size;
			flare.m_color.m_bytes.m_r = params->m_r;
			flare.m_color.m_bytes.m_g = params->m_g;
			flare.m_color.m_bytes.m_b = params->m_b;
			flare.m_color.m_bytes.m_a = params->m_a;
			flare.m_texture = params->m_unk0x50;

			int count = params->m_count;
			m_count = count;
			if (gpRenderer->m_detailLevel < 7) {
				m_count = FloatToInt((float) (gpRenderer->m_detailLevel + 3) * count * 0.1f);
			}

			float step = (g_pi + g_pi) / m_count;
			float angle = 0.0f;
			for (int i = 0; i < m_count; i++, angle += step) {
				flare.m_pos = desc->m_placement.m_pos;
				flare.m_pos.m_x += cosf(angle) * params->m_radius;
				flare.m_pos.m_z += sinf(angle) * params->m_radius;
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
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cFlare((sObjectDesc*) p_desc); }
};

// VTABLE: LEGORACERS2 0x5310a4
class cRegisterFlareCircle : public cObjectFactory {
public:
	cRegisterFlareCircle(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x43c750
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cFlareCircle((sObjectDesc*) p_desc); }
};

extern cObjectFactory* g_unk0x54220c;
extern cObjectFactory* g_unk0x542210;

#endif // FLARE_H
