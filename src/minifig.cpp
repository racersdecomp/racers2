#include "speedconv.h"
#include "gamestatics.h"
#include "startlights.h"
#include "minifig.h"
#include "descinit.h"
#include "camerarig.h"


#include "flare.h"
#include "rageflame.h"
#include "maths.h"

#include <math.h>

// ci-ui merge: views of other units forward inline to the real classes.
#include "carbuilderscreen.h"
#include "objflags.h"
#include "unk554470.h"
#include "cutscene.h"
#include "surfacemanager.h"
#include "eventnames.h"
#include "chardb.h"
#include "mathmacros.h"
#include "random.h"
#include "unk679e34.h"
#include "gameflow.h"
#include "soundmanager.h"
#include "gamemanager.h"


// Static initialisers: 0x44e330 (2 pi, maths.h), 0x44e350 / 0x44e370 / 0x44e3a0 (gamestatics.h),
// 0x44e3d0 and 0x44e400 below, 0x44e4c0 / 0x44e6b0 / 0x44e850 / 0x44ea40 (model description
// statics, not reproduced), 0x4515c0 (the default cAtomPhysics at 0x56f638).

// GLOBAL: LEGORACERS2 0x531b30
const float cLegoMiniFig::m_FigRunSpeedDefault = 1.25f;

// GLOBAL: LEGORACERS2 0x531b34
const float cLegoMiniFig::m_FigRunSpeedHigh = 3.0f;

// GLOBAL: LEGORACERS2 0x531b38
const float cLegoMiniFig::m_FigRunSpeedHighest = 4.0f;

// GLOBAL: LEGORACERS2 0x531b3c
const float g_unk0x531b3c = 1.75f;

inline void FUN_inline_InitHead(sMiniFigDesc* p_desc, const String24& p_name, const String24& p_parent)
{
	p_desc->m_flags = 2;
	p_desc->m_name = FUN_inline_NameData(p_name);
	p_desc->m_parentName = FUN_inline_NameData(p_parent);
}

// FUNCTION: LEGORACERS2 0x44e420
sMiniFigDesc::sMiniFigDesc(cLegoRacer* p_a, int p_b, int p_c, int p_d, int p_e, const String24& p_name)
{
	FUN_inline_InitHead(this, String24("NoName"), String24(g_unk0x553888));
	m_unk0x34 = (int) p_a;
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
	sInitGeneralMobile(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)),
		sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
			0.5f, 0.2f, 0), 100.0f, MatDiag(0.01f, 0.01f, 0.01f)),
		sDescFileName("game data\\characters\\bodies\\models\\minifig body.md2"), 1),
	sDescFileName("game data\\characters\\bodies\\models\\minifig body.bsb"),
	sDescFileName("game data\\characters\\bodies\\models\\minifig body.skn"));

// GLOBAL: LEGORACERS2 0x56f530
sInitGeneralMobile g_unk0x56f530 = sInitGeneralMobile(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("MiniFigHead"), &String24(g_unk0x553888)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sDescFileName("game data\\characters\\heads\\models\\alexis.md2"), 1, 0, 0);

// GLOBAL: LEGORACERS2 0x56ed10
sBodyDescInit g_unk0x56ed10 = sBodyDescInit(
	sInitGeneralMobile(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)),
		sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
			0.5f, 0.2f, 0), 100.0f, MatDiag(0.01f, 0.01f, 0.01f)),
		sDescFileName("game data\\aliens\\alien bodies\\models\\alien body.md2"), 1),
	sDescFileName("game data\\aliens\\alien bodies\\models\\alien body.bsb"),
	sDescFileName("game data\\aliens\\alien bodies\\models\\alien body.skn"));

// GLOBAL: LEGORACERS2 0x56f218
sBodyDescInit g_unk0x56f218 = sBodyDescInit(
	sInitGeneralMobile(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)),
		sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
			0.5f, 0.2f, 0), 100.0f, MatDiag(0.01f, 0.01f, 0.01f)),
		sDescFileName("game data\\ramas\\rama bodies\\models\\rama body.md2"), 1),
	sDescFileName("game data\\ramas\\rama bodies\\models\\rama body.bsb"),
	sDescFileName("game data\\ramas\\rama bodies\\models\\rama body.skn"));

// FUNCTION: LEGORACERS2 0x44ec20
cLegoSkeleton::cLegoSkeleton(sSkeletonDesc* p_desc) : cWalkerSkeleton(*p_desc), m_unk0x39c(0)
{
}

