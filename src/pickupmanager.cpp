#include "speedconv.h"
#include "gamestatics.h"
#include "pickupmanager.h"

#include "checkpoint.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "pickup.h"

// -2.0f: a pooled literal the original placed in corkscrew.cpp (0x533728), named there.
extern const float g_unk0x533728;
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
#include "descinit.h"
#include <math.h>
#include <string.h>
#include "bgra.h"
#include "eventnames.h"
#include "random.h"
#include "terrain.h"
#include "memmanager.h"


// Static initialisers: 0x48fd40 (2 pi, from maths.h), 0x48fd60 (NoName), 0x48fd80 / 0x48fdb0
// (float globals). The jmp thunks in front of them are compiler generated.

// Unit-local constants (.rdata). 0x533f4c / 0x533f50 hold speedconv.h's 2.2374 and 3.6, which this unit's
// remaining functions do not need.

// Pickup type weights (percent) per race position (row) and type (column), for 7 or more racers,
// 5 - 6 racers and fewer.
// GLOBAL: LEGORACERS2 0x533f58
const float gWeaponPercentages[8][7] = {{0.0f, 0.0f, 20.0f, 7.0f, 45.0f, 5.0f, 23.0f},
								   {0.0f, 0.0f, 20.0f, 10.0f, 40.0f, 5.0f, 25.0f},
								   {18.0f, 6.0f, 11.0f, 11.0f, 26.0f, 22.0f, 6.0f},
								   {17.0f, 11.0f, 11.0f, 11.0f, 22.0f, 17.0f, 11.0f},
								   {10.0f, 15.0f, 15.0f, 15.0f, 20.0f, 15.0f, 10.0f},
								   {5.0f, 18.0f, 18.0f, 15.0f, 15.0f, 15.0f, 14.0f},
								   {4.0f, 22.0f, 22.0f, 17.0f, 13.0f, 9.0f, 13.0f},
								   {0.0f, 27.0f, 24.0f, 18.0f, 13.0f, 5.0f, 13.0f}};

// GLOBAL: LEGORACERS2 0x534038
const float gWeaponPercentagesSixRacers[6][7] = {{0.0f, 0.0f, 20.0f, 7.0f, 45.0f, 5.0f, 23.0f},
								   {0.0f, 0.0f, 20.0f, 10.0f, 40.0f, 5.0f, 25.0f},
								   {18.0f, 6.0f, 11.0f, 11.0f, 26.0f, 22.0f, 6.0f},
								   {10.0f, 15.0f, 15.0f, 15.0f, 20.0f, 15.0f, 10.0f},
								   {5.0f, 18.0f, 18.0f, 15.0f, 15.0f, 15.0f, 14.0f},
								   {0.0f, 27.0f, 24.0f, 18.0f, 13.0f, 5.0f, 13.0f}};

