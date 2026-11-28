#include "speedconv.h"
#include "event.h"
#include "cutscene.h"
#include "eventlist.h"


#include "gamestatics.h"

// Static initialisers: 0x480370 (2 pi, maths.h), 0x480390 / 0x4803b0 / 0x4803e0 (gamestatics.h).

// FUNCTION: LEGORACERS2 0x480400
cSoundEvent::cSoundEvent(sEventDesc* p_desc) : cEvent(0, p_desc), m_unk0x10(p_desc->m_unk0x08)
{
}

// FUNCTION: LEGORACERS2 0x480430
void cSoundEvent::VTable0x00()
{
	m_list->FUN_0047fe40(m_unk0x10);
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
cCinematicEvent::cCinematicEvent(sEventDesc* p_desc)
	: cEvent(1, p_desc), m_shot(), m_unk0x6c(p_desc->m_unk0x14), m_unk0x70(p_desc->m_unk0x18),
	  m_unk0x74(0), m_unk0x78(0)
{
	m_shot.m_kind = p_desc->m_unk0x08;
	m_shot.m_unk0x08 = p_desc->m_unk0x0c;
	m_shot.m_unk0x0c = p_desc->m_unk0x10;
	m_shot.m_unk0x58 = p_desc->m_unk0x1c;
	m_shot.m_unk0x1c = p_desc->m_unk0x24;
	m_shot.m_unk0x28 = p_desc->m_unk0x30;
	m_shot.m_unk0x3c = p_desc->m_unk0x3c;
	m_shot.m_unk0x18 = p_desc->m_unk0x20;
	m_shot.m_unk0x38 = p_desc->m_unk0x48;
}

// FUNCTION: LEGORACERS2 0x480540
void cCinematicEvent::VTable0x00()
{
	cCinematicDirector* camera = Instance();
	int v = ((sEventPlayerRec*) gpRaceData)[m_list->m_unk0x60->m_unk0x58].m_unk0x5c;
	if (m_unk0x6c < 0xc) {
		cEventObject* o = (cEventObject*) m_list->GetActorSkeleton(m_unk0x6c);
		m_shot.m_unk0x14 = o ? &o->m_pos : 0;
	}

	if (m_unk0x70 < 0xc) {
		cEventObject* o = (cEventObject*) m_list->GetActorSkeleton(m_unk0x70);
		m_shot.m_unk0x34 = o ? &o->m_pos : 0;
	}

	camera->FUN_0045bcc0(v, (sCineEntry*) &m_shot);
}

// FUNCTION: LEGORACERS2 0x4805d0
void cCinematicEvent::VTable0x04()
{
	if (m_shot.m_unk0x58 == 0.0f) {
		m_shot.m_unk0x58 = m_list->GetNextEventTime(m_time, 1) - m_time;
	}

	m_shot.m_unk0x54 = m_shot.m_unk0x58;

	switch (m_shot.m_kind) {
	case 1:
	case 2:
	case 3:
		m_shot.m_unk0x50 = (void*) m_unk0x6c;
		break;
	case 4:
	case 5:
	case 6:
		if (m_unk0x6c > 0xc) {
			m_shot.m_unk0x14 = ((cObject*) m_unk0x6c)->m_unk0x54;
		}
		break;
	case 7:
	case 8:
	case 9:
		m_shot.m_unk0x48 = MakePath(m_unk0x6c);
		m_unk0x74 = 1;
		m_shot.m_unk0x50 = gpNULLCamera;
		break;
	}

	switch (m_shot.m_kind) {
	case 1:
		m_shot.m_kind = 2;
		m_shot.m_unk0x34 = MakePhysics((cObject*) m_unk0x70);
		m_unk0x78 = 1;
		return;
	case 7:
		m_shot.m_kind = 8;
		m_shot.m_unk0x34 = MakePhysics((cObject*) m_unk0x70);
		m_unk0x78 = 1;
		return;
	case 2:
	case 5:
	case 8:
		if (m_unk0x70 > 0xc) {
			m_shot.m_unk0x34 = ((cObject*) m_unk0x70)->m_unk0x54;
			return;
		}
		break;
	case 3:
	case 6:
	case 9:
		m_shot.m_unk0x4c = MakePath(m_unk0x70);
		m_unk0x78 = 1;
		break;
	}
}

// One-expression placement description (b45 / b49 a): the rotation's vector part is a zero vector
// temporary copied in by struct copy (orig: three zero stores into a frame temporary never read back).
struct sEvVec3 : public Vector {
	sEvVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

struct sEvQuatV : public Quaternion {
	sEvQuatV(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

struct sEvDesc : public sPlacementDesc {
	sEvDesc(const Vector& p_pos, const Quaternion& p_rot, float p_a, float p_b, float p_c)
	{
		m_pos = p_pos;
		m_rot = p_rot;
		m_unk0x1c = p_a;
		m_unk0x20 = p_b;
		m_unk0x24 = p_c;
	}
};

// FUNCTION: LEGORACERS2 0x4806f0
cUnk0x54* cCinematicEvent::MakePhysics(cObject* p_object)
{
	if (p_object != 0) {
		sEvDesc desc(((cEventObject*) p_object)->m_pos, sEvQuatV(sEvVec3(0.0f, 0.0f, 0.0f), 1.0f), 0.0f, 0.0f, 0.0f);
		return new cUnk0x54(p_object, &desc);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4807d0
cEventBuffer* cCinematicEvent::MakePath(int p_a)
{
	cEventBuffer* buffer = new cEventBuffer;
	buffer->SetSpline((cObject*) p_a);
	return buffer;
}

// FUNCTION: LEGORACERS2 0x480800
void cCinematicEvent::VTable0x08()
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
void cCinematicEvent::VTable0x0c(float p_scale)
{
	m_shot.m_unk0x54 = p_scale * m_shot.m_unk0x54;
	m_shot.m_unk0x58 = p_scale * m_shot.m_unk0x58;
}

// FUNCTION: LEGORACERS2 0x480880
cTextBoxEvent::cTextBoxEvent(sEventDesc* p_desc)
	: cEvent(2, p_desc), m_unk0x10(p_desc->m_unk0x08), m_name(*(String24*) &p_desc->m_unk0x0c),
	  m_unk0x2c(p_desc->m_unk0x24.m_x)
{
}

// FUNCTION: LEGORACERS2 0x4808d0
void cTextBoxEvent::VTable0x04()
{
	if (m_unk0x2c < 0.0f) {
		m_unk0x2c = m_list->GetNextEventTime(m_time, 2) - m_unk0x2c;
	}

	cLocalisationStringsManager* table = g_unk0x679b70;
	float f = g_unk0x55448c->ResetTextBoxCharTime();
	int out;
	table->FUN_004b7910(m_name.m_name, (wchar_t**) &out);
	f = FUN_0045fe80((const short*) out) * f;
	if (m_unk0x2c - 0.5f < f) {
		f = f + 0.5f;
		m_list->PushEvents(m_unk0x2c + m_time, f - m_unk0x2c);
		m_list->StretchEvents(m_time, m_time + m_unk0x2c, f + m_time);
		m_unk0x2c = f;
	}
}

// FUNCTION: LEGORACERS2 0x4809b0
void cTextBoxEvent::VTable0x00()
{
	if (m_unk0x10 == -1) {
		m_unk0x10 = 0x3d;
	}

	g_unk0x554490->FUN_0045feb0((int) m_unk0x10, (const char*) &m_name, m_unk0x2c, 0);
}

// FUNCTION: LEGORACERS2 0x4809e0
cAnimationEvent::cAnimationEvent(sEventDesc* p_desc)
	: cEvent(3, p_desc), m_unk0x10((cEventActor*) p_desc->m_unk0x08), m_name(*(String24*) &p_desc->m_unk0x0c),
	  m_unk0x2c(p_desc->m_unk0x24.m_x), m_unk0x30(p_desc->m_unk0x24.m_y)
{
}

// FUNCTION: LEGORACERS2 0x480a30
void cAnimationEvent::VTable0x00()
{
	m_unk0x10->SetNextAnim(&m_name, m_unk0x30, m_unk0x2c);
}

// FUNCTION: LEGORACERS2 0x480a50
void cAnimationEvent::VTable0x0c(float p_scale)
{
	m_unk0x2c = p_scale * m_unk0x2c;
	m_unk0x30 = m_unk0x30 / p_scale;
}

// FUNCTION: LEGORACERS2 0x480a70
cExpressionEvent::cExpressionEvent(sEventDesc* p_desc) : cEvent(4, p_desc), m_unk0x10((cEventActor*) p_desc->m_unk0x08), m_unk0x14(p_desc->m_unk0x0c), m_unk0x18(*(float*) &p_desc->m_unk0x10)
{
}

// FUNCTION: LEGORACERS2 0x480ab0
void cExpressionEvent::VTable0x00()
{
	m_unk0x10->SetNextExpression(m_unk0x14, m_unk0x18);
}

// FUNCTION: LEGORACERS2 0x480ad0
void cExpressionEvent::VTable0x0c(float p_scale)
{
	m_unk0x18 = p_scale * m_unk0x18;
}

// FUNCTION: LEGORACERS2 0x480ae0
cActorPositionEvent::cActorPositionEvent(sEventDesc* p_desc) : cEvent(5, p_desc), m_unk0x10((cEventActor*) p_desc->m_unk0x08), m_unk0x14((cEventObject*) p_desc->m_unk0x0c)
{
}

// FUNCTION: LEGORACERS2 0x480b20
void cActorPositionEvent::VTable0x00()
{
	m_unk0x10->FUN_0047c940((const Vector*) ((char*) m_unk0x14 + 0x58));
	m_unk0x10->SetOrientation((const Quaternion*) ((char*) m_unk0x14 + 0x64));
}

// FUNCTION: LEGORACERS2 0x480b50
cActorMotionEvent::cActorMotionEvent(sEventDesc* p_desc) : cEvent(6, p_desc), m_unk0x10((cEventActor*) p_desc->m_unk0x08), m_unk0x14(p_desc->m_unk0x0c)
{
}

// FUNCTION: LEGORACERS2 0x480b90
void cActorMotionEvent::VTable0x00()
{
	m_unk0x10->StartMotion(m_unk0x14);
}

// FUNCTION: LEGORACERS2 0x480ba0
cActorLinkEvent::cActorLinkEvent(sEventDesc* p_desc) : cEvent(7, p_desc), m_unk0x10((cEventActor*) p_desc->m_unk0x08), m_unk0x14(p_desc->m_unk0x0c), m_unk0x18(*(Vector*) &p_desc->m_unk0x10)
{
}

// FUNCTION: LEGORACERS2 0x480bf0
void cActorLinkEvent::VTable0x00()
{
	m_unk0x10->FUN_0047c9c0((cCamTarget*) m_unk0x14, &m_unk0x18);
}

// FUNCTION: LEGORACERS2 0x480c10
cEvent0x5333dc::cEvent0x5333dc(sEventDesc* p_desc) : cEvent(8, p_desc)
{
}

// FUNCTION: LEGORACERS2 0x480c40
void cEvent0x5333dc::VTable0x00()
{
	m_list->EnterYesNoState();
}

// FUNCTION: LEGORACERS2 0x480c50
cScreenFadeEvent::cScreenFadeEvent(sEventDesc* p_desc) : cEvent(9, p_desc), m_unk0x10(p_desc->m_unk0x08)
{
}

// FUNCTION: LEGORACERS2 0x480c80
void cScreenFadeEvent::VTable0x00()
{
	g_unk0x5544a0->m_unk0x58->ScreenFade(m_unk0x10, 0);
}

// FUNCTION: LEGORACERS2 0x480ca0
cCameraShakeEvent::cCameraShakeEvent(sEventDesc* p_desc) : cEvent(10, p_desc)
{
}

// FUNCTION: LEGORACERS2 0x480cd0
void cCameraShakeEvent::VTable0x00()
{
	g_unk0x55449c->m_unk0x68->StartGlobalShake(1.0f, 10.0f, 0);
}

// FUNCTION: LEGORACERS2 0x480cf0
cEvent0x53340c::cEvent0x53340c(sEventDesc* p_desc) : cEvent(12, p_desc), m_unk0x10((cEventMobile*) p_desc->m_unk0x08), m_unk0x14(*(float*) &p_desc->m_unk0x0c)
{
}

// FUNCTION: LEGORACERS2 0x480d30
void cEvent0x53340c::VTable0x00()
{
	cEventMobile* mobile = m_unk0x10;
	float v = m_unk0x14;
	mobile->m_unk0x64 = v;
	mobile->CalculateRotationQuat();
}

// FUNCTION: LEGORACERS2 0x480d40
cMobileMotionEvent::cMobileMotionEvent(sEventDesc* p_desc) : cEvent(14, p_desc), m_unk0x10(p_desc->m_unk0x08), m_unk0x14(p_desc->m_unk0x0c), m_unk0x18(p_desc->m_unk0x10), m_unk0x1c(p_desc->m_unk0x14), m_unk0x20(*(float*) &p_desc->m_unk0x18)
{
}

// FUNCTION: LEGORACERS2 0x480d90
void cMobileMotionEvent::VTable0x00()
{
	m_list->StartSplineLinker(m_unk0x10, m_unk0x14, m_unk0x18, m_unk0x1c, m_unk0x20);
}

// FUNCTION: LEGORACERS2 0x480db0
void cMobileMotionEvent::VTable0x0c(float p_scale)
{
	m_unk0x20 = m_unk0x20 / p_scale;
}

// FUNCTION: LEGORACERS2 0x480dc0
cMobilePositionEvent::cMobilePositionEvent(sEventDesc* p_desc) : cEvent(13, p_desc), m_unk0x10((cEventMobile*) p_desc->m_unk0x08), m_unk0x14((cEventObject*) p_desc->m_unk0x0c)
{
}

// FUNCTION: LEGORACERS2 0x480e00
void cMobilePositionEvent::VTable0x00()
{
	m_unk0x10->FUN_inline_Body()->VTable0x20((char*) m_unk0x14 + 0x58);
	m_unk0x10->FUN_inline_Body()->VTable0x24((char*) m_unk0x14 + 0x64);
	unsigned int& flags = m_unk0x10->m_flags;
	if ((flags & 2) != 2) {
		flags |= 2;
	}

	FUN_004b9830((cCollisionObject*) m_unk0x10->FUN_inline_Body()->m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x480e50
cJibberEvent::cJibberEvent(sEventDesc* p_desc) : cEvent(17, p_desc), m_unk0x10(p_desc->m_unk0x08)
{
}

// FUNCTION: LEGORACERS2 0x480e80
void cJibberEvent::VTable0x00()
{
	g_unk0x554490->m_unk0x6c = (eTextBoxJibberFlags) m_unk0x10;
}

// FUNCTION: LEGORACERS2 0x480e90
cRenderSleepEvent::cRenderSleepEvent(sEventDesc* p_desc) : cEvent(18, p_desc), m_unk0x10((cEventMobile*) p_desc->m_unk0x08), m_unk0x14(p_desc->m_unk0x0c)
{
}

// FUNCTION: LEGORACERS2 0x480ed0
void cRenderSleepEvent::VTable0x00()
{
	sFlagBits* flags = (sFlagBits*) &m_unk0x10->m_flags;
	unsigned int on = m_unk0x14 != 0;
	if (flags->m_bit3 != on) {
		flags->m_bit3 = on;
		if (!flags->m_bit3) {
			*(unsigned int*) flags |= 0x2000000;
		}
	}

	flags = (sFlagBits*) &m_unk0x10->m_flags;
	on = m_unk0x14 != 0;
	if (flags->m_bit2 != on) {
		flags->m_bit2 = on;
	}
}

// FUNCTION: LEGORACERS2 0x480f40
cSmokeEvent::cSmokeEvent(sEventDesc* p_desc) : cEvent(11, p_desc), m_unk0x10((cEventObject*) p_desc->m_unk0x08)
{
}

// FUNCTION: LEGORACERS2 0x480f70
void cSmokeEvent::VTable0x00()
{
	g_unk0x55449c->m_unk0x58->MakeSmokeCloud(&m_unk0x10->m_pos);
}

// FUNCTION: LEGORACERS2 0x480f90
cEvent0x53346c::cEvent0x53346c(sEventDesc* p_desc) : cEvent(19, p_desc)
{
}

// FUNCTION: LEGORACERS2 0x480fc0
void cEvent0x53346c::VTable0x00()
{
	m_list->EnterSparkyMenuState();
}

// FUNCTION: LEGORACERS2 0x480fd0
cMobileFadeEvent::cMobileFadeEvent(sEventDesc* p_desc) : cEvent(15, p_desc), m_unk0x10((cObject*) p_desc->m_unk0x08), m_unk0x14(p_desc->m_unk0x0c)
{
}

// FUNCTION: LEGORACERS2 0x481010
void cMobileFadeEvent::VTable0x00()
{
	m_unk0x10->SetFading(m_unk0x14);
}
