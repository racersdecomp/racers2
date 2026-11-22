#include "minifig.h"
#include "descinit.h"
#include "camerarig.h"


#include "flare.h"
#include "rageflame.h"
// gamestatics.h's statics, written out so the unit's 0.25 can be annotated (0x44e3a0 divides by it).
#ifndef GAMESTATICS_H
#define GAMESTATICS_H
#include "name.h"
static String24 g_noname("noname");
static float g_unkHalf = 0.5f;           // in .data
// GLOBAL: LEGORACERS2 0x531b24
static const float g_mfQuarter = 0.25f; // in .rdata
static float g_unkInvHalf = 1.0f / g_unkHalf;
static float g_unkInvQuarter = 1.0f / g_mfQuarter;
#endif
#include "maths.h"

#include <math.h>

// ci-ui merge: views of other units forward inline to the real classes.
#include "carbuilderscreen.h"
inline void cUnk0x46a100::GetDriverPos(Vector* p_out) { ((cCarBuilderManager*) this)->GetDriverPos(p_out); }

// Static initialisers: 0x44e330 (2 pi, maths.h), 0x44e350 / 0x44e370 / 0x44e3a0 (gamestatics.h),
// 0x44e3d0 and 0x44e400 below, 0x44e4c0 / 0x44e6b0 / 0x44e850 / 0x44ea40 (model description
// statics, not reproduced), 0x4515c0 (the default cUnk0x54 at 0x56f638).

// GLOBAL: LEGORACERS2 0x531b1c
const float g_unk0x531b1c = 2.2374146f; // metres per second to miles per hour

// GLOBAL: LEGORACERS2 0x531b20
const float g_unk0x531b20 = 3.6f;

// GLOBAL: LEGORACERS2 0x531b28
const float g_unk0x531b28 = 0.8f;

// GLOBAL: LEGORACERS2 0x531b2c
const float g_unk0x531b2c = 0.25f;

// GLOBAL: LEGORACERS2 0x531b30
const float g_unk0x531b30 = 1.25f;

// GLOBAL: LEGORACERS2 0x531b34
const float g_unk0x531b34 = 3.0f;

// GLOBAL: LEGORACERS2 0x531b38
const float g_unk0x531b38 = 4.0f;

// GLOBAL: LEGORACERS2 0x531b3c
const float g_unk0x531b3c = 1.75f;

// GLOBAL: LEGORACERS2 0x56f210
float g_unk0x56f210 = g_unk0x531b28 * 3.0f - g_unk0x531b28;

// GLOBAL: LEGORACERS2 0x56ef00
float g_unk0x56ef00 = 1.0f / g_unk0x531b2c;

inline void FUN_inline_InitHead(sMiniFigDesc* p_desc, const String24& p_name, const String24& p_parent)
{
	p_desc->m_flags = 2;
	p_desc->m_name = FUN_inline_NameData(p_name);
	p_desc->m_parentName = FUN_inline_NameData(p_parent);
}

// FUNCTION: LEGORACERS2 0x44e420
sMiniFigDesc::sMiniFigDesc(int p_a, int p_b, int p_c, int p_d, int p_e, const String24& p_name)
{
	FUN_inline_InitHead(this, String24("NoName"), String24(g_unk0x553888));
	m_unk0x34 = p_a;
	m_unk0x38 = p_b;
	m_unk0x3c = p_c;
	m_unk0x40 = 0;
	m_unk0x44 = p_d;
	m_unk0x48 = p_e;
	m_unk0x4c = FUN_inline_NameData(p_name);
}

// Initialisers 0x44e4c0 (body), 0x44e6b0 (head), 0x44e850 (alien body) and 0x44ea40 (rama body). Built
// from by-value temporaries as the original does (descinit.h).
// GLOBAL: LEGORACERS2 0x56f020
sBodyDescInit g_unk0x56f020 = sBodyDescInit(
	sMobileDescInit(sObjectDescHeader(0, String24("NoName"), String24(g_unk0x553888)),
		sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
			0.5f, 0.2f, 0.0f), 100.0f, sDescVec3(0.01f, 0.01f, 0.01f)),
		sDescFileName("game data\\characters\\bodies\\models\\minifig body.md2"), 1),
	sDescFileName("game data\\characters\\bodies\\models\\minifig body.bsb"),
	sDescFileName("game data\\characters\\bodies\\models\\minifig body.skn"));

// GLOBAL: LEGORACERS2 0x56f530
sMobileDescBitsInit g_unk0x56f530 = sMobileDescBitsInit(sObjectDescHeader(2, String24("MiniFigHead"), String24(g_unk0x553888)),
	sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0.0f), 1.0f, sDescVec3(1.0f, 1.0f, 1.0f)),
	sDescFileName("game data\\characters\\heads\\models\\alexis.md2"), 1);

// GLOBAL: LEGORACERS2 0x56ed10
sBodyDescInit g_unk0x56ed10 = sBodyDescInit(
	sMobileDescInit(sObjectDescHeader(0, String24("NoName"), String24(g_unk0x553888)),
		sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
			0.5f, 0.2f, 0.0f), 100.0f, sDescVec3(0.01f, 0.01f, 0.01f)),
		sDescFileName("game data\\aliens\\alien bodies\\models\\alien body.md2"), 1),
	sDescFileName("game data\\aliens\\alien bodies\\models\\alien body.bsb"),
	sDescFileName("game data\\aliens\\alien bodies\\models\\alien body.skn"));

// GLOBAL: LEGORACERS2 0x56f218
sBodyDescInit g_unk0x56f218 = sBodyDescInit(
	sMobileDescInit(sObjectDescHeader(0, String24("NoName"), String24(g_unk0x553888)),
		sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f), sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f),
			0.5f, 0.2f, 0.0f), 100.0f, sDescVec3(0.01f, 0.01f, 0.01f)),
		sDescFileName("game data\\ramas\\rama bodies\\models\\rama body.md2"), 1),
	sDescFileName("game data\\ramas\\rama bodies\\models\\rama body.bsb"),
	sDescFileName("game data\\ramas\\rama bodies\\models\\rama body.skn"));

// FUNCTION: LEGORACERS2 0x44ec20
cLegoSkeleton::cLegoSkeleton(sSkeletonDesc* p_desc) : cWalkerSkeleton(p_desc), m_unk0x39c(0)
{
}

