#include "speedconv.h"
#include "objectlist.h"
#include "factoryrefs.h"
#include "enginefactoryrefs.h"
#include "platform.h"

#include "collision.h"
#include "modelinstance.h"
#include "pausemode.h"
#include "memmanager.h"
#include "model.h"
#include "occlusion.h"
#include "mobilebody.h"
#include "app.h"
#include "soundmanager.h"
#include "controller.h"
#include "timer.h"
#include "debug.h"
#include "unk679e34.h"
#include "profile.h"

// GLOBAL: LEGORACERS2 0x578b68
cObject* StaticObjList[0x20];

// GLOBAL: LEGORACERS2 0x5499ac
int cObjectList::StaticBuff = 1;

// GLOBAL: LEGORACERS2 0x5499b0
cObject** cObjectList::MainpObjectList = StaticObjList;

// GLOBAL: LEGORACERS2 0x5499b4
unsigned int cObjectList::MaxObjects = 0x20;

// GLOBAL: LEGORACERS2 0x5499b8
int cObject::ObjectsNeedOccluding = 1;

// GLOBAL: LEGORACERS2 0x5499bc
int g_firstNewFrame = 1; // set until the first frame has been timed. UNSURE-NAME

// GLOBAL: LEGORACERS2 0x5499c0
int g_firstMainLoop = 1; // set until the first main loop pass has run. UNSURE-NAME

// GLOBAL: LEGORACERS2 0x578bf8
int cObjectList::NumOfWorldObjects = 0;

// GLOBAL: LEGORACERS2 0x578bfc
int cObjectList::NumCollidableObjects = 0;

// GLOBAL: LEGORACERS2 0x578c00
int cObjectList::NumPhysicalObjects = 0;

// GLOBAL: LEGORACERS2 0x578c04
cObject** cObjectList::MainpPhysicalList = 0;

// GLOBAL: LEGORACERS2 0x578c08
cObject** cObjectList::MainpCollidableList = 0;

// GLOBAL: LEGORACERS2 0x578c0c
int cObjectList::PhysicalAndCollidablesValid = 0;

// GLOBAL: LEGORACERS2 0x578c10
int FlipFlop = 0;

// FUNCTION: LEGORACERS2 0x4a2dd0
cObjectList* cObjectList::GetpObjList()
{
	static cObjectList TheList;
	return &TheList;
}

// FUNCTION: LEGORACERS2 0x4a2e20
cObject::cObject(eObjType p_type, sInitCObject* p_desc, cAtomPhysics* p_unk0x54)
	: m_type(p_type), m_flags(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), m_savedFlags(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), m_parent(0), m_desc(0), m_pRenderObject(0), 
	  m_radius(2147483648.0f), m_pPhysicsObject(p_unk0x54)
{
	if (p_desc) {
		m_desc = p_desc;
		p_desc->m_flags.FlipEditorSleepAll();
		GetControl() = p_desc->m_flags;
		m_name = p_desc->m_name;
		m_parentName = p_desc->m_parentName;
	}

	GetControl().SetNeedsIniting(1);

	cObjectList::GetpObjList()->AddObjectToList(this);
}

// FUNCTION: LEGORACERS2 0x4a2ed0
cObject::~cObject()
{
	if (cMemorySystem::GetMemorySys()->m_engineShutDown == 0) {
		cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(0);
		if (sound) {
			sound->SfxRemoveAllFromObj(this);
		}
	}

	cObjectList::GetpObjList()->RemoveObjectFromList(this);
}

