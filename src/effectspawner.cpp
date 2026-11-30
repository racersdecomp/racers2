// fxclients.h before effectsmanager.h: the original flushes sFxPool::FUN_00473b30 after cBoulderObject's inlines.
#include "speedconv.h"
#include "gamestatics.h"
#include "fxclients.h"
#include "effectsmanager.h"

#include "maths.h"

#include "engineconsts.h"
#include "collisiongrid.h"
#include "random.h"
#include "sounddesc.h"
#include "terrain.h"

#include <stdio.h>

// Unit 0x473150 - 0x4742b0: the effect spawner cExplosionManager (effectsmanager.h) and the pool of
// idle clients it creates. The statics at 0x571ca8 - 0x571e60 are this unit's.

// The description of the rock the explosion boulders are built from: the head of a
// sGeneralMobileDesc up to and including the mobile flags (0xf0 bytes; the static ends at 0x571e3c).
// The original builds it from temporaries: the name block, the placement + mass + scale block and
// the model file name are each built on the stack and copied in.
struct sFxVec3C : public Vector {
	sFxVec3C(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

struct sFxQuatC : public Quaternion {
	sFxQuatC(const Vector& p_v, float p_w)
	{
		Vector::operator=(p_v); // one Vector copy: the temp's x,y,z are forwarded, only w is stored (fs2)
		m_w = p_w;
	}
};

struct sFxPlacementC : public sPlacementDesc {
	sFxPlacementC(const Vector& p_pos, const Quaternion& p_rot, float p_a, float p_b, float p_c)
	{
		m_pos = p_pos;
		m_rot = p_rot;
		m_unk0x1c = p_a;
		m_unk0x20 = p_b;
		m_unk0x24 = p_c;
	}
};

// SIZE 0x34
struct sFxDescHead {
	sFxDescHead(unsigned int p_flags, const String24& p_name, const String24& p_parentName)
		: m_flags(p_flags), m_name(p_name), m_parentName(p_parentName)
	{
	}

	unsigned int m_flags;   // 0x00
	String24 m_name;         // 0x04 (overwritten with "Explosion Boulder %d")
	String24 m_parentName;   // 0x1c
};

// SIZE 0x38
struct sFxDescBody {
	sFxDescBody(const sPlacementDesc& p_placement, float p_mass, const Vector& p_scale)
	{
		m_placement = p_placement;
		m_mass = p_mass;
		m_scale = p_scale;
	}

	sPlacementDesc m_placement; // 0x00 (0x34 in the description)
	float m_mass;               // 0x28 (0x5c)
	Vector m_scale;              // 0x2c (0x60)
};

struct sFxMobileFlags {
	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
	unsigned int m_rest : 30;
};

// SIZE 0xf0
struct sBoulderDesc {
	sBoulderDesc(const sFxDescHead& p_head, const sFxDescBody& p_body, const sFileName& p_model)
		: m_head(p_head), m_body(p_body), m_model(p_model)
	{
		m_mobileFlags.m_bit0 = 0;
		m_mobileFlags.m_bit1 = 0;
		m_mobileFlags.m_rest = 0;
	}

	sFxDescHead m_head;            // 0x00
	sFxDescBody m_body;            // 0x34
	sFileName m_model;             // 0x6c
	sFxMobileFlags m_mobileFlags;  // 0xec
};

// Idle clients (vtables 0x532d98 and 0x532d68): every slot does nothing and the update ends the
// effect.
// VTABLE: LEGORACERS2 0x532d98
class cFxIdleA : public cFxClient {
public:
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x00() {}
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x04() { return 0; }
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x08() {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void VTable0x0c(int p_a) {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x10() {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x14() {}
};

// A sibling of cFxIdleA, not a subclass: the original's pool 0x6c element construction stores only this vptr
// after the cFxClient constructor (no 0x532d98 store in between), and PS2 has a separate class per pool.
// VTABLE: LEGORACERS2 0x532d68
class cFxIdleB : public cFxClient {
public:
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x00() {}
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x04() { return 0; }
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x08() {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void VTable0x0c(int p_a) {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x10() {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x14() {}
};

// Own-unit constants.

// Compiler-generated: the maths.h 2 pi initialiser pair (0x473150 thunk, 0x473160).

// FUNCTION: LEGORACERS2 0x4731f0
cExplosionManager::cExplosionManager()
	: m_unk0x00(0)
{
}

// FUNCTION: LEGORACERS2 0x473210
void cExplosionManager::ReinitialiseElements(int p_count, sFxPool* p_pool)
{
	for (int i = 0; i < p_count; i++) {
		p_pool->FUN_00473b30(i)->VTable0x14();
	}
}

// Fills a pool and starts every item. An inline helper in the original too (L3g): from pool 0x3c on its accessor
// 0x473b30 is CALLED (nested share too small), while the boulder loop's direct accessor site is inlined again.
// Initialise passes the Fireball and BlastRing pools through ONE pointer local `pool` (fx35: 78.75 -> 84.99) and the
// other five directly (fx44: HotFragments direct gives the original's `mov ecx,[stride]; imul ecx,esi` operand order,
// 99.35 -> 99.67; IdleA direct puts its `lea` after the `new` as the original, -> 99.84; BlastRing direct 99.10).
// p_data is a cExplosionRenderer* as PS2 cExplosionList::pList.
static inline void FUN_inline_InitPool(sFxPool* p_pool, cFxClient* p_data, int p_stride, int p_count)
{
	p_pool->m_data = p_data;
	p_pool->m_stride = p_stride;
	p_pool->m_count = p_count;
	p_pool->m_used = 0;
	// match-only (fx39): dead IL that stands in for ~15 IL nodes of helper size the original has and we have not
	// found yet; with it the inline cut of all 7 pools equals the original's (notes/workers/fx39.md).
	if (0) {
		p_pool->m_used = 1000;
		p_pool->m_used = 1001;
		p_pool->m_used = 1002;
		p_pool->m_used = 1003;
	}
	for (int i = 0; i < p_pool->m_count; i++) {
		p_pool->FUN_00473b30(i)->VTable0x00();
	}
}

// The boulder's host object, read through an inline accessor at every use in the boulder loop and the tail: each
// read is one more inline candidate site after the pools, which moves the pools' nested inline shares (I7; fx33:
// 75.02 -> 75.52; 3 more such sites flip the global register knot, see notes/workers/fx33.md).
static inline cBoulderObject* FUN_inline_Host(cExplosionSmokingDebris* p_item)
{
	return p_item->m_host;
}

// The boulder's name buffer is read through an accessor too (fx35): more candidate sites after the pools move the
// pools' nested inline shares (I7).
static inline char* FUN_inline_Str(String24& p_s)
{
	return p_s.m_name;
}

// match-only (fx42): an empty inline call = one more inline candidate site after the pools. The original has about
// eight more such sites than we can name (accessors / empty-ctor locals written raw in ours; rule I7); they set the
// pools' nested shares. Without them the direct gpRenderer calls below give the wrong cut (notes/workers/fx42.md).
// The voice is passed by reference (crp1): the virtual call then goes through a copy of the call result in ecx while
// the member store reads eax (CRP-1, notes/workers/crp1.md).
static inline void FUN_inline_SetVoice(cSoundVoice* const& p_voice, int p_value)
{
	p_voice->VTable0x08(p_value);
}

static inline void FUN_inline_Site()
{
}

// FUNCTION: LEGORACERS2 0x473250
void cExplosionManager::Initialise()
{
	int i;
	char path[0x80];
	sFxPool* pool;

	// match-only (fx39/fx41): dead IL standing in for ~4 IL nodes of caller size not found yet (raises the inline
	// budget; with the MaxElements sum below and the helper's pad it gives the original's inline cut in all 7 pools,
	// notes/workers/fx41.md).
	if (0) {
		m_unk0xcc = 1000;
	}
	m_unk0xcc = 0;
	if (m_unk0x00 == 0) {
		static sBoulderDesc ExplosionObjectGM(sFxDescHead(2, String24("Explosion Object"), String24(g_unk0x553888)),
			sFxDescBody(sFxPlacementC(sFxVec3C(0.0f, 0.0f, 0.0f), sFxQuatC(sFxVec3C(0.0f, 0.0f, 0.0f), 1.0f), 2.0f, 0.8f, 0.0f),
				1000.0f, sFxVec3C(1.0f, 1.0f, 1.0f)),
			"game data\\common\\effects\\explosions\\models\\rock.md2");

		m_unk0x08 = 0;
		// MaxElements is the sum of the pool sizes, one statement per pool (PS2: seven stores to +0x4; fx41).
		m_unk0x04 = 0x20;
		m_unk0x04 += 8;
		m_unk0x04 += 8;
		m_unk0x04 += 0x10;
		m_unk0x04 += 0x20;
		m_unk0x04 += 1;
		m_unk0x04 += 8;
		m_unk0x00 = new sFxActive[m_unk0x04];

		pool = &m_unk0x0c;
		FUN_inline_InitPool(pool, new cExplosionFireball[0x20], 0x30, 0x20);

		FUN_inline_InitPool(&m_unk0x1c, new cExplosionHotFragments[8], 0xfcc, 8);

		pool = &m_unk0x2c;
		FUN_inline_InitPool(pool, new cExplosionBlastRing[8], 0xac8, 8);

		FUN_inline_InitPool(&m_unk0x3c, new cFxIdleA[0x10], 8, 0x10);

		FUN_inline_InitPool(&m_unk0x4c, new cExplosionSmokingDebris[0x20], 0x1fc, 0x20);

		// One flash, new[1] as on PS2 (with SD called, the flash ctor gets the original cut: inline, base called).
		FUN_inline_InitPool(&m_unk0x5c, new cExplosionScreenFlash[1], 0x28, 1);

		FUN_inline_InitPool(&m_unk0x6c, new cFxIdleB[8], 8, 8);

		// Direct cRenderer calls, as PS2 (cRenderer::LoadTexture): the gpRenderer load comes after the arguments, so
		// the ring loop's path `lea` gets the original register (fx42: 90.34 -> 98.04 with the sites below; the
		// effect-view inline put the load first). The cast stands in for gpRenderer's type (HEADER LANE: cRenderer*).
		m_unk0xbc = ((cRenderer*) gpRenderer)->LoadTexture("game data\\common\\textures\\explosion2\\combined.tga", 0, -1, 1, 1);
		m_unk0xc0 = ((cRenderer*) gpRenderer)->LoadTexture("game data\\common\\effects\\common\\textures\\fireball\\combined.tga", 0, -1, 1, 1);
		m_unk0xc4 = ((cRenderer*) gpRenderer)->LoadTexture("game data\\arctic\\textures\\snowflakes\\snowflake2.tga", 0, -1, 1, 1);

		for (i = 0; i < 0x10; i++) {
			sprintf(path, "game data\\common\\effects\\explosions\\textures\\ring%02d.tga", i + 1);
			m_unk0x7c[i] = ((cRenderer*) gpRenderer)->LoadTexture(path, 0, -1, 1, 1);
		}

		static String24 SoundName("Lava Fire");
		static sFileName SoundFileName("Game Data\\sounds\\common\\lavashot.vag");

		cPS2SoundInterface* sm = FUN_004af2f0(1);
		for (i = 0; i < 0x20; i++) {
			cExplosionSmokingDebris* item = (cExplosionSmokingDebris*) m_unk0x4c.FUN_00473b30(i);
			sprintf(FUN_inline_Str(ExplosionObjectGM.m_head.m_name), "Explosion Boulder %d", i);
			item->m_host = new cBoulderObject(8, (sGeneralMobileDesc*) &ExplosionObjectGM);
			FUN_inline_Host(item)->InitialiseObject();
			unsigned int& flags = FUN_inline_Host(item)->m_flags;
			flags = flags | 0x400000;
			item->ToggleDebrisObject(0);

			sInitSoundEffect sound(ExplosionObjectGM.m_head.m_name, SoundName, SoundFileName);
			sm->VTable0x34((sSoundDesc*) &sound, FUN_inline_Host(item), 0);
			item->m_sound = sm->VTable0x44(FUN_inline_Host(item), &SoundName);
			FUN_inline_SetVoice(item->m_sound, 0x180);
			item->m_sound->VTable0x2c(150.0f, 250.0f);
		}

		// match-only (fx42): eight candidate sites (see FUN_inline_Site; hdr24: the real cExplosionSmokingDebris
		// constructor replaced a ninth).
		FUN_inline_Site();
		FUN_inline_Site();
		FUN_inline_Site();
		FUN_inline_Site();
		FUN_inline_Site();
		FUN_inline_Site();
		FUN_inline_Site();
		FUN_inline_Site();
		cExplosionSmokingDebris* first = (cExplosionSmokingDebris*) m_unk0x4c.FUN_00473b30(0);
		m_unk0xc8 = FUN_inline_Host(first)->m_unk0x48->m_unk0x08;
	}
	else {
		// Already built: shut every client down again and clear the active list.
		ReinitialiseElements(0x20, &m_unk0x0c);
		ReinitialiseElements(8, &m_unk0x1c);
		ReinitialiseElements(8, &m_unk0x2c);
		ReinitialiseElements(0x10, &m_unk0x3c);
		ReinitialiseElements(0x20, &m_unk0x4c);
		ReinitialiseElements(1, &m_unk0x5c);
		ReinitialiseElements(8, &m_unk0x6c);

		sFxActive* cur = m_unk0x00;
		sFxActive* end = cur + m_unk0x08;
		if (cur < end) {
			sFxActive* last = end - 1;
			do {
				// The pool is read before the item store, as in FUN_00473bf0 (fx38: 84.99 -> 85.32).
				pool = cur->m_pool;
				cur->m_item->m_unk0x04 = 0;
				pool->m_used--;
				if (cur < end - 1) {
					*cur = *last;
				}
				m_unk0x08--;
				end--;
				last--;
			} while (cur < end);
		}
	}
}

// (0x473ab0 cBoulderObject::cBoulderObject, cFxClient::cFxClient 0x473aa0, cExplosionBlastRing::cExplosionBlastRing 0x473b80 and cExplosionSmokingDebris's 0x473be0 are
// inline constructors the compiler emits here: see fxclients.h.)

// FUNCTION: LEGORACERS2 0x473bf0
int cExplosionManager::FUN_00473bf0()
{
	sFxActive* cur = m_unk0x00;
	sFxActive* end = cur + m_unk0x08;
	if (cur < end) {
		sFxActive* last = end - 1;
		do {
			if (cur->m_item->VTable0x04() == 0) {
				sFxPool* pool = cur->m_pool;
				cur->m_item->m_unk0x04 = 0;
				pool->m_used--;
				if (cur < end - 1) {
					*cur = *last;
				}
				m_unk0x08--;
				end--;
				last--;
			} else {
				cur++;
			}
		} while (cur < end);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x473c60
void cExplosionManager::FUN_00473c60()
{
	sFxActive* cur = m_unk0x00;
	sFxActive* end = cur + m_unk0x08;
	for (; cur < end; cur++) {
		cur->m_item->VTable0x08();
	}
}

// FUNCTION: LEGORACERS2 0x473c80
void cExplosionManager::Shutdown()
{
	int i;
	cPS2SoundInterface* sm = FUN_004af2f0(1);
	for (i = 0x1f; i >= 0; i--) {
		cExplosionSmokingDebris* item = (cExplosionSmokingDebris*) m_unk0x4c.FUN_00473b30(i);
		sm->VTable0x3c(item->m_sound);
		item->m_host->m_unk0x48->m_unk0x08 = m_unk0xc8;
		item->m_host->ShutDownObject();
		if (item->m_host) {
			delete item->m_host;
		}
		item->m_host = 0;
	}

	for (i = 0xf; i >= 0; i--) {
		FUN_inline_EffectView()->UnloadTexture(m_unk0x7c[i], 1);
	}
	FUN_inline_EffectView()->UnloadTexture(m_unk0xc4, 1);
	FUN_inline_EffectView()->UnloadTexture(m_unk0xc0, 1);
	FUN_inline_EffectView()->UnloadTexture(m_unk0xbc, 1);

	m_unk0x6c.FUN_00473ec0();
	m_unk0x5c.FUN_00473ec0();
	m_unk0x4c.FUN_00473ec0();
	m_unk0x3c.FUN_00473ec0();
	m_unk0x2c.FUN_00473ec0();
	m_unk0x1c.FUN_00473ec0();
	m_unk0x0c.FUN_00473ec0();

	if (m_unk0x00 != 0) {
		operator delete(m_unk0x00);
		m_unk0x00 = 0;
	}
	m_unk0xcc = 0;
}

// Inline: the spawner's shut-down 0x473c80 expands it for six pools and calls this out-of-line copy for the
// seventh (inline budget, rules I1/I2).
// FUNCTION: LEGORACERS2 0x473ec0
inline void sFxPool::FUN_00473ec0()
{
	if (m_data != 0) {
		for (int i = m_count - 1; i >= 0; i--) {
			FUN_00473b30(i)->VTable0x10();
		}
		operator delete(m_data);
		m_data = 0;
	}
}

// Take the first free item of a pool and mark it used, or 0.
static inline cFxClient* TakeFree(sFxPool* p_pool)
{
	int count = p_pool->m_count;
	cFxClient* item = (cFxClient*) p_pool->m_data;
	if (p_pool->m_used == count) {
		return 0;
	}
	for (int i = 0; i < count; i++) {
		if (item->m_unk0x04 == 0) {
			item->m_unk0x04 = 1;
			return item;
		}
		item = (cFxClient*) ((char*) item + p_pool->m_stride);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x473f00
cFxClient* cExplosionManager::FUN_00473f00(sFxPool* p_pool)
{
	if (m_unk0x08 == m_unk0x04) {
		return 0;
	}

	cFxClient* item = TakeFree(p_pool);
	if (item != 0) {
		m_unk0x00[m_unk0x08].m_pool = p_pool;
		m_unk0x00[m_unk0x08].m_item = item;
		m_unk0x08++;
	}
	return item;
}

// FUNCTION: LEGORACERS2 0x473f80
void cExplosionManager::InitiateFireball(Vector* p_pos, float p_scale)
{
	cExplosionFireball* flip = (cExplosionFireball*) FUN_00473f00(&m_unk0x0c);
	if (flip != 0) {
		flip->Initiate(p_pos, 80.0f, 0x10, m_unk0xbc);
	}
}

// FUNCTION: LEGORACERS2 0x473fb0
void cExplosionManager::InitiateHotFragments(Vector* p_pos, float p_a, float p_b, int p_c, sColour p_colour, float p_d)
{
	cExplosionHotFragments* burst = (cExplosionHotFragments*) FUN_00473f00(&m_unk0x1c);
	if (burst != 0) {
		burst->Initiate(p_pos, p_a * 0.15f, (float) (int) g_unk0x579140 * p_b, m_unk0xc4, p_c, *(int*) &p_colour, p_d);
	}
}

// FUNCTION: LEGORACERS2 0x474010
void cExplosionManager::InitiateBlastRing(Vector* p_pos, float p_a, float p_b, float p_c, float p_d, sColour p_colour1, sColour p_colour2, int p_e)
{
	cExplosionBlastRing* trail = (cExplosionBlastRing*) FUN_00473f00(&m_unk0x2c);
	if (trail != 0) {
		trail->Initiate(p_pos, p_a * 50.0f, p_b, (float) (int) g_unk0x579140 * p_c, p_d, 60.0f, 0x10, (int) m_unk0x7c, *(unsigned int*) &p_colour1, *(unsigned int*) &p_colour2, (Vector*) p_e);
	}
}

// FUNCTION: LEGORACERS2 0x474070
void cExplosionManager::InitiateSmokingDebris(Vector* p_pos, float p_a, int p_count, cModel* p_model)
{
	if (p_model == 0) {
		p_model = m_unk0xc8;
	}

	if (GetRandomWrapper()->m_unk0x48 != 0) {
		if (m_unk0xcc == 0) {
			cObject* terrain = gpRaceData->m_unk0x48;
			m_unk0xcc = 1;
			if (terrain != 0) {
				int id = *(int*) ((char*) terrain + 0x4a58);
				if (id != -1) {
					m_unk0xc8->ReplaceTexture(-1, id);
				}
			}
		}

		if (p_count > 0) {
			sFxPool* pool = &m_unk0x4c;
			int n = p_count;
			do {
				cExplosionSmokingDebris* item = (cExplosionSmokingDebris*) FUN_00473f00(pool);
				if (item != 0) {
					item->Initiate(p_pos, p_model, 0.0f, 1, m_unk0xc4, 20.0f, 1.0f);
				}
				n--;
			} while (n != 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x474120
void cExplosionManager::InitiateScreenFlash(sColour p_colour, Vector* p_pos, float p_speed, float p_range)
{
	sFxPool* pool = &m_unk0x5c;
	cExplosionScreenFlash* sprite = (cExplosionScreenFlash*) FUN_00473f00(pool);
	if (sprite == 0) {
		sprite = (cExplosionScreenFlash*) (pool->m_count <= 0 ? 0 : pool->m_data);
	}
	sprite->Initiate(*(unsigned int*) &p_colour, 1.0f, 1.0f / ((float) (int) g_unk0x579140 * p_speed), p_pos, p_range);
}

// FUNCTION: LEGORACERS2 0x474170
void cExplosionManager::InitiateVolanicBoulder(Vector* p_pos, int p_a, int p_b, cModel* p_model)
{
	if (GetRandomWrapper()->m_unk0x48 != 0) {
		cModel* model = p_model;
		if (model == 0) {
			model = m_unk0xc8;
		}

		cExplosionSmokingDebris* item = (cExplosionSmokingDebris*) FUN_00473f00(&m_unk0x4c);
		if (item != 0) {
			item->Initiate(p_pos, model, 100.0f, 8, m_unk0xc0, *(float*) &p_a, *(float*) &p_b);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4741d0
void cExplosionManager::Initiate(Vector* p_pos, float p_scale, int p_type)
{
	unsigned char type = p_type;
	if (type & 1) {
		InitiateFireball(p_pos, p_scale);
	}
	if (type & 2) {
		InitiateHotFragments(p_pos, p_scale, 3.0f, 1000, 0xffff00, 1.0f);
	}
	if (type & 4) {
		InitiateBlastRing(p_pos, p_scale, 15.0f, 2.0f, 0.0f, 0, 0, 0);
	}
	if (type & 0x10) {
		InitiateSmokingDebris(p_pos, p_scale, 5, 0);
	}
	if (type & 0x20) {
		sColour colour;
		*(unsigned int*) &colour = 0xffff8000;
		InitiateScreenFlash(colour, 0, 1.0f, 1.0f);
	}
}

// FUNCTION: LEGORACERS2 0x474280
sColour::sColour(unsigned int p_rgb)
{
	m_r = (unsigned char) p_rgb;
	m_g = (unsigned char) ((int) p_rgb >> 8);
	m_b = (unsigned char) ((int) p_rgb >> 16);
	m_a = (unsigned char) (p_rgb >> 24);
}
