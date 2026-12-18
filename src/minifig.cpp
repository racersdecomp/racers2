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

#include "carbuilderscreen.h"
#include "objflags.h"
#include "unk554470.h"
#include "cutscene.h"
#include "surfacemanager.h"
#include "eventnames.h"
#include "chardb.h"
#include "bonusgame.h"
#include "checkpoint.h"
#include "effectsmanager.h"
#include "racemanager.h"
#include "mathmacros.h"
#include "random.h"
#include "unk679e34.h"
#include "gameflow.h"
#include "soundmanager.h"
#include "gamemanager.h"
#include "aicontroller.h"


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

// FUNCTION: LEGORACERS2 0x44e420
sInitLegoMiniFig::sInitLegoMiniFig(cLegoRacer* p_a, int p_b, int p_c, int p_d, int p_e, const String24& p_name)
	: sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
	  m_racer(p_a), m_mode(p_b), m_headID(p_c), m_faceID(0), m_torsoID(p_d), m_legsID(p_e), m_skeletonName(p_name)
{
}

// Initialisers 0x44e4c0 (body), 0x44e6b0 (head), 0x44e850 (alien body) and 0x44ea40 (rama body). Built
// from by-value temporaries as the original does (descinit.h).
// GLOBAL: LEGORACERS2 0x56f020
sInitSkeleton MyInitSkel = sInitSkeleton(
	sInitGeneralMobile(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
		sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
			0.5f, 0.2f, 0), 100.0f, MatDiag(0.01f, 0.01f, 0.01f)),
		sDescFileName("game data\\characters\\bodies\\models\\minifig body.md2"), 1),
	sDescFileName("game data\\characters\\bodies\\models\\minifig body.bsb"),
	sDescFileName("game data\\characters\\bodies\\models\\minifig body.skn"));

// GLOBAL: LEGORACERS2 0x56f530
sInitGeneralMobile MyInitHeadGM = sInitGeneralMobile(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("MiniFigHead"), &String24(g_emptyName)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sDescFileName("game data\\characters\\heads\\models\\alexis.md2"), 1, 0, 0);

// GLOBAL: LEGORACERS2 0x56ed10
sInitSkeleton MyMartianSkel = sInitSkeleton(
	sInitGeneralMobile(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
		sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
			0.5f, 0.2f, 0), 100.0f, MatDiag(0.01f, 0.01f, 0.01f)),
		sDescFileName("game data\\aliens\\alien bodies\\models\\alien body.md2"), 1),
	sDescFileName("game data\\aliens\\alien bodies\\models\\alien body.bsb"),
	sDescFileName("game data\\aliens\\alien bodies\\models\\alien body.skn"));

// GLOBAL: LEGORACERS2 0x56f218
sInitSkeleton MyRamaSkel = sInitSkeleton(
	sInitGeneralMobile(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
		sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
			0.5f, 0.2f, 0), 100.0f, MatDiag(0.01f, 0.01f, 0.01f)),
		sDescFileName("game data\\ramas\\rama bodies\\models\\rama body.md2"), 1),
	sDescFileName("game data\\ramas\\rama bodies\\models\\rama body.bsb"),
	sDescFileName("game data\\ramas\\rama bodies\\models\\rama body.skn"));

// FUNCTION: LEGORACERS2 0x44ec20
cLegoSkeleton::cLegoSkeleton(sInitSkeleton& p_desc) : cWalkerSkeleton(p_desc), m_miniFig(0)
{
}

// FUNCTION: LEGORACERS2 0x44ec50
void cLegoMiniFig::InitialiseObject()
{
	cBodypartManager* db = gTheGameManager.m_pBodypartManager;
	int created = 0;
	if (!(GetControl().GetMemAlloced())) {
		created = 1;
		if (m_racer) {
			int idx = m_racer->m_racerID;
			m_headID = gpRaceData->m_racerData[idx].m_character.m_headID;
			m_faceID = gpRaceData->m_racerData[idx].m_character.m_faceID;
			m_torsoID = gpRaceData->m_racerData[idx].m_character.m_torsoID;
			m_legsID = gpRaceData->m_racerData[idx].m_character.m_legsID;
		}
		else {
			m_headID = m_descHeadID;
			m_faceID = m_descFaceID;
			m_torsoID = m_descTorsoID;
			m_legsID = m_descLegsID;
		}

		sInitSkeleton* desc;
		if (m_faceID == -1) {
			desc = &MyMartianSkel;
			m_raceType = tRaceAlien;
			m_faceID = 0;
		}
		else if (m_faceID == -2) {
			desc = &MyRamaSkel;
			m_raceType = tRaceRama;
			m_faceID = 0;
		}
		else {
			desc = &MyInitSkel;
			m_raceType = tRaceHuman;
		}

		desc->m_name = m_skeletonName;
		m_body = new cLegoSkeleton(*desc);
		m_body->GetControl().SetNoAutoDelete(1);
		sFileName model = *db->GetHeadModelName(m_headID, m_raceType);
		MyInitHeadGM.m_model = model;
		m_head = (cLegoSkeleton*) new cGeneralMobileFadable(8, &MyInitHeadGM);
		m_head->GetControl().SetNoAutoDelete(1);
		m_body->SetHeadMaxViewAngle(70.0f);
		m_defaultBodyTexture = -1;
		m_defaultFaceTexture = -1;
		m_defaultLegsTexture = -1;
		switch (m_raceType) {
		case tRaceAlien:
			m_defaultBodyTexture = gpRenderer->LoadTexture("game data\\Aliens\\alien bodies\\textures\\default body.tga", tMapTypeBase, -1, 1, 1);
			break;
		case tRaceRama:
			m_defaultBodyTexture = gpRenderer->LoadTexture("game data\\ramas\\rama bodies\\textures\\default body.tga", tMapTypeBase, -1, 1, 1);
			break;
		default:
			m_defaultBodyTexture = gpRenderer->LoadTexture("game data\\characters\\bodies\\textures\\default grey torso.tga", tMapTypeBase, -1, 1, 1);
			m_defaultFaceTexture = gpRenderer->LoadTexture("game data\\characters\\heads\\textures\\null face.tga", tMapTypeBase, -1, 1, 1);
			m_defaultLegsTexture = gpRenderer->LoadTexture("game data\\characters\\bodies\\textures\\default grey legs.tga", tMapTypeBase, -1, 1, 1);
		}

		db->CacheTorso(m_torsoID, m_raceType, 1);
		if (m_raceType == tRaceHuman) {
			db->CacheLegs(m_legsID, 1);
			db->CacheFace(m_faceID, 0, 1);
		}

		SetupLegodudeFootsteps();
	}

	cObject::InitialiseObject();
	cObjectControl& flags = GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags.SetAIData(tAIDataWalker);
	m_unk0x94 = 0;
	m_originalHeadModel = 0;
	m_body->InitialiseObject();
	if (created == 1) {
		cModel* model = m_body->m_pRenderObject->m_pModel;
		m_body->m_pRenderObject->SetShadowable(1, "game data\\common\\effects\\shadow\\mini_shadow.tga", 0);
		model->m_shadow->SetDimensions(*model->m_bounds, 1.75f, 3.5f);
		InitialiseShield();
	}

	m_shieldTime = 0;
	ResetForcedTexture();
	ResetForcedMaterial();
	m_body->GetControl().SetAIData(tAIDataWalker);
	m_body->m_miniFig = this;
	m_body->SetPos(m_startPos);
	m_body->SetRot(m_startRot);
	m_body->InitialiseWalkingValues(m_racer, 0);
	m_head->InitialiseObject();
	m_head->GetControl().SetAIData(tAIDataIgnored);
	if (m_raceType == tRaceHuman) {
		m_torsoTexture = m_defaultBodyTexture;
		m_faceTexture = m_defaultFaceTexture;
		m_legsTexture = m_defaultLegsTexture;
		PickFace(m_faceID);
		PickExpression(0);
		PickTorso(m_torsoID, 0);
		PickLegs(m_legsID);
	}
	else {
		if (m_descFaceID == -1) {
			m_torsoTexture = m_defaultBodyTexture;
			PickTorso(m_torsoID, m_raceType);
		}
		else {
			m_torsoTexture = m_defaultBodyTexture;
			PickTorso(m_torsoID, m_raceType);
		}
	}

	if (m_racer) {
		m_body->m_physicsGroup = m_racer->m_physicsGroup;
	}

	m_unk0x60 = 0;
	ChangeMiniFigMode(m_state);
	m_footContactPos = Vector(0.0f, 0.0f, 0.0f);
}