// FUNCTION: LEGORACERS2 0x44ec50
void cLegoMiniFig::InitialiseObject()
{
	cBodypartManager* db = gTheGameManager.m_pBodypartManager;
	int created = 0;
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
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
		m_unk0x64->m_flags.NoAutoDelete = 1;
		sFileName model = *db->GetHeadModelName(m_unk0x84, m_unk0x80);
		g_unk0x56f530.m_model = model;
		m_unk0x68 = (cLegoSkeleton*) new cUnk0x5308d0(8, (sGeneralMobileDesc*) &g_unk0x56f530);
		m_unk0x68->m_flags.NoAutoDelete = 1;
		m_unk0x64->FUN_004c2770(70.0f);
		m_unk0xd8 = -1;
		m_unk0xdc = -1;
		m_unk0xe0 = -1;
		switch (m_unk0x80) {
		case 1:
			m_unk0xd8 = gpRenderer->LoadTexture("game data\\Aliens\\alien bodies\\textures\\default body.tga", 0, -1, 1, 1);
			break;
		case 2:
			m_unk0xd8 = gpRenderer->LoadTexture("game data\\ramas\\rama bodies\\textures\\default body.tga", 0, -1, 1, 1);
			break;
		default:
			m_unk0xd8 = gpRenderer->LoadTexture("game data\\characters\\bodies\\textures\\default grey torso.tga", 0, -1, 1, 1);
			m_unk0xdc = gpRenderer->LoadTexture("game data\\characters\\heads\\textures\\null face.tga", 0, -1, 1, 1);
			m_unk0xe0 = gpRenderer->LoadTexture("game data\\characters\\bodies\\textures\\default grey legs.tga", 0, -1, 1, 1);
		}

		db->CacheTorso(m_unk0x88, m_unk0x80, 1);
		if (m_unk0x80 == 0) {
			db->CacheLegs(m_unk0x8c, 1);
			db->CacheFace(m_unk0x90, 0, 1);
		}

		SetupLegodudeFootsteps();
	}

	cObject::InitialiseObject();
	cObjectControl& flags = m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags.FUN_inline_SetMask(0xffe0dfff, 0xc000);
	m_unk0x94 = 0;
	m_unk0x6c = 0;
	m_unk0x64->InitialiseObject();
	if (created == 1) {
		cModel* model = m_unk0x64->m_pRenderObject->m_pModel;
		m_unk0x64->m_pRenderObject->SetShadowable(1, "game data\\common\\effects\\shadow\\mini_shadow.tga", 0);
		model->m_shadow->SetDimensions(*model->m_bounds, 1.75f, 3.5f);
		InitialiseShield();
	}

	m_unk0x170 = 0;
	ResetForcedTexture();
	ResetForcedMaterial();
	m_unk0x64->FUN_inline_Flags()->FUN_inline_SetBody();
	m_unk0x64->m_unk0x39c = this;
	m_unk0x64->FUN_inline_Body()->SetPos(m_unk0xbc);
	m_unk0x64->FUN_inline_Body()->SetRot(m_unk0xc8);
	m_unk0x64->InitialiseWalkingValues(m_unk0x5c, 0);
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
		m_unk0x64->m_physicsGroup = m_unk0x5c->m_unk0x60;
	}

	m_unk0x60 = 0;
	ChangeMiniFigMode(m_state);
	m_unk0x18c = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
}

// FUNCTION: LEGORACERS2 0x44f0d0
void cLegoMiniFig::ShutDownObject()
{
	if (m_unk0x6c) {
		m_unk0x68->m_pRenderObject->m_pModel = m_unk0x6c;
	}

	m_unk0x68->ShutDownObject();
	ShutdownShield();
	m_unk0x64->m_pRenderObject->SetShadowable(0, 0, 1);
	m_unk0x64->ShutDownObject();
	cObject::ShutDownObject();
	ShutdownFootsteps();
	if (m_unk0x80 <= 0 || m_unk0x80 > 2) {
		gpRenderer->UnloadTexture(m_unk0xe0, 1);
		gpRenderer->UnloadTexture(m_unk0xdc, 1);
	}

	gpRenderer->UnloadTexture(m_unk0xd8, 1);
	cBodypartManager* db = gTheGameManager.m_pBodypartManager;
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
	p_part->m_pRenderCam = p_camera;
	p_part->m_renderInAllCameras = 0;
}

// FUNCTION: LEGORACERS2 0x44f250
int cLegoMiniFig::UpdateObject(float p_time)
{
	float speed = 0.0f;
	int shadowFlag = 1;
	int camera = 0;
	int active = shadowFlag;
	if (m_unk0x5c) {
		if (cEventList::m_bAnyScriptActive == 0) {
			speed = m_unk0x5c->FUN_inline_GetUnk0x70();
		}

		int mode = m_unk0x5c->m_unk0xdc;
		camera = m_unk0x5c->m_unk0x84;
		active = m_unk0x5c->m_unk0x80;
		if (mode == 1) {
			shadowFlag = 0;
		}
	}

	m_unk0x64->m_pRenderObject->m_pModel->m_shadow->m_visible = shadowFlag;
	m_unk0x68->m_fadeValue = speed;
	m_unk0x64->m_fadeValue = speed;
	cRenderObject* model = m_unk0x68->m_pRenderObject;
	model->m_materialIndex = (short) m_unk0x188;
	model->FUN_0043ff70();
	m_unk0x68->m_pRenderObject->SetForcedTexture(m_unk0x180);
	m_unk0x68->m_pRenderObject->m_flags |= 0x20;
	cRenderObject* instance = m_unk0x64->m_pRenderObject;
	int id = (short) m_unk0x188;
	instance->m_materialIndex = id;
	if (id == -1 && instance->m_textureBlend.m_effect == -1) {
		instance->m_flags &= ~0x10;
	}
	else {
		instance->m_flags |= 0x10;
	}

	m_unk0x64->m_pRenderObject->SetForcedTexture(m_unk0x180);
	m_unk0x64->m_pRenderObject->m_flags |= 0x20;
	UpdateShield();
	if (active != 0) {
		m_unk0x68->m_renderInAllCameras = 1;
		m_unk0x64->m_renderInAllCameras = 1;
	}
	else {
		FUN_inline_SetCamera(m_unk0x68, (cCamera*) camera);
		FUN_inline_SetCamera(m_unk0x64, (cCamera*) camera);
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
		ModeNoAnimation(p_time);
		return 1;
	}
}


