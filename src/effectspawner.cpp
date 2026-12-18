// fxclients.h before effectsmanager.h: the original flushes sFxPool::GetItem after cBoulderObject's inlines.
#include "speedconv.h"
#include "gamestatics.h"
#include "fxclients.h"
#include "effectsmanager.h"

#include "maths.h"
#include "descinit.h"

#include "collisiongrid.h"
#include "random.h"
#include "soundmanager.h" // sInitSoundEffect
#include "terrain.h"
#include "terrain2.h"

#include <stdio.h>

// Unit 0x473150 - 0x4742b0: the effect spawner cExplosionManager (effectsmanager.h) and the pool of
// idle clients it creates. The statics at 0x571ca8 - 0x571e60 are this unit's.

// The description of the rock the explosion boulders are built from: the head of a
// sInitGeneralMobile up to and including the mobile flags (0xf0 bytes; the static ends at 0x571e3c).
// The original builds it from temporaries: the name block, the placement + mass + scale block and
// the model file name are each built on the stack and copied in.




// SIZE 0x38



// Idle clients (vtables 0x532d98 and 0x532d68): every slot does nothing and the update ends the
// effect.
// VTABLE: LEGORACERS2 0x532d98
class cFxIdleA : public cExplosionRenderer {
public:
	cFxIdleA() {} // PS2 multidef cExplosionCampFire::cExplosionCampFire()
	void Initialise();
	int Update();
	void Render();
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void RenderDirectly(void* p_a) {}
	void Shutdown();
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void Reinitialise() {}
};

// Out of line in the original: slots 0, 4, 8 and 0x10 point at the extern empty / return-0 bodies (0x479030, 0x473140),
// not at the inline COMDAT ones (0x4038d0, 0x403910); RenderDirectly and Reinitialise stay inline. (D39)
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cFxIdleA::Initialise() {}
// FUNCTION: LEGORACERS2 0x473140 FOLDED
int cFxIdleA::Update() { return 0; }
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cFxIdleA::Render() {}
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cFxIdleA::Shutdown() {}

// A sibling of cFxIdleA, not a subclass: the original's pool 0x6c element construction stores only this vptr
// after the cExplosionRenderer constructor (no 0x532d98 store in between), and PS2 has a separate class per pool.
// VTABLE: LEGORACERS2 0x532d68
class cFxIdleB : public cExplosionRenderer {
public:
	cFxIdleB() {} // PS2 multidef cExplosionSparks::cExplosionSparks()
	void Initialise();
	int Update();
	void Render();
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void RenderDirectly(void* p_a) {}
	void Shutdown();
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void Reinitialise() {}
};

// Out of line in the original: slots 0, 4, 8 and 0x10 point at the extern empty / return-0 bodies (0x479030, 0x473140),
// not at the inline COMDAT ones (0x4038d0, 0x403910); RenderDirectly and Reinitialise stay inline. (D39)
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cFxIdleB::Initialise() {}
// FUNCTION: LEGORACERS2 0x473140 FOLDED
int cFxIdleB::Update() { return 0; }
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cFxIdleB::Render() {}
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cFxIdleB::Shutdown() {}

// Own-unit constants.

// Compiler-generated: the maths.h 2 pi initialiser pair (0x473150 thunk, 0x473160).

// FUNCTION: LEGORACERS2 0x4731f0
cExplosionManager::cExplosionManager()
	: pElements(0)
{
}

// FUNCTION: LEGORACERS2 0x473210
void cExplosionManager::ReinitialiseElements(int p_count, sFxPool* p_pool)
{
	for (int i = 0; i < p_count; i++) {
		p_pool->GetItem(i)->Reinitialise();
	}
}

// Fills a pool and starts every item. An inline helper in the original too (L3g): from pool 0x3c on its accessor
// 0x473b30 is CALLED (nested share too small), while the boulder loop's direct accessor site is inlined again.
// Initialise passes the Fireball and BlastRing pools through ONE pointer local `pool` (fx35: 78.75 -> 84.99) and the
// other five directly (fx44: HotFragments direct gives the original's `mov ecx,[stride]; imul ecx,esi` operand order,
// 99.35 -> 99.67; IdleA direct puts its `lea` after the `new` as the original, -> 99.84; BlastRing direct 99.10).
// p_data is a cExplosionRenderer* as PS2 cExplosionList::pList.
inline void sFxPool::Init(cExplosionRenderer* p_data, int p_stride, int p_count)
{
	m_pData = p_data;
	m_Stride = p_stride;
	m_Count = p_count;
	m_Used = 0;
	for (int i = 0; i < m_Count; i++) {
		GetItem(i)->Initialise();
	}
}

// The boulder's name buffer is read through an accessor too (fx35): more candidate sites after the pools move the
// pools' nested inline shares (I7).