// FUNCTION: LEGORACERS2 0x44f0d0
void cLegoMiniFig::ShutDownObject()
{
	if (m_originalHeadModel) {
		m_head->m_pRenderObject->m_pModel = m_originalHeadModel;
	}

	m_head->ShutDownObject();
	ShutdownShield();
	m_body->m_pRenderObject->SetShadowable(0, 0, 1);
	m_body->ShutDownObject();
	cObject::ShutDownObject();
	ShutdownFootsteps();
	if (m_raceType <= tRaceHuman || m_raceType > tRaceRama) {
		gpRenderer->UnloadTexture(m_defaultLegsTexture, 1);
		gpRenderer->UnloadTexture(m_defaultFaceTexture, 1);
	}

	gpRenderer->UnloadTexture(m_defaultBodyTexture, 1);
	cBodypartManager* db = gTheGameManager.m_pBodypartManager;
	if (db) {
		if (m_racer) {
			int index = m_racer->m_racerID;
			if (m_raceType == tRaceHuman) {
				db->CacheFace(gpRaceData->m_racerData[index].m_character.m_faceID, 0, 0);
				db->CacheLegs(gpRaceData->m_racerData[index].m_character.m_legsID, 0);
			}

			db->CacheTorso(gpRaceData->m_racerData[index].m_character.m_torsoID, m_raceType, 0);
		}
		else {
			if (m_raceType == tRaceHuman) {
				db->CacheFace(m_descFaceID, 0, 0);
				db->CacheLegs(m_descLegsID, 0);
			}

			db->CacheTorso(m_descTorsoID, m_raceType, 0);
		}
	}

	if (m_head) {
		delete m_head;
	}

	if (m_body) {
		delete m_body;
	}
}

// FUNCTION: LEGORACERS2 0x44f250
int cLegoMiniFig::UpdateObject(float p_time)
{
	float speed = 0.0f;
	int shadowFlag = 1;
	cCamera* camera = 0;
	int active = shadowFlag;
	if (m_racer) {
		if (cEventList::m_bAnyScriptActive == 0) {
			speed = m_racer->FUN_inline_GetFadeValue();
		}

		int mode = m_racer->m_mode;
		camera = m_racer->m_renderCamera;
		active = m_racer->m_renderInAllCameras;
		if (mode == 1) {
			shadowFlag = 0;
		}
	}

	m_body->m_pRenderObject->m_pModel->m_shadow->m_visible = shadowFlag;
	m_head->m_fadeValue = speed;
	m_body->m_fadeValue = speed;
	cRenderObject* model = m_head->m_pRenderObject;
	model->m_materialIndex = (short) m_forcedMaterial;
	model->UpdateMaterialFlag();
	m_head->m_pRenderObject->SetForcedTexture(m_forcedTexture);
	m_head->m_pRenderObject->m_flags |= 0x20;
	cRenderObject* instance = m_body->m_pRenderObject;
	int id = (short) m_forcedMaterial;
	instance->m_materialIndex = id;
	if (id == -1 && instance->m_textureBlend.m_effect == -1) {
		instance->m_flags &= ~0x10;
	}
	else {
		instance->m_flags |= 0x10;
	}

	m_body->m_pRenderObject->SetForcedTexture(m_forcedTexture);
	m_body->m_pRenderObject->m_flags |= 0x20;
	UpdateShield();
	if (active != 0) {
		m_head->m_renderInAllCameras = 1;
		m_body->m_renderInAllCameras = 1;
	}
	else {
		m_head->SetRenderCamera(camera);
		m_body->SetRenderCamera(camera);
	}

	switch (m_state) {
	case tMiniFigModeDriving:
		ModeDriving(p_time);
		return 1;
	case tMiniFigModeBuilder:
		ModeBuilder(p_time);
		return 1;
	case tMiniFigModeCarBuilder:
		ModeCarBuilder(p_time);
		return 1;
	case tMiniFigModeOnFoot:
		ModeOnFoot(p_time);
		return 1;
	case tMiniFigModeStanding:
		ModeStanding(p_time);
		return 1;
	case tMiniFigModeNoAnimation:
	default:
		ModeNoAnimation(p_time);
		return 1;
	}
}