// FUNCTION: LEGORACERS2 0x44ec50
void cLegoMiniFig::InitialiseObject()
{
	cBodypartManager* db = g_unk0x554494;
	int created = 0;
	if (!(m_flags & 0x800000)) {
		created = 1;
		if (m_unk0x5c) {
			int idx = m_unk0x5c->m_unk0x58;
			m_unk0x84 = FUN_inline_MiniFigTable()->m_entries[idx].m_unk0x10;
			m_unk0x90 = FUN_inline_MiniFigTable()->m_entries[idx].m_unk0x14;
			m_unk0x88 = FUN_inline_MiniFigTable()->m_entries[idx].m_unk0x18;
			m_unk0x8c = FUN_inline_MiniFigTable()->m_entries[idx].m_unk0x1c;
		}
		else {
			m_unk0x84 = m_unk0x70;
			m_unk0x90 = m_unk0x74;
			m_unk0x88 = m_unk0x78;
			m_unk0x8c = m_unk0x7c;
		}

		sMiniFigBodyDesc* desc;
		if (m_unk0x90 == -1) {
			desc = (sMiniFigBodyDesc*) &g_unk0x56ed10;
			m_unk0x80 = 1;
			m_unk0x90 = 0;
		}
		else if (m_unk0x90 == -2) {
			desc = (sMiniFigBodyDesc*) &g_unk0x56f218;
			m_unk0x80 = 2;
			m_unk0x90 = 0;
		}
		else {
			desc = (sMiniFigBodyDesc*) &g_unk0x56f020;
			m_unk0x80 = 0;
		}

		desc->m_name = *(String24*) &m_unk0xa4;
		m_unk0x64 = new cLegoSkeleton(desc);
		m_unk0x64->m_flags |= 0x400000;
		sFileName model = *db->FUN_0044d870(m_unk0x84, m_unk0x80);
		g_unk0x56f530.m_model = model;
		m_unk0x68 = (cLegoSkeleton*) new cUnk0x5308d0(8, (sGeneralMobileDesc*) &g_unk0x56f530);
		m_unk0x68->m_flags |= 0x400000;
		m_unk0x64->FUN_004c2770(70.0f);
		m_unk0xd8 = -1;
		m_unk0xdc = -1;
		m_unk0xe0 = -1;
		switch (m_unk0x80) {
		case 1:
			m_unk0xd8 = g_renderer->LoadTexture("game data\\Aliens\\alien bodies\\textures\\default body.tga", 0, -1, 1, 1);
			break;
		case 2:
			m_unk0xd8 = g_renderer->LoadTexture("game data\\ramas\\rama bodies\\textures\\default body.tga", 0, -1, 1, 1);
			break;
		default:
			m_unk0xd8 = g_renderer->LoadTexture("game data\\characters\\bodies\\textures\\default grey torso.tga", 0, -1, 1, 1);
			m_unk0xdc = g_renderer->LoadTexture("game data\\characters\\heads\\textures\\null face.tga", 0, -1, 1, 1);
			m_unk0xe0 = g_renderer->LoadTexture("game data\\characters\\bodies\\textures\\default grey legs.tga", 0, -1, 1, 1);
		}

		db->CacheTorso(m_unk0x88, m_unk0x80, 1);
		if (m_unk0x80 == 0) {
			db->CacheLegs(m_unk0x8c, 1);
			db->CacheFace(m_unk0x90, 0, 1);
		}

		SetupLegodudeFootsteps();
	}

	cObject::InitialiseObject();
	unsigned int& flags = m_flags;
	flags = flags & 0xffe0dfff | 0xc000;
	m_unk0x94 = 0;
	m_unk0x6c = 0;
	m_unk0x64->InitialiseObject();
	if (created == 1) {
		cModel* model = m_unk0x64->m_unk0x48->m_unk0x08;
		m_unk0x64->m_unk0x48->SetShadowable(1, (int) "game data\\common\\effects\\shadow\\mini_shadow.tga", 0);
		model->m_shadow->SetDimensions(model->m_bounds, 1.75f, 3.5f);
		InitialiseShield();
	}

	m_unk0x170 = 0;
	FUN_00451280();
	FUN_00451290();
	m_unk0x64->FUN_inline_Flags()->FUN_inline_SetBody();
	m_unk0x64->m_unk0x39c = this;
	m_unk0x64->FUN_inline_Body()->SetPos(&m_unk0xbc);
	m_unk0x64->FUN_inline_Body()->SetRot(&m_unk0xc8);
	m_unk0x64->InitialiseWalkingValues((cLegoRacer*) m_unk0x5c, 0); // (cMiniFigCar is a view of the AI object)
	m_unk0x68->InitialiseObject();
	m_unk0x68->FUN_inline_Flags()->FUN_inline_SetHead();
	if (m_unk0x80 == 0) {
		m_unk0x98 = m_unk0xd8;
		m_unk0xa0 = m_unk0xdc;
		m_unk0x9c = m_unk0xe0;
		PickFace(m_unk0x90);
		PickExpression(0);
		PickTorso(m_unk0x88, 0);
		PickLegs(m_unk0x8c);
	}
	else {
		if (m_unk0x74 == -1) {
			m_unk0x98 = m_unk0xd8;
			PickTorso(m_unk0x88, m_unk0x80);
		}
		else {
			m_unk0x98 = m_unk0xd8;
			PickTorso(m_unk0x88, m_unk0x80);
		}
	}

	if (m_unk0x5c) {
		m_unk0x64->m_unk0x9c = m_unk0x5c->m_unk0x60;
	}

	m_unk0x60 = 0;
	ChangeMiniFigMode(m_state);
	m_unk0x18c = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
}

// FUNCTION: LEGORACERS2 0x44f0d0
void cLegoMiniFig::ShutDownObject()
{
	if (m_unk0x6c) {
		m_unk0x68->m_unk0x48->m_unk0x08 = m_unk0x6c;
	}

	m_unk0x68->ShutDownObject();
	ShutdownShield();
	m_unk0x64->m_unk0x48->SetShadowable(0, 0, 1);
	m_unk0x64->ShutDownObject();
	cObject::ShutDownObject();
	ShutdownFootsteps();
	if (m_unk0x80 <= 0 || m_unk0x80 > 2) {
		g_renderer->UnloadTexture(m_unk0xe0, 1);
		g_renderer->UnloadTexture(m_unk0xdc, 1);
	}

	g_renderer->UnloadTexture(m_unk0xd8, 1);
	cBodypartManager* db = g_unk0x554494;
	if (db) {
		if (m_unk0x5c) {
			int index = m_unk0x5c->m_unk0x58;
			if (m_unk0x80 == 0) {
				db->CacheFace(FUN_inline_MiniFigTable()->m_entries[index].m_unk0x14, 0, 0);
				db->CacheLegs(FUN_inline_MiniFigTable()->m_entries[index].m_unk0x1c, 0);
			}

			db->CacheTorso(FUN_inline_MiniFigTable()->m_entries[index].m_unk0x18, m_unk0x80, 0);
		}
		else {
			if (m_unk0x80 == 0) {
				db->CacheFace(m_unk0x74, 0, 0);
				db->CacheLegs(m_unk0x7c, 0);
			}

			db->CacheTorso(m_unk0x78, m_unk0x80, 0);
		}
	}

	if (m_unk0x68) {
		delete m_unk0x68;
	}

	if (m_unk0x64) {
		delete m_unk0x64;
	}
}

// Hands a part over to a camera (0x44f250 does it for both parts; as a helper the stores of 0
// share the compare's zero register and the parts are not loaded ahead of the branch, b138).
static inline void FUN_inline_SetCamera(cLegoSkeleton* p_part, cCamera* p_camera)
{
	p_part->m_unk0x188 = p_camera;
	p_part->m_unk0x184 = 0;
}

