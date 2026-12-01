// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x531448
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "legobrick.h"
#include "objflags.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "legocar.h"
#include "camera.h"
#include "gamestatics.h"
#include "engineconsts.h"
#include "memmanager.h"
#include "random.h"
#include "minifig.h"
#include "uniquebricks.h"
#include "starfx.h"
#include "flare.h"

#include "dustpuffs.h"


// Unit 0x43e9f0 - 0x440610: the bricks that fly off a damaged car. Static initialisers: 2 pi
// (0x43e9f0/0x43ea00, maths.h), the statics of gamestatics.h (0x43ea10 - 0x43ea70) and the ring
// gDetachedBricksManager (0x43ea90/0x43eaa0).

// Engine constants of the 0x531448 pool that belong to this unit.
// GLOBAL: LEGORACERS2 0x531458
const float g_unk0x531458 = 5.0f;
// GLOBAL: LEGORACERS2 0x53145c
const float g_unk0x53145c = 7.0f;
// 0x5314b4 (1/3) is the linker-folded literal shared with joystick.cpp (0x4ed250): written as a literal in both.
// GLOBAL: LEGORACERS2 0x5314b8
const float g_unk0x5314b8 = 8000.0f;
// 0x531560 (1.3) is the linker-folded literal shared with worldrain.cpp (0x46b4d0): written as a literal in both (G92).
// 0x531564 (360.0) is a float literal (rule X2: t * 360.0f loads t before 360.0f).
// GLOBAL: LEGORACERS2 0x531568
const float g_unk0x531568 = 0.6f;

extern const float g_unk0x531174; // 0.05

// The shell files of the car chassis models that get a shadow ("fly_shadow.tga").
// GLOBAL: LEGORACERS2 0x5423ac
const char* g_unk0x5423ac[4] = {"lom_hover chassis.md2", "lom_hover2 chassis.md2", "lom_hover3 chassis.md2",
								"arctic surfer.md2"};
// GLOBAL: LEGORACERS2 0x5423bc
int g_unk0x5423bc = 4;

// Number of bricks made so far (the brick names are "LegoBrick%d").
// GLOBAL: LEGORACERS2 0x56d2e8
int g_unk0x56d2e8;

// GLOBAL: LEGORACERS2 0x56d100
sBrickRing gDetachedBricksManager;

