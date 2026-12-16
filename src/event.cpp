#include "speedconv.h"
#include "event.h"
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
cSoundEvent::cSoundEvent(sEventDesc* p_desc) : cEvent(tEventSound, p_desc), m_unk0x10(p_desc->m_unk0x08)
{
}

// FUNCTION: LEGORACERS2 0x480430
void cSoundEvent::Execute()
{
	m_list->StartSound(m_unk0x10);
}

// FUNCTION: LEGORACERS2 0x480440
sEventDesc* sEventDesc::FUN_00480440()
{
	m_unk0x08 = 0;
	m_unk0x0c = 1;
	m_unk0x14 = 0;
	m_unk0x18 = 0;
	m_unk0x1c = 0;
	m_unk0x24.m_x = 0;
	m_unk0x24.m_y = 0;
	m_unk0x24.m_z = 0;
	m_unk0x30.m_x = 0;
	m_unk0x30.m_y = 0;
	m_unk0x30.m_z = 0;
	m_unk0x3c.m_x = 0;
	m_unk0x3c.m_y = 0;
	m_unk0x3c.m_z = 0;
	m_unk0x48 = 16.0f;
	return this;
}

// FUNCTION: LEGORACERS2 0x480480
cCinematicEvent::cCinematicEvent(sEventDesc& p_desc)
	: cEvent(tEventCinematic, &p_desc), m_shot(), m_unk0x6c(p_desc.m_unk0x14), m_unk0x70(p_desc.m_unk0x18),
	  m_unk0x74(0), m_unk0x78(0)
{
	m_shot.m_kind = p_desc.m_unk0x08;
	m_shot.m_unk0x08 = p_desc.m_unk0x0c;
	m_shot.m_unk0x0c = p_desc.m_unk0x10;
	m_shot.m_unk0x58 = p_desc.m_unk0x1c;
	m_shot.m_unk0x1c = p_desc.m_unk0x24;
	m_shot.m_unk0x28 = p_desc.m_unk0x30;
	m_shot.m_unk0x3c = p_desc.m_unk0x3c;
	m_shot.m_unk0x18 = p_desc.m_unk0x20;
	m_shot.m_unk0x38 = p_desc.m_unk0x48;
}

// FUNCTION: LEGORACERS2 0x480540
void cCinematicEvent::Execute()
{
	cCinematicDirector* camera = cCinematicDirector::Instance();
	int v = gpRaceData->m_racerData[m_list->m_unk0x60->m_unk0x58].m_camera;
	if (m_unk0x6c < 0xc) {
		cEventObject* o = (cEventObject*) m_list->GetActorSkeleton(m_unk0x6c);
		m_shot.m_unk0x14 = o ? &o->m_pos : 0;
	}

	if (m_unk0x70 < 0xc) {
		cEventObject* o = (cEventObject*) m_list->GetActorSkeleton(m_unk0x70);
		m_shot.m_unk0x34 = o ? &o->m_pos : 0;
	}

	camera->SetViewportShot(v, (sCineEntry&) m_shot);
}

// FUNCTION: LEGORACERS2 0x4805d0
void cCinematicEvent::Initialise()
{
	if (m_shot.m_unk0x58 == 0.0f) {
		m_shot.m_unk0x58 = m_list->GetNextEventTime(m_time, 1) - m_time;
	}

	m_shot.m_unk0x54 = m_shot.m_unk0x58;

	switch (m_shot.m_kind) {
	case tShotFixedStatic:
	case tShotFixedObject:
	case tShotFixedPath:
		m_shot.m_unk0x50 = (void*) m_unk0x6c;
		break;
	case tShotObjectStatic:
	case tShotObjectObject:
	case tShotObjectPath:
		if (m_unk0x6c > 0xc) {
			m_shot.m_unk0x14 = ((cObject*) m_unk0x6c)->m_pPhysicsObject;
		}
		break;
	case tShotPathStatic:
	case tShotPathObject:
	case tShotPathPath:
		m_shot.m_unk0x48 = MakePath((cObject*) m_unk0x6c);
		m_unk0x74 = 1;
		m_shot.m_unk0x50 = gpNULLCamera;
		break;
	}

	switch (m_shot.m_kind) {
	case tShotFixedStatic:
		m_shot.m_kind = tShotFixedObject;
		m_shot.m_unk0x34 = MakePhysics((cObject*) m_unk0x70);
		m_unk0x78 = 1;
		return;
	case tShotPathStatic:
		m_shot.m_kind = tShotPathObject;
		m_shot.m_unk0x34 = MakePhysics((cObject*) m_unk0x70);
		m_unk0x78 = 1;
		return;
	case tShotFixedObject:
	case tShotObjectObject:
	case tShotPathObject:
		if (m_unk0x70 > 0xc) {
			m_shot.m_unk0x34 = ((cObject*) m_unk0x70)->m_pPhysicsObject;
			return;
		}
		break;
	case tShotFixedPath:
	case tShotObjectPath:
	case tShotPathPath:
		m_shot.m_unk0x4c = MakePath((cObject*) m_unk0x70);
		m_unk0x78 = 1;
		break;
	}
}