// FUNCTION: LEGORACERS2 0x44f250
int cLegoMiniFig::VTable0x18(float p_time)
{
	float speed = 0.0f;
	int c = 1;
	int a = 0;
	int b = c;
	if (m_unk0x5c) {
		if (g_unk0x572f94 == 0) {
			speed = m_unk0x5c->m_unk0x70;
		}

		int mode = m_unk0x5c->m_unk0xdc;
		a = m_unk0x5c->m_unk0x84;
		b = m_unk0x5c->m_unk0x80;
		if (mode == 1) {
			c = 0;
		}
	}

	m_unk0x64->m_unk0x48->m_unk0x08->m_shadow->m_unk0x10 = c;
	m_unk0x68->m_unk0x180 = speed;
	m_unk0x64->m_unk0x180 = speed;
	cRenderObject* model = m_unk0x68->m_unk0x48;
	model->m_unk0xa8 = (short) m_unk0x188;
	model->FUN_0043ff70();
	m_unk0x68->m_unk0x48->SetForcedTexture(&m_unk0x180);
	m_unk0x68->m_unk0x48->m_flags |= 0x20;
	cRenderObject* instance = m_unk0x64->m_unk0x48;
	int id = (short) m_unk0x188;
	instance->m_unk0xa8 = id;
	if (id == -1 && instance->m_unk0xac.m_unk0x00 == -1) {
		instance->m_flags &= ~0x10;
	}
	else {
		instance->m_flags |= 0x10;
	}

	m_unk0x64->m_unk0x48->SetForcedTexture(&m_unk0x180);
	m_unk0x64->m_unk0x48->m_flags |= 0x20;
	UpdateShield();
	if (b != 0) {
		m_unk0x68->m_unk0x184 = 1;
		m_unk0x64->m_unk0x184 = 1;
	}
	else {
		FUN_inline_SetCamera(m_unk0x68, (cCamera*) a);
		FUN_inline_SetCamera(m_unk0x64, (cCamera*) a);
	}

	switch (m_state) {
	case 1:
		ModeDriving(p_time);
		return 1;
	case 3:
		ModeBuilder(p_time);
		return 1;
	case 4:
		ModeCarBuilder(p_time);
		return 1;
	case 2:
		ModeOnFoot(p_time);
		return 1;
	case 6:
		ModeStanding(p_time);
		return 1;
	case 5:
	default:
		((cPS2SoundInterface*) this)->FUN_004ef550(*(int*) &p_time);
		return 1;
	}
}


// FUNCTION: LEGORACERS2 0x44f450
cLegoMiniFig::cLegoMiniFig(sMiniFigDesc* p_desc)
	: cObject(10, (sObjectDesc*) p_desc, 0), m_state(p_desc->m_unk0x38), m_unk0x5c((cMiniFigCar*) p_desc->m_unk0x34),
	  m_unk0x70(p_desc->m_unk0x3c), m_unk0x74(p_desc->m_unk0x40), m_unk0x78(p_desc->m_unk0x44),
	  m_unk0x7c(p_desc->m_unk0x48), m_unk0xa4(p_desc->m_unk0x4c)
{
}

// SYNTHETIC: LEGORACERS2 0x44f540
// cLegoMiniFig::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x44f560
cLegoMiniFig::~cLegoMiniFig()
{
}

// FUNCTION: LEGORACERS2 0x44f570
void cLegoMiniFig::PickHead(int p_a)
{
	cBodypartManager* db = g_unk0x554494;
	if (!m_unk0x6c) {
		m_unk0x6c = m_unk0x68->m_unk0x48->m_unk0x08;
	}

	m_unk0x68->m_unk0x48->m_unk0x08->ReplaceTexture(m_unk0xa0, m_unk0xdc);
	m_unk0x68->m_unk0x48->m_unk0x08 = (cModel*) db->FUN_0044da70(p_a);
	m_unk0xa0 = m_unk0xdc;
}

// FUNCTION: LEGORACERS2 0x44f5d0
void cLegoMiniFig::PickTorso(int p_a, int p_b)
{
	cBodypartManager* db = g_unk0x554494;
	int r = db->FUN_0044d8c0(p_a, p_b);
	cModel* model = m_unk0x64->m_unk0x48->m_unk0x08;
	model->ReplaceTexture(m_unk0x98, r);
	m_unk0x98 = r;
}

// FUNCTION: LEGORACERS2 0x44f610
void cLegoMiniFig::PickLegs(int p_a)
{
	int r = g_unk0x554494->FUN_0044d920(p_a);
	m_unk0x64->m_unk0x48->m_unk0x08->ReplaceTexture(m_unk0x9c, r);
	m_unk0x9c = r;
}

// FUNCTION: LEGORACERS2 0x44f650
void cLegoMiniFig::PickExpression(int p_a)
{
	cBodypartManager* db = g_unk0x554494;
	int r = db->GetFaceTextureID(m_unk0x90, p_a);
	cModel* model = m_unk0x68->m_unk0x48->m_unk0x08;
	model->ReplaceTexture(m_unk0xa0, r);
	m_unk0xa0 = r;
}

// FUNCTION: LEGORACERS2 0x44f690
void cLegoMiniFig::PickFace(int p_a)
{
	int r = g_unk0x554494->GetFaceTextureID(p_a, 0);
	m_unk0x68->m_unk0x48->m_unk0x08->ReplaceTexture(m_unk0xa0, r);
	m_unk0xa0 = r;
	m_unk0x90 = p_a;
}

// FUNCTION: LEGORACERS2 0x44f6e0
void cLegoMiniFig::ChangeMiniFigMode(int p_state)
{
	if (p_state == 5) {
		m_unk0x64->FUN_004c1e10(1);
		m_unk0x68->FUN_inline_Flags()->FUN_inline_Show();
	}
	else {
		m_unk0x64->FUN_004c1e10(0);
		m_unk0x68->FUN_inline_Flags()->FUN_inline_Hide();
	}

	cUnk0x54* body = m_unk0x64->FUN_inline_Body();
	body->m_unk0x0cBits.m_bit0 = 0;

	switch (p_state) {
	case 1:
		ModeInitDriving();
		return;
	case 2:
		ModeInitOnFoot();
		return;
	case 3:
		ModeInitBuilder();
		return;
	case 4:
		ModeInitCarBuilder();
		return;
	case 6:
		ModeInitStanding();
		return;
	case 5:
	default:
		ModeInitNoAnimation();
		return;
	}
}

// FUNCTION: LEGORACERS2 0x44f7c0
void cLegoMiniFig::ForceMinifigPosition(const Vector* p_pos)
{
	Vector pos = *p_pos;
	if (m_state == 1) {
		DoSeatPositionThing(&pos);
		PositionFigHead();
	}
	else {
		m_unk0x64->FUN_inline_Body()->SetPos(p_pos);
		PositionFigHead();
	}
}

// FUNCTION: LEGORACERS2 0x44f820
void cLegoMiniFig::DoSeatPositionThing(const Vector* p_pos)
{
	sQuat rot = *m_unk0x5c->VTable0x58();
	sUnk0x53e3c0Entry* entry = &FUN_inline_MiniFigTable()->m_entries[m_unk0x5c->m_unk0x58];
	Vector pos = entry->m_unk0x00;
	pos.m_y += 0.2f;
	pos.m_z -= 0.1f;
	sMatrix33 matrix;
	matrix.FUN_004a4d30(&rot);
	pos.FUN_004a4e00(matrix);
	if (!p_pos) {
		p_pos = m_unk0x5c->VTable0x54();
	}

	pos.m_x += p_pos->m_x;
	pos.m_y += p_pos->m_y;
	pos.m_z += p_pos->m_z;
	m_unk0x64->FUN_inline_Body()->SetPos(&pos);
	m_unk0x64->FUN_inline_Body()->SetRot(&rot);
}

