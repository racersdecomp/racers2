#include "speedconv.h"
#include "legobrick.h"
#include "objflags.h"
#include "descinit.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "legocar.h"
#include "camera.h"
#include "gamestatics.h"
#include "memmanager.h"
#include "random.h"
#include "minifig.h"
#include "uniquebricks.h"
#include "starfx.h"
#include "flare.h"

#include "dustpuffs.h"
#include "surfacemanager.h"
#include "gamemanager.h"
#include "unk679e34.h"


// Unit 0x43e9f0 - 0x440610: the bricks that fly off a damaged car. Static initialisers: 2 pi
// (0x43e9f0/0x43ea00, maths.h), the statics of gamestatics.h (0x43ea10 - 0x43ea70) and the ring
// gDetachedBricksManager (0x43ea90/0x43eaa0).

// Engine constants of the 0x531448 pool that belong to this unit.
// GLOBAL: LEGORACERS2 0x531458
const float cDetachedBricksManager::m_SleepTime = 5.0f;
// GLOBAL: LEGORACERS2 0x53145c
const float cDetachedBricksManager::m_FadeTime = 7.0f;
// 0x5314b4 (1/3) is the linker-folded literal shared with joystick.cpp (0x4ed250): written as a literal in both.
// 0x5314b8 (8000.0) is a float literal (rule X2: x * 8000.0f loads local before 8000.0f).
// 0x531560 (1.3) is the linker-folded literal shared with worldrain.cpp (0x46b4d0): written as a literal in both (G92).
// 0x531564 (360.0) is a float literal (rule X2: t * 360.0f loads t before 360.0f).
// GLOBAL: LEGORACERS2 0x531568
const float g_unk0x531568 = 0.6f;


// The shell files of the car chassis models that get a shadow ("fly_shadow.tga").
// GLOBAL: LEGORACERS2 0x5423ac
const char* g_unk0x5423ac[4] = {"lom_hover chassis.md2", "lom_hover2 chassis.md2", "lom_hover3 chassis.md2",
								"arctic surfer.md2"};
// GLOBAL: LEGORACERS2 0x5423bc
int g_unk0x5423bc = 4;

// Number of bricks made so far (the brick names are "LegoBrick%d").
// GLOBAL: LEGORACERS2 0x56d2e8
int BrickID;

// GLOBAL: LEGORACERS2 0x56d100
cDetachedBricksManager gDetachedBricksManager;

// A function-local static of 0x43eb90 (0x56d148, 0xf8 bytes): the description every brick is built
// from. The original builds it from temporaries like effectspawner.cpp's boulder description (and car.cpp's
// wheel description): the model file name, the placement + mass + scale block and the name block are
// each built on the stack (in that order), copied into one 0xf0-byte sGeneralMobileDesc head, and that
// is copied into the static; then the manager (+0xf0) and the layout entry (+0xf4) are stored. Its
// (empty) destructor is registered with atexit.



// SIZE 0x38


// SIZE 0xf8
struct sBrickDesc {
	sBrickDesc(const sInitGeneralMobile& p_head, cCarBrickManager* p_owner) : m_head(p_head), m_owner(p_owner), m_entry(0) {}
	~sBrickDesc() {}

	sInitGeneralMobile m_head; // 0x00
	cCarBrickManager* m_owner; // 0xf0
	sBrickEntry* m_entry;  // 0xf4
};

// FUNCTION: LEGORACERS2 0x43eab0
cDetachedBricksManager::cDetachedBricksManager()
{
	FUN_0043eac0();
}

