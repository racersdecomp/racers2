#include "speedconv.h"
#include "startlights.h"
#include "gamestatics.h"
#include "maths.h"

#include "aisupervisor.h"
#include "gameflow.h"
#include "cheatinput.h"
#include "cinematicmanager.h"
#include "gamenet.h"
#include "inputstate.h"
#include "bergai.h"

#include <math.h>
#include <stdio.h>

#include "asmmem.h"
#include "camera.h"
#include "carai.h"
#include "checkpoint.h"
#include "controller.h"
#include "factoryrefs.h"
#include "maths.h"
#include "reverb.h"
#include "racemanager.h"
#include "battlemanager.h"
#include "model.h"
#include "window.h"
#include "unk447190.h"

#include "gameprogress.h"
#include "gamemanager.h"
#include "pickup.h"
#include "eventnames.h"
#include "uniquebricks.h"

// The concrete class made for kinds 1, 3, 5, 6 (constructor 0x4472c0).
typedef cLegoNormalRacer cAIObject0x4472c0;

// The active-cheat mask (cLegoCheatDetector::m_active, via the Secondary Manager). UNSURE-NAME (op170): an inline
// helper here, not a direct read: written out, 0x449750 drops 97.46 -> 94.74 (Vector::Dot gets inlined; the
// original calls it), so the original read it through one inline at each site. Other units read m_active directly.
inline unsigned int FUN_inline_ActiveCheats()
{
	return gTheGameManager.m_pSecondaryManager->m_pCheatDetector->m_active;
}


// Unit 0x4483b0 - 0x44b0d0. 0x4483b0 / 0x4483c0 are the maths.h initialiser; 0x4483d0 .. 0x448490
// are the dynamic initialisers of the globals below (a String24, three divisions and 0.8 * 3 - 0.8),
// not reproduced here.

// GLOBAL: LEGORACERS2 0x531950
static const float k_unk0x531950 = 2.55f;

// GLOBAL: LEGORACERS2 0x531954
static const float k_unk0x531954 = 1.4f;

// GLOBAL: LEGORACERS2 0x531958
static const float k_unk0x531958 = 3.6f;

// GLOBAL: LEGORACERS2 0x53195c
static const float k_unk0x53195c = 3.9f;

// GLOBAL: LEGORACERS2 0x56ec44
float cLegoRacer::m_CDMutedForFanfare;

// GLOBAL: LEGORACERS2 0x56ec48
float cLegoRacer::m_CDOrigVolBeforeMute;

// GLOBAL: LEGORACERS2 0x56ec4c
cLegoRacer* cLegoRacer::m_CDMuteLastRacer;

// The class name given to an AI object until a supervisor is attached: a char array in this unit's .data, ahead of
// the pointer table of LoadSounds (the original keeps it before every string literal of the unit).
// GLOBAL: LEGORACERS2 0x542c84
char g_invalidAIObjectClass[] = "cINVALIDAIObject";

// FUNCTION: LEGORACERS2 0x4484b0
cLegoRacer::cLegoRacer(sInitLegoRacer* p_desc)
	: cObject(tGeneral, p_desc, 0), m_racerID(p_desc->m_racerID), m_networkID(p_desc->m_networkID),
	  m_racerType(p_desc->m_racerType), m_racerControl(p_desc->m_controlType),
	  m_controlType(p_desc->m_controlType), m_fadeValue(0), m_wheelUpgrade(p_desc->m_wheelUpgrade),
	  m_shieldUpgrade(p_desc->m_shieldUpgrade), m_engineUpgrade(p_desc->m_engineUpgrade), m_renderInAllCameras(1),
	  m_renderCamera(0), m_aiSupervisor(0), m_aiObject(0), m_camera((cCamera*) p_desc->m_pCamera), m_snapCamera(0),
	  m_racerFlags(0), m_gripLoss(0), m_raceProgress(0), m_startBoost(0), m_torqueScale(1.0f), m_positionOffset(0.0f, 0.0f, 0.0f),
	  m_tilt(Vector(0.0f, 0.0f, 0.0f), 1.0f), m_position(0.0f, 0.0f, 0.0f), m_orientation(Vector(0.0f, 0.0f, 0.0f), 1.0f),
	  m_rage(0.0f), m_rageBoost(0.0f), m_rageRequested(0.0f), m_shieldTexture(-1), m_topDownView(1), m_topDownSwitchCount(0)
{
	m_tilt.Normalise();
	m_physicsGroup = (m_racerID + 8) * 0x80;
	m_aiObjectClass = g_invalidAIObjectClass;
	for (int i = 0; i < 6; i++) {
		m_sounds[i] = 0;
	}
}
// FUNCTION: LEGORACERS2 0x4487a0
int cLegoRacer::GetObjectSize()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x4487b0
cLegoRacer* cLegoRacer::CreateARacer(int p_player)
{
	sInitRacerData* slot = &gpRaceData->m_racerData[p_player];
	char name[24];
	sprintf(name, "Player %d", p_player);
	cObject* player = 0;
	if (slot->m_camera != -1) {
		player = FUN_inline_AIPlayers()[slot->m_camera];
	}
	sInitLegoRacer* desc = gTheGameManager.m_pRacerInitData[slot->m_racerID];
	String24 objName(name);
	desc->m_name = objName;
	desc->m_pCamera = player;
	desc->m_controlType = slot->m_controlType;
	desc->m_racerType = slot->m_racerType;
	desc->m_racerID = slot->m_racerID;
	desc->m_networkID = slot->m_networkID;
	desc->m_ghostMode = slot->m_ghostMode;
	desc->m_forceFeedback = slot->m_forceFeedback;
	desc->m_wheelUpgrade = slot->m_wheelUpgrade;
	desc->m_shieldUpgrade = slot->m_shieldUpgrade;
	desc->m_engineUpgrade = slot->m_engineUpgrade;
	cLegoRacer* object;
	switch (desc->m_racerType) {
	case tRacerTypeNormal:
	case tRacerTypeBonusGame:
	case tRacerTypeDinoBoss:
	case tRacerTypeXalaxBoss:
		object = new cAIObject0x4472c0(desc);
		break;
	case tRacerTypeMarsBoss:
		object = new cLegoMechRacer(desc);
		break;
	case tRacerTypeArcticBoss:
		object = new cLegoBergRacer(desc);
		break;
	default:
		object = 0;
		break;
	}
	object->m_ghostCar = 0;
	if (desc->m_ghostMode != 0) {
		cRacerGhostCar* replay = new cRacerGhostCar(desc->m_ghostMode);
		object->m_ghostCar = replay;
		if (replay != 0) {
			object->m_unk0x114 = replay->m_partnerPlayer;
			object->m_unk0x118 = replay->m_ghostMode;
			if ((desc->m_ghostMode & 0x18) == 0x10) {
				int value = gpRaceData->m_pRacer[desc->m_ghostMode & 3]->m_physicsGroup;
				object->m_physicsGroup = value;
				object->m_fadeValue = 1.0f;
			}
		}
	}
	object->InitialiseObject();
	return object;
}