// One-expression placement description (b45 / b49 a): the rotation's vector part is a zero vector
// temporary copied in by struct copy (orig: three zero stores into a frame temporary never read back).



// FUNCTION: LEGORACERS2 0x4806f0
cAtomPhysics* cCinematicEvent::MakePhysics(cObject* p_object)
{
	if (p_object != 0) {
		sPlacementDesc desc(((cEventObject*) p_object)->m_pos, Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0.0f, 0.0f, 0);
		return new cAtomPhysics(p_object, &desc);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4807d0
cEventBuffer* cCinematicEvent::MakePath(cObject* p_a)
{
	cEventBuffer* buffer = new cEventBuffer;
	buffer->SetSpline((cObject*) p_a);
	return buffer;
}

// FUNCTION: LEGORACERS2 0x480800
void cCinematicEvent::Shutdown()
{
	if (m_shot.m_unk0x4c && m_unk0x78) {
		if (m_shot.m_unk0x4c) {
			delete (cEventBuffer*) m_shot.m_unk0x4c;
		}
	}

	if (m_shot.m_unk0x34 && m_unk0x78) {
		if (m_shot.m_unk0x34) {
			delete (cShotTarget*) m_shot.m_unk0x34;
		}
	}

	if (m_shot.m_unk0x48 && m_unk0x74) {
		if (m_shot.m_unk0x48) {
			delete (cEventBuffer*) m_shot.m_unk0x48;
		}
	}
}

// FUNCTION: LEGORACERS2 0x480860
void cCinematicEvent::Stretch(float p_scale)
{
	m_shot.m_unk0x54 = p_scale * m_shot.m_unk0x54;
	m_shot.m_unk0x58 = p_scale * m_shot.m_unk0x58;
}

// FUNCTION: LEGORACERS2 0x480880
cTextBoxEvent::cTextBoxEvent(sEventDesc& p_desc)
	: cEvent(tEventTextBox, &p_desc), m_unk0x10(p_desc.m_unk0x08), m_name(*(String24*) &p_desc.m_unk0x0c),
	  m_unk0x2c(p_desc.m_unk0x24.m_x)
{
}

// FUNCTION: LEGORACERS2 0x4808d0
void cTextBoxEvent::Initialise()
{
	if (m_unk0x2c < 0.0f) {
		m_unk0x2c = m_list->GetNextEventTime(m_time, 2) - m_unk0x2c;
	}

	cLocalisationStringsManager* table = g_unk0x679b70;
	float f = gTheGameManager.m_pTextBoxManager->ResetTextBoxCharTime();
	int out;
	table->GetString(m_name, *(wchar_t**) &out);
	f = mywcslen((wchar_t*) out) * f;
	if (m_unk0x2c - 0.5f < f) {
		f = f + 0.5f;
		m_list->PushEvents(m_unk0x2c + m_time, f - m_unk0x2c);
		m_list->StretchEvents(m_time, m_time + m_unk0x2c, f + m_time);
		m_unk0x2c = f;
	}
}

// FUNCTION: LEGORACERS2 0x4809b0
void cTextBoxEvent::Execute()
{
	if (m_unk0x10 == -1) {
		m_unk0x10 = 0x3d;
	}

	gTheGameManager.m_pNPCTextManager->StartNPCText((eNPCType) m_unk0x10, m_name, m_unk0x2c, 0);
}

// FUNCTION: LEGORACERS2 0x4809e0
cAnimationEvent::cAnimationEvent(sEventDesc& p_desc)
	: cEvent(tEventAnimation, &p_desc), m_unk0x10((cEventActor*) p_desc.m_unk0x08), m_name(*(String24*) &p_desc.m_unk0x0c),
	  m_unk0x2c(p_desc.m_unk0x24.m_x), m_unk0x30(p_desc.m_unk0x24.m_y)
{
}

// FUNCTION: LEGORACERS2 0x480a30
void cAnimationEvent::Execute()
{
	m_unk0x10->SetNextAnim(m_name, m_unk0x30, m_unk0x2c);
}

// FUNCTION: LEGORACERS2 0x480a50
void cAnimationEvent::Stretch(float p_scale)
{
	m_unk0x2c = p_scale * m_unk0x2c;
	m_unk0x30 = m_unk0x30 / p_scale;
}

// FUNCTION: LEGORACERS2 0x480a70
cExpressionEvent::cExpressionEvent(sEventDesc& p_desc) : cEvent(tEventExpression, &p_desc), m_unk0x10((cEventActor*) p_desc.m_unk0x08), m_unk0x14(p_desc.m_unk0x0c), m_unk0x18(*(float*) &p_desc.m_unk0x10)
{
}

// FUNCTION: LEGORACERS2 0x480ab0
void cExpressionEvent::Execute()
{
	m_unk0x10->SetNextExpression(m_unk0x14, m_unk0x18);
}

// FUNCTION: LEGORACERS2 0x480ad0
void cExpressionEvent::Stretch(float p_scale)
{
	m_unk0x18 = p_scale * m_unk0x18;
}

// FUNCTION: LEGORACERS2 0x480ae0
cActorPositionEvent::cActorPositionEvent(sEventDesc& p_desc) : cEvent(tEventActorPosition, &p_desc), m_unk0x10((cEventActor*) p_desc.m_unk0x08), m_unk0x14((cEventObject*) p_desc.m_unk0x0c)
{
}

// FUNCTION: LEGORACERS2 0x480b20
void cActorPositionEvent::Execute()
{
	m_unk0x10->SetPosition(m_unk0x14->m_pos);
	m_unk0x10->SetOrientation(m_unk0x14->m_rot);
}

// FUNCTION: LEGORACERS2 0x480b50
cActorMotionEvent::cActorMotionEvent(sEventDesc& p_desc) : cEvent(tEventActorMotion, &p_desc), m_unk0x10((cEventActor*) p_desc.m_unk0x08), m_unk0x14((cSpline*) p_desc.m_unk0x0c)
{
}

// FUNCTION: LEGORACERS2 0x480b90
void cActorMotionEvent::Execute()
{
	m_unk0x10->StartMotion(m_unk0x14);
}

// FUNCTION: LEGORACERS2 0x480ba0
cActorLinkEvent::cActorLinkEvent(sEventDesc& p_desc) : cEvent(tEventActorLink, &p_desc), m_unk0x10((cEventActor*) p_desc.m_unk0x08), m_unk0x14(p_desc.m_unk0x0c), m_unk0x18(*(Vector*) &p_desc.m_unk0x10)
{
}

// FUNCTION: LEGORACERS2 0x480bf0
void cActorLinkEvent::Execute()
{
	m_unk0x10->LinkToMobile((cCamTarget*) m_unk0x14, m_unk0x18);
}

// FUNCTION: LEGORACERS2 0x480c10
cEvent0x5333dc::cEvent0x5333dc(sEventDesc& p_desc) : cEvent(8, &p_desc)
{
}

// FUNCTION: LEGORACERS2 0x480c40
void cEvent0x5333dc::Execute()
{
	m_list->EnterYesNoState();
}

// FUNCTION: LEGORACERS2 0x480c50
cScreenFadeEvent::cScreenFadeEvent(sEventDesc* p_desc) : cEvent(tEventScreenFade, p_desc), m_unk0x10(p_desc->m_unk0x08)
{
}

// FUNCTION: LEGORACERS2 0x480c80
void cScreenFadeEvent::Execute()
{
	gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(m_unk0x10, 0);
}

// FUNCTION: LEGORACERS2 0x480ca0
cCameraShakeEvent::cCameraShakeEvent(sEventDesc& p_desc) : cEvent(tEventCameraShake, &p_desc)
{
}

// FUNCTION: LEGORACERS2 0x480cd0
void cCameraShakeEvent::Execute()
{
	gTheGameManager.m_pEffectsManager->m_pCameraShaker->StartGlobalShake(1.0f, 10.0f, 0);
}

// FUNCTION: LEGORACERS2 0x480cf0
cEvent0x53340c::cEvent0x53340c(sEventDesc* p_desc) : cEvent(12, p_desc), m_unk0x10((cEventMobile*) p_desc->m_unk0x08), m_unk0x14(*(float*) &p_desc->m_unk0x0c)
{
}

// FUNCTION: LEGORACERS2 0x480d30
void cEvent0x53340c::Execute()
{
	cEventMobile* mobile = m_unk0x10;
	float v = m_unk0x14;
	mobile->m_unk0x64 = v;
	mobile->CalculateRotationQuat();
}

// FUNCTION: LEGORACERS2 0x480d40
cMobileMotionEvent::cMobileMotionEvent(sEventDesc* p_desc) : cEvent(tEventMobileMotion, p_desc), m_unk0x10(p_desc->m_unk0x08), m_unk0x14(p_desc->m_unk0x0c), m_unk0x18(p_desc->m_unk0x10), m_unk0x1c(p_desc->m_unk0x14), m_unk0x20(*(float*) &p_desc->m_unk0x18)
{
}

// FUNCTION: LEGORACERS2 0x480d90
void cMobileMotionEvent::Execute()
{
	m_list->StartSplineLinker(m_unk0x10, (cGeneralMobile*) m_unk0x14, (cSpline*) m_unk0x18, m_unk0x1c, m_unk0x20);
}

// FUNCTION: LEGORACERS2 0x480db0
void cMobileMotionEvent::Stretch(float p_scale)
{
	m_unk0x20 = m_unk0x20 / p_scale;
}

// FUNCTION: LEGORACERS2 0x480dc0
cMobilePositionEvent::cMobilePositionEvent(sEventDesc* p_desc) : cEvent(tEventMobilePosition, p_desc), m_unk0x10((cGeneralMobile*) p_desc->m_unk0x08), m_unk0x14((cEventObject*) p_desc->m_unk0x0c)
{
}

// FUNCTION: LEGORACERS2 0x480e00
void cMobilePositionEvent::Execute()
{
	m_unk0x10->SetPos(m_unk0x14->m_pos);
	m_unk0x10->SetRot(m_unk0x14->m_rot);
	cObjectControl& flags = m_unk0x10->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	flags.SetPhysicsSleep(1);

	cCollisionSystem::DisableCollisions((cCollisionObject*) m_unk0x10->GetCollisionObject());
}

// FUNCTION: LEGORACERS2 0x480e50
cJibberEvent::cJibberEvent(sEventDesc* p_desc) : cEvent(tEventJibber, p_desc), m_unk0x10(p_desc->m_unk0x08)
{
}

// FUNCTION: LEGORACERS2 0x480e80
void cJibberEvent::Execute()
{
	gTheGameManager.m_pNPCTextManager->m_unk0x6c = (eTextBoxJibberFlags) m_unk0x10;
}

// FUNCTION: LEGORACERS2 0x480e90
cRenderSleepEvent::cRenderSleepEvent(sEventDesc* p_desc) : cEvent(tEventRenderSleep, p_desc), m_unk0x10((cEventMobile*) p_desc->m_unk0x08), m_unk0x14(p_desc->m_unk0x0c)
{
}

// FUNCTION: LEGORACERS2 0x480ed0
void cRenderSleepEvent::Execute()
{
	sFlagBits* flags = (sFlagBits*) &m_unk0x10->GetControl();
	unsigned int on = m_unk0x14 != 0;
	if (flags->m_bit3 != on) {
		flags->m_bit3 = on;
		if (!flags->m_bit3) {
			*(unsigned int*) flags |= 0x2000000;
		}
	}

	flags = (sFlagBits*) &m_unk0x10->GetControl();
	on = m_unk0x14 != 0;
	if (flags->m_bit2 != on) {
		flags->m_bit2 = on;
	}
}

// FUNCTION: LEGORACERS2 0x480f40
cSmokeEvent::cSmokeEvent(sEventDesc* p_desc) : cEvent(tEventSmoke, p_desc), m_unk0x10((cEventObject*) p_desc->m_unk0x08)
{
}

// FUNCTION: LEGORACERS2 0x480f70
void cSmokeEvent::Execute()
{
	gTheGameManager.m_pEffectsManager->m_pFXCarSmoke->MakeSmokeCloud(m_unk0x10->m_pos);
}

// FUNCTION: LEGORACERS2 0x480f90
cEvent0x53346c::cEvent0x53346c(sEventDesc& p_desc) : cEvent(19, &p_desc)
{
}

// FUNCTION: LEGORACERS2 0x480fc0
void cEvent0x53346c::Execute()
{
	m_list->EnterSparkyMenuState();
}

// FUNCTION: LEGORACERS2 0x480fd0
cMobileFadeEvent::cMobileFadeEvent(sEventDesc* p_desc) : cEvent(tEventMobileFade, p_desc), m_unk0x10((cObject*) p_desc->m_unk0x08), m_unk0x14(p_desc->m_unk0x0c)
{
}

// FUNCTION: LEGORACERS2 0x481010
void cMobileFadeEvent::Execute()
{
	m_unk0x10->SetFading(m_unk0x14);
}