// FUNCTION: LEGORACERS2 0x43eac0
void cDetachedBricksManager::FUN_0043eac0()
{
	m_head = 0;
	for (int i = 0; i < 16; i++) {
		m_items[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43eae0
void cDetachedBricksManager::FUN_0043eae0(cLegoCarBrick* p_brick)
{
	cLegoCarBrick* old = m_items[m_head];
	if (old) {
		old->m_unk0x1b0 |= 0x10;
	}
	m_items[m_head] = p_brick;
	m_head = (m_head + 1) & 0xf;
}

// FUNCTION: LEGORACERS2 0x43eb10
void cDetachedBricksManager::FUN_0043eb10(cLegoCarBrick* p_brick)
{
	// The original does not advance the slot (it only ever looks at the oldest entry).
	int i = 0;
	cLegoCarBrick** slot = &m_items[m_head];
	while (i < 16) {
		if (*slot == p_brick) {
			*slot = 0;
			return;
		}
		i++;
	}
}

// FUNCTION: LEGORACERS2 0x43eb40
cCarBrickManager::cCarBrickManager(sInitCarBrickManager* p_desc)
	: cObject(tGeneralP1, (sObjectDesc*) p_desc, 0), m_unk0x58(*(cLegoCar**) ((char*) p_desc + 0x38)), m_unk0x5c(*(sBrickList**) ((char*) p_desc + 0x34)), m_unk0x68(0), m_unk0x6c(0)
{
}

// The smallest and largest corner coordinates of a box (the loop of cBoundingBox::CalculateCircular). UNSURE-NAME: no
// PS2 symbol (MW inlines it). op93: InitialiseBody's share leaves it a budget of 66 (c2 --inltrace), so Vector::Min / Max
// are refused inside it and called (0x43f1c0 / 0x43f200), as in the original. CalculateCircular does not use it (0x4a9880
// expands its Min).
static inline void GetExtents(const cBoundingBox& p_box, Vector& p_min, Vector& p_max)
{
	p_min.m_x = 2147483648.0f;
	p_min.m_y = 2147483648.0f;
	p_min.m_z = 2147483648.0f;
	p_max.m_x = -2147483648.0f;
	p_max.m_y = -2147483648.0f;
	p_max.m_z = -2147483648.0f;
	for (int i = 0; i < 8; i++) {
		p_min.Min(p_box.m_corners[i]);
		p_max.Max(p_box.m_corners[i]);
	}
}

// The car body (the last layout entry): the shell model goes on the car, with the fly shadow for the hover / surfer
// chassis, and the shadow is sized from the model's box.
inline void cCarBrickManager::InitialiseBody(sBrickEntry* p_entry, cLegoUniqueBlocks* p_unique)
{
	cModel* model = p_unique->GetUniqueModel(p_entry->m_brickId, 0);
	tBrickType category;
	sFileName* name = p_unique->GetName(p_entry->m_brickId, category);
	cRenderObject* inst = m_unk0x58->m_pRenderObject;
	int length = strlen(name->m_name);
	char* shadow = 0;
	m_unk0x68 = (int) inst->m_pModel;
	inst->m_pModel = model;
	int index = length;
	while (index >= 0 && name->m_name[index] != '\\') {
		index--;
	}
	if ((unsigned int) (length - index) < 0x20) {
		char base[0x20];
		strcpy(base, name->m_name + index + 1);
		strlwr(base);
		int i = 0;
		while (i < g_unk0x5423bc) {
			if (strcmp(base, g_unk0x5423ac[i]) == 0) {
				if (i < g_unk0x5423bc) {
					shadow = "game data\\common\\effects\\shadow\\fly_shadow.tga";
				}
				break;
			}
			i++;
		}
	}
	inst->SetShadowable(1, shadow, 1);

	Vector lo;
	Vector hi;
	GetExtents(*model->m_bounds, lo, hi);
	float width = hi.m_x - lo.m_x;
	float depth = hi.m_z - lo.m_z;
	if (width < 2.0f) {
		width = 2.0f;
	}
	else if (width > 5.0f) {
		width = 5.0f;
	}
	if (depth < 2.0f) {
		depth = 2.0f;
	}
	else if (depth > 5.0f) {
		depth = 5.0f;
	}
	model->m_shadow->SetDimensions(*model->m_bounds, 2.0f - (width - 2.0f) * 0.33333334f,
								  1.5f - (float) ((depth - 2.0f) * 0.33333334f) * 0.5f); // D27: the cast keeps both fmuls
}

// FUNCTION: LEGORACERS2 0x43eb90
void cCarBrickManager::InitialiseObject()
{
	gDetachedBricksManager.FUN_0043eac0();

	static sBrickDesc DefaultBrick(
		sInitGeneralMobile(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("LegoBrick"), &String24(g_emptyName)), sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 1.5f, 0.8f, 0), 10.0f, MatDiag(0.1f, 0.1f, 0.1f)), "game data\\objects\\bricks\\square\\1X1 black.MD2"),
		this);

	if (!GetControl().GetMemAlloced()) {
		m_unk0x60 = 0;
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		m_unk0x64 = (cLegoCarBrick**) mm->GetMemory(m_unk0x5c->m_count * 4, "array of GM ptrs for carbricks");
		cLegoCarBrick** bricks = m_unk0x64;
		cLegoUniqueBlocks* unique = gTheGameManager.m_pUniqueBlocksManager;
		int count = m_unk0x5c->m_count;
		if (count > 0) {
			for (int n = 0; n < count; n++, bricks++) {
				sBrickEntry* entry = &m_unk0x5c->m_entries[n];
				if (entry == &m_unk0x5c->m_entries[m_unk0x5c->m_count - 1]) {
					// the car body: show the shell model on the car and give it a shadow
					InitialiseBody(entry, unique);
				}
				else {
					char name[0x18]; // orig: 24 bytes, it shares the quaternion temporary's slot (frame 0x264)
					DefaultBrick.m_entry = entry;
					DefaultBrick.m_owner = this;
					sprintf(name, "LegoBrick%d", BrickID++);
					strcpy(DefaultBrick.m_head.m_head.m_name.m_name, name);
					cLegoCarBrick* brick = new cLegoCarBrick(*((sGeneralMobileDesc*) &DefaultBrick));
					*bricks = brick;
					brick->GetControl().SetNoAutoDelete(1);
					int brickId = entry->m_brickId;
					cModel* model = unique->GetUniqueModel(brickId, 0);
					brick->m_pRenderObject->m_pModel = model;
					if (gpRenderer->UsesShadowVolumes() == 1) {
						model->SetShadowable(1, 0, 1);
					}
					brick->ManageTextureAnimation(1, m_unk0x58);
					m_unk0x60++;
				}
			}
		}
		m_unk0x58->m_unk0x29c = new cCarShellManager;
		m_unk0x58->m_unk0x29c->InitialiseObject(m_unk0x58);
	}

	cObject::InitialiseObject();
	m_unk0x70 = 0;
	int count = m_unk0x5c->m_count;
	cLegoCarBrick** bricks = m_unk0x64;
	for (int i = 0; i < count; i++, bricks++) {
		if (&m_unk0x5c->m_entries[i] != &m_unk0x5c->m_entries[m_unk0x5c->m_count - 1]) {
			cLegoCarBrick* b = *bricks;
			b->InitialiseObject();
			b->m_unk0x1b0 = 0;
			AttatchBrickToCar(i, 0.0f);
		}
	}
	m_unk0x74 = 0;
}