// A function-local static of 0x43eb90 (0x56d148, 0xf8 bytes): the description every brick is built
// from. The original builds it from temporaries like effectspawner.cpp's sBoulderDesc (and car.cpp's
// wheel description): the model file name, the placement + mass + scale block and the name block are
// each built on the stack (in that order), copied into one 0xf0-byte sGeneralMobileDesc head, and that
// is copied into the static; then the manager (+0xf0) and the layout entry (+0xf4) are stored. Its
// (empty) destructor is registered with atexit.
struct sBrickVec3C : public Vector {
	sBrickVec3C(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

struct sBrickQuatC : public Quaternion {
	sBrickQuatC(const Vector& p_v, float p_w)
	{
		Vector::operator=(p_v);
		m_w = p_w;
	}
};

struct sBrickPlacementC : public sPlacementDesc {
	sBrickPlacementC(const Vector& p_pos, const Quaternion& p_rot, float p_a, float p_b, float p_c)
	{
		m_pos = p_pos;
		m_rot = p_rot;
		m_unk0x1c = p_a;
		m_unk0x20 = p_b;
		m_unk0x24 = p_c;
	}
};

// SIZE 0x38
struct sBrickDescBody {
	sBrickDescBody(const sPlacementDesc& p_placement, float p_mass, const Vector& p_scale)
	{
		m_placement = p_placement;
		m_mass = p_mass;
		m_scale = p_scale;
	}

	sPlacementDesc m_placement; // 0x00 (0x34 in the description)
	float m_mass;               // 0x28 (0x5c)
	Vector m_scale;              // 0x2c (0x60)
};

// SIZE 0xf0
struct sBrickDescHead {
	sBrickDescHead(const sObjectDescHeader& p_head, const sBrickDescBody& p_body, const sFileName& p_model)
		: m_head(p_head), m_body(p_body), m_model(p_model), m_mobileFlags(0)
	{
	}

	sObjectDescHeader m_head;   // 0x00
	sBrickDescBody m_body;      // 0x34
	sFileName m_model;          // 0x6c
	unsigned int m_mobileFlags; // 0xec
};

// SIZE 0xf8
struct sBrickDesc {
	sBrickDesc(const sBrickDescHead& p_head, cCarBrickManager* p_owner) : m_head(p_head), m_owner(p_owner), m_entry(0) {}
	~sBrickDesc() {}

	sBrickDescHead m_head; // 0x00
	cCarBrickManager* m_owner; // 0xf0
	sBrickEntry* m_entry;  // 0xf4
};

// FUNCTION: LEGORACERS2 0x43eab0
sBrickRing::sBrickRing()
{
	FUN_0043eac0();
}

// FUNCTION: LEGORACERS2 0x43eac0
void sBrickRing::FUN_0043eac0()
{
	m_head = 0;
	for (int i = 0; i < 16; i++) {
		m_items[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43eae0
void sBrickRing::FUN_0043eae0(cLegoCarBrick* p_brick)
{
	cLegoCarBrick* old = m_items[m_head];
	if (old) {
		old->m_unk0x1b0 |= 0x10;
	}
	m_items[m_head] = p_brick;
	m_head = (m_head + 1) & 0xf;
}

// FUNCTION: LEGORACERS2 0x43eb10
void sBrickRing::FUN_0043eb10(cLegoCarBrick* p_brick)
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
cCarBrickManager::cCarBrickManager(sObjectDesc* p_desc)
	: cObject(10, p_desc, 0), m_unk0x58(*(cLegoCar**) ((char*) p_desc + 0x38)), m_unk0x5c(*(sBrickList**) ((char*) p_desc + 0x34)), m_unk0x68(0), m_unk0x6c(0)
{
}

// FUNCTION: LEGORACERS2 0x43eb90
void cCarBrickManager::InitialiseObject()
{
	gDetachedBricksManager.FUN_0043eac0();

	static sBrickDesc s_desc(
		sBrickDescHead(sObjectDescHeader(0, String24("LegoBrick"), String24(g_unk0x553888)), sBrickDescBody(sBrickPlacementC(sBrickVec3C(0.0f, 0.0f, 0.0f), sBrickQuatC(sBrickVec3C(0.0f, 0.0f, 0.0f), 1.0f), 1.5f, 0.8f, 0.0f), 10.0f, sBrickVec3C(0.1f, 0.1f, 0.1f)), "game data\\objects\\bricks\\square\\1X1 black.MD2"),
		this);

	if ((m_flags & 0x800000) == 0) {
		m_unk0x60 = 0;
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		cLegoCarBrick** bricks = (cLegoCarBrick**) mm->GetMemory(m_unk0x5c->m_count * 4, "array of GM ptrs for carbricks");
		m_unk0x64 = bricks;
		cLegoUniqueBlocks* unique = (cLegoUniqueBlocks*) g_unk0x554498;
		int count = m_unk0x5c->m_count;
		if (count > 0) {
			for (int n = 0; n < count; n++, bricks++) {
				sBrickEntry* entry = &m_unk0x5c->m_entries[n];
				if (entry == &m_unk0x5c->m_entries[m_unk0x5c->m_count - 1]) {
					// the car body: show the shell model on the car and give it a shadow
					cModel* model = unique->GetUniqueModel(entry->m_brickId, 0);
					int category;
					sFileName* name = unique->GetName(entry->m_brickId, &category);
					cRenderObject* inst = m_unk0x58->m_unk0x48;
					int length = strlen(name->m_name);
					const char* shadow = 0;
					m_unk0x68 = (int) inst->m_unk0x08;
					inst->m_unk0x08 = model;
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
					inst->SetShadowable(1, (int) shadow, 1);

					sVec3Ext lo;
					sVec3Ext hi;
					lo.m_x = 2147483648.0f;
					lo.m_y = 2147483648.0f;
					lo.m_z = 2147483648.0f;
					Vector* corner = model->m_bounds->m_corners;
					hi.m_x = -2147483648.0f;
					hi.m_y = -2147483648.0f;
					hi.m_z = -2147483648.0f;
					for (int c = 8; c != 0; c--) {
						lo.FUN_0043f1c0(*corner);
						hi.FUN_0043f200(*corner);
						corner++;
					}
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
					model->m_shadow->SetDimensions(model->m_bounds, 2.0f - (width - 2.0f) * 0.33333334f,
												  1.5f - (float) ((depth - 2.0f) * 0.33333334f) * 0.5f); // D27: the cast keeps both fmuls
				}
				else {
					char name[0x18]; // orig: 24 bytes, it shares the quaternion temporary's slot (frame 0x264)
					s_desc.m_entry = entry;
					s_desc.m_owner = this;
					sprintf(name, "LegoBrick%d", g_unk0x56d2e8++);
					strcpy(s_desc.m_head.m_head.m_name.m_name, name);
					cLegoCarBrick* brick = new cLegoCarBrick((sGeneralMobileDesc*) &s_desc);
					*bricks = brick;
					brick->m_flags |= 0x400000;
					int brickId = entry->m_brickId;
					cModel* model = unique->GetUniqueModel(brickId, 0);
					brick->m_unk0x48->m_unk0x08 = model;
					if (g_renderer->VTable0x190() == 1) {
						model->SetShadowable(1, 0, 1);
					}
					brick->ManageTextureAnimation(1, m_unk0x58);
					m_unk0x60++;
				}
			}
		}
		m_unk0x58->m_unk0x29c = new cCarShellManager;
		m_unk0x58->m_unk0x29c->FUN_004452f0(m_unk0x58);
	}

	cObject::InitialiseObject();
	m_unk0x70 = 0;
	cLegoCarBrick** brick = m_unk0x64;
	int count = m_unk0x5c->m_count;
	if (count > 0) {
		int offset = 0;
		for (int i = 0; i < count; i++, offset += 0x14, brick++) {
			if ((sBrickEntry*) ((char*) m_unk0x5c + offset + 0x24) != &m_unk0x5c->m_entries[m_unk0x5c->m_count - 1]) {
				cLegoCarBrick* b = *brick;
				b->InitialiseObject();
				b->m_unk0x1b0 = 0;
				AttatchBrickToCar(i, 0.0f);
			}
		}
	}
	m_unk0x74 = 0;
}

// FUNCTION: LEGORACERS2 0x43f1c0
void sVec3Ext::FUN_0043f1c0(const Vector& p_other)
{
	if (m_x > p_other.m_x) {
		m_x = p_other.m_x;
	}
	if (m_y > p_other.m_y) {
		m_y = p_other.m_y;
	}
	if (m_z > p_other.m_z) {
		m_z = p_other.m_z;
	}
}

// FUNCTION: LEGORACERS2 0x43f200
void sVec3Ext::FUN_0043f200(const Vector& p_other)
{
	if (m_x < p_other.m_x) {
		m_x = p_other.m_x;
	}
	if (m_y < p_other.m_y) {
		m_y = p_other.m_y;
	}
	if (m_z < p_other.m_z) {
		m_z = p_other.m_z;
	}
}

// 0x43f240 is the empty destructor registered for s_desc of 0x43eb90 (compiler-generated).

// FUNCTION: LEGORACERS2 0x43f250
void cCarBrickManager::ShutDownObject()
{
	int count = m_unk0x5c->m_count;
	int last = count - 1;
	cLegoCarBrick** slot = &m_unk0x64[last];
	if (last >= 0) {
		int offset = last * 0x14;
		int remaining = last + 1;
		do {
			if ((sBrickEntry*) ((char*) m_unk0x5c + offset + 0x24) != &m_unk0x5c->m_entries[m_unk0x5c->m_count - 1]) {
				cLegoCarBrick* brick = *slot;
				cRenderObject* inst = brick->m_unk0x48;
				cModel* model = inst->m_unk0x08;
				brick->ManageTextureAnimation(0, m_unk0x58);
				if (g_renderer->VTable0x190() == 1) {
					model->SetShadowable(0, 0, 1);
				}
				int handle = *(int*) ((char*) brick->cObject::m_unk0x54 + 8);
				if (handle) {
					FUN_004b9870(&handle);
				}
				inst->m_unk0x08 = 0;
				brick->ShutDownObject();
			}
			offset -= 0x14;
			slot--;
			remaining--;
		} while (remaining != 0);
	}
	m_unk0x58->m_unk0x48->m_unk0x08 = 0;
	cObject::ShutDownObject();
	if (m_flags & 0x800000) {
		m_unk0x58->m_unk0x29c->DeleteBricks();
		cCarShellManager* shell = m_unk0x58->m_unk0x29c;
		if (shell) {
			delete shell;
		}
		m_unk0x58->m_unk0x29c = 0;
		cLegoCarBrick** slot = &m_unk0x64[count - 1];
		cLegoUniqueBlocks* unique = (cLegoUniqueBlocks*) g_unk0x554498;
		if (last >= 0) {
			int offset = last * 0x14;
			int remaining = last + 1;
			do {
				sBrickEntry* entry = (sBrickEntry*) ((char*) m_unk0x5c + offset + 0x24);
				if (entry == &m_unk0x5c->m_entries[m_unk0x5c->m_count - 1]) {
					unsigned int brickId = entry->m_brickId;
					cModel* model = unique->GetUniqueModel(brickId, 0);
					model->SetShadowable(0, 0, 1);
					m_unk0x58->m_unk0x48->m_unk0x08 = (cModel*) m_unk0x68;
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
		mem->Free(m_unk0x64);
	}
}

// FUNCTION: LEGORACERS2 0x43f430
int cCarBrickManager::VTable0x18(float p_time)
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
void cCarBrickManager::FUN_0043f4a0(float p_a)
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

// A random value in [0, 1) from the shared generator; 0 when the generator is not running.
inline float FUN_inline_BrickRandom()
{
	cRandom* r = GetRandomWrapper();
	if (r->m_unk0x48 == 0) {
		return 0.0f;
	}
	return r->m_float0.FUN_inline_Next01();
}

// m_unk0x1b0 state updates. The original writes them through a reference parameter: the store then stays
// above the loads that follow it (REF-1; a direct member update lets c2 hoist those loads above it).
static inline void FUN_inline_SetBrickLoose(unsigned int& p_state)
{
	p_state = (p_state & ~1) | 4;
}

static inline void FUN_inline_ClearBrickDone(unsigned int& p_state)
{
	p_state = p_state & ~8;
}

// FUNCTION: LEGORACERS2 0x43f560
void cCarBrickManager::DetatchBrickFromCar(int p_index, float p_unused)
{
	m_unk0x58->FUN_004447e0();
	cLegoCarBrick* brick = m_unk0x64[p_index];
	brick->m_unk0x1b4 = 0.0f;
	FUN_inline_SetBrickLoose(brick->m_unk0x1b0);
	FUN_004b9850(brick->m_unk0x08);
	brick->m_unk0x9c = *(int*) ((char*) m_unk0x58->m_unk0x1bc + 0x60) + 2;
	Vector v;
	v.m_x = FUN_inline_BrickRandom() - 0.5f;
	float y = FUN_inline_BrickRandom();
	float z = FUN_inline_BrickRandom() - 0.5f;
	v.m_x = v.m_x * g_unk0x5314b8;
	v.m_y = y * g_unk0x5314b8;
	v.m_z = z * g_unk0x5314b8;
	brick->m_unk0x1a0 = FUN_inline_At<Vector>(m_unk0x58, 0x118);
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
	FUN_004b9830((cCollisionObject*) brick->m_unk0x08);
	brick->m_unk0x9c = *(int*) ((char*) m_unk0x58->m_unk0x1bc + 0x60);
	FUN_inline_ClearBrickDone(brick->m_unk0x1b0);
	if (brick->m_flags & 2) {
		brick->m_flags &= ~2;
	}
	if (brick->m_flags & 8) {
		brick->m_flags &= ~8;
		if (!(brick->m_flags & 8)) {
			brick->m_flags |= 0x2000000;
		}
	}
	if (brick->m_flags & 4) {
		brick->m_flags &= ~4;
	}
	brick->FUN_0043ffe0();
	brick->m_unk0x1b0 &= ~4;
	unsigned int state = brick->m_unk0x1b0;
	if (p_time == 0.0f) {
		brick->m_unk0x1b0 = state | 1;
	}
	else {
		brick->m_unk0x194 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		brick->m_unk0x1a0 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		brick->m_unk0x1ac |= 3;
		brick->m_unk0x1b0 = state | 2;
		brick->m_unk0x1b8 = p_time;
	}
	m_unk0x58->m_unk0x29c->AttachBrick(p_index, brick);
	m_unk0x70++;
}

// FUNCTION: LEGORACERS2 0x43f870
cLegoCarBrick::cLegoCarBrick(sGeneralMobileDesc* p_desc)
	: cUnk0x5308d0(11, p_desc), m_unk0x18c(((sBrickDesc*) p_desc)->m_owner), m_unk0x190(((sBrickDesc*) p_desc)->m_entry)
{
	m_unk0x1ac = 0;
	m_unk0x1bc = 0;
}

// 0x43f910 cLegoCarBrick::VTable0x50 is in-class (header).

// Layer bits of the flags word, updated through its address (as cCheckPoint does): the stored value is
// then not carried into the test that follows, so it is a one-use temporary of the scratch rotation.
static inline void FUN_inline_Flags(unsigned int* p_flags, unsigned int p_clear, unsigned int p_set)
{
	*p_flags = *p_flags & p_clear | p_set;
}

// FUNCTION: LEGORACERS2 0x43f920
void cLegoCarBrick::InitialiseObject()
{
	cGeneralMobile::InitialiseObject();
	FUN_inline_Flags(&m_flags, 0xffe03fff, 0x2000);
	if ((m_flags & 0x800000) == 0) {
		if (m_unk0x18c->m_unk0x58->m_unk0x1bc->CanHaveShield() == 1) {
			g_unk0x5543f8.AddToShieldAnimator(m_unk0x48, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43f970
void cLegoCarBrick::ShutDownObject()
{
	if (m_unk0x18c->m_unk0x58->m_unk0x1bc->CanHaveShield() == 1) {
		g_unk0x5543f8.RemoveFromShieldAnimator(m_unk0x48);
	}
	cGeneralMobile::ShutDownObject();
}

// The statics of 0x43f9b0 / 0x440070: four quaternions built from constant temporaries.
struct sBrickRotations2 {
	sBrickRotations2()
	{
		*(Vector*) &m_q[0] = sVec3C(0.0f, 0.0f, 0.0f);
		m_q[0].m_w = 1.0f;
		*(Vector*) &m_q[1] = sVec3C(0.0f, 0.70711f, 0.0f);
		m_q[1].m_w = 0.70711f;
		*(Vector*) &m_q[2] = sVec3C(0.0f, 1.0f, 0.0f);
		m_q[2].m_w = 0.0f;
		*(Vector*) &m_q[3] = sVec3C(0.0f, 0.70711f, 0.0f);
		m_q[3].m_w = -0.70711f;
	}
	~sBrickRotations2() {}

	Quaternion m_q[4];
};

// Float sine / cosine (X19: the original multiplies the fresh fsin / fcos results in place).
static inline float BrickSin(float p_x)
{
	return (float) sin(p_x);
}

static inline float BrickCos(float p_x)
{
	return (float) cos(p_x);
}

// A float of the car parameters read by value (fld / fstp copies in 0x43f9b0).
static inline float BrickFloatAt(void* p_base, int p_offset)
{
	return *(float*) ((char*) p_base + p_offset);
}

// FUNCTION: LEGORACERS2 0x43f9b0
int cLegoCarBrick::VTable0x18(float p_time)
{
	unsigned int state = m_unk0x1b0;
	if ((state & 4) != 0) {
		// loose: it fades in and out of the world
		m_unk0x1b4 = p_time + m_unk0x1b4;
		int fading = (state >> 4) & 1;
		if (m_unk0x1b4 < g_unk0x531458 && !fading) {
			goto check;
		}
		if (m_unk0x1b4 < g_unk0x531458 && fading) {
			m_unk0x1b4 = g_unk0x531458;
		}
		FUN_004b9830((cCollisionObject*) m_unk0x08);
		{
			p_time = (m_unk0x1b4 - g_unk0x531458) / (g_unk0x53145c - g_unk0x531458);
			SetFading(0);
			m_unk0x180 = p_time;
		}
		FUN_inline_SetFlag(&m_flags, 2);
	check:
		state = m_unk0x1b0;
		int done = (state >> 3) & 1;
		if (m_unk0x1b4 < g_unk0x53145c && !done) {
			goto end;
		}
		// match-only: BITFOLD-1 second use of done (threaded away to 0 bytes, avoids duplicate float compare)
		if (done || !done) {
			m_unk0x1b0 = (state & 0xffffffef) | 8;
			FUN_inline_SetFlag(&m_flags, 2);
			FUN_inline_SetFlagNotify(&m_flags, 8);
			FUN_inline_SetFlag(&m_flags, 4);
			SetFading(1);
			*((char*) cObject::m_unk0x54 + 0xa0) = 0;
			FUN_004b9830((cCollisionObject*) m_unk0x08);
		}
		goto end;
	}

	{
		// on the car, or coming back to it
		if ((state & 8) != 0) {
			return 1;
		}
		static sBrickRotations2 s_rotations;
		cLegoCar* car = m_unk0x18c->m_unk0x58;
		sLegoCarParams* params = car->m_unk0x1bc;
		cMobilePhysics* body = (cMobilePhysics*) ((char*) car + 0x58);
		Vector base = *body->GetPos();
		base += params->m_unk0x130;
		Quaternion rot = *body->GetRot();
		rot.FUN_004a5500(params->m_unk0x13c);
		params = m_unk0x18c->m_unk0x58->m_unk0x1bc;
		if (m_unk0x1b0 & 1) {
			if (params != 0) {
				m_unk0x180 = BrickFloatAt(params, 0x70);
				if (params->CanHaveShield() == 1) {
					cRenderObject* model = m_unk0x48;
					model->m_unk0xa8 = *(short*) ((char*) params + 0x1cc);
					model->FUN_0043ff70();
					m_unk0x48->SetForcedTexture((const sUnk0x08*) ((char*) params + 0x1c4));
					m_unk0x48->m_flags |= 0x20;
					if (*(float*) ((char*) params + 0x1ac) > 0.0f) {
						g_unk0x5543f8.SetShieldAnimator(m_unk0x48, BrickFloatAt(params, 0x1b0));
					}
				}
			}
		}
		else {
			cRenderObject* inst = m_unk0x48;
			m_unk0x180 = 0;
			inst->m_unk0xa8 = -1;
			if (*(int*) &inst->m_unk0xac == -1) {
				inst->m_flags &= ~0x10;
			}
			else {
				inst->m_flags |= 0x10;
			}
			*(int*) &m_unk0x48->m_unk0xac = -1;
		}
		if (params != 0) {
			int follow = *(int*) ((char*) params + 0x80);
			cCamera* camera = *(cCamera**) ((char*) params + 0x84);
			if (follow != 0) {
				m_unk0x184 = 1;
			}
			else {
				m_unk0x188 = camera;
				m_unk0x184 = 0;
			}
		}

		Vector pos = m_unk0x190->m_pos;
		Matrix matrix;
		matrix.FUN_004a4d30(&rot);
		pos.FUN_004a4e00(matrix);
		pos.m_x = base.m_x + pos.m_x;
		pos.m_y = base.m_y + pos.m_y;
		pos.m_z = base.m_z + pos.m_z;
		if (m_unk0x190->m_rot != 0) {
			rot.FUN_004a5500(s_rotations.m_q[m_unk0x190->m_rot]);
		}
		if (m_unk0x1b0 & 1) {
			((cMobilePhysics*) ((char*) this + 0x58))->SetPos(&pos);
			((cMobilePhysics*) ((char*) this + 0x58))->SetRot(&rot);
			return 1;
		}

		// coming back: spiral in towards the place on the car
		float t = m_unk0x1b8;
		Vector offset;
		float rise = t * 1.5f;
		offset.m_y = rise;
		float angle = (c_pi * g_unk0x530c58) * (t * 360.0f);
		offset.m_x = (BrickCos(angle) * 1.3f) * t;
		offset.m_z = (BrickSin(angle) * 1.3f) * t;
		float half = angle * t * 0.5f;
		Quaternion spin;
		*(Vector*) &spin = sVec3C(0.0f, BrickSin(half), 0.0f);
		spin.m_w = BrickCos(half);
		float px = pos.m_x;
		float py = pos.m_y;
		float pz = pos.m_z;
		pos.m_x = px + offset.m_x;
		pos.m_y = py + offset.m_y;
		pos.m_z = pz + offset.m_z;
		spin.FUN_004a5500(rot);
		rot = spin;
		((cMobilePhysics*) ((char*) this + 0x58))->SetPos(&pos);
		((cMobilePhysics*) ((char*) this + 0x58))->SetRot(&rot);
		g_unk0x55449c->m_unk0x60->StartSparkle(&pos);
	}
end:
	return 1;
}

// FUNCTION: LEGORACERS2 0x43ff70
void cRenderObject::FUN_0043ff70()
{
	if (m_unk0xa8 == -1 && *(int*) &m_unk0xac == -1) {
		m_flags &= ~0x10;
	}
	else {
		m_flags |= 0x10;
	}
}

// 0x43ffb0 is the empty destructor registered for s_rotations of 0x43f9b0 (compiler-generated).

// FUNCTION: LEGORACERS2 0x43ffc0
int cLegoCarBrick::VTable0x24()
{
	if (m_unk0x1b0 & 4) {
		return cGeneralMobile::VTable0x24();
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x43ffe0
void cLegoCarBrick::FUN_0043ffe0()
{
	m_unk0x194 = sVec3C(0.0f, 0.0f, 0.0f);
	m_unk0x1a0 = sVec3C(0.0f, 0.0f, 0.0f);
	m_unk0x1ac = 0;
}

// FUNCTION: LEGORACERS2 0x440060
int cLegoCarBrick::FUN_00440060()
{
	return (int) m_unk0x190;
}

// FUNCTION: LEGORACERS2 0x440070
Quaternion* cLegoCarBrick::FUN_00440070()
{
	static sBrickRotations2 s_rotations;
	int index = m_unk0x190->m_rot;
	if (index < 0 || index >= 4) {
		return &s_rotations.m_q[0];
	}
	return &s_rotations.m_q[index];
}

// 0x4401d0 is the empty destructor registered for s_rotations of 0x440070 (compiler-generated).

// FUNCTION: LEGORACERS2 0x4401e0
int cLegoCarBrick::VTable0x20()
{
	if ((m_unk0x1b0 & 4) == 0) {
		return 0;
	}
	if (m_unk0x1ac != 0) {
		if (m_unk0x1ac & 1) {
			Vector& dst = m_unk0xfc;
			Vector& src = m_unk0x194;
			dst = src;
		}
		if (m_unk0x1ac & 2) {
			Vector& src = m_unk0x1a0;
			Vector& dst = m_unk0xc0;
			Vector v = src;
			dst = v;
			v *= m_unk0x120;
			m_unk0xa8 = v;
		}
		m_unk0x1ac = 0;
	}
	return cGeneralMobile::VTable0x20();
}

// FUNCTION: LEGORACERS2 0x4402b0
void cLegoCarBrick::VTable0x10(int p_contact)
{
	sMiniFigContact* contact = (sMiniFigContact*) p_contact;
	cMobilePhysics* mine = contact->m_unk0x28;
	cMobilePhysics* other = contact->m_unk0x2c;
	Vector point = contact->m_unk0x00;
	Vector* pos = mine->GetPos();
	point.m_x = point.m_x + pos->m_x;
	point.m_y = point.m_y + pos->m_y;
	point.m_z = point.m_z + pos->m_z;
	if (contact->m_unk0x2c == (cMobilePhysics*) cObject::m_unk0x54) {
		other = contact->m_unk0x28;
	}
	sMiniFigImpulse params;
	params.m_unk0x00 = 1.0f;
	params.m_unk0x04 = 0.0f;
	params.m_unk0x08 = 0.0f;
	params.m_colour[0] = 0;
	params.m_colour[1] = 0;
	params.m_colour[2] = 0;
	params.m_colour[3] = 0;
	params.m_unk0x10 = 0;
	params.FUN_inline_SetFlags(0, 1, 0);
	((cMobileBodySurfaceView*) other)->VTable0x0c((int) &params, (int) &point, 0x3f800000);
	g_unk0x5430f8->FUN_004403f0(&point, ((cUnk0x4403a0*) &contact->m_unk0x30)->FUN_004403a0(), sMiniFigColour(params.m_colour), params.m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x4403d0
sMiniFigColour::sMiniFigColour(const unsigned char* p_bytes)
{
	m_bytes[2] = p_bytes[0];
	m_bytes[1] = p_bytes[1];
	m_bytes[0] = p_bytes[2];
	m_bytes[3] = p_bytes[3];
}

// FUNCTION: LEGORACERS2 0x4403f0
void cUnk0x5430f8::FUN_004403f0(const Vector* p_pos, float p_strength, sMiniFigColour p_colour, float p_scale)
{
	if (p_strength >= 10.0f) {
		if (p_strength > 30.0f) {
			p_strength = 30.0f;
		}
		cRandomFloat* rnd = &GetRandomWrapper()->m_float1;
		rnd->m_seed = rnd->m_seed * rnd->m_mul + rnd->m_add;
		unsigned int rbits = (rnd->m_seed & rnd->m_mask) | *(unsigned int*) &rnd->m_scale;
		float size = ((*(float*) &rbits - 1.0f) * 0.8f + 0.6f)
					* ((p_strength - 10.0f) * 0.05f) * g_unk0x531568
				+ 0.4f;
		p_strength = size;
		if (p_scale > 0.5f) {
			p_scale = 0.5f;
		}
		float scaled = p_scale * 0.4f;
		p_scale = scaled * 255.0f;
		unsigned int alpha = FUN_inline_FloatToInt(p_scale);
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
		rnd = &GetRandomWrapper()->m_float1;
		at.m_x = ((rnd->FUN_inline_Next() - 1.0f) * 0.5f - 0.25f) + at.m_x;
		rnd = &GetRandomWrapper()->m_float1;
		at.m_z = ((rnd->FUN_inline_Next() - 1.0f) * 0.5f - 0.25f) + at.m_z;
		at.m_y = p_strength * 0.5f + at.m_y;
		g_unk0x55449c->m_unk0x78->MakeDustParticle(&at, (const unsigned int*) p_colour.m_bytes, p_strength, 0.0f);
	}
}

// FUNCTION: LEGORACERS2 0x4405d0
void cLegoCarBrick::ManageTextureAnimation(int p_flag, cLegoCar* p_car)
{
	p_car->ManageTextureAnimation(p_flag, m_unk0x48);
}
