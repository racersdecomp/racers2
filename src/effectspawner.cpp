// fxclients.h before effectsmanager.h: the original flushes sFxPool::FUN_00473b30 after cBoulderObject's inlines.
#include "speedconv.h"
#include "gamestatics.h"
#include "fxclients.h"
#include "effectsmanager.h"

#include "maths.h"
#include "descinit.h"

#include "engineconsts.h"
#include "collisiongrid.h"
#include "random.h"
#include "soundmanager.h" // sInitSoundEffect
#include "terrain.h"

#include <stdio.h>

// Unit 0x473150 - 0x4742b0: the effect spawner cExplosionManager (effectsmanager.h) and the pool of
// idle clients it creates. The statics at 0x571ca8 - 0x571e60 are this unit's.

// The description of the rock the explosion boulders are built from: the head of a
// sGeneralMobileDesc up to and including the mobile flags (0xf0 bytes; the static ends at 0x571e3c).
// The original builds it from temporaries: the name block, the placement + mass + scale block and
// the model file name are each built on the stack and copied in.




// SIZE 0x38



// Idle clients (vtables 0x532d98 and 0x532d68): every slot does nothing and the update ends the
// effect.
// VTABLE: LEGORACERS2 0x532d98
class cFxIdleA : public cFxClient {
public:
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void Initialise() {}
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int Update() { return 0; }
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void Render() {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void RenderDirectly(void* p_a) {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void Shutdown() {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void Reinitialise() {}
};

// A sibling of cFxIdleA, not a subclass: the original's pool 0x6c element construction stores only this vptr
// after the cFxClient constructor (no 0x532d98 store in between), and PS2 has a separate class per pool.
// VTABLE: LEGORACERS2 0x532d68
class cFxIdleB : public cFxClient {
public:
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void Initialise() {}
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int Update() { return 0; }
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void Render() {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void RenderDirectly(void* p_a) {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void Shutdown() {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void Reinitialise() {}
};

// Own-unit constants.

// Compiler-generated: the maths.h 2 pi initialiser pair (0x473150 thunk, 0x473160).

// FUNCTION: LEGORACERS2 0x4731f0
cExplosionManager::cExplosionManager()
	: m_pElements(0)
{
}

// FUNCTION: LEGORACERS2 0x473210
void cExplosionManager::ReinitialiseElements(int p_count, sFxPool* p_pool)
{
	for (int i = 0; i < p_count; i++) {
		p_pool->FUN_00473b30(i)->Reinitialise();
	}
}

// Fills a pool and starts every item. An inline helper in the original too (L3g): from pool 0x3c on its accessor
// 0x473b30 is CALLED (nested share too small), while the boulder loop's direct accessor site is inlined again.
// Initialise passes the Fireball and BlastRing pools through ONE pointer local `pool` (fx35: 78.75 -> 84.99) and the
// other five directly (fx44: HotFragments direct gives the original's `mov ecx,[stride]; imul ecx,esi` operand order,
// 99.35 -> 99.67; IdleA direct puts its `lea` after the `new` as the original, -> 99.84; BlastRing direct 99.10).
// p_data is a cExplosionRenderer* as PS2 cExplosionList::pList.
// match-only INLINE-PAD: stands in for a missing real inline (x3 in FUN_inline_InitPool + x5 after the boulder loop:
// the original's code-free charged IL in the pool helper and its missing trailing inline sites, fxi2 / tusite1; with
// them all seven pool cuts are the original's, RULE FXPOOL-CUT-IS-THE-SPILL; ipad1)
static inline void FUN_inline_PadPool(sFxPool* p_pool, cFxClient* p_data, int p_stride, int p_count)
{
}

// match-only INLINE-PAD: stands in for a missing real inline (x5 after the boulder loop, see FUN_inline_PadPool)
static inline void FUN_inline_PadSite()
{
}

static inline void FUN_inline_InitPool(sFxPool* p_pool, cFxClient* p_data, int p_stride, int p_count)
{
	p_pool->m_data = p_data;
	p_pool->m_stride = p_stride;
	p_pool->m_count = p_count;
	p_pool->m_used = 0;
	FUN_inline_PadPool(p_pool, p_data, p_stride, p_count); // match-only INLINE-PAD (x3)
	FUN_inline_PadPool(p_pool, p_data, p_stride, p_count);
	FUN_inline_PadPool(p_pool, p_data, p_stride, p_count);
	for (int i = 0; i < p_pool->m_count; i++) {
		p_pool->FUN_00473b30(i)->Initialise();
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

// The voice is passed by reference (crp1): the virtual call then goes through a copy of the call result in ecx while
// the member store reads eax (CRP-1, notes/workers/crp1.md).
static inline void FUN_inline_SetVoice(cSoundVoice* const& p_voice, int p_value)
{
	p_voice->VTable0x08(p_value);
}

// FUNCTION: LEGORACERS2 0x473250
void cExplosionManager::Initialise()
{
	int i;
	char path[0x80];
	sFxPool* pool;

	m_rockMapped = 0;
	if (m_pElements == 0) {
		static sInitGeneralMobile ExplosionObjectGM(sInitCObject(sObjectFlags(2), &String24("Explosion Object"), &String24(g_unk0x553888)),
			sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 2.0f, 0.8f, 0),
				1000.0f, MatDiag(1.0f, 1.0f, 1.0f)),
			"game data\\common\\effects\\explosions\\models\\rock.md2", 0, 0, 0);

		m_numElements = 0;
		// MaxElements is the sum of the pool sizes, one statement per pool (PS2: seven stores to +0x4; fx41).
		m_maxElements = 0x20;
		m_maxElements += 8;
		m_maxElements += 8;
		m_maxElements += 0x10;
		m_maxElements += 0x20;
		m_maxElements += 1;
		m_maxElements += 8;
		m_pElements = new sFxActive[m_maxElements];

		pool = &m_explosionFireballs;
		FUN_inline_InitPool(pool, new cExplosionFireball[0x20], 0x30, 0x20);

		FUN_inline_InitPool(&m_explosionHotFragments, new cExplosionHotFragments[8], 0xfcc, 8);

		pool = &m_explosionBlastRings;
		FUN_inline_InitPool(pool, new cExplosionBlastRing[8], 0xac8, 8);

		FUN_inline_InitPool(&m_explosionCampFires, new cFxIdleA[0x10], 8, 0x10);

		FUN_inline_InitPool(&m_explosionSmokingDebris, new cExplosionSmokingDebris[0x20], 0x1fc, 0x20);

		// One flash, new[1] as on PS2 (with SD called, the flash ctor gets the original cut: inline, base called).
		FUN_inline_InitPool(&m_explosionScreenFlash, new cExplosionScreenFlash[1], 0x28, 1);

		FUN_inline_InitPool(&m_explosionSparks, new cFxIdleB[8], 8, 8);

		// Direct cRenderer calls, as PS2 (cRenderer::LoadTexture): the gpRenderer load comes after the arguments, so
		// the ring loop's path `lea` gets the original register (fx42: 90.34 -> 98.04 with the sites below; the
		// effect-view inline put the load first). The cast stands in for gpRenderer's type (HEADER LANE: cRenderer*).
		m_fireballTexture = gpRenderer->LoadTexture("game data\\common\\textures\\explosion2\\combined.tga", 0, -1, 1, 1);
		m_firetrailTexture = gpRenderer->LoadTexture("game data\\common\\effects\\common\\textures\\fireball\\combined.tga", 0, -1, 1, 1);
		m_hotFragmentsTexture = gpRenderer->LoadTexture("game data\\arctic\\textures\\snowflakes\\snowflake2.tga", 0, -1, 1, 1);

		for (i = 0; i < 0x10; i++) {
			sprintf(path, "game data\\common\\effects\\explosions\\textures\\ring%02d.tga", i + 1);
			m_blastRingTextures[i] = gpRenderer->LoadTexture(path, 0, -1, 1, 1);
		}

		static String24 SoundName("Lava Fire");
		static sFileName SoundFileName("Game Data\\sounds\\common\\lavashot.vag");

		cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
		for (i = 0; i < 0x20; i++) {
			cExplosionSmokingDebris* item = (cExplosionSmokingDebris*) m_explosionSmokingDebris.FUN_00473b30(i);
			sprintf(FUN_inline_Str(ExplosionObjectGM.m_head.m_name), "Explosion Boulder %d", i);
			item->m_host = new cBoulderObject(8, (sGeneralMobileDesc*) &ExplosionObjectGM);
			FUN_inline_Host(item)->InitialiseObject();
			sObjectFlags& flags = FUN_inline_Host(item)->m_flags;
			flags.FUN_inline_Or(0x400000);
			item->ToggleDebrisObject(0);

			sInitSoundEffect sound(SoundName, SoundFileName, ExplosionObjectGM.m_head.m_name);
			sm->SfxAddSound((sInitSoundEffect*) &sound, FUN_inline_Host(item), 0);
			item->m_sound = sm->VTable0x44(FUN_inline_Host(item), &SoundName);
			FUN_inline_SetVoice(item->m_sound, 0x180);
			item->m_sound->VTable0x2c(150.0f, 250.0f);
		}

		// crack hfx1: the six FUN_inline_Site() budget sites (fx42) are removed; the original's missing inline sites
		// are probably the PS2 Vector(const Vector&) copies and the inline cObjectControl ctor of the static
		// description (PS2 sInitCObject(const cObjectControl&, const String24*, const String24*)).
		cExplosionSmokingDebris* first = (cExplosionSmokingDebris*) m_explosionSmokingDebris.FUN_00473b30(0);
		FUN_inline_PadSite(); // match-only INLINE-PAD (x3; ibud6: sva24's sObjectFlags member sites replaced 2)
		FUN_inline_PadSite();
		FUN_inline_PadSite();
		m_pRockModel = FUN_inline_Host(first)->m_unk0x48->m_pModel;
	}
	else {
		// Already built: shut every client down again and clear the active list.
		ReinitialiseElements(0x20, &m_explosionFireballs);
		ReinitialiseElements(8, &m_explosionHotFragments);
		ReinitialiseElements(8, &m_explosionBlastRings);
		ReinitialiseElements(0x10, &m_explosionCampFires);
		ReinitialiseElements(0x20, &m_explosionSmokingDebris);
		ReinitialiseElements(1, &m_explosionScreenFlash);
		ReinitialiseElements(8, &m_explosionSparks);

		sFxActive* cur = m_pElements;
		sFxActive* end = cur + m_numElements;
		if (cur < end) {
			sFxActive* last = end - 1;
			do {
				// The pool is read before the item store, as in Update (fx38: 84.99 -> 85.32).
				pool = cur->m_pool;
				cur->m_item->m_unk0x04 = 0;
				pool->m_used--;
				if (cur < end - 1) {
					*cur = *last;
				}
				m_numElements--;
				end--;
				last--;
			} while (cur < end);
		}
	}
}

// (0x473ab0 cBoulderObject::cBoulderObject, cFxClient::cFxClient 0x473aa0, cExplosionBlastRing::cExplosionBlastRing 0x473b80 and cExplosionSmokingDebris's 0x473be0 are
// inline constructors the compiler emits here: see fxclients.h.)

// FUNCTION: LEGORACERS2 0x473bf0
int cExplosionManager::Update()
{
	sFxActive* cur = m_pElements;
	sFxActive* end = cur + m_numElements;
	if (cur < end) {
		sFxActive* last = end - 1;
		do {
			if (cur->m_item->Update() == 0) {
				sFxPool* pool = cur->m_pool;
				cur->m_item->m_unk0x04 = 0;
				pool->m_used--;
				if (cur < end - 1) {
					*cur = *last;
				}
				m_numElements--;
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
	sFxActive* cur = m_pElements;
	sFxActive* end = cur + m_numElements;
	for (; cur < end; cur++) {
		cur->m_item->Render();
	}
}

// FUNCTION: LEGORACERS2 0x473c80
void cExplosionManager::Shutdown()
{
	int i;
	cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
	for (i = 0x1f; i >= 0; i--) {
		cExplosionSmokingDebris* item = (cExplosionSmokingDebris*) m_explosionSmokingDebris.FUN_00473b30(i);
		sm->VTable0x3c(item->m_sound);
		item->m_host->m_unk0x48->m_pModel = m_pRockModel;
		item->m_host->ShutDownObject();
		if (item->m_host) {
			delete item->m_host;
		}
		item->m_host = 0;
	}

	for (i = 0xf; i >= 0; i--) {
		cRenderer::Instance()->UnloadTexture(m_blastRingTextures[i], 1);
	}
	cRenderer::Instance()->UnloadTexture(m_hotFragmentsTexture, 1);
	cRenderer::Instance()->UnloadTexture(m_firetrailTexture, 1);
	cRenderer::Instance()->UnloadTexture(m_fireballTexture, 1);

	m_explosionSparks.FUN_00473ec0();
	m_explosionScreenFlash.FUN_00473ec0();
	m_explosionSmokingDebris.FUN_00473ec0();
	m_explosionCampFires.FUN_00473ec0();
	m_explosionBlastRings.FUN_00473ec0();
	m_explosionHotFragments.FUN_00473ec0();
	m_explosionFireballs.FUN_00473ec0();

	if (m_pElements != 0) {
		operator delete(m_pElements);
		m_pElements = 0;
	}
	m_rockMapped = 0;
}

// Inline: the spawner's shut-down 0x473c80 expands it for six pools and calls this out-of-line copy for the
// seventh (inline budget, rules I1/I2).
// FUNCTION: LEGORACERS2 0x473ec0
inline void sFxPool::FUN_00473ec0()
{
	if (m_data != 0) {
		for (int i = m_count - 1; i >= 0; i--) {
			FUN_00473b30(i)->Shutdown();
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
	if (m_numElements == m_maxElements) {
		return 0;
	}

	cFxClient* item = TakeFree(p_pool);
	if (item != 0) {
		m_pElements[m_numElements].m_pool = p_pool;
		m_pElements[m_numElements].m_item = item;
		m_numElements++;
	}
	return item;
}

// FUNCTION: LEGORACERS2 0x473f80
void cExplosionManager::InitiateFireball(Vector* p_pos, float p_scale)
{
	cExplosionFireball* flip = (cExplosionFireball*) FUN_00473f00(&m_explosionFireballs);
	if (flip != 0) {
		flip->Initiate(p_pos, 80.0f, 0x10, m_fireballTexture);
	}
}

// FUNCTION: LEGORACERS2 0x473fb0
void cExplosionManager::InitiateHotFragments(Vector* p_pos, float p_a, float p_b, int p_c, sColour p_colour, float p_d)
{
	cExplosionHotFragments* burst = (cExplosionHotFragments*) FUN_00473f00(&m_explosionHotFragments);
	if (burst != 0) {
		burst->Initiate(p_pos, p_a * 0.15f, (float) (int) cAtomPhysics::PhysicsFPS * p_b, m_hotFragmentsTexture, p_c, *(int*) &p_colour, p_d);
	}
}

// FUNCTION: LEGORACERS2 0x474010
void cExplosionManager::InitiateBlastRing(Vector* p_pos, float p_a, float p_b, float p_c, float p_d, sColour p_colour1, sColour p_colour2, int p_e)
{
	cExplosionBlastRing* trail = (cExplosionBlastRing*) FUN_00473f00(&m_explosionBlastRings);
	if (trail != 0) {
		trail->Initiate(p_pos, p_a * 50.0f, p_b, (float) (int) cAtomPhysics::PhysicsFPS * p_c, p_d, 60.0f, 0x10, (int) m_blastRingTextures, *(unsigned int*) &p_colour1, *(unsigned int*) &p_colour2, (Vector*) p_e);
	}
}

// FUNCTION: LEGORACERS2 0x474070
void cExplosionManager::InitiateSmokingDebris(Vector* p_pos, float p_a, int p_count, cModel* p_model)
{
	if (p_model == 0) {
		p_model = m_pRockModel;
	}

	if (cRandom::GetRandomWrapper()->m_unk0x48 != 0) {
		if (m_rockMapped == 0) {
			cTerrain2* terrain = gpRaceData->m_unk0x48;
			m_rockMapped = 1;
			if (terrain != 0) {
				int id = terrain->m_unk0x4a58;
				if (id != -1) {
					m_pRockModel->ReplaceTexture(-1, id);
				}
			}
		}

		if (p_count > 0) {
			sFxPool* pool = &m_explosionSmokingDebris;
			int n = p_count;
			do {
				cExplosionSmokingDebris* item = (cExplosionSmokingDebris*) FUN_00473f00(pool);
				if (item != 0) {
					item->Initiate(*p_pos, p_model, 0.0f, 1, m_hotFragmentsTexture, 20.0f, 1.0f);
				}
				n--;
			} while (n != 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x474120
void cExplosionManager::InitiateScreenFlash(sColour p_colour, Vector* p_pos, float p_speed, float p_range)
{
	sFxPool* pool = &m_explosionScreenFlash;
	cExplosionScreenFlash* sprite = (cExplosionScreenFlash*) FUN_00473f00(pool);
	if (sprite == 0) {
		sprite = (cExplosionScreenFlash*) (pool->m_count <= 0 ? 0 : pool->m_data);
	}
	sprite->Initiate(*(unsigned int*) &p_colour, 1.0f, 1.0f / ((float) (int) cAtomPhysics::PhysicsFPS * p_speed), p_pos, p_range);
}

// FUNCTION: LEGORACERS2 0x474170
void cExplosionManager::InitiateVolanicBoulder(Vector* p_pos, int p_a, int p_b, cModel* p_model)
{
	if (cRandom::GetRandomWrapper()->m_unk0x48 != 0) {
		cModel* model = p_model;
		if (model == 0) {
			model = m_pRockModel;
		}

		cExplosionSmokingDebris* item = (cExplosionSmokingDebris*) FUN_00473f00(&m_explosionSmokingDebris);
		if (item != 0) {
			item->Initiate(*p_pos, model, 100.0f, 8, m_firetrailTexture, *(float*) &p_a, *(float*) &p_b);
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
cRGBA::cRGBA(unsigned int p_rgb) // PS2: probably cBGRA(unsigned int) (explosion colours are cBGRA), CONTINUE
{
	m_r = (unsigned char) p_rgb;
	m_g = (unsigned char) ((int) p_rgb >> 8);
	m_b = (unsigned char) ((int) p_rgb >> 16);
	m_a = (unsigned char) (p_rgb >> 24);
}
