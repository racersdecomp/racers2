#include "speedconv.h"
#include "gamestatics.h"
#include "bonuspeople.h"
#include "unk447190.h"
#include "scripttrigger.h"

#include "maths.h"
#include "unk679e34.h"
#include "model.h"
#include "soundmanager.h"
#include "cutscene.h"
#include "gamemanager.h"
#include "secondaryfxmanager.h"

#include <float.h>
#include <math.h>
#include <stdio.h>


// Unit 0x498540-0x4994e0. 0x498540/0x498550 are the maths.h initialiser; 0x498560/0x498570
// (NoName), 0x498580/0x498590 and 0x4985b0/0x4985c0 are further dynamic initialisers.

// GLOBAL: LEGORACERS2 0x53474c
static const float k_unk0x53474c = 250.0f;

// GLOBAL: LEGORACERS2 0x534750
static const float k_unk0x534750 = 0.0f;

// GLOBAL: LEGORACERS2 0x534754
static const float k_unk0x534754 = 0.5f;

// GLOBAL: LEGORACERS2 0x534758
static const float g_unk0x534758 = 7.5f;

// GLOBAL: LEGORACERS2 0x53475c
static const float g_unk0x53475c = 4.0f;

// GLOBAL: LEGORACERS2 0x534760
static const int MyNPCs[7] = {30, 18, 23, 12, 14, 29, 26};

// GLOBAL: LEGORACERS2 0x53477c
static const float k_unk0x53477c = 3.0f;

// Indexed by m_timeGate: TimeGateValues (bonusgame.cpp).

// FUNCTION: LEGORACERS2 0x4985e0
cSandyBonusGame::cSandyBonusGame()
{
	m_pickupModel = 0;
	m_nearestPerson = -1;
}

// The deleting destructor 0x498610 is compiler-generated.
// SYNTHETIC: LEGORACERS2 0x498610
// cSandyBonusGame::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x498630
cSandyBonusGame::~cSandyBonusGame()
{
}

// FUNCTION: LEGORACERS2 0x498640
void cSandyBonusGame::Begin(int p_flag)
{
	cBonusGameManager::Begin(p_flag);

	if (p_flag) {
		m_startTime = 240.0f;
		m_targetScore = 5;
	}
	else {
		m_startTime = 300.0f;
		m_targetScore = 3;
	}

	m_maxCarriedItems = 1;
	m_gameTimer = m_startTime;
	m_bShowTarget = 0;
	m_unk0x1a0 = 0;
	m_passenger = -1;
	m_blinkTime = 0;
	m_taxiState = tTaxiStateDrivingSolo;
	m_ejectedTime = 0;
}

// FUNCTION: LEGORACERS2 0x4986b0
void cSandyBonusGame::Restart()
{
	cBonusGameManager::Restart();

	if (m_difficulty) {
		m_startTime = 240.0f;
		m_targetScore = 5;
	}
	else {
		m_startTime = 300.0f;
		m_targetScore = 3;
	}

	m_maxCarriedItems = 1;
	m_gameTimer = m_startTime;
	m_bShowTarget = 0;
	m_unk0x1a0 = 0;
	m_passenger = -1;
	m_blinkTime = 0;
	m_taxiState = tTaxiStateDrivingSolo;
	m_ejectedTime = 0;
}

// FUNCTION: LEGORACERS2 0x498720
void cSandyBonusGame::LoadTextures()
{
	cBonusGameManager::LoadTextures();

	m_pickupIconOn = gpRenderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\people full.tga", tMapTypeBase, -1, 1, 1);
	m_pickupIconOff = gpRenderer->LoadTexture("Game Data\\HUD\\Bonus Games\\PC\\people grey.tga", tMapTypeBase, -1, 1, 1);
}

