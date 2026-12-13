// Out-of-line ~cUnk0x5308d0 in this unit only (0x440980; generalmobile.h).
#define LR2_DTOR_5308D0_OUTOFLINE
#include "speedconv.h"
#include "gamestatics.h"
#include "startlights.h"
#include "legocar.h"
#include "mathmacros.h"
#include <math.h>
#include <string.h>
#include "camera.h"
#include "unk447190.h"
#include "engineconsts.h" // g_unk0x53156c defined here (external)
#include "objflags.h"
#include "descinit.h"
#include "contactresponse.h"
#include "surfacemanager.h"
#include "racemanager.h"
#include "terrain2.h"
#include "terrain.h"
#include "gamemanager.h"
#include "eventnames.h"
#include "random.h"
#include "impactsounds.h"
#include "constraint.h"
#include "legowheel.h"
#include "collisionbody.h"
#include "collision.h"
#include "unk679e34.h"


// Static initialisers: 0x440610/0x440620 (2 pi, from maths.h), 0x440630 (NoName), 0x440650,
// 0x440680, 0x4406b0, 0x4406e0 (float constants), 0x440710 (wheel model names), 0x440800 (factory).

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
sFileName g_wheelModels[14] = {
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
cRegisterLegoCar g_legoCarFactory = cRegisterLegoCar("cLegoCar");

// match-only INLINE-PAD: stands in for a missing real inline (dotland1: the original has more inline call
// sites after its nested Dot / GetLength sites, which cuts Dot's nested share below its size; see notes/workers/dotland1.md)
// ipad3: UNKNOWN. Exactly 6 sites, anywhere after the speed GetLength through the end of CollisionCallBack
// (82.97 without). PS2 shows no debug code and no unused inline there (car3); an empty inline leaves no trace.
static inline void FUN_inline_PadDot() {}

// FUNCTION: LEGORACERS2 0x4408a0
cLegoCar::cLegoCar(sLegoCarDesc* p_desc)
	: cCar(p_desc), m_unk0x1bc(p_desc->m_unk0x104), m_unk0x1d4(0), m_unk0x1f4(0), m_unk0x204(0),
	  m_unk0x214(0), m_unk0x218(0), m_unk0x21c(0), m_unk0x25c(0), m_unk0x260(0), m_unk0x264(0),
	  m_unk0x268(0), m_unk0x290(0), m_unk0x294(p_desc->m_unk0x108), m_unk0x29c(0), m_unk0x2c4(0),
	  m_unk0x2c8(0), m_unk0x2cc(0)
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

// The out-of-line copy of cUnk0x5308d0's destructor (inline in every other unit; generalmobile.h).
// SYNTHETIC: LEGORACERS2 0x42f3a0
// cUnk0x5308d0::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x440980
cUnk0x5308d0::~cUnk0x5308d0()
{
}


// The cMobilePhysics at +0x58 of an object, without the null check of a pointer conversion.
// Pieces of the wheel description of 0x4409a0 (a function-local static, 0x56e098, 0x134 bytes). The original
// builds it from temporaries like legobrick.cpp's sBrickDesc (0x43eb90): placement + mass + scale, then the two
// names and the head, copied into one 0xf0-byte head with the model; the rest is the constructor body. Its
// (empty) destructor is registered with atexit (0x442590).


// SIZE 0x38


// SIZE 0x134
struct sInitWheel {
	sInitWheel(const sInitGeneralMobile& p_head, const Vector& p_unk0xfc, const Vector& p_unk0x108) : m_head(p_head)
	{
		m_unk0xf0.m_x = 0.0f;
		m_unk0xf0.m_y = 0.0f;
		m_unk0xf0.m_z = 0.0f;
		m_unk0x114 = 0.375f;
		m_unk0x118 = 50000.0f;
		m_unk0x11c = 7000.0f;
		m_unk0x120 = 0.3f;
		m_unk0x124 = 0.75f;
		m_unk0x128 = 2.5f;
		m_unk0x12c = 0.02f;
		m_unk0x130 = 1;
		m_unk0xfc = p_unk0xfc;
		m_unk0x108 = p_unk0x108;
	}
	~sInitWheel() {}

	sInitGeneralMobile m_head;     // 0x00
	Vector m_unk0xf0;         // 0xf0
	Vector m_unk0xfc;         // 0xfc
	Vector m_unk0x108;        // 0x108
	float m_unk0x114;        // 0x114
	float m_unk0x118;        // 0x118
	float m_unk0x11c;        // 0x11c
	float m_unk0x120;        // 0x120
	float m_unk0x124;        // 0x124
	float m_unk0x128;        // 0x128
	float m_unk0x12c;        // 0x12c
	unsigned int m_unk0x130; // 0x130 wheel bit (0x10, 0x20, 0x40, 0x80)
};


// Description of the car's brick sub-object (cCarBrickManager, legobrick.cpp), 0x3c bytes. The original passes a
// header it does not use (two name temporaries are built and dropped, 0x440e39) and builds its own.
// SIZE 0x3c
struct sLcBricksDesc {
	sLcBricksDesc(const sInitCObject& p_unused, int p_layout, cLegoCar* p_car)
		: m_head(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)), m_layout(p_layout),
		  m_car(p_car)
	{
	}

	sInitCObject m_head; // 0x00
	int m_layout;           // 0x34
	cLegoCar* m_car;        // 0x38
};

// The sound file names of 0x4409a0 are function-local statics whose type has an (empty) destructor: each one
// registers an atexit thunk that is a plain `ret` (0x442500 - 0x442580). sFileName itself has none (the
// g_wheelModels array registers nothing), so this is a separate type in the original.
// match-only: the original's type is unknown; a derived type with an empty destructor gives the atexit registrations.
// SIZE 0x80
struct sLcFileName : public sFileName {
	sLcFileName() {}
	sLcFileName(const char* p_name) : sFileName(p_name) {}
	void operator=(const sFileName& p_other) { *(sFileName*) this = p_other; }
	~sLcFileName() {}
};

// Layout entry of the car (gpRaceData table, m_unk0x1d0), as far as 0x4409a0 reads it.
struct sLcLayout {
	int m_type;          // 0x00
	float m_x;           // 0x04
	float m_y;           // 0x08
	float m_z;           // 0x0c
	float m_halfWidth;   // 0x10
	float m_unk0x14;     // 0x14
	float m_halfLength;  // 0x18
	Vector m_unk0x1c;     // 0x1c
};

