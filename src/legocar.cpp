#include "speedconv.h"
#include "gamestatics.h"
#include "startlights.h"
#include "legocar.h"
#include "mathmacros.h"
#include <math.h>
#include <string.h>
// UNSURE-NAME: a max() whose expansion is (a) < (b) ? (b) : (a); the windows.h form (a > b ? a : b) measured 98.33 / 99.74 here.
#define LR2MAX(a, b) ((a) < (b) ? (b) : (a))
#include "camera.h"
#include "unk447190.h"
#include "objflags.h"
#include "descinit.h"
#include "contactresponse.h"
#include "surfacemanager.h"
#include "racemanager.h"
#include "terrain2.h"
#include "terrain.h"
#include "gamemanager.h"
#include "bonusgame.h"
#include "eventnames.h"
#include "random.h"
#include "impactsounds.h"
#include "constraint.h"
#include "legowheel.h"
#include "collisionbody.h"
#include "sphere.h"
#include "collision.h"
#include "unk679e34.h"
#include "debug.h"


// The unit starts with its static initialisers: 2 pi (maths.h), NoName, float constants, wheel model names and
// the factory.

// UNSURE-NAME: state read as an inline accessor (PS2 reads the member directly; its name is not in LR2.MAP).
static inline eGameStateType GetGameState() { return gTheGameManager.m_gameState; }

// GLOBAL: LEGORACERS2 0x531580
const float g_unk0x531580 = 0.1f;

// GLOBAL: LEGORACERS2 0x531584
const float g_unk0x531584 = 25.0f;
// GLOBAL: LEGORACERS2 0x531590
const float cLegoCar::m_CloseCamDist = 5.0f;
// GLOBAL: LEGORACERS2 0x531594
const float cLegoCar::m_TurboCamDist = 8.0f;
// GLOBAL: LEGORACERS2 0x531598
const float cLegoCar::m_cMaxPitTimer = 0.3f;

// GLOBAL: LEGORACERS2 0x56d998
sFileName gLegoWheelModelFileNames[14] = {
	sFileName("Game Data\\Arctic\\Cars\\Models\\buggy_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\adventures\\wheel jeep.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\chill_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\freeze_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\lightor_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\warrior_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\duster_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\ghost_wheel.MD2"),
	sFileName("Game Data\\objects\\bricks\\car_craze\\wheels\\snake_wheel.MD2"),
	sFileName("Game Data\\Arctic\\Cars\\Models\\buggy_wheel.MD2"),
	sFileName("Game Data\\Arctic\\Cars\\Models\\buggy_wheel.MD2"),
	sFileName("Game Data\\Arctic\\Cars\\Models\\buggy_wheel.MD2"),
	sFileName("Game Data\\Arctic\\Cars\\Models\\buggy_wheel.MD2"),
	sFileName("Game Data\\Arctic\\Cars\\Models\\buggy_wheel.MD2")};

// GLOBAL: LEGORACERS2 0x56d6b8
cRegisterLegoCar RegisterLegoCar = cRegisterLegoCar("cLegoCar");


