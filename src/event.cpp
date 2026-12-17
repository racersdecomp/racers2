#include "speedconv.h"
#include "event.h"
#include "foyer.h"
#include "cutscene.h"


#include "gamestatics.h"
#include "localisation.h"
#include "smokeparticles.h"
#include "effectsmanager.h"
#include "unk679e34.h"
#include "unk0x684.h"
#include "gamemanager.h"
#include "secondaryfxmanager.h"
#include "voiceplayer.h"

// Static initialisers: 0x480370 (2 pi, maths.h), 0x480390 / 0x4803b0 / 0x4803e0 (gamestatics.h).

// FUNCTION: LEGORACERS2 0x480400
cSoundEvent::cSoundEvent(sInitSoundEvent& p_desc) : cScriptedEvent(tEventSound, p_desc), m_soundIndex(p_desc.m_soundIndex)
{
}

// FUNCTION: LEGORACERS2 0x480430
void cSoundEvent::Execute()
{
	m_list->StartSound(m_soundIndex);
}

// FUNCTION: LEGORACERS2 0x480440
sInitCinematicEvent::sInitCinematicEvent()
{
	m_kind = 0;
	m_zoomMode = 1;
	m_firstObject = 0;
	m_secondObject = 0;
	m_maxDuration = 0;
	m_startOffset.m_x = 0;
	m_startOffset.m_y = 0;
	m_startOffset.m_z = 0;
	m_endOffset.m_x = 0;
	m_endOffset.m_y = 0;
	m_endOffset.m_z = 0;
	m_offset.m_x = 0;
	m_offset.m_y = 0;
	m_offset.m_z = 0;
	m_trackingRate = 16.0f;
}

// FUNCTION: LEGORACERS2 0x480480
cCinematicEvent::cCinematicEvent(sInitCinematicEvent& p_desc)
	: cScriptedEvent(tEventCinematic, p_desc), m_shot(cCinematicOperator::m_ClearShot), m_firstObject(p_desc.m_firstObject), m_secondObject(p_desc.m_secondObject),
	  m_ownsFirstPath(0), m_ownsSecond(0)
{
	m_shot.m_kind = p_desc.m_kind;
	m_shot.m_zoomMode = p_desc.m_zoomMode;
	m_shot.m_zoomValue = p_desc.m_zoomValue;
	m_shot.m_maxDuration = p_desc.m_maxDuration;
	m_shot.m_startOffset = p_desc.m_startOffset;
	m_shot.m_endOffset = p_desc.m_endOffset;
	m_shot.m_offset = p_desc.m_offset;
	m_shot.m_startMode = p_desc.m_startMode;
	m_shot.m_trackingRate = p_desc.m_trackingRate;
}

// FUNCTION: LEGORACERS2 0x480540
void cCinematicEvent::Execute()
{
	cCinematicDirector* camera = cCinematicDirector::Instance();
	int v = gpRaceData->m_racerData[m_list->m_racer->m_racerID].m_camera;
	if (m_firstObject < 0xc) {
		m_shot.m_lookAtTarget = (cGeneralMobile*) m_list->GetActorSkeleton(m_firstObject);
	}

	if (m_secondObject < 0xc) {
		m_shot.m_followTarget = (cGeneralMobile*) m_list->GetActorSkeleton(m_secondObject);
	}

	camera->SetViewportShot(v, m_shot);
}