// FUNCTION: LEGORACERS2 0x4409a0
void cLegoCar::InitialiseObject()
{
	int created = 0;
	static sInitWheel initWheel(sInitGeneralMobile(
		sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)),
		sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0.5f, 0.1f, 0), 10.0f,
					 MatDiag(1.0f, 1.0f, 1.0f)),
		g_wheelModels[0]
	), Vector(0.0f, 1.0f, 0.0f), Vector(1.0f, 0.0f, 0.0f));
	if ((m_flags.FUN_inline_Bits() & 0x800000) == 0) {
		created = 1;
		m_unk0x1d0 = (int*) gpRaceData->m_slots[m_unk0x1bc->m_unk0x58].m_unk0x320;
		m_unk0x248 = 0;
		for (unsigned int i = 0; i < 4; i++) {
			switch (i) {
			case 1:
				initWheel.m_unk0x130 = 0x20;
				break;
			case 2:
				initWheel.m_unk0x130 = 0x40;
				break;
			case 3:
				initWheel.m_unk0x130 = 0x80;
				break;
			default:
				initWheel.m_unk0x130 = 0x10;
				break;
			}
			if (i < 2) {
				initWheel.m_unk0xf0.m_z = 4.0f;
				initWheel.m_unk0xf0.m_x = 1.0f;
				initWheel.m_unk0xf0.m_y = 1.0f;
			}
			else {
				initWheel.m_unk0xf0.m_y = 4.0f;
				initWheel.m_unk0xf0.m_x = 0.0f;
				initWheel.m_unk0xf0.m_z = 6.0f;
			}
			initWheel.m_unk0x128 = 2.4f;
			initWheel.m_unk0x12c = 0.02f;
			initWheel.m_unk0x124 = 0.15f;
			initWheel.m_unk0x118 = 30000.0f;
			initWheel.m_unk0x11c = 4000.0f;
			initWheel.m_unk0x120 = 0.6f;
			initWheel.m_unk0x114 = 0.45f;
			initWheel.m_head.m_head.m_name = String24("Car x Wheel x");
			int digit = m_unk0x1bc->m_unk0x58 + '0';
			initWheel.m_head.m_head.m_name.m_name[4] = (char) digit;
			initWheel.m_head.m_head.m_name.m_name[0xc] = (char) i + '0';
			initWheel.m_head.m_model = g_wheelModels[*(int*) gpRaceData->m_slots[m_unk0x1bc->m_unk0x58].m_unk0x320];
			m_wheels[i] = new cLegoWheel((sObjectDesc*) &initWheel);
			if (*m_unk0x1d0 != 0 && *m_unk0x1d0 <= 8) {
				m_unk0x24c[i] = operator new(0x14);
				m_unk0x248 = 1;
			}
			if (i == 0) {
				switch (*m_unk0x1d0) {
				case 1:
					m_unk0x228 = 4;
					break;
				case 2:
				case 3:
				case 4:
				case 5:
				case 6:
				case 7:
					m_unk0x228 = 3;
					break;
				case 9:
				case 11:
					m_unk0x228 = 0;
					break;
				case 10:
					m_unk0x228 = 6;
					break;
				case 13:
					m_unk0x228 = 5;
					break;
				case 12:
					m_unk0x228 = 2;
					break;
				default:
					m_unk0x228 = 1;
					break;
				}
			}
		}
		// the brick sub-object (m_unk0x298)
		sLcBricksDesc bricksDesc(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)), m_unk0x294, this);
		m_unk0x298 = new cCarBrickManager((sObjectDesc*) &bricksDesc);
		m_unk0x298->m_flags.NoAutoDelete = 1;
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
		static sLcFileName s_fileRev;
		static sLcFileName s_fileIdle;
		switch (m_unk0x228) {
		case 0:
			s_fileRev = sFileName("Game Data\\sounds\\engines\\looped\\2strrev.vag");
			s_fileIdle = sFileName("Game Data\\sounds\\engines\\looped\\2stidle.vag");
			break;
		case 1:
			s_fileRev = sFileName("Game Data\\sounds\\engines\\looped\\smaldrev.vag");
			s_fileIdle = sFileName("Game Data\\sounds\\engines\\looped\\smaldidl.vag");
			break;
		case 3:
			s_fileRev = sFileName("Game Data\\sounds\\engines\\looped\\revpet1.vag");
			s_fileIdle = sFileName("Game Data\\sounds\\engines\\looped\\idlepet2.vag");
			break;
		case 4:
			s_fileRev = sFileName("Game Data\\sounds\\engines\\looped\\revpet2.vag");
			s_fileIdle = sFileName("Game Data\\sounds\\engines\\looped\\idlepet2.vag");
			break;
		case 5:
			s_fileRev = sFileName("Game Data\\sounds\\mars\\ufo02.vag");
			s_fileIdle = sFileName("Game Data\\sounds\\mars\\blueeng.vag");
			break;
		case 6:
			s_fileRev = sFileName("Game Data\\sounds\\engines\\looped\\landyat.vag");
			s_fileIdle = sFileName("Game Data\\sounds\\car effects\\looped\\gravel.vag");
			break;
		default:
			s_fileRev = sFileName("Game Data\\sounds\\engines\\looped\\bigdrev.vag");
			s_fileIdle = sFileName("Game Data\\sounds\\engines\\looped\\bigdidle.vag");
			break;
		}
		static sLcFileName s_fileGravel("Game Data\\sounds\\car effects\\looped\\gravel.vag");
		static sLcFileName s_fileRageLoop("Game Data\\sounds\\engines\\looped\\rageloop.vag");
		static sLcFileName s_fileRageBoom("Game Data\\sounds\\engines\\looped\\rageboom.vag");
		static sLcFileName s_filePitsHum("Game Data\\sounds\\common\\pitshum.vag");
		static sLcFileName s_fileNewBrick("Game Data\\sounds\\front end\\newbrick.vag");
		static sLcFileName s_fileLostBrick("Game Data\\sounds\\front end\\newbrick.vag");
		static sLcFileName s_fileDelete("Game Data\\sounds\\front end\\delete.vag");
		sInitSoundEffect descRev(nameRev, s_fileRev, m_name);
		sInitSoundEffect descIdle(nameIdle, s_fileIdle, m_name);
		sInitSoundEffect descSkid(nameSkid, s_fileGravel, m_name);
		sInitSoundEffect descWhoosh(nameWhoosh, s_fileRageLoop, m_name);
		sInitSoundEffect descBoom(nameBoom, s_fileRageBoom, m_name);
		sInitSoundEffect descPitHum(namePitHum, s_filePitsHum, m_name);
		sInitSoundEffect descPitAdd(namePitAdd, s_fileNewBrick, m_name);
		sInitSoundEffect descLost(nameLost, s_fileLostBrick, m_name);
		sInitSoundEffect descBroken(nameBroken, s_fileDelete, m_name);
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
	if (created == 1 && m_unk0x1bc->CanHaveShield() == 1) {
		g_unk0x5543f8.AddToShieldAnimator(m_pRenderObject, 0);
	}
	m_unk0x298->InitialiseObject();
	// A NAMED local, not an argument temporary: an address-taken named aggregate interferes with every other
	// stack object, so c2 gives it its own 12-byte slot group = the original's 0x1300 frame (temporary: 0x12f4).
	Vector origin(0.0f, 0.0f, 0.0f);
	Quaternion rot(Vector(0.0f, 0.0f, 0.0f), 1.0f);
	SetPos(origin);
	SetRot(rot);
	FUN_inline_BodyOf(this)->m_physicsGroup = m_unk0x1bc->m_unk0x60;
	m_unk0x1d0 = (int*) gpRaceData->m_slots[m_unk0x1bc->m_unk0x58].m_unk0x320;
	m_unk0x224 = 0.3f;
	m_unk0x208 = ((sLcLayout*) m_unk0x1d0)->m_unk0x1c;
	Vector pos;
	for (unsigned int i = 0; i < 4; i++) {
		cLegoWheel* w = m_wheels[i];
		sLcLayout* layout = (sLcLayout*) m_unk0x1d0;
		if (layout->m_type >= 2 && layout->m_type <= 8) {
			switch (i) {
			case 0:
				pos.m_x = layout->m_x + layout->m_halfWidth;
				pos.m_z = layout->m_z + layout->m_halfLength;
				break;
			case 2:
				pos.m_x = layout->m_x + layout->m_halfWidth;
				pos.m_z = layout->m_z - layout->m_halfLength;
				break;
			case 3:
				pos.m_x = layout->m_x - layout->m_halfWidth;
				pos.m_z = layout->m_z - layout->m_halfLength;
				break;
			default:
				pos.m_x = layout->m_x - layout->m_halfWidth;
				pos.m_z = layout->m_z + layout->m_halfLength;
				break;
			}
		}
		else {
			switch (i) {
			case 1:
				pos.m_x = layout->m_x + layout->m_halfWidth;
				pos.m_z = layout->m_z + layout->m_halfLength;
				break;
			case 2:
				pos.m_x = layout->m_x - layout->m_halfWidth;
				pos.m_z = layout->m_z - layout->m_halfLength;
				break;
			case 3:
				pos.m_x = layout->m_x + layout->m_halfWidth;
				pos.m_z = layout->m_z - layout->m_halfLength;
				break;
			default:
				pos.m_x = layout->m_x - layout->m_halfWidth;
				pos.m_z = layout->m_z + layout->m_halfLength;
				break;
			}
		}
		pos.m_y = layout->m_y;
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
		initWheel.m_head.m_body.m_placement.m_pos = dir;
		w->InitialiseObject();
		w->LinkToParent(this, 0);
		if (m_unk0x248 != 0) {
			cCollisionShell* shell = ((cCollisionObject*) w->GetCollisionObject())->m_model;
			if (shell->m_unk0x04.m_unk0x10 < 1) {
				shell->m_unk0x04.m_unk0x08 = (sUnk0x14*) m_unk0x24c[i];
				shell->m_unk0x04.m_unk0x10 = 1;
			}
			shell->m_unk0x04.m_unk0x08->m_pos = Vector(0.0f, 0.0f, 0.0f);
			shell->m_unk0x04.m_unk0x08->m_unk0x0c = 0.5f;
			shell->m_unk0x04.m_unk0x08->m_unk0x10 = 0.2f;
		}
		if (created == 1) {
			if (*m_unk0x1d0 <= 8 && gpRenderer->UsesShadowVolumes() == 1) {
				w->m_pRenderObject->SetShadowable(1, 0, 1);
			}
			if (m_unk0x1bc->CanHaveShield() == 1) {
				g_unk0x5543f8.AddToShieldAnimator(w->m_pRenderObject, 0);
			}
		}
		w->m_physicsGroup = -4;
		if (*m_unk0x1d0 <= 8) {
			w->m_flags.FUN_inline_ClearFlagNotify(8);
		}
		else {
			w->m_flags.FUN_inline_SetFlagNotify(8);
		}
	}
	if (created == 1) {
		ManageTextureAnimation(1, m_pRenderObject);
	}
	m_wheels[0]->m_unk0x27c = m_wheels[1];
	m_wheels[1]->m_unk0x27c = m_wheels[0];
	m_wheels[2]->m_unk0x27c = m_wheels[3];
	m_wheels[3]->m_unk0x27c = m_wheels[2];
	cLegoRacer* params = m_unk0x1bc;
	m_unk0x1dc = -1;
	m_unk0x1d8 = 0;
	m_unk0x1e0 = 0;
	m_unk0x218 = params->m_unk0x7c + params->m_unk0x7c;
	float f74 = params->m_unk0x74;
	m_unk0x21c = f74;
	float f78 = params->m_unk0x78;
	m_unk0x220 = f78;
	m_unk0x2b8 = 3.0f;
	m_unk0x2b4 = 12.0f;
	m_unk0x2b0 = 15.0f;
	m_unk0x2bc = 15.0f;
	m_unk0x240 = cLegoCar::m_CloseCamDist;
	int count = m_unk0x298->m_unk0x60;
	if (count == 0) {
		count = 1;
	}
	m_unk0x2a4 = 0.0f;
	m_unk0x1d4 = &params->m_unk0xe4;
	m_unk0x2c0 = 12.0f / (float) count;
	m_unk0x2a8 = 0.0f;
	m_unk0x2ac = 0.0f;
	m_unk0x230 = 0.0f;
	m_unk0x22c = 0.0f;
	float* q = (float*) m_unk0x294;
	m_unk0x244 = (q[8] - q[5]) * 0.15f;
	if (m_unk0x244 < 1.0f) {
		m_unk0x244 = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x4425a0
void cLegoCar::ShutDownObject()
{
	ManageTextureAnimation(0, m_pRenderObject);
	int i;
	for (i = 3; i >= 0; i--) {
		cLegoWheel* wheel = m_wheels[i];
		if (m_unk0x1bc->CanHaveShield() == 1) {
			g_unk0x5543f8.RemoveFromShieldAnimator(wheel->m_pRenderObject);
		}
		if (*m_unk0x1d0 <= 8) {
			if (gpRenderer->UsesShadowVolumes() == 1) {
				wheel->m_pRenderObject->SetShadowable(0, 0, 1);
			}
		}
		wheel->ShutDownObject();
	}
	m_unk0x298->ShutDownObject();
	if (m_unk0x1bc->CanHaveShield() == 1) {
		g_unk0x5543f8.RemoveFromShieldAnimator(m_pRenderObject);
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
	if (m_unk0x298) {
		delete m_unk0x298;
	}
	for (i = 3; i >= 0; i--) {
		if (m_unk0x248) {
			delete m_unk0x24c[i];
			int* body = **(int***) ((char*) m_wheels[i] + 0x60);
			body[3] = 0;
			body[5] = 0;
		}
		if (m_wheels[i]) {
			delete m_wheels[i];
		}
	}
}

// GLOBAL: LEGORACERS2 0x53159c
const float cLegoCar::m_cMaxPitHumVol = 0.7f;

// The control word of a car as the update reads it.
struct sLegoCarInput {
	unsigned char m_unk0x00; // 0x00
	unsigned char m_bits;    // 0x01
	signed char m_steer;     // 0x02
	unsigned char m_unk0x03; // 0x03
};

// Float copies of two car-parameter fields (see legobrick.cpp): a by-value inline getter makes the
// original's FPU copy.

// FUNCTION: LEGORACERS2 0x442730
int cLegoCar::UpdateObject(float p_time)
{
	float f13;
	if (m_unk0x214 & 1) {
		m_unk0x214 |= 8;
	}
	else {
		m_unk0x214 &= ~8;
	}
	m_unk0x214 &= 0xfffffffc;
	int changed = 0;
	// The timer at +0x224 spelled at each use (no `float&` local): through a reference c2 kept the
	// compare after the +0x214 stores; the original hoists it above them (b349, 95.27 -> 95.66).
	if (m_unk0x224 >= 4.0f || m_unk0x1bc->m_unk0x68 != 2
		|| g_unk0x554474 == 0) {
		m_unk0x224 = 5.0f;
	}
	else if (g_unk0x554474->m_state >= 2) {
		m_unk0x224 = p_time + m_unk0x224;
	}
	cLegoRacer* params = m_unk0x1bc;
	if (params) {
		m_fadeValue = params->FUN_inline_GetUnk0x70();
		int follow = params->m_unk0x80;
		int camera = params->m_unk0x84;
		if (follow != 0) {
			m_renderInAllCameras = 1;
		}
		else {
			*(int*) &m_pRenderCam = camera;
			m_renderInAllCameras = 0;
		}
		if (params->CanHaveShield() == 1) {
			// The model named once for the store and the call (the original keeps it in ecx for the call;
			// b349 95.66 -> 96.74, lever b330).
			cRenderObject* model = m_pRenderObject;
			model->m_materialIndex = (short) m_unk0x1bc->m_forcedMaterial;
			model->FUN_0043ff70();
			m_pRenderObject->SetForcedTexture(m_unk0x1bc->m_forcedTexture);
			m_pRenderObject->m_flags |= 0x20;
			params = m_unk0x1bc;
			if (params->m_unk0x1ac > 0.0f) {
				g_unk0x5543f8.SetShieldAnimator(m_pRenderObject, params->FUN_inline_GetUnk0x1b0());
			}
		}
		cLegoWheel** wheel = m_wheels;
		int n = 4;
		do {
			cLegoWheel* w = *wheel;
			w->m_fadeValue = m_unk0x1bc->FUN_inline_GetUnk0x70();
			cLegoRacer* p = m_unk0x1bc;
			int wfollow = p->m_unk0x80;
			int wcamera = p->m_unk0x84;
			if (wfollow != 0) {
				w->m_renderInAllCameras = 1;
			}
			else {
				*(int*) &w->m_pRenderCam = wcamera;
				w->m_renderInAllCameras = 0;
			}
			if (m_unk0x1bc->CanHaveShield() == 1) {
				cRenderObject* model = w->m_pRenderObject;
				int index = (short) m_unk0x1bc->m_forcedMaterial;
				model->m_materialIndex = index;
				if (index == -1 && model->m_textureBlend.m_effect == -1) {
					model->m_flags &= 0xffffffef;
				}
				else {
					model->m_flags |= 0x10;
				}
				w->m_pRenderObject->SetForcedTexture(m_unk0x1bc->m_forcedTexture);
				w->m_pRenderObject->m_flags |= 0x20;
				params = m_unk0x1bc;
				if (params->m_unk0x1ac > 0.0f) {
					g_unk0x5543f8.SetShieldAnimator(w->m_pRenderObject, params->FUN_inline_GetUnk0x1b0());
				}
			}
			wheel++;
			n--;
		} while (n != 0);
	}
	cRacerGhostCar* sub = m_unk0x1bc->m_unk0x11c;
	if (sub != 0) {
		if (sub->m_unk0x46530 == 1) {
			ProcessSounds();
		}
	}
	else {
		ProcessSounds();
	}
	if (m_unk0x1b0 > 0.0f) {
		m_unk0x1b0 = m_unk0x1b0 - p_time;
	}
	else {
		m_unk0x1b0 = 0.0f;
	}
	if (m_unk0x1b0 > 0.0f) {
		if (m_steerAngle != 0.0f) {
			changed = 1;
		}
		if (m_engineTorque != 0.0f) {
			changed = 1;
		}
		if (m_unk0x1f4 != 0.0f) {
			changed = 1;
		}
		FUN_inline_BodyOf(this)->ZeroKineticEnergy();
		return changed;
	}
	sLegoCarInput input = *(sLegoCarInput*) m_unk0x1bc->GetControlData(0);
	float speed = m_vel.GetLength();
	float s = 0.0f;
	if (speed < 28.0f) {
		s = (28.0f - speed) * 0.035714287f;
	}
	float oldSteer = m_steerAngle;
	m_steerAngle = (s * 0.3f + 0.5f) * m_unk0x198 * (float) input.m_steer * 0.007874016f;
	if ((m_unk0x1bc->m_unk0xd8 & 1) == 1) {
		m_steerAngle = 0.0f;
	}
	float oldSpeed = m_engineTorque;
	if ((m_unk0x1ac & 2) == 2) {
		m_engineTorque = 0.0f;
	}
	else {
		float limit = (s * 10000.0f) + 10000.0f;
		m_unk0x1a0 = limit;
		// The original rounds (forward + 1) * limit into f13 (same slot) before the product with f12.
		f13 = (m_unk0x1f4 + 1.0f) * limit;
		// match-only: FLOAT-PAREN-BARRIER grouping (likely a macro in the original; c2 does not fold float consts across a
		// paren layer)
		float f3 = (float) ((input.m_bits >> 2) & 1) * 0.1f + ((float) (input.m_bits & 1) * -0.1f);
		float w = m_unk0x1a4;
		float f1 = m_unk0x1bc->m_unk0x194;
		float f12 = m_unk0x218 + 1.0f;
		if (f1 != 0.0f) {
			f12 = (f1 + f1) + f12;
			m_unk0x214 |= 4;
		}
		else {
			m_unk0x214 &= 0xfffffffb;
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
			((cLegoNormalRacer*) m_unk0x1bc)->DoWheelie(p_time);
		}
	}
	float oldForward = m_unk0x1f4;
	m_unk0x1f4 = m_unk0x1f4 - g_unk0x531580 * p_time;
	if (m_unk0x1f4 < 0.0f) {
		m_unk0x1f4 = 0.0f;
	}
	float f2 = 1.0f;
	if (speed < 28.0f) {
		f2 = speed * 0.035714287f;
	}
	m_engineTorque = (2.0f - f2 * m_unk0x1d4->m_unk0x04) * m_engineTorque * 0.5f;
	if ((m_unk0x1ac & 4) == 4) {
		m_brakeTorqueMagnitude = m_unk0x1a8;
	}
	else {
		m_brakeTorqueMagnitude = (float) ((input.m_bits >> 1) & 1) * m_unk0x1a8;
	}
	if (m_brakeTorqueMagnitude != 0.0f) {
		m_engineTorque = 0.0f;
	}
	float scale = m_unk0x1bc->m_unk0x128;
	float newSpeed = scale * m_engineTorque;
	m_engineTorque = newSpeed;
	m_brakeTorqueMagnitude = scale * m_brakeTorqueMagnitude;
	if (newSpeed != oldSpeed) {
		changed = 1;
	}
	if (m_steerAngle != oldSteer) {
		changed = 1;
	}
	if (oldForward != m_unk0x1f4) {
		changed = 1;
	}
	SendThatCarToTheFudgeFactory();
	if (m_unk0x2a8 > 0.0f) {
		m_unk0x2a8 = m_unk0x2a8 - p_time;
		if (m_unk0x2a8 < 0.0f) {
			m_unk0x2a8 = 0.0f;
		}
	}
	if (m_unk0x2ac > 0.0f) {
		m_unk0x2ac = m_unk0x2ac - p_time;
		if (m_unk0x2ac <= 0.0f) {
			m_unk0x2ac = 0.0f;
			m_voices[5]->StopSound();
		}
		float v = (cLegoCar::m_cMaxPitHumVol / cLegoCar::m_cMaxPitTimer) * m_unk0x2ac;
		m_voices[5]->SetVol(v, v);
	}
	if (m_unk0x22c > 0.0f) {
		m_unk0x22c = m_unk0x22c - p_time;
		if (m_unk0x22c < 0.0f) {
			m_unk0x22c = 0.0f;
		}
	}
	SndCalcBestWheelSpeed();
	SndCalcBestWheelSlip();
	FXSmoke();
	SetFeedback(speed);
	params = m_unk0x1bc;
	if ((params->m_unk0xd8 & 4) && m_unk0x1d8 != 0 && params->m_unk0xe4.m_type != 100) {
		((cUnk0x44cb90*) ((char*) params + 0xf8))->FUN_0044cb90();
		m_unk0x1bc->m_unk0xd8 &= 0xfffffffb;
	}
	return changed;
}

// FUNCTION: LEGORACERS2 0x442f20
int cLegoCar::PreparePhysics()
{
	cLegoRacer* params = m_unk0x1bc;
	params->m_unk0xe4.FUN_inline_ResetGrip();
	params = m_unk0x1bc;
	Vector* velocity = &m_p;
	Vector* angular = &m_l;
	Vector* force = &m_f;
	Vector* torque = &m_t;
	if (params->m_unk0xd8 & 4) {
		float normalShare = params->m_unk0xf8.m_unk0x04;
		Vector sum;
		cLegoWheel** wheel = m_wheels;
		sum.FUN_inline_Set(0.0f, 1.0f, 0.0f);
		int touching = 0;
		int n = 4;
		do {
			cLegoWheel* thisWheel = *wheel;
			if (thisWheel->m_unk0x2ac != 0) {
				sum += thisWheel->m_unk0x240;
				touching++;
			}
			wheel++;
			n--;
		} while (n != 0);
		if (touching == 0) {
			sum = params->m_unk0xf8.m_unk0x0c;
		}
		else if (touching > 1) {
			sum.Normalise();
		}
		params = m_unk0x1bc;
		params->m_unk0xf8.m_unk0x0c = sum;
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
	if (g_unk0x554450 == 6 && params->m_unk0x58 == 0) {
		float drag = cMobilePhysics::PhysicsDampingConst;
		torque->m_x = drag * angular->m_x;
		torque->m_y = drag * angular->m_y;
		torque->m_z = drag * angular->m_z;
		drag = cMobilePhysics::PhysicsDampingConst;
		force->m_x = drag * velocity->m_x;
		force->m_y = drag * velocity->m_y;
		force->m_z = drag * velocity->m_z;
		float gravity = FUN_inline_CarGame()->VTable0x74();
		force->m_y = gravity * m_mass + force->m_y;
		return 0;
	}
	return FUN_inline_BodyOf(this)->StandardPreparePhysics();
}

// FUNCTION: LEGORACERS2 0x4431a0
int cLegoCar::UpdatePhysics()
{
	unsigned int& flags = m_unk0x1ac; // UNSURE-REF: reference local reproduces original order; author intent unverified
	float throttle = m_engineTorque;
	flags &= ~8;
	Vector* vel = &m_vel;
	if (throttle == 0.0f && (m_unk0x1b4 & 0xf0) == 0xf0 && vel->GetLengthSquared() < 0.15f) {
		*vel = FUN_inline_Vec3(0, 0, 0);
		m_p = FUN_inline_Vec3(0, 0, 0);
		m_f = FUN_inline_Vec3(0, 0, 0);
		m_t = FUN_inline_Vec3(0, 0, 0);
		m_l = FUN_inline_Vec3(0, 0, 0);
		m_w = FUN_inline_Vec3(0, 0, 0);
		flags |= 8;
	}
	return cGeneralMobile::UpdatePhysics();
}

// The description of a "cLegoCar" is built by 0x443360 in five function-local statics, each with an (empty)
// destructor registered through atexit (plain `ret` thunks 0x443690 - 0x4436d0).
// match-only: the original's types are unknown; derived types with empty destructors give the registrations.
// The placement static is a PS2 sInitAtomPhysics (sPlacementDesc, stubs.h) built by its own constructor.
// original: PC atexit stubs in 0x443690 - 0x4436d0 for it and DefaultLegoCarPhysics (an sInitMobilePhysics); PS2 types have no
// dtor (the derived types only add one).
// SIZE 0x28
struct sLcPlacementDesc : public sPlacementDesc {
	sLcPlacementDesc(const Vector& p_pos, const Quaternion& p_rot, float p_coF, float p_coR, int p_surfaceIndex)
		: sPlacementDesc(p_pos, p_rot, p_coF, p_coR, p_surfaceIndex)
	{
	}
	~sLcPlacementDesc() {}
};

// SIZE 0x38
struct scChassisPhysics : public sInitMobilePhysics {
	scChassisPhysics(const sPlacementDesc& p_placement, float p_mass, const MatDiag& p_unitInvIBody)
		: sInitMobilePhysics(p_placement, p_mass, p_unitInvIBody)
	{
	}
	~scChassisPhysics() {}
};

// The default header of a description: no flags, "NoName", the default parent name.
struct sLcDefaultHeader : public sInitCObject {
	sLcDefaultHeader() : sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)) {}
};

// SIZE 0x104
struct sLcLegoCarDesc {
	sLcLegoCarDesc(const sInitGeneralMobile& p_head) : m_head(p_head)
	{
		m_unk0xf0 = 10000.0f;
		m_unk0xf4 = 1.0f;
		m_unk0xf8 = 0.8f;
		m_unk0xfc = 1.0f;
		m_unk0x100 = 2000.0f;
	}
	~sLcLegoCarDesc() {}

	sInitGeneralMobile m_head; // 0x00
	float m_unk0xf0;     // 0xf0
	float m_unk0xf4;     // 0xf4
	float m_unk0xf8;     // 0xf8
	float m_unk0xfc;     // 0xfc
	float m_unk0x100;    // 0x100
};

// SIZE 0x0c
struct scHandling : public Vector {
	scHandling(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
	~scHandling() {}
};

// What the "cLegoCar" factory receives.
// SIZE 0x110
struct sLcFullDesc {
	sLcFullDesc(const sLcLegoCarDesc& p_desc, cLegoRacer* p_params, void* p_entry, scHandling* p_extra)
		: m_desc(p_desc), m_params(p_params), m_entry(p_entry), m_extra(p_extra)
	{
	}
	~sLcFullDesc() {}

	sLcLegoCarDesc m_desc;        // 0x00
	cLegoRacer* m_params; // 0x104
	void* m_entry;            // 0x108 the car's settings entry (gpRaceData table)
	scHandling* m_extra;     // 0x10c
};

// Creates a "cLegoCar" object from the parameter block p_params at the position *p_pos, named
// p_name. The description lives in function-local statics (initialised once, guard bits at
// 0x56e290): the position of the FIRST call stays in them.
// FUNCTION: LEGORACERS2 0x443360
cObject* cLegoCar::CreateALegoCar(cLegoRacer* p_params, char* p_name, const Vector& p_pos)
{
	static sLcPlacementDesc DefaultLegoCarAtomPhysics(p_pos, Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0.05f, 0.0f, 0);
	static scChassisPhysics DefaultLegoCarPhysics(DefaultLegoCarAtomPhysics, 1000.0f, MatDiag(0.001f, 0.001f, 0.001f));
	static sLcLegoCarDesc CarInit(sInitGeneralMobile(
		sLcDefaultHeader(), DefaultLegoCarPhysics,
		"game data\\objects\\bricks\\arctic\\Chassis\\arctic buggy chassis.MD2"
	));
	static scHandling DefaultHandling(2.4f, 2.4f, 0.7f);
	static sLcFullDesc LegoCarInit(CarInit, p_params, 0, &DefaultHandling);
	void* entry = &gpRaceData->m_slots[p_params->m_unk0x58].m_unk0x20;
	CarInit.m_head.m_head.m_name = String24(p_name);
	LegoCarInit.m_desc.m_head.m_head.m_name = String24(p_name);
	CarInit.m_unk0xf0 = 10000.0f;
	LegoCarInit.m_entry = entry;
	LegoCarInit.m_params = p_params;
	return g_objectFactoryList.ObjectFactory(String24("cLegoCar"), 0x110, (sObjectDesc*) &LegoCarInit, 1);
}

// FUNCTION: LEGORACERS2 0x4436e0
void cLegoCar::StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot)
{
	Vector pos = p_pos;
	cLegoRacer* params = m_unk0x1bc;
	Vector offset = params->m_unk0x130;
	pos += offset;
	Quaternion rot = p_rot;
	rot *= params->FUN_inline_GetTilt();
	cObject::StoreSubFrameState(pos, rot);
}

// FUNCTION: LEGORACERS2 0x443790
void cLegoCar::SpeedBoost(float p_boost)
{
	p_boost = (g_unk0x531584 * p_boost) * m_mass;
	Matrix mat = *FUN_inline_BodyOf(this)->GetMatrix();
	Vector dir;
	dir.m_x = mat.FUN_inline_Get(2);
	dir.m_y = mat.FUN_inline_Get(5);
	dir.m_z = mat.FUN_inline_Get(8);
	dir *= p_boost;
	m_p += dir;
}

// FUNCTION: LEGORACERS2 0x443830
void cLegoCar::GetBackWheelPos(Vector* p_out)
{
	*p_out = *FUN_inline_BodyOf(m_wheels[2])->GetPos();
	Vector* wheelPos = FUN_inline_BodyOf(m_wheels[3])->GetPos();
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
	*p_out = m_wheels[2]->FUN_inline_Vec0xd4();
	Vector offset = m_wheels[3]->FUN_inline_Vec0xd4();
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
	bodyMat = *(FUN_inline_BodyOf(this)->GetRot());
	offset *= bodyMat;
	GetBackWheelPos(&mid);
	mid -= *FUN_inline_BodyOf(this)->GetPos();
	mid -= offset;
	p_out += mid;
}

// FUNCTION: LEGORACERS2 0x4439f0
void cLegoCar::ProcessMessage(String24& p_name, void* p_data)
{
	int p_value = (int) p_data;
	String24* name = (String24*) &p_name;
	if (name->FUN_inline_Equals(&g_hitAPickup)) {
		m_unk0x1bc->ProcessMessage(g_hitAPickup, (void*) p_value);
		return;
	}
	if (name->FUN_inline_Equals(&LRMSG_HitRacer)) {
		m_unk0x1bc->ProcessMessage(LRMSG_HitRacer, (void*) p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitAGoldenBrick)) {
		m_unk0x1bc->ProcessMessage(g_hitAGoldenBrick, (void*) p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitABonusVortex)) {
		m_unk0x1bc->ProcessMessage(g_hitABonusVortex, (void*) p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitByCorkScrew)) {
		m_unk0x1bc->ProcessMessage(g_hitByCorkScrew, (void*) p_value);
	}
	if (name->FUN_inline_Equals(&g_hitBySlizer)) {
		m_unk0x1bc->ProcessMessage(g_hitBySlizer, (void*) p_value);
	}
	if (name->FUN_inline_Equals(&LRMSG_HitByBloodhound)) {
		m_unk0x1bc->ProcessMessage(LRMSG_HitByBloodhound, (void*) p_value);
	}
	if (name->FUN_inline_Equals(&g_hitABonusPickup)) {
		m_unk0x1bc->ProcessMessage(g_hitABonusPickup, (void*) p_value);
	}
	if (name->FUN_inline_Equals(&g_hitAnIceSpike)) {
		m_unk0x1bc->ProcessMessage(g_hitAnIceSpike, (void*) p_value);
	}
	if (name->FUN_inline_Equals(&g_pitSurfaceContact)) {
		NotifyPitFix(*(float*) p_value);
	}
}

// FUNCTION: LEGORACERS2 0x443c00
int cLegoCar::SpecialCameraControl(cCamera* p_camera, int& p_result)
{
	float limit = cLegoCar::m_CloseCamDist;
	if (m_unk0x214 & 4) {
		limit = cLegoCar::m_TurboCamDist;
	}
	limit = limit * m_unk0x244;
	float scale = m_unk0x244;
	if (limit > m_unk0x240) {
		m_unk0x240 = cMobilePhysics::DeltaTime * 10.0f + m_unk0x240;
		if (m_unk0x240 > limit) {
			m_unk0x240 = limit;
		}
	}
	else if (limit < m_unk0x240) {
		m_unk0x240 = m_unk0x240 - cMobilePhysics::DeltaTime * 3.0f;
		if (m_unk0x240 < limit) {
			m_unk0x240 = limit;
		}
	}
	m_unk0x1bc->ProcessNormalRacerCamera(p_camera, p_result, m_unk0x240, scale);
	return 1;
}


// FUNCTION: LEGORACERS2 0x443cd0
void cLegoCar::SendThatCarToTheFudgeFactory()
{
	if (m_unk0x1bc->m_unk0xd8 & 4) {
		return;
	}
	int count = 0;
	// zeroed by the constructor: sum's pieces are numbered at the adds, after contact's (X16)
	Vector sum(0.0f, 0.0f, 0.0f);
	for (int i = 0; i < 4; i++) {
		if (m_wheels[i]->m_unk0x280 != 0) {
			Vector contact = m_wheels[i]->m_unk0x240;
			count++;
			sum.m_x += contact.m_x;
			sum.m_y += contact.m_y;
			sum.m_z += contact.m_z;
		}
	}
	cMobilePhysics* body = FUN_inline_BodyOf(this);
	m_unk0x1d8 = count;
	Matrix* m = ((cMobilePhysics*) ((char*) this + 0x58))->GetMatrix();
	Quaternion target;
	Vector fwd;
	float fx = m->m_m[0][2]; // float locals: fld / fstp copies as in the original (S28)
	fwd.m_x = fx;
	float fy = m->m_m[1][2];
	fwd.m_y = fy;
	float fz = m->m_m[2][2];
	fwd.m_z = fz;
	*(Vector*) &target = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	target.m_w = 1.0f;
	Quaternion rot = *body->GetRot();
	int backwards = 0;
	Vector from = fwd;
	Vector vel = m_vel;
	float fwdX = fwd.m_x; // b329: own copy of fwd.m_x for the dot (IL target deep11)
	if ((vel.m_z * fwd.m_z + vel.m_y * fwd.m_y) + vel.m_x * fwdX < 0.0f) {
		backwards = 1;
	}
	Vector up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;
	if (count == 4) {
		if (m_unk0x1dc == 1) {
			m_unk0x1e0++;
			return;
		}
		m_unk0x1dc = 1;
		m_unk0x1e0 = 0;
		return;
	}
	m_l *= 0.8f;
	m_w *= 0.8f;
	m_t *= 0.8f;
	int state = m_unk0x1dc;
	if (count < 2) {
		if (state == -1) {
			return;
		}
		if (state == 0) {
			(*(int*) ((char*) this + 0x1e0))++;
			from = m_unk0x1f8;
		}
		else {
			m_unk0x1dc = 0;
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
			m_unk0x1f8 = from;
		}
		cLegoRacer* params = m_unk0x1bc;
		if (params->m_unk0xd8 & 4) {
			up = params->m_unk0xf8.m_unk0x0c;
		}
		else if (gpRaceData->m_unk0x48 != 0) {
			Vector pos = *body->GetPos();
			Vector hit;
			char scratch[12];
			// called on the terrain directly (the object is loaded before the arguments: scratch rotation, G4)
			if (gpRaceData->m_unk0x48->GetSupportPoint(pos, *((Vector*) scratch), hit) != 0) {
				up = hit;
			}
		}
		target.CreateLineOfSightOri(from, Vector(0.0f, 0.0f, 0.0f), up, 0);
		Vector col; // the matrix up column, held in a local: the original keeps it on the x87 stack
		col.m_x = m->m_m[0][1];
		col.m_y = m->m_m[1][1];
		col.m_z = m->m_m[2][1];
		float d = up.Dot(col);
		if (d < 0.0f) {
			d = 0.0f;
		}
		rot.LinearInterpolatation(target, rot, (1.0f - d) * 0.08f);
	}
	else {
		if (state == 1) {
			m_unk0x1e0++;
		}
		else {
			m_unk0x1dc = 1;
			m_unk0x1e0 = 0;
		}
		if (fwd.Dot(m_vel) < 0.3f) {
			return;
		}
		// rt6: the original sums (x*x + z*z) + y*y (runtime culprit, 1-ulp AI racer rotation at race frame 18)
		float len = sqrtf((sum.m_x * sum.m_x + sum.m_z * sum.m_z) + sum.m_y * sum.m_y);
		if (len < 0.01f) {
			return;
		}
		double inv; // DOUBLE-AUTHOR: float forms measured flat (obo24)
		sum.m_x *= (inv = 1.0f / len);
		sum.m_y *= inv;
		sum.m_z *= inv;
		target.CreateLineOfSightOri(fwd, Vector(0.0f, 0.0f, 0.0f), sum, 0);
		rot.LinearInterpolatation(target, rot, 0.08f);
	}
	body->SetRot(rot);
}

// FUNCTION: LEGORACERS2 0x444280
void cLegoCar::SndCalcBestWheelSpeed()
{
	if (m_unk0x204) {
		m_unk0x25c = 0;
		return;
	}

	float best = 0;
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		float value = (*wheel)->m_unk0x260;
		float speed = FUN_inline_AbsBits(value);
		if (speed < 12.0f) {
			speed = 12.0f;
		}
		if (speed > best) {
			best = speed;
		}
	}
	m_unk0x25c = best;
}

