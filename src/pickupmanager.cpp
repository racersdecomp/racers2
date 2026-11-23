// The unit's own copies of the gamestatics.h statics below carry the original's names (and so its layout order):
// keep the header's copies out so they are not emitted twice.
#define GAMESTATICS_H

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x533f48
static const float c_pickupPi = 3.1415927f;
#define LR2_UNIT_PI c_pickupPi

#include "speedconv.h"
#include "pickupmanager.h"

#include "checkpoint.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "pickup.h"
#include "weaponpickup.h"
#include "tornado.h"
#include "shockwave.h"
#include "tbweapon.h"
#include "corkscrew.h"
#include "bloodhound.h"
#include "stealth.h"
#include "oilslick.h"
#include "icecrystal.h"
#include "rendergroupcache.h"
#include "maths.h"
#include "camera.h"
#include "weapondesc.h"
#include <math.h>
#include <string.h>
inline void cPickupItem::FUN_004814f0() { ((cLegoWeapon*) this)->FUN_004814f0(); }
inline void cPickupWeaponUser::SetStatus(int p_a) { ((cWeaponPickup*) this)->SetStatus(p_a); }
inline void cPickupWeaponUser::FUN_00489850() { ((cWeaponPickup*) this)->FUN_00489850(); }

// Static initialisers: 0x48fd40 (2 pi, from maths.h), 0x48fd60 (g_noname2), 0x48fd80 / 0x48fdb0
// (float globals). The jmp thunks in front of them are compiler generated.

// Unit-local constants (.rdata). 0x533f4c / 0x533f50 hold speedconv.h's 2.2374 and 3.6, which this unit's
// remaining functions do not need.
// GLOBAL: LEGORACERS2 0x533f54
const float c_unk0x533f54 = 0.25f;

// Pickup type weights (percent) per race position (row) and type (column), for 7 or more racers,
// 5 - 6 racers and fewer.
// GLOBAL: LEGORACERS2 0x533f58
const float g_unk0x533f58[8][7] = {{0.0f, 0.0f, 20.0f, 7.0f, 45.0f, 5.0f, 23.0f},
								   {0.0f, 0.0f, 20.0f, 10.0f, 40.0f, 5.0f, 25.0f},
								   {18.0f, 6.0f, 11.0f, 11.0f, 26.0f, 22.0f, 6.0f},
								   {17.0f, 11.0f, 11.0f, 11.0f, 22.0f, 17.0f, 11.0f},
								   {10.0f, 15.0f, 15.0f, 15.0f, 20.0f, 15.0f, 10.0f},
								   {5.0f, 18.0f, 18.0f, 15.0f, 15.0f, 15.0f, 14.0f},
								   {4.0f, 22.0f, 22.0f, 17.0f, 13.0f, 9.0f, 13.0f},
								   {0.0f, 27.0f, 24.0f, 18.0f, 13.0f, 5.0f, 13.0f}};

// GLOBAL: LEGORACERS2 0x534038
const float g_unk0x534038[6][7] = {{0.0f, 0.0f, 20.0f, 7.0f, 45.0f, 5.0f, 23.0f},
								   {0.0f, 0.0f, 20.0f, 10.0f, 40.0f, 5.0f, 25.0f},
								   {18.0f, 6.0f, 11.0f, 11.0f, 26.0f, 22.0f, 6.0f},
								   {10.0f, 15.0f, 15.0f, 15.0f, 20.0f, 15.0f, 10.0f},
								   {5.0f, 18.0f, 18.0f, 15.0f, 15.0f, 15.0f, 14.0f},
								   {0.0f, 27.0f, 24.0f, 18.0f, 13.0f, 5.0f, 13.0f}};

// GLOBAL: LEGORACERS2 0x5340e0
const float g_unk0x5340e0[4][7] = {{0.0f, 0.0f, 20.0f, 7.0f, 45.0f, 5.0f, 23.0f},
								   {18.0f, 6.0f, 11.0f, 11.0f, 26.0f, 22.0f, 6.0f},
								   {10.0f, 15.0f, 15.0f, 15.0f, 20.0f, 15.0f, 10.0f},
								   {4.0f, 20.0f, 25.0f, 20.0f, 13.0f, 5.0f, 13.0f}};


// Temporaries of the band set-up (built in place, copied as blocks).
struct sPickupColour : public sMaterialColourValue {
	sPickupColour(float p_r, float p_g, float p_b, float p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
};

struct sPickupUv {
	sPickupUv(float p_u, float p_v)
	{
		m_u = p_u;
		m_v = p_v;
	}