// FUNCTION: LEGORACERS2 0x44f450
cLegoMiniFig::cLegoMiniFig(sInitLegoMiniFig& p_desc)
	: cObject(tGeneralP1, &p_desc, 0), m_state(p_desc.m_mode), m_racer(p_desc.m_racer),
	  m_descHeadID(p_desc.m_headID), m_descFaceID(p_desc.m_faceID), m_descTorsoID(p_desc.m_torsoID),
	  m_descLegsID(p_desc.m_legsID), m_skeletonName(p_desc.m_skeletonName)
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
	if (!m_originalHeadModel) {
		m_originalHeadModel = m_head->m_pRenderObject->m_pModel;
	}

	m_head->m_pRenderObject->m_pModel->ReplaceTexture(m_faceTexture, m_defaultFaceTexture);
	m_head->m_pRenderObject->m_pModel = db->GetHeadModel(p_head);
	m_faceTexture = m_defaultFaceTexture;
}

// FUNCTION: LEGORACERS2 0x44f5d0
void cLegoMiniFig::PickTorso(int p_torso, int p_variant)
{
	cBodypartManager* db = gTheGameManager.m_pBodypartManager;
	int texture = db->GetTorsoTextureID(p_torso, p_variant);
	cModel* model = m_body->m_pRenderObject->m_pModel;
	model->ReplaceTexture(m_torsoTexture, texture);
	m_torsoTexture = texture;
}

// FUNCTION: LEGORACERS2 0x44f610
void cLegoMiniFig::PickLegs(int p_legs)
{
	int texture = gTheGameManager.m_pBodypartManager->GetLegTextureID(p_legs);
	m_body->m_pRenderObject->m_pModel->ReplaceTexture(m_legsTexture, texture);
	m_legsTexture = texture;
}

// FUNCTION: LEGORACERS2 0x44f650
void cLegoMiniFig::PickExpression(int p_expression)
{
	cBodypartManager* db = gTheGameManager.m_pBodypartManager;
	int texture = db->GetFaceTextureID(m_faceID, p_expression);
	cModel* model = m_head->m_pRenderObject->m_pModel;
	model->ReplaceTexture(m_faceTexture, texture);
	m_faceTexture = texture;
}

// FUNCTION: LEGORACERS2 0x44f690
void cLegoMiniFig::PickFace(int p_face)
{
	int texture = gTheGameManager.m_pBodypartManager->GetFaceTextureID(p_face, 0);
	m_head->m_pRenderObject->m_pModel->ReplaceTexture(m_faceTexture, texture);
	m_faceTexture = texture;
	m_faceID = p_face;
}

// FUNCTION: LEGORACERS2 0x44f6e0
void cLegoMiniFig::ChangeMiniFigMode(int p_state)
{
	if (p_state == tMiniFigModeNoAnimation) {
		m_body->SetSkeletonDisplayOff(1);
		m_head->GetControl().SetRenderSleep(1);

		m_body->SetPathedMobile(0);
	}
	else {
		m_body->SetSkeletonDisplayOff(0);
		m_head->GetControl().SetRenderSleep(0);

		m_body->SetPathedMobile(0);
	}

	switch (p_state) {
	case tMiniFigModeDriving:
		ModeInitDriving();
		return;
	case tMiniFigModeOnFoot:
		ModeInitOnFoot();
		return;
	case tMiniFigModeBuilder:
		ModeInitBuilder();
		return;
	case tMiniFigModeCarBuilder:
		ModeInitCarBuilder();
		return;
	case tMiniFigModeStanding:
		ModeInitStanding();
		return;
	case tMiniFigModeNoAnimation:
	default:
		ModeInitNoAnimation();
		return;
	}
}

// FUNCTION: LEGORACERS2 0x44f7c0
void cLegoMiniFig::ForceMinifigPosition(const Vector& p_pos)
{
	Vector pos = p_pos;
	if (m_state == tMiniFigModeDriving) {
		DoSeatPositionThing(&pos);
		PositionFigHead();
	}
	else {
		m_body->SetPos(p_pos);
		PositionFigHead();
	}
}

// FUNCTION: LEGORACERS2 0x44f820
void cLegoMiniFig::DoSeatPositionThing(Vector* p_pos)
{
	Quaternion rot = *m_racer->GetOrientation();
	sInitRacerData* entry = &gpRaceData->m_racerData[m_racer->m_racerID];
	Vector pos = entry->m_seatPos;
	Vector off;
	off.Set(0.0f, 0.2f, -0.1f);
	pos += off;
	Matrix matrix;
	matrix = rot;
	pos *= matrix;
	if (!p_pos) {
		p_pos = m_racer->GetPosition();
	}

	pos += *p_pos;
	m_body->SetPos(pos);
	m_body->SetRot(rot);
}

// FUNCTION: LEGORACERS2 0x44f920
void cLegoMiniFig::PositionFigHead()
{
	Vector pos;
	Quaternion rot;
	m_body->GetHeadPosAndOrient(pos, rot);
	m_head->SetPos(pos);
	m_head->SetRot(rot);
}

// FUNCTION: LEGORACERS2 0x44f960
void cLegoMiniFig::ModeInitDriving()
{
	m_state = tMiniFigModeDriving;
	m_unk0xec = 0;
	m_steerBlend = 0.0f;
	m_crashBlend = 0.0f;
	m_crashTime = 0.0f;
	m_crashBlendStep = 0.0f;
	cAnimMaster* anim = m_body->m_pAnimMaster;
	anim->m_mode = 1;
	m_crashFrontAnim = anim->FindAnimationID("CRASH_FRONT", 1);
	m_crashRearAnim = anim->FindAnimationID("CRASH_REAR", 1);
	m_driveLeftAnim = anim->FindAnimationID("DRIVE_LEFT", 1);
	m_driveRightAnim = anim->FindAnimationID("DRIVE_RIGHT", 1);
	m_runLoopAnim = anim->FindAnimationID("RUN_LOOP", 1);
	m_runLeftAnim = anim->FindAnimationID("RUN_LEFTTURN_LOOP", 1);
	m_runRightAnim = anim->FindAnimationID("RUN_RIGHTTURN_LOOP", 1);
	anim->InitAnimIntoSlot("DRIVE_CENTRE", 0);
	anim->InitAnimIDIntoSlot(m_driveRightAnim, 1);
	anim->InitAnimIDIntoSlot(m_crashFrontAnim, 2);
	anim->SetManualParameters(0, 1.0f, 1.0f, 0);
	anim->SetManualParameters(1, 1.0f, 0.0f, 0);
	anim->SetManualParameters(2, 1.0f, 0.0f, 0);
	anim->SetManualParameters(3, 1.0f, 0.0f, 0);
	m_steerSlotAnim = 1;
	m_crashSlotAnim = 1;
	m_body->m_physicsGroup = m_racer->m_physicsGroup;
	cCollisionSystem::DisableCollisions(m_body->GetCollisionObject());
}