// FUNCTION: LEGORACERS2 0x444310
void cLegoCar::SndCalcBestWheelSlip()
{
	if (m_unk0x204) {
		m_unk0x260 = 0;
		return;
	}

	float best = 0.0f;
	cLegoWheel** wheel = &m_wheels[2];
	for (int i = 0; i < 2; i++, wheel++) {
		float value = (*wheel)->m_unk0x284;
		if (value > best) {
			best = value;
		}
	}
	m_unk0x260 = best;
}

// FUNCTION: LEGORACERS2 0x444370
void cLegoCar::DisableCar()
{
	m_flags.FUN_inline_SetFlagNotify(8);
	m_flags.FUN_inline_SetFlag(2);
	m_flags.FUN_inline_SetFlag(4);
	FUN_004b9830((cCollisionObject*) *(int*) ((char*) this + 0x60));
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		cLegoWheel* thisWheel = *wheel;
		thisWheel->m_flags.FUN_inline_SetFlagNotify(8);
		thisWheel->m_flags.FUN_inline_SetFlag(2);
		thisWheel->m_flags.FUN_inline_SetFlag(4);
		FUN_004b9830((cCollisionObject*) *(int*) ((char*) thisWheel + 0x60));
	}
	StopSounds();
}

// FUNCTION: LEGORACERS2 0x444440
void cLegoCar::EnableCar()
{
	m_flags.FUN_inline_ClearFlagNotify(8);
	m_flags.FUN_inline_ClearFlag(2);
	m_flags.FUN_inline_ClearFlag(4);
	FUN_004b9850(*(cCollisionObject**) ((char*) this + 0x60));
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		cLegoWheel* thisWheel = *wheel;
		if (*m_unk0x1d0 <= 8) {
			thisWheel->m_flags.FUN_inline_ClearFlagNotify(8);
		}
		thisWheel->m_flags.FUN_inline_ClearFlag(2);
		thisWheel->m_flags.FUN_inline_ClearFlag(4);
		FUN_004b9850(*(cCollisionObject**) ((char*) thisWheel + 0x60));
	}
	cMobilePhysics* body = FUN_inline_BodyOf(this);
	body->SetRot(*m_unk0x1bc->GetOrientation());
	body->SetPos(*m_unk0x1bc->GetPosition());
	DamageChassis(cAtomPhysics::PhysicsDeltaTime * 4.0f);
}

