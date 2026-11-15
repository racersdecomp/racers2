#include "pickupmanager.h"

#include "checkpoint.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "pickup.h"
#include "weaponpickup.h"
inline void cPickupItem::FUN_004814f0() { ((cPickup*) this)->FUN_004814f0(); }
inline void cPickupWeaponUser::FUN_004896e0(int p_a) { ((cWeaponPickup*) this)->FUN_004896e0(p_a); }
inline void cPickupWeaponUser::FUN_00489850() { ((cWeaponPickup*) this)->FUN_00489850(); }

// Static initialisers: 0x48fd40 (2 pi, from maths.h), 0x48fd60 (g_noname2), 0x48fd80 / 0x48fdb0
// (float globals). The jmp thunks in front of them are compiler generated.

// Unit-local constants (.rdata). 0x533f4c / 0x533f50 hold 2.2374 and 3.6, which this unit's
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

// GLOBAL: LEGORACERS2 0x548f58
const float c_unk0x548f58 = 0.5f;

// GLOBAL: LEGORACERS2 0x576f38
sName24 g_noname2("noname");

// GLOBAL: LEGORACERS2 0x576f28
float g_unk0x576f28 = 1.0f / c_unk0x548f58;

// GLOBAL: LEGORACERS2 0x576f2c
float g_unk0x576f2c = 1.0f / c_unk0x533f54;

// FUNCTION: LEGORACERS2 0x48fdd0
cPickupManager::cPickupManager(sObjectDesc* p_desc) : cObject(7, p_desc, 0), m_count(0), m_pairCount(0), m_unk0x394(0)
{
}

// FUNCTION: LEGORACERS2 0x48fe60
int cPickupManager::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x48fe90
cPickupManager::~cPickupManager()
{
}

// FUNCTION: LEGORACERS2 0x48fea0
void cPickupManager::FUN_004a2f10()
{
	int i;
	if (!(m_flags & 0x800000)) {
		m_fxA.VTable0x00();
		m_fxB.VTable0x00();
		m_count = 0;
		FUN_00490290();
	}

	cObject::FUN_004a2f10();
	m_unk0x394 = 0;
	m_pairCount = 0;
	for (i = 0; i < m_count; i++) {
		m_items[i]->FUN_004a2f10();
	}

	for (i = 0; i < 16; i++) {
		m_pairs[i].m_owner = 0;
		m_pairs[i].m_item = 0;
	}
}

// FUNCTION: LEGORACERS2 0x48ff30
void cPickupManager::FUN_004a2fe0()
{
	for (int i = m_count - 1; i >= 0; i--) {
		m_items[i]->FUN_004a2fe0();
	}

	cObject::FUN_004a2fe0();
	FUN_00490570();
	m_fxB.VTable0x10();
	m_fxA.VTable0x10();
}

// FUNCTION: LEGORACERS2 0x48ff80
int cPickupManager::VTable0x18(float p_time)
{
	m_fxA.VTable0x04();
	m_fxB.VTable0x04();
	return 1;
}