	float m_u;
	float m_v;
};

// GLOBAL: LEGORACERS2 0x548f58
const float c_unk0x548f58 = 0.5f;

// GLOBAL: LEGORACERS2 0x576f38
String24 g_noname2 = String24("noname");

// GLOBAL: LEGORACERS2 0x576f28
float g_unk0x576f28 = 1.0f / c_unk0x548f58;

// GLOBAL: LEGORACERS2 0x576f2c
float g_unk0x576f2c = 1.0f / c_unk0x533f54;

// FUNCTION: LEGORACERS2 0x48fdd0
cWeaponsManager::cWeaponsManager(sObjectDesc* p_desc) : cObject(7, p_desc, 0), m_count(0), m_pairCount(0), m_unk0x394(0)
{
}

// FUNCTION: LEGORACERS2 0x48fe60
int cWeaponsManager::VTable0x50()
{
	return sizeof(*this);
}

// SYNTHETIC: LEGORACERS2 0x48fe70
// cWeaponsManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x48fe90
cWeaponsManager::~cWeaponsManager()
{
}

// FUNCTION: LEGORACERS2 0x48fea0
void cWeaponsManager::InitialiseObject()
{
	int i;
	if (!(m_flags & 0x800000)) {
		m_fxA.VTable0x00();
		m_fxB.VTable0x00();
		m_count = 0;
		CreateAllWeaponsForThisGame();
	}

	cObject::InitialiseObject();
	m_unk0x394 = 0;
	m_pairCount = 0;
	for (i = 0; i < m_count; i++) {
		m_items[i]->InitialiseObject();
	}

	for (i = 0; i < 16; i++) {
		m_pairs[i].m_owner = 0;
		m_pairs[i].m_item = 0;
	}
}

// FUNCTION: LEGORACERS2 0x48ff30
void cWeaponsManager::ShutDownObject()
{
	for (int i = m_count - 1; i >= 0; i--) {
		m_items[i]->ShutDownObject();
	}

	cObject::ShutDownObject();
	FUN_00490570();
	m_fxB.VTable0x10();
	m_fxA.VTable0x10();
}

// FUNCTION: LEGORACERS2 0x48ff80
int cWeaponsManager::VTable0x18(float p_time)
{
	m_fxA.VTable0x04();
	m_fxB.VTable0x04();
	return 1;
}

// FUNCTION: LEGORACERS2 0x48ffb0
void cWeaponsManager::VTable0x3c(const String24* p_name, void* p_data)
{
	String24* name = (String24*) p_name;
	int* data = (int*) p_data;
	if (name->FUN_inline_Equals(&LRMSG_PlayerWantsWeapon)) {
		if (GiveRacerAWeapon((cObject*) data[0]) == 1 && data[1]) {
			((cPickupWeaponUser*) data[1])->FUN_00489850();
			((cPickupWeaponUser*) data[1])->SetStatus(3);
		}
	} else if (name->FUN_inline_Equals(&LRMSG_PlayerDemandsWeapon)) {
		RacerDemandsAWeapon((cObject*) data[0], data[1]);
	} else if (name->FUN_inline_Equals(&LRMSG_PlayerFiresWeapon)) {
		cPickupItem* item = DoesRacerHaveAWeapon((cObject*) p_data);
		if (item) {
			if (item->m_state == 2) {
				item->FUN_004814f0();
			} else if (item->m_state == 3) {
				item->VTable0x5c();
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4900a0
void cWeaponsManager::FUN_004900a0(int p_a)
{
	if (m_unk0x394 < 0x40) {
		m_unk0x398[m_unk0x394] = p_a;
		m_unk0x394++;
	}
}

// FUNCTION: LEGORACERS2 0x4900d0
int cWeaponsManager::GiveRacerAWeapon(cObject* p_racer)
{
	if (DoesRacerHaveAWeapon(p_racer)) {
		return 0;
	}

	return WeaponBlackBoxAllocator(p_racer) == 1;
}

// FUNCTION: LEGORACERS2 0x490100
int cWeaponsManager::RacerDemandsAWeapon(cObject* p_racer, int p_type)
{
	if (DoesRacerHaveAWeapon(p_racer)) {
		return 0;
	}

	FUN_004906a0(p_racer, p_type);
	return 1;
}

// FUNCTION: LEGORACERS2 0x490130
cPickupItem* cWeaponsManager::DoesRacerHaveAWeapon(cObject* p_racer)
{
	int count = m_pairCount;
	int i = 0;
	if (i < count) {
		cObject** owner = &m_pairs[0].m_owner;
		do {
			cPickupItem* item = ((cPickupItem**) owner)[-1];
			if (item->m_state != 4 && *owner == p_racer) {
				return item;
			}

			i++;
			owner += 2;
		} while (i < count);
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x490170
void cWeaponsManager::FUN_00490170(cPickupItem* p_item, cObject* p_racer)
{
	m_pairs[m_pairCount].m_owner = p_racer;
	m_pairs[m_pairCount].m_item = p_item;
	m_pairCount++;
}

// FUNCTION: LEGORACERS2 0x4901b0
void cWeaponsManager::FUN_004901b0(cPickupItem* p_item, int p_unused)
{
	int count = m_pairCount;
	int i = 0;
	for (; i < count; i++) {
		if (m_pairs[i].m_item == p_item) {
			goto found;
		}
	}

	return;

found:
	if (i != count) {
		m_pairs[i].m_item = m_pairs[count - 1].m_item;
		m_pairs[i].m_owner = m_pairs[count - 1].m_owner;
	}

	m_pairCount--;
}

// FUNCTION: LEGORACERS2 0x490210
void cWeaponsManager::FUN_00490210(cPickupItem* p_item, int p_unused)
{
	for (int i = 0; i < m_pairCount; i++) {
		if (m_pairs[i].m_item == p_item) {
			m_pairs[i].m_owner = 0;
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x490250
void cWeaponsManager::FUN_00490250(cPickupItem* p_item, cObject* p_racer)
{
	for (int i = 0; i < m_pairCount; i++) {
		if (m_pairs[i].m_item == p_item) {
			m_pairs[i].m_owner = p_racer;
			return;
		}
	}
}

// The descriptions the pickups are created from (their definitions are in the weapons' units).
// All have the layout of sGeneralMobileDesc up to 0xf0 (descinit.h).
extern sWeaponDescInit g_unk0x572fc0;
extern sMobileDescInit g_unk0x573fb0;
extern sWeaponDescInit g_unk0x573580;
extern sMobileDescInit g_unk0x576490;
extern sWeaponDescInit g_unk0x5740a8;

// FUNCTION: LEGORACERS2 0x490290
void cWeaponsManager::CreateAllWeaponsForThisGame()
{
	int i;
	cObject* object;
	for (i = 2; i != 0; i--) {
		object = new cWeaponNemesis((sGeneralMobileDesc*) &g_unk0x572fc0);
		object->m_flags |= 0x400000;
		m_items[m_count] = (cPickupItem*) object;
		m_count++;
	}

	for (i = 2; i != 0; i--) {
		object = new cWeaponShockwave((sGeneralMobileDesc*) &g_unk0x572fc0);
		object->m_flags |= 0x400000;
		m_items[m_count] = (cPickupItem*) object;
		m_count++;
	}

	for (i = 4; i != 0; i--) {
		object = new cWeaponThunderBall((sGeneralMobileDesc*) &g_unk0x572fc0);
		object->m_flags |= 0x400000;
		m_items[m_count] = (cPickupItem*) object;
		m_count++;
	}

	const char* suffixes[2] = {"1", "2"};
	const char** suffix = suffixes;
	int n = 2;
	do {
		strcpy((char*) &g_unk0x573fb0.m_head.m_name, "CorkScrew");
		strcat((char*) &g_unk0x573fb0.m_head.m_name, *suffix);
		object = new cWeaponCorkScrew((sGeneralMobileDesc*) &g_unk0x573fb0);
		object->m_flags |= 0x400000;
		m_items[m_count] = (cPickupItem*) object;
		n--;
		m_count++;
		suffix++;
	} while (n != 0);

	for (i = 8; i != 0; i--) {
		object = new cWeaponSlizer((sGeneralMobileDesc*) &g_unk0x576490);
		object->m_flags |= 0x400000;
		m_items[m_count] = (cPickupItem*) object;
		m_count++;
	}

	for (i = 4; i != 0; i--) {
		object = new cWeaponBloodhound((sGeneralMobileDesc*) &g_unk0x573580);
		object->m_flags |= 0x400000;
		m_items[m_count] = (cPickupItem*) object;
		m_count++;
	}

	for (i = 4; i != 0; i--) {
		object = new cWeaponStealth((sGeneralMobileDesc*) &g_unk0x572fc0);
		object->m_flags |= 0x400000;
		m_items[m_count] = (cPickupItem*) object;
		m_count++;
	}

	for (i = 8; i != 0; i--) {
		object = new cWeaponOilslick((sGeneralMobileDesc*) &g_unk0x572fc0);
		object->m_flags |= 0x400000;
		m_items[m_count] = (cPickupItem*) object;
		m_count++;
	}

	for (i = 8; i != 0; i--) {
		object = new cWeaponIcespikes((sGeneralMobileDesc*) &g_unk0x5740a8);
		object->m_flags |= 0x400000;
		m_items[m_count] = (cPickupItem*) object;
		m_count++;
	}
}

// FUNCTION: LEGORACERS2 0x490570
void cWeaponsManager::FUN_00490570()
{
	for (int i = m_count - 1; i >= 0; i--) {
		if (m_items[i]) {
			delete m_items[i];
		}
	}
}

// FUNCTION: LEGORACERS2 0x4905a0
int cWeaponsManager::WeaponBlackBoxAllocator(cObject* p_racer)
{
	float weights[7];
	cPickupItem* found;
	FUN_004906f0(weights, (sPickupRacer*) p_racer);
	cRandom* random = GetRandomWrapper();
	float roll;
	if (random->m_unk0x48 == 0) {
		roll = 0.0f;
	} else {
		cRandomFloat* r = &random->m_float0;
		r->m_seed = r->m_mul * r->m_seed + r->m_add;
		union {
			unsigned int u;
			float f;
		} v;
		v.u = (r->m_mask & r->m_seed) | *(unsigned int*) &r->m_scale;
		roll = (v.f - 1.0f) * 100.0f;
	}

	int type = 0;
	found = 0;
	for (int tries = 0; tries <= 20; tries++) {
		if (roll < weights[type] && weights[type] != 0.0f) {
			int wanted = type + 1;
			for (int i = 0; i < m_count; i++) {
				cPickupItem* item = m_items[i];
				if (item->m_type == wanted && item->m_state == 0) {
					found = item;
					break;
				}
			}
		}

		roll -= weights[type];
		if (found) {
			found->VTable0x58(p_racer);
			return 1;
		}

		type++;
		if (type >= 7) {
			type = 0;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4906a0
void cWeaponsManager::FUN_004906a0(cObject* p_racer, int p_type)
{
	for (int i = 0; i < m_count; i++) {
		cPickupItem* item = m_items[i];
		if (item->m_type == p_type && item->m_state == 0) {
			item->VTable0x58(p_racer);
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4906f0
void cWeaponsManager::FUN_004906f0(float* p_out, sPickupRacer* p_racer)
{
	int i;
	// The pointer loop has two value-numbering temps more than `p_out[i]`, which puts `p_out + 12` at
	// an id that makes c2 load p_out[3] first in the += below (vc6_numbering 10).
	float* out = p_out;
	for (i = 0; i < 7; i++) {
		*out++ = 0.0f;
	}

	switch (gpRaceData->m_unk0x08) {
	case 3:
		p_out[0] = 20.0f;
		p_out[1] = 0.0f;
		p_out[4] = 30.0f;
		p_out[5] = 15.0f;
		p_out[3] = 25.0f;
		p_out[2] = 0.0f;
		p_out[6] = 10.0f;
		break;
	case 5:
		p_out[3] = 100.0f;
		p_out[0] = 0.0f;
		p_out[1] = 0.0f;
		p_out[4] = 0.0f;
		p_out[5] = 0.0f;
		p_out[2] = 0.0f;
		p_out[6] = 0.0f;
		break;
	default: {
		int place = p_racer->m_progress->m_place - 1;
		for (i = 0; i < 7; i++) {
			if (gpRaceData->m_numPlayers <= 4) {
				p_out[i] = g_unk0x5340e0[place][i];
			} else if (gpRaceData->m_numPlayers <= 6) {
				p_out[i] = g_unk0x534038[place][i];
			} else {
				p_out[i] = g_unk0x533f58[place][i];
			}
		}

		if (p_racer->m_unk0x68 == 2) {
			p_out[3] += p_out[1];
			p_out[1] = 0.0f;
		}
	}
	}
}

// FUNCTION: LEGORACERS2 0x4907f0
void cWeaponsManager::DeActivateAllWeapons()
{
	for (int i = 0; i < m_count; i++) {
		if (m_items[i]->m_state != 0) {
			m_items[i]->VTable0x60();
		}
	}
}

// Appends p_size bytes of indices at the index buffer's write cursor (same helper shape as aitrack / spline).
static inline void FUN_inline_PickupWriteIndices(cIndexBufferView* p_ib, const void* p_src, unsigned int p_size)
{
	FUN_inline_Memcpy(p_ib->m_unk0x14, p_src, p_size);
	p_ib->m_unk0x14 = (short*) ((char*) p_ib->m_unk0x14 + p_size);
}

// match-only: the three helpers below are stand-ins. The original calls the mesh's layer-list constructor
// (0x479490) out of line, which under the inliner's nested share needs 12 more inline call sites after
// `new cRenderGroup` than plain statements give (measured: 11 give the vector constructor iterator). Seven are the
// renderer accessor; which other accessors the original really had is unknown (same device as shootingstars.cpp
// and shockwave.cpp, I11).
static inline void FUN_inline_PickupBegin(cVertexBufferView* p_vb)
{
	p_vb->VTable0x4c(0);
}

static inline void FUN_inline_PickupNormal(cVertexBufferView* p_vb, Vector* p_normal)
{
	p_vb->VTable0x80(p_normal);
}

static inline void FUN_inline_PickupNext(cVertexBufferView* p_vb)
{
	p_vb->VTable0x50();
}

// FUNCTION: LEGORACERS2 0x490830
void cWeaponPickupBandRenderer::VTable0x00()
{
	m_unk0x10 = 0;
	m_unk0x18 = sVec3C(0.0f, 0.0f, 0.0f);
	sMaterialInfo material;
	m_unk0x14 = 0x1680000 / (int) (g_unk0x579140 * 5);
	m_unk0x24 = sVec3C(c_pickupPi, c_pickupPi * -2.0f, 0.0f);
	m_unk0x24 *= 1.0f / ((float) (int) g_unk0x579140 + (float) (int) g_unk0x579140);
	m_unk0x04 = 0x20;
	m_unk0x80 = sVec3C(0.0f, 0.0f, 0.0f);
	m_unk0x78 = 0xb40000;
	m_unk0xd4 = 0.0f;
	m_unk0x7c = 0x1680000 / (int) (g_unk0x579140 * 5);
	m_unk0x8c = sVec3C(-c_pickupPi, c_pickupPi + c_pickupPi, 0.0f);
	material.m_diffuse = sPickupColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_ambient = sPickupColour(0.6f, 0.6f, 0.6f, 0.0f);
	material.m_specular = sPickupColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_emissive = sPickupColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_power = 0.0f;
	material.m_unk0x44 = 0.0f;
	material.m_unk0x48 = 1;
	m_unk0x8c *= 1.0f / ((float) (int) g_unk0x579140 + (float) (int) g_unk0x579140);
	m_unk0x08 = g_renderer->FUN_004c0770(&material, 0);
	m_unk0x58 = g_renderer->GetMaterial(m_unk0x08);
	m_unk0x0c = g_renderer->LoadTexture("game data\\common\\textures\\pickup band.tga", 0, -1, 1, 1);
	m_unk0x54 = new cRenderGroup;
	int n = m_unk0x04;
	m_unk0x54->FUN_inline_SetMaterial(m_unk0x08);
	n <<= 1;
	m_unk0x54->FUN_inline_SetNumPrims(n - 2);
	m_unk0x54->FUN_inline_SetNumVertices(n);
	m_unk0x54->FUN_inline_SetVertices(FUN_inline_Renderer()->VTable0x44(0xb, n, 1, 0));
	m_unk0x54->FUN_inline_SetIndices(FUN_inline_Renderer()->VTable0x100(1, n));
	m_unk0x54->FUN_inline_GetLayers()->FUN_inline_Reset(1);
	m_unk0x54->FUN_inline_GetLayers()->FUN_inline_AddLayer(0, m_unk0x0c, 0, 3);

	cVertexBufferView* vertices = m_unk0x54->FUN_inline_GetVertices();
	if (vertices->VTable0x04(0, 0, 1, 0) == 1) {
		float angle = 0.0f;
		float v = 1.0f;
		float angleStep = (c_pickupPi + c_pickupPi) / (float) m_unk0x04;
		float vStep = -2.0f / (float) m_unk0x04;
		FUN_inline_PickupBegin(vertices);
		int i = 0;
		if (m_unk0x04 > 0) {
			do {
				float c = (float) cos(angle);
				float s = (float) sin(angle);
				Vector normal = sVec3C(-c, 0.0f, s);
				s *= 0.95f;
				float x = c * -0.95f;
				vertices->VTable0x78(&sVec3C(x, 0.15f, s));
				FUN_inline_PickupNormal(vertices, &normal);
				vertices->VTable0x90(0, (float*) &sPickupUv(0.0f, v));
				FUN_inline_PickupNext(vertices);
				vertices->VTable0x78(&sVec3C(x, -0.15f, s));
				FUN_inline_PickupNormal(vertices, &normal);
				vertices->VTable0x90(0, (float*) &sPickupUv(1.0f, v));
				FUN_inline_PickupNext(vertices);
				v = vStep + v;
				i++;
				angle = angleStep + angle;
			} while (i < m_unk0x04);
		}

		vertices->VTable0x08(1);
	}

	cIndexBufferView* indices = m_unk0x54->FUN_inline_GetIndices();
	if (indices->VTable0x04(0, 0, 1) == 1) {
		
		int bytes = n * 2;
		short* temp = (short*) cMemorySystem::GetMemorySys()->GetMemoryHigh(bytes, "Temp indices");
		short* p = temp;
		for (int j = 0; j < n; j++) {
			*p = (short) j;
			p++;
		}

		FUN_inline_PickupWriteIndices(indices, temp, n * 2);
		cMemorySystem::GetMemorySys()->Free(temp);
		indices->VTable0x08(1, 1);
	}

	FUN_inline_Renderer()->VTable0x48(m_unk0x54);
	material.m_unk0x48 = 2;
	m_unk0x70 = FUN_inline_Renderer()->FUN_004c0770(&material, 0);
	m_unk0xc0 = FUN_inline_Renderer()->GetMaterial(m_unk0x70);
	m_unk0x74 = FUN_inline_Renderer()->LoadTexture("game data\\common\\textures\\pickup shell.tga", 0, -1, 1, 1);
	MakeSphere(&m_unk0xbc, m_unk0x70, m_unk0x74, (((FUN_inline_Renderer()->m_unk0x4d0 >= 5) - 1) & 0xfffffffe) + 8, 1.34f, 2.0f);
	VTable0x04();
}

// FUNCTION: LEGORACERS2 0x490dc0
void cWeaponPickupBandRenderer::VTable0x10()
{
	if (m_unk0xbc) {
		delete m_unk0xbc;
		m_unk0xbc = 0;
	}

	g_renderer->UnloadTexture(m_unk0x74, 1);
	g_renderer->UnloadMaterial(m_unk0x70);
	g_renderer->UnloadTexture(m_unk0x0c, 1);
	g_renderer->UnloadMaterial(m_unk0x08);
	if (m_unk0x54) {
		delete m_unk0x54;
		m_unk0x54 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x490e50
int cWeaponPickupBandRenderer::VTable0x04()
{
	unsigned char buffer[4];
	m_unk0x10 += m_unk0x14;
	if (m_unk0x10 >= 0x1680000) {
		m_unk0x10 -= 0x1680000;
	}

	Vector* euler = &m_unk0x18;
	euler->m_x = m_unk0x24.m_x + euler->m_x;
	euler->m_y = m_unk0x24.m_y + euler->m_y;
	euler->m_z = m_unk0x24.m_z + euler->m_z;
	m_unk0x30.RotAnglesToMatrix(*euler);
	unsigned char* c = g_renderer->FUN_004be460(buffer, m_unk0x10 >> 16, 0x3ff, 0x3ff);
	sMaterialColourValue* colour = &m_unk0x5c;
	colour->m_r = c[2] * (1.0f / 255.0f);
	colour->m_g = c[1] * (1.0f / 255.0f);
	colour->m_b = c[0] * (1.0f / 255.0f);
	colour->m_a = c[3] * (1.0f / 255.0f);
	sMaterialColourValue* emissive = &m_unk0x58->m_emissive;
	emissive->m_r = m_unk0x5c.m_r;
	emissive->m_g = m_unk0x5c.m_g;
	emissive->m_b = m_unk0x5c.m_b;
	emissive->m_a = m_unk0x5c.m_a;
	m_unk0x78 += m_unk0x7c;
	if (m_unk0x78 >= 0x1680000) {
		m_unk0x78 -= 0x1680000;
	}

	euler = &m_unk0x80;
	euler->m_x = m_unk0x8c.m_x + euler->m_x;
	euler->m_y = m_unk0x8c.m_y + euler->m_y;
	euler->m_z = m_unk0x8c.m_z + euler->m_z;
	m_unk0x98.RotAnglesToMatrix(*euler);
	c = g_renderer->FUN_004be460(buffer, m_unk0x78 >> 16, 0x3ff, 0x3ff);
	m_unk0xc4.m_r = c[2] * (1.0f / 255.0f);
	m_unk0xc4.m_g = c[1] * (1.0f / 255.0f);
	m_unk0xc4.m_b = c[0] * (1.0f / 255.0f);
	m_unk0xc4.m_a = c[3] * (1.0f / 255.0f);
	m_unk0xd4 = (float) sin(m_unk0x80.m_y) * 0.25f + 0.75f;
	m_unk0x6c = (float) cos(m_unk0x80.m_y) * 0.25f + 0.75f;
	return 1;
}

// Colour times a scalar: the copy is scaled in place and copied out (the original's by-value colour product).
inline sMaterialColourValue FUN_inline_ScaleColour(float p_scale, sMaterialColourValue p_colour)
{
	p_colour.m_r *= p_scale;
	p_colour.m_g *= p_scale;
	p_colour.m_b *= p_scale;
	p_colour.m_a *= p_scale;
	return p_colour;
}

// FUNCTION: LEGORACERS2 0x491040
void cWeaponPickupBandRenderer::VTable0x0c(cObject* p_object)
{
	cGeneralMobile& mobile = *(cGeneralMobile*) p_object;
	float fade = mobile.m_unk0x48->m_fade;
	float f = 1.0f - fade;
	m_unk0xc0->m_emissive = FUN_inline_ScaleColour(f * m_unk0xd4, m_unk0xc4);
	g_renderer->VTable0x30(&m_unk0x98, mobile.GetPos());
	g_renderer->VTable0x4c(m_unk0xbc);
	m_unk0xc0->m_emissive = FUN_inline_ScaleColour(f * m_unk0x6c, m_unk0x5c);
	g_renderer->VTable0x30(&m_unk0x30, mobile.GetPos());
	g_renderer->VTable0x4c(m_unk0xbc);
	m_unk0x58->m_unk0x44 = fade;
	g_renderer->VTable0x4c(m_unk0x54);
}

// FUNCTION: LEGORACERS2 0x4911e0
void cWeaponsManager::RenderPickupBand(cObject* p_object)
{
	cGeneralMobile& mobile = *(cGeneralMobile*) p_object;
	int light = g_renderer->FUN_004bdf00(mobile.GetPos());
	g_renderer->m_unk0x7c->VTable0x00(4, (cRenderObject*) p_object, (cRenderGroup*) &m_fxA, light);
}


// FUNCTION: LEGORACERS2 0x491220
void cBonusPickupRenderer::VTable0x00()
{
	Vector v;
	m_angle = 0xb40000;
	v.m_x = 0.0f;
	v.m_y = 0.0f;
	v.m_z = 0.0f;
	m_rot = v;
	sMaterialInfo material;
	material.m_unk0x4c = 0;
	material.m_unk0x54 = 0;
	m_angleSpeed = 0x1680000 / (int) (g_unk0x579140 * 5);
	v.m_x = 0.0f;
	v.m_y = c_pickupPi + c_pickupPi;
	v.m_z = 3.1415927f;
	m_rotSpeed = v;
	float k = 1.0f / ((float) (int) g_unk0x579140 + (float) (int) g_unk0x579140);
	m_rotSpeed *= k;
	material.m_diffuse.m_r = 0.0f;
	material.m_diffuse.m_g = 0.0f;
	material.m_diffuse.m_b = 0.0f;
	material.m_diffuse.m_a = 0.0f;
	material.m_ambient.m_r = 0.0f;
	material.m_ambient.m_g = 0.0f;
	material.m_ambient.m_b = 0.0f;
	material.m_ambient.m_a = 0.0f;
	material.m_specular.m_r = 0.0f;
	material.m_specular.m_g = 0.0f;
	material.m_specular.m_b = 0.0f;
	material.m_specular.m_a = 0.0f;
	material.m_emissive.m_r = 0.0f;
	material.m_emissive.m_g = 0.0f;
	material.m_emissive.m_b = 0.0f;
	material.m_emissive.m_a = 0.0f;
	material.m_power = 0.0f;
	material.m_unk0x44 = 0.5f;
	material.m_unk0x48 = 2;
	m_unk0x04 = g_renderer->FUN_004c0770(&material, 0);
	m_unk0x78 = g_renderer->GetMaterial(m_unk0x04);
	m_unk0x08 = g_renderer->LoadTexture("game data\\common\\textures\\bonus game pickup.tga", 0, -1, 1, 1);
	MakeSphere(&m_unk0x74, m_unk0x04, m_unk0x08, (((g_renderer->m_unk0x4d0 >= 5) - 1) & 0xfffffffe) + 8, 1.34f, 2.5f);
	cVertexBufferView* vertices = m_unk0x74->m_unk0x0c;
	if (vertices->VTable0x04(0, 0, 0, 0) == 1) {
		vertices->VTable0x4c(0);
		int count = vertices->VTable0x30();
		if (count > 0) {
			do {
				Vector* pos = vertices->VTable0x58();
				pos->m_x = pos->m_x * 1.5f;
				pos = vertices->VTable0x58();
				pos->m_y = pos->m_y * 0.8f;
				pos = vertices->VTable0x58();
				pos->m_z = pos->m_z * 1.5f;
				vertices->VTable0x50();
				count--;
			} while (count != 0);
		}

		vertices->VTable0x08(1);
	}

	g_renderer->VTable0x48(m_unk0x74);
	VTable0x04();
}

// FUNCTION: LEGORACERS2 0x491460
void cBonusPickupRenderer::VTable0x10()
{
	if (m_unk0x74) {
		delete m_unk0x74;
		m_unk0x74 = 0;
	}

	g_renderer->UnloadTexture(m_unk0x08, 1);
	g_renderer->UnloadMaterial(m_unk0x04);
}

// FUNCTION: LEGORACERS2 0x4914b0
int cBonusPickupRenderer::VTable0x04()
{
	unsigned char buffer[4];
	m_angle += m_angleSpeed;
	if (m_angle >= 0x1680000) {
		m_angle -= 0x1680000;
	}

	int other = m_angle + 0xb40000;
	if (other >= 0x1680000) {
		other -= 0x1680000;
	}

	Vector* rot = &m_rot;
	rot->m_x = m_rotSpeed.m_x + rot->m_x;
	float sy = m_rotSpeed.m_y;
	rot->m_y = sy + rot->m_y;
	rot->m_z = m_rotSpeed.m_z + rot->m_z;
	m_matrixA.RotAnglesToMatrix(*rot);
	Vector flipped;
	float x = rot->m_x;
	flipped.m_x = x;
	flipped.m_y = -m_rot.m_y;
	float z = m_rot.m_z;
	flipped.m_z = z;
	m_matrixB.RotAnglesToMatrix(flipped);
	unsigned char* c = g_renderer->FUN_004be460(buffer, m_angle >> 16, 0x3ff, 0x3ff);
	m_colourA[0] = c[2] * (1.0f / 255.0f);
	m_colourA[1] = c[1] * (1.0f / 255.0f);
	m_colourA[2] = c[0] * (1.0f / 255.0f);
	m_colourA[3] = c[3] * (1.0f / 255.0f);
	c = g_renderer->FUN_004be460(buffer, other >> 16, 0x3ff, 0x3ff);
	m_colourB[0] = c[2] * (1.0f / 255.0f);
	m_colourB[1] = c[1] * (1.0f / 255.0f);
	m_colourB[2] = c[0] * (1.0f / 255.0f);
	m_colourB[3] = c[3] * (1.0f / 255.0f);
	return 1;
}

// A material colour with the scaling operator the fade code uses.
struct sPickupFxColour : public sMaterialColourValue {
	sPickupFxColour& operator*=(float p_s)
	{
		m_r *= p_s;
		m_g *= p_s;
		m_b *= p_s;
		m_a *= p_s;
		return *this;
	}
};

// FUNCTION: LEGORACERS2 0x491650
void cBonusPickupRenderer::VTable0x0c(cObject* p_object)
{
	float fade = ((cGeneralMobile*) p_object)->m_unk0x48->m_fade;
	float f = 1.0f - fade;
	sPickupFxColour colour = *(sPickupFxColour*) m_colourA;
	colour *= f;
	*(sPickupFxColour*) &m_unk0x78->m_emissive = colour;
	cMobilePhysics& body = *(cMobilePhysics*) ((char*) p_object + 0x58);
	g_renderer->VTable0x30(&m_matrixA, body.GetPos());
	g_renderer->VTable0x4c(m_unk0x74);
	colour = *(sPickupFxColour*) m_colourB;
	colour *= f;
	*(sPickupFxColour*) &m_unk0x78->m_emissive = colour;
	g_renderer->VTable0x30(&m_matrixB, body.GetPos());
	g_renderer->VTable0x4c(m_unk0x74);
}

// FUNCTION: LEGORACERS2 0x4917c0
void cWeaponsManager::RenderBonusPickup(cObject* p_object)
{
	cGeneralMobile& mobile = *(cGeneralMobile*) p_object;
	int light = g_renderer->FUN_004bdf00(mobile.GetPos());
	g_renderer->m_unk0x7c->VTable0x00(4, (cRenderObject*) p_object, (cRenderGroup*) &m_fxB, light);
}
