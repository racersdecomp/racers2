// The unit has its own gamestatics copies below (orig names, own layout): keep the header's out.
#define GAMESTATICS_H
// This unit's pi (0x53473c); the maths.h copy is this one (rule D3).
// GLOBAL: LEGORACERS2 0x53473c
static const float k_pi = 3.1415927f;
#define LR2_UNIT_PI k_pi
#include "speedconv.h"
#include "bonuspeople.h"
#include "scripttrigger.h"

#include "maths.h"
#include "unk679e34.h"
#include "model.h"

#include <float.h>
#include <math.h>
#include <stdio.h>


// Unit 0x498540-0x4994e0. 0x498540/0x498550 are the maths.h initialiser; 0x498560/0x498570
// (g_noName), 0x498580/0x498590 and 0x4985b0/0x4985c0 are further dynamic initialisers.

// GLOBAL: LEGORACERS2 0x578600
static String24 g_noName = String24("noname");


// GLOBAL: LEGORACERS2 0x549618
static const float k_unk0x549618 = 0.5f;
// GLOBAL: LEGORACERS2 0x534748
static const float k_unk0x534748 = 0.25f;

// GLOBAL: LEGORACERS2 0x5785f0
static float g_unk0x5785f0 = 1.0f / k_unk0x549618;

// GLOBAL: LEGORACERS2 0x5785f4
static float g_unk0x5785f4 = 1.0f / k_unk0x534748;

// GLOBAL: LEGORACERS2 0x53474c
static const float k_unk0x53474c = 250.0f;

// GLOBAL: LEGORACERS2 0x534750
static const float k_unk0x534750 = 0.0f;

// GLOBAL: LEGORACERS2 0x534754
static const float k_unk0x534754 = 0.5f;

// GLOBAL: LEGORACERS2 0x534758
static float g_unk0x534758 = 7.5f;

// GLOBAL: LEGORACERS2 0x53475c
static float g_unk0x53475c = 4.0f;

// GLOBAL: LEGORACERS2 0x534760
static int g_unk0x534760[7] = {30, 18, 23, 12, 14, 29, 26};

// GLOBAL: LEGORACERS2 0x53477c
static const float k_unk0x53477c = 3.0f;

// Indexed by m_unk0xf0: g_unk0x54934c (bonusgame.cpp).

// FUNCTION: LEGORACERS2 0x4985e0
cSandyBonusGame::cSandyBonusGame()
{
	m_unk0xdc = 0;
	m_unk0x204 = -1;
}

// The deleting destructor 0x498610 is compiler-generated.
// SYNTHETIC: LEGORACERS2 0x498610
// cSandyBonusGame::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x498630
cSandyBonusGame::~cSandyBonusGame()
{
}

// FUNCTION: LEGORACERS2 0x498640
void cSandyBonusGame::VTable0x54(int p_flag)
{
	cBonusGameManager::VTable0x54(p_flag);

	if (p_flag) {
		m_unk0x68 = 240.0f;
		m_unk0x58 = 5;
	}
	else {
		m_unk0x68 = 300.0f;
		m_unk0x58 = 3;
	}

	m_unk0x70 = 1;
	m_unk0x64 = m_unk0x68;
	m_unk0x94 = 0;
	m_unk0x1a0 = 0;
	m_unk0x1f8 = -1;
	m_unk0x1fc = 0;
	m_unk0x200 = 0;
	m_unk0x1a8 = 0;
}

// FUNCTION: LEGORACERS2 0x4986b0
void cSandyBonusGame::VTable0x58()
{
	cBonusGameManager::VTable0x58();

	if (m_unk0x7c) {
		m_unk0x68 = 240.0f;
		m_unk0x58 = 5;
	}
	else {
		m_unk0x68 = 300.0f;
		m_unk0x58 = 3;
	}

	m_unk0x70 = 1;
	m_unk0x64 = m_unk0x68;
	m_unk0x94 = 0;
	m_unk0x1a0 = 0;
	m_unk0x1f8 = -1;
	m_unk0x1fc = 0;
	m_unk0x200 = 0;
	m_unk0x1a8 = 0;
}