// FUNCTION: LEGORACERS2 0x44fac0
void cLegoMiniFig::ModeDriving(float p_time)
{
	DoSeatPositionThing(0);
	PositionFigHead();
	MakeTheMiniFigLookSomewhereInteresting();
	cControlData input = *m_racer->GetControlData(0);
	float axis = (float) input.m_d[0] * (1.0f / 127.0f);
	if (axis < 0.0f) {
		m_steerBlend = m_steerBlend - p_time * 4.0f;
		if (m_steerBlend < -1.0f) {
			m_steerBlend = -1.0f;
		}
	}
	else if (axis > 0.0f) {
		m_steerBlend = p_time * 4.0f + m_steerBlend;
		if (m_steerBlend > 1.0f) {
			m_steerBlend = 1.0f;
		}
	}

	cAnimMaster* anim = m_body->m_pAnimMaster;
	if (m_steerBlend < 0.0f) {
		if (m_steerSlotAnim != 0) {
			anim->InitAnimIDIntoSlot(m_driveLeftAnim, 1);
			m_steerSlotAnim = 0;
		}

		m_steerBlend = p_time + m_steerBlend;
		if (m_steerBlend > 0.0f) {
			m_steerBlend = 0.0f;
			anim->StopAnim(1);
			m_steerSlotAnim = -1;
		}
	}
	else if (m_steerBlend > 0.0f) {
		if (m_steerSlotAnim != 1) {
			anim->InitAnimIDIntoSlot(m_driveRightAnim, 1);
			m_steerSlotAnim = 1;
		}

		m_steerBlend = m_steerBlend - p_time;
		if (m_steerBlend < 0.0f) {
			m_steerBlend = 0.0f;
			anim->StopAnim(1);
			m_steerSlotAnim = -1;
		}
	}

	if (m_crashTime > 0.0f) {
		m_crashTime = m_crashTime - p_time;
		if (m_crashTime < 0.0f) {
			m_crashTime = 0.0f;
		}

		m_crashBlend = m_crashBlendStep + m_crashBlend;
		if (m_crashBlend < -1.0f) {
			m_crashBlend = -1.0f;
		}
		else if (m_crashBlend > 1.0f) {
			m_crashBlend = 1.0f;
		}
	}

	if (m_crashBlend < 0.0f) {
		if (m_crashSlotAnim != 0) {
			anim->InitAnimIDIntoSlot(m_crashRearAnim, 2);
			m_crashSlotAnim = 0;
		}

		m_crashBlend = p_time * 4.0f + m_crashBlend;
		if (m_crashBlend > 0.0f) {
			m_crashBlend = 0.0f;
			anim->StopAnim(2);
			m_crashSlotAnim = -1;
		}
	}
	else if (m_crashBlend > 0.0f) {
		if (m_crashSlotAnim != 1) {
			anim->InitAnimIDIntoSlot(m_crashFrontAnim, 2);
			m_crashSlotAnim = 1;
		}

		m_crashBlend = m_crashBlend - p_time * 4.0f;
		if (m_crashBlend < 0.0f) {
			m_crashBlend = 0.0f;
			anim->StopAnim(2);
			m_crashSlotAnim = -1;
		}
	}

	float blend = m_steerBlend;
	if (blend < 0.0f) {
		blend = -blend;
	}

	anim->SetAnimBlend(1.0f - blend, 0);
	anim->SetAnimBlend(blend, 1);
	blend = m_crashBlend;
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
		m_crashBlendStep = 0.2f;
		m_crashTime = 0.2f;
	}
	else {
		m_crashBlendStep = -0.2f;
		m_crashTime = 0.2f;
	}
}

// FUNCTION: LEGORACERS2 0x44fec0
void cLegoMiniFig::ModeInitBuilder()
{
	m_state = tMiniFigModeBuilder;
	cAnimMaster* anim = m_body->m_pAnimMaster;
	anim->m_mode = 1;
	anim->InitAnimIntoSlot("IDLE_LOOP", 0);
	anim->SetManualParameters(0, 1.0f, 0.0f, 0);
	anim->SetManualParameters(1, 1.0f, 1.0f, 0);
	anim->SetManualBlend(0.0f);
	m_body->SetPos(Vector(0.0f, 0.0f, 0.0f));
	PositionFigHead();
	m_unk0x148 = 0;
	m_queuedBuilderAnim = 0;
	m_builderAnimSlot = 1;
	m_builderAnimTime = 100.0f;
	m_headOverride = 0;
	SetNextBuilderAnim("IDLE_LOOP", 1.0f, 1);
	m_expression = 0;
	m_expressionTime = 0;
	m_expressionDelay = 1.0f;
	m_lookTime = 0;
	m_lookDelay = 1.3f;
	float lookY = cRandom::GetRandomWrapper()->FUN_inline_RandNext();
	float lookX = cRandom::GetRandomWrapper()->FUN_inline_RandNext();

	Vector target;
	target.m_x = (lookX - 1.0f) * 0.5f - 0.25f;
	target.m_y = (lookY - 1.0f) * 0.3f - 0.25f;
	target.m_z = 1.0f;
	m_body->FUN_inline_SetHeadTarget(target);
	cCollisionObject* collision = m_body->GetCollisionObject();
	cCollisionSystem::DisableCollisions(collision);
}