// FUNCTION: LEGORACERS2 0x4805d0
void cCinematicEvent::Initialise()
{
	if (m_shot.m_maxDuration == 0.0f) {
		m_shot.m_maxDuration = m_list->GetNextEventTime(m_time, 1) - m_time;
	}

	m_shot.m_minDuration = m_shot.m_maxDuration;

	switch (m_shot.m_kind) {
	case tShotFixedStatic:
	case tShotFixedObject:
	case tShotFixedPath:
		m_shot.m_camera = (cCinematicCamera*) m_firstObject;
		break;
	case tShotObjectStatic:
	case tShotObjectObject:
	case tShotObjectPath:
		if (m_firstObject > 0xc) {
			m_shot.m_lookAtTarget = ((cObject*) m_firstObject)->m_pPhysicsObject;
		}
		break;
	case tShotPathStatic:
	case tShotPathObject:
	case tShotPathPath:
		m_shot.m_spline = MakePath((cObject*) m_firstObject);
		m_ownsFirstPath = 1;
		m_shot.m_camera = (cCinematicCamera*) gpNULLCamera;
		break;
	}

	switch (m_shot.m_kind) {
	case tShotFixedStatic:
		m_shot.m_kind = tShotFixedObject;
		m_shot.m_followTarget = MakePhysics((cObject*) m_secondObject);
		m_ownsSecond = 1;
		return;
	case tShotPathStatic:
		m_shot.m_kind = tShotPathObject;
		m_shot.m_followTarget = MakePhysics((cObject*) m_secondObject);
		m_ownsSecond = 1;
		return;
	case tShotFixedObject:
	case tShotObjectObject:
	case tShotPathObject:
		if (m_secondObject > 0xc) {
			m_shot.m_followTarget = ((cObject*) m_secondObject)->m_pPhysicsObject;
			return;
		}
		break;
	case tShotFixedPath:
	case tShotObjectPath:
	case tShotPathPath:
		m_shot.m_lookAtSpline = MakePath((cObject*) m_secondObject);
		m_ownsSecond = 1;
		break;
	}
}

// One-expression placement description (b45 / b49 a): the rotation's vector part is a zero vector
// temporary copied in by struct copy (orig: three zero stores into a frame temporary never read back).