// FUNCTION: LEGORACERS2 0x498720
void cSandyBonusGame::VTable0x60()
{
	cBonusGameManager::VTable0x60();

	m_unk0x84 = g_renderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\people full.tga", 0, -1, 1, 1);
	m_unk0x80 = g_renderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\people grey.tga", 0, -1, 1, 1);
}

// FUNCTION: LEGORACERS2 0x498770
int cSandyBonusGame::VTable0x7c(float p_time)
{
	float t = p_time + m_unk0x1fc;
	m_unk0x204 = -1;
	m_unk0x1fc = t;

	if (t > k_unk0x534754) {
		t = t - k_unk0x534754;
		m_unk0x94 = (m_unk0x94 == 0);
		m_unk0x1fc = t;
	}

	float r = m_unk0x64 - p_time;
	m_unk0x64 = r;

	if (r < g_unk0x54934c[m_unk0xf0]) {
		m_unk0xec->VTable0x1c(2.0f);
		m_unk0xec->VTable0x34();
		m_unk0xf0++;
	}

	if (m_unk0x64 < 0.0f) {
		m_unk0x64 = 0;
		m_unk0x5c = 0;
		PrepareEndState(0x8b);
	}

	if (m_unk0x74 == m_unk0x58) {
		m_unk0x5c = 1;
		PrepareEndState(0x23);
	}

	switch (m_unk0x200) {
	case 0:
		StateDrivingSolo(p_time);
		return 1;
	case 1:
		StateDrivingWithPassenger(p_time);
		return 1;
	case 2:
		StatePickingUp(p_time);
		m_unk0x64 = p_time + m_unk0x64;
		return 1;
	case 3:
		StateDroppingOff(p_time);
		m_unk0x64 = p_time + m_unk0x64;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4988d0
void cSandyBonusGame::StateDrivingSolo(float p_time)
{
	int i;

	if (m_unk0x1a8 > 0.0f) {
		p_time = m_unk0x1a8 - p_time;
		m_unk0x1a8 = p_time;

		if (p_time < 0.0f) {
			MakeThePassengerStandUpAgain();
			m_unk0x1b8[m_unk0x1f8] = 1;
			return;
		}
	}
	else {
		i = 0;
		p_time = FLT_MAX;

		if (0 < m_unk0xd8) {
			for (; i < m_unk0xd8; i++) {
				if (m_unk0x1b8[i] == 0 || m_unk0x1b8[i] == 1) {
					Vector pos = *m_unk0xe0->VTable0x54();
					Vector* q = m_people[i]->GetPos();
					Vector d;
					d.m_x = pos.m_x - q->m_x;
					d.m_y = pos.m_y - q->m_y;
					d.m_z = pos.m_z - q->m_z;
					float dist = d.FUN_inline_LengthSq();

					if (dist < p_time && dist < k_unk0x53474c) {
						m_unk0x204 = i;
						p_time = dist;
					}
				}
			}
		}

		if (m_unk0x204 != -1 && (m_unk0xe0->GetControlData(1)[1] & 0x20)) {
			char name[16];

			m_unk0x1f8 = m_unk0x204;
			m_unk0x200 = 2;
			sprintf(name, "pickup%i", m_unk0x204);
			m_unk0x1ac = (cBonusSound*) FUN_0047f990(name);
			m_unk0x1a4 = 0;
			m_unk0x1b4 = 0;
			m_unk0x78 = 1;
			m_unk0x1b8[i] = 2;
		}
	}
}

// FUNCTION: LEGORACERS2 0x498a70
void cSandyBonusGame::StateDrivingWithPassenger(float p_time)
{
	PutThePassengerInTheTaxi();

	Vector t = *m_unk0x15c[m_unk0x1f8]->GetPos();
	Vector* b = m_unk0xe0->VTable0x54();
	Vector d;
	d.m_x = t.m_x - b->m_x;
	d.m_y = t.m_y - b->m_y;
	d.m_z = t.m_z - b->m_z;

	if (d.FUN_inline_LengthSq() < k_unk0x53474c) {
		char name[16];

		m_unk0x200 = 3;
		m_unk0x1b8[m_unk0x1f8] = 3;
		m_unk0xe0->SetIgnoreControllerInputs(1);
		m_unk0xe0->VTable0x74(1);
		sprintf(name, "dropoff%i", m_unk0x1f8);
		m_unk0x1b0 = (cBonusSound*) FUN_0047f990(name);
		m_unk0x1a4 = 0;
		m_unk0x1b4 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x498b60
void cSandyBonusGame::StatePickingUp(float p_time)
{
	switch (m_unk0x1b4) {
	case 1:
		if (!m_unk0x1ac->IsRunning()) {
			m_unk0xe0->FreezePlayer(0);
			m_unk0x200 = 1;
			g_unk0x5544a0->m_unk0x58->ScreenFade(2, 0);
			return;
		}

		PutThePassengerInTheTaxi();
		return;
	case 0:
		p_time = p_time + m_unk0x1a4;
		m_unk0x1a4 = p_time;

		if (p_time > k_unk0x534750) {
			if (m_unk0x1ac) {
				m_unk0x1ac->Activate((cCutsceneTarget*) m_unk0xe0, 1);
				g_unk0x5544a0->m_unk0x58->ScreenFade(1, 0);
				g_unk0x554490->FUN_0045ffb0(g_unk0x534760[m_unk0x1f8], m_unk0x1f8 + 0x121, g_unk0x534758, 0);
				MakeThePassengerSitDown();
				m_unk0xe0->FreezePlayer(1);
				m_unk0x1b4 = 1;
				return;
			}

			m_unk0x1a0 = 0;
			m_unk0xe0->FreezePlayer(0);
			MakeThePassengerSitDown();
		}
	}
}

// FUNCTION: LEGORACERS2 0x498c80
void cSandyBonusGame::StateDroppingOff(float p_time)
{
	switch (m_unk0x1b4) {
	case 1:
		if (!m_unk0x1b0->IsRunning()) {
			m_unk0xe0->FreezePlayer(0);
			m_unk0x200 = 0;
			FUN_00499280();
			g_unk0x5544a0->m_unk0x58->ScreenFade(2, 0);
			return;
		}

		PutThePassengerByTheStopSign();
		return;
	case 0:
		p_time = p_time + m_unk0x1a4;
		m_unk0x1a4 = p_time;

		if (p_time > k_unk0x534750) {
			if (m_unk0x1b0) {
				m_unk0x1b0->Activate((cCutsceneTarget*) m_unk0xe0, 1);
				g_unk0x5544a0->m_unk0x58->ScreenFade(1, 0);
				g_unk0x554490->FUN_0045ffb0(g_unk0x534760[m_unk0x1f8], 0x128, g_unk0x53475c, 0);
				MakeThePassengerStandUpAgain();
				PutThePassengerByTheStopSign();
				m_unk0xe0->FreezePlayer(1);
				m_unk0x1b4 = 1;
				return;
			}

			m_unk0xe0->FreezePlayer(0);
			m_unk0x200 = 0;
			FUN_00499280();
			return;
		}

		PutThePassengerInTheTaxi();
	}
}

// FUNCTION: LEGORACERS2 0x498db0
void cSandyBonusGame::VTable0x8c()
{
	m_unk0xd8 = 0;

	while (1) {
		char name[16];
		cObject* o;

		sprintf(name, "pickup%i", m_unk0xd8);
		o = FUN_004a37f0(&(const String24&) String24(name), 0, 0);

		if (o) {
			m_people[m_unk0xd8] = (cBonusPerson*) o;
			sprintf(name, "target%i", m_unk0xd8);
			o = FUN_004a37f0(&(const String24&) String24(name), 0, 0);
			m_unk0x15c[m_unk0xd8] = (cBonusPerson*) o;
			m_unk0x1b8[m_unk0xd8] = 0;
			m_unk0xd8++;
		}
		else {
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x498e70
void cSandyBonusGame::VTable0x84()
{
	int i = 0;
	float posBuf[2];
	sVec2* pos = (sVec2*) posBuf;
	Matrix m;

	if (0 < m_unk0xd8) {
		for (; i < m_unk0xd8; i++) {
			cOverlay* marker = m_unk0x10c[i];

			if (m_unk0x1b8[i] == 0 || m_unk0x1b8[i] == 1) {
				GetMapDotPosition(pos, m_people[i]->GetPos());
				marker->SetPosition(pos);
				marker->SetVisibility(1);
			}
			else {
				marker->SetVisibility(0);
			}
		}
	}

	GetMapDotPosition(pos, m_unk0xe0->VTable0x54());
	m.FUN_004a4d30(m_unk0xe0->VTable0x58());
	m_unk0x110->SetAngle((float) (atan2(m.m_m[0][2], -m.m_m[2][2]) - k_pi * 0.5f));
	m_unk0x110->SetPosition(pos);
	m_unk0x110->SetVisibility(1);

	if (m_unk0x1f8 != -1 && m_unk0x200 == 1) {
		GetMapDotPosition(pos, m_unk0x15c[m_unk0x1f8]->GetPos());
		m_unk0x114->SetPosition(pos);
		m_unk0x114->SetVisibility(m_unk0x94);
	}
	else {
		m_unk0x114->SetVisibility(0);
	}

	m_unk0x108->SetVisibility(1);
}

// FUNCTION: LEGORACERS2 0x498fe0
void cSandyBonusGame::PutThePassengerInTheTaxi()
{
	cBonusPerson* person = m_people[m_unk0x1f8];
	Quaternion* rot = m_unk0xe0->m_unk0x1f8->GetRot();
	sBonusPlayerSlot* slot = gpRaceData->FUN_inline_BonusSlot(m_unk0xe0->m_unk0x58);
	Vector v = slot->m_unk0x00;
	Matrix m;

	v.m_x = v.m_x + 1.2f;
	v.m_y = v.m_y + 0.2f;
	v.m_z = v.m_z - 0.1f;
	m.FUN_004a4d30(rot);
	v.FUN_004a4e00(m);

	Vector* pos = m_unk0xe0->m_unk0x1f8->GetPos();
	v.m_x = v.m_x + pos->m_x;
	v.m_y = v.m_y + pos->m_y;
	v.m_z = v.m_z + pos->m_z;
	person->SetPos(&v);
	person->SetRot(rot);
	person->SetForwardDirFromQuat(rot);
	person->m_unk0x2e8 = 0;
	cMobilePhysics* body = (cMobilePhysics*) ((char*) person + 0x58);
	FUN_004b9830((cCollisionObject*) body->m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x499100
void cSandyBonusGame::MakeThePassengerSitDown()
{
	cBonusLoops* loops = m_people[m_unk0x1f8]->m_unk0x1e4;

	loops->InitAnimIntoSlot("DRIVE_CENTRE", 0);
	loops->InitAnimIntoSlot("DRIVE_CENTRE", 1);
	loops->InitAnimIntoSlot("DRIVE_CENTRE", 2);
}

// FUNCTION: LEGORACERS2 0x499140
void cSandyBonusGame::MakeThePassengerStandUpAgain()
{
	cBonusPerson* person = m_people[m_unk0x1f8];

	cMobilePhysics* body = person->FUN_inline_MobileBody();
	int on;

	person->m_unk0x2e8 = 1;
	on = 1;

	if (!body->VTable0x00(0)) {
		on = 0;
	}

	body->m_unk0x0cBits.m_bit0 = on;
	FUN_004b9850(person->cMobilePhysics::m_unk0x08);

	cBonusLoops* loops = person->m_unk0x1e4;

	loops->InitAnimIntoSlot("IDLE_LOOP", 0);
	loops->InitAnimIntoSlot("IDLE_LOOP", 1);
	loops->InitAnimIntoSlot("IDLE_LOOP", 2);
}

// FUNCTION: LEGORACERS2 0x4991c0
void cSandyBonusGame::PutThePassengerByTheStopSign()
{
	cBonusPerson* target = m_unk0x15c[m_unk0x1f8];
	Vector v;
	Matrix m;

	v.m_x = 0.5f;
	v.m_y = -0.2f;
	v.m_z = 1.5f;
	m.FUN_004a4d30(target->GetRot());
	v.FUN_004a4e00(m);

	Vector* pos = target->GetPos();
	v.m_x = v.m_x + pos->m_x;
	v.m_y = v.m_y + pos->m_y;
	v.m_z = v.m_z + pos->m_z;

	cBonusPerson* person = m_people[m_unk0x1f8];

	person->SetPos(&v);
	person->SetRot(target->GetRot());
	person->SetForwardDirFromQuat(target->GetRot());
}

// FUNCTION: LEGORACERS2 0x499280
void cSandyBonusGame::FUN_00499280()
{
	Vector v;

	v.m_x = 0;
	v.m_y = 0;
	v.m_z = 0;
	m_people[m_unk0x1f8]->SetPos(&v);
	m_unk0x1f8 = -1;
	m_unk0x78 = 0;
	m_unk0x74++;
}

// FUNCTION: LEGORACERS2 0x4992e0
void cSandyBonusGame::PingThePassengerOutOfTheTaxi()
{
	cBonusPerson* person = m_people[m_unk0x1f8];
	cBonusLoops* loops = person->m_unk0x1e4;

	FUN_004b9850(person->cMobilePhysics::m_unk0x08);

	if (person->m_flags & 2) {
		person->m_flags &= ~2;
	}

	cMobilePhysics* body = person->FUN_inline_MobileBody();

	person->m_unk0x2e8 = 1;
	body->m_unk0x0c &= ~1;

	Matrix* m = m_unk0xe0->m_unk0x1f8->GetMatrix();
	Vector t;
	Vector v;

	float fx = m->m_m[0][1];
	float fy = m->m_m[1][1];
	float fz = m->m_m[2][1];

	t.m_y = fy;
	t.m_z = fz;
	person->m_unk0x18c |= 0x40000;
	v.m_x = 0;
	v.m_y = 2000.0f;
	v.m_z = 0;
	t.m_x = fx + fx;
	t.m_y = t.m_y + t.m_y;
	t.m_z = t.m_z + t.m_z;
	person->SetExternalForce(&v);

	Vector w = *body->GetPos();

	w += t;
	body->SetPos(&w);
	loops->InitAnimIntoSlot("INAIR_LOOP", 0);
	loops->InitAnimIntoSlot("INAIR_LOOP", 1);
}

// FUNCTION: LEGORACERS2 0x499410
void cSandyBonusGame::VTable0x6c()
{
	if (m_unk0x200 == 1) {
		m_unk0xe8->VTable0x34();
		PingThePassengerOutOfTheTaxi();
		m_unk0x1a8 = 3.0f;
		m_unk0x200 = 0;
		m_unk0x78 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x499450
void cSandyBonusGame::Render()
{
	if (m_unk0x204 != -1) {
		Vector v = *m_people[m_unk0x204]->cObject::m_unk0x54->GetPos();

		v.m_y = k_unk0x53477c + v.m_y;

		sBonusListener* listener = (sBonusListener*) FUN_0047e360()->m_node;

		listener->m_unk0x10 = v;
		int h = g_renderer->FUN_004bdf00(&v);

		g_renderer->m_unk0x80->VTable0x00(2, 0, (cRenderGroup*) listener, h);
	}
}