// FUNCTION: LEGORACERS2 0x4408a0
cLegoCar::cLegoCar(sInitLegoCar* p_desc)
	: cCar(p_desc), m_racer(p_desc->m_racer), m_surface(0), m_turboBoost(0), m_unk0x204(0),
	  m_carFlags(0), m_torqueBonus(0), m_gripBonus(0), m_sndWheelSpeed(0), m_sndWheelSlip(0), m_skidFade(0),
	  m_boostSoundLevel(0), m_lastImpactSoundFrame(0), m_bricks(p_desc->m_bricks), m_shellManager(0), m_joltImpact(0),
	  m_sfxImpact(0), m_impactSfx(0)
{
	for (int i = 0; i < 4; i++) {
		m_wheels[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x440950
int cLegoCar::GetObjectSize()
{
	return sizeof(cLegoCar);
}

// SYNTHETIC: LEGORACERS2 0x440960
// cLegoCar::`scalar deleting destructor'

// Out of line; the body is the inlined ~cGeneralMobileFadable.
// FUNCTION: LEGORACERS2 0x440980
cLegoCar::~cLegoCar()
{
}

// cGeneralMobileFadable::`scalar deleting destructor' (0x42f3a0) is an ICF fold group: paired through the fold pin in
// third_party/strmbase/library_folds.txt (tools/foldsyms.py), whichever copy the linker keeps.








// The sound file names are function-local statics. VC6 registers an empty atexit stub for every function-local class
// static with a constructor (STATIC-ATEXIT), so the stubs do not need a destructor. The derived type's empty destructor
// instead changes the frame size (4 bytes) and one inline decision.
// match-only: the real type is unknown (reason partly UNVERIFIED; the probable form is an empty inline destructor on sFileName).
// SIZE 0x80
struct sLcFileName : public sFileName {
	sLcFileName() {}
	sLcFileName(const char* p_name) : sFileName(p_name) {}
	void operator=(const sFileName& p_other) { sFileName::operator=(p_other); }
	~sLcFileName() {}
};

// FUNCTION: LEGORACERS2 0x4409a0
void cLegoCar::InitialiseObject()
{
	int created = 0;
	static sInitWheel WheelIniter(sInitGeneralMobile(
		sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
		sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0.5f, 0.1f, 0), 10.0f,
					 MatDiag(1.0f, 1.0f, 1.0f)),
		gLegoWheelModelFileNames[0]
	), Vector(0.0f, 1.0f, 0.0f), Vector(1.0f, 0.0f, 0.0f));
	if (!GetControl().GetMemAlloced()) {
		created = 1;
		m_wheelData = gpRaceData->m_racerData[m_racer->m_racerID].m_pWheelData;
		m_hasWheelSpheres = 0;
		for (unsigned int i = 0; i < 4; i++) {
			switch (i) {
			case 1:
				WheelIniter.m_wheelBit = 0x20;
				break;
			case 2:
				WheelIniter.m_wheelBit = 0x40;
				break;
			case 3:
				WheelIniter.m_wheelBit = 0x80;
				break;
			default:
				WheelIniter.m_wheelBit = 0x10;
				break;
			}
			if (i < 2) {
				WheelIniter.m_controlFactors.m_z = 4.0f;
				WheelIniter.m_controlFactors.m_x = 1.0f;
				WheelIniter.m_controlFactors.m_y = 1.0f;
			}
			else {
				WheelIniter.m_controlFactors.m_y = 4.0f;
				WheelIniter.m_controlFactors.m_x = 0.0f;
				WheelIniter.m_controlFactors.m_z = 6.0f;
			}
			WheelIniter.m_friction = 2.4f;
			WheelIniter.m_inverseSpinInertia = 0.02f;
			WheelIniter.m_contactHeightScale = 0.15f;
			WheelIniter.m_springStiffness = 30000.0f;
			WheelIniter.m_damping = 4000.0f;
			WheelIniter.m_restCompression = 0.6f;
			WheelIniter.m_radius = 0.45f;
			WheelIniter.m_name = String24("Car x Wheel x");
			int digit = m_racer->m_racerID + '0';
			WheelIniter.m_name.m_name[4] = (char) digit;
			WheelIniter.m_name.m_name[0xc] = (char) i + '0';
			WheelIniter.m_model = gLegoWheelModelFileNames[gpRaceData->m_racerData[m_racer->m_racerID].m_pWheelData->m_type];
			m_wheels[i] = new cLegoWheel(&WheelIniter);
			if (m_wheelData->m_type != 0 && m_wheelData->m_type <= 8) {
				m_wheelSpheres[i] = operator new(0x14);
				m_hasWheelSpheres = 1;
			}
			if (i == 0) {
				switch (m_wheelData->m_type) {
				case 1:
					m_engineSound = eEnginePetrol2;
					break;
				case 2:
				case 3:
				case 4:
				case 5:
				case 6:
				case 7:
					m_engineSound = eEnginePetrol1;
					break;
				case 9:
				case 11:
					m_engineSound = eEngineTwoStroke;
					break;
				case 10:
					m_engineSound = eEngineLandYacht;
					break;
				case 13:
					m_engineSound = eEngineUfo;
					break;
				case 12:
					m_engineSound = eEngineBigDiesel;
					break;
				default:
					m_engineSound = eEngineSmallDiesel;
					break;
				}
			}
		}
		// the brick sub-object (m_brickManager)
		sInitCarBrickManager bricksDesc(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)), m_bricks, this);
		m_brickManager = new cCarBrickManager(&bricksDesc);
		m_brickManager->GetControl().SetNoAutoDelete(1);
		// sounds
		cPS2SoundInterface* snd = cSoundInterface::GetSoundSystem(1);
		String24 nameRev("Rev");
		String24 nameIdle("Idle");
		String24 nameSkid("Skid");
		String24 nameWhoosh("Whoosh");
		String24 nameBoom("Boom");
		String24 namePitHum("PitHum");
		String24 namePitAdd("PitAddBrick");
		String24 nameLost("BrickLost");
		String24 nameBroken("ChassisBroken");
		static sLcFileName Filename1;
		static sLcFileName Filename2;
		switch (m_engineSound) {
		case eEngineTwoStroke:
			Filename1 = sFileName("Game Data\\sounds\\engines\\looped\\2strrev.vag");
			Filename2 = sFileName("Game Data\\sounds\\engines\\looped\\2stidle.vag");
			break;
		case eEngineSmallDiesel:
			Filename1 = sFileName("Game Data\\sounds\\engines\\looped\\smaldrev.vag");
			Filename2 = sFileName("Game Data\\sounds\\engines\\looped\\smaldidl.vag");
			break;
		case eEnginePetrol1:
			Filename1 = sFileName("Game Data\\sounds\\engines\\looped\\revpet1.vag");
			Filename2 = sFileName("Game Data\\sounds\\engines\\looped\\idlepet2.vag");
			break;
		case eEnginePetrol2:
			Filename1 = sFileName("Game Data\\sounds\\engines\\looped\\revpet2.vag");
			Filename2 = sFileName("Game Data\\sounds\\engines\\looped\\idlepet2.vag");
			break;
		case eEngineUfo:
			Filename1 = sFileName("Game Data\\sounds\\mars\\ufo02.vag");
			Filename2 = sFileName("Game Data\\sounds\\mars\\blueeng.vag");
			break;
		case eEngineLandYacht:
			Filename1 = sFileName("Game Data\\sounds\\engines\\looped\\landyat.vag");
			Filename2 = sFileName("Game Data\\sounds\\car effects\\looped\\gravel.vag");
			break;
		default:
			Filename1 = sFileName("Game Data\\sounds\\engines\\looped\\bigdrev.vag");
			Filename2 = sFileName("Game Data\\sounds\\engines\\looped\\bigdidle.vag");
			break;
		}
		static sLcFileName Filename3("Game Data\\sounds\\car effects\\looped\\gravel.vag");
		static sLcFileName Filename4("Game Data\\sounds\\engines\\looped\\rageloop.vag");
		static sLcFileName Filename5("Game Data\\sounds\\engines\\looped\\rageboom.vag");
		static sLcFileName Filename6("Game Data\\sounds\\common\\pitshum.vag");
		static sLcFileName Filename7("Game Data\\sounds\\front end\\newbrick.vag");
		static sLcFileName Filename8("Game Data\\sounds\\front end\\newbrick.vag");
		static sLcFileName Filename9("Game Data\\sounds\\front end\\delete.vag");
		sInitSoundEffect descRev(nameRev, Filename1, m_name);
		sInitSoundEffect descIdle(nameIdle, Filename2, m_name);
		sInitSoundEffect descSkid(nameSkid, Filename3, m_name);
		sInitSoundEffect descWhoosh(nameWhoosh, Filename4, m_name);
		sInitSoundEffect descBoom(nameBoom, Filename5, m_name);
		sInitSoundEffect descPitHum(namePitHum, Filename6, m_name);
		sInitSoundEffect descPitAdd(namePitAdd, Filename7, m_name);
		sInitSoundEffect descLost(nameLost, Filename8, m_name);
		sInitSoundEffect descBroken(nameBroken, Filename9, m_name);
		snd->SfxAddSound(&descRev, this, 0);
		snd->SfxAddSound(&descIdle, this, 0);
		snd->SfxAddSound(&descSkid, this, 0);
		snd->SfxAddSound(&descWhoosh, this, 0);
		snd->SfxAddSound(&descBoom, this, 0);
		snd->SfxAddSound(&descPitHum, this, 0);
		snd->SfxAddSound(&descPitAdd, this, 0);
		snd->SfxAddSound(&descLost, this, 0);
		snd->SfxAddSound(&descBroken, this, 0);
		m_voices[1] = snd->SfxGetSound(this, &nameRev);
		m_voices[0] = snd->SfxGetSound(this, &nameIdle);
		m_voices[2] = snd->SfxGetSound(this, &nameSkid);
		m_voices[3] = snd->SfxGetSound(this, &nameWhoosh);
		m_voices[4] = snd->SfxGetSound(this, &nameBoom);
		m_voices[5] = snd->SfxGetSound(this, &namePitHum);
		m_voices[6] = snd->SfxGetSound(this, &namePitAdd);
		m_voices[7] = snd->SfxGetSound(this, &nameLost);
		m_voices[8] = snd->SfxGetSound(this, &nameBroken);
		m_voices[0]->SetVol(0.0f, 0.0f);
		m_voices[0]->SetPitch(0.0f);
		m_voices[0]->SetFlags(0x5c0);
		m_voices[1]->SetVol(0.0f, 0.0f);
		m_voices[1]->SetPitch(0.0f);
		m_voices[1]->SetFlags(0x5c0);
		m_voices[2]->SetVol(0.0f, 0.0f);
		m_voices[2]->SetPitch(0.0f);
		m_voices[2]->SetFlags(0x580);
		m_voices[2]->StopSound();
		m_voices[3]->SetVol(0.7f, 0.7f);
		m_voices[3]->SetPitch(1.0f);
		m_voices[3]->SetFlags(0x5c0);
		m_voices[3]->StopSound();
		m_voices[4]->SetVol(0.7f, 0.7f);
		m_voices[4]->SetPitch(1.0f);
		m_voices[4]->SetFlags(0x1c0);
		m_voices[4]->StopSound();
		m_voices[5]->SetVol(0.7f, 0.7f);
		m_voices[5]->SetPitch(1.0f);
		m_voices[5]->SetFlags(0x580);
		m_voices[5]->StopSound();
		m_voices[6]->SetVol(0.9f, 0.9f);
		m_voices[6]->SetPitch(1.0f);
		m_voices[6]->SetFlags(0x180);
		m_voices[6]->StopSound();
		m_voices[7]->SetVol(0.9f, 0.9f);
		m_voices[7]->SetPitch(1.0f);
		m_voices[7]->SetFlags(0x180);
		m_voices[7]->StopSound();
		m_voices[8]->SetVol(0.9f, 0.9f);
		m_voices[8]->SetPitch(1.0f);
		m_voices[8]->SetFlags(0x180);
		m_voices[8]->StopSound();
	}
	cCar::InitialiseObject();
	if (created == 1 && m_racer->CanHaveShield() == 1) {
		gTheGameManager.AddToShieldAnimator(m_pRenderObject, 0);
	}
	m_brickManager->InitialiseObject();
	// Named locals, not argument temporaries: that sets the frame size.
	Vector origin(0.0f, 0.0f, 0.0f);
	Quaternion rot(Vector(0.0f, 0.0f, 0.0f), 1.0f);
	SetPos(origin);
	SetRot(rot);
	FUN_inline_MobileBody()->m_physicsGroup = m_racer->m_physicsGroup; // through the body accessor, so that m_racer is reloaded
	m_wheelData = gpRaceData->m_racerData[m_racer->m_racerID].m_pWheelData;
	m_engineTime = 0.3f;
	m_renderOffset = m_wheelData->m_c;
	Vector pos;
	for (unsigned int i = 0; i < 4; i++) {
		cLegoWheel* w = m_wheels[i];
		sCarBuilderEntry* layout = m_wheelData;
		if (layout->m_type >= 2 && layout->m_type <= 8) {
			switch (i) {
			case 0:
				pos.m_x = layout->m_a.m_x + layout->m_b.m_x;
				pos.m_z = layout->m_a.m_z + layout->m_b.m_z;
				break;
			case 2:
				pos.m_x = layout->m_a.m_x + layout->m_b.m_x;
				pos.m_z = layout->m_a.m_z - layout->m_b.m_z;
				break;
			case 3:
				pos.m_x = layout->m_a.m_x - layout->m_b.m_x;
				pos.m_z = layout->m_a.m_z - layout->m_b.m_z;
				break;
			default:
				pos.m_x = layout->m_a.m_x - layout->m_b.m_x;
				pos.m_z = layout->m_a.m_z + layout->m_b.m_z;
				break;
			}
		}
		else {
			switch (i) {
			case 1:
				pos.m_x = layout->m_a.m_x + layout->m_b.m_x;
				pos.m_z = layout->m_a.m_z + layout->m_b.m_z;
				break;
			case 2:
				pos.m_x = layout->m_a.m_x - layout->m_b.m_x;
				pos.m_z = layout->m_a.m_z - layout->m_b.m_z;
				break;
			case 3:
				pos.m_x = layout->m_a.m_x + layout->m_b.m_x;
				pos.m_z = layout->m_a.m_z - layout->m_b.m_z;
				break;
			default:
				pos.m_x = layout->m_a.m_x - layout->m_b.m_x;
				pos.m_z = layout->m_a.m_z + layout->m_b.m_z;
				break;
			}
		}
		pos.m_y = layout->m_a.m_y;
		Vector dir;
		switch (i) {
		case 1:
			dir = Vector(0.8f, 0.0f, 1.5f);
			break;
		case 2:
			dir = Vector(-0.8f, 0.0f, -1.5f);
			break;
		case 3:
			dir = Vector(0.8f, 0.0f, -1.5f);
			break;
		default:
			dir = Vector(-0.8f, 0.0f, 1.5f);
			break;
		}
		w->m_unk0x2a0 = dir;
		w->m_unk0x294 = pos;
		WheelIniter.m_body.m_placement.m_pos = dir;
		w->InitialiseObject();
		w->LinkToParent(this, 0);
		if (m_hasWheelSpheres != 0) {
			cCollisionShell* shell = ((cCollisionObject*) w->GetCollisionObject())->m_model;
			if (shell->m_shape.m_numSpheres < 1) {
				shell->m_shape.m_spheres = (scSphere*) m_wheelSpheres[i];
				shell->m_shape.m_numSpheres = 1;
			}
			shell->m_shape.m_spheres->m_centre = Vector(0.0f, 0.0f, 0.0f);
			shell->m_shape.m_spheres->m_radius = 0.5f;
			shell->m_shape.m_spheres->m_radiusSq = 0.2f;
		}
		if (created == 1) {
			if (m_wheelData->m_type <= 8 && gpRenderer->UsesShadowVolumes() == 1) {
				w->m_pRenderObject->SetShadowable(1, 0, 1);
			}
			if (m_racer->CanHaveShield() == 1) {
				gTheGameManager.AddToShieldAnimator(w->m_pRenderObject, 0);
			}
		}
		w->m_physicsGroup = tPhysicsGroupWheel;
		if (m_wheelData->m_type <= 8) {
			w->GetControl().SetRenderSleep(0);
		}
		else {
			w->GetControl().SetRenderSleep(1);
		}
	}
	if (created == 1) {
		ManageTextureAnimation(1, m_pRenderObject);
	}
	m_wheels[0]->m_partner = m_wheels[1];
	m_wheels[1]->m_partner = m_wheels[0];
	m_wheels[2]->m_partner = m_wheels[3];
	m_wheels[3]->m_partner = m_wheels[2];
	cLegoRacer* params = m_racer;
	m_uprightState = -1;
	m_wheelsOnGround = 0;
	m_unk0x1e0 = 0;
	m_torqueBonus = params->m_engineUpgrade + params->m_engineUpgrade;
	float f74 = params->m_wheelUpgrade;
	m_gripBonus = f74;
	float f78 = params->m_shieldUpgrade;
	m_damageResistance = f78;
	m_bareChassisHealth = 3.0f;
	m_unk0x2b4 = 12.0f;
	m_maxHealth = 15.0f;
	m_health = 15.0f;
	m_camDistance = cLegoCar::m_CloseCamDist;
	int count = m_brickManager->m_numBricks;
	if (count == 0) {
		count = 1;
	}
	m_unk0x2a4 = 0.0f;
	m_surface = &params->m_surface;
	m_healthPerBrick = 12.0f / (float) count;
	m_pitFixCooldown = 0.0f;
	m_pitTimer = 0.0f;
	m_hitStrength = 0.0f;
	m_hitCooldown = 0.0f;
	sBrickCreationWrapper* bricks = m_bricks;
	m_camScale = (bricks->m_max.m_z - bricks->m_min.m_z) * 0.15f;
	if (m_camScale < 1.0f) {
		m_camScale = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x4425a0
void cLegoCar::ShutDownObject()
{
	ManageTextureAnimation(0, m_pRenderObject);
	int i;
	for (i = 3; i >= 0; i--) {
		cLegoWheel* wheel = m_wheels[i];
		if (m_racer->CanHaveShield() == 1) {
			gTheGameManager.RemoveFromShieldAnimator(wheel->m_pRenderObject);
		}
		if (m_wheelData->m_type <= 8) {
			if (gpRenderer->UsesShadowVolumes() == 1) {
				wheel->m_pRenderObject->SetShadowable(0, 0, 1);
			}
		}
		wheel->ShutDownObject();
	}
	m_brickManager->ShutDownObject();
	if (m_racer->CanHaveShield() == 1) {
		gTheGameManager.RemoveFromShieldAnimator(m_pRenderObject);
	}
	cGeneralMobile::ShutDownObject();
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	sound->SfxRemoveSound(m_voices[8]);
	sound->SfxRemoveSound(m_voices[7]);
	sound->SfxRemoveSound(m_voices[6]);
	sound->SfxRemoveSound(m_voices[5]);
	sound->SfxRemoveSound(m_voices[4]);
	sound->SfxRemoveSound(m_voices[3]);
	sound->SfxRemoveSound(m_voices[2]);
	sound->SfxRemoveSound(m_voices[1]);
	sound->SfxRemoveSound(m_voices[0]);
	if (m_brickManager) {
		delete m_brickManager;
	}
	for (i = 3; i >= 0; i--) {
		if (m_hasWheelSpheres) {
			delete m_wheelSpheres[i];
			cCollisionShell* shell = m_wheels[i]->m_pCollObject->m_model;
			shell->m_shape.m_spheres = 0;
			shell->m_shape.m_numSpheres = 0;
		}
		if (m_wheels[i]) {
			delete m_wheels[i];
		}
	}
}

// GLOBAL: LEGORACERS2 0x53159c
const float cLegoCar::m_cMaxPitHumVol = 0.7f;


// FUNCTION: LEGORACERS2 0x442730
int cLegoCar::UpdateObject(float p_time)
{
	float f13;
	if (m_carFlags & 1) {
		m_carFlags |= 8;
	}
	else {
		m_carFlags &= ~8;
	}
	m_carFlags &= 0xfffffffc;
	int changed = 0;
	// The engine timer is spelled at each use: a `float&` local would change the order of the compare and stores.
	if (m_engineTime >= 4.0f || m_racer->m_racerControl != tRacerControlComputer
		|| gTheGameManager.m_pRaceManager == 0) {
		m_engineTime = 5.0f;
	}
	else if (gTheGameManager.m_pRaceManager->m_state >= tRaceManagerStateRacing) {
		m_engineTime = p_time + m_engineTime;
	}
	cLegoRacer* params = m_racer;
	if (params) {
		m_fadeValue = params->FUN_inline_GetFadeValue();
		int follow = params->m_renderInAllCameras;
		cCamera* camera = params->m_renderCamera;
		if (follow != 0) {
			m_renderInAllCameras = 1;
		}
		else {
			m_pRenderCam = camera;
			m_renderInAllCameras = 0;
		}
		if (params->CanHaveShield() == 1) {
			// The model is named once, for the store and the call.
			cRenderObject* model = m_pRenderObject;
			model->m_materialIndex = (short) m_racer->m_forcedMaterial;
			model->UpdateMaterialFlag();
			m_pRenderObject->SetForcedTexture(m_racer->m_forcedTexture);
			m_pRenderObject->m_flags |= 0x20;
			params = m_racer;
			if (params->m_shieldDuration > 0.0f) {
				gTheGameManager.SetShieldAnimator(m_pRenderObject, params->FUN_inline_GetShieldFade());
			}
		}
		cLegoWheel** wheel = m_wheels;
		int n = 4;
		do {
			cLegoWheel* w = *wheel;
			w->m_fadeValue = m_racer->FUN_inline_GetFadeValue();
			cLegoRacer* p = m_racer;
			int wfollow = p->m_renderInAllCameras;
			cCamera* wcamera = p->m_renderCamera;
			if (wfollow != 0) {
				w->m_renderInAllCameras = 1;
			}
			else {
				w->m_pRenderCam = wcamera;
				w->m_renderInAllCameras = 0;
			}
			if (m_racer->CanHaveShield() == 1) {
				cRenderObject* model = w->m_pRenderObject;
				int index = (short) m_racer->m_forcedMaterial;
				model->m_materialIndex = index;
				if (index == -1 && model->m_textureBlend.m_effect == -1) {
					model->m_flags &= 0xffffffef;
				}
				else {
					model->m_flags |= 0x10;
				}
				w->m_pRenderObject->SetForcedTexture(m_racer->m_forcedTexture);
				w->m_pRenderObject->m_flags |= 0x20;
				params = m_racer;
				if (params->m_shieldDuration > 0.0f) {
					gTheGameManager.SetShieldAnimator(w->m_pRenderObject, params->FUN_inline_GetShieldFade());
				}
			}
			wheel++;
			n--;
		} while (n != 0);
	}
	cRacerGhostCar* sub = m_racer->m_ghostCar;
	if (sub != 0) {
		if (sub->m_ghostMode == 1) {
			ProcessSounds();
		}
	}
	else {
		ProcessSounds();
	}
	if (m_killMotionTime > 0.0f) {
		m_killMotionTime = m_killMotionTime - p_time;
	}
	else {
		m_killMotionTime = 0.0f;
	}
	if (m_killMotionTime > 0.0f) {
		if (m_steerAngle != 0.0f) {
			changed = 1;
		}
		if (m_engineTorque != 0.0f) {
			changed = 1;
		}
		if (m_turboBoost != 0.0f) {
			changed = 1;
		}
		ZeroKineticEnergy();
		return changed;
	}
	cControlData input = *m_racer->GetControlData(0);
	float speed = m_vel.GetLength();
	float s = 0.0f;
	if (speed < 28.0f) {
		s = (28.0f - speed) * 0.035714287f;
	}
	float oldSteer = m_steerAngle;
	m_steerAngle = (s * 0.3f + 0.5f) * m_maxSteerAngle * (float) input.m_d[0] * 0.007874016f;
	if ((m_racer->m_racerFlags & 1) == 1) {
		m_steerAngle = 0.0f;
	}
	float oldSpeed = m_engineTorque;
	if ((m_controlFlags & 2) == 2) {
		m_engineTorque = 0.0f;
	}
	else {
		float limit = (s * 10000.0f) + 10000.0f;
		m_maxEngineTorque = limit;
		// (forward + 1) * limit is rounded into f13 before the product with f12.
		f13 = (m_turboBoost + 1.0f) * limit;
		// UNSURE-PAREN: FLOAT-PAREN-BARRIER grouping (likely a macro in the original).
		float f3 = (float) ((input.m_buttons[1] >> 2) & 1) * 0.1f + ((float) (input.m_buttons[1] & 1) * -0.1f);
		float w = m_engineTorqueRate;
		float f1 = m_racer->m_rageBoost;
		float f12 = m_torqueBonus + 1.0f;
		if (f1 != 0.0f) {
			f12 = (f1 + f1) + f12;
			m_carFlags |= 4;
		}
		else {
			m_carFlags &= 0xfffffffb;
		}
		f13 = f12 * f13;
		w = w * f12 * f3 * f13;
		if ((m_engineTorque > 0.0f && w < 0.0f) || (m_engineTorque < 0.0f && w > 0.0f)) {
			m_engineTorque = 0.0f;
		}
		w = w + m_engineTorque;
		m_engineTorque = w;
		if (f3 == 0.0f) {
			m_engineTorque = w * 0.75f;
		}
		if (m_engineTorque > f13) {
			m_engineTorque = f13;
		}
		if (-f13 > m_engineTorque) {
			m_engineTorque = -f13;
		}
		if (f1 > 0.0f && m_engineTorque != 0.0f) {
			((cLegoNormalRacer*) m_racer)->DoWheelie(p_time);
		}
	}
	float oldForward = m_turboBoost;
	m_turboBoost = m_turboBoost - g_unk0x531580 * p_time;
	if (m_turboBoost < 0.0f) {
		m_turboBoost = 0.0f;
	}
	float f2 = 1.0f;
	if (speed < 28.0f) {
		f2 = speed * 0.035714287f;
	}
	m_engineTorque = (2.0f - f2 * m_surface->m_unk0x04) * m_engineTorque * 0.5f;
	if ((m_controlFlags & 4) == 4) {
		m_brakeTorqueMagnitude = m_maxBrakeTorque;
	}
	else {
		m_brakeTorqueMagnitude = (float) ((input.m_buttons[1] >> 1) & 1) * m_maxBrakeTorque;
	}
	if (m_brakeTorqueMagnitude != 0.0f) {
		m_engineTorque = 0.0f;
	}
	float scale = m_racer->m_torqueScale;
	float newSpeed = scale * m_engineTorque;
	m_engineTorque = newSpeed;
	m_brakeTorqueMagnitude = scale * m_brakeTorqueMagnitude;
	if (newSpeed != oldSpeed) {
		changed = 1;
	}
	if (m_steerAngle != oldSteer) {
		changed = 1;
	}
	if (oldForward != m_turboBoost) {
		changed = 1;
	}
	SendThatCarToTheFudgeFactory();
	if (m_pitFixCooldown > 0.0f) {
		m_pitFixCooldown = m_pitFixCooldown - p_time;
		if (m_pitFixCooldown < 0.0f) {
			m_pitFixCooldown = 0.0f;
		}
	}
	if (m_pitTimer > 0.0f) {
		m_pitTimer = m_pitTimer - p_time;
		if (m_pitTimer <= 0.0f) {
			m_pitTimer = 0.0f;
			m_voices[5]->StopSound();
		}
		float v = (cLegoCar::m_cMaxPitHumVol / cLegoCar::m_cMaxPitTimer) * m_pitTimer;
		m_voices[5]->SetVol(v, v);
	}
	if (m_hitCooldown > 0.0f) {
		m_hitCooldown = m_hitCooldown - p_time;
		if (m_hitCooldown < 0.0f) {
			m_hitCooldown = 0.0f;
		}
	}
	SndCalcBestWheelSpeed();
	SndCalcBestWheelSlip();
	FXSmoke();
	SetFeedback(speed);
	params = m_racer;
	if ((params->m_racerFlags & 4) && m_wheelsOnGround != 0 && params->m_surface.m_type != 100) {
		params->m_magnaTrack.Reset();
		m_racer->m_racerFlags &= 0xfffffffb;
	}
	return changed;
}

// FUNCTION: LEGORACERS2 0x442f20
int cLegoCar::PreparePhysics()
{
	cLegoRacer* params = m_racer;
	params->m_surface.FUN_inline_ResetGrip();
	params = m_racer;
	Vector* velocity = &m_p;
	Vector* angular = &m_l;
	Vector* force = &m_f;
	Vector* torque = &m_t;
	if (params->m_racerFlags & 4) {
		float normalShare = params->m_magnaTrack.m_fade;
		Vector sum;
		cLegoWheel** wheel = m_wheels;
		sum.Set(0.0f, 1.0f, 0.0f);
		int touching = 0;
		int n = 4;
		do {
			cLegoWheel* thisWheel = *wheel;
			if (thisWheel->m_specialSurfaceFrames != 0) {
				sum += thisWheel->m_contactNormal;
				touching++;
			}
			wheel++;
			n--;
		} while (n != 0);
		if (touching == 0) {
			sum = params->m_magnaTrack.m_up;
		}
		else if (touching > 1) {
			sum.Normalise();
		}
		params = m_racer;
		params->m_magnaTrack.m_up = sum;
		float drag = cMobilePhysics::PhysicsDampingConst;
		torque->m_x = drag * angular->m_x;
		torque->m_y = drag * angular->m_y;
		torque->m_z = drag * angular->m_z;
		drag = cMobilePhysics::PhysicsDampingConst;
		force->m_x = drag * velocity->m_x;
		force->m_y = drag * velocity->m_y;
		force->m_z = drag * velocity->m_z;
		float weight = cMobilePhysics::AccelDueToGravity * m_mass;
		float scale;
		sum.m_x *= (scale = weight * normalShare);
		sum.m_y *= scale;
		sum.m_z *= scale;
		*force += sum;
		m_f.m_y = (1.0f - normalShare) * weight + m_f.m_y;
		return 0;
	}
	if (gTheGameManager.m_gameState == tGSBonus && params->m_racerID == 0) {
		float drag = cMobilePhysics::PhysicsDampingConst;
		torque->m_x = drag * angular->m_x;
		torque->m_y = drag * angular->m_y;
		torque->m_z = drag * angular->m_z;
		drag = cMobilePhysics::PhysicsDampingConst;
		force->m_x = drag * velocity->m_x;
		force->m_y = drag * velocity->m_y;
		force->m_z = drag * velocity->m_z;
		float gravity = FUN_inline_CarGame()->BonusGameGravity();
		force->m_y = gravity * m_mass + force->m_y;
		return 0;
	}
	return StandardPreparePhysics();
}

// FUNCTION: LEGORACERS2 0x4431a0
int cLegoCar::UpdatePhysics()
{
	unsigned int& flags = m_controlFlags; // UNSURE-REF: reference local reproduces original order; author intent unverified
	float throttle = m_engineTorque;
	flags &= ~8;
	Vector* vel = &m_vel;
	if (throttle == 0.0f && (m_contactWheelBits & 0xf0) == 0xf0 && vel->GetLengthSquared() < 0.15f) {
		*vel = Vector(0, 0, 0);
		m_p = Vector(0, 0, 0);
		m_f = Vector(0, 0, 0);
		m_t = Vector(0, 0, 0);
		m_l = Vector(0, 0, 0);
		m_w = Vector(0, 0, 0);
		flags |= 8;
	}
	return cGeneralMobile::UpdatePhysics();
}

// The default header of a description: the given flags, "NoName", the default parent name (UNSURE-NAME).
// The flags are an argument and the names are in the init list: both affect inlining and evaluation order.
struct sLcDefaultHeader : public sInitCObject {
	sLcDefaultHeader(const cObjectControl& p_state) : sInitCObject(p_state, &String24("NoName"), &String24(g_emptyName)) {}
};

// The handling values are a function-local static (its atexit stub needs no destructor: STATIC-ATEXIT).
// match-only (UNSURE-TYPE): the wrapper type NAME is a .bss key fit; its real name is not identified (son313, device audit #2).
// Window: the static's key must hash to a bucket in 06c < b < 360 (between LegoCarInit and WheelIniter in the original's
// address order, with the unit's other keys as they are now). scHandling = 143 fits; plain Vector (02d), sVec3 (009) and
// sHandling (030) do not, and a plain Vector static keeps the code at 100 but moves the data layout (datacheck, son309).
// No empty destructor is needed (STATIC-ATEXIT): removing it changed no byte (full cmp.sh identical, datacheck 0 mismatches).
// PS2 evidence: the sInitLegoCar ctor is inlined (the map has only cLegoCar::cLegoCar(sInitLegoCar*)); the PS2 static
// DefaultHandling$3071 is 12 bytes with an init guard (dynamic init of 3 floats) but no PS2 symbol or DWARF type names it.
// Candidate not tried: a real handling-vector type name once one is evidenced.
// SIZE 0x0c
struct scHandling : public Vector {
	scHandling(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// Creates a "cLegoCar" from the driver p_params, at p_pos, named p_name. The description lives in function-local
// statics, so the position of the FIRST call stays in them.
// FUNCTION: LEGORACERS2 0x443360
cObject* cLegoCar::CreateALegoCar(cLegoRacer* p_params, char* p_name, const Vector& p_pos)
{
	static sPlacementDesc DefaultLegoCarAtomPhysics(p_pos, Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0.05f, 0.0f, 0);
	static sInitMobilePhysics DefaultLegoCarPhysics(DefaultLegoCarAtomPhysics, 1000.0f, MatDiag(0.001f, 0.001f, 0.001f));
	static sInitCar CarInit(sInitGeneralMobile(
		sLcDefaultHeader(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0)), DefaultLegoCarPhysics,
		"game data\\objects\\bricks\\arctic\\Chassis\\arctic buggy chassis.MD2"
	));
	static scHandling DefaultHandling(2.4f, 2.4f, 0.7f);
	static sInitLegoCar LegoCarInit(CarInit, p_params, 0, &DefaultHandling);
	sBrickCreationWrapper* entry = &gpRaceData->m_racerData[p_params->m_racerID].m_bricks;
	CarInit.m_name = String24(p_name);
	LegoCarInit.m_name = String24(p_name);
	CarInit.m_driveValues.m_maxEngineTorque = 10000.0f;
	LegoCarInit.m_bricks = entry;
	LegoCarInit.m_racer = p_params;
	return g_objectFactoryList.ObjectFactory(String24("cLegoCar"), sizeof(sInitLegoCar), &LegoCarInit, 1);
}

// FUNCTION: LEGORACERS2 0x4436e0
void cLegoCar::StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot)
{
	Vector pos = p_pos;
	cLegoRacer* params = m_racer;
	Vector offset = params->m_positionOffset;
	pos += offset;
	Quaternion rot = p_rot;
	rot *= params->FUN_inline_GetTilt();
	cObject::StoreSubFrameState(pos, rot);
}

// FUNCTION: LEGORACERS2 0x443790
void cLegoCar::SpeedBoost(float p_boost)
{
	p_boost = (g_unk0x531584 * p_boost) * m_mass;
	Matrix mat = *GetMatrix();
	Vector dir;
	dir.m_x = mat.Get(2);
	dir.m_y = mat.Get(5);
	dir.m_z = mat.Get(8);
	dir *= p_boost;
	m_p += dir;
}

// FUNCTION: LEGORACERS2 0x443830
void cLegoCar::GetBackWheelPos(Vector* p_out)
{
	*p_out = *m_wheels[2]->GetPos();
	Vector* wheelPos = m_wheels[3]->GetPos();
	p_out->m_x = wheelPos->m_x + p_out->m_x;
	p_out->m_y = wheelPos->m_y + p_out->m_y;
	p_out->m_z = wheelPos->m_z + p_out->m_z;
	p_out->m_x = p_out->m_x * 0.5f;
	p_out->m_y = p_out->m_y * 0.5f;
	p_out->m_z = p_out->m_z * 0.5f;
}

// FUNCTION: LEGORACERS2 0x4438b0
void cLegoCar::GetBackWheelOffset(Vector* p_out)
{
	*p_out = m_wheels[2]->m_offsetPos;
	Vector offset = m_wheels[3]->m_offsetPos;
	*p_out += offset;
	*p_out *= 0.5f;
}

// FUNCTION: LEGORACERS2 0x443930
void cLegoCar::CalcWheeliePosOffset(Vector& p_out, Quaternion& p_rot)
{
	Vector mid;
	Vector offset;
	Matrix rotMat;
	Matrix bodyMat;
	GetBackWheelOffset(&offset);
	rotMat = p_rot;
	offset *= rotMat;
	bodyMat = *(GetRot());
	offset *= bodyMat;
	GetBackWheelPos(&mid);
	mid -= *GetPos();
	mid -= offset;
	p_out += mid;
}

// FUNCTION: LEGORACERS2 0x4439f0
void cLegoCar::ProcessMessage(String24& p_name, void* p_data)
{
	int p_value = (int) p_data;
	String24* name = &p_name;
	if (*name == g_hitAPickup) {
		m_racer->ProcessMessage(g_hitAPickup, (void*) p_value);
		return;
	}
	if (*name == LRMSG_HitRacer) {
		m_racer->ProcessMessage(LRMSG_HitRacer, (void*) p_value);
		return;
	}
	if (*name == g_hitAGoldenBrick) {
		m_racer->ProcessMessage(g_hitAGoldenBrick, (void*) p_value);
		return;
	}
	if (*name == g_hitABonusVortex) {
		m_racer->ProcessMessage(g_hitABonusVortex, (void*) p_value);
		return;
	}
	if (*name == g_hitByCorkScrew) {
		m_racer->ProcessMessage(g_hitByCorkScrew, (void*) p_value);
	}
	if (*name == g_hitBySlizer) {
		m_racer->ProcessMessage(g_hitBySlizer, (void*) p_value);
	}
	if (*name == LRMSG_HitByBloodhound) {
		m_racer->ProcessMessage(LRMSG_HitByBloodhound, (void*) p_value);
	}
	if (*name == g_hitABonusPickup) {
		m_racer->ProcessMessage(g_hitABonusPickup, (void*) p_value);
	}
	if (*name == g_hitAnIceSpike) {
		m_racer->ProcessMessage(g_hitAnIceSpike, (void*) p_value);
	}
	if (*name == g_pitSurfaceContact) {
		NotifyPitFix(*(float*) p_value);
	}
}

// FUNCTION: LEGORACERS2 0x443c00
int cLegoCar::SpecialCameraControl(cCamera* p_camera, int& p_result)
{
	float limit = cLegoCar::m_CloseCamDist;
	if (m_carFlags & 4) {
		limit = cLegoCar::m_TurboCamDist;
	}
	limit = limit * m_camScale;
	float scale = m_camScale;
	if (limit > m_camDistance) {
		m_camDistance = cMobilePhysics::DeltaTime * 10.0f + m_camDistance;
		if (m_camDistance > limit) {
			m_camDistance = limit;
		}
	}
	else if (limit < m_camDistance) {
		m_camDistance = m_camDistance - cMobilePhysics::DeltaTime * 3.0f;
		if (m_camDistance < limit) {
			m_camDistance = limit;
		}
	}
	m_racer->ProcessNormalRacerCamera(p_camera, p_result, m_camDistance, scale);
	return 1;
}


// FUNCTION: LEGORACERS2 0x443cd0
void cLegoCar::SendThatCarToTheFudgeFactory()
{
	if (m_racer->m_racerFlags & 4) {
		return;
	}
	int count = 0;
	// Zeroed by the constructor.
	Vector sum(0.0f, 0.0f, 0.0f);
	for (int i = 0; i < 4; i++) {
		if (m_wheels[i]->m_touchedObject != 0) {
			Vector contact = m_wheels[i]->m_contactNormal;
			count++;
			sum.m_x += contact.m_x;
			sum.m_y += contact.m_y;
			sum.m_z += contact.m_z;
		}
	}
	m_wheelsOnGround = count;
	Matrix* m = GetMatrix();
	Quaternion target;
	Vector fwd;
	float fx = m->m_m[0][2]; // float locals: the original copies through the FPU
	fwd.m_x = fx;
	float fy = m->m_m[1][2];
	fwd.m_y = fy;
	float fz = m->m_m[2][2];
	fwd.m_z = fz;
	target.V = Vector(0.0f, 0.0f, 0.0f);
	target.R = 1.0f;
	Quaternion rot = *GetRot();
	int backwards = 0;
	Vector from = fwd;
	Vector vel = m_vel;
	float fwdX = fwd.m_x; // own copy of fwd.m_x for the dot
	if ((vel.m_z * fwd.m_z + vel.m_y * fwd.m_y) + vel.m_x * fwdX < 0.0f) {
		backwards = 1;
	}
	Vector up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;
	if (count == 4) {
		if (m_uprightState == 1) {
			m_unk0x1e0++;
			return;
		}
		m_uprightState = 1;
		m_unk0x1e0 = 0;
		return;
	}
	m_l *= 0.8f;
	m_w *= 0.8f;
	m_t *= 0.8f;
	int state = m_uprightState;
	if (count < 2) {
		if (state == -1) {
			return;
		}
		if (state == 0) {
			m_unk0x1e0++;
			from = m_recoveryDirection;
		}
		else {
			m_uprightState = 0;
			m_unk0x1e0 = 0;
			m_unk0x1e4 = rot;
			from = m_vel;
			from.m_y = 0.0f;
			if (from.m_x == 0.0f && from.m_z == 0.0f) {
				from = fwd;
				from.m_y = 0.0f;
			}
			if (backwards) {
				from.m_x = from.m_x * -1.0f;
				from.m_y = 0.0f;
				from.m_z = from.m_z * -1.0f;
			}
			m_recoveryDirection = from;
		}
		cLegoRacer* params = m_racer;
		if (params->m_racerFlags & 4) {
			up = params->m_magnaTrack.m_up;
		}
		else if (gpRaceData->m_pBaseTerrain != 0) {
			Vector pos = *GetPos();
			Vector hit;
			Vector scratch;
			// Called on the terrain directly: the object is loaded before the arguments.
			if (gpRaceData->m_pBaseTerrain->GetSupportPoint(pos, scratch, hit) != 0) {
				up = hit;
			}
		}
		target.CreateLineOfSightOri(from, Vector(0.0f, 0.0f, 0.0f), up, 0);
		double mx = m->m_m[0][1];
		double my = m->m_m[1][1];
		double mz = m->m_m[2][1];
		float d = LR2MAX((float) ((up.m_z * mz + up.m_y * my) + up.m_x * mx), 0.0f);
		rot.LinearInterpolatation(target, rot, (1.0f - d) * 0.08f);
	}
	else {
		if (state == 1) {
			m_unk0x1e0++;
		}
		else {
			m_uprightState = 1;
			m_unk0x1e0 = 0;
		}
		if (fwd.Dot(m_vel) < 0.3f) {
			return;
		}
		// The length sums (x*x + z*z) + y*y; a different order changes AI rotations by an ulp.
		// DOUBLE-AUTHOR: y and z go through double locals.
		double sy = sum.m_y;
		double sz = sum.m_z;
		float len = (float) sqrt((sum.m_x * sum.m_x + sz * sz) + sy * sy);
		if (len < 0.01f) {
			return;
		}
		double inv; // DOUBLE-AUTHOR
		sum.m_x *= (inv = 1.0f / len);
		sum.m_y *= inv;
		sum.m_z *= inv;
		target.CreateLineOfSightOri(fwd, Vector(0.0f, 0.0f, 0.0f), sum, 0);
		rot.LinearInterpolatation(target, rot, 0.08f);
	}
	SetRot(rot);
}

// FUNCTION: LEGORACERS2 0x444280
void cLegoCar::SndCalcBestWheelSpeed()
{
	if (m_unk0x204) {
		m_sndWheelSpeed = 0;
		return;
	}

	float best = 0;
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		float value = (*wheel)->m_spinSpeed;
		float speed = AbsBits(value);
		if (speed < 12.0f) {
			speed = 12.0f;
		}
		if (speed > best) {
			best = speed;
		}
	}
	m_sndWheelSpeed = best;
}