// FUNCTION: LEGORACERS2 0x4a2f10
void cObject::InitialiseObject()
{
	ObjectsNeedOccluding = 1;

	int first = 1;
	if (GetControl().GetMemAlloced() == 1) {
		GetControl() = m_savedFlags;
		first = 0;
	}
	else {
		m_savedFlags = GetControl();
	}

	if (m_pPhysicsObject) {
		m_pPhysicsObject->StoreOldPQ();
	}

	cModel* inner;
	if (m_pRenderObject && m_pPhysicsObject && (inner = m_pRenderObject->m_pModel) != 0) {
		if (first) {
			cCollisionObject* handle = cCollisionSystem::Add((cCollisionShell*) inner->m_pCollData, m_pPhysicsObject);
			m_pPhysicsObject->m_pCollObject = handle;
		}

		if (inner->m_pCollData) {
			cCollisionSystem::EnableCollisions(m_pPhysicsObject->GetCollisionObject());
			UpdateCollObjectPosition();
		}
	}

	m_parent = 0;

	if (m_parentName.m_name[0]) {
		cObject* parent = cObject::GetcObject(m_parentName, 1, 0);
		LinkToParent(parent, 0);
	}

	GetControl().MemAlloced = 1;
	GetControl().SetNeedsIniting(0);
}