// FUNCTION: LEGORACERS2 0x44f450
cLegoMiniFig::cLegoMiniFig(sMiniFigDesc& p_desc)
	: cObject(10, (sObjectDesc*) &p_desc, 0), m_state(p_desc.m_unk0x38), m_unk0x5c((cLegoRacer*) p_desc.m_unk0x34),
	  m_unk0x70(p_desc.m_unk0x3c), m_unk0x74(p_desc.m_unk0x40), m_unk0x78(p_desc.m_unk0x44),
	  m_unk0x7c(p_desc.m_unk0x48), m_unk0xa4(p_desc.m_unk0x4c)
{
}

// SYNTHETIC: LEGORACERS2 0x44f540
// cLegoMiniFig::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x44f560
cLegoMiniFig::~cLegoMiniFig()
{
}

// FUNCTION: LEGORACERS2 0x44f570
void cLegoMiniFig::PickHead(int p_head)
{
	cBodypartManager* db = gTheGameManager.m_pBodypartManager;
	if (!m_unk0x6c) {
		m_unk0x6c = m_unk0x68->m_pRenderObject->m_pModel;
	}

	m_unk0x68->m_pRenderObject->m_pModel->ReplaceTexture(m_unk0xa0, m_unk0xdc);
	m_unk0x68->m_pRenderObject->m_pModel = (cModel*) db->GetHeadModel(p_head);
	m_unk0xa0 = m_unk0xdc;
}

// FUNCTION: LEGORACERS2 0x44f5d0
void cLegoMiniFig::PickTorso(int p_torso, int p_variant)
{
	cBodypartManager* db = gTheGameManager.m_pBodypartManager;
	int texture = db->GetTorsoTextureID(p_torso, p_variant);
	cModel* model = m_unk0x64->m_pRenderObject->m_pModel;
	model->ReplaceTexture(m_unk0x98, texture);
	m_unk0x98 = texture;
}

// FUNCTION: LEGORACERS2 0x44f610
void cLegoMiniFig::PickLegs(int p_legs)
{
	int texture = gTheGameManager.m_pBodypartManager->GetLegTextureID(p_legs);
	m_unk0x64->m_pRenderObject->m_pModel->ReplaceTexture(m_unk0x9c, texture);
	m_unk0x9c = texture;
}

// FUNCTION: LEGORACERS2 0x44f650
void cLegoMiniFig::PickExpression(int p_expression)
{
	cBodypartManager* db = gTheGameManager.m_pBodypartManager;
	int texture = db->GetFaceTextureID(m_unk0x90, p_expression);
	cModel* model = m_unk0x68->m_pRenderObject->m_pModel;
	model->ReplaceTexture(m_unk0xa0, texture);
	m_unk0xa0 = texture;
}

// FUNCTION: LEGORACERS2 0x44f690
void cLegoMiniFig::PickFace(int p_face)
{
	int texture = gTheGameManager.m_pBodypartManager->GetFaceTextureID(p_face, 0);
	m_unk0x68->m_pRenderObject->m_pModel->ReplaceTexture(m_unk0xa0, texture);
	m_unk0xa0 = texture;
	m_unk0x90 = p_face;
}