// FUNCTION: LEGORACERS2 0x450070
void cLegoMiniFig::ModeBuilder(float p_time)
{
	cAnimMaster* anim = m_body->m_pAnimMaster;
	m_builderAnimTime = p_time + m_builderAnimTime;
	if (m_builderAnimTime <= MF_BuilderAnimTime) {
		float blend = m_builderAnimTime * MF_BuilderAnimBlend;
		float weight;
		if (m_builderAnimSlot == 1) {
			weight = blend;
		}
		else {
			weight = 1.0f - blend;
		}
		anim->SetManualBlend(weight);
	}
	else if (m_builderAnimTime < m_builderAnimEnd) {
		char* name = m_queuedBuilderAnim;
		if (name) {
			m_queuedBuilderAnim = 0;
			SetNextBuilderAnim(name, 1.0f, 0);
		}
	}
	else {
		SetNextBuilderAnim("IDLE_LOOP", 1.0f, 1);
	}

	m_expressionTime = p_time + m_expressionTime;
	if (m_expressionTime > m_expressionDelay) {
		m_expressionTime = 0;
		m_expression = m_expression == 0;
		PickExpression(m_expression);
		float delay;
		if (m_expression == 1) {
			delay = (cRandom::GetRandomWrapper()->m_float1.FUN_inline_NextL() - 1.0f) * 0.5f + 0.25f;
		}
		else {
			delay = cRandom::GetRandomWrapper()->m_float1.FUN_inline_NextL() - 1.0f;
			delay = delay + delay + 1.0f;
		}

		m_expressionDelay = delay;
	}

	m_lookTime = p_time + m_lookTime;
	if (m_lookTime > m_lookDelay) {
		m_lookTime = 0;
		float lookY = cRandom::GetRandomWrapper()->m_float1.FUN_inline_NextL();
		float lookX = cRandom::GetRandomWrapper()->m_float1.FUN_inline_NextL();
		Vector target;
		target.m_x = (lookX - 1.0f) * 0.5f - 0.25f;
		target.m_y = (lookY - 1.0f) * 0.3f - 0.25f;
		target.m_z = 1.0f;
		m_body->FUN_inline_SetHeadTarget(target);
		m_lookDelay = (cRandom::GetRandomWrapper()->m_float1.FUN_inline_NextL() - 1.0f) * 1.5f + 0.5f;
	}

	PositionFigHead();
}

// FUNCTION: LEGORACERS2 0x450300
void cLegoMiniFig::SetNextBuilderAnim(char* p_name, float p_speed, int p_headMode)
{
	if (m_builderAnimTime <= MF_BuilderAnimTime) {
		m_queuedBuilderAnim = p_name;
		return;
	}

	cAnimMaster* anim = m_body->m_pAnimMaster;
	anim->InitAnimIntoSlot(p_name, m_builderAnimSlot);
	float on = 1.0f;
	if (m_builderAnimSlot != 1) {
		on = 0.0f;
	}

	anim->SetManualBlend(on);
	m_builderAnimTime = 0.0f;
	m_builderAnimEnd = anim->m_tracks[m_builderAnimSlot]->m_entry->m_duration / p_speed - MF_BuilderAnimTime;
	anim->SetManualSpeed(m_builderAnimSlot, p_speed);
	m_builderAnimSlot = m_builderAnimSlot == 0;
	if (p_headMode != m_headOverride) {
		m_body->HeadOverride(p_headMode);
		m_headOverride = p_headMode;
	}
}

// FUNCTION: LEGORACERS2 0x4503e0
void cLegoMiniFig::ModeInitCarBuilder()
{
	m_state = tMiniFigModeCarBuilder;
	cAnimMaster* anim = m_body->m_pAnimMaster;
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
	m_body->SetPos(pos);
	PositionFigHead();
	cCollisionSystem::DisableCollisions(m_body->GetCollisionObject());
}

// GLOBAL: LEGORACERS2 0x531c8c
const float g_unk0x531c8c = -0.4f;

// FUNCTION: LEGORACERS2 0x4504a0
void cLegoMiniFig::ModeCarBuilder(float p_time)
{
	Vector driverPos;
	FUN_inline_SecondaryManager()->m_pCarBuilder->GetDriverPos(driverPos);
	driverPos += Vector(0.0f, 0.16f, 0.0f);
	driverPos.m_z -= 0.1f;
	m_body->SetPos(driverPos);
	PositionFigHead();
}

// FUNCTION: LEGORACERS2 0x450500
void cLegoMiniFig::ModeInitOnFoot()
{
	m_state = tMiniFigModeOnFoot;
	cAnimMaster* anim = m_body->m_pAnimMaster;
	anim->m_mode = 1;
	anim->InitAnimIntoSlot("IDLE_LOOP", 0);
	anim->InitAnimIntoSlot("INAIR_LOOP", 1);
	anim->SetManualParameters(0, 1.0f, 1.0f, 0);
	anim->SetManualParameters(1, 1.0f, 0.0f, 0);
	anim->SetManualBlend(0.0f);
	m_runState = tMiniFigRunInAir;
	m_runBlend = 0;
	m_turnAmount = 0;
	Vector pos = *m_racer->GetPosition();
	pos.m_y += 1.0f;
	m_body->SetPos(pos);
	Quaternion rot = *m_racer->GetOrientation();
	Matrix matrix;
	matrix = rot;
	Vector dir;
	dir.Set(matrix.m_m[0][2], 0.0f, matrix.m_m[2][2]);
	if (dir.m_x == 0.0f && dir.m_z == 0.0f) {
		dir.m_z = 1.0f;
	}

	dir.Normalise();
	m_body->m_forwardDir = dir;
	m_body->m_skeletonDisplayOff |= 0x60000;
	Vector up;
	up.m_x = 0.0f;
	up.m_y = 20000.0f;
	up.m_z = 0.0f;
	m_body->SetExternalForce(up);
	m_body->GetVel() = Vector(0.0f, 0.0f, 0.0f);
	m_body->m_p = Vector(0.0f, 0.0f, 0.0f);
	cCollisionSystem::EnableCollisions(m_body->GetCollisionObject());
}