// FUNCTION: LEGORACERS2 0x448980
void cLegoRacer::InitialiseObject()
{
	if (!GetControl().GetMemAlloced()) {
		m_aiSupervisor = 0;
		if (gTheGameManager.m_gameState == tGSRace) {
			m_aiSupervisor = gTheGameManager.m_pRaceManager->m_aiSupervisor;
		}
		else if (gTheGameManager.m_gameState == tGSBattle) {
			m_aiSupervisor = (cAISupervisor*) cObject::GetcObject(String24("AI Supervisor Battle"), 1, 0);
		}
		else if (gTheGameManager.m_gameState == tGSBonus) {
			m_aiSupervisor = (cAISupervisor*) cObject::GetcObject(String24("AI Supervisor Bonus"), 1, 0);
		}
		else if (gTheGameManager.m_gameState == tGSFoyer) {
			m_aiSupervisor = (cAISupervisor*) cObject::GetcObject(String24("AI Supervisor Explore"), 0, 0);
			if (m_aiSupervisor == 0) {
				m_aiSupervisor = (cAISupervisor*) cObject::GetcObject(String24("AI Supervisor Foyer"), 1, 0);
			}
		}
		gTheGameManager.AssignController(this);
		cController* record = gpControlInterface->GetController(this, 0, 0, 1);
		if (record) {
			cInputDevice* device = record->GetRealDevice();
			if (device) {
				device->SwitchForceFeedBack(1);
			}
		}
		if (gTheGameManager.m_pNetControl->m_mode != eNetControlModeNone) {
			gpNetworkManager->RegisterController(m_networkID, gpControlInterface->GetController(this, 0, 0, 1));
		}
		if (m_aiSupervisor != 0) {
			m_aiObject = m_aiSupervisor->RegisterObject(GetCurrentMobile(), m_aiObjectClass, 1);
		}
		LoadSounds();
		InitialiseShield();
	}
	cObject::InitialiseObject();
	m_shieldTime = 0.0f;
	m_shieldDuration = 0.0f;
	m_shieldFade = 1.0f;
	ResetForcedTexture();
	ResetForcedMaterial();
	if (m_aiSupervisor != 0) {
		m_aiObject->InitialiseObject();
		cObjectControl& flags = m_aiObject->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
		flags.SetNoAutoDelete(1);
		m_aiSupervisor->SetAIObjectSleeping((cGeneralMobile*) m_currentMobile, 1);
	}
	if (m_camera != 0) {
		m_camera->m_pTarget = m_currentMobile;
	}
	int idx = m_racerID;
	m_racerFlags = 0;
	m_cameraFov = 90.0f;
	m_startBoost = 0;
	sInitRacerData* setup = &gpRaceData->m_racerData[idx];
	m_racerType = setup->m_racerType;
	SetRacerControl(setup->m_controlType);
	m_controlType = setup->m_controlType;
	m_surface.m_unk0x04 = 0;
	m_surface.m_grip = 1.0f;
	m_surface.m_effectScale = 0;
	unsigned char zero = (unsigned char) FloatToInt(0.0f);
	m_surface.m_colour.m_r = zero;
	m_surface.m_colour.m_g = zero;
	m_surface.m_colour.m_b = zero;
	m_surface.m_colour.m_a = zero;
	m_surface.m_type = 0;
	m_gripLoss = 0;
	m_magnaTrack.Reset();
	m_magnaTrack.m_owner = this;
	m_rage = 0.0f;
	m_torqueScale = 1.0f;
	m_rageBoost = 0.0f;
	m_rageRequested = 0.0f;
	m_hitTimer = 0.0f;
	m_weaponFiredTimer = 0.0f;
	m_pitTimer = 0.0f;
	if (m_racerControl != tRacerControlCopy) {
		m_fadeValue = 0;
	}
	m_renderInAllCameras = 1;
	m_controlData = cControlData();
	m_aiControlData = cControlData();
	m_edgeControlData.Clear();
	m_aiEdgeControlData.Clear();
	m_positionOffset = Vector(0.0f, 0.0f, 0.0f);
	m_tilt = sAIQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f);
	eGameStateType mode = gTheGameManager.m_gameState;
	if (mode == tGSRace) {
		FreezePlayer(1);
	}
	if (mode != tGSFoyer) {
		char name[24];
		if (gTheGameManager.m_gameState == tGSRace) {
			sprintf(name, "Track %d Pos %d", gpRaceData->m_trackID, setup->m_startGridPos);
		}
		else if (gTheGameManager.m_gameState == tGSBattle) {
			sprintf(name, "Battle Pos %d", setup->m_startGridPos);
		}
		else if (m_racerID == 0) {
			sprintf(name, "Bonus Start");
		}
		else {
			sprintf(name, "Guard Pos %i", m_racerID);
		}
		if (HasCommandLineSwitch("/startpos") != 0) {
			GetForceFeedbackDevice("/startpos", name, 0x17);
		}
		cRaceStartPos* start = (cRaceStartPos*) cObject::GetcObject(String24(name), 1, 0);
		Vector position = start->m_pos;
		if (m_racerType == tRacerTypeMarsBoss) {
			position.m_y = position.m_y + 10.0f;
		}
		SetPosition(position, 1);
		SetOrientation(start->m_rot, 1);
		if (mode == tGSRace) {
			cGeneralMobile* driver = (cGeneralMobile*) m_currentMobile;
			m_raceProgress = gTheGameManager.m_pRaceManager->m_checkPointSupervisor->RegisterObject(driver, 1);
		}
	}
	else {
		SetRacerControl(tRacerControlHuman);
		if (m_camera != 0) {
			m_snapCamera = 1;
		}
		FreezePlayer(0);
	}
	sBrickCreationInfo* brick = setup->m_bricks.GetLastBrick();
	gTheGameManager.m_pUniqueBlocksManager->FindSeatPosition(brick->m_brick, brick->m_rot, setup->m_seatPos, 0);
	m_followCamera.m_eye = Vector(0.0f, 200.0f, 0.0f);
	m_topDownSwitchCount = 0;
	m_topDownView = 1;
	cLegoRacer::m_CDMutedForFanfare = 0.0f;
	cLegoRacer::m_CDOrigVolBeforeMute = 0.0f;
	cLegoRacer::m_CDMuteLastRacer = 0;
	if (m_ghostCar != 0) {
		m_ghostCar->ResetGhostCar(this);
	}
	if (m_racerControl != tRacerControlHuman) {
		m_forceFeedback.m_device = 0;
		return;
	}
	cController* record = gpControlInterface->GetController(this, 0, 0, 1);
	if (record == 0) {
		m_forceFeedback.m_device = 0;
		return;
	}
	cInputDevice* device = record->GetRealDevice();
	if (device == 0) {
		m_forceFeedback.m_device = 0;
		return;
	}
	m_forceFeedback.m_device = device->IsAForceFeedbackDevice() ? device : 0;
}