// FUNCTION: LEGORACERS2 0x44f920
void cLegoMiniFig::PositionFigHead()
{
	Vector pos;
	sQuat rot;
	m_unk0x64->GetHeadPosAndOrient(&pos, &rot);
	m_unk0x68->FUN_inline_Body()->SetPos(&pos);
	m_unk0x68->FUN_inline_Body()->SetRot(&rot);
}

inline float FUN_inline_RandomFloat(cRandomFloat* p_random)
{
	p_random->m_seed = p_random->m_seed * p_random->m_mul + p_random->m_add;
	unsigned int bits = (p_random->m_seed & p_random->m_mask) | (unsigned int&) p_random->m_scale;
	return (float&) bits;
}

// FUNCTION: LEGORACERS2 0x44f960
void cLegoMiniFig::ModeInitDriving()
{
	m_state = 1;
	m_unk0xec = 0;
	m_unk0xe4 = 0.0f;
	m_unk0xe8 = 0.0f;
	m_unk0x10c = 0.0f;
	m_unk0x108 = 0.0f;
	cAnimMaster* anim = m_unk0x64->m_unk0x1e4;
	anim->m_mode = 1;
	m_unk0xf8 = anim->FindAnimationID("CRASH_FRONT", 1);
	m_unk0xfc = anim->FindAnimationID("CRASH_REAR", 1);
	m_unk0x100 = anim->FindAnimationID("DRIVE_LEFT", 1);
	m_unk0x104 = anim->FindAnimationID("DRIVE_RIGHT", 1);
	m_unk0x118 = anim->FindAnimationID("RUN_LOOP", 1);
	m_unk0x110 = anim->FindAnimationID("RUN_LEFTTURN_LOOP", 1);
	m_unk0x114 = anim->FindAnimationID("RUN_RIGHTTURN_LOOP", 1);
	anim->InitAnimIntoSlot("DRIVE_CENTRE", 0);
	anim->InitAnimIDIntoSlot(m_unk0x104, 1);
	anim->InitAnimIDIntoSlot(m_unk0xf8, 2);
	anim->SetManualParameters(0, 1.0f, 1.0f, 0);
	anim->SetManualParameters(1, 1.0f, 0.0f, 0);
	anim->SetManualParameters(2, 1.0f, 0.0f, 0);
	anim->SetManualParameters(3, 1.0f, 0.0f, 0);
	m_unk0xf4 = 1;
	m_unk0xf0 = 1;
	m_unk0x64->m_unk0x9c = m_unk0x5c->m_unk0x60;
	FUN_004b9830((cCollisionObject*) m_unk0x64->m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x44fac0
void cLegoMiniFig::ModeDriving(float p_time)
{
	DoSeatPositionThing(0);
	PositionFigHead();
	MakeTheMiniFigLookSomewhereInteresting();
	unsigned int input = *m_unk0x5c->GetControlData(0);
	float axis = (float) ((signed char*) &input)[2] * (1.0f / 127.0f);
	if (axis < 0.0f) {
		m_unk0xe4 = m_unk0xe4 - p_time * 4.0f;
		if (m_unk0xe4 < -1.0f) {
			m_unk0xe4 = -1.0f;
		}
	}
	else if (axis > 0.0f) {
		m_unk0xe4 = p_time * 4.0f + m_unk0xe4;
		if (m_unk0xe4 > 1.0f) {
			m_unk0xe4 = 1.0f;
		}
	}

	cAnimMaster* anim = m_unk0x64->m_unk0x1e4;
	if (m_unk0xe4 < 0.0f) {
		if (m_unk0xf4 != 0) {
			anim->InitAnimIDIntoSlot(m_unk0x100, 1);
			m_unk0xf4 = 0;
		}

		m_unk0xe4 = p_time + m_unk0xe4;
		if (m_unk0xe4 > 0.0f) {
			m_unk0xe4 = 0.0f;
			anim->StopAnim(1);
			m_unk0xf4 = -1;
		}
	}
	else if (m_unk0xe4 > 0.0f) {
		if (m_unk0xf4 != 1) {
			anim->InitAnimIDIntoSlot(m_unk0x104, 1);
			m_unk0xf4 = 1;
		}

		m_unk0xe4 = m_unk0xe4 - p_time;
		if (m_unk0xe4 < 0.0f) {
			m_unk0xe4 = 0.0f;
			anim->StopAnim(1);
			m_unk0xf4 = -1;
		}
	}

	if (m_unk0x10c > 0.0f) {
		m_unk0x10c = m_unk0x10c - p_time;
		if (m_unk0x10c < 0.0f) {
			m_unk0x10c = 0.0f;
		}

		m_unk0xe8 = m_unk0x108 + m_unk0xe8;
		if (m_unk0xe8 < -1.0f) {
			m_unk0xe8 = -1.0f;
		}
		else if (m_unk0xe8 > 1.0f) {
			m_unk0xe8 = 1.0f;
		}
	}

	if (m_unk0xe8 < 0.0f) {
		if (m_unk0xf0 != 0) {
			anim->InitAnimIDIntoSlot(m_unk0xfc, 2);
			m_unk0xf0 = 0;
		}

		m_unk0xe8 = p_time * 4.0f + m_unk0xe8;
		if (m_unk0xe8 > 0.0f) {
			m_unk0xe8 = 0.0f;
			anim->StopAnim(2);
			m_unk0xf0 = -1;
		}
	}
	else if (m_unk0xe8 > 0.0f) {
		if (m_unk0xf0 != 1) {
			anim->InitAnimIDIntoSlot(m_unk0xf8, 2);
			m_unk0xf0 = 1;
		}

		m_unk0xe8 = m_unk0xe8 - p_time * 4.0f;
		if (m_unk0xe8 < 0.0f) {
			m_unk0xe8 = 0.0f;
			anim->StopAnim(2);
			m_unk0xf0 = -1;
		}
	}

	float t = m_unk0xe4;
	if (t < 0.0f) {
		t = -t;
	}

	anim->SetAnimBlend(1.0f - t, 0);
	anim->SetAnimBlend(t, 1);
	t = m_unk0xe8;
	if (t < 0.0f) {
		t = -t;
	}

	if (t > 0.0f) {
		float a = anim->FUN_004c5700(0);
		float f = 1.0f - t;
		float b = anim->FUN_004c5700(1) * f;
		anim->SetAnimBlend(f * a, 0);
		anim->SetAnimBlend(b, 1);
	}

	anim->SetAnimBlend(t, 2);
}

// FUNCTION: LEGORACERS2 0x44fe60
void cLegoMiniFig::FUN_0044fe60(const Vector* p_vec)
{
	Vector v = *p_vec;
	if (v.m_z > 0.0f) {
		m_unk0x108 = 0.2f;
		m_unk0x10c = 0.2f;
	}
	else {
		m_unk0x108 = -0.2f;
		m_unk0x10c = 0.2f;
	}
}

// The head's look-at target point, blended in from the start (cSkeleton member in the original, probably).
static inline void FUN_inline_SetHeadTarget(cLegoSkeleton* p_part, const Vector& p_target)
{
	p_part->m_unk0x19c = p_target;
	p_part->m_unk0x1cc = 1.0f;
}

// FUNCTION: LEGORACERS2 0x44fec0
void cLegoMiniFig::ModeInitBuilder()
{
	m_state = 3;
	cAnimMaster* anim = m_unk0x64->m_unk0x1e4;
	anim->m_mode = 1;
	anim->InitAnimIntoSlot("IDLE_LOOP", 0);
	anim->SetManualParameters(0, 1.0f, 0.0f, 0);
	anim->SetManualParameters(1, 1.0f, 1.0f, 0);
	anim->SetManualBlend(0.0f);
	Vector v;
	v.m_x = 0.0f;
	v.m_y = 0.0f;
	v.m_z = 0.0f;
	m_unk0x64->FUN_inline_Body()->SetPos(&v);
	PositionFigHead();
	m_unk0x148 = 0;
	m_unk0x140 = 0;
	m_unk0x144 = 1;
	m_unk0x138 = 100.0f;
	m_unk0x16c = 0;
	SetNextBuilderAnim("IDLE_LOOP", 1.0f, 1);
	m_unk0x14c = 0;
	m_unk0x150 = 0;
	m_unk0x154 = 1.0f;
	m_unk0x164 = 0;
	m_unk0x168 = 1.3f;
	cRandomFloat* ga = &GetRandomWrapper()->m_float1;
	float a = FUN_inline_RandomFloat(ga);
	float b = FUN_inline_RandomFloat(&GetRandomWrapper()->m_float1);

	v.m_x = (b - 1.0f) * 0.5f - 0.25f;
	v.m_y = (a - 1.0f) * 0.3f - 0.25f;
	v.m_z = 1.0f;
	FUN_inline_SetHeadTarget(m_unk0x64, v);
	FUN_004b9830((cCollisionObject*) m_unk0x64->m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x450070
void cLegoMiniFig::ModeBuilder(float p_time)
{
	cAnimMaster* anim = m_unk0x64->m_unk0x1e4;
	m_unk0x138 = p_time + m_unk0x138;
	if (m_unk0x138 <= g_mfQuarter) {
		float blend = m_unk0x138 * g_unkInvQuarter;
		float weight; // match-only: the weight passes through a stack slot
		if (m_unk0x144 == 1) {
			weight = blend;
			anim->SetManualBlend(weight);
		}
		else {
			weight = 1.0f - blend;
			anim->SetManualBlend(weight);
		}
	}
	else if (m_unk0x138 < m_unk0x13c) {
		const char* name = m_unk0x140;
		if (name) {
			m_unk0x140 = 0;
			SetNextBuilderAnim(name, 1.0f, 0);
		}
	}
	else {
		SetNextBuilderAnim("IDLE_LOOP", 1.0f, 1);
	}

	m_unk0x150 = p_time + m_unk0x150;
	if (m_unk0x150 > m_unk0x154) {
		int next = m_unk0x14c == 0;
		m_unk0x150 = 0;
		m_unk0x14c = next;
		PickExpression(next);
		float delay;
		if (m_unk0x14c == 1) {
			delay = (FUN_inline_RandomFloat(&GetRandomWrapper()->m_float1) - 1.0f) * 0.5f + 0.25f;
		}
		else {
			delay = FUN_inline_RandomFloat(&GetRandomWrapper()->m_float1) - 1.0f;
			delay = delay + delay + 1.0f;
		}

		m_unk0x154 = delay;
	}

	m_unk0x164 = p_time + m_unk0x164;
	if (m_unk0x164 > m_unk0x168) {
		m_unk0x164 = 0;
		float a = FUN_inline_RandomFloat(&GetRandomWrapper()->m_float1);
		float b = FUN_inline_RandomFloat(&GetRandomWrapper()->m_float1);
		Vector v;
		v.m_x = (b - 1.0f) * 0.5f - 0.25f;
		v.m_y = (a - 1.0f) * 0.3f - 0.25f;
		v.m_z = 1.0f;
		FUN_inline_SetHeadTarget(m_unk0x64, v);
		m_unk0x168 = (FUN_inline_RandomFloat(&GetRandomWrapper()->m_float1) - 1.0f) * 1.5f + 0.5f;
	}

	PositionFigHead();
}

// FUNCTION: LEGORACERS2 0x450300
void cLegoMiniFig::SetNextBuilderAnim(const char* p_name, float p_a, int p_b)
{
	if (m_unk0x138 <= g_mfQuarter) {
		m_unk0x140 = p_name;
		return;
	}

	cAnimMaster* anim = m_unk0x64->m_unk0x1e4;
	anim->InitAnimIntoSlot(p_name, m_unk0x144);
	float on = 1.0f;
	if (m_unk0x144 != 1) {
		on = 0.0f;
	}

	anim->SetManualBlend(on);
	m_unk0x138 = 0.0f;
	m_unk0x13c = anim->m_tracks[m_unk0x144]->m_entry->m_unk0x144 / p_a - g_mfQuarter;
	anim->SetManualSpeed(m_unk0x144, p_a);
	m_unk0x144 = m_unk0x144 == 0;
	if (p_b != m_unk0x16c) {
		m_unk0x64->HeadOverride(p_b);
		m_unk0x16c = p_b;
	}
}

// FUNCTION: LEGORACERS2 0x4503e0
void cLegoMiniFig::ModeInitCarBuilder()
{
	m_state = 4;
	cAnimMaster* anim = m_unk0x64->m_unk0x1e4;
	anim->m_mode = 1;
	anim->InitAnimIntoSlot("DRIVE_CENTRE", 0);
	anim->SetManualParameters(0, 1.0f, 1.0f, 0);
	anim->SetManualParameters(1, 1.0f, 0.0f, 0);
	anim->SetManualParameters(2, 1.0f, 0.0f, 0);
	anim->SetManualParameters(3, 1.0f, 0.0f, 0);
	Vector pos;
	pos.m_x = 0.0f;
	pos.m_y = 0.0f;
	pos.m_z = 0.0f;
	m_unk0x64->FUN_inline_Body()->SetPos(&pos);
	PositionFigHead();
	FUN_004b9830((cCollisionObject*) m_unk0x64->m_unk0x08);
}

// GLOBAL: LEGORACERS2 0x531c8c
const float g_unk0x531c8c = -0.4f;

// match-only: unused since 0x4504a0 takes the literal; kept for the unit's symbol count (G10 tie in 0x450e70)
const float g_unk0x531c38 = 0.16f;

// FUNCTION: LEGORACERS2 0x4504a0
void cLegoMiniFig::ModeCarBuilder(float p_time)
{
	Vector v;
	FUN_inline_MiniFigWorld()->m_unk0x6c->GetDriverPos(&v);
	v += sVec3C(0.0f, 0.16f, 0.0f);
	v.m_z -= 0.1f;
	m_unk0x64->FUN_inline_Body()->SetPos(&v);
	PositionFigHead();
}

// FUNCTION: LEGORACERS2 0x450500
void cLegoMiniFig::ModeInitOnFoot()
{
	m_state = 2;
	cAnimMaster* anim = m_unk0x64->m_unk0x1e4;
	anim->m_mode = 1;
	anim->InitAnimIntoSlot("IDLE_LOOP", 0);
	anim->InitAnimIntoSlot("INAIR_LOOP", 1);
	anim->SetManualParameters(0, 1.0f, 1.0f, 0);
	anim->SetManualParameters(1, 1.0f, 0.0f, 0);
	anim->SetManualBlend(0.0f);
	m_unk0x11c = 1;
	m_unk0x120 = 0;
	m_unk0x128 = 0;
	Vector pos = *m_unk0x5c->VTable0x54();
	pos.m_y += 1.0f;
	m_unk0x64->FUN_inline_Body()->SetPos(&pos);
	sQuat rot = *m_unk0x5c->VTable0x58();
	sMatrix33 matrix;
	matrix.FUN_004a4d30(&rot);
	Vector dir;
	dir.FUN_inline_Set(matrix.m_m[0][2], 0.0f, matrix.m_m[2][2]);
	if (dir.m_x == 0.0f && dir.m_z == 0.0f) {
		dir.m_z = 1.0f;
	}

	dir.FUN_004a4c80();
	m_unk0x64->m_unk0x2b8 = dir;
	m_unk0x64->m_unk0x18c |= 0x60000;
	Vector up;
	up.m_x = 0.0f;
	up.m_y = 20000.0f;
	up.m_z = 0.0f;
	m_unk0x64->SetExternalForce(&up);
	m_unk0x64->m_unk0xc0 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_unk0x64->m_unk0xa8 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	FUN_004b9850((int) m_unk0x64->m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x450720
void cLegoMiniFig::ModeOnFoot(float p_time)
{
	float steer = 0.0f;
	unsigned int input = *m_unk0x5c->GetControlData(0);
	cAnimMaster* anim = m_unk0x64->m_unk0x1e4;
	switch (m_unk0x11c) {
	default:
		if (m_unk0x64->m_unk0x2a8 & 4) {
			m_unk0x11c = 2;
			m_unk0x124 = 0.0f;
			m_unk0x120 = 0.0f;
			m_unk0x12c = g_unk0x531b30;
		}
		break;
	case 3: {
		if (input & 0x100) {
			m_unk0x124 = m_unk0x124 + 0.05f;
			if (m_unk0x124 > 1.0f) {
				m_unk0x124 = 1.0f;
			}
		}
		else {
			m_unk0x124 = m_unk0x124 - 0.03f;
			if (m_unk0x124 < 0.0f) {
				m_unk0x124 = 0.0f;
			}
		}

		float axis = (float) ((signed char*) &input)[2] * (1.0f / 127.0f);
		float step = p_time * 3.0f;
		if (axis > 0.1f) {
			m_unk0x128 = m_unk0x128 - step;
			steer = 100.0f;
			if (m_unk0x128 < -1.0f) {
				m_unk0x128 = -1.0f;
			}
		}
		else if (axis < -0.1f) {
			m_unk0x128 = step + m_unk0x128;
			steer = -100.0f;
			if (m_unk0x128 > 1.0f) {
				m_unk0x128 = 1.0f;
			}
		}
		else if (m_unk0x128 < 0.0f) {
			m_unk0x128 = step + m_unk0x128;
			if (m_unk0x128 > 0.0f) {
				m_unk0x128 = 0.0f;
			}
		}
		else if (m_unk0x128 > 0.0f) {
			m_unk0x128 = m_unk0x128 - step;
			if (m_unk0x128 < 0.0f) {
				m_unk0x128 = 0.0f;
			}
		}

		float left = m_unk0x124 * m_unk0x128;
		float right = -left;
		if (left < 0.0f) {
			left = 0.0f;
		}

		if (right < 0.0f) {
			right = 0.0f;
		}

		anim->SetAnimBlend(left, 2);
		anim->SetAnimBlend(right, 3);
		anim->SetManualBlend(1.0f - m_unk0x124);
		if (steer != 0.0f) {
			m_unk0x64->SteerWalkerSkeletonByAngle(steer);
		}

		float speed = m_unk0x5c->m_unk0x194;
		if (speed != 0.0f) {
			m_unk0x12c = (p_time + p_time) + m_unk0x12c;
			if (speed == 0.25f) {
				if (m_unk0x12c > g_unk0x531b34) {
					m_unk0x12c = g_unk0x531b34;
				}
			}
			else if (m_unk0x12c > g_unk0x531b38) {
				m_unk0x12c = g_unk0x531b38;
			}

			sMatrix33 matrix;
			matrix.FUN_004a4d30(&m_unk0x64->m_unk0x48->m_rot);
			Vector dir;
			dir.FUN_inline_Set(matrix.m_m[0][1], matrix.m_m[1][1], matrix.m_m[2][1]);
			if (dir.m_y > 0.25f) {
				Vector pos = m_unk0x18c;
				pos.m_y += 0.2f;
				((sUnk0x55449cView*) g_unk0x55449c)->m_unk0x88->DropTrail(&pos, &dir, m_unk0x54, 1);
			}
		}
		else {
			m_unk0x12c = m_unk0x12c - p_time * 5.0f;
			if (m_unk0x12c < g_unk0x531b30) {
				m_unk0x12c = g_unk0x531b30;
			}
		}

		anim->SetManualSpeed(1, m_unk0x12c);
		anim->SetManualSpeed(2, m_unk0x12c);
		anim->SetManualSpeed(3, m_unk0x12c);
		m_unk0x64->MoveWalkerSkeleton(((g_unk0x531b3c + g_unk0x531b30) / (g_unk0x531b3c + m_unk0x12c)) * 5.0f, 1);
		if (m_unk0x124 > 0.05f) {
			m_unk0x64->ProcessFootsteps(1);
		}
		break;
	}
	case 2:
		m_unk0x120 = p_time * 3.0f + m_unk0x120;
		anim->SetManualBlend(m_unk0x120);
		if (m_unk0x120 > 1.0f) {
			anim->InitAnimIDIntoSlot(m_unk0x118, 1);
			anim->InitAnimIDIntoSlot(m_unk0x110, 2);
			anim->InitAnimIDIntoSlot(m_unk0x114, 3);
			anim->SetManualParameters(1, g_unk0x531b30, 0.0f, 0);
			anim->SetManualParameters(2, g_unk0x531b30, 0.0f, 0);
			anim->SetManualParameters(3, g_unk0x531b30, 0.0f, 0);
			anim->SetManualBlend(1.0f);
			m_unk0x11c = 3;
			m_unk0x120 = 0.0f;
			m_unk0x64->m_unk0x9c = m_unk0x5c->m_unk0x60 + 1;
		}
		break;
	}

	PositionFigHead();
	MakeTheMiniFigLookSomewhereInteresting();
}

// FUNCTION: LEGORACERS2 0x450c10
void cLegoMiniFig::ModeInitNoAnimation()
{
	m_state = 5;
	FUN_004b9830((cCollisionObject*) m_unk0x64->m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x450c30
void cLegoMiniFig::ModeInitStanding()
{
	m_state = 6;
	cAnimMaster* anim = m_unk0x64->m_unk0x1e4;
	anim->m_mode = 1;
	anim->InitAnimIntoSlot("IDLE_LOOP", 0);
	anim->InitAnimIntoSlot("IDLE_LOOP", 1);
	anim->InitAnimIntoSlot("IDLE_LOOP", 2);
	anim->SetManualParameters(0, 1.0f, 0.0f, 0);
	anim->SetManualParameters(1, 1.0f, 1.0f, 0);
	anim->SetManualBlend(1.0f);
	FUN_004b9850((int) m_unk0x64->m_unk0x08);
	cUnk0x54* body = m_unk0x64->FUN_inline_Body();
	int ok = 1;
	if (!body->VTable0x00(0)) {
		ok = 0;
	}

	body->m_unk0x0cBits.m_bit0 = ok;
	m_unk0x64->FUN_inline_Flags()->FUN_inline_SetBit2();
	m_unk0x64->SetForwardDirFromQuat(&m_unk0xc8);
}

// FUNCTION: LEGORACERS2 0x450d10
void cLegoMiniFig::ModeStanding(float p_time)
{
	PositionFigHead();
	if (g_unk0x554450 == 6) {
		cMiniFigTable* manager = FUN_inline_MiniFigTable();
		int value = FUN_inline_MiniFigGame()->m_unk0xf8;
		if (manager->m_unk0x0c == 0 && m_unk0x5c == 0) {
			if (value == 1 || value == 2) {
				m_unk0x64->MoveWalkerSkeleton(1.0f, 1);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x450d60
void cLegoMiniFig::MakeTheMiniFigLookSomewhereInteresting()
{
	m_unk0x64->HeadOverride(0);
	if (g_unk0x554450 == 3) {
		Vector v;
		if (g_unk0x55447c->GetTargetPos(&v)) {
			FUN_inline_SetHeadTarget(m_unk0x64, v);
			m_unk0x64->HeadOverride(1);
		}
	}
	else if (g_unk0x554450 == 4) {
		sCarLink* link = m_unk0x5c->m_unk0x120;
		if (link) {
			int index = link->m_unk0x14;
			cMiniFigTracks* tracks = FUN_inline_MiniFigTracks();
			if (!index) {
				index = tracks->m_unk0x64->m_unk0x134;
			}

			Vector* p = &tracks->m_unk0x64->m_unk0x68[index]->m_unk0x168;
			Vector v = *p;
			m_unk0x64->HeadOverride(1);
			FUN_inline_SetHeadTarget(m_unk0x64, v);
		}
	}
}

// FUNCTION: LEGORACERS2 0x450e40
int cLegoMiniFig::VTable0x44(int p_a, int p_b)
{
	m_unk0x5c->ProcessNormalRacerCamera(p_a, p_b, 6.0f, 1.0f);
	return 1;
}

// FUNCTION: LEGORACERS2 0x450e70
void cLegoMiniFig::SetupLegodudeFootsteps()
{
	sSkelFootsteps* steps = &m_unk0x64->m_footsteps;
	steps->m_on = 1;
	cPS2SoundInterface* sound = FUN_004af2f0(1);
	String24* owner = &m_unk0x64->m_name;
	static sSoundDesc Step1("MFStep1", "game data\\sounds\\footstep\\grass04.vag", *owner);
	static sSoundDesc Step2("MFStep2", "game data\\sounds\\footstep\\grass05.vag", *owner);
	sound->VTable0x34(&Step1, m_unk0x64, 0);
	sound->VTable0x34(&Step2, m_unk0x64, 0);
	steps->m_voices[0] = sound->VTable0x44(m_unk0x64, &String24("MFStep1"));
	steps->m_voices[1] = sound->VTable0x44(m_unk0x64, &String24("MFStep2"));
	steps->m_voices[0]->VTable0x18(0.5f, 0.5f);
	steps->m_voices[0]->VTable0x1c(1.0f);
	steps->m_voices[0]->VTable0x08(0x80);
	steps->m_voices[0]->VTable0x38();
	steps->m_voices[1]->VTable0x18(0.5f, 0.5f);
	steps->m_voices[1]->VTable0x1c(1.0f);
	steps->m_voices[1]->VTable0x08(0x80);
	steps->m_voices[1]->VTable0x38();
	steps->m_numVoices = 2;
	steps->m_numSteps = 2;
	steps->m_steps[0].m_unk0x00 = 6.0f;
	steps->m_steps[0].m_unk0x04 = 0;
	steps->m_steps[0].m_unk0x08 = 0;
	steps->m_steps[1].m_unk0x00 = 16.0f;
	steps->m_steps[1].m_unk0x04 = 0;
	steps->m_steps[1].m_unk0x08 = 1;
}

// FUNCTION: LEGORACERS2 0x451210
void cLegoMiniFig::ShutdownFootsteps()
{
	cUnk0x4af2f0* sound = FUN_004af2f0(1);
	sSkelFootsteps* steps = &m_unk0x64->m_footsteps;
	sound->VTable0x3c(steps->m_voices[1]);
	sound->VTable0x3c(steps->m_voices[0]);
}

// FUNCTION: LEGORACERS2 0x451250
void cLegoMiniFig::FUN_00451250(const sUnk0x08* p_a)
{
	m_unk0x180 = *p_a;
}

// FUNCTION: LEGORACERS2 0x451270
void cLegoMiniFig::FUN_00451270(int p_a)
{
	m_unk0x188 = p_a;
}

// FUNCTION: LEGORACERS2 0x451280
void cLegoMiniFig::FUN_00451280()
{
	m_unk0x180.m_unk0x00 = -1;
}

// FUNCTION: LEGORACERS2 0x451290
void cLegoMiniFig::FUN_00451290()
{
	m_unk0x188 = -1;
}

struct sShCol {
	float m_r;
	float m_g;
	float m_b;
	float m_a;
	sShCol()
	{
		m_r = 0.0f;
		m_g = 0.0f;
		m_b = 0.0f;
		m_a = 0.0f;
	}
};

struct sShMat {
	sShCol m_diffuse;
	sShCol m_ambient;
	sShCol m_specular;
	sShCol m_emissive;
	float m_power;
	float m_unk0x44;
	int m_unk0x48;
	char m_name[8];
	void* m_cb;
	sShMat()
	{
		m_power = 0.0f;
		m_unk0x44 = 0.0f;
		m_unk0x48 = 0;
		m_name[0] = 0;
		m_cb = 0;
	}
	void FUN_004c04e0(const char* p_name) { ((sAIShieldName*) this)->FUN_004c04e0(p_name); }
};

// A colour value of the shield material, built as a temporary and copied as one block.
struct sShColour : public sMaterialColourValue {
	sShColour(float p_r, float p_g, float p_b, float p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
};

// FUNCTION: LEGORACERS2 0x4512a0
void cLegoMiniFig::InitialiseShield()
{
	sMaterialInfo desc;
	desc.m_diffuse = sShColour(0.0f, 0.0f, 0.0f, 0.0f);
	desc.m_emissive = sShColour(1.0f, 1.0f, 1.0f, 1.0f);
	desc.m_ambient = sShColour(0.0f, 0.0f, 0.0f, 0.0f);
	desc.m_specular = sShColour(0.0f, 0.0f, 0.0f, 0.0f);
	desc.m_power = 0.0f;
	desc.m_unk0x44 = 0.5f;
	desc.m_unk0x48 = 1;
	desc.FUN_004c04e0("SHIELD");
	m_unk0x17c = g_renderer->FUN_004c0770(&desc, 1);
	m_unk0x178 = g_renderer->LoadTexture("game data\\common\\textures\\shield\\shield.tga", 1, -1, 1, 1);
	m_unk0x170 = 0.0f;
	m_unk0x174 = 0.0f;
	g_unk0x5543f8.AddToShieldAnimator(m_unk0x68->m_unk0x48, 0);
	g_unk0x5543f8.AddToShieldAnimator(m_unk0x64->m_unk0x48, 0);
}

// FUNCTION: LEGORACERS2 0x4513f0
void cLegoMiniFig::ShutdownShield()
{
	g_unk0x5543f8.RemoveFromShieldAnimator(m_unk0x64->m_unk0x48);
	g_unk0x5543f8.RemoveFromShieldAnimator(m_unk0x68->m_unk0x48);
	g_renderer->UnloadTexture(m_unk0x178, 1);
	g_renderer->UnloadMaterial(m_unk0x17c);
}

// FUNCTION: LEGORACERS2 0x451440
void cLegoMiniFig::UpdateShield()
{
	if (m_unk0x170 > 0.0f) {
		if (g_unk0x572f94 != 1) {
			float t;
			if (m_unk0x174 - 0.2f < m_unk0x170) {
				t = 1.0f - (m_unk0x174 - m_unk0x170) * 5.0f;
			}
			else {
				float h = m_unk0x174 - 2.0f;
				if (h < m_unk0x170) {
					t = 0.0f;
				}
				else {
					t = (h - m_unk0x170) / h;
				}
			}

			g_unk0x5543f8.SetShieldAnimator(m_unk0x68->m_unk0x48, t);
			g_unk0x5543f8.SetShieldAnimator(m_unk0x64->m_unk0x48, t);
			m_unk0x170 = m_unk0x170 - g_unk0x579128 * 0.033333335f;
			if (m_unk0x170 >= 0.0f) {
				return;
			}

			m_unk0x170 = 0.0f;
		}

		FUN_00451280();
		FUN_00451290();
	}
}

struct sMiniFigAnimId {
	int m_unk0x00;
	short m_unk0x04;
	char m_unk0x06;
	char m_unk0x07;
};

// FUNCTION: LEGORACERS2 0x451540
void cLegoMiniFig::FUN_00451540(float p_a)
{
	if (g_unk0x572f94 != 1 && m_unk0x170 <= 0.0f) {
		sMiniFigAnimId id;
		id.m_unk0x00 = 1;
		id.m_unk0x04 = (short) m_unk0x178;
		id.m_unk0x06 = 0;
		id.m_unk0x07 = 0;
		FUN_00451250((const sUnk0x08*) &id);
		FUN_00451270(m_unk0x17c);
		UpdateShield();
		m_unk0x170 = p_a;
		m_unk0x174 = p_a;
	}
}

// SYNTHETIC: LEGORACERS2 0x451600
// cUnk0x54::`scalar deleting destructor'

// The default cUnk0x54. The original has the initialiser 0x4515c0 (call 0x4515d0, then atexit
// through 0x451620 with 0x451630 as the destructor); our build inlines the constructor, so those
// four are not matched.
// GLOBAL: LEGORACERS2 0x56f638
cUnk0x54 g_unk0x56f638;

// GLOBAL: LEGORACERS2 0x5430f8
cUnk0x5430f8* g_unk0x5430f8 = (cUnk0x5430f8*) &g_unk0x56f638;

// FUNCTION: LEGORACERS2 0x451640
void cLegoSkeleton::VTable0x10(int p_contact_arg)
{
	sMiniFigContact* contact = (sMiniFigContact*) p_contact_arg;
	if (g_unk0x572f94 == 0) {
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
		cMobileBody* mine = contact->m_unk0x28;
		cMobileBody* other = contact->m_unk0x2c;
		if (other == (cMobileBody*) cObject::m_unk0x54) {
			mine = other;
			other = contact->m_unk0x28;
		}

		Vector point = contact->m_unk0x00;
		Vector* pos = mine->GetPos();
		point.m_x = point.m_x + pos->m_x;
		point.m_y = point.m_y + pos->m_y;
		point.m_z = point.m_z + pos->m_z;
		((cMobileBodySurfaceView*) other)->VTable0x0c((int) &params, (int) &point, 0x3f800000);
		Vector* normal = &contact->m_unk0x30;
		g_unk0x5430f8->FUN_004403f0(&point, ((cUnk0x4403a0*) normal)->FUN_004403a0(), sMiniFigColour(params.m_colour), params.m_unk0x08);
		if (m_unk0x39c) {
			if (other->VTable0x00(0)
				&& normal->m_z * contact->m_unk0x0c.m_z + normal->m_y * contact->m_unk0x0c.m_y + contact->m_unk0x0c.m_x * normal->m_x
					< -10.0f) {
				m_unk0x39c->FUN_00451540(5.0f);
			}

			if (contact->m_unk0x00.m_y < g_unk0x531c8c) {
				Vector v = *contact->m_unk0x28->GetPos();
				cLegoMiniFig* owner = m_unk0x39c;
				v.m_x += contact->m_unk0x00.m_x;
				v.m_y += contact->m_unk0x00.m_y;
				v.m_z += contact->m_unk0x00.m_z;
				owner->m_unk0x18c = v;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x451800
void cLegoSkeleton::FUN_00451800(float p_speed)
{
	if (m_unk0x39c) {
		cMiniFigCar* car = m_unk0x39c->m_unk0x5c;
		if (car && car->m_unk0x68 == 1) {
			cController* record = gpControlInterface->GetController(car, 0, 0, 1);
			if (record) {
				cMiniFigDevice* device = (cMiniFigDevice*) record->GetRealDevice();
				if (device && device->VTable0x24()) {
					device->VTable0x2c(0.5f);
					device->VTable0x30(0);
					cMiniFigCar* owner = m_unk0x39c->m_unk0x5c;
					cMiniFigDevice* effect = owner->m_unk0x1f0;
					if (effect) {
						if (owner->m_unk0x194 <= 0.0f) {
							effect->VTable0x54();
							owner->m_unk0x1ec = 0;
							return;
						}

						if (!owner->m_unk0x1ec) {
							effect->VTable0x38(100.0f, 0.5f);
							owner->m_unk0x1ec = 1;
						}
					}
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4518d0
int cLegoSkeleton::VTable0x20()
{
	if (!m_unk0x300) {
		cMiniFigCar* car = m_unk0x39c->m_unk0x5c;
		if (car && m_unk0x39c->m_state == 2) {
			car->m_unk0xf4 = 0;
			car->m_unk0xe8 = 1.0f;
			car->m_unk0xe4 = 1.0f;
			car = m_unk0x39c->m_unk0x5c;
			if (car) {
				Vector* velocity = &car->m_unk0x1e8->m_unk0x118;
				float speed = (float) sqrt(velocity->FUN_inline_LengthSq());
				FUN_00451800(speed * g_unk0x531b1c);
			}
		}
	}

	return cWalkerSkeleton::VTable0x20();
}

// FUNCTION: LEGORACERS2 0x451960
void cLegoSkeleton::VTable0x3c(const String24* p_name, void* p_value_arg)
{
	int* p_value = (int*) p_value_arg;
	if (p_name->FUN_inline_Equals(&g_pitSurfaceContact)) {
		m_unk0x39c->m_unk0x5c->VTable0x68(*p_value);
	}
	else if (p_name->FUN_inline_Equals(&g_hitAPickup)) {
	}
	else if (p_name->FUN_inline_Equals(&LRMSG_HitRacer)) {
		cMiniFigCar* car = m_unk0x39c->m_unk0x5c;
		if (car) {
			car->VTable0x3c(&LRMSG_HitRacer, p_value);
		}
	}
	else if (p_name->FUN_inline_Equals(&g_hitAGoldenBrick)) {
		m_unk0x39c->m_unk0x5c->VTable0x3c(&g_hitAGoldenBrick, p_value);
	}
	else if (p_name->FUN_inline_Equals(&g_hitABonusVortex)) {
		m_unk0x39c->m_unk0x5c->VTable0x3c(&g_hitABonusVortex, p_value);
	}
}
