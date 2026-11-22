#include "objectlist.h"

#include "collision.h"
#include "modelinstance.h"
#include "pausemode.h"
#include "memmanager.h"
#include "model.h"
#include "occlusion.h"

// GLOBAL: LEGORACERS2 0x578b68
cObject* g_unk0x578b68[0x20];

// GLOBAL: LEGORACERS2 0x5499ac
int g_objectListIsStatic = 1;

// GLOBAL: LEGORACERS2 0x5499b0
cObject** g_objectList = g_unk0x578b68;

// GLOBAL: LEGORACERS2 0x5499b4
unsigned int g_objectListCapacity = 0x20;

// GLOBAL: LEGORACERS2 0x5499b8
int g_unk0x5499b8 = 1;

// GLOBAL: LEGORACERS2 0x5499bc
int g_unk0x5499bc = 1;

// GLOBAL: LEGORACERS2 0x5499c0
int g_unk0x5499c0 = 1;

// GLOBAL: LEGORACERS2 0x578bf8
int g_objectCount = 0;

// GLOBAL: LEGORACERS2 0x578bfc
int g_collidableCount = 0;

// GLOBAL: LEGORACERS2 0x578c00
int g_physicalCount = 0;

// GLOBAL: LEGORACERS2 0x578c04
cObject** g_physicalList = 0;

// GLOBAL: LEGORACERS2 0x578c08
cObject** g_collidableList = 0;

// GLOBAL: LEGORACERS2 0x578c0c
int g_objectListsValid = 0;

// GLOBAL: LEGORACERS2 0x578c10
int g_unk0x578c10 = 0;

// FUNCTION: LEGORACERS2 0x4a2dd0
cObjectList* cObjectList::FUN_004a2dd0()
{
	static cObjectList g_objectListInstance;
	return &g_objectListInstance;
}

// FUNCTION: LEGORACERS2 0x4a2e20
cObject::cObject(cTypeId p_type, sObjectDesc* p_desc, cUnk0x54* p_unk0x54)
	: m_type(p_type), m_flags(0), m_savedFlags(0), m_parent(0), m_desc(0), m_unk0x48(0), m_unk0x4c(0xff),
	  m_unk0x4d(0), m_unk0x4e(0), m_unk0x50(2147483648.0f), m_unk0x54(p_unk0x54)
{
	if (p_desc) {
		m_desc = p_desc;
		p_desc->FUN_004a3150();
		m_flags = p_desc->m_flags;
		m_name = p_desc->m_name;
		m_parentName = p_desc->m_parentName;
	}

	if ((m_flags & 1) != 1) {
		m_flags = (m_flags & ~1) ^ 1;
	}

	cObjectList::FUN_004a2dd0()->FUN_004a3290(this);
}

// FUNCTION: LEGORACERS2 0x4a2ed0
cObject::~cObject()
{
	if (cMemorySystem::GetInstance()->m_unk0x0c == 0) {
		cUnk0x4af2f0* sound = FUN_004af2f0(0);
		if (sound) {
			sound->VTable0x40(this);
		}
	}

	cObjectList::FUN_004a2dd0()->FUN_004a3350(this);
}

// FUNCTION: LEGORACERS2 0x4a2f10
void cObject::FUN_004a2f10()
{
	g_unk0x5499b8 = 1;

	int first = 1;
	if ((m_flags & 0x800000) == 0x800000) {
		m_flags = m_savedFlags;
		first = 0;
	}
	else {
		m_savedFlags = m_flags;
	}

	if (m_unk0x54) {
		m_unk0x54->FUN_0042f190();
	}

	cModel* inner;
	if (m_unk0x48 && m_unk0x54 && (inner = m_unk0x48->m_unk0x08) != 0) {
		if (first) {
			int handle = FUN_004b9810((int) inner->m_unk0x40, m_unk0x54);
			m_unk0x54->m_unk0x08 = handle;
		}

		if (inner->m_unk0x40) {
			FUN_004b9850(m_unk0x54->m_unk0x08);
			FUN_004e6a30();
		}
	}

	m_parent = 0;

	if (m_parentName.m_name[0]) {
		cObject* parent = FUN_004a37f0(&m_parentName, 1, 0);
		FUN_004a3040(parent, 0);
	}

	m_flags |= 0x800000;
	if (m_flags & 1) {
		m_flags &= ~1;
	}
}