// FUNCTION: LEGORACERS2 0x4806f0
cAtomPhysics* cCinematicEvent::MakePhysics(cObject* p_object)
{
	if (p_object != 0) {
		sPlacementDesc desc(((cPositionalObj*) p_object)->m_pos, Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0.0f, 0.0f, 0);
		return new cAtomPhysics(p_object, &desc);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4807d0
cEventBuffer* cCinematicEvent::MakePath(cObject* p_a)
{
	cEventBuffer* buffer = new cEventBuffer;
	buffer->SetSpline((cSpline*) p_a);
	return buffer;
}

// FUNCTION: LEGORACERS2 0x480800
void cCinematicEvent::Shutdown()
{
	if (m_shot.m_lookAtSpline && m_ownsSecond) {
		if (m_shot.m_lookAtSpline) {
			delete m_shot.m_lookAtSpline;
		}
	}

	if (m_shot.m_followTarget && m_ownsSecond) {
		if (m_shot.m_followTarget) {
			delete m_shot.m_followTarget;
		}
	}

	if (m_shot.m_spline && m_ownsFirstPath) {
		if (m_shot.m_spline) {
			delete m_shot.m_spline;
		}
	}
}

// FUNCTION: LEGORACERS2 0x480860
void cCinematicEvent::Stretch(float p_scale)
{
	m_shot.m_minDuration = p_scale * m_shot.m_minDuration;
	m_shot.m_maxDuration = p_scale * m_shot.m_maxDuration;
}

// FUNCTION: LEGORACERS2 0x480880
cTextBoxEvent::cTextBoxEvent(sInitTextBoxEvent& p_desc)
	: cScriptedEvent(tEventTextBox, p_desc), m_speaker(p_desc.m_speaker), m_name(p_desc.m_name),
	  m_duration(p_desc.m_duration)
{
}

// FUNCTION: LEGORACERS2 0x4808d0
void cTextBoxEvent::Initialise()
{
	if (m_duration < 0.0f) {
		m_duration = m_list->GetNextEventTime(m_time, 2) - m_duration;
	}

	cLocalisationStringsManager* table = g_overlayManager.m_pLocalisationManager;
	float f = gTheGameManager.m_pTextBoxManager->ResetTextBoxCharTime();
	wchar_t* out;
	table->GetString(m_name, out);
	f = mywcslen(out) * f;
	if (m_duration - 0.5f < f) {
		f = f + 0.5f;
		m_list->PushEvents(m_duration + m_time, f - m_duration);
		m_list->StretchEvents(m_time, m_time + m_duration, f + m_time);
		m_duration = f;
	}
}

// FUNCTION: LEGORACERS2 0x4809b0
void cTextBoxEvent::Execute()
{
	if (m_speaker == tNPCTypeNone) {
		m_speaker = tNPCTypePlayer1;
	}

	gTheGameManager.m_pNPCTextManager->StartNPCText((eNPCType) m_speaker, m_name, m_duration, 0);
}

// FUNCTION: LEGORACERS2 0x4809e0
cAnimationEvent::cAnimationEvent(sInitAnimationEvent& p_desc)
	: cScriptedEvent(tEventAnimation, p_desc), m_actor(p_desc.m_actor), m_name(p_desc.m_name),
	  m_duration(p_desc.m_duration), m_speed(p_desc.m_speed)
{
}

// FUNCTION: LEGORACERS2 0x480a30
void cAnimationEvent::Execute()
{
	m_actor->SetNextAnim(m_name, m_speed, m_duration);
}

// FUNCTION: LEGORACERS2 0x480a50
void cAnimationEvent::Stretch(float p_scale)
{
	m_duration = p_scale * m_duration;
	m_speed = m_speed / p_scale;
}

// FUNCTION: LEGORACERS2 0x480a70
cExpressionEvent::cExpressionEvent(sInitExpressionEvent& p_desc) : cScriptedEvent(tEventExpression, p_desc), m_actor(p_desc.m_actor), m_expression(p_desc.m_expression), m_length(p_desc.m_length)
{
}

// FUNCTION: LEGORACERS2 0x480ab0
void cExpressionEvent::Execute()
{
	m_actor->SetNextExpression(m_expression, m_length);
}

// FUNCTION: LEGORACERS2 0x480ad0
void cExpressionEvent::Stretch(float p_scale)
{
	m_length = p_scale * m_length;
}

// FUNCTION: LEGORACERS2 0x480ae0
cActorPositionEvent::cActorPositionEvent(sInitActorPositionEvent& p_desc) : cScriptedEvent(tEventActorPosition, p_desc), m_actor(p_desc.m_actor), m_marker(p_desc.m_marker)
{
}

// FUNCTION: LEGORACERS2 0x480b20
void cActorPositionEvent::Execute()
{
	m_actor->SetPosition(m_marker->m_pos);
	m_actor->SetOrientation(m_marker->m_rot);
}

// FUNCTION: LEGORACERS2 0x480b50
cActorMotionEvent::cActorMotionEvent(sInitActorMotionEvent& p_desc) : cScriptedEvent(tEventActorMotion, p_desc), m_actor(p_desc.m_actor), m_spline(p_desc.m_spline)
{
}

// FUNCTION: LEGORACERS2 0x480b90
void cActorMotionEvent::Execute()
{
	m_actor->StartMotion(m_spline);
}

// FUNCTION: LEGORACERS2 0x480ba0
cActorLinkEvent::cActorLinkEvent(sInitActorLinkEvent& p_desc) : cScriptedEvent(tEventActorLink, p_desc), m_actor(p_desc.m_actor), m_mobile(p_desc.m_mobile), m_offset(p_desc.m_offset)
{
}

// FUNCTION: LEGORACERS2 0x480bf0
void cActorLinkEvent::Execute()
{
	m_actor->LinkToMobile(m_mobile, m_offset);
}

// FUNCTION: LEGORACERS2 0x480c10
cYesNoEvent::cYesNoEvent(sInitScriptedEvent& p_desc) : cScriptedEvent(tEventYesNo, p_desc)
{
}

// FUNCTION: LEGORACERS2 0x480c40
void cYesNoEvent::Execute()
{
	m_list->EnterYesNoState();
}

// FUNCTION: LEGORACERS2 0x480c50
cScreenFadeEvent::cScreenFadeEvent(sInitScreenFadeEvent& p_desc) : cScriptedEvent(tEventScreenFade, p_desc), m_fadeDirection(p_desc.m_fadeDirection)
{
}

// FUNCTION: LEGORACERS2 0x480c80
void cScreenFadeEvent::Execute()
{
	gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(m_fadeDirection, 0);
}

// FUNCTION: LEGORACERS2 0x480ca0
cCameraShakeEvent::cCameraShakeEvent(sInitScriptedEvent& p_desc) : cScriptedEvent(tEventCameraShake, p_desc)
{
}

// FUNCTION: LEGORACERS2 0x480cd0
void cCameraShakeEvent::Execute()
{
	gTheGameManager.m_pEffectsManager->m_pCameraShaker->StartGlobalShake(1.0f, 10.0f, 0);
}

// FUNCTION: LEGORACERS2 0x480cf0
cSpinnerEvent::cSpinnerEvent(sInitSpinnerEvent& p_desc) : cScriptedEvent(tEventSpinner, p_desc), m_spinner(p_desc.m_spinner), m_speed(p_desc.m_speed)
{
}

// FUNCTION: LEGORACERS2 0x480d30
void cSpinnerEvent::Execute()
{
	cSpinner* mobile = m_spinner;
	float v = m_speed;
	mobile->m_speed = v;
	mobile->CalculateRotationQuat();
}

// FUNCTION: LEGORACERS2 0x480d40
cMobileMotionEvent::cMobileMotionEvent(sInitMobileMotionEvent& p_desc) : cScriptedEvent(tEventMobileMotion, p_desc), m_linker(p_desc.m_linker), m_mobile(p_desc.m_mobile), m_spline(p_desc.m_spline), m_unk0x1c(p_desc.m_flag), m_duration(p_desc.m_duration)
{
}

// FUNCTION: LEGORACERS2 0x480d90
void cMobileMotionEvent::Execute()
{
	m_list->StartSplineLinker(m_linker, m_mobile, m_spline, m_unk0x1c, m_duration);
}

// FUNCTION: LEGORACERS2 0x480db0
void cMobileMotionEvent::Stretch(float p_scale)
{
	m_duration = m_duration / p_scale;
}

// FUNCTION: LEGORACERS2 0x480dc0
cMobilePositionEvent::cMobilePositionEvent(sInitMobilePositionEvent& p_desc) : cScriptedEvent(tEventMobilePosition, p_desc), m_mobile(p_desc.m_mobile), m_marker(p_desc.m_marker)
{
}

// FUNCTION: LEGORACERS2 0x480e00
void cMobilePositionEvent::Execute()
{
	m_mobile->SetPos(m_marker->m_pos);
	m_mobile->SetRot(m_marker->m_rot);
	cObjectControl& flags = m_mobile->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags.SetPhysicsSleep(1);

	cCollisionSystem::DisableCollisions((cCollisionObject*) m_mobile->GetCollisionObject());
}

// FUNCTION: LEGORACERS2 0x480e50
cJibberEvent::cJibberEvent(sInitJibberEvent& p_desc) : cScriptedEvent(tEventJibber, p_desc), m_jibber(p_desc.m_jibber)
{
}

// FUNCTION: LEGORACERS2 0x480e80
void cJibberEvent::Execute()
{
	gTheGameManager.m_pNPCTextManager->m_unk0x6c = (eTextBoxJibberFlags) m_jibber;
}

// FUNCTION: LEGORACERS2 0x480e90
cRenderSleepEvent::cRenderSleepEvent(sInitRenderSleepEvent& p_desc) : cScriptedEvent(tEventRenderSleep, p_desc), m_object(p_desc.m_object), m_renderSleep(p_desc.m_renderSleep)
{
}

// FUNCTION: LEGORACERS2 0x480ed0
void cRenderSleepEvent::Execute()
{
	cObjectControl& render = m_object->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	render.SetRenderSleep(m_renderSleep != 0);
	cObjectControl& update = m_object->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	update.SetUpdateSleep(m_renderSleep != 0);
}

// FUNCTION: LEGORACERS2 0x480f40
cSmokeEvent::cSmokeEvent(sInitSmokeEvent& p_desc) : cScriptedEvent(tEventSmoke, p_desc), m_marker(p_desc.m_marker)
{
}

// FUNCTION: LEGORACERS2 0x480f70
void cSmokeEvent::Execute()
{
	gTheGameManager.m_pEffectsManager->m_pFXCarSmoke->MakeSmokeCloud(m_marker->m_pos);
}

// FUNCTION: LEGORACERS2 0x480f90
cSparkyMenuEvent::cSparkyMenuEvent(sInitScriptedEvent& p_desc) : cScriptedEvent(tEventSparkyMenu, p_desc)
{
}

// FUNCTION: LEGORACERS2 0x480fc0
void cSparkyMenuEvent::Execute()
{
	m_list->EnterSparkyMenuState();
}

// FUNCTION: LEGORACERS2 0x480fd0
cMobileFadeEvent::cMobileFadeEvent(sInitMobileFadeEvent& p_desc) : cScriptedEvent(tEventMobileFade, p_desc), m_object(p_desc.m_object), m_fading(p_desc.m_fading)
{
}

// FUNCTION: LEGORACERS2 0x481010
void cMobileFadeEvent::Execute()
{
	m_object->SetFading(m_fading);
}