// FUNCTION: LEGORACERS2 0x448f40
void cLegoRacer::ShutDownObject()
{
	if (m_aiObject) {
		m_aiObject->ShutDownObject();
	}
	ShutdownShield();
	cObject::ShutDownObject();
	RemoveSounds();
	cController* record = gpControlInterface->GetController(this, 0, 0, 1);
	if (record) {
		cInputDevice* device = record->GetRealDevice();
		if (device) {
			device->RemoveAllForces();
			device->SwitchForceFeedBack(0);
		}
	}
	gTheGameManager.UnassignController(this);
	if (m_aiObject) {
		delete m_aiObject;
	}
}

// FUNCTION: LEGORACERS2 0x448fc0
int cLegoRacer::UpdateObject(float p_time)
{
	int i;
	if (m_racerControl != tRacerControlHuman && m_racerControl != tRacerControlNetwork) {
		if (m_controlType == tRacerControlHuman) {
			cControlData state;
			gpControlInterface->ReadController(this, state, 0, 1);
			m_edgeControlData.CalculateEdgeValues(state);
			m_controlData = state;
		}
		else {
			m_edgeControlData.Clear();
			m_controlData = cControlData();
		}
	}
	else {
		cControlData state;
		gpControlInterface->ReadController(this, state, 0, 0);
		m_edgeControlData.CalculateEdgeValues(state);
		m_controlData = state;
	}
	int mode = m_racerControl;
	if (mode != tRacerControlHuman && mode != tRacerControlNetwork && mode != tRacerControlCopy) {
		cControlData state;
		cAIObject* agent = m_aiSupervisor->GetAIObject(GetCurrentMobile());
		state = agent->m_input;
		m_aiEdgeControlData.CalculateEdgeValues(state);
		m_aiControlData = state;
	}
	else {
		m_aiEdgeControlData.Clear();
		m_aiControlData = cControlData();
		cRacerGhostCar* replay = m_ghostCar;
		if (replay != 0) {
			if (replay->m_ghostMode == tGhostModePlayback) {
				if (replay->m_playing == 1) {
					replay->OverlayGhostDataForFrame(this);
					SetPosition(m_ghostCar->m_pos, 1);
					SetOrientation(m_ghostCar->m_rot, 1);
				}
			}
			else {
				Vector* position = GetPosition();
				m_ghostCar->m_pos = *position;
				Quaternion* rotation = GetOrientation();
				m_ghostCar->m_rot = *rotation;
				m_ghostCar->GenerateGhostDataForFrame();
				unsigned int flags = m_raceProgress->GetStateFlags();
				if ((flags & 4) != 0) {
					// char copy + if/else (as 0x410d70): keeps the original's `movsx; and 8; shr 3`
					char c = flags;
					int lap;
					if (c & 8) {
						lap = 1;
					}
					else {
						lap = 0;
					}
					m_ghostCar->GhostLapChecker(lap);
				}
			}
		}
	}
	UpdateShield();
	m_magnaTrack.Update();
	CheckRage(p_time);
	if (m_hitTimer > 0.0f) {
		m_hitTimer = m_hitTimer - p_time;
		if (m_hitTimer < 0.0f) {
			m_hitTimer = 0.0f;
			m_racerFlags = m_racerFlags & 0xfffffffd;
		}
	}
	FUN_inline_CountDown(m_weaponFiredTimer, p_time);
	FUN_inline_CountDown(m_pitTimer, p_time);
	if (m_gripLoss > 0.0f) {
		m_gripLoss -= p_time * 0.4f;
		if (m_gripLoss < 0.0f) {
			m_gripLoss = 0;
		}
	}
	unsigned int flags;
	if (m_racerControl == tRacerControlHuman && (GetControlData(0)->m_buttons[1] & 0x40) != 0) {
		flags = m_racerFlags | 0x100;
	}
	else {
		flags = m_racerFlags & 0xfffffeff;
	}
	m_racerFlags = flags;
	if (cLegoRacer::m_CDMutedForFanfare > 0.0f && this == cLegoRacer::m_CDMuteLastRacer) {
		cLegoRacer::m_CDMutedForFanfare = cLegoRacer::m_CDMutedForFanfare - p_time;
		if (cLegoRacer::m_CDMutedForFanfare <= 0.0f) {
			cLegoRacer::m_CDMutedForFanfare = 0.0f;
			cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
			sound->CdSetVol(cLegoRacer::m_CDOrigVolBeforeMute, cLegoRacer::m_CDOrigVolBeforeMute);
			cLegoRacer::m_CDOrigVolBeforeMute = 0.0f;
			cLegoRacer::m_CDMuteLastRacer = 0;
		}
	}
	unsigned int bits;
	if (m_raceProgress != 0 && ((bits = m_raceProgress->GetStateFlags()) & 1) != 0) {
		char c = bits;
		int bit2;
		if (c & 4) {
			bit2 = 1;
		}
		else {
			bit2 = 0;
		}
		cGeneralMobile* car = (cGeneralMobile*) m_currentMobile;
		cLegoAIObject* ai = (cLegoAIObject*) m_aiSupervisor->GetAIObject(car);
		Quaternion* rotation = ((cGeneralMobile*) m_currentMobile)->GetRot();
		Vector* position = car->GetPos();
		ai->m_savedPos2 = *position;
		ai->m_savedRot2 = *rotation;
		cAISection** track = &ai->m_section;
		if (*track != 0) {
			ai->m_lastSection = *track;
			ai->m_lastQuad = ai->m_quad;
			ai->m_supervisor->FindWhereIAm(track, &ai->m_quad, *ai->m_car->GetPos());
			Matrix* matrix = ai->m_car->GetMatrix();
			int index = ai->m_quad;
			cAISection* t = *track;
			Vector forward = Vector(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
			if (forward.Dot(t->m_quads[index].m_dir) < 0.9f) {
				Vector none;
				Vector up;
				// Vector::Set at both (cln1): the 2 inline sites the INLINE-PADs stood for (record 5 calls SetAxis).
				up.Set(0.0f, 1.0f, 0.0f);
				none.Set(0.0f, 0.0f, 0.0f);
				ai->m_savedPos2 = t->m_quads[index].m_pos;
				ai->m_savedPos2.m_y = ai->m_savedPos2.m_y + 0.5f;
				ai->m_savedRot2.CreateLineOfSightOri(t->m_quads[index].m_dir, none, up, 0);
			}
		}
		ai->m_reverseCount = 0;
		ai->m_hasSaved2 = 1;
		// One PlaySound call (PS2: a single call after an `s0 != -1` test). c2 threads the -1 test on every edge
		// where `sound` is a constant (THREAD-1), so each arm reaches the call directly and the 20-byte
		// call + epilogue tail is copied into each arm (TAIL-DUP); the 2/3 arms are if/else of constants so the
		// threading sees them before c2 if-converts them to `setne; add 2` (a `(x != 1) + 2` keeps the -1 test).
		int sound = -1;
		if (m_racerControl != tRacerControlHuman) {
			if (m_controlType == tRacerControlHuman && m_raceProgress->GetLap() > m_raceProgress->GetNumLaps() && bit2 != 0) {
				if (m_raceProgress->GetRacePosition() == 1) {
					sound = cLegoRacer::tSoundWin;
				}
				else {
					sound = cLegoRacer::tSoundLose;
				}
			}
		}
		else {
			if (bit2 != 0) {
				cCheckPointObjectInfo* progress = m_raceProgress;
				if (progress->GetLap() == progress->GetNumLaps()) {
					sound = cLegoRacer::tSoundFinalLap;
				}
				else if (m_raceProgress->GetLap() > m_raceProgress->GetNumLaps()) {
					if (m_raceProgress->GetRacePosition() == 1) {
						sound = cLegoRacer::tSoundWin;
					}
					else {
						sound = cLegoRacer::tSoundLose;
					}
				}
			}
			if (sound == -1 && (m_raceProgress->GetStateFlags() & 2) == 0) {
				sound = cLegoRacer::tSoundCheckpoint;
			}
		}
		if (sound != -1) {
			PlaySound((eRacerSounds) sound);
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x449640
void cLegoRacer::SetRacerControl(int p_mode)
{
	if (m_racerControl != tRacerControlComputer && p_mode == tRacerControlComputer) {
		cLegoAIObject* driver = (cLegoAIObject*) m_aiSupervisor->GetAIObject(GetCurrentMobile());
		driver->SwitchingToAIControl();
	}
	m_racerControl = p_mode;
	if (gTheGameManager.m_gameState != tGSFoyer) {
		m_aiSupervisor->SetAIObjectSleeping((cGeneralMobile*) m_currentMobile, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4496a0
void cLegoRacer::FreezePlayer(int p_flag)
{
	if (p_flag) {
		KillPlayerMotion();
	}
	SetIgnorePlayerInputs(p_flag);
	StopPlayerMoving(p_flag);
}

// FUNCTION: LEGORACERS2 0x4496d0
void cLegoRacer::ChangeCurrentMobile(cGeneralMobile* p_a, cGeneralMobile* p_b)
{
	if (gTheGameManager.m_gameState != tGSFoyer) {
		m_aiSupervisor->ChangeRegisteredObject(p_a, p_b);
		if (gTheGameManager.m_gameState == tGSRace) {
			gTheGameManager.m_pRaceManager->m_checkPointSupervisor->ChangeRegisteredObject(p_a, p_b);
		}
	}
	m_currentMobile = p_b;
}

// FUNCTION: LEGORACERS2 0x449730
void cLegoRacer::StartSequenceInitiated()
{
	cLegoAIObject* driver = (cLegoAIObject*) m_aiSupervisor->GetAIObject(GetCurrentMobile());
	driver->StartSequenceInitiated();
}

// FUNCTION: LEGORACERS2 0x449750
int cLegoRacer::ProcessNormalRacerCamera(cCamera* p_camera, int& p_result, float p_distance, float p_height)
{
	if (cCinematicDirector::Instance()->GetViewportState(m_racerID) == tViewportDirected) {
		return 0;
	}
	float raise;		// also the sideways offset below: one variable in the original (res5, ilsolve E1)
	// The car (m_currentMobile) is re-read at every use in the original.
	if ((FUN_inline_ActiveCheats() & (1 << tLegoCheatTopDown)) != 0) {
		Vector position = *((cGeneralMobile*) m_currentMobile)->GetPos();
		cReverbAreaManager* reverb = gTheGameManager.m_pReverbAreaManager;
		int blocked = (int) reverb->GetReverbArea(position);
		int cond = (blocked == 0 && !(bool) (m_racerFlags & 4)) ? 1 : 0;
		if (cond != m_topDownView) {
			if (++m_topDownSwitchCount >= 5) {
				m_topDownSwitchCount = 0;
				m_topDownView = m_topDownView == 0;
				m_snapCamera = 1;
			}
		}
		else if (0 < m_topDownSwitchCount) {
			m_topDownSwitchCount = m_topDownSwitchCount - 1;
		}
		if (m_topDownView != 0) {
			Vector dir;
			dir.m_x = -1.0f;
			dir.m_y = 0.0f;
			dir.m_z = 0.0f;
			if (gpRaceData->m_raceType != tRaceTypeBonusGame && gpRaceData->m_raceType != tRaceTypeBattle) {
				int track = gpRaceData->m_worldID;
				if (track == tWorldMars) {
					dir.m_x = 1.0f;
				}
				else if (track == tWorldArctic || track == tWorldDino || track == tWorldXalax) {
					dir.m_x = 0.0f;
					dir.m_z = 1.0f;
				}
			}
			Vector target = position;
			Vector* vel = &((cGeneralMobile*) m_currentMobile)->GetVel();
			p_distance = ((vel->GetLength() * g_mpsToMph) * 0.4f) + 24.0f;
			if (gpRaceData->m_worldID == tWorldDino && p_distance > 32.0f) {
				p_distance = 32.0f;
			}
			target.m_y = target.m_y + p_distance;
			p_camera->PointAtThereFromHere(target, position, dir);
			Matrix* matrix = ((cGeneralMobile*) m_currentMobile)->GetMatrix();
			Vector right;
			right.Set(matrix->m_m[0][0], matrix->m_m[1][0], matrix->m_m[2][0]);
			raise = (right.m_z * p_distance) * 0.5f;
			right.m_x = (right.m_x * p_distance) * 0.66666f;
			if (gpRaceData->m_gameType == tGameTypeSplitScreen) {
				raise = raise * 0.5f;
				right.m_x = right.m_x * 0.5f;
			}
			if ((m_racerFlags & 0x100) == 0) {
				target.m_x = target.m_x - raise;
				target.m_z = target.m_z + right.m_x;
			}
			else {
				target.m_x = target.m_x + raise;
				target.m_z = target.m_z - right.m_x;
			}
			if (m_snapCamera != 0) {
				m_snapCamera = 0;
			}
			else {
				target *= 0.1f;
				m_followCamera.m_eye *= 0.9f;
				target += m_followCamera.m_eye;
			}
			p_camera->SetPos(target);
			Vector* prev = &m_followCamera.m_eye;
			*prev = target;
			*prev = *p_camera->GetPos();
			Vector* delta = &m_followCamera.m_delta;
			*delta = target;
			*delta -= position;
			p_result = 1;
			return 1;
		}
	}
	if (gpRaceData->m_gameType == tGameTypeSplitScreen) {
		p_height = p_height * 0.7f;
	}
	switch (gTheGameManager.m_gameState) {
	case tGSRace:
		if (gTheGameManager.m_pRaceManager->m_state < tRaceManagerStateRacing) {
			p_distance = p_distance * 1.5f;
			p_height = 0.0f;
		}
		break;
	case tGSBattle:
		if (gTheGameManager.m_pBattleManager->m_state < tBattleStatePlaying) {
			p_distance = p_distance * 1.5f;
			p_height = 0.0f;
		}
		break;
	}
	Vector pos = *((cGeneralMobile*) m_currentMobile)->GetPos();
	Matrix* matrix = ((cGeneralMobile*) m_currentMobile)->GetMatrix();
	Vector forward;
	forward.Set(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
	Vector up;
	up.Set(matrix->m_m[0][1], matrix->m_m[1][1], matrix->m_m[2][1]);
	Vector lift;
	lift.m_x = 0.0f;
	lift.m_y = 1.0f;
	lift.m_z = 0.0f;
	if ((m_racerFlags & 4) != 0) {
		float s = m_magnaTrack.m_fade;
		if (s == 1.0f) {
			lift = up;
		}
		else {
			lift *= 1.0f - s;
			lift.AddScaled(up, s);
			lift.Normalise();
		}
	}
	if (!(AbsBits(lift.m_x - forward.m_x) > 0.0001f) && !(AbsBits(lift.m_y - forward.m_y) > 0.0001f)
		&& !(AbsBits(lift.m_z - forward.m_z) > 0.0001f)) {
		forward = Vector(0.0f, 0.0f, -1.0f);
	}
	else {
		m_followCamera.m_forward = forward;
	}
	pos.m_x = lift.m_x * 3.0f + pos.m_x;
	pos.m_y = lift.m_y * 3.0f + pos.m_y;
	pos.m_z = lift.m_z * 3.0f + pos.m_z;
	Vector* prev = &m_followCamera.m_eye;
	int snap = m_snapCamera;
	Vector current = *prev;
	raise = (p_distance * p_height) * 0.5f;
	float back = -p_distance;
	Vector want;
	want.m_x = back * forward.m_x;
	float tmp_fy = forward.m_y;
	want.m_y = tmp_fy * back;
	want.m_z = back * forward.m_z;
	want.AddScaled(up, raise);
	want += pos;
	Vector offset = want;
	if (snap != 0) {
		m_snapCamera = 0;
	}
	else {
		offset -= current;
		Vector* vel = &((cGeneralMobile*) m_currentMobile)->GetVel();
		float blend = 0.04f;
		float along = forward.Dot(*vel);
		if (along < 0.0f) {
			blend = along * -0.01f;
			if (blend > 0.4f) {
				blend = 0.4f;
			}
			blend = blend + 0.04f;
		}
		offset *= blend;
		current += offset;
		Vector rel = current;
		rel -= pos;
		float length = rel.GetLength();
		if (length > p_distance * 1.5f) {
			rel *= (p_distance * 1.5f) / length;
		}
		current = pos;
		current += rel;
		offset = current;
	}
	want = offset;
	p_camera->PointAtThereFromHere(want, pos, lift);
	*prev = *p_camera->GetPos();
	if ((m_racerFlags & 0x100) != 0) {
		// the original overwrites want with the eye and pos with the look-at point, and the final
		// offset below is taken from the overwritten values
		want = pos;
		pos = want;
		want.AddScaled(lift, 3.0f);
		pos.m_x = pos.m_x - forward.m_x * 10.0f;
		pos.m_y = pos.m_y - forward.m_y * 10.0f;
		pos.m_z = pos.m_z - forward.m_z * 10.0f;
		p_camera->PointAtThereFromHere(want, pos, lift);
	}
	unsigned int cheats = FUN_inline_ActiveCheats();
	if ((cheats & (1 << tLegoCheatWideAngleCam)) != 0 && (cheats & (1 << tLegoCheatTopDown)) == 0) {
		Vector* v = &((cGeneralMobile*) m_currentMobile)->GetVel();
		float speed = (v->GetLength() * g_mpsToMph) * 0.0076923077f;
		if (1.0f < speed) {
			speed = 1.0f;
		}
		float fov = (speed * 50.0f + 90.0f) * 0.25f + m_cameraFov * 0.75f;
		m_cameraFov = fov;
		p_camera->m_fov = fov;
		Vector* delta = &m_followCamera.m_delta;
		*delta = want;
		*delta -= pos;
		p_result = 1;
		return 1;
	}
	p_camera->m_fov = 90.0f;
	Vector* delta = &m_followCamera.m_delta;
	*delta = want;
	*delta -= pos;
	p_result = 1;
	return 1;
}

// FUNCTION: LEGORACERS2 0x44a160
void cLegoRacer::UpdateRage(float p_time)
{
	p_time = p_time + m_rage;
	m_rage = p_time;
	if (p_time > 1.0f) {
		m_rage = 1.0f;
		return;
	}
	if (p_time < 0.0f) {
		m_rage = 0.0f;
	}
}

// FUNCTION: LEGORACERS2 0x44a1b0
void cLegoRacer::CheckRage(float p_time)
{
	if (m_rageRequested != 0.0f) {
		if (m_rage != 0.0f && m_rageBoost == 0.0f) {
			if (m_rage == 1.0f) {
				m_rageBoost = 0.5f;
			}
			else {
				m_rageBoost = 0.25f;
			}
		}
		if (m_rage > 0.0f) {
			m_rage = m_rage - p_time * 0.2f;
			if (m_rage <= 0.0f) {
				m_rage = 0.0f;
				m_rageBoost = 0.0f;
			}
		}
	}
	else {
		m_rageBoost = 0.0f;
	}
	m_rageRequested = 0.0f;
}

// FUNCTION: LEGORACERS2 0x44a280
void cLegoRacer::ProcessMessage(String24& p_name, void* p_data)
{
	const String24* name = &p_name;
	if (*name == g_hitAPickup) {
		if (m_ghostCar == 0 || m_ghostCar->m_ghostMode != tGhostModePlayback) {
			sAIMessage message;
			message.m_racer = this;
			message.m_pickup = (void*) p_data;
			FUN_inline_AIEvents()->ProcessMessage(LRMSG_PlayerWantsWeapon, &message);
		}
	}
	if (*name == LRMSG_HitRacer) {
		if (gTheGameManager.m_gameState == tGSBonus) {
			FUN_inline_AIOverlay()->VTable0x6c();
			return;
		}
		cLegoWeapon* entity = FUN_inline_AIEvents()->DoesRacerHaveAWeapon(this);
		if (entity == 0) {
			return;
		}
		entity->ProcessMessage(LRMSG_HitRacer, (void*) p_data);
		return;
	}
	if (*name == g_hitAGoldenBrick) {
		if (m_racerControl == tRacerControlHuman) {
			PlaySound(tSoundGold);
			gTheGameManager.m_pStoryManager->GoldenBrickCollected((cGoldenBrick*) p_data);
		}
	}
	if (*name == g_hitABonusVortex) {
		if (m_racerControl == tRacerControlHuman) {
			gTheGameManager.m_pStoryManager->BonusVortexActivated((cBonusVortex*) p_data);
		}
	}
	if (*name == g_hitByCorkScrew) {
		HitRacerWithWeapon(4, 255.0f, 0);
	}
	if (*name == g_hitBySlizer) {
		HitRacerWithWeapon(5, 0.0f, 0);
		((cLegoAIObject*) p_data)->PinkMe();
	}
	if (*name == LRMSG_HitByBloodhound) {
		HitRacerWithWeapon(3, 170.0f, 0);
	}
	if (*name == g_hitAnIceSpike) {
		HitRacerWithWeapon(9, 200.0f, 0);
	}
	if (*name == g_hitABonusPickup) {
		if (m_racerControl == tRacerControlHuman) {
			FUN_inline_AIOverlay()->VTable0x68((void*) p_data);
		}
	}
}

// FUNCTION: LEGORACERS2 0x44a4c0
void cLegoRacer::BeginCutScene()
{
	int old = m_mode;
	m_mode = 5;
	m_modeBeforeCutScene = old;
}

// FUNCTION: LEGORACERS2 0x44a4e0
void cLegoRacer::EndCutScene()
{
	m_mode = m_modeBeforeCutScene;
}

// FUNCTION: LEGORACERS2 0x44a4f0
cControlData* cLegoRacer::GetControlData(int p_flag)
{
	if (p_flag || m_racerControl == tRacerControlHuman || m_racerControl == tRacerControlNetwork) {
		return &m_controlData;
	}
	return &m_aiControlData;
}

// FUNCTION: LEGORACERS2 0x44a520
sEdgeControlData* cLegoRacer::GetEdgeControlData(int p_flag)
{
	if (p_flag || m_racerControl == tRacerControlHuman || m_racerControl == tRacerControlNetwork) {
		return &m_edgeControlData;
	}
	return &m_aiEdgeControlData;
}

// FUNCTION: LEGORACERS2 0x44a550
void cLegoRacer::SetIgnoreControllerInputs(int p_flag)
{
	if (p_flag != 0) {
		m_racerFlags = m_racerFlags | 1;
	}
	else {
		m_racerFlags = m_racerFlags & 0xfffffffe;
	}
	if (gTheGameManager.m_gameState != tGSFoyer) {
		m_aiSupervisor->SetAIObjectSleeping((cGeneralMobile*) m_currentMobile, p_flag);
	}
}

// FUNCTION: LEGORACERS2 0x44a590
cRacerGhostCar::cRacerGhostCar(unsigned int p_flags)
{
	m_playing = 0;
	m_ghostMode = (p_flags >> 3) & 3;
	m_partnerPlayer = p_flags & 3;
	m_frame = 0;
	m_entryIndex = 0;
	m_numRecorded = 0;
}

// FUNCTION: LEGORACERS2 0x44a5c0
void cRacerGhostCar::ResetGhostCar(cLegoRacer* p_object)
{
	m_playing = 0;
	m_frame = 0;
	m_entryIndex = 0;
	m_numRecorded = 0;
	if (m_ghostMode == tGhostModePlayback) {
		p_object->m_fadeValue = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x44a5f0
void cRacerGhostCar::OverlayGhostDataForFrame(cLegoRacer* p_object)
{
	unsigned int count = m_entryIndex;
	if (count == m_numRecorded) {
		m_playing = 0;
		p_object->m_fadeValue = 1.0f;
	}
	else {
		unsigned int step = count >= m_numRecorded - 1 ? m_lastStep : 3;
		if (m_frame % step == 0) {
			Vector* position = &m_entries[count].m_pos;
			m_pos = *position;
			m_rot = m_entries[count].m_rot;
			m_entryIndex = m_entryIndex + 1;
		}
		else {
			Quaternion current;
			current = m_entries[count].m_rot;
			Quaternion previous;
			previous = m_entries[m_entryIndex - 1].m_rot;
			float t = (float) (int) (m_frame % step) / (float) (int) step;
			m_pos.LinearInterpolation(m_entries[m_entryIndex].m_pos, m_entries[m_entryIndex - 1].m_pos, t);
			m_rot.LinearInterpolatation(current, previous, t);
			p_object->m_fadeValue = 0.75f;
		}
		m_frame = m_frame + 1;
	}
}

// FUNCTION: LEGORACERS2 0x44a710
void cRacerGhostCar::GenerateGhostDataForFrame()
{
	if (gTheGameManager.m_pRaceManager->m_state == tRaceManagerStateRacing && m_entryIndex < 18000) {
		if (m_frame % 3 == 0) {
			m_entries[m_entryIndex].m_pos = m_pos;
			cCompressedQuat* packed = &m_entries[m_entryIndex].m_rot;
			m_entryIndex = m_entryIndex + 1;
			*packed = m_rot;
		}
		m_frame = m_frame + 1;
	}
}

// FUNCTION: LEGORACERS2 0x44a780
void cRacerGhostCar::GhostLapChecker(int p_save)
{
	cRacerGhostCar* target;
	char* copyDestination;
	if (m_ghostMode == tGhostModeRecord) {
		m_lastStep = m_frame % 3;
		if (m_lastStep == 0) {
			m_lastStep = 3;
		}
		target = gpRaceData->m_pRacer[m_partnerPlayer]->m_ghostCar;
		if (m_entryIndex < 18000) {
			m_numRecorded = m_entryIndex;
			m_entries[m_entryIndex].m_pos = m_pos;
			cCompressedQuat* packed = &m_entries[m_entryIndex].m_rot;
			*packed = m_rot;
			if (p_save == 1) {
				p_save = (int) &m_entries;
				copyDestination = (char*) &target->m_entries;
				COPY_VARS(copyDestination, p_save, 0x46500, copyReplay);
				target->m_numRecorded = m_numRecorded;
				target->m_lastStep = m_lastStep;
			}
		}
		target->m_playing = 1;
		target->m_frame = 0;
		target->m_entryIndex = 0;
		m_numRecorded = 0;
		m_frame = 0;
		m_entryIndex = 0;
	}
}

// FUNCTION: LEGORACERS2 0x44a870
int cLegoRacer::GetCinematicInterestRating()
{
	cLegoWeapon* entity = FUN_inline_AIEvents()->DoesRacerHaveAWeapon(this);
	if (entity != 0 && entity->m_kind == tWeaponStealth) {
		return 0;
	}
	if (m_hitTimer > 0.0f) {
		return 10;
	}
	if (m_weaponFiredTimer > 0.0f) {
		return 9;
	}
	if (m_rageRequested != 0.0f) {
		return 6;
	}
	if (m_pitTimer > 0.0f) {
		return 5;
	}
	if (m_mode != tRacerModeOnFoot) {
		return m_raceProgress->GetRacePosition() != 1 ? 4 : 7;
	}
	return 3;
}

// FUNCTION: LEGORACERS2 0x44a920
void cLegoRacer::LoadSounds()
{
	static String24 s_names[6] = {
		String24("RacerSoundCheckPoint"), String24("RacerSoundFinalLap"),    String24("RacerSoundWin"),
		String24("RacerSoundLose"),       String24("RacerSoundGoldenBrick"), String24("RacerSoundCarBonus"),
	};
	static const char* s_files[6] = {
		"Game Data\\sounds\\common\\Checkpt.vag",
		"Game Data\\sounds\\fanfare\\ff_flap.vag",
		"Game Data\\sounds\\fanfare\\ff_win.vag",
		"Game Data\\sounds\\fanfare\\ff_lose.vag",
		"Game Data\\sounds\\fanfare\\ff_gold.vag",
		"Game Data\\sounds\\fanfare\\ff_carbo.vag",
	};
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	for (int i = 0; i < 6; i++) {
		bool silent = m_controlType != tRacerControlHuman || (i == 4 && gpRaceData->m_adventureMode == 0);
		if (silent) {
			m_sounds[i] = 0;
		}
		else {
			sFileName file(s_files[i]);
			sInitSoundEffect desc(s_names[i], file, m_name);
			sound->SfxAddSound(&desc, this, 0);
			cSoundVoice* voice = sound->SfxGetSound(this, &s_names[i]);
			m_sounds[i] = voice;
			float volume = 0.75f;
			if (i != 0) {
				volume = 1.0f;
			}
			voice->SetPriority(6);
			m_sounds[i]->SetVol(volume, volume);
			m_sounds[i]->SetFlags(0x100);
		}
	}
}

// FUNCTION: LEGORACERS2 0x44ab90
void cLegoRacer::RemoveSounds()
{
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	cSoundVoice** voice = &m_sounds[5];
	int i = 6;
	do {
		if (*voice != 0) {
			sound->SfxRemoveSound(*voice);
			*voice = 0;
		}
		voice--;
		i--;
	} while (i != 0);
}

// FUNCTION: LEGORACERS2 0x44abd0
void cLegoRacer::PlaySound(eRacerSounds p_index) const
{
	cSoundVoice* voice = m_sounds[p_index];
	if (voice != 0) {
		voice->StartSound();
	}
	float level;
	switch (p_index) {
	case tSoundWin:
		level = k_unk0x53195c;
		break;
	case tSoundLose:
		level = k_unk0x531958;
		break;
	case tSoundFinalLap:
		level = k_unk0x531954;
		break;
	case tSoundGold:
		level = 5.0f;
		break;
	case tSoundCarBonus:
		level = k_unk0x531950;
		break;
	default:
		return;
	}
	if (cLegoRacer::m_CDMutedForFanfare == 0.0f) {
		cLegoRacer::m_CDMutedForFanfare = level;
		cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
		float left;
		sound->CdGetVol(&left, &left);
		float volume = 0.11f;
		cLegoRacer::m_CDOrigVolBeforeMute = left;
		if (left < 0.11f) {
			volume = left;
		}
		cLegoRacer::m_CDMuteLastRacer = (cLegoRacer*) this;
		sound->CdSetVol(volume, volume);
		return;
	}
	if (level > cLegoRacer::m_CDMutedForFanfare) {
		cLegoRacer::m_CDMutedForFanfare = level;
		cLegoRacer::m_CDMuteLastRacer = (cLegoRacer*) this;
	}
}

// FUNCTION: LEGORACERS2 0x44ace0
void cLegoRacer::SetForcedTexture(const cTextureBlend* p_texture)
{
	m_forcedTexture = *p_texture;
}

// FUNCTION: LEGORACERS2 0x44ad00
void cLegoRacer::SetForcedMaterial(int p_value)
{
	m_forcedMaterial = p_value;
}

// FUNCTION: LEGORACERS2 0x44ad10
void cLegoRacer::ResetForcedTexture()
{
	m_forcedTexture.m_effect = -1;
	m_forcedTexture.m_textureIndex = -1;
}

// FUNCTION: LEGORACERS2 0x44ad30
void cLegoRacer::ResetForcedMaterial()
{
	m_forcedMaterial = -1;
}

// A colour value of the shield material, built as a temporary and copied as one block.

// FUNCTION: LEGORACERS2 0x44ad40
void cLegoRacer::InitialiseShield()
{
	if (CanHaveShield() == 1) {
		cMaterialProps desc;
		desc.m_diffuse = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_ambient = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_specular = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_emissive = sMaterialColourValue(2.0f, 2.0f, 0.0f, 1.0f);
		desc.m_power = 0.0f;
		desc.m_transparency = 0.5f;
		desc.m_transparencyType = tAdditiveAlpha;
		desc.SetAnimName("MSHIELD");
		m_shieldMaterial = gpRenderer->LoadMaterial(desc, 1);
		int texture = gpRenderer->LoadTexture("game data\\common\\textures\\shield\\shield.tga", tMapTypeSpecular, -1, 1, 1);
		m_shieldTime = 0.0f;
		m_shieldDuration = 0.0f;
		m_shieldTexture = texture;
		m_shieldFade = 1.0f;
		return;
	}
	m_shieldTexture = -1;
}

// FUNCTION: LEGORACERS2 0x44ae80
void cLegoRacer::ShutdownShield()
{
	if (CanHaveShield() == 1) {
		gpRenderer->UnloadTexture(m_shieldTexture, 1);
		gpRenderer->UnloadMaterial(m_shieldMaterial);
	}
}

// FUNCTION: LEGORACERS2 0x44aec0
void cLegoRacer::UpdateShield()
{
	if (m_shieldTexture != -1 && m_shieldTime > 0.0f) {
		if (m_shieldDuration - 0.2f < m_shieldTime) {
			m_shieldFade = 1.0f - (m_shieldDuration - m_shieldTime) * 5.0f;
		}
		else {
			float limit = m_shieldDuration - 2.0f;
			if (limit < m_shieldTime) {
				m_shieldFade = 0.0f;
			}
			else {
				m_shieldFade = (limit - m_shieldTime) / limit;
			}
		}
		gTheGameManager.SetShieldAnimator(m_pRenderObject, m_shieldFade);
		m_shieldTime = m_shieldTime - cAtomPhysics::PhysicsDeltaTime;
		if (m_shieldTime < 0.0f) {
			m_shieldTime = 0.0f;
			ResetForcedTexture();
			ResetForcedMaterial();
		}
	}
}

// FUNCTION: LEGORACERS2 0x44afb0
void cLegoRacer::TriggerShield(float p_unused)
{
	if (m_shieldTexture != -1 && gpRaceData->m_adventureMode != 0) {
		if (m_racerType != tRacerTypeMarsBoss) {
			cStoryManager* save = gTheGameManager.m_pStoryManager;
			if (save->m_medals.HasCarUpgrade(tCarUpgradeShield) == 0) {
				return;
			}
		}
		if (m_shieldTime <= 0.0f) {
			cTextureBlend record;
			record.m_textureIndex = (short) m_shieldTexture;
			record.m_effect = 1;
			record.m_coordIndex = 0;
			record.m_tilingInfo = 0;
			SetForcedTexture(&record);
			SetForcedMaterial(m_shieldMaterial);
			UpdateShield();
			m_shieldTime = 2.5f;
			m_shieldDuration = 2.5f;
		}
	}
}

// FUNCTION: LEGORACERS2 0x44b060
int cLegoRacer::CanHaveShield()
{
	if (gpRaceData->m_adventureMode != 0) {
		if (m_racerType == tRacerTypeMarsBoss) {
			return 1;
		}
		if (m_shieldUpgrade > 0.0f) {
			return 1;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x44b0a0
int cLegoRacer::IsStealthy()
{
	cWeaponsManager* weapons = FUN_inline_AIEvents();
	cLegoWeapon* entity = weapons->DoesRacerHaveAWeapon(this);
	if (entity == 0) {
		return 0;
	}
	if (entity->m_kind != tWeaponStealth) {
		return 0;
	}
	return entity->m_state == tWeaponStateInUse;
}

// 90.0f that bonusai.cpp reads from memory (0x531938, this unit's .rdata; defined after any use here).