// The voice is passed by reference (crp1): the virtual call then goes through a copy of the call result in ecx while
// the member store reads eax (CRP-1, notes/workers/crp1.md).
static inline void SetVoiceFlags(cSoundVoice* const& p_voice, int p_value)
{
	p_voice->SetFlags(p_value);
}

// match-only INLINE-PAD: stands in for missing real inline sites (R3, plan_1213b; census sco14).
static inline void FUN_inline_PadSites() {}

// FUNCTION: LEGORACERS2 0x473250
void cExplosionManager::Initialise()
{
	int i;
	char path[0x80];
	sFxPool* pool;

	RockMapped = 0;
	if (pElements == 0) {
		FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); // match-only INLINE-PAD x4 (window 4..5, measured son332 after sDescFileName was removed: x2 94.84, x3 94.84, x4 100, x5 100, x6 95.42; was 4..5+ since the sDescMobileFlags bit ctor names bit0 in a local, 66 IL (op198); was x3 = 3..4 once sInitAtomPhysics copies its members in an init list, as PS2 does (son86); was x6 = 6..7; after cObject::GetControl() added a site)
		static sInitGeneralMobile ExplosionObjectGM(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Explosion Object"), &String24(g_emptyName)),
			sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 2.0f, 0.8f, 0),
				1000.0f, MatDiag(1.0f, 1.0f, 1.0f)),
			"game data\\common\\effects\\explosions\\models\\rock.md2", 0, 0, 0);

		NumElements = 0;
		// MaxElements is the sum of the pool sizes, one statement per pool (PS2: seven stores to +0x4; fx41).
		MaxElements = 0x20;
		MaxElements += 8;
		MaxElements += 8;
		MaxElements += 0x10;
		MaxElements += 0x20;
		MaxElements += 1;
		MaxElements += 8;
		pElements = new sFxActive[MaxElements];

		pool = &ExplosionFireballs;
		pool->Init(new cExplosionFireball[0x20], 0x30, 0x20);

		ExplosionHotFragments.Init(new cExplosionHotFragments[8], 0xfcc, 8);

		pool = &ExplosionBlastRings;
		pool->Init(new cExplosionBlastRing[8], 0xac8, 8);

		ExplosionCampFires.Init(new cFxIdleA[0x10], 8, 0x10);

		ExplosionSmokingDebris.Init(new cExplosionSmokingDebris[0x20], 0x1fc, 0x20);

		// One flash, new[1] as on PS2 (with SD called, the flash ctor gets the original cut: inline, base called).
		ExplosionScreenFlash.Init(new cExplosionScreenFlash[1], 0x28, 1);

		ExplosionSparks.Init(new cFxIdleB[8], 8, 8);

		// cRenderer::Instance()->LoadTexture (same accessor as Shutdown's UnloadTexture calls; neo1: supplies 4
		// of the 5 inline sites after the pools that replace the 3 former FUN_inline_PadPool pads and restore
		// cExplosionScreenFlash's inline ctor -> 100%).
		FireballTexture = cRenderer::Instance()->LoadTexture("game data\\common\\textures\\explosion2\\combined.tga", tMapTypeBase, -1, 1, 1);
		FiretrailTexture = cRenderer::Instance()->LoadTexture("game data\\common\\effects\\common\\textures\\fireball\\combined.tga", tMapTypeBase, -1, 1, 1);
		HotFragmentsTexture = cRenderer::Instance()->LoadTexture("game data\\arctic\\textures\\snowflakes\\snowflake2.tga", tMapTypeBase, -1, 1, 1);

		for (i = 0; i < 0x10; i++) {
			sprintf(path, "game data\\common\\effects\\explosions\\textures\\ring%02d.tga", i + 1);
			BlastRingTextures[i] = cRenderer::Instance()->LoadTexture(path, tMapTypeBase, -1, 1, 1);
		}

		static String24 SoundName("Lava Fire");
		static sFileName SoundFileName("Game Data\\sounds\\common\\lavashot.vag");

		cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
		for (i = 0; i < 0x20; i++) {
			cExplosionSmokingDebris* item = (cExplosionSmokingDebris*) ExplosionSmokingDebris.GetItem(i);
			sprintf(ExplosionObjectGM.ObjName.GetString(), "Explosion Boulder %d", i);
			item->m_pHost = new cBoulderObject(8, &ExplosionObjectGM);
			item->GetHost()->InitialiseObject();
			cObjectControl& flags = item->GetHost()->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
			flags.SetNoAutoDelete(1);
			item->ToggleDebrisObject(0);

			sInitSoundEffect sound(SoundName, SoundFileName, ExplosionObjectGM.ObjName);
			sm->SfxAddSound(&sound, item->GetHost(), 0);
			item->m_pSound = sm->SfxGetSound(item->GetHost(), &SoundName);
			SetVoiceFlags(item->m_pSound, 0x180);
			item->m_pSound->SetObjectDistances(150.0f, 250.0f);
		}

		cExplosionSmokingDebris* first = (cExplosionSmokingDebris*) ExplosionSmokingDebris.GetItem(0);
		pRockModel = first->GetHost()->pRenderObject->pModel;
	}
	else {
		// Already built: shut every client down again and clear the active list.
		ReinitialiseElements(0x20, &ExplosionFireballs);
		ReinitialiseElements(8, &ExplosionHotFragments);
		ReinitialiseElements(8, &ExplosionBlastRings);
		ReinitialiseElements(0x10, &ExplosionCampFires);
		ReinitialiseElements(0x20, &ExplosionSmokingDebris);
		ReinitialiseElements(1, &ExplosionScreenFlash);
		ReinitialiseElements(8, &ExplosionSparks);

		sFxActive* cur = pElements;
		sFxActive* end = cur + NumElements;
		if (cur < end) {
			sFxActive* last = end - 1;
			do {
				// The pool is read before the item store, as in Update (fx38: 84.99 -> 85.32).
				pool = cur->m_pPool;
				cur->m_pItem->SetInUse(0);
				pool->m_Used--;
				if (cur < end - 1) {
					*cur = *last;
				}
				NumElements--;
				end--;
				last--;
			} while (cur < end);
		}
	}
}