// FUNCTION: LEGORACERS2 0x444530
void cLegoCar::FUN_00444530(float p_amount)
{
	m_unk0x2bc -= p_amount;
	if (m_unk0x2bc <= 0.0f) {
		m_unk0x2bc = 0;
		m_unk0x298->DetatchAllBricks(5.0f);
		m_voices[8]->StartSound();
	}
}

// FUNCTION: LEGORACERS2 0x444580
void cLegoCar::RepairChassis(float p_amount)
{
	m_unk0x2bc = p_amount + m_unk0x2bc;
}

// FUNCTION: LEGORACERS2 0x4445a0
void cLegoCar::RepairTheCarTotally()
{
	float delay = 3.0f;
	m_unk0x2bc = m_unk0x2b0;
	int again;
	do {
		again = m_unk0x298->AttatchNextBrick(delay);
		delay += 0.3f;
	} while (again);
}

// FUNCTION: LEGORACERS2 0x4445e0
void cLegoCar::NotifyPitFix(float p_amount)
{
	if (m_unk0x2ac == 0.0f) {
		m_voices[5]->StartSound();
	}
	m_unk0x2ac = cLegoCar::m_cMaxPitTimer;
	if (m_unk0x2a8 == 0.0f) {
		m_unk0x2a8 = 0.1f;
		m_unk0x2a4 = p_amount;
		FixCar(p_amount);
	}
}