// FUNCTION: LEGORACERS2 0x450720
void cLegoMiniFig::ModeOnFoot(float p_time)
{
	float steer = 0.0f;
	cControlData input = *m_racer->GetControlData(0);
	cAnimMaster* anim = m_body->m_pAnimMaster;
	switch (m_runState) {
	default:
		if (m_body->m_contactFlags & 4) {
			m_runState = tMiniFigRunBlend;
			m_runAmount = 0.0f;
			m_runBlend = 0.0f;
			m_runAnimSpeed = cLegoMiniFig::m_FigRunSpeedDefault;
		}
		break;
	case tMiniFigRunRunning: {
		if (input.m_bit0) {
			m_runAmount = m_runAmount + 0.05f;
			if (m_runAmount > 1.0f) {
				m_runAmount = 1.0f;
			}
		}
		else {
			m_runAmount = m_runAmount - 0.03f;
			if (m_runAmount < 0.0f) {
				m_runAmount = 0.0f;
			}
		}

		float axis = (float) input.m_d[0] * (1.0f / 127.0f);
		float step = p_time * 3.0f;
		if (axis > 0.1f) {
			m_turnAmount = m_turnAmount - step;
			steer = 100.0f;
			if (m_turnAmount < -1.0f) {
				m_turnAmount = -1.0f;
			}
		}
		else if (axis < -0.1f) {
			m_turnAmount = step + m_turnAmount;
			steer = -100.0f;
			if (m_turnAmount > 1.0f) {
				m_turnAmount = 1.0f;
			}
		}
		else if (m_turnAmount < 0.0f) {
			m_turnAmount = step + m_turnAmount;
			if (m_turnAmount > 0.0f) {
				m_turnAmount = 0.0f;
			}
		}
		else if (m_turnAmount > 0.0f) {
			m_turnAmount = m_turnAmount - step;
			if (m_turnAmount < 0.0f) {
				m_turnAmount = 0.0f;
			}
		}

		float left = m_runAmount * m_turnAmount;
		float right = -left;
		if (left < 0.0f) {
			left = 0.0f;
		}

		if (right < 0.0f) {
			right = 0.0f;
		}

		anim->SetAnimBlend(left, 2);
		anim->SetAnimBlend(right, 3);
		anim->SetManualBlend(1.0f - m_runAmount);
		if (steer != 0.0f) {
			m_body->SteerWalkerSkeletonByAngle(steer);
		}

		float speed = m_racer->m_rageBoost;
		if (speed != 0.0f) {
			m_runAnimSpeed = (p_time + p_time) + m_runAnimSpeed;
			if (speed == 0.25f) {
				if (m_runAnimSpeed > cLegoMiniFig::m_FigRunSpeedHigh) {
					m_runAnimSpeed = cLegoMiniFig::m_FigRunSpeedHigh;
				}
			}
			else if (m_runAnimSpeed > cLegoMiniFig::m_FigRunSpeedHighest) {
				m_runAnimSpeed = cLegoMiniFig::m_FigRunSpeedHighest;
			}

			Matrix matrix;
			matrix = m_body->m_pRenderObject->m_rot;
			Vector dir;
			dir.Set(matrix.m_m[0][1], matrix.m_m[1][1], matrix.m_m[2][1]);
			if (dir.m_y > 0.25f) {
				Vector pos = m_footContactPos;
				pos.m_y += 0.2f;
				gTheGameManager.m_pEffectsManager->m_pFlameTrails->DropTrail(pos, dir, m_pPhysicsObject, 1);
			}
		}
		else {
			m_runAnimSpeed = m_runAnimSpeed - p_time * 5.0f;
			if (m_runAnimSpeed < cLegoMiniFig::m_FigRunSpeedDefault) {
				m_runAnimSpeed = cLegoMiniFig::m_FigRunSpeedDefault;
			}
		}

		anim->SetManualSpeed(1, m_runAnimSpeed);
		anim->SetManualSpeed(2, m_runAnimSpeed);
		anim->SetManualSpeed(3, m_runAnimSpeed);
		m_body->MoveWalkerSkeleton(((g_unk0x531b3c + cLegoMiniFig::m_FigRunSpeedDefault) / (g_unk0x531b3c + m_runAnimSpeed)) * 5.0f, 1);
		if (m_runAmount > 0.05f) {
			m_body->ProcessFootsteps(1);
		}
		break;
	}
	case tMiniFigRunBlend:
		m_runBlend = p_time * 3.0f + m_runBlend;
		anim->SetManualBlend(m_runBlend);
		if (m_runBlend > 1.0f) {
			anim->InitAnimIDIntoSlot(m_runLoopAnim, 1);
			anim->InitAnimIDIntoSlot(m_runLeftAnim, 2);
			anim->InitAnimIDIntoSlot(m_runRightAnim, 3);
			anim->SetManualParameters(1, cLegoMiniFig::m_FigRunSpeedDefault, 0.0f, 0);
			anim->SetManualParameters(2, cLegoMiniFig::m_FigRunSpeedDefault, 0.0f, 0);
			anim->SetManualParameters(3, cLegoMiniFig::m_FigRunSpeedDefault, 0.0f, 0);
			anim->SetManualBlend(1.0f);
			m_runState = tMiniFigRunRunning;
			m_runBlend = 0.0f;
			m_body->m_physicsGroup = m_racer->m_physicsGroup + 1;
		}
		break;
	}

	PositionFigHead();
	MakeTheMiniFigLookSomewhereInteresting();
}

// FUNCTION: LEGORACERS2 0x450c10
void cLegoMiniFig::ModeInitNoAnimation()
{
	m_state = tMiniFigModeNoAnimation;
	cCollisionSystem::DisableCollisions(m_body->GetCollisionObject());
}

// FUNCTION: LEGORACERS2 0x450c30
void cLegoMiniFig::ModeInitStanding()
{
	m_state = tMiniFigModeStanding;
	cAnimMaster* anim = m_body->m_pAnimMaster;
	anim->m_mode = 1;
	anim->InitAnimIntoSlot("IDLE_LOOP", 0);
	anim->InitAnimIntoSlot("IDLE_LOOP", 1);
	anim->InitAnimIntoSlot("IDLE_LOOP", 2);
	anim->SetManualParameters(0, 1.0f, 0.0f, 0);
	anim->SetManualParameters(1, 1.0f, 1.0f, 0);
	anim->SetManualBlend(1.0f);
	cCollisionSystem::EnableCollisions(m_body->GetCollisionObject());
	m_body->FUN_inline_SyncMobile();
	m_body->GetControl().SetPhysicsSleep(1);
	m_body->SetForwardDirFromQuat(m_startRot);
}