// 0x43f1c0 / 0x43f200: out-of-line copies of the inline Vector::Min / Vector::Max (maths.h), refused inside GetExtents
// inside InitialiseBody (op93).

// 0x43f240 is the empty destructor registered for DefaultBrick of 0x43eb90 (compiler-generated).

// FUNCTION: LEGORACERS2 0x43f250
void cCarBrickManager::ShutDownObject()
{
	int count = m_unk0x5c->m_count;
	int last = count - 1;
	cLegoCarBrick** slots = m_unk0x64;
	int i;
	for (i = last; i >= 0; i--) {
		if (&m_unk0x5c->m_entries[i] != &m_unk0x5c->m_entries[m_unk0x5c->m_count - 1]) {
			cLegoCarBrick* brick = slots[i];
			cRenderObject* inst = brick->m_pRenderObject;
			cModel* model = inst->m_pModel;
			brick->ManageTextureAnimation(0, m_unk0x58);
			if (gpRenderer->UsesShadowVolumes() == 1) {
				model->SetShadowable(0, 0, 1);
			}
			cCollisionObject* handle = *(cCollisionObject**) ((char*) brick->cObject::m_pPhysicsObject + 8);
			if (handle) {
				cCollisionSystem::Delete(handle);
			}
			inst->m_pModel = 0;
			brick->ShutDownObject();
		}
	}
	m_unk0x58->m_pRenderObject->m_pModel = 0;
	cObject::ShutDownObject();
	if (GetControl().GetMemAlloced()) {
		m_unk0x58->m_unk0x29c->DeleteBricks();
		cCarShellManager* shell = m_unk0x58->m_unk0x29c;
		if (shell) {
			delete shell;
		}
		m_unk0x58->m_unk0x29c = 0;
		cLegoCarBrick** slot = &m_unk0x64[count - 1];
		cLegoUniqueBlocks* unique = gTheGameManager.m_pUniqueBlocksManager;
		if (last >= 0) {
			int offset = last * 0x14;
			int remaining = last + 1;
			do {
				sBrickEntry* entry = (sBrickEntry*) ((char*) m_unk0x5c + offset + 0x24);
				if (entry == &m_unk0x5c->m_entries[m_unk0x5c->m_count - 1]) {
					unsigned int brickId = entry->m_brickId;
					cModel* model = unique->GetUniqueModel(brickId, 0);
					model->SetShadowable(0, 0, 1);
					m_unk0x58->m_pRenderObject->m_pModel = (cModel*) m_unk0x68;
				}
				else {
					unique->GetUniqueModel(entry->m_brickId, 0);
					if (*slot) {
						delete *slot;
					}
				}
				offset -= 0x14;
				slot--;
				remaining--;
			} while (remaining != 0);
		}
		cMemorySystem* mem = cMemorySystem::GetMemorySys();
		mem->FreeMemory(m_unk0x64);
	}
}