// (0x473ab0 cBoulderObject::cBoulderObject, cExplosionRenderer::cExplosionRenderer 0x473aa0, cExplosionBlastRing::cExplosionBlastRing 0x473b80 and cExplosionSmokingDebris's 0x473be0 are
// inline constructors the compiler emits here: see fxclients.h.)

// FUNCTION: LEGORACERS2 0x473bf0
int cExplosionManager::Update()
{
	sFxActive* cur = pElements;
	sFxActive* end = cur + NumElements;
	if (cur < end) {
		sFxActive* last = end - 1;
		do {
			if (cur->m_pItem->Update() == 0) {
				sFxPool* pool = cur->m_pPool;
				cur->m_pItem->SetInUse(0);
				pool->m_Used--;
				if (cur < end - 1) {
					*cur = *last;
				}
				NumElements--;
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
void cExplosionManager::Render()
{
	sFxActive* cur = pElements;
	sFxActive* end = cur + NumElements;
	for (; cur < end; cur++) {
		cur->m_pItem->Render();
	}
}

// FUNCTION: LEGORACERS2 0x473c80
void cExplosionManager::Shutdown()
{
	int i;
	cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
	for (i = 0x1f; i >= 0; i--) {
		cExplosionSmokingDebris* item = (cExplosionSmokingDebris*) ExplosionSmokingDebris.GetItem(i);
		sm->SfxRemoveSound(item->m_pSound);
		item->m_pHost->pRenderObject->pModel = pRockModel;
		item->m_pHost->ShutDownObject();
		if (item->m_pHost) {
			delete item->m_pHost;
		}
		item->m_pHost = 0;
	}

	for (i = 0xf; i >= 0; i--) {
		cRenderer::Instance()->UnloadTexture(BlastRingTextures[i], 1);
	}
	cRenderer::Instance()->UnloadTexture(HotFragmentsTexture, 1);
	cRenderer::Instance()->UnloadTexture(FiretrailTexture, 1);
	cRenderer::Instance()->UnloadTexture(FireballTexture, 1);

	ExplosionSparks.Shutdown();
	ExplosionScreenFlash.Shutdown();
	ExplosionSmokingDebris.Shutdown();
	ExplosionCampFires.Shutdown();
	ExplosionBlastRings.Shutdown();
	ExplosionHotFragments.Shutdown();
	ExplosionFireballs.Shutdown();

	if (pElements != 0) {
		operator delete(pElements);
		pElements = 0;
	}
	RockMapped = 0;
}

// Inline: the spawner's shut-down 0x473c80 expands it for six pools and calls this out-of-line copy for the
// seventh (inline budget, rules I1/I2).
// FUNCTION: LEGORACERS2 0x473ec0
inline void sFxPool::Shutdown()
{
	if (m_pData != 0) {
		for (int i = m_Count - 1; i >= 0; i--) {
			GetItem(i)->Shutdown();
		}
		operator delete(m_pData);
		m_pData = 0;
	}
}

// Take the first free item of a pool and mark it used, or 0.
static inline cExplosionRenderer* TakeFree(sFxPool* p_pool)
{
	int count = p_pool->m_Count;
	cExplosionRenderer* item = (cExplosionRenderer*) p_pool->m_pData;
	if (p_pool->m_Used == count) {
		return 0;
	}
	for (int i = 0; i < count; i++) {
		if (item->InUse == 0) {
			item->InUse = 1;
			return item;
		}
		item = (cExplosionRenderer*) ((char*) item + p_pool->m_Stride);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x473f00
cExplosionRenderer* cExplosionManager::GetElement(sFxPool* p_pool)
{
	if (NumElements == MaxElements) {
		return 0;
	}

	cExplosionRenderer* item = TakeFree(p_pool);
	if (item != 0) {
		pElements[NumElements].m_pPool = p_pool;
		pElements[NumElements].m_pItem = item;
		NumElements++;
	}
	return item;
}

// FUNCTION: LEGORACERS2 0x473f80
void cExplosionManager::InitiateFireball(const Vector& p_pos, float p_scale)
{
	cExplosionFireball* flip = (cExplosionFireball*) GetElement(&ExplosionFireballs);
	if (flip != 0) {
		flip->Initiate(p_pos, 80.0f, 0x10, FireballTexture);
	}
}

// FUNCTION: LEGORACERS2 0x473fb0
void cExplosionManager::InitiateHotFragments(const Vector& p_pos, float p_a, float p_b, int p_c, cBGRA p_colour, float p_d)
{
	cExplosionHotFragments* burst = (cExplosionHotFragments*) GetElement(&ExplosionHotFragments);
	if (burst != 0) {
		burst->Initiate(p_pos, p_a * 0.15f, (float) (int) cAtomPhysics::PhysicsFPS * p_b, HotFragmentsTexture, p_c, p_colour, p_d);
	}
}

// FUNCTION: LEGORACERS2 0x474010
void cExplosionManager::InitiateBlastRing(const Vector& p_pos, float p_a, float p_b, float p_c, float p_d, cBGRA p_colour1, cBGRA p_colour2, const Vector* p_e)
{
	cExplosionBlastRing* trail = (cExplosionBlastRing*) GetElement(&ExplosionBlastRings);
	if (trail != 0) {
		trail->Initiate(p_pos, p_a * 50.0f, p_b, (float) (int) cAtomPhysics::PhysicsFPS * p_c, p_d, 60.0f, 0x10, BlastRingTextures, p_colour1, p_colour2, (Vector*) p_e);
	}
}

// FUNCTION: LEGORACERS2 0x474070
void cExplosionManager::InitiateSmokingDebris(const Vector& p_pos, float p_a, int p_count, cModel* p_model)
{
	if (p_model == 0) {
		p_model = pRockModel;
	}

	if (cRandom::GetRandomWrapper()->m_CriticalEnabled != 0) {
		if (RockMapped == 0) {
			cTerrain2* terrain = gpRaceData->m_pBaseTerrain;
			RockMapped = 1;
			if (terrain != 0) {
				int id = terrain->m_RockTextureId;
				if (id != -1) {
					pRockModel->ReplaceTexture(-1, id);
				}
			}
		}

		if (p_count > 0) {
			sFxPool* pool = &ExplosionSmokingDebris;
			int n = p_count;
			do {
				cExplosionSmokingDebris* item = (cExplosionSmokingDebris*) GetElement(pool);
				if (item != 0) {
					item->Initiate(p_pos, p_model, 0.0f, 1, HotFragmentsTexture, 20.0f, 1.0f);
				}
				n--;
			} while (n != 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x474120
void cExplosionManager::InitiateScreenFlash(cBGRA p_colour, const Vector* p_pos, float p_speed, float p_range)
{
	sFxPool* pool = &ExplosionScreenFlash;
	cExplosionScreenFlash* sprite = (cExplosionScreenFlash*) GetElement(pool);
	if (sprite == 0) {
		sprite = (cExplosionScreenFlash*) (pool->m_Count <= 0 ? 0 : pool->m_pData);
	}
	sprite->Initiate(p_colour, 1.0f, 1.0f / ((float) (int) cAtomPhysics::PhysicsFPS * p_speed), p_pos, p_range);
}

// FUNCTION: LEGORACERS2 0x474170
void cExplosionManager::InitiateVolanicBoulder(const Vector& p_pos, float p_a, float p_b, cModel* p_model)
{
	if (cRandom::GetRandomWrapper()->m_CriticalEnabled != 0) {
		cModel* model = p_model;
		if (model == 0) {
			model = pRockModel;
		}

		cExplosionSmokingDebris* item = (cExplosionSmokingDebris*) GetElement(&ExplosionSmokingDebris);
		if (item != 0) {
			item->Initiate(p_pos, model, 100.0f, 8, FiretrailTexture, p_a, p_b);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4741d0
void cExplosionManager::Initiate(const Vector& p_pos, float p_scale, int p_type)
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
		InitiateScreenFlash(cBGRA(0xffff8000), 0, 1.0f, 1.0f);
	}
}
// (0x474280, the out-of-line copy of the inline cBGRA(int) the calls above convert 0xffff00 / 0 with, follows here:
// bgra.h.)