// GLOBAL: LEGORACERS2 0x5340e0
const float gWeaponPercentagesFourRacers[4][7] = {{0.0f, 0.0f, 20.0f, 7.0f, 45.0f, 5.0f, 23.0f},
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

// FUNCTION: LEGORACERS2 0x48fdd0
cWeaponsManager::cWeaponsManager(sObjectDesc* p_desc) : cObject(7, p_desc, 0), m_count(0), m_pairCount(0), m_unk0x394(0)
{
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
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		m_fxA.Initialise();
		m_fxB.Initialise();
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
	DestroyAllWeaponsForThisGame();
	m_fxB.Shutdown();
	m_fxA.Shutdown();
}

// FUNCTION: LEGORACERS2 0x48ff80
int cWeaponsManager::UpdateObject(float p_time)
{
	m_fxA.Update();
	m_fxB.Update();
	return 1;
}

// FUNCTION: LEGORACERS2 0x48ffb0
void cWeaponsManager::ProcessMessage(String24& p_name, void* p_data)
{
	String24* name = (String24*) &p_name;
	int* data = (int*) p_data;
	if (name->FUN_inline_Equals(&LRMSG_PlayerWantsWeapon)) {
		if (GiveRacerAWeapon((cObject*) data[0]) == 1 && data[1]) {
			((cWeaponPickup*) data[1])->PlayPickupSound();
			((cWeaponPickup*) data[1])->SetStatus(3);

		}
	} else if (name->FUN_inline_Equals(&LRMSG_PlayerDemandsWeapon)) {
		RacerDemandsAWeapon((cObject*) data[0], data[1]);
	} else if (name->FUN_inline_Equals(&LRMSG_PlayerFiresWeapon)) {
		cLegoWeapon* item = DoesRacerHaveAWeapon((cObject*) p_data);
		if (item) {
			if (item->m_state == 2) {
				item->SelectWeapon();
			} else if (item->m_state == 3) {
				item->UseWeapon();
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4900a0
void cWeaponsManager::RegisterPickup(cWeaponPickup* p_a)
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

	WeaponInstantAllocator(p_racer, p_type);
	return 1;
}

// FUNCTION: LEGORACERS2 0x490130
cLegoWeapon* cWeaponsManager::DoesRacerHaveAWeapon(cObject* p_racer)
{
	int count = m_pairCount;
	int i = 0;
	if (i < count) {
		cObject** owner = &m_pairs[0].m_owner;
		do {
			cLegoWeapon* item = ((cLegoWeapon**) owner)[-1];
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
void cWeaponsManager::WeaponIsActive(cLegoWeapon* p_item, cObject* p_racer)
{
	m_pairs[m_pairCount].m_owner = p_racer;
	m_pairs[m_pairCount].m_item = p_item;
	m_pairCount++;
}

// FUNCTION: LEGORACERS2 0x4901b0
void cWeaponsManager::WeaponIsInactive(cLegoWeapon* p_item, cLegoRacer* p_unused)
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
void cWeaponsManager::WeaponIsStolen(cLegoWeapon* p_item, cLegoRacer* p_unused)
{
	for (int i = 0; i < m_pairCount; i++) {
		if (m_pairs[i].m_item == p_item) {
			m_pairs[i].m_owner = 0;
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x490250
void cWeaponsManager::GiveRacerStolenWeapon(cLegoWeapon* p_item, cObject* p_racer)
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
extern sInitGeneralMobile g_unk0x573fb0;
extern sWeaponDescInit g_unk0x573580;
extern sInitGeneralMobile g_unk0x576490;
extern sWeaponDescInit g_unk0x5740a8;

// FUNCTION: LEGORACERS2 0x490290
void cWeaponsManager::CreateAllWeaponsForThisGame()
{
	int i;
	cObject* object;
	for (i = 2; i != 0; i--) {
		object = new cWeaponNemesis((sGeneralMobileDesc*) &g_unk0x572fc0);
		object->m_flags.NoAutoDelete = 1;
		m_items[m_count] = (cLegoWeapon*) object;
		m_count++;
	}

	for (i = 2; i != 0; i--) {
		object = new cWeaponShockwave((sGeneralMobileDesc*) &g_unk0x572fc0);
		object->m_flags.NoAutoDelete = 1;
		m_items[m_count] = (cLegoWeapon*) object;
		m_count++;
	}

	for (i = 4; i != 0; i--) {
		object = new cWeaponThunderBall((sGeneralMobileDesc*) &g_unk0x572fc0);
		object->m_flags.NoAutoDelete = 1;
		m_items[m_count] = (cLegoWeapon*) object;
		m_count++;
	}

	const char* suffixes[2] = {"1", "2"};
	const char** suffix = suffixes;
	int n = 2;
	do {
		strcpy((char*) &g_unk0x573fb0.m_head.m_name, "CorkScrew");
		strcat((char*) &g_unk0x573fb0.m_head.m_name, *suffix);
		object = new cWeaponCorkScrew((sGeneralMobileDesc*) &g_unk0x573fb0);
		object->m_flags.NoAutoDelete = 1;
		m_items[m_count] = (cLegoWeapon*) object;
		n--;
		m_count++;
		suffix++;
	} while (n != 0);

	for (i = 8; i != 0; i--) {
		object = new cWeaponSlizer((sGeneralMobileDesc*) &g_unk0x576490);
		object->m_flags.NoAutoDelete = 1;
		m_items[m_count] = (cLegoWeapon*) object;
		m_count++;
	}

	for (i = 4; i != 0; i--) {
		object = new cWeaponBloodhound((sGeneralMobileDesc*) &g_unk0x573580);
		object->m_flags.NoAutoDelete = 1;
		m_items[m_count] = (cLegoWeapon*) object;
		m_count++;
	}

	for (i = 4; i != 0; i--) {
		object = new cWeaponStealth((sGeneralMobileDesc*) &g_unk0x572fc0);
		object->m_flags.NoAutoDelete = 1;
		m_items[m_count] = (cLegoWeapon*) object;
		m_count++;
	}

	for (i = 8; i != 0; i--) {
		object = new cWeaponOilslick((sGeneralMobileDesc*) &g_unk0x572fc0);
		object->m_flags.NoAutoDelete = 1;
		m_items[m_count] = (cLegoWeapon*) object;
		m_count++;
	}

	for (i = 8; i != 0; i--) {
		object = new cWeaponIcespikes((sGeneralMobileDesc*) &g_unk0x5740a8);
		object->m_flags.NoAutoDelete = 1;
		m_items[m_count] = (cLegoWeapon*) object;
		m_count++;
	}
}

// FUNCTION: LEGORACERS2 0x490570
void cWeaponsManager::DestroyAllWeaponsForThisGame()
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
	sLegoWeaponProbSpread weights;
	cLegoWeapon* found;
	FindProbabilitySpread(weights, (cLegoRacer*) p_racer);
	cRandom* random = cRandom::GetRandomWrapper();
	float roll;
	if (random->m_unk0x48 == 0) {
		roll = 0.0f;
	} else {
		cRandomFloat* generator = &random->m_float0;
		generator->m_seed = generator->m_mul * generator->m_seed + generator->m_add;
		union {
			unsigned int u;
			float f;
		} v;
		v.u = (generator->m_mask & generator->m_seed) | *(unsigned int*) &generator->m_scale;
		roll = (v.f - 1.0f) * 100.0f;
	}

	int type = 0;
	found = 0;
	for (int tries = 0; tries <= 20; tries++) {
		if (roll < weights.m_prob[type] && weights.m_prob[type] != 0.0f) {
			int wanted = type + 1;
			for (int i = 0; i < m_count; i++) {
				cLegoWeapon* item = m_items[i];
				if (item->m_unk0x180 == wanted && item->m_state == 0) {
					found = item;
					break;
				}
			}
		}

		roll -= weights.m_prob[type];
		if (found) {
			found->ActivateWeapon((cLegoRacer*) p_racer);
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
void cWeaponsManager::WeaponInstantAllocator(cObject* p_racer, int p_type)
{
	for (int i = 0; i < m_count; i++) {
		cLegoWeapon* item = m_items[i];
		if (item->m_unk0x180 == p_type && item->m_state == 0) {
			item->ActivateWeapon((cLegoRacer*) p_racer);
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4906f0
void cWeaponsManager::FindProbabilitySpread(sLegoWeaponProbSpread& p_out, cLegoRacer* p_racer)
{
	int i;
	// The pointer loop has two value-numbering temps more than `p_out.m_prob[i]`, which puts `p_out + 12` at
	// an id that makes c2 load p_out.m_prob[3] first in the += below (vc6_numbering 10).
	float* out = p_out.m_prob;
	for (i = 0; i < 7; i++) {
		*out++ = 0.0f;
	}

	switch (gpRaceData->m_raceType) {
	case tRaceTypeBattle:
		p_out.m_prob[0] = 20.0f;
		p_out.m_prob[1] = 0.0f;
		p_out.m_prob[4] = 30.0f;
		p_out.m_prob[5] = 15.0f;
		p_out.m_prob[3] = 25.0f;
		p_out.m_prob[2] = 0.0f;
		p_out.m_prob[6] = 10.0f;
		break;
	case tRaceTypeTimeAttack:
		p_out.m_prob[3] = 100.0f;
		p_out.m_prob[0] = 0.0f;
		p_out.m_prob[1] = 0.0f;
		p_out.m_prob[4] = 0.0f;
		p_out.m_prob[5] = 0.0f;
		p_out.m_prob[2] = 0.0f;
		p_out.m_prob[6] = 0.0f;
		break;
	default: {
		int place = ((sPickupRacer*) p_racer)->m_progress->GetRacePosition() - 1;
		for (i = 0; i < 7; i++) {
			if (gpRaceData->m_numPlayers <= 4) {
				p_out.m_prob[i] = gWeaponPercentagesFourRacers[place][i];
			} else if (gpRaceData->m_numPlayers <= 6) {
				p_out.m_prob[i] = gWeaponPercentagesSixRacers[place][i];
			} else {
				p_out.m_prob[i] = gWeaponPercentages[place][i];
			}
		}

		if (((sPickupRacer*) p_racer)->m_unk0x68 == 2) {
			p_out.m_prob[3] += p_out.m_prob[1];
			p_out.m_prob[1] = 0.0f;
		}
	}
	}
}

// FUNCTION: LEGORACERS2 0x4907f0
void cWeaponsManager::DeActivateAllWeapons()
{
	for (int i = 0; i < m_count; i++) {
		if (m_items[i]->m_state != 0) {
			m_items[i]->DeactivateWeapon();
		}
	}
}

// Appends p_count 16-bit indices at the index buffer's write cursor.
static inline void FUN_inline_PickupWriteIndices(cPrimitiveBuffer* p_ib, const void* p_src, int p_count)
{
	FUN_inline_Memcpy(p_ib->m_currentIndices, p_src, p_count * 2);
	p_ib->m_currentIndices += p_count;
}

// match-only: the three helpers below are stand-ins. The original calls the mesh's layer-list constructor
// (0x479490) out of line, which under the inliner's nested share needs 12 more inline call sites after
// `new cRenderGroup` than plain statements give (measured: 11 give the vector constructor iterator). Seven are the
// renderer accessor; which other accessors the original really had is unknown (same device as shootingstars.cpp
// and shockwave.cpp, I11).

// FUNCTION: LEGORACERS2 0x490830
void cWeaponPickupBandRenderer::Initialise()
{
	m_unk0x10 = 0;
	m_unk0x18 = Vector(0.0f, 0.0f, 0.0f);
	sMaterialInfo material;
	m_unk0x14 = 0x1680000 / (int) (cAtomPhysics::PhysicsFPS * 5);
	m_unk0x24 = Vector(g_pi, g_unk0x533728 * g_pi, 0.0f);
	m_unk0x24 *= 1.0f / ((float) (int) cAtomPhysics::PhysicsFPS + (float) (int) cAtomPhysics::PhysicsFPS);
	m_unk0x04 = 0x20;
	m_unk0x80 = Vector(0.0f, 0.0f, 0.0f);
	m_unk0x78 = 0xb40000;
	m_unk0xd4 = 0.0f;
	m_unk0x7c = 0x1680000 / (int) (cAtomPhysics::PhysicsFPS * 5);
	m_unk0x8c = Vector(-g_pi, g_pi + g_pi, 0.0f);
	m_unk0x8c *= 1.0f / ((float) (int) cAtomPhysics::PhysicsFPS + (float) (int) cAtomPhysics::PhysicsFPS);
	material.m_diffuse = sPickupColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_ambient = sPickupColour(0.6f, 0.6f, 0.6f, 0.0f);
	material.m_specular = sPickupColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_emissive = sPickupColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_power = 0.0f;
	material.m_transparency = 0.0f;
	material.m_transparencyType = tAdditiveAlpha;
	m_unk0x08 = gpRenderer->LoadMaterial(material, 0);
	m_unk0x58 = gpRenderer->GetMaterial(m_unk0x08);
	m_unk0x0c = gpRenderer->LoadTexture("game data\\common\\textures\\pickup band.tga", 0, -1, 1, 1);
	m_unk0x54 = new cRenderGroup;
	int n = m_unk0x04;
	m_unk0x54->FUN_inline_SetMaterial(m_unk0x08);
	n <<= 1;
	m_unk0x54->FUN_inline_SetNumPrims(n - 2);
	m_unk0x54->FUN_inline_SetNumVertices(n);
	m_unk0x54->FUN_inline_SetVertices(cRenderer::Instance()->CreateVertexBuffer(0xb, n, 1, 0));
	m_unk0x54->FUN_inline_SetIndices(cRenderer::Instance()->CreatePrimitiveBuffer(tTriangleStripPrimitive, n));
	m_unk0x54->FUN_inline_GetLayers()->FUN_inline_Reset(1);
	m_unk0x54->FUN_inline_GetLayers()->FUN_inline_AddLayer(0, m_unk0x0c, 0, 3);

	cVertexBuffer* vertices = m_unk0x54->FUN_inline_GetVertices();
	if (vertices->Open(0, 0, 1, 0) == 1) {
		float angle = 0.0f;
		float v = 1.0f;
		float angleStep = (g_pi + g_pi) / (float) m_unk0x04;
		float vStep = g_unk0x533728 / (float) m_unk0x04;
		vertices->SetVertex(0);
		int i = 0;
		if (m_unk0x04 > 0) {
			do {
				float c = (float) cos(angle);
				Vector normal;
				normal = Vector(-c, 0.0f, (float) sin(angle));
				vertices->SetVector(Vector(c * -0.95f, 0.15f, (float) sin(angle) * 0.95f));
				vertices->SetNormal(normal);
				vertices->SetTextureCoord(0, (float*) &sPickupUv(0.0f, v));
				vertices->SetNextVertex();
				vertices->SetVector(Vector(c * -0.95f, -0.15f, (float) sin(angle) * 0.95f));
				vertices->SetNormal(normal);
				vertices->SetTextureCoord(0, (float*) &sPickupUv(1.0f, v));
				vertices->SetNextVertex();
				v = vStep + v;
				angle = angleStep + angle;
				i++;
			} while (i < m_unk0x04);
		}

		vertices->Close(1);
	}

	cPrimitiveBuffer* indices = m_unk0x54->FUN_inline_GetIndices();
	if (indices->Open(0, 0, 1) == 1) {
		
		unsigned short* temp = (unsigned short*) cMemorySystem::GetMemorySys()->GetMemoryHigh(n * 2, "Temp indices");
		unsigned short* p = temp;
		for (int j = 0; j < n; j++) {
			*p = (short) j;
			p++;
		}

		FUN_inline_PickupWriteIndices(indices, temp, n);
		cMemorySystem::GetMemorySys()->FreeMemory(temp);
		indices->Close(1, 1);
	}

	cRenderer::Instance()->FinaliseRenderGroup(*m_unk0x54);
	material.m_transparencyType = tAdditiveColour;
	m_unk0x70 = cRenderer::Instance()->LoadMaterial(material, 0);
	m_unk0xc0 = cRenderer::Instance()->GetMaterial(m_unk0x70);
	m_unk0x74 = cRenderer::Instance()->LoadTexture("game data\\common\\textures\\pickup shell.tga", 0, -1, 1, 1);
	cRenderer::Instance()->MakeSphere(m_unk0xbc, m_unk0x70, m_unk0x74, (((cRenderer::Instance()->m_detailLevel >= 5) - 1) & 0xfffffffe) + 8, 1.34f, 2.0f);
	Update();
}

// FUNCTION: LEGORACERS2 0x490dc0
void cWeaponPickupBandRenderer::Shutdown()
{
	if (m_unk0xbc) {
		delete m_unk0xbc;
		m_unk0xbc = 0;
	}

	gpRenderer->UnloadTexture(m_unk0x74, 1);
	gpRenderer->UnloadMaterial(m_unk0x70);
	gpRenderer->UnloadTexture(m_unk0x0c, 1);
	gpRenderer->UnloadMaterial(m_unk0x08);
	if (m_unk0x54) {
		delete m_unk0x54;
		m_unk0x54 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x490e50
int cWeaponPickupBandRenderer::Update()
{
	m_unk0x10 += m_unk0x14;
	if (m_unk0x10 >= 0x1680000) {
		m_unk0x10 -= 0x1680000;
	}

	Vector* euler = &m_unk0x18;
	euler->m_x = m_unk0x24.m_x + euler->m_x;
	euler->m_y = m_unk0x24.m_y + euler->m_y;
	euler->m_z = m_unk0x24.m_z + euler->m_z;
	m_unk0x30.RotAnglesToMatrix(*euler);
	SetBGRA(m_unk0x5c, gpRenderer->ConvertHSVToBGR(m_unk0x10 >> 16, 0x3ff, 0x3ff));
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
	SetBGRA(m_unk0xc4, gpRenderer->ConvertHSVToBGR(m_unk0x78 >> 16, 0x3ff, 0x3ff));
	m_unk0xd4 = sinf(m_unk0x80.m_y) * 0.25f + 0.75f;
	m_unk0x6c = cosf(m_unk0x80.m_y) * 0.25f + 0.75f;
	return 1;
}

// Colour times a scalar: the copy is scaled in place and copied out (the original's by-value colour product).
// FUNCTION: LEGORACERS2 0x491040
void cWeaponPickupBandRenderer::RenderDirectly(void* p_object)
{
	cGeneralMobile& mobile = *(cGeneralMobile*) p_object;
	float fade = mobile.m_pRenderObject->m_fade;
	float intensity = 1.0f - fade;
	sMaterialColourValue colour = m_unk0xc4;
	colour *= intensity * m_unk0xd4;
	m_unk0xc0->m_emissive = colour;
	gpRenderer->SetWorldMatrix(&m_unk0x98, mobile.GetPos());
	gpRenderer->ProcessAndRenderGeometry(*m_unk0xbc);
	colour = m_unk0x5c;
	colour *= intensity * m_unk0x6c;
	m_unk0xc0->m_emissive = colour;
	gpRenderer->SetWorldMatrix(&m_unk0x30, mobile.GetPos());
	gpRenderer->ProcessAndRenderGeometry(*m_unk0xbc);
	m_unk0x58->m_transparency = fade;
	gpRenderer->ProcessAndRenderGeometry(*m_unk0x54);
}

// FUNCTION: LEGORACERS2 0x4911e0
void cWeaponsManager::RenderPickupBand(cObject* p_object)
{
	cGeneralMobile& mobile = *(cGeneralMobile*) p_object;
	int light = gpRenderer->GetZOrder(mobile.GetPos());
	gpRenderer->m_caches[0]->Add(tEffectRenderer, p_object, &m_fxA, light);
}


// FUNCTION: LEGORACERS2 0x491220
void cBonusPickupRenderer::Initialise()
{
	sMaterialInfo material;
	m_angle = 0xb40000;
	m_rot = Vector(0.0f, 0.0f, 0.0f);
	m_angleSpeed = 0x1680000 / (int) (cAtomPhysics::PhysicsFPS * 5);
	m_rotSpeed = Vector(0.0f, g_pi + g_pi, g_pi);
	m_rotSpeed *= 1.0f / ((float) (int) cAtomPhysics::PhysicsFPS + (float) (int) cAtomPhysics::PhysicsFPS);
	material.m_diffuse = sPickupColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_ambient = sPickupColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_specular = sPickupColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_emissive = sPickupColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_power = 0.0f;
	material.m_transparency = 0.5f;
	material.m_transparencyType = tAdditiveColour;
	m_unk0x04 = gpRenderer->LoadMaterial(material, 0);
	m_unk0x78 = gpRenderer->GetMaterial(m_unk0x04);
	m_unk0x08 = gpRenderer->LoadTexture("game data\\common\\textures\\bonus game pickup.tga", 0, -1, 1, 1);
	gpRenderer->MakeSphere(m_unk0x74, m_unk0x04, m_unk0x08, gpRenderer->m_detailLevel < 5 ? 6 : 8, 1.34f, 2.5f);
	cVertexBuffer* vertices = m_unk0x74->m_pVertexBuffer;
	if (vertices->Open(0, 0, 0, 0) == 1) {
		vertices->SetVertex(0);
		int count = vertices->GetNumVertices();
		for (int i = 0; i < count; i++) {
			vertices->GetVector()->m_x *= 1.5f;
			vertices->GetVector()->m_y *= 0.8f;
			vertices->GetVector()->m_z *= 1.5f;
			vertices->SetNextVertex();
		}

		vertices->Close(1);
	}

	gpRenderer->FinaliseRenderGroup(*m_unk0x74);
	Update();
}

// FUNCTION: LEGORACERS2 0x491460
void cBonusPickupRenderer::Shutdown()
{
	if (m_unk0x74) {
		delete m_unk0x74;
		m_unk0x74 = 0;
	}

	gpRenderer->UnloadTexture(m_unk0x08, 1);
	gpRenderer->UnloadMaterial(m_unk0x04);
}

// FUNCTION: LEGORACERS2 0x4914b0
int cBonusPickupRenderer::Update()
{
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
	SetBGRA(m_colourA, gpRenderer->ConvertHSVToBGR(m_angle >> 16, 0x3ff, 0x3ff));
	SetBGRA(m_colourB, gpRenderer->ConvertHSVToBGR(other >> 16, 0x3ff, 0x3ff));
	return 1;
}

// A material colour with the scaling operator the fade code uses.

// FUNCTION: LEGORACERS2 0x491650
void cBonusPickupRenderer::RenderDirectly(void* p_object)
{
	float fade = ((cGeneralMobile*) p_object)->m_pRenderObject->m_fade;
	float intensity = 1.0f - fade;
	sMaterialColourValue colour = *(sMaterialColourValue*) &m_colourA;
	colour *= intensity;
	*(sMaterialColourValue*) &m_unk0x78->m_emissive = colour;
	cMobilePhysics& body = *(cMobilePhysics*) ((char*) p_object + 0x58);
	gpRenderer->SetWorldMatrix(&m_matrixA, body.GetPos());
	gpRenderer->ProcessAndRenderGeometry(*m_unk0x74);
	colour = *(sMaterialColourValue*) &m_colourB;
	colour *= intensity;
	*(sMaterialColourValue*) &m_unk0x78->m_emissive = colour;
	gpRenderer->SetWorldMatrix(&m_matrixB, body.GetPos());
	gpRenderer->ProcessAndRenderGeometry(*m_unk0x74);
}

// FUNCTION: LEGORACERS2 0x4917c0
void cWeaponsManager::RenderBonusPickup(cObject* p_object)
{
	cGeneralMobile& mobile = *(cGeneralMobile*) p_object;
	int light = gpRenderer->GetZOrder(mobile.GetPos());
	gpRenderer->m_caches[0]->Add(tEffectRenderer, p_object, &m_fxB, light);
}
