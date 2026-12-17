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
#include "aicontroller.h"


// The bricks that fly off a damaged car. Static initialisers: 2 pi (0x43e9f0/0x43ea00, maths.h), the statics of
// gamestatics.h (0x43ea10 - 0x43ea70) and gDetachedBricksManager (0x43ea90/0x43eaa0).

// GLOBAL: LEGORACERS2 0x531458
const float cDetachedBricksManager::m_SleepTime = 5.0f;
// GLOBAL: LEGORACERS2 0x53145c
const float cDetachedBricksManager::m_FadeTime = 7.0f;
// 1/3, 8000.0, 1.3 and 360.0 must be literals, not named constants (operand load order and literal sharing).
// GLOBAL: LEGORACERS2 0x531568
const float g_unk0x531568 = 0.6f;


// The shell files of the car chassis models that get a shadow ("fly_shadow.tga").
// GLOBAL: LEGORACERS2 0x5423ac
const char* HoverChassis[4] = {"lom_hover chassis.md2", "lom_hover2 chassis.md2", "lom_hover3 chassis.md2",
								"arctic surfer.md2"};
// GLOBAL: LEGORACERS2 0x5423bc
int NumHoverChassis = 4;

// Number of bricks made so far (the brick names are "LegoBrick%d").
// GLOBAL: LEGORACERS2 0x56d2e8
int BrickID;

// GLOBAL: LEGORACERS2 0x56d100
cDetachedBricksManager gDetachedBricksManager;

// Description every brick is built from (a static of cCarBrickManager::InitialiseObject).
// SIZE 0xf8
struct sInitLegoCarBrick : public sInitGeneralMobile {
	sInitLegoCarBrick(const sInitGeneralMobile& p_head, cCarBrickManager* p_owner) : sInitGeneralMobile(p_head), m_owner(p_owner), m_entry(0) {}
	~sInitLegoCarBrick() {}

	cCarBrickManager* m_owner; // 0xf0
	sBrickCreationInfo* m_entry;  // 0xf4
};

// FUNCTION: LEGORACERS2 0x43eab0
cDetachedBricksManager::cDetachedBricksManager()
{
	Clear();
}