// FUNCTION: LEGORACERS2 0x44f6e0
void cLegoMiniFig::ChangeMiniFigMode(int p_state)
{
	if (p_state == 5) {
		m_unk0x64->SetSkeletonDisplayOff(1);
		m_unk0x68->m_flags.FUN_inline_SetFlagNotify(8);

		cAtomPhysics* body = m_unk0x64->FUN_inline_Body();
		body->m_unk0x0cBits.m_bit0 = 0;
	}
	else {
		m_unk0x64->SetSkeletonDisplayOff(0);
		m_unk0x68->m_flags.FUN_inline_ClearFlagNotify(8);

		cAtomPhysics* body = m_unk0x64->FUN_inline_Body();
		body->m_unk0x0cBits.m_bit0 = 0;
	}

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
void cLegoMiniFig::ForceMinifigPosition(const Vector& p_pos)
{
	Vector pos = p_pos;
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
void cLegoMiniFig::DoSeatPositionThing(Vector* p_pos)
{
	Quaternion rot = *m_unk0x5c->GetOrientation();
	sUnk0x53e3c0Entry* entry = &FUN_inline_MiniFigTable()->m_entries[m_unk0x5c->m_unk0x58];
	Vector pos = entry->m_unk0x00;
	Vector off;
	off.FUN_inline_Set(0.0f, 0.2f, -0.1f);
	pos += off;
	Matrix matrix;
	matrix = rot;
	pos *= matrix;
	if (!p_pos) {
		p_pos = m_unk0x5c->GetPosition();
	}

	pos += *p_pos;
	m_unk0x64->FUN_inline_Body()->SetPos(pos);
	m_unk0x64->FUN_inline_Body()->SetRot(rot);
}

// FUNCTION: LEGORACERS2 0x44f920
void cLegoMiniFig::PositionFigHead()
{
	Vector pos;
	Quaternion rot;
	m_unk0x64->GetHeadPosAndOrient(pos, rot);
	m_unk0x68->FUN_inline_Body()->SetPos(pos);
	m_unk0x68->FUN_inline_Body()->SetRot(rot);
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
	m_unk0x64->m_physicsGroup = m_unk0x5c->m_unk0x60;
	FUN_004b9830((cCollisionObject*) m_unk0x64->GetCollisionObject());
}

// FUNCTION: LEGORACERS2 0x44fac0
void cLegoMiniFig::ModeDriving(float p_time)
{
	DoSeatPositionThing(0);
	PositionFigHead();
	MakeTheMiniFigLookSomewhereInteresting();
	unsigned int input = *(unsigned int*) m_unk0x5c->GetControlData(0);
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

	float blend = m_unk0xe4;
	if (blend < 0.0f) {
		blend = -blend;
	}

	anim->SetAnimBlend(1.0f - blend, 0);
	anim->SetAnimBlend(blend, 1);
	blend = m_unk0xe8;
	if (blend < 0.0f) {
		blend = -blend;
	}

	if (blend > 0.0f) {
		float weight0 = anim->GetAnimBlend(0);
		float rest = 1.0f - blend;
		float weight1 = anim->GetAnimBlend(1) * rest;
		anim->SetAnimBlend(rest * weight0, 0);
		anim->SetAnimBlend(weight1, 1);
	}

	anim->SetAnimBlend(blend, 2);
}

// FUNCTION: LEGORACERS2 0x44fe60
void cLegoMiniFig::TellMiniFigAboutCarHit(Vector* p_vec)
{
	Vector dir = *p_vec;
	if (dir.m_z > 0.0f) {
		m_unk0x108 = 0.2f;
		m_unk0x10c = 0.2f;
	}
	else {
		m_unk0x108 = -0.2f;
		m_unk0x10c = 0.2f;
	}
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
	m_unk0x64->FUN_inline_Body()->SetPos(Vector(0.0f, 0.0f, 0.0f));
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
	float lookY = cRandom::GetRandomWrapper()->FUN_inline_RandNext();
	float lookX = cRandom::GetRandomWrapper()->FUN_inline_RandNext();

	Vector target;
	target.m_x = (lookX - 1.0f) * 0.5f - 0.25f;
	target.m_y = (lookY - 1.0f) * 0.3f - 0.25f;
	target.m_z = 1.0f;
	m_unk0x64->FUN_inline_SetHeadTarget(target);
	cCollisionObject* collision = (cCollisionObject*) m_unk0x64->GetCollisionObject();
	FUN_004b9830(collision);
}

// FUNCTION: LEGORACERS2 0x450070
void cLegoMiniFig::ModeBuilder(float p_time)
{
	cAnimMaster* anim = m_unk0x64->m_unk0x1e4;
	m_unk0x138 = p_time + m_unk0x138;
	if (m_unk0x138 <= MF_BuilderAnimTime) {
		float blend = m_unk0x138 * MF_BuilderAnimBlend;
		float weight;
		if (m_unk0x144 == 1) {
			weight = blend;
		}
		else {
			weight = 1.0f - blend;
		}
		anim->SetManualBlend(weight);
	}
	else if (m_unk0x138 < m_unk0x13c) {
		char* name = m_unk0x140;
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
		m_unk0x150 = 0;
		m_unk0x14c = m_unk0x14c == 0;
		PickExpression(m_unk0x14c);
		float delay;
		if (m_unk0x14c == 1) {
			delay = (cRandom::GetRandomWrapper()->m_float1.FUN_inline_NextL() - 1.0f) * 0.5f + 0.25f;
		}
		else {
			delay = cRandom::GetRandomWrapper()->m_float1.FUN_inline_NextL() - 1.0f;
			delay = delay + delay + 1.0f;
		}

		m_unk0x154 = delay;
	}

	m_unk0x164 = p_time + m_unk0x164;
	if (m_unk0x164 > m_unk0x168) {
		m_unk0x164 = 0;
		float lookY = cRandom::GetRandomWrapper()->m_float1.FUN_inline_NextL();
		float lookX = cRandom::GetRandomWrapper()->m_float1.FUN_inline_NextL();
		Vector target;
		target.m_x = (lookX - 1.0f) * 0.5f - 0.25f;
		target.m_y = (lookY - 1.0f) * 0.3f - 0.25f;
		target.m_z = 1.0f;
		m_unk0x64->FUN_inline_SetHeadTarget(target);
		m_unk0x168 = (cRandom::GetRandomWrapper()->m_float1.FUN_inline_NextL() - 1.0f) * 1.5f + 0.5f;
	}

	PositionFigHead();
}

// FUNCTION: LEGORACERS2 0x450300
void cLegoMiniFig::SetNextBuilderAnim(char* p_name, float p_speed, int p_headMode)
{
	if (m_unk0x138 <= MF_BuilderAnimTime) {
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
	m_unk0x13c = anim->m_tracks[m_unk0x144]->m_entry->m_unk0x144 / p_speed - MF_BuilderAnimTime;
	anim->SetManualSpeed(m_unk0x144, p_speed);
	m_unk0x144 = m_unk0x144 == 0;
	if (p_headMode != m_unk0x16c) {
		m_unk0x64->HeadOverride(p_headMode);
		m_unk0x16c = p_headMode;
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
	m_unk0x64->FUN_inline_Body()->SetPos(pos);
	PositionFigHead();
	FUN_004b9830((cCollisionObject*) m_unk0x64->GetCollisionObject());
}

// GLOBAL: LEGORACERS2 0x531c8c
const float g_unk0x531c8c = -0.4f;

// FUNCTION: LEGORACERS2 0x4504a0
void cLegoMiniFig::ModeCarBuilder(float p_time)
{
	Vector driverPos;
	FUN_inline_Unk554470()->m_pCarBuilder->GetDriverPos(driverPos);
	driverPos += Vector(0.0f, 0.16f, 0.0f);
	driverPos.m_z -= 0.1f;
	m_unk0x64->FUN_inline_Body()->SetPos(driverPos);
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
	Vector pos = *m_unk0x5c->GetPosition();
	pos.m_y += 1.0f;
	m_unk0x64->FUN_inline_Body()->SetPos(pos);
	Quaternion rot = *m_unk0x5c->GetOrientation();
	Matrix matrix;
	matrix = rot;
	Vector dir;
	dir.FUN_inline_Set(matrix.m_m[0][2], 0.0f, matrix.m_m[2][2]);
	if (dir.m_x == 0.0f && dir.m_z == 0.0f) {
		dir.m_z = 1.0f;
	}

	dir.Normalise();
	m_unk0x64->m_unk0x2b8 = dir;
	m_unk0x64->m_skeletonDisplayOff |= 0x60000;
	Vector up;
	up.m_x = 0.0f;
	up.m_y = 20000.0f;
	up.m_z = 0.0f;
	m_unk0x64->SetExternalForce(up);
	m_unk0x64->GetVel() = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_unk0x64->m_p = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	FUN_004b9850(m_unk0x64->GetCollisionObject());
}

// FUNCTION: LEGORACERS2 0x450720
void cLegoMiniFig::ModeOnFoot(float p_time)
{
	float steer = 0.0f;
	unsigned int input = *(unsigned int*) m_unk0x5c->GetControlData(0);
	cAnimMaster* anim = m_unk0x64->m_unk0x1e4;
	switch (m_unk0x11c) {
	default:
		if (m_unk0x64->m_unk0x2a8 & 4) {
			m_unk0x11c = 2;
			m_unk0x124 = 0.0f;
			m_unk0x120 = 0.0f;
			m_unk0x12c = cLegoMiniFig::m_FigRunSpeedDefault;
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
				if (m_unk0x12c > cLegoMiniFig::m_FigRunSpeedHigh) {
					m_unk0x12c = cLegoMiniFig::m_FigRunSpeedHigh;
				}
			}
			else if (m_unk0x12c > cLegoMiniFig::m_FigRunSpeedHighest) {
				m_unk0x12c = cLegoMiniFig::m_FigRunSpeedHighest;
			}

			Matrix matrix;
			matrix = m_unk0x64->m_pRenderObject->m_rot;
			Vector dir;
			dir.FUN_inline_Set(matrix.m_m[0][1], matrix.m_m[1][1], matrix.m_m[2][1]);
			if (dir.m_y > 0.25f) {
				Vector pos = m_unk0x18c;
				pos.m_y += 0.2f;
				((sUnk0x55449cView*) gTheGameManager.m_pEffectsManager)->m_unk0x88->DropTrail(pos, dir, m_pPhysicsObject, 1);
			}
		}
		else {
			m_unk0x12c = m_unk0x12c - p_time * 5.0f;
			if (m_unk0x12c < cLegoMiniFig::m_FigRunSpeedDefault) {
				m_unk0x12c = cLegoMiniFig::m_FigRunSpeedDefault;
			}
		}

		anim->SetManualSpeed(1, m_unk0x12c);
		anim->SetManualSpeed(2, m_unk0x12c);
		anim->SetManualSpeed(3, m_unk0x12c);
		m_unk0x64->MoveWalkerSkeleton(((g_unk0x531b3c + cLegoMiniFig::m_FigRunSpeedDefault) / (g_unk0x531b3c + m_unk0x12c)) * 5.0f, 1);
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
			anim->SetManualParameters(1, cLegoMiniFig::m_FigRunSpeedDefault, 0.0f, 0);
			anim->SetManualParameters(2, cLegoMiniFig::m_FigRunSpeedDefault, 0.0f, 0);
			anim->SetManualParameters(3, cLegoMiniFig::m_FigRunSpeedDefault, 0.0f, 0);
			anim->SetManualBlend(1.0f);
			m_unk0x11c = 3;
			m_unk0x120 = 0.0f;
			m_unk0x64->m_physicsGroup = m_unk0x5c->m_unk0x60 + 1;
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
	FUN_004b9830((cCollisionObject*) m_unk0x64->GetCollisionObject());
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
	FUN_004b9850(m_unk0x64->GetCollisionObject());
	cAtomPhysics* body = m_unk0x64->FUN_inline_Body();
	int ok = 1;
	if (!body->IsMobile(0)) {
		ok = 0;
	}

	body->m_unk0x0cBits.m_bit0 = ok;
	m_unk0x64->FUN_inline_Flags()->FUN_inline_SetBit2();
	m_unk0x64->SetForwardDirFromQuat(m_unk0xc8);
}

// FUNCTION: LEGORACERS2 0x450d10
void cLegoMiniFig::ModeStanding(float p_time)
{
	PositionFigHead();
	if (cGameManager::GetGameState() == tGSBonus) {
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
	if (cGameManager::GetGameState() == tGSFoyer) {
		Vector target;
		if (gTheGameManager.m_pFoyerManager->GetTargetPos(target)) {
			m_unk0x64->FUN_inline_SetHeadTarget(target);
			m_unk0x64->HeadOverride(1);
		}
	}
	else if (cGameManager::GetGameState() == tGSRace) {
		sCarLink* link = (sCarLink*) m_unk0x5c->m_unk0x120;
		if (link) {
			int index = link->m_unk0x14;
			cMiniFigTracks* tracks = FUN_inline_MiniFigTracks();
			if (!index) {
				index = tracks->m_unk0x64->m_unk0x134;
			}

			Vector* trackPos = &tracks->m_unk0x64->m_unk0x68[index]->m_unk0x168;
			Vector target = *trackPos;
			m_unk0x64->HeadOverride(1);
			m_unk0x64->FUN_inline_SetHeadTarget(target);
		}
	}
}

// FUNCTION: LEGORACERS2 0x450e40
int cLegoMiniFig::SpecialCameraControl(cCamera* p_camera, int& p_result)
{
	m_unk0x5c->ProcessNormalRacerCamera(p_camera, p_result, 6.0f, 1.0f);
	return 1;
}

// FUNCTION: LEGORACERS2 0x450e70
void cLegoMiniFig::SetupLegodudeFootsteps()
{
	cLegoSkeleton* body = m_unk0x64;
	float volume = 0.5f;
	sSkelFootsteps* steps = &body->m_footsteps;
	steps->m_on = 1;
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	String24* owner = &m_unk0x64->m_name;
	static sInitSoundEffect Step1("MFStep1", "game data\\sounds\\footstep\\grass04.vag", *owner);
	static sInitSoundEffect Step2("MFStep2", "game data\\sounds\\footstep\\grass05.vag", *owner);
	sound->SfxAddSound(&Step1, m_unk0x64, 0);
	sound->SfxAddSound(&Step2, m_unk0x64, 0);
	steps->m_voices[0] = sound->SfxGetSound(m_unk0x64, &String24("MFStep1"));
	steps->m_voices[1] = sound->SfxGetSound(m_unk0x64, &String24("MFStep2"));
	steps->m_voices[0]->SetVol(volume, volume);
	steps->m_voices[0]->SetPitch(1.0f);
	steps->m_voices[0]->SetFlags(0x80);
	steps->m_voices[0]->StopSound();
	steps->m_voices[1]->SetVol(volume, volume);
	steps->m_voices[1]->SetPitch(1.0f);
	steps->m_voices[1]->SetFlags(0x80);
	steps->m_voices[1]->StopSound();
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
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	sSkelFootsteps* steps = &m_unk0x64->m_footsteps;
	sound->SfxRemoveSound(steps->m_voices[1]);
	sound->SfxRemoveSound(steps->m_voices[0]);
}

// FUNCTION: LEGORACERS2 0x451250
void cLegoMiniFig::TriggerShield(const cTextureBlend* p_shield)
{
	m_unk0x180 = *p_shield;
}

// FUNCTION: LEGORACERS2 0x451270
void cLegoMiniFig::FUN_00451270(int p_a)
{
	m_unk0x188 = p_a;
}

// FUNCTION: LEGORACERS2 0x451280
void cLegoMiniFig::ResetForcedTexture()
{
	m_unk0x180.m_effect = -1;
}

// FUNCTION: LEGORACERS2 0x451290
void cLegoMiniFig::ResetForcedMaterial()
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
	void SetAnimName(const char* p_name) { ((sAIShieldName*) this)->SetAnimName(p_name); }
};

// A colour value of the shield material, built as a temporary and copied as one block.

// FUNCTION: LEGORACERS2 0x4512a0
void cLegoMiniFig::InitialiseShield()
{
	sMaterialInfo desc;
	desc.m_diffuse = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	desc.m_emissive = sMaterialColourValue(1.0f, 1.0f, 1.0f, 1.0f);
	desc.m_ambient = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	desc.m_specular = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	desc.m_power = 0.0f;
	desc.m_transparency = 0.5f;
	desc.m_transparencyType = tAdditiveAlpha;
	desc.SetAnimName("SHIELD");
	m_unk0x17c = gpRenderer->LoadMaterial(desc, 1);
	m_unk0x178 = gpRenderer->LoadTexture("game data\\common\\textures\\shield\\shield.tga", 1, -1, 1, 1);
	m_unk0x170 = 0.0f;
	m_unk0x174 = 0.0f;
	gTheGameManager.AddToShieldAnimator(m_unk0x68->m_pRenderObject, 0);
	gTheGameManager.AddToShieldAnimator(m_unk0x64->m_pRenderObject, 0);
}

// FUNCTION: LEGORACERS2 0x4513f0
void cLegoMiniFig::ShutdownShield()
{
	gTheGameManager.RemoveFromShieldAnimator(m_unk0x64->m_pRenderObject);
	gTheGameManager.RemoveFromShieldAnimator(m_unk0x68->m_pRenderObject);
	gpRenderer->UnloadTexture(m_unk0x178, 1);
	gpRenderer->UnloadMaterial(m_unk0x17c);
}

// FUNCTION: LEGORACERS2 0x451440
void cLegoMiniFig::UpdateShield()
{
	if (m_unk0x170 > 0.0f) {
		if (cEventList::m_bAnyScriptActive != 1) {
			float alpha;
			if (m_unk0x174 - 0.2f < m_unk0x170) {
				alpha = 1.0f - (m_unk0x174 - m_unk0x170) * 5.0f;
			}
			else {
				float fadeStart = m_unk0x174 - 2.0f;
				if (fadeStart < m_unk0x170) {
					alpha = 0.0f;
				}
				else {
					alpha = (fadeStart - m_unk0x170) / fadeStart;
				}
			}

			gTheGameManager.SetShieldAnimator(m_unk0x68->m_pRenderObject, alpha);
			gTheGameManager.SetShieldAnimator(m_unk0x64->m_pRenderObject, alpha);
			m_unk0x170 = m_unk0x170 - cAtomPhysics::Physics30FPSRatio * 0.033333335f;
			if (m_unk0x170 >= 0.0f) {
				return;
			}

			m_unk0x170 = 0.0f;
		}

		ResetForcedTexture();
		ResetForcedMaterial();
	}
}

// FUNCTION: LEGORACERS2 0x451540
void cLegoMiniFig::FUN_00451540(float p_duration)
{
	if (cEventList::m_bAnyScriptActive != 1 && m_unk0x170 <= 0.0f) {
		cTextureBlend id;
		id.m_effect = 1;
		id.m_textureIndex = (short) m_unk0x178;
		id.m_coordIndex = 0;
		id.m_tilingInfo = 0;
		TriggerShield(&id);
		FUN_00451270(m_unk0x17c);
		UpdateShield();
		m_unk0x170 = p_duration;
		m_unk0x174 = p_duration;
	}
}

// SYNTHETIC: LEGORACERS2 0x451600
// cAtomPhysics::`scalar deleting destructor'

// PS2 gLegoCollisionEffects (Minifigs.cpp .bss, 0x5c bytes, with a destructor) and gpLegoCollisionEffects (hsolve4);
// its PS2 class is cLegoCollisionEffects (our cAtomPhysics stand-in). The original has the initialiser 0x4515c0 (call 0x4515d0, then atexit
// through 0x451620 with 0x451630 as the destructor); our build inlines the constructor, so those
// four are not matched.
// GLOBAL: LEGORACERS2 0x56f638
cAtomPhysics gLegoCollisionEffects;

// GLOBAL: LEGORACERS2 0x5430f8
cUnk0x5430f8* gpLegoCollisionEffects = (cUnk0x5430f8*) &gLegoCollisionEffects;

// FUNCTION: LEGORACERS2 0x451640
void cLegoSkeleton::CollisionEffectCallBack(sContact* p_contact_arg)
{
	sMiniFigContact* contact = (sMiniFigContact*) p_contact_arg;
	if (cEventList::m_bAnyScriptActive == 0) {
		cMobilePhysics* mine = contact->m_unk0x28;
		sSurface params;
		cMobilePhysics* other = contact->m_unk0x2c;
		if (other == (cMobilePhysics*) cObject::m_pPhysicsObject) {
			mine = other;
			other = contact->m_unk0x28;
		}

		Vector point = contact->m_unk0x00;
		Vector* pos = mine->GetPos();
		point.m_x = point.m_x + pos->m_x;
		point.m_y = point.m_y + pos->m_y;
		point.m_z = point.m_z + pos->m_z;
		other->GetSurfacePropsAtPos(params, point, 1.0f);
		Vector* normal = &contact->m_unk0x30;
		gpLegoCollisionEffects->FUN_004403f0(&point, ((cUnk0x4403a0*) normal)->FUN_004403a0(), sMiniFigColour(params.m_colour), params.m_unk0x08);
		if (m_unk0x39c) {
			if (other->IsMobile(0)
				&& normal->m_z * contact->m_unk0x0c.m_z + normal->m_y * contact->m_unk0x0c.m_y + contact->m_unk0x0c.m_x * normal->m_x
					< -10.0f) {
				m_unk0x39c->FUN_00451540(5.0f);
			}

			if (contact->m_unk0x00.m_y < g_unk0x531c8c) {
				Vector contactPos = *contact->m_unk0x28->GetPos();
				cLegoMiniFig* owner = m_unk0x39c;
				contactPos.m_x += contact->m_unk0x00.m_x;
				contactPos.m_y += contact->m_unk0x00.m_y;
				contactPos.m_z += contact->m_unk0x00.m_z;
				owner->m_unk0x18c = contactPos;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x451800
void cLegoSkeleton::FUN_00451800(float p_speed)
{
	if (m_unk0x39c) {
		cLegoRacer* car = m_unk0x39c->m_unk0x5c;
		if (car && car->m_unk0x68 == 1) {
			cController* record = gpControlInterface->GetController(car, 0, 0, 1);
			if (record) {
				cInputDevice* device = record->GetRealDevice();
				if (device && device->IsAForceFeedbackDevice()) {
					device->ApplySpring(0.5f);
					device->ApplyFriction(0.0f);
					cLegoRacer* owner = m_unk0x39c->m_unk0x5c;
					cInputDevice* effect = owner->m_unk0x1ec.m_device;
					if (effect) {
						if (owner->m_unk0x194 <= 0.0f) {
							effect->RemoveSinePeriodic();
							owner->m_unk0x1ec.m_sinePlaying = 0;
							return;
						}

						if (!owner->m_unk0x1ec.m_sinePlaying) {
							effect->ApplySinePeriodic(100.0f, 0.5f);
							owner->m_unk0x1ec.m_sinePlaying = 1;
						}
					}
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4518d0
int cLegoSkeleton::UpdatePhysics()
{
	if (!m_unk0x300) {
		cLegoRacer* car = m_unk0x39c->m_unk0x5c;
		if (car && m_unk0x39c->m_state == 2) {
			car->m_unk0xe4.FUN_inline_ResetGrip();
			car = m_unk0x39c->m_unk0x5c;
			if (car) {
				Vector* velocity = &((cGeneralMobile*) car->GetCurrentMobile())->GetVel();
				float speed = (float) sqrt(velocity->GetLengthSquared());
				FUN_00451800(speed * g_mpsToMph);
			}
		}
	}

	return cWalkerSkeleton::UpdatePhysics();
}

// FUNCTION: LEGORACERS2 0x451960
void cLegoSkeleton::ProcessMessage(String24& p_name, void* p_value_arg)
{
	int* p_value = (int*) p_value_arg;
	if (p_name.FUN_inline_Equals(&g_pitSurfaceContact)) {
		m_unk0x39c->m_unk0x5c->HitThePits(*(float*) p_value);
	}
	else if (p_name.FUN_inline_Equals(&g_hitAPickup)) {
	}
	else if (p_name.FUN_inline_Equals(&LRMSG_HitRacer)) {
		cLegoRacer* car = m_unk0x39c->m_unk0x5c;
		if (car) {
			car->ProcessMessage(LRMSG_HitRacer, p_value);
		}
	}
	else if (p_name.FUN_inline_Equals(&g_hitAGoldenBrick)) {
		m_unk0x39c->m_unk0x5c->ProcessMessage(g_hitAGoldenBrick, p_value);
	}
	else if (p_name.FUN_inline_Equals(&g_hitABonusVortex)) {
		m_unk0x39c->m_unk0x5c->ProcessMessage(g_hitABonusVortex, p_value);
	}
}

// Empty on PC (PS2 has a body); the linker shared it with the other empty `ret 4` functions.
// FUNCTION: LEGORACERS2 0x4ef550 FOLDED
void cLegoMiniFig::ModeNoAnimation(float)
{
}