// FUNCTION: LEGORACERS2 0x4a2fe0
void cObject::ShutDownObject()
{
	if (m_pRenderObject && m_pPhysicsObject && m_pRenderObject->m_pModel) {
		cCollisionObject* handle = m_pPhysicsObject->GetCollisionObject();
		if (handle) {
			cCollisionSystem::Delete(handle);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a3010
void cObject::StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot)
{
	m_pRenderObject->SetPosition(p_pos);
	m_pRenderObject->SetOrientation(p_rot);
}

// FUNCTION: LEGORACERS2 0x4a3040
void cObject::LinkToParent(cObject* p_parent, int p_flag)
{
	if (m_pPhysicsObject && m_pPhysicsObject->IsMobile(0) && p_parent->m_pPhysicsObject) {
		m_pPhysicsObject->LinkToParentPhysics(p_parent->m_pPhysicsObject, p_flag);
	}

	m_parent = p_parent;

	if (!p_flag) {
		YouveBeenLinked();
	}
}

// FUNCTION: LEGORACERS2 0x4a3090
void cObject::UnlinkFromParent(int p_flag)
{
	if (m_pPhysicsObject && m_pPhysicsObject->IsMobile(0) && m_parent->m_pPhysicsObject) {
		m_pPhysicsObject->UnlinkFromParentPhysics(p_flag);
	}

	m_parent = 0;

	if (!p_flag) {
		YouveBeenUnlinked();
	}
}

// FUNCTION: LEGORACERS2 0x4a30e0
void cObject::LinkToOcclusion(cOcclusionDeterminer* p_a)
{
	if (m_pRenderObject && m_pRenderObject->m_pModel) {
		float tmp = m_pRenderObject->m_pModel->m_radius;
		float radius = tmp;
		m_radius = radius;
		((cOcclusionDeterminer*) p_a)->GetOcclusionLink(m_pRenderObject->m_pos, radius, m_occlusion);
	}
}

// FUNCTION: LEGORACERS2 0x4a3120
void cObject::SetFading(int p_a)
{
	if (m_pRenderObject) {
		m_pRenderObject->SetFading(p_a);
	}
}

// FUNCTION: LEGORACERS2 0x4a3140
unsigned int cObjectControl::GetEditorSleepAll()
{
	return EditorSleepAll;
}

// FUNCTION: LEGORACERS2 0x4a3150
void cObjectControl::FlipEditorSleepAll()
{
	if (!cApplication::GetApp()->IsEditor()) {
		EditorSleepAll = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4a3170
void cObjectList::ReallocList(int p_capacity)
{
	if (!StaticBuff) {
		if (!p_capacity) {
			return;
		}
	}
	else if (!p_capacity) {
		p_capacity = cApplication::GetApp()->GetMaxcObjects();
	}

	cObject** list = (cObject**) cMemorySystem::GetMemorySys()->GetMemory(p_capacity * sizeof(cObject*), "Main Object List");

	cObject** old = MainpObjectList;
	for (int i = 0; i < NumOfWorldObjects; i++) {
		list[i] = old[i];
	}

	if (!StaticBuff) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(MainpObjectList);
	}

	StaticBuff = 0;
	MainpObjectList = list;
	MaxObjects = p_capacity;

	if (MainpPhysicalList) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(MainpPhysicalList);
	}

	if (MainpCollidableList) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(MainpCollidableList);
	}

	MainpPhysicalList = (cObject**) cMemorySystem::GetMemorySys()->GetMemory(p_capacity * sizeof(cObject*), "Main physical List");
	MainpCollidableList =
		(cObject**) cMemorySystem::GetMemorySys()->GetMemory(p_capacity * sizeof(cObject*), "Main collidable List");
	PhysicalAndCollidablesValid = 0;
}

// FUNCTION: LEGORACERS2 0x4a3290
void cObjectList::AddObjectToList(const cObject* p_object)
{
	if (StaticBuff && cMemorySystem::GetMemorySys()->MemorySystemOK == 1) {
		ReallocList(0);
	}

	if (NumOfWorldObjects >= MaxObjects) {
		if (cApplication::GetApp()->AllowListRealloc()) {
			ReallocList(MaxObjects + 0x100);
		}
	}

	int i;
	for (i = 0; i < NumOfWorldObjects; i++) {
		if (MainpObjectList[i]->m_type.m_id > p_object->m_type.m_id) {
			break;
		}
	}

	for (int j = NumOfWorldObjects; j > i; j--) {
		MainpObjectList[j] = MainpObjectList[j - 1];
	}

	MainpObjectList[i] = (cObject*) p_object;
	NumOfWorldObjects++;
	PhysicalAndCollidablesValid = 0;
}

// FUNCTION: LEGORACERS2 0x4a3350
void cObjectList::RemoveObjectFromList(const cObject* p_object)
{
	unsigned int i;
	for (i = 0; i < NumOfWorldObjects; i++) {
		if (MainpObjectList[i] == p_object) {
			break;
		}
	}

	for (unsigned int j = i + 1; j < NumOfWorldObjects; j++) {
		MainpObjectList[j - 1] = MainpObjectList[j];
	}

	NumOfWorldObjects--;
	PhysicalAndCollidablesValid = 0;
}

// FUNCTION: LEGORACERS2 0x4a33d0
void cObjectList::EnsureHeirarchyOrder()
{
	for (int i = 0; i < NumOfWorldObjects; i++) {
		cObject* object = MainpObjectList[i];
		cObject* parent = object->m_parent;

		if (parent && parent->m_type.m_id <= object->m_type.m_id) {
			int j;
			for (j = 0; j < i; j++) {
				if (MainpObjectList[j] == parent) {
					goto next;
				}
			}

			for (j = i + 1; j < NumOfWorldObjects; j++) {
				if (MainpObjectList[j] == parent) {
					goto found;
				}
			}

			Fatal("failed to find the parent object in the list!");

		found:
			MainpObjectList[i] = parent;
			MainpObjectList[j] = object;
			i--;
		}

	next:;
	}

	PhysicalAndCollidablesValid = 0;
}

// FUNCTION: LEGORACERS2 0x4a34a0
void cObjectList::ValidatePhysicalAndCollidables()
{
	NumPhysicalObjects = 0;
	NumCollidableObjects = 0;

	for (int i = 0; i < NumOfWorldObjects; i++) {
		cObject* object = MainpObjectList[i];
		int physical = 0;
		cAtomPhysics* unk = object->m_pPhysicsObject;

		if (unk) {
			if (unk->IsMobile(0)) {
				physical = 1;
			}

			if (unk->GetCollisionObject() && physical) {
				MainpCollidableList[NumCollidableObjects] = object;
				NumCollidableObjects++;
			}
		}

		int category = (int) object->m_type.m_id >> 8;
		if (physical || category == tCamera || category == tForcePoint || category == tForceUniJoint || category == tForceSpring || category == tForceContactControl) {
			MainpPhysicalList[NumPhysicalObjects] = object;
			NumPhysicalObjects++;
		}
	}

	PhysicalAndCollidablesValid = 1;
}

// FUNCTION: LEGORACERS2 0x4a3580
void cObjectList::InitialiseAllObjects()
{
	ReallocList(0);
	EnsureHeirarchyOrder();
	cMobilePhysics::ResetPhysicsValues();

	for (unsigned int i = 0; i < NumOfWorldObjects; i++) {
		cObject* object = MainpObjectList[i];
		if (object->GetControl().GetNeedsIniting()) {
			cApplication::GetApp()->DisplayStatus(object->m_name.m_name);
			object->InitialiseObject();
		}
	}

	m_unk0x00 = 1;
	ForceEngineObjectLinking();
	ForceGameObjectLinking();
}

// FUNCTION: LEGORACERS2 0x4a35f0
void cObjectList::ReInitialiseAllObjects()
{
	int i;

	ReallocList(0);
	EnsureHeirarchyOrder();
	pCollisionSystem->ClearAll();
	cMobilePhysics::ResetPhysicsValues();

	for (i = 0; i < NumOfWorldObjects; i++) {
		cObject* object = MainpObjectList[i];
		if (object->ReInitialisable()) {
			cObjectControl& flags = object->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
			int ok = 1;
			if (flags.GetNeedsIniting()) {
				ok = 0;
			}
			if (!(flags.GetMemAlloced())) {
				ok = 0;
			}
			if (!(flags.GetNoAutoDelete()) && ok) {
				object->GetControl().SetNeedsIniting(1);
			}
		}
	}

	for (i = 0; i < NumOfWorldObjects; i++) {
		cObject* object = MainpObjectList[i];
		if ((object->GetControl().GetNeedsIniting()) && object->ReInitialisable()) {
			cApplication::GetApp()->DisplayStatus(object->m_name.m_name);
			object->InitialiseObject();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a36c0
void cObjectList::UpdateAllObjects(float p_time)
{
	cObject** list = MainpObjectList;
	unsigned int count = NumOfWorldObjects;

	for (unsigned int i = 0; i < count; i++) {
		if (!(list[i]->GetControl().EditorSleepAll | list[i]->GetControl().GetUpdateSleep())) {
			list[i]->UpdateObject(p_time);
		}
	}

	gpRenderer->UpdateResources();
}

// FUNCTION: LEGORACERS2 0x4a3710
void cObjectList::ShutDownAllObjects()
{
	for (unsigned int i = 0; i < NumOfWorldObjects; i++) {
		cObject* object = MainpObjectList[i];
		unsigned int count = NumOfWorldObjects;

		if (!(object->GetControl().GetNoAutoDelete())) {
			object->ShutDownObject();
		}

		if (count != NumOfWorldObjects) {
			int diff = count - NumOfWorldObjects;
			for (int j = 0; j <= diff; j++) {
				if (i - j < NumOfWorldObjects && MainpObjectList[i - j] == object) {
					i -= j;
					break;
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a3780
cObject* cObjectList::GetcObject(const String24* p_name, int p_unused, cLayerMask* p_mask)
{
	cObject* result = 0;
	for (unsigned int i = 0; i < NumOfWorldObjects; i++) {
		cObject* object = MainpObjectList[i];

		if (object->m_name == *p_name) {
			if (!p_mask || p_mask->IsLayerOn(object->GetControl().LayerNumber)) {
				result = object;
				break;
			}
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4a37f0
cObject* cObject::GetcObject(const String24& p_name, int p_unused, cLayerMask* p_mask)
{
	return cObjectList::GetpObjList()->GetcObject(&p_name, p_unused, p_mask);
}

// FUNCTION: LEGORACERS2 0x4a3810
void cGameLoopTimeController::ResetTimer(int p_a)
{
	m_ticks = 0;
	m_usec = 0;
	m_sec = 0;
	m_lastUsec = 0;
	m_lastSec = 0;
	gpTimer()->ResetTimers();
	gpControlInterface->Restart(p_a);
}

// FUNCTION: LEGORACERS2 0x4a3840
int cGameLoopTimeController::UpdateNewFrame(float& p_dt)
{
	unsigned int sec;
	unsigned int usec;
	unsigned int ticks;
	int late = 0;
	int behind = 0;

	if (gPauseMode.m_paused) {
		p_dt = 0.0f;
		return 0;
	}

	gpControlInterface->GetCompletelyRealTimePhysicsFrame(&sec, &usec, &ticks);

	if (cApplication::GetApp()->IsEditor()) {
		FlipFlop ^= 1;
		p_dt = 0.0f;
		return FlipFlop;
	}

	if (g_firstNewFrame) {
		g_firstNewFrame = 0;
		p_dt = 0.0f;
		return 1;
	}

	m_sec = m_ticks / cAtomPhysics::PhysicsFPS;
	m_usec = ((m_ticks % cAtomPhysics::PhysicsFPS) * 1000000) / cAtomPhysics::PhysicsFPS;

	if (m_sec < sec) {
		behind = 1;
	}
	if (m_sec == sec && m_usec < usec) {
		behind = 1;
	}

	if (1000000 < sec * 1000000 - m_lastSec * 1000000 - m_lastUsec + usec) {
		late = 1;
	}
	else if (behind) {
		return 1;
	}

	p_dt = (float) ((m_sec * 1000000 - sec * 1000000 - usec + m_usec) * cAtomPhysics::PhysicsFPS) * 1e-06f;

	if (p_dt < 0.0f || p_dt > 1.001f) {
		if (late) {
			p_dt = 0.0f;
		}
		else {
			p_dt = 0.0f;
		}
	}

	m_lastSec = sec;
	m_lastUsec = usec;
	return 0;
}

// FUNCTION: LEGORACERS2 0x4a3a20
int cLayerMask::IsLayerOn(unsigned char p_bit)
{
	return (m_bits[p_bit >> 5] & (1 << (p_bit % 32))) != 0;
}

// FUNCTION: LEGORACERS2 0x4a3a60
void cLayerMask::FlipLayer(unsigned char p_bit)
{
	int i = p_bit >> 5;
	m_bits[i] ^= 1 << (p_bit % 32);
}

// FUNCTION: LEGORACERS2 0x4a3aa0
void AppMainLoop()
{
	float dt;
	float time;
	sTimeBarHandle* total = TimeBar_Start(String24("Total Time"));

	if (cApplication::GetApp()->DoNotProcessAppMainLoop()) {
		return;
	}

	cObjectList* list = cObjectList::GetpObjList();
	time = cAtomPhysics::PhysicsDeltaTime;

	if (g_firstMainLoop || cApplication::GetApp()->IsEditor()) {
		list->InitialiseAllObjects();
		list = cObjectList::GetpObjList();
	}

	cGameLoopTimeController* frameTimer = FUN_inline_GetLoopTimeController();

	InitFpu();

	while (frameTimer->UpdateNewFrame(dt)) {
		sTimeBarHandle* handle = TimeBar_Start(String24("Move All Time"));
		list->DoNetworkStoreRecall(&frameTimer->m_ticks);

		if (cObjectList::PhysicalAndCollidablesValid != 1) {
			list->ValidatePhysicalAndCollidables();
		}

		list->StoreOldPQ();
		list->MoveAllObjects(time);
		TimeBar_Stop(handle);

		handle = TimeBar_Start(String24("Update All Time"));
		list->UpdateAllObjects(time);

		if (cApplication::GetApp()->IsEditor()) {
			list->InitialiseAllObjects();
		}

		frameTimer->m_ticks++;
		TimeBar_Stop(handle);
	}

	sTimeBarHandle* handle = TimeBar_Start(String24("Update Sound Time"));
	cSoundInterface::GetSoundSystem(1)->UpdateSoundSystem(frameTimer->m_ticks);
	TimeBar_Stop(handle);
	gPauseMode.UpdatePauseMode();

	if (cObjectList::PhysicalAndCollidablesValid != 1) {
		list->ValidatePhysicalAndCollidables();
	}

	list->RenderAllObjects(dt);
	cApplication::GetApp()->EndAppMainLoop();
	g_firstMainLoop = 0;
	TimeBar_Stop(total);
}

// FUNCTION: LEGORACERS2 0x4a3ca0
void AppShutDown()
{
	cObjectList::GetpObjList()->ShutDownAllObjects();
}