// FUNCTION: LEGORACERS2 0x450d10
void cLegoMiniFig::ModeStanding(float p_time)
{
	PositionFigHead();
	if (gTheGameManager.m_gameState == tGSBonus) {
		int value = gTheGameManager.m_pBonusGameManager->m_state;
		if (gpRaceData->m_worldID == tWorldSandyBay && m_racer == 0) {
			if (value == tBonusStatePressWhenReady || value == tBonusStateActive) {
				m_body->MoveWalkerSkeleton(1.0f, 1);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x450d60
void cLegoMiniFig::MakeTheMiniFigLookSomewhereInteresting()
{
	m_body->HeadOverride(0);
	if (gTheGameManager.m_gameState == tGSFoyer) {
		Vector target;
		if (gTheGameManager.m_pFoyerManager->GetTargetPos(target)) {
			m_body->FUN_inline_SetHeadTarget(target);
			m_body->HeadOverride(1);
		}
	}
	else if (gTheGameManager.m_gameState == tGSRace) {
		cCheckPointObjectInfo* link = m_racer->m_raceProgress;
		if (link) {
			int index = link->NearestCPIndex;
			cRaceManager* tracks = gTheGameManager.m_pRaceManager;
			if (!index) {
				index = tracks->m_checkPointSupervisor->m_start;
			}

			Vector* trackPos = &tracks->m_checkPointSupervisor->m_checkPoints[index - 1]->GetGateCentre();
			Vector target = *trackPos;
			m_body->HeadOverride(1);
			m_body->FUN_inline_SetHeadTarget(target);
		}
	}
}

// FUNCTION: LEGORACERS2 0x450e40
int cLegoMiniFig::SpecialCameraControl(cCamera* p_camera, int& p_result)
{
	m_racer->ProcessNormalRacerCamera(p_camera, p_result, 6.0f, 1.0f);
	return 1;
}

// FUNCTION: LEGORACERS2 0x450e70
void cLegoMiniFig::SetupLegodudeFootsteps()
{
	cLegoSkeleton* body = m_body;
	float volume = 0.5f;
	sSkelFootsteps* steps = &body->m_footsteps;
	steps->m_on = 1;
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	String24* owner = &m_body->m_name;
	static sInitSoundEffect Step1("MFStep1", "game data\\sounds\\footstep\\grass04.vag", *owner);
	static sInitSoundEffect Step2("MFStep2", "game data\\sounds\\footstep\\grass05.vag", *owner);
	sound->SfxAddSound(&Step1, m_body, 0);
	sound->SfxAddSound(&Step2, m_body, 0);
	steps->m_voices[0] = sound->SfxGetSound(m_body, &String24("MFStep1"));
	steps->m_voices[1] = sound->SfxGetSound(m_body, &String24("MFStep2"));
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
	steps->m_steps[0].m_frame = 6.0f;
	steps->m_steps[0].m_unk0x04 = 0;
	steps->m_steps[0].m_voiceIndex = 0;
	steps->m_steps[1].m_frame = 16.0f;
	steps->m_steps[1].m_unk0x04 = 0;
	steps->m_steps[1].m_voiceIndex = 1;
}

// FUNCTION: LEGORACERS2 0x451210
void cLegoMiniFig::ShutdownFootsteps()
{
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	sSkelFootsteps* steps = &m_body->m_footsteps;
	sound->SfxRemoveSound(steps->m_voices[1]);
	sound->SfxRemoveSound(steps->m_voices[0]);
}

// FUNCTION: LEGORACERS2 0x451250
void cLegoMiniFig::SetForcedTexture(cTextureBlend& p_texture)
{
	m_forcedTexture = p_texture;
}

// FUNCTION: LEGORACERS2 0x451270
void cLegoMiniFig::SetForcedMaterial(int p_material)
{
	m_forcedMaterial = p_material;
}

// FUNCTION: LEGORACERS2 0x451280
void cLegoMiniFig::ResetForcedTexture()
{
	m_forcedTexture.m_effect = -1;
}

// FUNCTION: LEGORACERS2 0x451290
void cLegoMiniFig::ResetForcedMaterial()
{
	m_forcedMaterial = -1;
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

// FUNCTION: LEGORACERS2 0x4512a0
void cLegoMiniFig::InitialiseShield()
{
	cMaterialProps desc;
	desc.m_diffuse = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	desc.m_emissive = sMaterialColourValue(1.0f, 1.0f, 1.0f, 1.0f);
	desc.m_ambient = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	desc.m_specular = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	desc.m_power = 0.0f;
	desc.m_transparency = 0.5f;
	desc.m_transparencyType = tAdditiveAlpha;
	desc.SetAnimName("SHIELD");
	m_shieldMaterial = gpRenderer->LoadMaterial(desc, 1);
	m_shieldTexture = gpRenderer->LoadTexture("game data\\common\\textures\\shield\\shield.tga", tMapTypeSpecular, -1, 1, 1);
	m_shieldTime = 0.0f;
	m_shieldDuration = 0.0f;
	gTheGameManager.AddToShieldAnimator(m_head->m_pRenderObject, 0);
	gTheGameManager.AddToShieldAnimator(m_body->m_pRenderObject, 0);
}

// FUNCTION: LEGORACERS2 0x4513f0
void cLegoMiniFig::ShutdownShield()
{
	gTheGameManager.RemoveFromShieldAnimator(m_body->m_pRenderObject);
	gTheGameManager.RemoveFromShieldAnimator(m_head->m_pRenderObject);
	gpRenderer->UnloadTexture(m_shieldTexture, 1);
	gpRenderer->UnloadMaterial(m_shieldMaterial);
}

// FUNCTION: LEGORACERS2 0x451440
void cLegoMiniFig::UpdateShield()
{
	if (m_shieldTime > 0.0f) {
		if (cEventList::m_bAnyScriptActive != 1) {
			float alpha;
			if (m_shieldDuration - 0.2f < m_shieldTime) {
				alpha = 1.0f - (m_shieldDuration - m_shieldTime) * 5.0f;
			}
			else {
				float fadeStart = m_shieldDuration - 2.0f;
				if (fadeStart < m_shieldTime) {
					alpha = 0.0f;
				}
				else {
					alpha = (fadeStart - m_shieldTime) / fadeStart;
				}
			}

			gTheGameManager.SetShieldAnimator(m_head->m_pRenderObject, alpha);
			gTheGameManager.SetShieldAnimator(m_body->m_pRenderObject, alpha);
			m_shieldTime = m_shieldTime - cAtomPhysics::Physics30FPSRatio * 0.033333335f;
			if (m_shieldTime >= 0.0f) {
				return;
			}

			m_shieldTime = 0.0f;
		}

		ResetForcedTexture();
		ResetForcedMaterial();
	}
}

// FUNCTION: LEGORACERS2 0x451540
void cLegoMiniFig::TriggerShield(float p_duration)
{
	if (cEventList::m_bAnyScriptActive != 1 && m_shieldTime <= 0.0f) {
		cTextureBlend id;
		id.m_effect = 1;
		id.m_textureIndex = (short) m_shieldTexture;
		id.m_coordIndex = 0;
		id.m_tilingInfo = 0;
		SetForcedTexture(id);
		SetForcedMaterial(m_shieldMaterial);
		UpdateShield();
		m_shieldTime = p_duration;
		m_shieldDuration = p_duration;
	}
}

// cAtomPhysics::`scalar deleting destructor' (0x451600) is an ICF fold group: paired through the fold pin in
// third_party/strmbase/library_folds.txt (tools/foldsyms.py), whichever copy the linker keeps.

// The sparks spawner and the pointer the callbacks use. Its cAtomPhysics is initialised by 0x4515c0 and destroyed
// by 0x451630.
// GLOBAL: LEGORACERS2 0x56f638
cLegoCollisionEffects gLegoCollisionEffects;

// GLOBAL: LEGORACERS2 0x5430f8
cLegoCollisionEffects* gpLegoCollisionEffects = &gLegoCollisionEffects;

// FUNCTION: LEGORACERS2 0x451640
void cLegoSkeleton::CollisionEffectCallBack(cCollisionInfo* p_contact_arg)
{
	sMiniFigContact* contact = (sMiniFigContact*) p_contact_arg;
	if (cEventList::m_bAnyScriptActive == 0) {
		cMobilePhysics* mine = contact->m_mobileA;
		sPhysicalSurfaceProps params;
		cMobilePhysics* other = contact->m_mobileB;
		if (other == (cMobilePhysics*) cObject::m_pPhysicsObject) {
			mine = other;
			other = contact->m_mobileA;
		}

		Vector point = contact->m_relPos;
		Vector* pos = mine->GetPos();
		point.m_x = point.m_x + pos->m_x;
		point.m_y = point.m_y + pos->m_y;
		point.m_z = point.m_z + pos->m_z;
		other->GetSurfacePropsAtPos(params, point, 1.0f);
		Vector* normal = &contact->m_impact;
		gpLegoCollisionEffects->SpawnSparks(&point, normal->GetLength(), params.m_colour, params.m_effectScale);
		if (m_miniFig) {
			if (other->IsMobile(0)
				&& normal->m_z * contact->m_unk0x0c.m_z + normal->m_y * contact->m_unk0x0c.m_y + contact->m_unk0x0c.m_x * normal->m_x
					< -10.0f) {
				m_miniFig->TriggerShield(5.0f);
			}

			if (contact->m_relPos.m_y < g_unk0x531c8c) {
				Vector contactPos = *contact->m_mobileA->GetPos();
				cLegoMiniFig* owner = m_miniFig;
				contactPos.m_x += contact->m_relPos.m_x;
				contactPos.m_y += contact->m_relPos.m_y;
				contactPos.m_z += contact->m_relPos.m_z;
				owner->m_footContactPos = contactPos;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x451800
void cLegoSkeleton::SetFeedback(float p_speed)
{
	if (m_miniFig) {
		cLegoRacer* car = m_miniFig->m_racer;
		if (car && car->m_racerControl == tRacerControlHuman) {
			cController* record = gpControlInterface->GetController(car, 0, 0, 1);
			if (record) {
				cInputDevice* device = record->GetRealDevice();
				if (device && device->IsAForceFeedbackDevice()) {
					device->ApplySpring(0.5f);
					device->ApplyFriction(0.0f);
					cLegoRacer* owner = m_miniFig->m_racer;
					cInputDevice* effect = owner->m_forceFeedback.m_device;
					if (effect) {
						if (owner->m_rageBoost <= 0.0f) {
							effect->RemoveSinePeriodic();
							owner->m_forceFeedback.m_sinePlaying = 0;
							return;
						}

						if (!owner->m_forceFeedback.m_sinePlaying) {
							effect->ApplySinePeriodic(100.0f, 0.5f);
							owner->m_forceFeedback.m_sinePlaying = 1;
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
	if (!m_contactObject) {
		cLegoRacer* car = m_miniFig->m_racer;
		if (car && m_miniFig->m_state == tMiniFigModeOnFoot) {
			car->m_surface.FUN_inline_ResetGrip();
			car = m_miniFig->m_racer;
			if (car) {
				Vector* velocity = &((cGeneralMobile*) car->GetCurrentMobile())->GetVel();
				float speed = (float) sqrt(velocity->GetLengthSquared());
				SetFeedback(speed * g_mpsToMph);
			}
		}
	}

	return cWalkerSkeleton::UpdatePhysics();
}

// FUNCTION: LEGORACERS2 0x451960
void cLegoSkeleton::ProcessMessage(String24& p_name, void* p_value_arg)
{
	int* p_value = (int*) p_value_arg;
	if (p_name == g_pitSurfaceContact) {
		m_miniFig->m_racer->HitThePits(*(float*) p_value);
	}
	else if (p_name == g_hitAPickup) {
	}
	else if (p_name == LRMSG_HitRacer) {
		cLegoRacer* car = m_miniFig->m_racer;
		if (car) {
			car->ProcessMessage(LRMSG_HitRacer, p_value);
		}
	}
	else if (p_name == g_hitAGoldenBrick) {
		m_miniFig->m_racer->ProcessMessage(g_hitAGoldenBrick, p_value);
	}
	else if (p_name == g_hitABonusVortex) {
		m_miniFig->m_racer->ProcessMessage(g_hitABonusVortex, p_value);
	}
}

// Empty on PC (PS2 has a body); the linker shared it with the other empty `ret 4` functions.
// FUNCTION: LEGORACERS2 0x4ef550 FOLDED
void cLegoMiniFig::ModeNoAnimation(float)
{
}