// FUNCTION: LEGORACERS2 0x498770
int cSandyBonusGame::StateActive(float p_time)
{
	float time = p_time + m_blinkTime;
	m_nearestPerson = -1;
	m_blinkTime = time;

	if (time > k_unk0x534754) {
		time = time - k_unk0x534754;
		m_bShowTarget = (m_bShowTarget == 0);
		m_blinkTime = time;
	}

	float r = m_gameTimer - p_time;
	m_gameTimer = r;

	if (r < TimeGateValues[m_timeGate]) {
		m_pTimerSound->SetPitch(2.0f);
		m_pTimerSound->StartSound();
		m_timeGate++;
	}

	if (m_gameTimer < 0.0f) {
		m_gameTimer = 0;
		m_bSuccess = 0;
		PrepareEndState(0x8b);
	}

	if (m_score == m_targetScore) {
		m_bSuccess = 1;
		PrepareEndState(0x23);
	}

	switch (m_taxiState) {
	case tTaxiStateDrivingSolo:
		StateDrivingSolo(p_time);
		return 1;
	case tTaxiStateDrivingWithPassenger:
		StateDrivingWithPassenger(p_time);
		return 1;
	case tTaxiStatePickingUp:
		StatePickingUp(p_time);
		m_gameTimer = p_time + m_gameTimer;
		return 1;
	case tTaxiStateDroppingOff:
		StateDroppingOff(p_time);
		m_gameTimer = p_time + m_gameTimer;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4988d0
void cSandyBonusGame::StateDrivingSolo(float p_time)
{
	int i;

	if (m_ejectedTime > 0.0f) {
		p_time = m_ejectedTime - p_time;
		m_ejectedTime = p_time;

		if (p_time < 0.0f) {
			MakeThePassengerStandUpAgain();
			m_personState[m_passenger] = 1;
			return;
		}
	}
	else {
		i = 0;
		p_time = FLT_MAX;

		if (0 < m_numPickups) {
			for (; i < m_numPickups; i++) {
				if (m_personState[i] == 0 || m_personState[i] == 1) {
					Vector pos = *m_pRacer->GetPosition();
					Vector* personPos = m_pickups[i]->GetPos();
					Vector delta;
					delta.m_x = pos.m_x - personPos->m_x;
					delta.m_y = pos.m_y - personPos->m_y;
					delta.m_z = pos.m_z - personPos->m_z;
					float dist = delta.GetLengthSquared();

					if (dist < p_time && dist < k_unk0x53474c) {
						m_nearestPerson = i;
						p_time = dist;
					}
				}
			}
		}

		if (m_nearestPerson != -1 && (m_pRacer->GetControlData(1)->m_buttons[1] & 0x20)) {
			char name[16];

			m_passenger = m_nearestPerson;
			m_taxiState = tTaxiStatePickingUp;
			sprintf(name, "pickup%i", m_nearestPerson);
			m_pickupEvents = (cBonusSound*) cEventList::GetEventList(name);
			m_stateTime = 0;
			m_stateStep = 0;
			m_numCarriedItems = 1;
			m_personState[i] = 2;
		}
	}
}

// FUNCTION: LEGORACERS2 0x498a70
void cSandyBonusGame::StateDrivingWithPassenger(float p_time)
{
	PutThePassengerInTheTaxi();

	Vector target = *m_targets[m_passenger]->GetPos();
	Vector* taxiPos = m_pRacer->GetPosition();
	Vector delta;
	delta.m_x = target.m_x - taxiPos->m_x;
	delta.m_y = target.m_y - taxiPos->m_y;
	delta.m_z = target.m_z - taxiPos->m_z;

	if (delta.GetLengthSquared() < k_unk0x53474c) {
		char name[16];

		m_taxiState = tTaxiStateDroppingOff;
		m_personState[m_passenger] = 3;
		m_pRacer->SetIgnoreControllerInputs(1);
		m_pRacer->StopPlayerMoving(1);
		sprintf(name, "dropoff%i", m_passenger);
		m_dropoffEvents = (cBonusSound*) cEventList::GetEventList(name);
		m_stateTime = 0;
		m_stateStep = 0;
	}
}

// FUNCTION: LEGORACERS2 0x498b60
void cSandyBonusGame::StatePickingUp(float p_time)
{
	switch (m_stateStep) {
	case 1:
		if (!m_pickupEvents->IsRunning()) {
			m_pRacer->FreezePlayer(0);
			m_taxiState = tTaxiStateDrivingWithPassenger;
			gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(tScreenFadeIn, 0);
			return;
		}

		PutThePassengerInTheTaxi();
		return;
	case 0:
		p_time = p_time + m_stateTime;
		m_stateTime = p_time;

		if (p_time > k_unk0x534750) {
			if (m_pickupEvents) {
				m_pickupEvents->Activate(m_pRacer, 1);
				gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(tScreenFadeBlack, 0);
				gTheGameManager.m_pNPCTextManager->StartNPCText((eNPCType) MyNPCs[m_passenger], m_passenger + 0x121, g_unk0x534758, 0);
				MakeThePassengerSitDown();
				m_pRacer->FreezePlayer(1);
				m_stateStep = 1;
				return;
			}

			m_unk0x1a0 = 0;
			m_pRacer->FreezePlayer(0);
			MakeThePassengerSitDown();
		}
	}
}

// FUNCTION: LEGORACERS2 0x498c80
void cSandyBonusGame::StateDroppingOff(float p_time)
{
	switch (m_stateStep) {
	case 1:
		if (!m_dropoffEvents->IsRunning()) {
			m_pRacer->FreezePlayer(0);
			m_taxiState = tTaxiStateDrivingSolo;
			RemoveMinifigAndUpdateScore();
			gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(tScreenFadeIn, 0);
			return;
		}

		PutThePassengerByTheStopSign();
		return;
	case 0:
		p_time = p_time + m_stateTime;
		m_stateTime = p_time;

		if (p_time > k_unk0x534750) {
			if (m_dropoffEvents) {
				m_dropoffEvents->Activate(m_pRacer, 1);
				gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(tScreenFadeBlack, 0);
				gTheGameManager.m_pNPCTextManager->StartNPCText((eNPCType) MyNPCs[m_passenger], 0x128, g_unk0x53475c, 0);
				MakeThePassengerStandUpAgain();
				PutThePassengerByTheStopSign();
				m_pRacer->FreezePlayer(1);
				m_stateStep = 1;
				return;
			}

			m_pRacer->FreezePlayer(0);
			m_taxiState = tTaxiStateDrivingSolo;
			RemoveMinifigAndUpdateScore();
			return;
		}

		PutThePassengerInTheTaxi();
	}
}

// FUNCTION: LEGORACERS2 0x498db0
void cSandyBonusGame::LoadPickups()
{
	m_numPickups = 0;

	while (1) {
		char name[16];
		cObject* obj;

		sprintf(name, "pickup%i", m_numPickups);
		obj = cObject::GetcObject(*(&(const String24&) String24(name)), 0, 0);

		if (obj) {
			m_pickups[m_numPickups] = (cBonusPerson*) obj;
			sprintf(name, "target%i", m_numPickups);
			obj = cObject::GetcObject(*(&(const String24&) String24(name)), 0, 0);
			m_targets[m_numPickups] = (cBonusPerson*) obj;
			m_personState[m_numPickups] = 0;
			m_numPickups++;
		}
		else {
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x498e70
void cSandyBonusGame::UpdateMapHUDItems()
{
	int i = 0;
	float posBuf[2];
	sPoint* pos = (sPoint*) posBuf;
	Matrix rot;

	if (0 < m_numPickups) {
		for (; i < m_numPickups; i++) {
			cOverlay* marker = m_ppPickupOverlays[i];

			if (m_personState[i] == 0 || m_personState[i] == 1) {
				GetMapDotPosition(*pos, *m_pickups[i]->GetPos());
				marker->SetPosition(*pos);
				marker->SetVisibility(1);
			}
			else {
				marker->SetVisibility(0);
			}
		}
	}

	GetMapDotPosition(*pos, *m_pRacer->GetPosition());
	rot = *m_pRacer->GetOrientation();
	m_pPlayerOverlay->SetAngle((float) (atan2(rot.m_m[0][2], -rot.m_m[2][2]) - g_pi * 0.5f));
	m_pPlayerOverlay->SetPosition(*pos);
	m_pPlayerOverlay->SetVisibility(1);

	if (m_passenger != -1 && m_taxiState == tTaxiStateDrivingWithPassenger) {
		GetMapDotPosition(*pos, *m_targets[m_passenger]->GetPos());
		m_pTargetOverlay->SetPosition(*pos);
		m_pTargetOverlay->SetVisibility(m_bShowTarget);
	}
	else {
		m_pTargetOverlay->SetVisibility(0);
	}

	m_pMapOverlay->SetVisibility(1);
}

// FUNCTION: LEGORACERS2 0x498fe0
void cSandyBonusGame::PutThePassengerInTheTaxi()
{
	cBonusPerson* person = (cBonusPerson*) m_pickups[m_passenger];
	Quaternion* rot = ((cBonusPerson*) m_pRacer->m_pCar)->GetRot();
	sInitRacerData* slot = &gpRaceData->m_racerData[m_pRacer->m_racerID];
	Vector seat = slot->m_seatPos;
	Matrix m;

	seat.m_x = seat.m_x + 1.2f;
	seat.m_y = seat.m_y + 0.2f;
	seat.m_z = seat.m_z - 0.1f;
	m = *rot;
	seat *= m;

	Vector* pos = ((cBonusPerson*) m_pRacer->m_pCar)->GetPos();
	seat.m_x = seat.m_x + pos->m_x;
	seat.m_y = seat.m_y + pos->m_y;
	seat.m_z = seat.m_z + pos->m_z;
	person->SetPos(seat);
	person->SetRot(*rot);
	person->SetForwardDirFromQuat(*rot);
	person->m_alignRotation = 0;
	cCollisionSystem::DisableCollisions((cCollisionObject*) person->GetCollisionObject());
}

// FUNCTION: LEGORACERS2 0x499100
void cSandyBonusGame::MakeThePassengerSitDown()
{
	cBonusLoops* loops = ((cBonusPerson*) m_pickups[m_passenger])->m_pAnimMaster;

	loops->InitAnimIntoSlot("DRIVE_CENTRE", 0);
	loops->InitAnimIntoSlot("DRIVE_CENTRE", 1);
	loops->InitAnimIntoSlot("DRIVE_CENTRE", 2);
}

// FUNCTION: LEGORACERS2 0x499140
void cSandyBonusGame::MakeThePassengerStandUpAgain()
{
	cBonusPerson* person = (cBonusPerson*) m_pickups[m_passenger];

	cMobilePhysics* body = person->FUN_inline_MobileBody();
	int on;

	person->m_alignRotation = 1;
	on = 1;

	if (!body->IsMobile(0)) {
		on = 0;
	}

	body->m_pathedMobile = on;
	cCollisionSystem::EnableCollisions(person->cMobilePhysics::GetCollisionObject());

	cBonusLoops* loops = person->m_pAnimMaster;

	loops->InitAnimIntoSlot("IDLE_LOOP", 0);
	loops->InitAnimIntoSlot("IDLE_LOOP", 1);
	loops->InitAnimIntoSlot("IDLE_LOOP", 2);
}

// FUNCTION: LEGORACERS2 0x4991c0
void cSandyBonusGame::PutThePassengerByTheStopSign()
{
	cBonusPerson* target = m_targets[m_passenger];
	Vector v;
	Matrix rot;

	v.m_x = 0.5f;
	v.m_y = -0.2f;
	v.m_z = 1.5f;
	rot = *target->GetRot();
	v *= rot;

	Vector* pos = target->GetPos();
	v.m_x = v.m_x + pos->m_x;
	v.m_y = v.m_y + pos->m_y;
	v.m_z = v.m_z + pos->m_z;

	cBonusPerson* person = (cBonusPerson*) m_pickups[m_passenger];

	person->SetPos(v);
	person->SetRot(*target->GetRot());
	person->SetForwardDirFromQuat(*target->GetRot());
}

// FUNCTION: LEGORACERS2 0x499280
void cSandyBonusGame::RemoveMinifigAndUpdateScore()
{
	Vector origin;

	origin.m_x = 0;
	origin.m_y = 0;
	origin.m_z = 0;
	m_pickups[m_passenger]->SetPos(origin);
	m_passenger = -1;
	m_numCarriedItems = 0;
	m_score++;
}

// FUNCTION: LEGORACERS2 0x4992e0
void cSandyBonusGame::PingThePassengerOutOfTheTaxi()
{
	cBonusPerson* person = (cBonusPerson*) m_pickups[m_passenger];
	cBonusLoops* loops = person->m_pAnimMaster;

	cCollisionSystem::EnableCollisions(person->cMobilePhysics::GetCollisionObject());

	person->GetControl().SetPhysicsSleep(0);

	cMobilePhysics* body = person->FUN_inline_MobileBody();

	person->m_alignRotation = 1;
	body->SetPathedMobile(0);

	Matrix* m = ((cBonusPerson*) m_pRacer->m_pCar)->GetMatrix();
	Vector t;
	Vector v;

	float fx = m->m_m[0][1];
	float fy = m->m_m[1][1];
	float fz = m->m_m[2][1];

	t.m_y = fy;
	t.m_z = fz;
	person->m_skeletonDisplayOff |= 0x40000;
	v.m_x = 0;
	v.m_y = 2000.0f;
	v.m_z = 0;
	t.m_x = fx + fx;
	t.m_y = t.m_y + t.m_y;
	t.m_z = t.m_z + t.m_z;
	person->SetExternalForce(v);

	Vector w = *body->GetPos();

	w += t;
	body->SetPos(w);
	loops->InitAnimIntoSlot("INAIR_LOOP", 0);
	loops->InitAnimIntoSlot("INAIR_LOOP", 1);
}

// FUNCTION: LEGORACERS2 0x499410
void cSandyBonusGame::DropAllPickups()
{
	if (m_taxiState == tTaxiStateDrivingWithPassenger) {
		m_pGuardSound->StartSound();
		PingThePassengerOutOfTheTaxi();
		m_ejectedTime = 3.0f;
		m_taxiState = tTaxiStateDrivingSolo;
		m_numCarriedItems = 0;
	}
}

// FUNCTION: LEGORACERS2 0x499450
void cSandyBonusGame::Render()
{
	if (m_nearestPerson != -1) {
		Vector pos = *m_pickups[m_nearestPerson]->cObject::m_pPhysicsObject->GetPos();

		pos.m_y = k_unk0x53477c + pos.m_y;

		sBonusListener* listener = (sBonusListener*) cTriggerManager::Instance()->m_node;

		listener->m_position = pos;
		int h = gpRenderer->GetZOrder(&pos);

		gpRenderer->m_caches[1]->Add(tParticle, 0, listener, h);
	}
}