// FUNCTION: LEGORACERS2 0x444650
void cLegoCar::FixCar(float p_amount)
{
	if (m_unk0x2bc != m_unk0x2b0) {
		if (m_unk0x2bc < m_unk0x2b8) {
			float step = p_amount;
			if (m_unk0x2b8 < p_amount + m_unk0x2bc) {
				step = m_unk0x2b8 - m_unk0x2bc;
			}
			RepairChassis(step);
			p_amount = p_amount - step;
		}
		if (p_amount != 0.0f) {
			float cur = m_unk0x2bc;
			float end = cur + p_amount;
			if (end > m_unk0x2b0) {
				end = m_unk0x2b0;
			}
			p_amount = cur - m_unk0x2b8;
			float delay = 3.0f;
			float target = end - m_unk0x2b8;
			float limit = (float) m_unk0x298->m_unk0x70 * m_unk0x2c0;
			while (p_amount != target) {
				float chunk = target - p_amount;
				if (m_unk0x2c0 < chunk) {
					chunk = m_unk0x2c0;
				}
				p_amount = chunk + p_amount;
				if (p_amount > limit) {
					m_unk0x298->AttatchNextBrick(delay);
					limit = limit + m_unk0x2c0;
					delay = delay + 0.1f;
				}
			}
			m_unk0x2bc = end;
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
	if (m_unk0x2bc > 0.0f && m_unk0x2a8 == 0.0f) {
		float end = m_unk0x2bc - p_amount;
		float rest = 0.0f;
		if (m_unk0x2bc >= m_unk0x2b8) {
			if (end < m_unk0x2b8) {
				rest = m_unk0x2b8 - end;
				end = m_unk0x2b8;
			}
			p_amount = m_unk0x2bc - m_unk0x2b8;
			float target = end - m_unk0x2b8;
			float limit = (float) (m_unk0x298->m_unk0x70 - 1) * m_unk0x2c0;
			while (p_amount != target) {
				float chunk = p_amount - target;
				if (m_unk0x2c0 < chunk) {
					chunk = m_unk0x2c0;
				}
				p_amount = p_amount - chunk;
				if (p_amount <= limit) {
					m_unk0x298->DetatchNextBrick(5.0f);
					limit = limit - m_unk0x2c0;
				}
			}
			m_unk0x2bc = end;
		}
		else {
			rest = p_amount;
		}
		if (rest != 0.0f) {
			FUN_00444530(rest);
		}
	}
}

// FUNCTION: LEGORACERS2 0x444960
void cLegoCar::PinkEffectRepair()
{
	if (m_unk0x2bc >= m_unk0x2b8) {
		float diff = m_unk0x2bc - m_unk0x2b8;
		DamageCar(diff);
		FixCar(diff);
	}
}

// The four cMobilePhysics-only overrides of cLegoCar (0x4449a0, 0x444a00, 0x444d30, 0x445990) get the body at
// +0x58 as `this`; VC6 adjusts inside (no thunks), so the car's members are read at -0x58 of it.
// FUNCTION: LEGORACERS2 0x4449a0
void cLegoCar::ZeroKineticEnergy()
{
	cCar::ZeroKineticEnergy();
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		FUN_inline_BodyOf(*wheel)->ZeroKineticEnergy();
	}
	m_unk0x1f4 = 0;
}

// FUNCTION: LEGORACERS2 0x4449e0
void cLegoCar::DamageChassis(float p_value)
{
	m_unk0x1b0 = p_value;
	ZeroKineticEnergy();
}

// GLOBAL: LEGORACERS2 0x5315a0
const float cLegoCar::m_MinCollisionVelThreshold = 20.0f;

// FUNCTION: LEGORACERS2 0x444a00
void cLegoCar::CollisionCallBack(cCollisionInfo* p_info, cPhysicsCollInfo& p_phys)
{
	const int& mode = g_unk0x554450;
	sLegoCarContact* p_contact = (sLegoCarContact*) (int) p_info;
	sUnk0x4fc050Body* p_impact = (sUnk0x4fc050Body*) (int) &p_phys;
	int touching = 0;
	cMobilePhysics* other = p_contact->m_a;
	if (other == cObject::m_pPhysicsObject) {
		other = p_contact->m_b;
	}
	float scale = m_unk0x29c->m_unk0x30;
	scale = 1.0f / scale;
	if (scale > 1.0f) {
		scale = 1.0f;
	}
	else if (scale < 0.2f) {
		scale = 0.2f;
	}
	p_impact->m_unk0x14 *= scale;
	p_impact->m_unk0x20 *= scale;
	float ratio = 1.0f;
	if (other->IsMobile(0) != 0) {
		float mine = m_mass;
		float theirs = other->m_mass;
		if (mine + theirs > 0.1f) {
			ratio = theirs / (mine + theirs);
		}
	}
	float speed = p_contact->m_unk0x30.GetLength() * ratio;
	if (m_unk0x1bc->m_unk0x1b4 != -1 && other->IsMobile(0) != 0 && speed > cLegoCar::m_MinCollisionVelThreshold) {
		m_unk0x1bc->TriggerShield(5.0f);
	}
	p_contact->m_a->GetPos();
	((cAtomPhysics*) other)->GetSurfaceProps(); // mobilebody.cpp
	// match-only INLINE-PAD x6 (pad4: vel through FUN_inline_MobileBody()->GetVel() replaced 1): stand in for missing real inlines (car2: exactly 10 sites are needed anywhere between the
	// speed GetLength and vel.GetLength, so speed's nested Dot is refused and vel's inlined; GetVel() below is one real
	// site (car3). acc4: the two m_unk0x14 / m_unk0x20 scale triples are Vector::operator*= (a real inline) and made 2
	// pads surplus (8 -> 6, 99.20 kept). The PS2 CollisionCallBack has no debug / trace code here (frame: one local Vector), only the two
	// discarded calls above, so no DEAD-DEBUG-PAD story; car3 NEG in notes/workers/car3.md.)
	FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot();
	FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot();
	if ((mode == 6 || speed >= cLegoCar::m_MinCollisionVelThreshold) && mode != 3 && m_unk0x22c == 0.0f) {
		Vector normal = p_contact->m_normal;
		Vector vel = FUN_inline_MobileBody()->GetVel();
		// PS2: Vector::GetLength / dot inlined (sqrt.s of x*x + y*y + z*z; normal.x * vel.x first). The original's
		// y/z kept on the x87 stack and popped after fsqrt are vel's scalarised fields as residents, not doubles.
		float len = vel.GetLength();
		if (len >= 0.001f) {
			normal.Normalise();
			vel /= len;
			// rep9: Vector::Dot, not a hand twin: the original sums (z + y) + x here, which the inlined Dot gives too (same
			// rounding); the old CarDot(vel, normal) twin only kept vel.z resident past the dot (100 -> 99.20, accepted).
			float value = normal.Dot(vel) * speed * -1.0f;
			if (other->IsMobile(0) == 0) {
				if (value < cLegoCar::m_MinCollisionVelThreshold) {
					return;
				}
				speed = value;
			}
			else {
				if (mode != 6 && speed < 30.0f) {
					return;
				}
				touching = 1;
			}
			if (mode == 6 && m_unk0x1bc->m_unk0x68 == 1) {
				if (touching) {
					other->m_owner->ProcessMessage(LRMSG_HitRacer, 0);
				}
				else {
					FUN_inline_CarGame()->VTable0x70(speed);
				}
				return;
			}
			if (mode == 6) {
				return;
			}
			int type = gpRaceData->m_unk0x08;
			if (type != 5) {
				float f = (1.0f / cLegoCar::m_MinCollisionVelThreshold) * speed;
				if (type == 6 || type == 7) {
					f = (1.0f - m_unk0x220 * 0.9f) * f;
				}
				m_unk0x230 = f;
				m_unk0x22c = 0.2f;
				m_unk0x234 = p_contact->m_normal;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x444d30
int cLegoCar::PreventCollisionImpulse(sContact* p_contact)
{
	int params = (int) m_unk0x1bc;
	sLegoCarContact* contact = (sLegoCarContact*) p_contact;
	cObject* other = contact->m_a->m_owner;
	if (this == other) {
		other = contact->m_b->m_owner;
	}
	other->ProcessMessage(LRMSG_HitRacer, (void*) params);
	return 0;
}

// FUNCTION: LEGORACERS2 0x444d70
float cLegoCar::GetSurfaceGrip()
{
	float cutoff = m_unk0x1bc->m_unk0x110;
	float grip = (1.0f - cutoff) * m_unk0x1d4->m_unk0x00 + m_unk0x21c * 0.5f;
	if (grip > 1.2f) {
		grip = 1.2f;
	}
	return grip;
}

// The sound factors are literals: the original pools them for this unit at 0x531668 - 0x531680 in
// descending order of first use, and multiplies the local first (a const float global loads first).
// FUNCTION: LEGORACERS2 0x444db0
void cLegoCar::ProcessSounds()
{
	float engineVolume1 = 0.8f;
	float speed = m_unk0x25c;
	float slip = m_unk0x260;
	float fade = m_unk0x264;
	int mode = m_unk0x228;
	float pitchBase = speed * 0.0125f;
	float engineVolume0 = 0.8f - pitchBase;
	if (mode == 1 || mode == 2) {
		float pitch = speed * 0.011764706f;
		m_voices[0]->SetPitch(pitch + 0.75f);
		m_voices[1]->SetPitch(pitchBase + 0.6f);
	}
	else if (mode == 0) {
		// REAL BUG fixed (L3o): the original stores this product into t, so voice 1 gets t + 0.3f of the new t.
		pitchBase = speed * 0.011111111f;
		m_voices[0]->SetPitch(pitchBase + 0.7f);
		m_voices[1]->SetPitch(pitchBase + 0.3f);
	}
	else if (mode == 6) {
		// REAL BUG fixed (L3o): the original stores this into engineVolume1 (voice 1's volume), not into slip.
		engineVolume1 = (m_unk0x224 * 0.1f) * 0.2f + speed * 0.016666668f;
		engineVolume0 = 0.0f;
		m_voices[0]->SetPitch(speed * 0.011764706f + 0.8f);
		m_voices[1]->SetPitch(speed * 0.011111111f + 0.5f);
	}
	else {
		if (mode == 5) {
			engineVolume0 = (m_unk0x224 * 0.2f) * 0.2f + speed * 0.005f;
			engineVolume1 = (m_unk0x224 * 0.1f) * 0.2f + speed * 0.0078125f;
		}
		float pitch = speed * 0.011764706f;
		m_voices[0]->SetPitch(pitch + 0.8f);
		m_voices[1]->SetPitch(pitchBase + 0.5f);
	}
	m_voices[0]->SetVol(engineVolume0, engineVolume0);
	m_voices[1]->SetVol(engineVolume1, engineVolume1);
	m_voices[0]->StartSound();
	m_voices[1]->StartSound();
	if (*m_unk0x1d0 != 0xd) {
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
	m_unk0x264 = fade;
	float boost = m_unk0x1bc->m_unk0x194;
	if (boost > 0.0f) {
		if (m_unk0x268 == 0.0f && boost > 0.25f) {
			m_voices[4]->StartSound();
		}
		m_unk0x268 = m_unk0x268 + 0.1f;
		if (m_unk0x268 > 1.0f) {
			m_unk0x268 = 1.0f;
		}
	}
	else {
		m_unk0x268 = m_unk0x268 - 0.1f;
		if (m_unk0x268 < 0.0f) {
			m_unk0x268 = 0.0f;
		}
	}
	if (m_unk0x268 > 0.0f) {
		m_voices[3]->StartSound();
		float gain = m_unk0x268 * 0.7f;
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
	m_unk0x264 = 0;
}

// FUNCTION: LEGORACERS2 0x4451b0
cCarShellManager::cCarShellManager()
	: m_count(0), m_items(0), m_unk0x08(0), m_unk0x0c(0), m_unk0x10(0), m_unk0x14(0), m_unk0x30(0)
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
	if (m_items || m_count || m_unk0x14 || m_unk0x0c) {
		Fatal("cCarShellManager Is Not Shutdown.");
	}
}

// FUNCTION: LEGORACERS2 0x445210
void cCarShellManager::ShutDownObject()
{
	if (!m_items && !m_count && !m_unk0x14 && !m_unk0x0c) {
		Fatal("cCarShellManager Is Not Initialised.");
	}
}

// FUNCTION: LEGORACERS2 0x445240
void cCarShellManager::FUN_00445240(cLegoShellBrick** p_bricks, int p_count)
{
	m_count = p_count + 1;
	m_items = (cCollisionObject**) operator new(m_count * 4);
	m_items[p_count] = m_unk0x10;
	for (int i = 0; i < p_count; i++) {
		Matrix rotMat;
		rotMat = *p_bricks[i]->FUN_00440070();
		cLegoShellBrick* brick = p_bricks[i];
		pCollisionSystem->UpdatePosition(*(cCollisionObject**) ((char*) brick + 0x60), *(const Vector*) brick->GetInitPosition(), rotMat, 1);
		m_items[i] = *(cCollisionObject**) ((char*) p_bricks[i] + 0x60);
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
	m_unk0x18 = FUN_inline_Vec3(-2.0f, 0.0f, -2.0f);
	m_unk0x24 = FUN_inline_Vec3(2.0f, 3.0f, 2.0f);
	m_unk0x08 = *(cCollisionObject**) ((char*) p_car + 0x60);
	m_unk0x0c = *(cCollisionShell**) (*(int*) ((char*) p_car->m_pRenderObject + 8) + 0x40);
	m_unk0x10 = FUN_004b9810(m_unk0x0c, 0);
	FUN_004b9830((cCollisionObject*) m_unk0x10);
	cCarBrickManager* sub = p_car->m_unk0x298;
	FUN_00445240(*(cLegoShellBrick***) ((char*) sub + 0x64), *(int*) ((char*) sub + 0x60));
	FUN_004b98d0(m_unk0x14, m_items, m_count, &m_unk0x18, &m_unk0x24);
	SetShellSize();
	pCollisionSystem->ChangeShell(m_unk0x08, m_unk0x14);
	FUN_004b9830((cCollisionObject*) m_unk0x08);
	FUN_004b9850(m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x4453f0
void cCarShellManager::DeleteBricks()
{
	ShutDownObject();
	FUN_004b9890(&m_unk0x14);
	FatalIfShutdown();
	FUN_004b9870(m_unk0x10);
	pCollisionSystem->ChangeShell(m_unk0x08, m_unk0x0c);
	m_unk0x14 = 0;
	m_items = 0;
	m_count = 0;
	m_unk0x08 = 0;
	m_unk0x0c = 0;
	m_unk0x10 = 0;
}

// FUNCTION: LEGORACERS2 0x445450
void cCarShellManager::DetachBrick(int p_index)
{
	if (p_index < 0 || p_index > m_count + 1) {
		Fatal("Bad Brick Index.");
	}
	m_items[p_index] = 0;
	FUN_004b98d0(m_unk0x14, m_items, m_count, &m_unk0x18, &m_unk0x24);
	SetShellSize();
}

// FUNCTION: LEGORACERS2 0x4454b0
void cCarShellManager::AttachBrick(int p_index, cLegoShellBrick* p_brick)
{
	if (p_index < 0 || p_index > m_count + 1) {
		Fatal("Bad Brick Index.");
	}
	m_items[p_index] = *(cCollisionObject**) ((char*) p_brick + 0x60);
	Matrix rotMat;
	Quaternion* rot = p_brick->FUN_00440070();
	rotMat = *rot;
	pCollisionSystem->UpdatePosition(m_items[p_index], *(const Vector*) p_brick->GetInitPosition(), rotMat, 1);
	FUN_004b98d0(m_unk0x14, m_items, m_count, &m_unk0x18, &m_unk0x24);
	SetShellSize();
	FUN_004b9830((cCollisionObject*) m_unk0x08);
	FUN_004b9850(m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x445560
void cCarShellManager::SetShellSize()
{
	float* box = *(float**) ((char*) m_unk0x14 + 0x10);
	Vector ext = *(Vector*) (box + 12);
	Vector lo = *(Vector*) box;
	lo -= ext;
	Vector hi = *(Vector*) box;
	hi += ext;
	float loLenSq = lo.GetLengthSquared();
	float hiLenSq = hi.GetLengthSquared();
	if (loLenSq > hiLenSq) {
		hiLenSq = loLenSq;
	}
	m_unk0x30 = sqrtf(hiLenSq);
}

// GLOBAL: LEGORACERS2 0x531684
const float g_unk0x531684 = 0.05263158f;
// GLOBAL: LEGORACERS2 0x531688
const float g_unk0x531688 = -0.01010101f;
// GLOBAL: LEGORACERS2 0x53168c
const float g_unk0x53168c = 0.022222223f;

// Clamps through a reference (the stores go to the variable's slot and are reloaded for the call).
// match-only: the helper boundary is a reconstruction (S18).
inline void FUN_inline_EngineClamp(float& p_value, float p_min, float p_max)
{
	if (p_value > p_max) {
		p_value = p_max;
	}
	else if (p_value < p_min) {
		p_value = p_min;
	}
}

// The force-feedback record of the driver (cLegoRacer::m_unk0x1ec, aisupervisor.h): its two inline members are
// defined here, the only unit that uses them (PS2 stores through the sub-object pointer too, 0x445640).
// match-only: the two inline members are reconstructed from the dead `add reg, 0x1ec` (their this) and the
// parameters kept on the x87 stack; their names and exact boundaries are guesses.
// Friction (device slot 0x30, PS2 ApplyFriction) from the engine load and the speed.
inline void sLegoCarForceFeedback::FUN_inline_SetLoad(float p_load, float p_speed)
{
	if (m_device) {
		if (p_load < 0.2f) {
			p_load = 0.2f;
		}
		float f = (p_speed / p_load - 100.0f) * g_unk0x531688;
		FUN_inline_EngineClamp(f, 0.0f, 0.5f);
		m_device->ApplyFriction(f);
	}
}

// Spring (device slot 0x2c, PS2 ApplySpring) from the gearing and the speed.
inline void sLegoCarForceFeedback::FUN_inline_SetRevs(float p_gear, float p_speed)
{
	if (m_device) {
		if (p_gear < 0.1f) {
			p_gear = 0.1f;
		}
		float f = (p_gear * p_speed - 1.0f) * g_unk0x531684;
		FUN_inline_EngineClamp(f, 0.0f, 1.0f);
		m_device->ApplySpring(f);
	}
}

// FUNCTION: LEGORACERS2 0x445640
void cLegoCar::SetFeedback(float p_feedback)
{
	cLegoRacer* params = m_unk0x1bc;
	float* tuning = &params->m_unk0xe4.m_unk0x00;
	float acc = 0.0f;
	if (m_unk0x1dc == 0) {
		tuning = 0;
	}
	else {
		cLegoWheel** wheel = m_wheels;
		for (int i = 2; i != 0; i--, wheel++) {
			cLegoWheel* thisWheel = *wheel;
			if (thisWheel && thisWheel->m_unk0x274 == 1) {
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
		if (m_unk0x2c4 > 0.0f) {
			float boost = m_unk0x2c4;
			if (params->m_unk0x1ec.m_device != 0 && boost >= 5.0f) {
				boost = (boost - 5.0f) * g_unk0x53168c;
				if (boost > 1.0f) {
					boost = 1.0f;
				}
				if (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01() > 0.5f) {
					boost = boost * -1.0f;
				}
				params->m_unk0x1ec.m_device->ApplyJolt(boost);
			}
			if (m_unk0x2cc != 0) {
				unsigned int last = m_unk0x290;
				if (cAtomPhysics::UniqueFrameID - last > 3) {
					float size = m_unk0x2c8;
					g_unk0x5544c8->StartCollSFX(m_unk0x2cc, &m_pos, size);
					last = cAtomPhysics::UniqueFrameID;
				}
				m_unk0x290 = last;
				m_unk0x2cc = 0;
			}
		}
		m_unk0x2c4 = 0.0f;
		m_unk0x2c8 = 0.0f;
	}
	params = m_unk0x1bc;
	cInputDevice* device = params->m_unk0x1ec.m_device;
	if (device) {
		float boost = params->m_unk0x194;
		if (boost <= 0.0f) {
			device->RemoveSinePeriodic();
			params->m_unk0x1ec.m_sinePlaying = 0;
		}
		else if (params->m_unk0x1ec.m_sinePlaying == 0) {
			device->ApplySinePeriodic(100.0f, 0.5f);
			params->m_unk0x1ec.m_sinePlaying = 1;
		}
	}
	if ((cAtomPhysics::UniqueFrameID & 3) == 0) {
		m_unk0x1bc->m_unk0x1ec.FUN_inline_SetLoad(load, p_feedback);
	}
	if ((cAtomPhysics::UniqueFrameID & 3) == 0) {
		m_unk0x1bc->m_unk0x1ec.FUN_inline_SetRevs(revs, p_feedback);
	}
}

// FUNCTION: LEGORACERS2 0x445990
void cLegoCar::CollisionEffectCallBack(sContact* p_a)
{
	sLegoCarContact* contact = (sLegoCarContact*) p_a;
	cMobilePhysics* other = contact->m_b;
	if (other == cObject::m_pPhysicsObject) {
		other = contact->m_a;
	}
	float impact = -contact->m_unk0x30.Dot(contact->m_normal);
	m_unk0x2c8 = impact + m_unk0x2c8;
	if (other->IsMobile(0) != 0) {
		float otherMass = other->m_mass;
		float myMass = m_mass;
		impact = (otherMass / (myMass + otherMass)) * impact;
	}
	m_unk0x2c4 = impact + m_unk0x2c4;
	sSurface rec;
	other->GetSurfacePropsAtPos(rec, m_pos, 1.0f);
	if (rec.m_type > 0) {
		m_unk0x2cc = rec.m_type;
	}
}

// FUNCTION: LEGORACERS2 0x445a80
void cLegoCar::ManageTextureAnimation(int p_enable, cRenderObject* p_model)
{
	int count;
	char* base = *(char**) ((char*) p_model + 8);
	count = *(int*) (*(char**) ((char*) p_model + 8) + 0x20);
	char tracks[] = "TRACKS";
	for (int i = 0; i < count; i++) {
		char* group = *(char**) (base + 0xc) + i * 0x14;
		int numEntries = *(int*) (group + 8);
		char* entry = *(char**) (group + 0x10);
		for (; numEntries > 0; numEntries--, entry += 0x3c) {
			sUnk0x4c06d0* material = gpRenderer->GetMaterial(*(short*) (entry + 4));
			if (material && !strcmp((char*) material + 0x4c, tracks)) {
				if (p_enable == 1) {
					g_unk0x5543f8.AddToTankTrackAnimator((cRenderObject*) p_model, this ? (cMobilePhysics*) this : 0, *(short*) (entry + 0x20));
				}
				else {
					g_unk0x5543f8.RemoveFromTankTrackAnimator((cRenderObject*) p_model);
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