// FUNCTION: LEGORACERS2 0x444310
void cLegoCar::SndCalcBestWheelSlip()
{
	if (m_unk0x204) {
		m_sndWheelSlip = 0;
		return;
	}

	float best = 0.0f;
	cLegoWheel** wheel = &m_wheels[2];
	for (int i = 0; i < 2; i++, wheel++) {
		float value = (*wheel)->m_slipSpeed;
		if (value > best) {
			best = value;
		}
	}
	m_sndWheelSlip = best;
}

// FUNCTION: LEGORACERS2 0x444370
void cLegoCar::DisableCar()
{
	GetControl().SetRenderSleep(1);
	GetControl().SetPhysicsSleep(1);
	GetControl().SetUpdateSleep(1);
	cCollisionSystem::DisableCollisions(m_pCollObject);
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		cLegoWheel* thisWheel = *wheel;
		thisWheel->GetControl().SetRenderSleep(1);
		thisWheel->GetControl().SetPhysicsSleep(1);
		thisWheel->GetControl().SetUpdateSleep(1);
		cCollisionSystem::DisableCollisions(thisWheel->m_pCollObject);
	}
	StopSounds();
}

// FUNCTION: LEGORACERS2 0x444440
void cLegoCar::EnableCar()
{
	GetControl().SetRenderSleep(0);
	GetControl().SetPhysicsSleep(0);
	GetControl().SetUpdateSleep(0);
	cCollisionSystem::EnableCollisions(m_pCollObject);
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		cLegoWheel* thisWheel = *wheel;
		if (m_wheelData->m_type <= 8) {
			thisWheel->GetControl().SetRenderSleep(0);
		}
		thisWheel->GetControl().SetPhysicsSleep(0);
		thisWheel->GetControl().SetUpdateSleep(0);
		cCollisionSystem::EnableCollisions(thisWheel->m_pCollObject);
	}
	SetRot(*m_racer->GetOrientation());
	SetPos(*m_racer->GetPosition());
	RequestKillMotion(cAtomPhysics::PhysicsDeltaTime * 4.0f);
}