// FUNCTION: LEGORACERS2 0x48ffb0
void cPickupManager::VTable0x3c(int p_name, int p_data)
{
	sName24* name = (sName24*) p_name;
	int* data = (int*) p_data;
	if (name->FUN_inline_Equals(&g_playerWantsWeapon)) {
		if (FUN_004900d0((cObject*) data[0]) == 1 && data[1]) {
			((cPickupWeaponUser*) data[1])->FUN_00489850();
			((cPickupWeaponUser*) data[1])->FUN_004896e0(3);
		}
	} else if (name->FUN_inline_Equals(&g_playerDemandsWeapon)) {
		FUN_00490100((cObject*) data[0], data[1]);
	} else if (name->FUN_inline_Equals(&g_playerFiresWeapon)) {
		cPickupItem* item = FUN_00490130((cObject*) p_data);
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
void cPickupManager::FUN_004900a0(int p_a)
{
	if (m_unk0x394 < 0x40) {
		m_unk0x398[m_unk0x394] = p_a;
		m_unk0x394++;
	}
}

// FUNCTION: LEGORACERS2 0x4900d0
int cPickupManager::FUN_004900d0(cObject* p_racer)
{
	if (FUN_00490130(p_racer)) {
		return 0;
	}

	return FUN_004905a0(p_racer) == 1;
}

// FUNCTION: LEGORACERS2 0x490100
int cPickupManager::FUN_00490100(cObject* p_racer, int p_type)
{
	if (FUN_00490130(p_racer)) {
		return 0;
	}

	FUN_004906a0(p_racer, p_type);
	return 1;
}

// FUNCTION: LEGORACERS2 0x490130
cPickupItem* cPickupManager::FUN_00490130(cObject* p_racer)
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
void cPickupManager::FUN_00490170(cPickupItem* p_item, cObject* p_racer)
{
	m_pairs[m_pairCount].m_owner = p_racer;
	m_pairs[m_pairCount].m_item = p_item;
	m_pairCount++;
}

// FUNCTION: LEGORACERS2 0x4901b0
void cPickupManager::FUN_004901b0(cPickupItem* p_item, int p_unused)
{
	int count = m_pairCount;
	int i = 0;
	sPickupPair* pair = m_pairs;
	for (; i < count; i++, pair++) {
		if (pair->m_item == p_item) {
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
void cPickupManager::FUN_00490210(cPickupItem* p_item, int p_unused)
{
	for (int i = 0; i < m_pairCount; i++) {
		if (m_pairs[i].m_item == p_item) {
			m_pairs[i].m_owner = 0;
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x490250
void cPickupManager::FUN_00490250(cPickupItem* p_item, cObject* p_racer)
{
	for (int i = 0; i < m_pairCount; i++) {
		if (m_pairs[i].m_item == p_item) {
			m_pairs[i].m_owner = p_racer;
			return;
		}
	}
}

// 0x490290 (736 bytes) creates the pickups.
// STUB: LEGORACERS2 0x490290
void cPickupManager::FUN_00490290()
{
}

// FUNCTION: LEGORACERS2 0x490570
void cPickupManager::FUN_00490570()
{
	for (int i = m_count - 1; i >= 0; i--) {
		if (m_items[i]) {
			delete m_items[i];
		}
	}
}

// FUNCTION: LEGORACERS2 0x4905a0
int cPickupManager::FUN_004905a0(cObject* p_racer)
{
	float weights[7];
	cPickupItem* found;
	FUN_004906f0(weights, (sPickupRacer*) p_racer);
	cRandom* random = FUN_004b99b0();
	float roll;
	if (random->m_unk0x48 == 0) {
		roll = 0.0f;
	} else {
		cRandomFloat* r = &random->m_float0;
		r->m_seed = r->m_add + r->m_seed * r->m_mul;
		union {
			unsigned int u;
			float f;
		} v;
		v.u = (r->m_mask & r->m_seed) | *(unsigned int*) &r->m_scale;
		roll = (v.f - 1.0f) * 100.0f;
	}

	int type = 0;
	found = 0;
	int tries = 0;
	do {
		if (roll < weights[type] && weights[type] != 0.0f) {
			for (int i = 0; i < m_count; i++) {
				cPickupItem* item = m_items[i];
				if (item->m_type == type + 1 && item->m_state == 0) {
					found = item;
					break;
				}
			}
		}

		roll -= weights[type];
		if (found) {
			goto hit;
		}

		type++;
		if (type >= 7) {
			type = 0;
		}

		tries++;
	} while (tries <= 20);

	return 0;

hit:
	found->VTable0x58(p_racer);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4906a0
void cPickupManager::FUN_004906a0(cObject* p_racer, int p_type)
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
void cPickupManager::FUN_004906f0(float* p_out, sPickupRacer* p_racer)
{
	int i;
	for (i = 0; i < 7; i++) {
		p_out[i] = 0.0f;
	}

	switch (g_unk0x53e3c0->m_unk0x08) {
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
			if (g_unk0x53e3c0->m_numPlayers <= 4) {
				p_out[i] = g_unk0x5340e0[place][i];
			} else if (g_unk0x53e3c0->m_numPlayers <= 6) {
				p_out[i] = g_unk0x534038[place][i];
			} else {
				p_out[i] = g_unk0x533f58[place][i];
			}
		}

		if (p_racer->m_unk0x68 == 2) {
			float spare = p_out[1];
			p_out[1] = 0.0f;
			p_out[3] += spare;
		}
	}
	}
}

// FUNCTION: LEGORACERS2 0x4907f0
void cPickupManager::FUN_004907f0()
{
	for (int i = 0; i < m_count; i++) {
		if (m_items[i]->m_state != 0) {
			m_items[i]->VTable0x60();
		}
	}
}

// FUNCTION: LEGORACERS2 0x490dc0
void cPickupFxA::VTable0x10()
{
	if (m_unk0xbc) {
		delete m_unk0xbc;
		m_unk0xbc = 0;
	}

	g_renderer->FUN_004c0ee0(m_unk0x74, 1);
	g_renderer->FUN_004c1050(m_unk0x70);
	g_renderer->FUN_004c0ee0(m_unk0x0c, 1);
	g_renderer->FUN_004c1050(m_unk0x08);
	if (m_unk0x54) {
		delete m_unk0x54;
		m_unk0x54 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4911e0
void cPickupManager::FUN_004911e0(cObject* p_object)
{
	cGeneralMobile& mobile = *(cGeneralMobile*) p_object;
	int light = g_renderer->FUN_004bdf00(mobile.GetPos());
	g_renderer->m_unk0x7c->VTable0x00(4, (cUnk0x48*) p_object, (sModelMesh*) &m_fxA, light);
}

// FUNCTION: LEGORACERS2 0x491460
void cPickupFxB::VTable0x10()
{
	if (m_unk0x74) {
		delete m_unk0x74;
		m_unk0x74 = 0;
	}

	g_renderer->FUN_004c0ee0(m_unk0x08, 1);
	g_renderer->FUN_004c1050(m_unk0x04);
}

// FUNCTION: LEGORACERS2 0x4917c0
void cPickupManager::FUN_004917c0(cObject* p_object)
{
	cGeneralMobile& mobile = *(cGeneralMobile*) p_object;
	int light = g_renderer->FUN_004bdf00(mobile.GetPos());
	g_renderer->m_unk0x7c->VTable0x00(4, (cUnk0x48*) p_object, (sModelMesh*) &m_fxB, light);
}


// FUNCTION: LEGORACERS2 0x4914b0
int cPickupFxB::VTable0x04()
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

	sVec3* rot = &m_rot;
	rot->m_x = m_rotSpeed.m_x + rot->m_x;
	rot->m_y = m_rotSpeed.m_y + rot->m_y;
	rot->m_z = m_rotSpeed.m_z + rot->m_z;
	m_matrixA.FUN_004a4f60(*rot);
	sVec3 flipped;
	float x = rot->m_x;
	flipped.m_x = x;
	flipped.m_y = -m_rot.m_y;
	float z = m_rot.m_z;
	flipped.m_z = z;
	m_matrixB.FUN_004a4f60(flipped);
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