// FUNCTION: LEGORACERS2 0x43eac0
void cDetachedBricksManager::Clear()
{
	m_head = 0;
	for (int i = 0; i < 16; i++) {
		m_items[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43eae0
void cDetachedBricksManager::AddBrick(cLegoCarBrick* p_brick)
{
	cLegoCarBrick* old = m_items[m_head];
	if (old) {
		old->m_state |= 0x10;
	}
	m_items[m_head] = p_brick;
	m_head = (m_head + 1) & 0xf;
}

// FUNCTION: LEGORACERS2 0x43eb10
void cDetachedBricksManager::RemoveBrick(cLegoCarBrick* p_brick)
{
	// The slot is never advanced: only the oldest entry is checked.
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
	: cObject(tGeneralP1, p_desc, 0), m_car(p_desc->m_car), m_layout(p_desc->m_layout), m_carModel(0), m_unk0x6c(0)
{
}

// The car body (the last layout entry): the shell model goes on the car, with the fly shadow for the hover / surfer
// chassis, and the shadow is sized from the model's box.
inline void cCarBrickManager::InitialiseBody(sBrickCreationInfo* p_entry, cLegoUniqueBlocks* p_unique)
{
	cModel* model = p_unique->GetUniqueModel(p_entry->m_brick, 0);
	tBrickType category;
	sFileName* name = p_unique->GetName(p_entry->m_brick, category);
	cRenderObject* inst = m_car->m_pRenderObject;
	int length = strlen(name->m_name);
	char* shadow = 0;
	m_carModel = (int) inst->m_pModel;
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
		while (i < NumHoverChassis) {
			if (strcmp(base, HoverChassis[i]) == 0) {
				if (i < NumHoverChassis) {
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
	model->m_bounds->GetExtents(lo, hi);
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
								  1.5f - (float) ((depth - 2.0f) * 0.33333334f) * 0.5f); // the cast keeps both multiplies
}

// FUNCTION: LEGORACERS2 0x43eb90
void cCarBrickManager::InitialiseObject()
{
	gDetachedBricksManager.Clear();

	static sInitLegoCarBrick DefaultBrick(
		sInitGeneralMobile(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("LegoBrick"), &String24(g_emptyName)), sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 1.5f, 0.8f, 0), 10.0f, MatDiag(0.1f, 0.1f, 0.1f)), "game data\\objects\\bricks\\square\\1X1 black.MD2"),
		this);

	if (!GetControl().GetMemAlloced()) {
		m_numBricks = 0;
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		m_bricks = (cLegoCarBrick**) mm->GetMemory(m_layout->m_count * 4, "array of GM ptrs for carbricks");
		cLegoCarBrick** bricks = m_bricks;
		cLegoUniqueBlocks* unique = gTheGameManager.m_pUniqueBlocksManager;
		int count = m_layout->m_count;
		if (count > 0) {
			for (int n = 0; n < count; n++, bricks++) {
				sBrickCreationInfo* entry = &m_layout->m_bricks[n];
				if (entry == &m_layout->m_bricks[m_layout->m_count - 1]) {
					// the car body: show the shell model on the car and give it a shadow
					InitialiseBody(entry, unique);
				}
				else {
					char name[0x18]; // must be 24 bytes: it shares a temporary's stack slot
					DefaultBrick.m_entry = entry;
					DefaultBrick.m_owner = this;
					sprintf(name, "LegoBrick%d", BrickID++);
					strcpy(DefaultBrick.m_name.m_name, name);
					cLegoCarBrick* brick = new cLegoCarBrick(DefaultBrick);
					*bricks = brick;
					brick->GetControl().SetNoAutoDelete(1);
					int brickId = entry->m_brick;
					cModel* model = unique->GetUniqueModel(brickId, 0);
					brick->m_pRenderObject->m_pModel = model;
					if (gpRenderer->UsesShadowVolumes() == 1) {
						model->SetShadowable(1, 0, 1);
					}
					brick->ManageTextureAnimation(1, m_car);
					m_numBricks++;
				}
			}
		}
		m_car->m_shellManager = new cCarShellManager;
		m_car->m_shellManager->InitialiseObject(m_car);
	}

	cObject::InitialiseObject();
	m_numBricksOnCar = 0;
	int count = m_layout->m_count;
	cLegoCarBrick** bricks = m_bricks;
	for (int i = 0; i < count; i++, bricks++) {
		if (&m_layout->m_bricks[i] != &m_layout->m_bricks[m_layout->m_count - 1]) {
			cLegoCarBrick* b = *bricks;
			b->InitialiseObject();
			b->m_state = 0;
			AttatchBrickToCar(i, 0.0f);
		}
	}
	m_unk0x74 = 0;
}

// 0x43f1c0 / 0x43f200 are the out-of-line copies of Vector::Min / Max used by InitialiseBody.

// 0x43f240 is the empty destructor registered for DefaultBrick of 0x43eb90 (compiler-generated).

// FUNCTION: LEGORACERS2 0x43f250
void cCarBrickManager::ShutDownObject()
{
	int count = m_layout->m_count;
	int last = count - 1;
	cLegoCarBrick** slots = m_bricks;
	int i;
	for (i = last; i >= 0; i--) {
		if (&m_layout->m_bricks[i] != &m_layout->m_bricks[m_layout->m_count - 1]) {
			cLegoCarBrick* brick = slots[i];
			cRenderObject* inst = brick->m_pRenderObject;
			cModel* model = inst->m_pModel;
			brick->ManageTextureAnimation(0, m_car);
			if (gpRenderer->UsesShadowVolumes() == 1) {
				model->SetShadowable(0, 0, 1);
			}
			cCollisionObject* handle = brick->cObject::m_pPhysicsObject->m_pCollObject;
			if (handle) {
				cCollisionSystem::Delete(handle);
			}
			inst->m_pModel = 0;
			brick->ShutDownObject();
		}
	}
	m_car->m_pRenderObject->m_pModel = 0;
	cObject::ShutDownObject();
	if (GetControl().GetMemAlloced()) {
		m_car->m_shellManager->DeleteBricks();
		cCarShellManager* shell = m_car->m_shellManager;
		if (shell) {
			delete shell;
		}
		m_car->m_shellManager = 0;
		cLegoCarBrick** slot = &m_bricks[count - 1];
		cLegoUniqueBlocks* unique = gTheGameManager.m_pUniqueBlocksManager;
		if (last >= 0) {
			int offset = last * 0x14;
			int remaining = last + 1;
			do {
				sBrickCreationInfo* entry = (sBrickCreationInfo*) ((char*) m_layout->m_bricks + offset);
				if (entry == &m_layout->m_bricks[m_layout->m_count - 1]) {
					unsigned int brickId = entry->m_brick;
					cModel* model = unique->GetUniqueModel(brickId, 0);
					model->SetShadowable(0, 0, 1);
					m_car->m_pRenderObject->m_pModel = (cModel*) m_carModel;
				}
				else {
					unique->GetUniqueModel(entry->m_brick, 0);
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
		mem->FreeMemory(m_bricks);
	}
}

// FUNCTION: LEGORACERS2 0x43f430
int cCarBrickManager::UpdateObject(float p_time)
{
	int count = m_numBricks;
	cLegoCarBrick** slot = m_bricks;
	if (count > 0) {
		int n = count;
		do {
			cLegoCarBrick* brick = *slot;
			if ((brick->m_state & 2) != 0) {
				brick->m_returnTime -= p_time;
				if (brick->m_returnTime < 0.0f) {
					brick->m_state = (brick->m_state & ~2) | 1;
					m_car->PutWheelsBackOn();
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
	for (int i = 0; i < m_numBricks; i++) {
		cLegoCarBrick* brick = m_bricks[i];
		if (!(brick->m_state & 4) && !(brick->m_state & 8)) { // neither loose nor done
			DetatchBrickFromCar(i, p_a);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43f4e0
int cCarBrickManager::DetatchNextBrick(float p_a)
{
	for (int i = 0; i < m_numBricks; i++) {
		if (((m_bricks[i]->m_state) & 1) != 0) {
			DetatchBrickFromCar(i, p_a);
			return 1;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x43f520
int cCarBrickManager::AttatchNextBrick(float p_a)
{
	for (int i = m_numBricks; i > 0; i--) {
		if ((m_bricks[i - 1]->m_state & 4) != 0) {
			AttatchBrickToCar(i - 1, p_a);
			return 1;
		}
	}
	return 0;
}

// m_state updates. They go through a reference parameter so the store stays ahead of the following loads.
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
	cLegoCar* car = m_car;
	car->PlayDetatchBrickSound();
	cLegoCarBrick* brick = m_bricks[p_index];
	brick->m_state = (brick->m_state & ~1) | 4;
	brick->m_looseTime = 0.0f;
	cCollisionSystem::EnableCollisions(brick->GetCollisionObject());
	cLegoRacer* p = m_car->m_racer;
	int t = p->m_physicsGroup;
	brick->m_physicsGroup = t + 2;
	Vector v;
	float rx = cRandom::GetRandomWrapper()->FUN_inline_RandFloat();
	v.m_x = rx - 0.5f;
	v.m_y = cRandom::GetRandomWrapper()->FUN_inline_RandFloat();
	v.m_z = cRandom::GetRandomWrapper()->FUN_inline_RandFloat();
	brick->m_overrideVelocity = m_car->GetVel();
	v.m_z -= 0.5f;
	v *= 8000.0f;
	brick->m_overrideForce = v;
	brick->m_overrideFlags |= 3;
	m_car->m_shellManager->DetachBrick(p_index);
	gDetachedBricksManager.AddBrick(brick);
	m_numBricksOnCar--;
}

// FUNCTION: LEGORACERS2 0x43f710
void cCarBrickManager::AttatchBrickToCar(int p_index, float p_time)
{
	cLegoCarBrick* brick = m_bricks[p_index];
	gDetachedBricksManager.RemoveBrick(brick);
	cCollisionSystem::DisableCollisions((cCollisionObject*) brick->GetCollisionObject());
	brick->m_physicsGroup = m_car->m_racer->m_physicsGroup;
	ClearBrickDone(brick->m_state);
	brick->GetControl().SetPhysicsSleep(0);
	brick->GetControl().SetRenderSleep(0);
	brick->GetControl().SetUpdateSleep(0);
	brick->ClearOverrides();
	brick->m_state &= ~4;
	unsigned int state = brick->m_state;
	if (p_time == 0.0f) {
		brick->m_state = state | 1;
	}
	else {
		brick->m_overrideForce = Vector(0.0f, 0.0f, 0.0f);
		brick->m_overrideVelocity = Vector(0.0f, 0.0f, 0.0f);
		brick->m_overrideFlags |= 3;
		brick->m_state = state | 2;
		brick->m_returnTime = p_time;
	}
	m_car->m_shellManager->AttachBrick(p_index, brick);
	m_numBricksOnCar++;
}

// FUNCTION: LEGORACERS2 0x43f870
cLegoCarBrick::cLegoCarBrick(sInitLegoCarBrick& p_desc)
	: cGeneralMobileFadable(11, &p_desc), m_manager(p_desc.m_owner), m_initPosition(p_desc.m_entry)
{
	m_overrideFlags = 0;
	m_unk0x1bc = 0;
}

// 0x43f910 cLegoCarBrick::GetObjectSize is in-class (header).

// FUNCTION: LEGORACERS2 0x43f920
void cLegoCarBrick::InitialiseObject()
{
	cGeneralMobile::InitialiseObject();
	GetControl().SetAIData(tAIDataIgnored);
	if (!GetControl().GetMemAlloced()) {
		if (m_manager->m_car->m_racer->CanHaveShield() == 1) {
			gTheGameManager.AddToShieldAnimator(m_pRenderObject, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43f970
void cLegoCarBrick::ShutDownObject()
{
	if (m_manager->m_car->m_racer->CanHaveShield() == 1) {
		gTheGameManager.RemoveFromShieldAnimator(m_pRenderObject);
	}
	cGeneralMobile::ShutDownObject();
}

// sBrickRotations with the code shape the two static tables need.
struct sBrickRotations2 {
	sBrickRotations2()
	{
		{
			Vector v;
			v.m_x = 0.0f;
			v.m_y = 0.0f;
			v.m_z = 0.0f;
			m_q[0].Vector::operator=(v);
			m_q[0].m_w = 1.0f;
		}
		{
			Vector v;
			v.m_x = 0.0f;
			v.m_y = 0.70711f;
			v.m_z = 0.0f;
			m_q[1].Vector::operator=(v);
			m_q[1].m_w = 0.70711f;
		}
		{
			Vector v;
			v.m_x = 0.0f;
			v.m_y = 1.0f;
			v.m_z = 0.0f;
			m_q[2].Vector::operator=(v);
			m_q[2].m_w = 0.0f;
		}
		{
			Vector v;
			v.m_x = 0.0f;
			v.m_y = 0.70711f;
			v.m_z = 0.0f;
			m_q[3].Vector::operator=(v);
			m_q[3].m_w = -0.70711f;
		}
	}
	~sBrickRotations2() {}

	Quaternion m_q[4];
};

// FUNCTION: LEGORACERS2 0x43f9b0
int cLegoCarBrick::UpdateObject(float p_time)
{
	unsigned int state = m_state;
	if ((state & 4) != 0) {
		// loose: it fades in and out of the world
		m_looseTime = p_time + m_looseTime;
		int fading = (state >> 4) & 1;
		if (m_looseTime < cDetachedBricksManager::m_SleepTime && !fading) {
			goto check;
		}
		if (m_looseTime < cDetachedBricksManager::m_SleepTime && fading) {
			m_looseTime = cDetachedBricksManager::m_SleepTime;
		}
		cCollisionSystem::DisableCollisions((cCollisionObject*) GetCollisionObject());
		{
			p_time = (m_looseTime - cDetachedBricksManager::m_SleepTime) / (cDetachedBricksManager::m_FadeTime - cDetachedBricksManager::m_SleepTime);
			SetFading(0);
			m_fadeValue = p_time;
		}
		GetControl().SetPhysicsSleep(1);
	check:
		state = m_state;
		int done = (state >> 3) & 1;
		if (m_looseTime >= cDetachedBricksManager::m_FadeTime) {
			done = 1;
		}
		if (done) {
			m_state = (state & 0xffffffef) | 8;
			GetControl().SetPhysicsSleep(1);
			GetControl().SetRenderSleep(1);
			GetControl().SetUpdateSleep(1);
			SetFading(1);
			((cMobilePhysics*) cObject::m_pPhysicsObject)->m_delayedWakeup = 0;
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
		cLegoCar* car = m_manager->m_car;
		cLegoRacer* params = car->m_racer;
		Vector base = *car->GetPos();
		base += params->m_positionOffset;
		Quaternion rot = *car->GetRot();
		rot *= params->FUN_inline_GetTilt();
		params = m_manager->m_car->m_racer;
		if (m_state & 1) {
			if (params != 0) {
				m_fadeValue = params->FUN_inline_GetFadeValue();
				if (params->CanHaveShield() == 1) {
					cRenderObject* model = m_pRenderObject;
					model->m_materialIndex = (short) params->m_forcedMaterial;
					model->UpdateMaterialFlag();
					m_pRenderObject->SetForcedTexture(params->m_forcedTexture);
					m_pRenderObject->m_flags |= 0x20;
					if (params->m_shieldDuration > 0.0f) {
						gTheGameManager.SetShieldAnimator(m_pRenderObject, params->FUN_inline_GetShieldFade());
					}
				}
			}
		}
		else {
			cRenderObject* inst = m_pRenderObject;
			m_fadeValue = 0;
			inst->m_materialIndex = -1;
			if (inst->m_textureBlend.m_effect == -1) {
				inst->m_flags &= ~0x10;
			}
			else {
				inst->m_flags |= 0x10;
			}
			m_pRenderObject->m_textureBlend.m_effect = -1;
		}
		if (params != 0) {
			int follow = params->m_renderInAllCameras;
			cCamera* camera = params->m_renderCamera;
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
		if (m_state & 1) {
			SetPos(pos);
			SetRot(rot);
			return 1;
		}

		// coming back: spiral in towards the place on the car
		float t = m_returnTime;
		Vector offset;
		float rise = t * 1.5f;
		offset.m_y = rise;
		float angle = (g_pi * 0.0055555557f) * (t * 360.0f);
		offset.m_x = ((float) cos(angle) * 1.3f) * t;
		offset.m_z = (sinf(angle) * 1.3f) * t;
		float half = angle * t * 0.5f;
		Quaternion spin;
		spin.Vector::operator=(Vector(0.0f, sinf(half), 0.0f));
		spin.m_w = cosf(half);
		float px = pos.m_x;
		float py = pos.m_y;
		float pz = pos.m_z;
		pos.m_x = px + offset.m_x;
		pos.m_y = py + offset.m_y;
		pos.m_z = pz + offset.m_z;
		spin *= rot;
		rot = spin;
		SetPos(pos);
		SetRot(rot);
		gTheGameManager.m_pEffectsManager->m_pFXSparkles->StartSparkle(pos);
	}
end:
	return 1;
}

// FUNCTION: LEGORACERS2 0x43ff70
void cRenderObject::UpdateMaterialFlag()
{
	if (m_materialIndex == -1 && m_textureBlend.m_effect == -1) {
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
	if (m_state & 4) {
		return cGeneralMobile::PreparePhysics();
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x43ffe0
void cLegoCarBrick::ClearOverrides()
{
	m_overrideForce = Vector(0.0f, 0.0f, 0.0f);
	m_overrideVelocity = Vector(0.0f, 0.0f, 0.0f);
	m_overrideFlags = 0;
}

// FUNCTION: LEGORACERS2 0x440060
Vector* cLegoCarBrick::GetInitPosition() const
{
	return &m_initPosition->m_pos;
}

// FUNCTION: LEGORACERS2 0x440070
Quaternion* cLegoCarBrick::GetInitOrientation() const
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
	if ((m_state & 4) == 0) {
		return 0;
	}
	if (m_overrideFlags != 0) {
		if (m_overrideFlags & 1) {
			Vector& dst = m_f; // UNSURE-REF: reference local reproduces original order; author intent unverified
			Vector& src = m_overrideForce; // UNSURE-REF: reference local reproduces original order; author intent unverified
			dst = src;
		}
		if (m_overrideFlags & 2) {
			Vector& src = m_overrideVelocity; // UNSURE-REF: reference local reproduces original order; author intent unverified
			Vector& dst = m_vel; // UNSURE-REF: reference local reproduces original order; author intent unverified
			Vector v = src;
			dst = v;
			v *= m_mass;
			m_p = v;
		}
		m_overrideFlags = 0;
	}
	return cGeneralMobile::UpdatePhysics();
}

// FUNCTION: LEGORACERS2 0x4402b0
void cLegoCarBrick::CollisionEffectCallBack(cCollisionInfo* p_contact)
{
	sMiniFigContact* contact = (sMiniFigContact*) p_contact;
	cMobilePhysics* mine = contact->m_mobileA;
	cMobilePhysics* other = contact->m_mobileB;
	Vector point = contact->m_relPos;
	Vector* pos = mine->GetPos();
	point.m_x = point.m_x + pos->m_x;
	point.m_y = point.m_y + pos->m_y;
	point.m_z = point.m_z + pos->m_z;
	if (contact->m_mobileB == (cMobilePhysics*) cObject::m_pPhysicsObject) {
		other = contact->m_mobileA;
	}
	sPhysicalSurfaceProps params;
	other->GetSurfacePropsAtPos(params, point, 1.0f);
	gpLegoCollisionEffects->SpawnSparks(&point, contact->m_impact.GetLength(), params.m_colour, params.m_effectScale);
}

// FUNCTION: LEGORACERS2 0x4403d0
cBGRA::cBGRA(const cRGBA& p_colour)
{
	m_red = p_colour.m_r;
	m_green = p_colour.m_g;
	m_blue = p_colour.m_b;
	m_alpha = p_colour.m_a;
}

// FUNCTION: LEGORACERS2 0x4403f0
void cLegoCollisionEffects::SpawnSparks(const Vector* p_pos, float p_strength, cBGRA p_colour, float p_scale)
{
	if (p_strength >= 10.0f) {
		if (p_strength > 30.0f) {
			p_strength = 30.0f;
		}
		cRandom* random = cRandom::GetRandomWrapper();
		cRandqfloat* rnd = &random->m_float1;
		p_strength = ((rnd->FUN_inline_Next() - 1.0f) * 0.8f + 0.6f)
					* ((p_strength - 10.0f) * 0.05f) * g_unk0x531568
				+ 0.4f;
		if (p_scale > 0.5f) {
			p_scale = 0.5f;
		}
		p_colour *= p_scale * 0.4f;
		Vector at = *p_pos;
		at.m_x += (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * 0.5f - 0.25f;
		at.m_z += (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * 0.5f - 0.25f;
		at.m_y = p_strength * 0.5f + at.m_y;
		gTheGameManager.m_pEffectsManager->m_pDustPuffs->MakeDustParticle(at, p_colour, p_strength, 0.0f);
	}
}

// FUNCTION: LEGORACERS2 0x4405d0
void cLegoCarBrick::ManageTextureAnimation(int p_flag, cLegoCar* p_car)
{
	p_car->ManageTextureAnimation(p_flag, m_pRenderObject);
}