// FUNCTION: LEGORACERS2 0x4a2fe0
void cObject::FUN_004a2fe0()
{
	if (m_unk0x48 && m_unk0x54 && m_unk0x48->m_unk0x08) {
		int handle = m_unk0x54->m_unk0x08;
		if (handle) {
			FUN_004b9870(&handle);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a3010
void cObject::FUN_004a3010(int p_a, int p_b)
{
	m_unk0x48->FUN_004a9d90(p_a);
	m_unk0x48->FUN_004a9ff0(p_b);
}

// FUNCTION: LEGORACERS2 0x4a3040
void cObject::FUN_004a3040(cObject* p_parent, int p_flag)
{
	if (m_unk0x54 && m_unk0x54->VTable0x00(0) && p_parent->m_unk0x54) {
		m_unk0x54->FUN_004a6bb0(p_parent->m_unk0x54, p_flag);
	}

	m_parent = p_parent;

	if (!p_flag) {
		VTable0x08();
	}
}

// FUNCTION: LEGORACERS2 0x4a3090
void cObject::FUN_004a3090(int p_flag)
{
	if (m_unk0x54 && m_unk0x54->VTable0x00(0) && m_parent->m_unk0x54) {
		m_unk0x54->FUN_004a6c30(p_flag);
	}

	m_parent = 0;

	if (!p_flag) {
		VTable0x0c();
	}
}

// FUNCTION: LEGORACERS2 0x4a30e0
void cObject::VTable0x48(int p_a)
{
	if (m_unk0x48 && m_unk0x48->m_unk0x08) {
		float tmp = m_unk0x48->m_unk0x08->m_radius;
		float radius = tmp;
		m_unk0x50 = radius;
		((cOcclusionDeterminer*) p_a)->FUN_004d40a0(&m_unk0x48->m_pos, radius, &m_unk0x4c);
	}
}

// FUNCTION: LEGORACERS2 0x4a3120
void cObject::FUN_004a3120(int p_a)
{
	if (m_unk0x48) {
		m_unk0x48->FUN_004aa360(p_a);
	}
}

// FUNCTION: LEGORACERS2 0x4a3140
unsigned int sObjectDesc::FUN_004a3140()
{
	return (m_flags >> 4) & 1;
}

// FUNCTION: LEGORACERS2 0x4a3150
void sObjectDesc::FUN_004a3150()
{
	if (!FUN_0049a760()->VTable0x14()) {
		m_flags &= ~0x10;
	}
}

// FUNCTION: LEGORACERS2 0x4a3170
void cObjectList::FUN_004a3170(unsigned int p_capacity)
{
	if (!g_objectListIsStatic) {
		if (!p_capacity) {
			return;
		}
	}
	else if (!p_capacity) {
		p_capacity = FUN_0049a760()->VTable0x64();
	}

	cObject** list = (cObject**) cMemorySystem::GetInstance()->Alloc(p_capacity * sizeof(cObject*), "Main Object List");

	cObject** old = g_objectList;
	for (int i = 0; i < g_objectCount; i++) {
		list[i] = old[i];
	}

	if (!g_objectListIsStatic) {
		cMemorySystem* mm = cMemorySystem::GetInstance();
		mm->Free(g_objectList);
	}

	g_objectListIsStatic = 0;
	g_objectList = list;
	g_objectListCapacity = p_capacity;

	if (g_physicalList) {
		cMemorySystem* mm = cMemorySystem::GetInstance();
		mm->Free(g_physicalList);
	}

	if (g_collidableList) {
		cMemorySystem* mm = cMemorySystem::GetInstance();
		mm->Free(g_collidableList);
	}

	g_physicalList = (cObject**) cMemorySystem::GetInstance()->Alloc(p_capacity * sizeof(cObject*), "Main physical List");
	g_collidableList =
		(cObject**) cMemorySystem::GetInstance()->Alloc(p_capacity * sizeof(cObject*), "Main collidable List");
	g_objectListsValid = 0;
}

// FUNCTION: LEGORACERS2 0x4a3290
void cObjectList::FUN_004a3290(cObject* p_object)
{
	if (g_objectListIsStatic && cMemorySystem::GetInstance()->g_unk0x578c9c == 1) {
		FUN_004a3170(0);
	}

	if (g_objectCount >= g_objectListCapacity) {
		if (FUN_0049a760()->VTable0x68()) {
			FUN_004a3170(g_objectListCapacity + 0x100);
		}
	}

	int i;
	for (i = 0; i < g_objectCount; i++) {
		if (g_objectList[i]->m_type.m_id > p_object->m_type.m_id) {
			break;
		}
	}

	for (int j = g_objectCount; j > i; j--) {
		g_objectList[j] = g_objectList[j - 1];
	}

	g_objectList[i] = p_object;
	g_objectCount++;
	g_objectListsValid = 0;
}

// FUNCTION: LEGORACERS2 0x4a3350
void cObjectList::FUN_004a3350(cObject* p_object)
{
	unsigned int i;
	for (i = 0; i < g_objectCount; i++) {
		if (g_objectList[i] == p_object) {
			break;
		}
	}

	for (unsigned int j = i + 1; j < g_objectCount; j++) {
		g_objectList[j - 1] = g_objectList[j];
	}

	g_objectCount--;
	g_objectListsValid = 0;
}

// FUNCTION: LEGORACERS2 0x4a33d0
void cObjectList::FUN_004a33d0()
{
	for (int i = 0; i < g_objectCount; i++) {
		cObject* object = g_objectList[i];
		cObject* parent = object->m_parent;

		if (parent && parent->m_type.m_id <= object->m_type.m_id) {
			int j;
			for (j = 0; j < i; j++) {
				if (g_objectList[j] == parent) {
					goto next;
				}
			}

			for (j = i + 1; j < g_objectCount; j++) {
				if (g_objectList[j] == parent) {
					goto found;
				}
			}

			FUN_004ab2a0("failed to find the parent object in the list!");

		found:
			g_objectList[i] = parent;
			g_objectList[j] = object;
			i--;
		}

	next:;
	}

	g_objectListsValid = 0;
}

// FUNCTION: LEGORACERS2 0x4a34a0
void cObjectList::FUN_004a34a0()
{
	g_physicalCount = 0;
	g_collidableCount = 0;

	for (int i = 0; i < g_objectCount; i++) {
		cObject* object = g_objectList[i];
		int physical = 0;
		cUnk0x54* unk = object->m_unk0x54;

		if (unk) {
			if (unk->VTable0x00(0)) {
				physical = 1;
			}

			if (unk->m_unk0x08 && physical) {
				g_collidableList[g_collidableCount] = object;
				g_collidableCount++;
			}
		}

		int category = (int) object->m_type.m_id >> 8;
		if (physical || category == 3 || category == 4 || category == 5 || category == 6 || category == 14) {
			g_physicalList[g_physicalCount] = object;
			g_physicalCount++;
		}
	}

	g_objectListsValid = 1;
}

// FUNCTION: LEGORACERS2 0x4a3580
void cObjectList::FUN_004a3580()
{
	FUN_004a3170(0);
	FUN_004a33d0();
	FUN_004a6190();

	for (unsigned int i = 0; i < g_objectCount; i++) {
		cObject* object = g_objectList[i];
		if (object->m_flags & 1) {
			FUN_0049a760()->VTable0x10(&object->m_name);
			object->FUN_004a2f10();
		}
	}

	m_unk0x00 = 1;
	FUN_004e7080();
	FUN_0049a490();
}

// FUNCTION: LEGORACERS2 0x4a35f0
void cObjectList::FUN_004a35f0()
{
	int i;

	FUN_004a3170(0);
	FUN_004a33d0();
	pCollisionSystem->VTable0x18();
	FUN_004a6190();

	for (i = 0; i < g_objectCount; i++) {
		cObject* object = g_objectList[i];
		if (object->VTable0x14()) {
			unsigned int& flags = object->m_flags;
			int ok = 1;
			if (flags & 1) {
				ok = 0;
			}
			if (!(flags & 0x800000)) {
				ok = 0;
			}
			if (!(flags & 0x400000) && ok) {
				if ((object->m_flags & 1) != 1) {
					object->m_flags = (object->m_flags & ~1) ^ 1;
				}
			}
		}
	}

	for (i = 0; i < g_objectCount; i++) {
		cObject* object = g_objectList[i];
		if ((object->m_flags & 1) && object->VTable0x14()) {
			FUN_0049a760()->VTable0x10(&object->m_name);
			object->FUN_004a2f10();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a36c0
void cObjectList::FUN_004a36c0(float p_time)
{
	cObject** list = g_objectList;
	unsigned int count = g_objectCount;

	for (unsigned int i = 0; i < count; i++) {
		if (!(((list[i]->m_flags >> 2) & 4) | (list[i]->m_flags & 4))) {
			list[i]->VTable0x18(p_time);
		}
	}

	gpRenderer->FUN_004c0910();
}

// FUNCTION: LEGORACERS2 0x4a3710
void cObjectList::FUN_004a3710()
{
	for (unsigned int i = 0; i < g_objectCount; i++) {
		cObject* object = g_objectList[i];
		unsigned int count = g_objectCount;

		if (!(object->m_flags & 0x400000)) {
			object->FUN_004a2fe0();
		}

		if (count != g_objectCount) {
			int diff = count - g_objectCount;
			for (int j = 0; j <= diff; j++) {
				if (i - j < g_objectCount && g_objectList[i - j] == object) {
					i -= j;
					break;
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a3780
cObject* cObjectList::FUN_004a3780(const sName24* p_name, int p_unused, cBitSet* p_mask)
{
	cObject* result = 0;
	for (unsigned int i = 0; i < g_objectCount; i++) {
		cObject* object = g_objectList[i];

		if (object->m_name.FUN_inline_Equals(p_name)) {
			if (!p_mask || p_mask->FUN_004a3a20(object->m_flags >> 5)) {
				result = object;
				break;
			}
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4a37f0
cObject* FUN_004a37f0(const sName24* p_name, int p_unused, cBitSet* p_mask)
{
	return cObjectList::FUN_004a2dd0()->FUN_004a3780(p_name, p_unused, p_mask);
}

// FUNCTION: LEGORACERS2 0x4a3810
void cFrameTimer::FUN_004a3810(int p_a)
{
	m_ticks = 0;
	m_usec = 0;
	m_sec = 0;
	m_lastUsec = 0;
	m_lastSec = 0;
	FUN_004b2960()->VTable0x14();
	gpControlInterface->FUN_004b7c70(p_a);
}

// FUNCTION: LEGORACERS2 0x4a3840
int cFrameTimer::FUN_004a3840(float* p_dt)
{
	unsigned int sec;
	unsigned int usec;
	unsigned int ticks;
	int late = 0;
	int behind = 0;

	if (g_unk0x679fe0) {
		*p_dt = 0.0f;
		return 0;
	}

	gpControlInterface->FUN_004b8520(&sec, &usec, &ticks);

	if (FUN_0049a760()->VTable0x14()) {
		g_unk0x578c10 ^= 1;
		*p_dt = 0.0f;
		return g_unk0x578c10;
	}

	if (g_unk0x5499bc) {
		g_unk0x5499bc = 0;
		*p_dt = 0.0f;
		return 1;
	}

	m_sec = m_ticks / g_unk0x579140;
	m_usec = ((m_ticks % g_unk0x579140) * 1000000) / g_unk0x579140;

	if (m_sec < sec) {
		behind = 1;
	}
	// match-only: the original has two sequential ifs (two stores of 1); `else` keeps usec in memory for
	// this compare as the original does (0x4a3840 82.8 -> 93.8). Same behaviour.
	else if (sec == m_sec && m_usec < usec) {
		behind = 1;
	}

	if (sec * 1000000 - m_lastSec * 1000000 - m_lastUsec + usec > 1000000) {
		late = 1;
	}
	else if (behind) {
		return 1;
	}

	*p_dt = (float) ((m_sec * 1000000 - sec * 1000000 - usec + m_usec) * g_unk0x579140) * 1e-06f;

	if (*p_dt < 0.0f || *p_dt > 1.001f) {
		*p_dt = 0.0f;

		if (late) {
			m_lastSec = sec;
			m_lastUsec = usec;
			return 0;
		}
	}

	m_lastSec = sec;
	m_lastUsec = usec;
	return 0;
}

// FUNCTION: LEGORACERS2 0x4a3a20
int cBitSet::FUN_004a3a20(unsigned char p_bit)
{
	return (m_bits[p_bit >> 5] & (1 << (p_bit % 32))) != 0;
}

// FUNCTION: LEGORACERS2 0x4a3a60
void cBitSet::FUN_004a3a60(unsigned char p_bit)
{
	int i = p_bit >> 5;
	m_bits[i] ^= 1 << (p_bit % 32);
}

// FUNCTION: LEGORACERS2 0x4a3aa0
void FUN_004a3aa0()
{
	float dt;
	float time;
	int total = FUN_004e71c0(sName24("Total Time"));

	if (FUN_0049a760()->VTable0x1c()) {
		return;
	}

	cObjectList* list = cObjectList::FUN_004a2dd0();
	time = g_unk0x5790d0;

	if (g_unk0x5499c0 || FUN_0049a760()->VTable0x14()) {
		list->FUN_004a3580();
		list = cObjectList::FUN_004a2dd0();
	}

	cFrameTimer* frameTimer = FUN_inline_GetFrameTimer();

	FUN_004e7b10();

	while (frameTimer->FUN_004a3840(&dt)) {
		int handle = FUN_004e71c0(sName24("Move All Time"));
		list->FUN_004e7ae0((int*) &frameTimer->m_ticks);

		if (g_objectListsValid != 1) {
			list->FUN_004a34a0();
		}

		list->FUN_004e6a00();
		list->FUN_004e67c0(time);
		FUN_004e77f0(handle);

		handle = FUN_004e71c0(sName24("Update All Time"));
		list->FUN_004a36c0(time);

		if (FUN_0049a760()->VTable0x14()) {
			list->FUN_004a3580();
		}

		frameTimer->m_ticks++;
		FUN_004e77f0(handle);
	}

	int handle = FUN_004e71c0(sName24("Update Sound Time"));
	FUN_004af2f0(1)->VTable0x1c(frameTimer->m_ticks);
	FUN_004e77f0(handle);
	g_unk0x679f88.FUN_004bb850();

	if (g_objectListsValid != 1) {
		list->FUN_004a34a0();
	}

	list->FUN_004aa8e0(dt);
	FUN_0049a760()->VTable0x28();
	g_unk0x5499c0 = 0;
	FUN_004e77f0(total);
}

// FUNCTION: LEGORACERS2 0x4a3ca0
void FUN_004a3ca0()
{
	cObjectList::FUN_004a2dd0()->FUN_004a3710();
}