// FUNCTION: LEGORACERS2 0x43f430
int cCarBrickManager::UpdateObject(float p_time)
{
	int count = m_unk0x60;
	cLegoCarBrick** slot = m_unk0x64;
	if (count > 0) {
		int n = count;
		do {
			cLegoCarBrick* brick = *slot;
			if ((brick->m_unk0x1b0 & 2) != 0) {
				brick->m_unk0x1b8 -= p_time;
				if (brick->m_unk0x1b8 < 0.0f) {
					brick->m_unk0x1b0 = (brick->m_unk0x1b0 & ~2) | 1;
					m_unk0x58->PutWheelsBackOn();
				}
			}
			slot++;
			n--;
		} while (n != 0);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x43f4a0
void cCarBrickManager::DetatchAllBricks(float p_a)
{
	for (int i = 0; i < m_unk0x60; i++) {
		cLegoCarBrick* brick = m_unk0x64[i];
		if (!(brick->m_unk0x1b0 & 4) && !(brick->m_unk0x1b0 & 8)) { // neither loose nor done
			DetatchBrickFromCar(i, p_a);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43f4e0
int cCarBrickManager::DetatchNextBrick(float p_a)
{
	for (int i = 0; i < m_unk0x60; i++) {
		if (((m_unk0x64[i]->m_unk0x1b0) & 1) != 0) {
			DetatchBrickFromCar(i, p_a);
			return 1;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x43f520
int cCarBrickManager::AttatchNextBrick(float p_a)
{
	for (int i = m_unk0x60; i > 0; i--) {
		if ((m_unk0x64[i - 1]->m_unk0x1b0 & 4) != 0) {
			AttatchBrickToCar(i - 1, p_a);
			return 1;
		}
	}
	return 0;
}

// m_unk0x1b0 state updates. The original writes them through a reference parameter: the store then stays
// above the loads that follow it (REF-1; a direct member update lets c2 hoist those loads above it).
static inline void SetBrickLoose(unsigned int& p_state)
{
	p_state = (p_state & ~1) | 4;
}

static inline void ClearBrickDone(unsigned int& p_state)
{
	p_state = p_state & ~8;
}

// FUNCTION: LEGORACERS2 0x43f560
void cCarBrickManager::DetatchBrickFromCar(int p_index, float p_unused)
{
	cLegoCar* car = m_unk0x58;
	car->PlayDetatchBrickSound();
	cLegoCarBrick* brick = m_unk0x64[p_index];
	brick->m_unk0x1b0 = (brick->m_unk0x1b0 & ~1) | 4;
	brick->m_unk0x1b4 = 0.0f;
	cCollisionSystem::EnableCollisions(brick->GetCollisionObject());
	void* p = m_unk0x58->m_unk0x1bc;
	int t = *(int*) ((char*) p + 0x60);
	brick->m_physicsGroup = t + 2;
	Vector v;
	float rx = cRandom::GetRandomWrapper()->FUN_inline_RandFloat();
	v.m_x = rx - 0.5f;
	v.m_y = cRandom::GetRandomWrapper()->FUN_inline_RandFloat();
	v.m_z = cRandom::GetRandomWrapper()->FUN_inline_RandFloat();
	brick->m_unk0x1a0 = m_unk0x58->GetVel();
	v.m_z -= 0.5f;
	v *= 8000.0f;
	brick->m_unk0x194 = v;
	brick->m_unk0x1ac |= 3;
	m_unk0x58->m_unk0x29c->DetachBrick(p_index);
	gDetachedBricksManager.FUN_0043eae0(brick);
	m_unk0x70--;
}

// FUNCTION: LEGORACERS2 0x43f710
void cCarBrickManager::AttatchBrickToCar(int p_index, float p_time)
{
	cLegoCarBrick* brick = m_unk0x64[p_index];
	gDetachedBricksManager.FUN_0043eb10(brick);
	cCollisionSystem::DisableCollisions((cCollisionObject*) brick->GetCollisionObject());
	brick->m_physicsGroup = *(int*) ((char*) m_unk0x58->m_unk0x1bc + 0x60);
	ClearBrickDone(brick->m_unk0x1b0);
	brick->GetControl().SetPhysicsSleep(0);
	brick->GetControl().SetRenderSleep(0);
	brick->GetControl().SetUpdateSleep(0);
	brick->FUN_0043ffe0();
	brick->m_unk0x1b0 &= ~4;
	unsigned int state = brick->m_unk0x1b0;
	if (p_time == 0.0f) {
		brick->m_unk0x1b0 = state | 1;
	}
	else {
		brick->m_unk0x194 = MakeVector(0.0f, 0.0f, 0.0f);
		brick->m_unk0x1a0 = MakeVector(0.0f, 0.0f, 0.0f);
		brick->m_unk0x1ac |= 3;
		brick->m_unk0x1b0 = state | 2;
		brick->m_unk0x1b8 = p_time;
	}
	m_unk0x58->m_unk0x29c->AttachBrick(p_index, brick);
	m_unk0x70++;
}

// FUNCTION: LEGORACERS2 0x43f870
cLegoCarBrick::cLegoCarBrick(sGeneralMobileDesc& p_desc)
	: cUnk0x5308d0(11, &p_desc), m_unk0x18c(((sBrickDesc*) &p_desc)->m_owner), m_initPosition(((sBrickDesc*) &p_desc)->m_entry)
{
	m_unk0x1ac = 0;
	m_unk0x1bc = 0;
}

// 0x43f910 cLegoCarBrick::GetObjectSize is in-class (header).

// FUNCTION: LEGORACERS2 0x43f920
void cLegoCarBrick::InitialiseObject()
{
	cGeneralMobile::InitialiseObject();
	GetControl().SetAIData(1);
	if (!GetControl().GetMemAlloced()) {
		if (m_unk0x18c->m_unk0x58->m_unk0x1bc->CanHaveShield() == 1) {
			gTheGameManager.AddToShieldAnimator(m_pRenderObject, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43f970
void cLegoCarBrick::ShutDownObject()
{
	if (m_unk0x18c->m_unk0x58->m_unk0x1bc->CanHaveShield() == 1) {
		gTheGameManager.RemoveFromShieldAnimator(m_pRenderObject);
	}
	cGeneralMobile::ShutDownObject();
}

// The statics of 0x43f9b0 / 0x440070: four quaternions built from constant temporaries.
struct sBrickRotations2 {
	sBrickRotations2()
	{
		{
			Vector v;
			v.m_x = 0.0f;
			v.m_y = 0.0f;
			v.m_z = 0.0f;
			*(Vector*) &m_q[0] = v;
			m_q[0].m_w = 1.0f;
		}
		{
			Vector v;
			v.m_x = 0.0f;
			v.m_y = 0.70711f;
			v.m_z = 0.0f;
			*(Vector*) &m_q[1] = v;
			m_q[1].m_w = 0.70711f;
		}
		{
			Vector v;
			v.m_x = 0.0f;
			v.m_y = 1.0f;
			v.m_z = 0.0f;
			*(Vector*) &m_q[2] = v;
			m_q[2].m_w = 0.0f;
		}
		{
			Vector v;
			v.m_x = 0.0f;
			v.m_y = 0.70711f;
			v.m_z = 0.0f;
			*(Vector*) &m_q[3] = v;
			m_q[3].m_w = -0.70711f;
		}
	}
	~sBrickRotations2() {}

	Quaternion m_q[4];
};

// Float copies of two car-parameter fields: the original copies them through the FPU, which a
// by-value inline getter reproduces (a direct member read compiles to an integer mov).

// FUNCTION: LEGORACERS2 0x43f9b0
int cLegoCarBrick::UpdateObject(float p_time)
{
	unsigned int state = m_unk0x1b0;
	if ((state & 4) != 0) {
		// loose: it fades in and out of the world
		m_unk0x1b4 = p_time + m_unk0x1b4;
		int fading = (state >> 4) & 1;
		if (m_unk0x1b4 < cDetachedBricksManager::m_SleepTime && !fading) {
			goto check;
		}
		if (m_unk0x1b4 < cDetachedBricksManager::m_SleepTime && fading) {
			m_unk0x1b4 = cDetachedBricksManager::m_SleepTime;
		}
		cCollisionSystem::DisableCollisions((cCollisionObject*) GetCollisionObject());
		{
			p_time = (m_unk0x1b4 - cDetachedBricksManager::m_SleepTime) / (cDetachedBricksManager::m_FadeTime - cDetachedBricksManager::m_SleepTime);
			SetFading(0);
			m_fadeValue = p_time;
		}
		GetControl().SetPhysicsSleep(1);
	check:
		state = m_unk0x1b0;
		int done = (state >> 3) & 1;
		if (m_unk0x1b4 >= cDetachedBricksManager::m_FadeTime) {
			done = 1;
		}
		if (done) {
			m_unk0x1b0 = (state & 0xffffffef) | 8;
			GetControl().SetPhysicsSleep(1);
			GetControl().SetRenderSleep(1);
			GetControl().SetUpdateSleep(1);
			SetFading(1);
			*((char*) cObject::m_pPhysicsObject + 0xa0) = 0;
			cCollisionSystem::DisableCollisions((cCollisionObject*) GetCollisionObject());
		}
		goto end;
	}

	{
		// on the car, or coming back to it
		if ((state & 8) != 0) {
			return 1;
		}
		static sBrickRotations2 BrickRots;
		cLegoCar* car = m_unk0x18c->m_unk0x58;
		cLegoRacer* params = car->m_unk0x1bc;
		cMobilePhysics* body = (cMobilePhysics*) ((char*) car + 0x58);
		Vector base = *body->GetPos();
		base += params->m_unk0x130;
		Quaternion rot = *body->GetRot();
		rot *= params->FUN_inline_GetTilt();
		params = m_unk0x18c->m_unk0x58->m_unk0x1bc;
		if (m_unk0x1b0 & 1) {
			if (params != 0) {
				m_fadeValue = params->FUN_inline_GetUnk0x70();
				if (params->CanHaveShield() == 1) {
					cRenderObject* model = m_pRenderObject;
					model->m_materialIndex = *(short*) ((char*) params + 0x1cc);
					model->FUN_0043ff70();
					m_pRenderObject->SetForcedTexture(params->m_forcedTexture);
					m_pRenderObject->m_flags |= 0x20;
					if (*(float*) ((char*) params + 0x1ac) > 0.0f) {
						gTheGameManager.SetShieldAnimator(m_pRenderObject, params->FUN_inline_GetUnk0x1b0());
					}
				}
			}
		}
		else {
			cRenderObject* inst = m_pRenderObject;
			m_fadeValue = 0;
			inst->m_materialIndex = -1;
			if (*(int*) &inst->m_textureBlend == -1) {
				inst->m_flags &= ~0x10;
			}
			else {
				inst->m_flags |= 0x10;
			}
			*(int*) &m_pRenderObject->m_textureBlend = -1;
		}
		if (params != 0) {
			int follow = *(int*) ((char*) params + 0x80);
			cCamera* camera = *(cCamera**) ((char*) params + 0x84);
			if (follow != 0) {
				m_renderInAllCameras = 1;
			}
			else {
				m_pRenderCam = camera;
				m_renderInAllCameras = 0;
			}
		}

		Vector pos = m_initPosition->m_pos;
		Matrix matrix;
		matrix = rot;
		pos *= matrix;
		pos.m_x = base.m_x + pos.m_x;
		pos.m_y = base.m_y + pos.m_y;
		pos.m_z = base.m_z + pos.m_z;
		if (m_initPosition->m_rot != 0) {
			rot *= BrickRots.m_q[m_initPosition->m_rot];
		}
		if (m_unk0x1b0 & 1) {
			((cMobilePhysics*) ((char*) this + 0x58))->SetPos(pos);
			((cMobilePhysics*) ((char*) this + 0x58))->SetRot(rot);
			return 1;
		}

		// coming back: spiral in towards the place on the car
		float t = m_unk0x1b8;
		Vector offset;
		float rise = t * 1.5f;
		offset.m_y = rise;
		float angle = (g_pi * 0.0055555557f) * (t * 360.0f);
		offset.m_x = ((float) cos(angle) * 1.3f) * t;
		offset.m_z = (sinf(angle) * 1.3f) * t;
		float half = angle * t * 0.5f;
		Quaternion spin;
		*(Vector*) &spin = Vector(0.0f, sinf(half), 0.0f);
		spin.m_w = cosf(half);
		float px = pos.m_x;
		float py = pos.m_y;
		float pz = pos.m_z;
		pos.m_x = px + offset.m_x;
		pos.m_y = py + offset.m_y;
		pos.m_z = pz + offset.m_z;
		spin *= rot;
		rot = spin;
		((cMobilePhysics*) ((char*) this + 0x58))->SetPos(pos);
		((cMobilePhysics*) ((char*) this + 0x58))->SetRot(rot);
		gTheGameManager.m_pEffectsManager->m_pFXSparkles->StartSparkle(pos);
	}
end:
	return 1;
}

// FUNCTION: LEGORACERS2 0x43ff70
void cRenderObject::FUN_0043ff70()
{
	if (m_materialIndex == -1 && *(int*) &m_textureBlend == -1) {
		m_flags &= ~0x10;
	}
	else {
		m_flags |= 0x10;
	}
}

// 0x43ffb0 is the empty destructor registered for BrickRots of 0x43f9b0 (compiler-generated).

// FUNCTION: LEGORACERS2 0x43ffc0
int cLegoCarBrick::PreparePhysics()
{
	if (m_unk0x1b0 & 4) {
		return cGeneralMobile::PreparePhysics();
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x43ffe0
void cLegoCarBrick::FUN_0043ffe0()
{
	m_unk0x194 = Vector(0.0f, 0.0f, 0.0f);
	m_unk0x1a0 = Vector(0.0f, 0.0f, 0.0f);
	m_unk0x1ac = 0;
}

// FUNCTION: LEGORACERS2 0x440060
int cLegoCarBrick::GetInitPosition() const
{
	return (int) m_initPosition;
}

// FUNCTION: LEGORACERS2 0x440070
Quaternion* cLegoCarBrick::FUN_00440070()
{
	static sBrickRotations2 BrickRots;
	int index = m_initPosition->m_rot;
	if (index < 0 || index >= 4) {
		return &BrickRots.m_q[0];
	}
	return &BrickRots.m_q[index];
}

// 0x4401d0 is the empty destructor registered for BrickRots of 0x440070 (compiler-generated).

// FUNCTION: LEGORACERS2 0x4401e0
int cLegoCarBrick::UpdatePhysics()
{
	if ((m_unk0x1b0 & 4) == 0) {
		return 0;
	}
	if (m_unk0x1ac != 0) {
		if (m_unk0x1ac & 1) {
			Vector& dst = m_f; // UNSURE-REF: reference local reproduces original order; author intent unverified
			Vector& src = m_unk0x194; // UNSURE-REF: reference local reproduces original order; author intent unverified
			dst = src;
		}
		if (m_unk0x1ac & 2) {
			Vector& src = m_unk0x1a0; // UNSURE-REF: reference local reproduces original order; author intent unverified
			Vector& dst = m_vel; // UNSURE-REF: reference local reproduces original order; author intent unverified
			Vector v = src;
			dst = v;
			v *= m_mass;
			m_p = v;
		}
		m_unk0x1ac = 0;
	}
	return cGeneralMobile::UpdatePhysics();
}

// FUNCTION: LEGORACERS2 0x4402b0
void cLegoCarBrick::CollisionEffectCallBack(sContact* p_contact)
{
	sMiniFigContact* contact = (sMiniFigContact*) p_contact;
	cMobilePhysics* mine = contact->m_unk0x28;
	cMobilePhysics* other = contact->m_unk0x2c;
	Vector point = contact->m_unk0x00;
	Vector* pos = mine->GetPos();
	point.m_x = point.m_x + pos->m_x;
	point.m_y = point.m_y + pos->m_y;
	point.m_z = point.m_z + pos->m_z;
	if (contact->m_unk0x2c == (cMobilePhysics*) cObject::m_pPhysicsObject) {
		other = contact->m_unk0x28;
	}
	sSurface params;
	other->GetSurfacePropsAtPos(params, point, 1.0f);
	gpLegoCollisionEffects->FUN_004403f0(&point, ((cUnk0x4403a0*) &contact->m_unk0x30)->FUN_004403a0(), sMiniFigColour(params.m_colour), params.m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x4403d0
sMiniFigColour::sMiniFigColour(const cRGBA& p_colour)
{
	m_bytes[2] = p_colour.m_r;
	m_bytes[1] = p_colour.m_g;
	m_bytes[0] = p_colour.m_b;
	m_bytes[3] = p_colour.m_a;
}

// FUNCTION: LEGORACERS2 0x4403f0
void cUnk0x5430f8::FUN_004403f0(const Vector* p_pos, float p_strength, sMiniFigColour p_colour, float p_scale)
{
	if (p_strength >= 10.0f) {
		if (p_strength > 30.0f) {
			p_strength = 30.0f;
		}
		cRandom* random = cRandom::GetRandomWrapper();
		cRandqfloat* rnd = &random->m_float1;
		rnd->m_seed = rnd->m_seed * rnd->m_mul + rnd->m_add;
		unsigned int rbits = (rnd->m_seed & rnd->m_mask) | *(unsigned int*) &rnd->m_scale;
		p_strength = ((*(float*) &rbits - 1.0f) * 0.8f + 0.6f)
					* ((p_strength - 10.0f) * 0.05f) * g_unk0x531568
				+ 0.4f;
		if (p_scale > 0.5f) {
			p_scale = 0.5f;
		}
		float scaled = p_scale * 0.4f;
		p_scale = scaled * 255.0f;
		unsigned int alpha = FloatToInt(p_scale);
		if ((alpha & 0x80000000) != 0) {
			alpha = 0;
		}
		else if (alpha > 0xff) {
			alpha = 0xff;
		}
		p_colour.m_bytes[2] = (p_colour.m_bytes[2] * alpha) >> 8;
		p_colour.m_bytes[1] = (p_colour.m_bytes[1] * alpha) >> 8;
		p_colour.m_bytes[0] = (p_colour.m_bytes[0] * alpha) >> 8;
		p_colour.m_bytes[3] = (p_colour.m_bytes[3] * alpha) >> 8;
		Vector at = *p_pos;
		at.m_x += (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * 0.5f - 0.25f;
		at.m_z += (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * 0.5f - 0.25f;
		at.m_y = p_strength * 0.5f + at.m_y;
		gTheGameManager.m_pEffectsManager->m_pDustPuffs->MakeDustParticle(at, *(const cBGRA*) p_colour.m_bytes, p_strength, 0.0f);
	}
}

// FUNCTION: LEGORACERS2 0x4405d0
void cLegoCarBrick::ManageTextureAnimation(int p_flag, cLegoCar* p_car)
{
	p_car->ManageTextureAnimation(p_flag, m_pRenderObject);
}