// FUNCTION: LEGORACERS2 0x444530
void cLegoCar::DamageChassis(float p_amount)
{
	m_health -= p_amount;
	if (m_health <= 0.0f) {
		m_health = 0;
		m_brickManager->DetatchAllBricks(5.0f);
		m_voices[8]->StartSound();
	}
}

// FUNCTION: LEGORACERS2 0x444580
void cLegoCar::RepairChassis(float p_amount)
{
	m_health = p_amount + m_health;
}

// FUNCTION: LEGORACERS2 0x4445a0
void cLegoCar::RepairTheCarTotally()
{
	float delay = 3.0f;
	m_health = m_maxHealth;
	int again;
	do {
		again = m_brickManager->AttatchNextBrick(delay);
		delay += 0.3f;
	} while (again);
}

// FUNCTION: LEGORACERS2 0x4445e0
void cLegoCar::NotifyPitFix(float p_amount)
{
	if (m_pitTimer == 0.0f) {
		m_voices[5]->StartSound();
	}
	m_pitTimer = cLegoCar::m_cMaxPitTimer;
	if (m_pitFixCooldown == 0.0f) {
		m_pitFixCooldown = 0.1f;
		m_unk0x2a4 = p_amount;
		FixCar(p_amount);
	}
}

// FUNCTION: LEGORACERS2 0x444650
void cLegoCar::FixCar(float p_amount)
{
	if (m_health != m_maxHealth) {
		if (m_health < m_bareChassisHealth) {
			float step = p_amount;
			if (m_bareChassisHealth < p_amount + m_health) {
				step = m_bareChassisHealth - m_health;
			}
			RepairChassis(step);
			p_amount = p_amount - step;
		}
		if (p_amount != 0.0f) {
			float cur = m_health;
			float end = cur + p_amount;
			if (end > m_maxHealth) {
				end = m_maxHealth;
			}
			p_amount = cur - m_bareChassisHealth;
			float delay = 3.0f;
			float target = end - m_bareChassisHealth;
			float limit = (float) m_brickManager->m_numBricksOnCar * m_healthPerBrick;
			while (p_amount != target) {
				float chunk = target - p_amount;
				if (m_healthPerBrick < chunk) {
					chunk = m_healthPerBrick;
				}
				p_amount = chunk + p_amount;
				if (p_amount > limit) {
					m_brickManager->AttatchNextBrick(delay);
					limit = limit + m_healthPerBrick;
					delay = delay + 0.1f;
				}
			}
			m_health = end;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4447d0
void cLegoCar::PutWheelsBackOn()
{
	m_voices[6]->StartSound();
}

// FUNCTION: LEGORACERS2 0x4447e0
void cLegoCar::PlayDetatchBrickSound()
{
	m_voices[7]->StartSound();
}

// FUNCTION: LEGORACERS2 0x4447f0
void cLegoCar::DamageCar(float p_amount)
{
	if (m_health > 0.0f && m_pitFixCooldown == 0.0f) {
		float end = m_health - p_amount;
		float rest = 0.0f;
		if (m_health >= m_bareChassisHealth) {
			if (end < m_bareChassisHealth) {
				rest = m_bareChassisHealth - end;
				end = m_bareChassisHealth;
			}
			p_amount = m_health - m_bareChassisHealth;
			float target = end - m_bareChassisHealth;
			float limit = (float) (m_brickManager->m_numBricksOnCar - 1) * m_healthPerBrick;
			while (p_amount != target) {
				float chunk = p_amount - target;
				if (m_healthPerBrick < chunk) {
					chunk = m_healthPerBrick;
				}
				p_amount = p_amount - chunk;
				if (p_amount <= limit) {
					m_brickManager->DetatchNextBrick(5.0f);
					limit = limit - m_healthPerBrick;
				}
			}
			m_health = end;
		}
		else {
			rest = p_amount;
		}
		if (rest != 0.0f) {
			DamageChassis(rest);
		}
	}
}

// FUNCTION: LEGORACERS2 0x444960
void cLegoCar::PinkEffectRepair()
{
	if (m_health >= m_bareChassisHealth) {
		float diff = m_health - m_bareChassisHealth;
		DamageCar(diff);
		FixCar(diff);
	}
}

// The cMobilePhysics-only overrides of cLegoCar get the body at +0x58 as `this` and are adjusted inside (no thunks).
// FUNCTION: LEGORACERS2 0x4449a0
void cLegoCar::ZeroKineticEnergy()
{
	cCar::ZeroKineticEnergy();
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		(*wheel)->ZeroKineticEnergy();
	}
	m_turboBoost = 0;
}

// FUNCTION: LEGORACERS2 0x4449e0
void cLegoCar::RequestKillMotion(float p_value)
{
	m_killMotionTime = p_value;
	ZeroKineticEnergy();
}

// GLOBAL: LEGORACERS2 0x5315a0
const float cLegoCar::m_MinCollisionVelThreshold = 20.0f;

// FUNCTION: LEGORACERS2 0x444a00
void cLegoCar::CollisionCallBack(cCollisionInfo* p_info, cPhysicsCollInfo& p_phys)
{
	cPhysicsCollInfo* p_impact = &p_phys;
	int touching = 0;
	cAtomPhysics* other = p_info->m_objects[0];
	if (other == cObject::m_pPhysicsObject) {
		other = p_info->m_objects[1];
	}
	float scale = m_shellManager->m_radius;
	scale = 1.0f / scale;
	if (scale > 1.0f) {
		scale = 1.0f;
	}
	else if (scale < 0.2f) {
		scale = 0.2f;
	}
	p_impact->m_linearImpulse *= scale;
	p_impact->m_angularImpulse *= scale;
	float ratio = 1.0f;
	if (other->IsMobile(0) != 0) {
		float mine = m_mass;
		float theirs = ((cMobilePhysics*) other)->m_mass;
		if (mine + theirs > 0.1f) {
			ratio = theirs / (mine + theirs);
		}
	}
	float speed = p_info->m_relVel.GetLength() * ratio;
	if (m_racer->m_shieldTexture != -1 && other->IsMobile(0) != 0 && speed > cLegoCar::m_MinCollisionVelThreshold) {
		m_racer->TriggerShield(5.0f);
	}
	p_info->m_objects[0]->GetPos();
	other->GetSurfaceProps(); // mobilebody.cpp
	if ((GetGameState() == tGSBonus || speed >= cLegoCar::m_MinCollisionVelThreshold) && GetGameState() != tGSFoyer && m_hitCooldown == 0.0f) {
		Vector normal = p_info->m_normal;
		Vector vel = FUN_inline_MobileBody()->GetVel();
		float len = vel.GetLength();
		if (len >= 0.001f) {
			normal.Normalise();
			vel /= len;
			// normal.Dot(vel), in this order, to match the original summing order.
			float value = normal.Dot(vel) * speed * -1.0f;
			if (other->IsMobile(0) == 0) {
				if (value < cLegoCar::m_MinCollisionVelThreshold) {
					return;
				}
				speed = value;
			}
			else {
				if (GetGameState() != tGSBonus && speed < 30.0f) {
					return;
				}
				touching = 1;
			}
			if (GetGameState() == tGSBonus && m_racer->m_racerControl == tRacerControlHuman) {
				if (touching) {
					other->m_owner->ProcessMessage(LRMSG_HitRacer, 0);
				}
				else {
					FUN_inline_CarGame()->StaticCollision(speed);
				}
				return;
			}
			// No stun in the bonus game. A switch: an `if` would be merged with the test above.
			switch (GetGameState()) {
			case tGSBonus:
				break;
			default: {
				int type = gpRaceData->m_raceType; // int, not eRaceType: the generated code depends on it
				if (type != tRaceTypeTimeAttack) {
					float f = (1.0f / cLegoCar::m_MinCollisionVelThreshold) * speed;
					if (type == tRaceTypeAdventureRace || type == tRaceTypeFoyer) {
						f = (1.0f - m_damageResistance * 0.9f) * f;
					}
					m_hitStrength = f;
					m_hitCooldown = 0.2f;
					m_unk0x234 = p_info->m_normal;
				}
			}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x444d30
int cLegoCar::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	int params = (int) m_racer;
	cObject* other = p_contact->m_objects[0]->m_owner;
	if (this == other) {
		other = p_contact->m_objects[1]->m_owner;
	}
	other->ProcessMessage(LRMSG_HitRacer, (void*) params);
	return 0;
}

// FUNCTION: LEGORACERS2 0x444d70
float cLegoCar::GetSurfaceGrip()
{
	float cutoff = m_racer->m_gripLoss;
	float grip = (1.0f - cutoff) * m_surface->m_grip + m_gripBonus * 0.5f;
	if (grip > 1.2f) {
		grip = 1.2f;
	}
	return grip;
}

// The sound factors are literals multiplied after the local (a const float global would be loaded first).
// FUNCTION: LEGORACERS2 0x444db0
void cLegoCar::ProcessSounds()
{
	float engineVolume1 = 0.8f;
	float speed = m_sndWheelSpeed;
	float slip = m_sndWheelSlip;
	float fade = m_skidFade;
	int mode = m_engineSound;
	float pitchBase = speed * 0.0125f;
	float engineVolume0 = 0.8f - pitchBase;
	if (mode == eEngineSmallDiesel || mode == eEngineBigDiesel) {
		float pitch = speed * 0.011764706f;
		m_voices[0]->SetPitch(pitch + 0.75f);
		m_voices[1]->SetPitch(pitchBase + 0.6f);
	}
	else if (mode == eEngineTwoStroke) {
		// The product is stored back into pitchBase, so voice 1 uses the new value.
		pitchBase = speed * 0.011111111f;
		m_voices[0]->SetPitch(pitchBase + 0.7f);
		m_voices[1]->SetPitch(pitchBase + 0.3f);
	}
	else if (mode == eEngineLandYacht) {
		// This is voice 1's volume.
		engineVolume1 = (m_engineTime * 0.1f) * 0.2f + speed * 0.016666668f;
		engineVolume0 = 0.0f;
		m_voices[0]->SetPitch(speed * 0.011764706f + 0.8f);
		m_voices[1]->SetPitch(speed * 0.011111111f + 0.5f);
	}
	else {
		if (mode == eEngineUfo) {
			engineVolume0 = (m_engineTime * 0.2f) * 0.2f + speed * 0.005f;
			engineVolume1 = (m_engineTime * 0.1f) * 0.2f + speed * 0.0078125f;
		}
		float pitch = speed * 0.011764706f;
		m_voices[0]->SetPitch(pitch + 0.8f);
		m_voices[1]->SetPitch(pitchBase + 0.5f);
	}
	m_voices[0]->SetVol(engineVolume0, engineVolume0);
	m_voices[1]->SetVol(engineVolume1, engineVolume1);
	m_voices[0]->StartSound();
	m_voices[1]->StartSound();
	if (m_wheelData->m_type != 0xd) {
		if (slip >= 3.0f) {
			if (fade < 0.6f) {
				fade = fade + 0.1f;
			}
			else {
				fade = 0.6f;
			}
			float rev = (slip - 3.0f) * 0.0009765625f;
			m_voices[2]->SetPitch(rev + 0.8f);
			float volume = fade + 0.4f;
			m_voices[2]->SetVol(volume, volume);
			m_voices[2]->StartSound();
		}
		else {
			if (fade <= 0.0f) {
				m_voices[2]->StopSound();
			}
			else {
				fade = fade - 0.2f;
			}
		}
	}
	m_skidFade = fade;
	float boost = m_racer->m_rageBoost;
	if (boost > 0.0f) {
		if (m_boostSoundLevel == 0.0f && boost > 0.25f) {
			m_voices[4]->StartSound();
		}
		m_boostSoundLevel = m_boostSoundLevel + 0.1f;
		if (m_boostSoundLevel > 1.0f) {
			m_boostSoundLevel = 1.0f;
		}
	}
	else {
		m_boostSoundLevel = m_boostSoundLevel - 0.1f;
		if (m_boostSoundLevel < 0.0f) {
			m_boostSoundLevel = 0.0f;
		}
	}
	if (m_boostSoundLevel > 0.0f) {
		m_voices[3]->StartSound();
		float gain = m_boostSoundLevel * 0.7f;
		m_voices[3]->SetVol(gain, gain);
	}
	else {
		m_voices[3]->StopSound();
	}
}

// FUNCTION: LEGORACERS2 0x445160
void cLegoCar::StopSounds()
{
	m_voices[0]->StopSound();
	m_voices[1]->StopSound();
	m_voices[2]->StopSound();
	m_voices[3]->StopSound();
	m_voices[5]->StopSound();
	m_skidFade = 0;
}

// FUNCTION: LEGORACERS2 0x4451b0
cCarShellManager::cCarShellManager()
	: m_count(0), m_items(0), m_carCollObject(0), m_carShell(0), m_chassisCollObject(0), m_boundsShell(0), m_radius(0)
{
}

// FUNCTION: LEGORACERS2 0x4451d0
cCarShellManager::~cCarShellManager()
{
	FatalIfInitialised();
}

// FUNCTION: LEGORACERS2 0x4451e0
void cCarShellManager::FatalIfInitialised() const
{
	if (m_items || m_count || m_boundsShell || m_carShell) {
		Fatal("cCarShellManager Is Not Shutdown.");
	}
}

// FUNCTION: LEGORACERS2 0x445210
void cCarShellManager::ShutDownObject()
{
	if (!m_items && !m_count && !m_boundsShell && !m_carShell) {
		Fatal("cCarShellManager Is Not Initialised.");
	}
}

// FUNCTION: LEGORACERS2 0x445240
void cCarShellManager::SetBricks(cLegoShellBrick** p_bricks, int p_count)
{
	m_count = p_count + 1;
	m_items = (cCollisionObject**) operator new(m_count * 4);
	m_items[p_count] = m_chassisCollObject;
	for (int i = 0; i < p_count; i++) {
		Matrix rotMat;
		rotMat = *p_bricks[i]->GetInitOrientation();
		cLegoShellBrick* brick = p_bricks[i];
		pCollisionSystem->UpdatePosition(brick->m_pCollObject, *brick->GetInitPosition(), rotMat, 1);
		m_items[i] = p_bricks[i]->m_pCollObject;
	}
}

// FUNCTION: LEGORACERS2 0x4452e0
void cCarShellManager::FatalIfShutdown()
{
	delete m_items;
}

// FUNCTION: LEGORACERS2 0x4452f0
void cCarShellManager::InitialiseObject(cLegoCar* p_car)
{
	FatalIfInitialised();
	m_minBounds = Vector(-2.0f, 0.0f, -2.0f);
	m_maxBounds = Vector(2.0f, 3.0f, 2.0f);
	m_carCollObject = p_car->m_pCollObject;
	m_carShell = p_car->m_pRenderObject->m_pModel->m_pCollData;
	m_chassisCollObject = cCollisionSystem::Add(m_carShell, 0);
	cCollisionSystem::DisableCollisions((cCollisionObject*) m_chassisCollObject);
	cCarBrickManager* sub = p_car->m_brickManager;
	SetBricks(sub->m_bricks, sub->m_numBricks);
	cCollisionSystem::GenerateBoundingBox(m_boundsShell, m_items, m_count, &m_minBounds, &m_maxBounds);
	SetShellSize();
	pCollisionSystem->ChangeShell(m_carCollObject, m_boundsShell);
	cCollisionSystem::DisableCollisions((cCollisionObject*) m_carCollObject);
	cCollisionSystem::EnableCollisions(m_carCollObject);
}

// FUNCTION: LEGORACERS2 0x4453f0
void cCarShellManager::DeleteBricks()
{
	ShutDownObject();
	cCollisionSystem::FreeMemory(m_boundsShell);
	FatalIfShutdown();
	cCollisionSystem::Delete(m_chassisCollObject);
	pCollisionSystem->ChangeShell(m_carCollObject, m_carShell);
	m_boundsShell = 0;
	m_items = 0;
	m_count = 0;
	m_carCollObject = 0;
	m_carShell = 0;
	m_chassisCollObject = 0;
}

// FUNCTION: LEGORACERS2 0x445450
void cCarShellManager::DetachBrick(int p_index)
{
	if (p_index < 0 || p_index > m_count + 1) {
		Fatal("Bad Brick Index.");
	}
	m_items[p_index] = 0;
	cCollisionSystem::GenerateBoundingBox(m_boundsShell, m_items, m_count, &m_minBounds, &m_maxBounds);
	SetShellSize();
}

// FUNCTION: LEGORACERS2 0x4454b0
void cCarShellManager::AttachBrick(int p_index, cLegoShellBrick* p_brick)
{
	if (p_index < 0 || p_index > m_count + 1) {
		Fatal("Bad Brick Index.");
	}
	m_items[p_index] = p_brick->m_pCollObject;
	Matrix rotMat;
	Quaternion* rot = p_brick->GetInitOrientation();
	rotMat = *rot;
	pCollisionSystem->UpdatePosition(m_items[p_index], *p_brick->GetInitPosition(), rotMat, 1);
	cCollisionSystem::GenerateBoundingBox(m_boundsShell, m_items, m_count, &m_minBounds, &m_maxBounds);
	SetShellSize();
	cCollisionSystem::DisableCollisions((cCollisionObject*) m_carCollObject);
	cCollisionSystem::EnableCollisions(m_carCollObject);
}

// FUNCTION: LEGORACERS2 0x445560
void cCarShellManager::SetShellSize()
{
	scOBox* box = m_boundsShell->m_shape.m_boxes;
	Vector ext = box->m_half;
	Vector lo = box->m_centre;
	lo -= ext;
	Vector hi = box->m_centre;
	hi += ext;
	float loLenSq = lo.GetLengthSquared();
	float hiLenSq = hi.GetLengthSquared();
	if (loLenSq > hiLenSq) {
		hiLenSq = loLenSq;
	}
	m_radius = sqrtf(hiLenSq);
}

// GLOBAL: LEGORACERS2 0x531684
const float g_unk0x531684 = 0.05263158f;
// GLOBAL: LEGORACERS2 0x531688
const float g_unk0x531688 = -0.01010101f;
// GLOBAL: LEGORACERS2 0x53168c
const float g_unk0x53168c = 0.022222223f;

// Clamps through a reference.
// UNSURE-NAME: the helper boundary is a reconstruction (file-local helper with a real body).
inline void ClampFloat(float& p_value, float p_min, float p_max)
{
	if (p_value > p_max) {
		p_value = p_max;
	}
	else if (p_value < p_min) {
		p_value = p_min;
	}
}

// The force-feedback record of the driver (cLegoRacer::m_forceFeedback, aisupervisor.h); its inline members live here,
// in the only unit that uses them.
// UNSURE-NAME: the two inline members and their names are reconstructions (real bodies).
// Friction from the engine load and the speed.
inline void sLegoCarForceFeedback::SetLoad(float p_load, float p_speed)
{
	if (m_device) {
		if (p_load < 0.2f) {
			p_load = 0.2f;
		}
		float f = (p_speed / p_load - 100.0f) * g_unk0x531688;
		ClampFloat(f, 0.0f, 0.5f);
		m_device->ApplyFriction(f);
	}
}

// Spring from the gearing and the speed.
inline void sLegoCarForceFeedback::SetRevs(float p_gear, float p_speed)
{
	if (m_device) {
		if (p_gear < 0.1f) {
			p_gear = 0.1f;
		}
		float f = (p_gear * p_speed - 1.0f) * g_unk0x531684;
		ClampFloat(f, 0.0f, 1.0f);
		m_device->ApplySpring(f);
	}
}

// FUNCTION: LEGORACERS2 0x445640
void cLegoCar::SetFeedback(float p_feedback)
{
	cLegoRacer* params = m_racer;
	float* tuning = &params->m_surface.m_grip;
	float acc = 0.0f;
	if (m_uprightState == 0) {
		tuning = 0;
	}
	else {
		cLegoWheel** wheel = m_wheels;
		for (int i = 2; i != 0; i--, wheel++) {
			cLegoWheel* thisWheel = *wheel;
			if (thisWheel && thisWheel->m_inContact == 1) {
				acc = acc + 0.5f;
			}
		}
	}
	float load = 0.0f;
	float revs = 0.0f;
	if (tuning) {
		load = acc * tuning[1];
		revs = acc * tuning[0];
	}
	if ((cAtomPhysics::UniqueFrameID & 3) == 0) {
		if (m_joltImpact > 0.0f) {
			float boost = m_joltImpact;
			if (params->m_forceFeedback.m_device != 0 && boost >= 5.0f) {
				boost = (boost - 5.0f) * g_unk0x53168c;
				if (boost > 1.0f) {
					boost = 1.0f;
				}
				if (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01() > 0.5f) {
					boost = boost * -1.0f;
				}
				params->m_forceFeedback.m_device->ApplyJolt(boost);
			}
			if (m_impactSfx != 0) {
				unsigned int last = m_lastImpactSoundFrame;
				if (cAtomPhysics::UniqueFrameID - last > 3) {
					float size = m_sfxImpact;
					gTheGameManager.m_pCollSFXManager->StartCollSFX(m_impactSfx, &m_pos, size);
					last = cAtomPhysics::UniqueFrameID;
				}
				m_lastImpactSoundFrame = last;
				m_impactSfx = 0;
			}
		}
		m_joltImpact = 0.0f;
		m_sfxImpact = 0.0f;
	}
	params = m_racer;
	cInputDevice* device = params->m_forceFeedback.m_device;
	if (device) {
		float boost = params->m_rageBoost;
		if (boost <= 0.0f) {
			device->RemoveSinePeriodic();
			params->m_forceFeedback.m_sinePlaying = 0;
		}
		else if (params->m_forceFeedback.m_sinePlaying == 0) {
			device->ApplySinePeriodic(100.0f, 0.5f);
			params->m_forceFeedback.m_sinePlaying = 1;
		}
	}
	if ((cAtomPhysics::UniqueFrameID & 3) == 0) {
		m_racer->m_forceFeedback.SetLoad(load, p_feedback);
	}
	if ((cAtomPhysics::UniqueFrameID & 3) == 0) {
		m_racer->m_forceFeedback.SetRevs(revs, p_feedback);
	}
}

// FUNCTION: LEGORACERS2 0x445990
void cLegoCar::CollisionEffectCallBack(cCollisionInfo* p_a)
{
	cAtomPhysics* other = p_a->m_objects[1];
	if (other == cObject::m_pPhysicsObject) {
		other = p_a->m_objects[0];
	}
	float impact = -p_a->m_relVel.Dot(p_a->m_normal);
	m_sfxImpact = impact + m_sfxImpact;
	if (other->IsMobile(0) != 0) {
		float otherMass = ((cMobilePhysics*) other)->m_mass;
		float myMass = m_mass;
		impact = (otherMass / (myMass + otherMass)) * impact;
	}
	m_joltImpact = impact + m_joltImpact;
	sPhysicalSurfaceProps rec;
	other->GetSurfacePropsAtPos(rec, m_pos, 1.0f);
	if (rec.m_type > 0) {
		m_impactSfx = rec.m_type;
	}
}

// FUNCTION: LEGORACERS2 0x445a80
void cLegoCar::ManageTextureAnimation(int p_enable, cRenderObject* p_model)
{
	int count;
	cModel* base = p_model->m_pModel;
	count = p_model->m_pModel->m_numGroups;
	char tracks[] = "TRACKS";
	for (int i = 0; i < count; i++) {
		sModelGroup* group = &base->m_groups[i];
		int numEntries = group->m_numMeshes;
		cRenderGroup* entry = group->m_meshes;
		for (; numEntries > 0; numEntries--, entry++) {
			cMaterial* material = gpRenderer->GetMaterial(entry->m_material);
			if (material && !strcmp(material->m_animName, tracks)) {
				if (p_enable == 1) {
					gTheGameManager.AddToTankTrackAnimator((cRenderObject*) p_model, this ? (cMobilePhysics*) this : 0, entry->m_layers.m_blends[0].m_textureIndex);
				}
				else {
					gTheGameManager.RemoveFromTankTrackAnimator((cRenderObject*) p_model);
				}
				return;
			}
		}
	}
}

// Empty on PC (PS2 has a body); the linker shared it with the other empty functions.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cLegoCar::FXSmoke()
{
}
