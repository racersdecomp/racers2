// Out-of-line ~cUnk0x5308d0 in this unit only (0x440980; generalmobile.h).
#define LR2_DTOR_5308D0_OUTOFLINE
#include "speedconv.h"
#include "gamestatics.h"
#include "racestart.h"
#include "legocar.h"
#include "mathmacros.h"
#include <math.h>
#include <string.h>
#include "camera.h"
#include "unk447190.h"
#include "engineconsts.h" // g_unk0x53156c defined here (external)
#include "objflags.h"

// The rotation speed of a wheel. (Kept out of legowheel.h: that header's declaration count is tie-sensitive for
// mech.cpp 0x446790 and gameflow.cpp 0x428650, G10.) // match-only placement
inline float FUN_inline_WheelSlip(cLegoWheel* p_wheel)
{
	return p_wheel->m_unk0x260;
}

inline void sLegoCarParams::DoWheelie(float p_time) { ((cLegoNormalRacer*) this)->DoWheelie(p_time); }

// Static initialisers: 0x440610/0x440620 (2 pi, from maths.h), 0x440630 (NoName), 0x440650,
// 0x440680, 0x4406b0, 0x4406e0 (float constants), 0x440710 (wheel model names), 0x440800 (factory).

// GLOBAL: LEGORACERS2 0x531580
const float g_unk0x531580 = 0.1f;

// GLOBAL: LEGORACERS2 0x531584
const float g_unk0x531584 = 25.0f;
// GLOBAL: LEGORACERS2 0x531590
const float g_unk0x531590 = 5.0f;
// GLOBAL: LEGORACERS2 0x531594
const float g_unk0x531594 = 8.0f;
// GLOBAL: LEGORACERS2 0x531598
const float g_unk0x531598 = 0.3f;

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
int cLegoCar::VTable0x50()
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
inline cMobilePhysics* FUN_inline_BodyOf(cObject* p_object)
{
	return (cMobilePhysics*) ((char*) p_object + 0x58);
}

inline float FUN_inline_AbsBits(float p_value)
{
	int bits = *(int*) &p_value & 0x7fffffff;
	return *(float*) &bits;
}

// Pieces of the wheel description of 0x4409a0 (a function-local static, 0x56e098, 0x134 bytes). The original
// builds it from temporaries like legobrick.cpp's sBrickDesc (0x43eb90): placement + mass + scale, then the two
// names and the head, copied into one 0xf0-byte head with the model; the rest is the constructor body. Its
// (empty) destructor is registered with atexit (0x442590).
struct sLcVec3C : public Vector {
	sLcVec3C(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

struct sLcQuatC : public Quaternion {
	sLcQuatC(const Vector& p_v, float p_w)
	{
		Vector::operator=(p_v);
		m_w = p_w;
	}
};

// SIZE 0x38
struct sLcWheelBody {
	sLcWheelBody(const sPlacementDesc& p_placement, float p_mass, const Vector& p_scale)
	{
		m_placement = p_placement;
		m_mass = p_mass;
		m_scale = p_scale;
	}

	sPlacementDesc m_placement; // 0x00 (0x34 in the description)
	float m_mass;               // 0x28 (0x5c)
	Vector m_scale;              // 0x2c (0x60)
};

// SIZE 0xf0
struct sLcWheelHead {
	sLcWheelHead(const sObjectDescHeader& p_head, const sLcWheelBody& p_body, const sFileName& p_model)
		: m_head(p_head), m_body(p_body), m_model(p_model), m_mobileFlags(0)
	{
	}

	sObjectDescHeader m_head;   // 0x00
	sLcWheelBody m_body;        // 0x34
	sFileName m_model;          // 0x6c
	unsigned int m_mobileFlags; // 0xec
};

// SIZE 0x134
struct sInitWheel {
	sInitWheel(const sLcWheelHead& p_head, const Vector& p_unk0xfc, const Vector& p_unk0x108) : m_head(p_head)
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

	sLcWheelHead m_head;     // 0x00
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

// The head of a description with the flag word as sObjectFlags (waterfall.h's sEffectDescHead).
struct sLcDescHead {
	sLcDescHead(const sObjectFlags& p_flags, const String24& p_name, const String24& p_parentName)
		: m_flags(p_flags), m_name(p_name), m_parentName(p_parentName)
	{
	}

	sObjectFlags m_flags; // 0x00
	String24 m_name;       // 0x04
	String24 m_parentName; // 0x1c
};

// Description of the car's brick sub-object (cCarBrickManager, legobrick.cpp), 0x3c bytes. The original passes a
// header it does not use (two name temporaries are built and dropped, 0x440e39) and builds its own.
// SIZE 0x3c
struct sLcBricksDesc {
	sLcBricksDesc(const sObjectDescHeader& p_unused, int p_layout, cLegoCar* p_car)
		: m_head(sObjectFlags(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), String24("NoName"), String24(g_unk0x553888)), m_layout(p_layout),
		  m_car(p_car)
	{
	}

	sLcDescHead m_head; // 0x00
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

// What a wheel's +0x60 points at (a model instance?), as far as 0x4409a0 uses it.
struct sLcWheelSpin {
	Vector m_pos;  // 0x00
	float m_a;    // 0x0c
	float m_b;    // 0x10
};

struct sLcWheelModel {
	char m_unk0x00[0xc];
	sLcWheelSpin* m_spin; // 0x0c
	char m_unk0x10[4];
	int m_count;          // 0x14
};

// FUNCTION: LEGORACERS2 0x4409a0
void cLegoCar::InitialiseObject()
{
	int created = 0;
	static sInitWheel initWheel(sLcWheelHead(
		sObjectDescHeader(0, String24("NoName"), String24(g_unk0x553888)),
		sLcWheelBody(sPlacementDescC(sLcVec3C(0.0f, 0.0f, 0.0f), sLcQuatC(sLcVec3C(0.0f, 0.0f, 0.0f), 1.0f), 0.5f, 0.1f, 0.0f), 10.0f,
					 sLcVec3C(1.0f, 1.0f, 1.0f)),
		g_wheelModels[0]
	), sLcVec3C(0.0f, 1.0f, 0.0f), sLcVec3C(1.0f, 0.0f, 0.0f));
	if ((m_flags & 0x800000) == 0) {
		created = 1;
		m_unk0x1d0 = FUN_inline_At<int*>(gpRaceData, FUN_inline_At<int>(m_unk0x1bc, 0x58) * 0x344 + 0x36c);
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
			int digit = FUN_inline_At<int>(m_unk0x1bc, 0x58) + '0';
			initWheel.m_head.m_head.m_name.m_name[4] = (char) digit;
			initWheel.m_head.m_head.m_name.m_name[0xc] = (char) i + '0';
			initWheel.m_head.m_model = g_wheelModels[*FUN_inline_At<int*>(gpRaceData, FUN_inline_At<int>(m_unk0x1bc, 0x58) * 0x344 + 0x36c)];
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
		sLcBricksDesc bricksDesc(sObjectDescHeader(0, String24("NoName"), String24(g_unk0x553888)), m_unk0x294, this);
		m_unk0x298 = new cCarBrickManager((sObjectDesc*) &bricksDesc);
		m_unk0x298->m_flags |= 0x400000;
		// sounds
		cPS2SoundInterface* snd = FUN_004af2f0(1);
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
		sSoundDesc descRev(nameRev, s_fileRev, m_name);
		sSoundDesc descIdle(nameIdle, s_fileIdle, m_name);
		sSoundDesc descSkid(nameSkid, s_fileGravel, m_name);
		sSoundDesc descWhoosh(nameWhoosh, s_fileRageLoop, m_name);
		sSoundDesc descBoom(nameBoom, s_fileRageBoom, m_name);
		sSoundDesc descPitHum(namePitHum, s_filePitsHum, m_name);
		sSoundDesc descPitAdd(namePitAdd, s_fileNewBrick, m_name);
		sSoundDesc descLost(nameLost, s_fileLostBrick, m_name);
		sSoundDesc descBroken(nameBroken, s_fileDelete, m_name);
		snd->SfxAddSound(&descRev, this, 0);
		snd->SfxAddSound(&descIdle, this, 0);
		snd->SfxAddSound(&descSkid, this, 0);
		snd->SfxAddSound(&descWhoosh, this, 0);
		snd->SfxAddSound(&descBoom, this, 0);
		snd->SfxAddSound(&descPitHum, this, 0);
		snd->SfxAddSound(&descPitAdd, this, 0);
		snd->SfxAddSound(&descLost, this, 0);
		snd->SfxAddSound(&descBroken, this, 0);
		m_voices[1] = snd->VTable0x44(this, &nameRev);
		m_voices[0] = snd->VTable0x44(this, &nameIdle);
		m_voices[2] = snd->VTable0x44(this, &nameSkid);
		m_voices[3] = snd->VTable0x44(this, &nameWhoosh);
		m_voices[4] = snd->VTable0x44(this, &nameBoom);
		m_voices[5] = snd->VTable0x44(this, &namePitHum);
		m_voices[6] = snd->VTable0x44(this, &namePitAdd);
		m_voices[7] = snd->VTable0x44(this, &nameLost);
		m_voices[8] = snd->VTable0x44(this, &nameBroken);
		m_voices[0]->VTable0x18(0.0f, 0.0f);
		m_voices[0]->VTable0x1c(0.0f);
		m_voices[0]->VTable0x08(0x5c0);
		m_voices[1]->VTable0x18(0.0f, 0.0f);
		m_voices[1]->VTable0x1c(0.0f);
		m_voices[1]->VTable0x08(0x5c0);
		m_voices[2]->VTable0x18(0.0f, 0.0f);
		m_voices[2]->VTable0x1c(0.0f);
		m_voices[2]->VTable0x08(0x580);
		m_voices[2]->VTable0x38();
		m_voices[3]->VTable0x18(0.7f, 0.7f);
		m_voices[3]->VTable0x1c(1.0f);
		m_voices[3]->VTable0x08(0x5c0);
		m_voices[3]->VTable0x38();
		m_voices[4]->VTable0x18(0.7f, 0.7f);
		m_voices[4]->VTable0x1c(1.0f);
		m_voices[4]->VTable0x08(0x1c0);
		m_voices[4]->VTable0x38();
		m_voices[5]->VTable0x18(0.7f, 0.7f);
		m_voices[5]->VTable0x1c(1.0f);
		m_voices[5]->VTable0x08(0x580);
		m_voices[5]->VTable0x38();
		m_voices[6]->VTable0x18(0.9f, 0.9f);
		m_voices[6]->VTable0x1c(1.0f);
		m_voices[6]->VTable0x08(0x180);
		m_voices[6]->VTable0x38();
		m_voices[7]->VTable0x18(0.9f, 0.9f);
		m_voices[7]->VTable0x1c(1.0f);
		m_voices[7]->VTable0x08(0x180);
		m_voices[7]->VTable0x38();
		m_voices[8]->VTable0x18(0.9f, 0.9f);
		m_voices[8]->VTable0x1c(1.0f);
		m_voices[8]->VTable0x08(0x180);
		m_voices[8]->VTable0x38();
	}
	cCar::InitialiseObject();
	if (created == 1 && m_unk0x1bc->CanHaveShield() == 1) {
		g_unk0x5543f8.AddToShieldAnimator(m_unk0x48, 0);
	}
	m_unk0x298->InitialiseObject();
	// A NAMED local, not an argument temporary: an address-taken named aggregate interferes with every other
	// stack object, so c2 gives it its own 12-byte slot group = the original's 0x1300 frame (temporary: 0x12f4).
	sLcVec3C origin(0.0f, 0.0f, 0.0f);
	sLcQuatC rot(sLcVec3C(0.0f, 0.0f, 0.0f), 1.0f);
	SetPos(&origin);
	SetRot(&rot);
	FUN_inline_BodyOf(this)->m_unk0x9c = FUN_inline_At<int>(m_unk0x1bc, 0x60);
	m_unk0x1d0 = FUN_inline_At<int*>(gpRaceData, FUN_inline_At<int>(m_unk0x1bc, 0x58) * 0x344 + 0x36c);
	FUN_inline_At<float>(this, 0x224) = 0.3f;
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
			dir = sLcVec3C(0.8f, 0.0f, 1.5f);
			break;
		case 2:
			dir = sLcVec3C(-0.8f, 0.0f, -1.5f);
			break;
		case 3:
			dir = sLcVec3C(0.8f, 0.0f, -1.5f);
			break;
		default:
			dir = sLcVec3C(-0.8f, 0.0f, 1.5f);
			break;
		}
		w->m_unk0x2a0 = dir;
		w->m_unk0x294 = pos;
		initWheel.m_head.m_body.m_placement.m_pos = dir;
		w->InitialiseObject();
		w->LinkToParent(this, 0);
		if (m_unk0x248 != 0) {
			sLcWheelModel* model = *FUN_inline_At<sLcWheelModel**>(w, 0x60);
			if (model->m_count < 1) {
				model->m_spin = (sLcWheelSpin*) m_unk0x24c[i];
				model->m_count = 1;
			}
			model->m_spin->m_pos = sLcVec3C(0.0f, 0.0f, 0.0f);
			model->m_spin->m_a = 0.5f;
			model->m_spin->m_b = 0.2f;
		}
		if (created == 1) {
			if (*m_unk0x1d0 <= 8 && g_renderer->VTable0x190() == 1) {
				w->m_unk0x48->SetShadowable(1, 0, 1);
			}
			if (m_unk0x1bc->CanHaveShield() == 1) {
				g_unk0x5543f8.AddToShieldAnimator(w->m_unk0x48, 0);
			}
		}
		FUN_inline_At<int>(w, 0xf4) = -4;
		if (*m_unk0x1d0 <= 8) {
			FUN_inline_ClearFlagNotify(&w->m_flags, 8);
		}
		else {
			FUN_inline_SetFlagNotify(&w->m_flags, 8);
		}
	}
	if (created == 1) {
		ManageTextureAnimation(1, m_unk0x48);
	}
	FUN_inline_At<cLegoWheel*>(m_wheels[0], 0x27c) = m_wheels[1];
	FUN_inline_At<cLegoWheel*>(m_wheels[1], 0x27c) = m_wheels[0];
	FUN_inline_At<cLegoWheel*>(m_wheels[2], 0x27c) = m_wheels[3];
	FUN_inline_At<cLegoWheel*>(m_wheels[3], 0x27c) = m_wheels[2];
	sLegoCarParams* params = m_unk0x1bc;
	FUN_inline_At<int>(this, 0x1dc) = -1;
	FUN_inline_At<int>(this, 0x1d8) = 0;
	FUN_inline_At<int>(this, 0x1e0) = 0;
	FUN_inline_At<float>(this, 0x218) = FUN_inline_At<float>(params, 0x7c) + FUN_inline_At<float>(params, 0x7c);
	float f74 = FUN_inline_At<float>(params, 0x74);
	FUN_inline_At<float>(this, 0x21c) = f74;
	float f78 = FUN_inline_At<float>(params, 0x78);
	FUN_inline_At<float>(this, 0x220) = f78;
	m_unk0x2b8 = 3.0f;
	m_unk0x2b4 = 12.0f;
	m_unk0x2b0 = 15.0f;
	m_unk0x2bc = 15.0f;
	m_unk0x240 = g_unk0x531590;
	int count = FUN_inline_At<int>(m_unk0x298, 0x60);
	if (count == 0) {
		count = 1;
	}
	m_unk0x2a4 = 0.0f;
	m_unk0x1d4 = (float*) ((char*) params + 0xe4);
	m_unk0x2c0 = 12.0f / (float) count;
	m_unk0x2a8 = 0.0f;
	m_unk0x2ac = 0.0f;
	FUN_inline_At<float>(this, 0x230) = 0.0f;
	FUN_inline_At<float>(this, 0x22c) = 0.0f;
	float* q = (float*) m_unk0x294;
	m_unk0x244 = (q[8] - q[5]) * 0.15f;
	if (m_unk0x244 < 1.0f) {
		m_unk0x244 = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x4425a0
void cLegoCar::ShutDownObject()
{
	ManageTextureAnimation(0, m_unk0x48);
	int i;
	for (i = 3; i >= 0; i--) {
		cLegoWheel* wheel = m_wheels[i];
		if (m_unk0x1bc->CanHaveShield() == 1) {
			g_unk0x5543f8.RemoveFromShieldAnimator(wheel->m_unk0x48);
		}
		if (*m_unk0x1d0 <= 8) {
			if (g_renderer->VTable0x190() == 1) {
				wheel->m_unk0x48->SetShadowable(0, 0, 1);
			}
		}
		wheel->ShutDownObject();
	}
	m_unk0x298->ShutDownObject();
	if (m_unk0x1bc->CanHaveShield() == 1) {
		g_unk0x5543f8.RemoveFromShieldAnimator(m_unk0x48);
	}
	cGeneralMobile::ShutDownObject();
	cPS2SoundInterface* sound = FUN_004af2f0(1);
	sound->VTable0x3c(m_voices[8]);
	sound->VTable0x3c(m_voices[7]);
	sound->VTable0x3c(m_voices[6]);
	sound->VTable0x3c(m_voices[5]);
	sound->VTable0x3c(m_voices[4]);
	sound->VTable0x3c(m_voices[3]);
	sound->VTable0x3c(m_voices[2]);
	sound->VTable0x3c(m_voices[1]);
	sound->VTable0x3c(m_voices[0]);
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
const float g_unk0x53159c = 0.7f;

// A float field read by value (the original copies these through the FPU: an inline getter).
static inline float FUN_inline_CarFloat(void* p_base, int p_offset)
{
	return *(float*) ((char*) p_base + p_offset);
}

// The control word of a car as the update reads it.
struct sLegoCarInput {
	unsigned char m_unk0x00; // 0x00
	unsigned char m_bits;    // 0x01
	signed char m_steer;     // 0x02
	unsigned char m_unk0x03; // 0x03
};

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
	if (FUN_inline_At<float>(this, 0x224) >= 4.0f || FUN_inline_At<int>(m_unk0x1bc, 0x68) != 2
		|| g_unk0x554474 == 0) {
		FUN_inline_At<float>(this, 0x224) = 5.0f;
	}
	else if (FUN_inline_At<int>(g_unk0x554474, 0x58) >= 2) {
		FUN_inline_At<float>(this, 0x224) = p_time + FUN_inline_At<float>(this, 0x224);
	}
	sLegoCarParams* params = m_unk0x1bc;
	if (params) {
		m_unk0x180 = FUN_inline_CarFloat(params, 0x70);
		int follow = FUN_inline_At<int>(params, 0x80);
		int camera = FUN_inline_At<int>(params, 0x84);
		if (follow != 0) {
			m_unk0x184 = 1;
		}
		else {
			*(int*) &m_unk0x188 = camera;
			m_unk0x184 = 0;
		}
		if (params->CanHaveShield() == 1) {
			// The model named once for the store and the call (the original keeps it in ecx for the call;
			// b349 95.66 -> 96.74, lever b330).
			cRenderObject* model = m_unk0x48;
			FUN_inline_At<int>(model, 0xa8) = FUN_inline_At<short>(m_unk0x1bc, 0x1cc);
			model->FUN_0043ff70();
			m_unk0x48->SetForcedTexture((sUnk0x08*) ((char*) m_unk0x1bc + 0x1c4));
			FUN_inline_At<unsigned int>(m_unk0x48, 0xb4) |= 0x20;
			params = m_unk0x1bc;
			if (FUN_inline_At<float>(params, 0x1ac) > 0.0f) {
				g_unk0x5543f8.SetShieldAnimator(m_unk0x48, FUN_inline_CarFloat(params, 0x1b0));
			}
		}
		cLegoWheel** wheel = m_wheels;
		int n = 4;
		do {
			cLegoWheel* w = *wheel;
			w->m_unk0x180 = FUN_inline_CarFloat(m_unk0x1bc, 0x70);
			sLegoCarParams* p = m_unk0x1bc;
			int wfollow = FUN_inline_At<int>(p, 0x80);
			int wcamera = FUN_inline_At<int>(p, 0x84);
			if (wfollow != 0) {
				w->m_unk0x184 = 1;
			}
			else {
				*(int*) &w->m_unk0x188 = wcamera;
				w->m_unk0x184 = 0;
			}
			if (m_unk0x1bc->CanHaveShield() == 1) {
				void* model = w->m_unk0x48;
				int index = FUN_inline_At<short>(m_unk0x1bc, 0x1cc);
				FUN_inline_At<int>(model, 0xa8) = index;
				if (index == -1 && FUN_inline_At<int>(model, 0xac) == -1) {
					FUN_inline_At<unsigned int>(model, 0xb4) &= 0xffffffef;
				}
				else {
					FUN_inline_At<unsigned int>(model, 0xb4) |= 0x10;
				}
				w->m_unk0x48->SetForcedTexture((sUnk0x08*) ((char*) m_unk0x1bc + 0x1c4));
				FUN_inline_At<unsigned int>(w->m_unk0x48, 0xb4) |= 0x20;
				params = m_unk0x1bc;
				if (FUN_inline_At<float>(params, 0x1ac) > 0.0f) {
					g_unk0x5543f8.SetShieldAnimator(w->m_unk0x48, FUN_inline_CarFloat(params, 0x1b0));
				}
			}
			wheel++;
			n--;
		} while (n != 0);
	}
	void* sub = FUN_inline_At<void*>(m_unk0x1bc, 0x11c);
	if (sub == 0 || FUN_inline_At<int>(sub, 0x46530) == 1) {
		ProcessSounds();
	}
	if (m_unk0x1b0 > 0.0f) {
		m_unk0x1b0 = m_unk0x1b0 - p_time;
	}
	else {
		m_unk0x1b0 = 0.0f;
	}
	if (m_unk0x1b0 > 0.0f) {
		if (m_unk0x190 != 0.0f) {
			changed = 1;
		}
		if (m_unk0x18c != 0.0f) {
			changed = 1;
		}
		if (FUN_inline_At<float>(this, 0x1f4) != 0.0f) {
			changed = 1;
		}
		FUN_inline_BodyOf(this)->VTable0x4c();
		return changed;
	}
	sLegoCarInput input = *(sLegoCarInput*) m_unk0x1bc->GetControlData(0);
	// match-only: the length through its own float local (the copy shifts the frame and register rounds, 99.01 -> 99.41).
	float len = (float) sqrt(((Vector*) ((char*) this + 0x118))->FUN_inline_LengthSq());
	float speed = len;
	float s = 0.0f;
	if (speed < 28.0f) {
		s = (28.0f - speed) * 0.035714287f;
	}
	float oldSteer = m_unk0x190;
	m_unk0x190 = (FCAST((s * 0.3f + 0.5f) * m_unk0x198) * (float) (int) input.m_steer) * 0.007874016f;     // match-only DOUBLE-PAREN: macro guess (FCAST around the scaled steer factor)
	if ((FUN_inline_At<int>(m_unk0x1bc, 0xd8) & 1) == 1) {
		m_unk0x190 = 0.0f;
	}
	float oldSpeed = m_unk0x18c;
	// match-only: oldForward read at the end of each arm (one read after the if/else gives other const-0/const-1 ranges, 88.54 -> 99.01).
	float oldForward;
	if ((m_unk0x1ac & 2) == 2) {
		m_unk0x18c = 0.0f;
		oldForward = FUN_inline_At<float>(this, 0x1f4);
	}
	else {
		float limit = (s * 10000.0f) + 10000.0f;
		m_unk0x1a0 = limit;
		// The original rounds (forward + 1) * limit into f13 (same slot) before the product with f12.
		f13 = (FUN_inline_At<float>(this, 0x1f4) + 1.0f) * limit;
		// match-only: the two products as their own locals keep the -0.1 constant (one expression is folded to a subtraction).
		float fwd = (float) ((input.m_bits >> 2) & 1) * 0.1f;
		float back = (float) (input.m_bits & 1) * -0.1f;
		float f3 = fwd + back;
		float f1 = FUN_inline_At<float>(m_unk0x1bc, 0x194);
		float grip = m_unk0x1a4; // match-only: the original loads it before f12
		float f12 = FUN_inline_At<float>(this, 0x218) + 1.0f;
		if (f1 != 0.0f) {
			f12 = (f1 + f1) + f12;
			m_unk0x214 |= 4;
		}
		else {
			m_unk0x214 &= 0xfffffffb;
		}
		f13 = f12 * f13;
		float w = ((grip * f12) * f3) * f13;
		if ((m_unk0x18c > 0.0f && w < 0.0f) || (m_unk0x18c < 0.0f && w > 0.0f)) {
			m_unk0x18c = 0.0f;
		}
		w = w + m_unk0x18c;
		m_unk0x18c = w;
		if (f3 == 0.0f) {
			m_unk0x18c = w * 0.75f;
		}
		if (m_unk0x18c > f13) {
			m_unk0x18c = f13;
		}
		if (-f13 > m_unk0x18c) {
			m_unk0x18c = -f13;
		}
		if (f1 > 0.0f && m_unk0x18c != 0.0f) {
			m_unk0x1bc->DoWheelie(p_time);
		}
		oldForward = FUN_inline_At<float>(this, 0x1f4);
	}
	FUN_inline_At<float>(this, 0x1f4) = FUN_inline_At<float>(this, 0x1f4) - g_unk0x531580 * p_time;
	if (FUN_inline_At<float>(this, 0x1f4) < 0.0f) {
		FUN_inline_At<float>(this, 0x1f4) = 0.0f;
	}
	float f2 = 1.0f;
	if (speed < 28.0f) {
		f2 = speed * 0.035714287f;
	}
	m_unk0x18c = (2.0f - f2 * m_unk0x1d4[1]) * m_unk0x18c * 0.5f;
	if ((m_unk0x1ac & 4) == 4) {
		m_unk0x194 = m_unk0x1a8;
	}
	else {
		m_unk0x194 = (float) ((input.m_bits >> 1) & 1) * m_unk0x1a8;
	}
	if (m_unk0x194 != 0.0f) {
		m_unk0x18c = 0.0f;
	}
	float scale = FUN_inline_At<float>(m_unk0x1bc, 0x128);
	float newSpeed = scale * m_unk0x18c;
	m_unk0x18c = newSpeed;
	m_unk0x194 = scale * m_unk0x194;
	if (newSpeed != oldSpeed) {
		changed = 1;
	}
	if (m_unk0x190 != oldSteer) {
		changed = 1;
	}
	if (oldForward != FUN_inline_At<float>(this, 0x1f4)) {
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
			m_voices[5]->VTable0x38();
		}
		float v = (g_unk0x53159c / g_unk0x531598) * m_unk0x2ac;
		m_voices[5]->VTable0x18(v, v);
	}
	if (FUN_inline_At<float>(this, 0x22c) > 0.0f) {
		FUN_inline_At<float>(this, 0x22c) = FUN_inline_At<float>(this, 0x22c) - p_time;
		if (FUN_inline_At<float>(this, 0x22c) < 0.0f) {
			FUN_inline_At<float>(this, 0x22c) = 0.0f;
		}
	}
	SndCalcBestWheelSpeed();
	SndCalcBestWheelSlip();
	((cGameManager*) this)->FUN_00479030(); // the shared empty function (orig calls 0x479030 here)
	SetFeedback(speed);
	params = m_unk0x1bc;
	if ((FUN_inline_At<unsigned char>(params, 0xd8) & 4) && FUN_inline_At<int>(this, 0x1d8) != 0 && FUN_inline_At<short>(params, 0xf4) != 100) {
		((cUnk0x44cb90*) ((char*) params + 0xf8))->FUN_0044cb90();
		FUN_inline_At<unsigned int>(m_unk0x1bc, 0xd8) &= 0xfffffffb;
	}
	return changed;
}

// The block at params+0xe4 reset at the start of each physics step: two scale factors (m_unk0x1d4
// points at them) and a short counter at +0x10. Reset as one sub-object: its three stores go through
// one materialised pointer (`add eax,0xe4`), which three separate member stores do not give.
struct sLegoCarScale {
	void FUN_inline_Reset()
	{
		m_unk0x10 = 0;
		m_y = 1.0f;
		m_x = 1.0f;
	}

	float m_x;        // 0x00
	float m_y;        // 0x04
	int m_unk0x08;    // 0x08
	int m_unk0x0c;    // 0x0c
	short m_unk0x10;  // 0x10
};

// FUNCTION: LEGORACERS2 0x442f20
int cLegoCar::VTable0x24()
{
	sLegoCarParams* params = m_unk0x1bc;
	FUN_inline_At<sLegoCarScale>(params, 0xe4).FUN_inline_Reset();
	params = m_unk0x1bc;
	Vector* velocity = (Vector*) ((char*) this + 0x100);
	Vector* angular = (Vector*) ((char*) this + 0x10c);
	Vector* force = (Vector*) ((char*) this + 0x154);
	Vector* torque = (Vector*) ((char*) this + 0x160);
	if (FUN_inline_At<unsigned char>(params, 0xd8) & 4) {
		float normalShare = FUN_inline_At<float>(params, 0xfc);
		Vector sum;
		cLegoWheel** wheel = m_wheels;
		sum.FUN_inline_Set(0.0f, 1.0f, 0.0f);
		int touching = 0;
		int n = 4;
		do {
			cLegoWheel* thisWheel = *wheel;
			if (FUN_inline_At<int>(thisWheel, 0x2ac) != 0) {
				sum += FUN_inline_At<Vector>(thisWheel, 0x240);
				touching++;
			}
			wheel++;
			n--;
		} while (n != 0);
		if (touching == 0) {
			sum = FUN_inline_At<Vector>(params, 0x104);
		}
		else if (touching > 1) {
			sum.Normalise();
		}
		params = m_unk0x1bc;
		FUN_inline_At<Vector>(params, 0x104) = sum;
		float drag = g_unk0x579118;
		torque->m_x = drag * angular->m_x;
		torque->m_y = drag * angular->m_y;
		torque->m_z = drag * angular->m_z;
		drag = g_unk0x579118;
		force->m_x = drag * velocity->m_x;
		force->m_y = drag * velocity->m_y;
		force->m_z = drag * velocity->m_z;
		float weight = g_unk0x5790cc * FUN_inline_At<float>(this, 0x178);
		float scale;
		sum.m_x *= (scale = weight * normalShare);
		sum.m_y *= scale;
		sum.m_z *= scale;
		*force += sum;
		FUN_inline_At<float>(this, 0x158) = (1.0f - normalShare) * weight + FUN_inline_At<float>(this, 0x158);
		return 0;
	}
	if (g_unk0x554450 == 6 && FUN_inline_At<int>(params, 0x58) == 0) {
		float drag = g_unk0x579118;
		torque->m_x = drag * angular->m_x;
		torque->m_y = drag * angular->m_y;
		torque->m_z = drag * angular->m_z;
		drag = g_unk0x579118;
		force->m_x = drag * velocity->m_x;
		force->m_y = drag * velocity->m_y;
		force->m_z = drag * velocity->m_z;
		float gravity = FUN_inline_CarGame()->VTable0x74();
		force->m_y = gravity * FUN_inline_At<float>(this, 0x178) + force->m_y;
		return 0;
	}
	return FUN_inline_BodyOf(this)->StandardPreparePhysics();
}

// FUNCTION: LEGORACERS2 0x4431a0
int cLegoCar::VTable0x20()
{
	unsigned int& flags = m_unk0x1ac;
	float throttle = m_unk0x18c;
	flags &= ~8;
	Vector* vel = (Vector*) ((char*) this + 0x118);
	if (throttle == 0.0f && (m_unk0x1b4 & 0xf0) == 0xf0 && vel->FUN_inline_LengthSq() < 0.15f) {
		*vel = FUN_inline_Vec3(0, 0, 0);
		*(Vector*) ((char*) this + 0x100) = FUN_inline_Vec3(0, 0, 0);
		*(Vector*) ((char*) this + 0x154) = FUN_inline_Vec3(0, 0, 0);
		*(Vector*) ((char*) this + 0x160) = FUN_inline_Vec3(0, 0, 0);
		*(Vector*) ((char*) this + 0x10c) = FUN_inline_Vec3(0, 0, 0);
		*(Vector*) ((char*) this + 0x124) = FUN_inline_Vec3(0, 0, 0);
		flags |= 8;
	}
	return cGeneralMobile::VTable0x20();
}

// The description of a "cLegoCar" is built by 0x443360 in five function-local statics, each with an (empty)
// destructor registered through atexit (plain `ret` thunks 0x443690 - 0x4436d0).
// match-only: the original's types are unknown; derived types with empty destructors give the registrations.
// SIZE 0x28
struct sLcCarPlacement : public sPlacementDesc {
	sLcCarPlacement(const Vector& p_pos, const Quaternion& p_rot, float p_a, float p_b, int p_c)
	{
		m_pos = p_pos;
		m_rot = p_rot;
		m_unk0x1c = p_a;
		m_unk0x20 = p_b;
		*(int*) &m_unk0x24 = p_c;
	}
	~sLcCarPlacement() {}
};

// SIZE 0x38
struct sLcCarBody : public sLcWheelBody {
	sLcCarBody(const sPlacementDesc& p_placement, float p_mass, const Vector& p_scale)
		: sLcWheelBody(p_placement, p_mass, p_scale)
	{
	}
	~sLcCarBody() {}
};

// The default header of a description: no flags, "NoName", the default parent name.
struct sLcDefaultHeader : public sObjectDescHeader {
	sLcDefaultHeader() : sObjectDescHeader(0, String24("NoName"), String24(g_unk0x553888)) {}
};

// SIZE 0x104
struct sLcCarDesc {
	sLcCarDesc(const sLcWheelHead& p_head) : m_head(p_head)
	{
		m_unk0xf0 = 10000.0f;
		m_unk0xf4 = 1.0f;
		m_unk0xf8 = 0.8f;
		m_unk0xfc = 1.0f;
		m_unk0x100 = 2000.0f;
	}
	~sLcCarDesc() {}

	sLcWheelHead m_head; // 0x00
	float m_unk0xf0;     // 0xf0
	float m_unk0xf4;     // 0xf4
	float m_unk0xf8;     // 0xf8
	float m_unk0xfc;     // 0xfc
	float m_unk0x100;    // 0x100
};

// SIZE 0x0c
struct sLcCarExtra : public Vector {
	sLcCarExtra(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
	~sLcCarExtra() {}
};

// What the "cLegoCar" factory receives.
// SIZE 0x110
struct sLcCarFullDesc {
	sLcCarFullDesc(const sLcCarDesc& p_desc, sLegoCarParams* p_params, void* p_entry, sLcCarExtra* p_extra)
		: m_desc(p_desc), m_params(p_params), m_entry(p_entry), m_extra(p_extra)
	{
	}
	~sLcCarFullDesc() {}

	sLcCarDesc m_desc;        // 0x00
	sLegoCarParams* m_params; // 0x104
	void* m_entry;            // 0x108 the car's settings entry (gpRaceData table)
	sLcCarExtra* m_extra;     // 0x10c
};

// Creates a "cLegoCar" object from the parameter block p_params at the position *p_pos, named
// p_name. The description lives in function-local statics (initialised once, guard bits at
// 0x56e290): the position of the FIRST call stays in them.
// FUNCTION: LEGORACERS2 0x443360
cObject* FUN_00443360(sLegoCarParams* p_params, const char* p_name, Vector* p_pos)
{
	static sLcCarPlacement s_placement(*p_pos, sLcQuatC(sLcVec3C(0.0f, 0.0f, 0.0f), 1.0f), 0.05f, 0.0f, 0);
	static sLcCarBody s_body(s_placement, 1000.0f, sLcVec3C(0.001f, 0.001f, 0.001f));
	static sLcCarDesc s_desc(sLcWheelHead(
		sLcDefaultHeader(), s_body,
		"game data\\objects\\bricks\\arctic\\Chassis\\arctic buggy chassis.MD2"
	));
	static sLcCarExtra s_extra(2.4f, 2.4f, 0.7f);
	static sLcCarFullDesc s_full(s_desc, p_params, 0, &s_extra);
	void* entry = (char*) gpRaceData + FUN_inline_At<int>(p_params, 0x58) * 0x344 + 0x6c;
	s_desc.m_head.m_head.m_name = String24(p_name);
	s_full.m_desc.m_head.m_head.m_name = String24(p_name);
	s_desc.m_unk0xf0 = 10000.0f;
	s_full.m_entry = entry;
	s_full.m_params = p_params;
	return g_objectFactoryList.ObjectFactory((const char*) &String24("cLegoCar"), 0x110, (sObjectDesc*) &s_full, 1);
}

// FUNCTION: LEGORACERS2 0x4436e0
void cLegoCar::StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot)
{
	Vector pos = p_pos;
	sLegoCarParams* params = m_unk0x1bc;
	Vector offset = params->m_unk0x130;
	pos += offset;
	Quaternion rot = p_rot;
	rot.FUN_004a5500(params->m_unk0x13c);
	cObject::StoreSubFrameState(pos, rot);
}

// FUNCTION: LEGORACERS2 0x443790
void cLegoCar::SpeedBoost(float p_boost)
{
	p_boost = (g_unk0x531584 * p_boost) * *(float*) ((char*) this + 0x178);
	Matrix mat = *FUN_inline_BodyOf(this)->GetMatrix();
	Vector dir;
	dir.m_x = mat.FUN_inline_Get(2);
	dir.m_y = mat.FUN_inline_Get(5);
	dir.m_z = mat.FUN_inline_Get(8);
	dir *= p_boost;
	*(Vector*) ((char*) this + 0x100) += dir;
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
void cLegoCar::CalcWheeliePosOffset(Vector* p_out, Quaternion* p_rot)
{
	Vector mid;
	Vector offset;
	Matrix rotMat;
	Matrix bodyMat;
	GetBackWheelOffset(&offset);
	rotMat.FUN_004a4d30(p_rot);
	offset.FUN_004a4e00(rotMat);
	bodyMat.FUN_004a4d30(FUN_inline_BodyOf(this)->GetRot());
	offset.FUN_004a4e00(bodyMat);
	GetBackWheelPos(&mid);
	mid -= *FUN_inline_BodyOf(this)->GetPos();
	mid -= offset;
	*p_out += mid;
}

// FUNCTION: LEGORACERS2 0x4439f0
void cLegoCar::ProcessMessage(const String24* p_name, void* p_data)
{
	int p_value = (int) p_data;
	String24* name = (String24*) p_name;
	if (name->FUN_inline_Equals(&g_hitAPickup)) {
		m_unk0x1bc->VTable0x3c(&g_hitAPickup, p_value);
		return;
	}
	if (name->FUN_inline_Equals(&LRMSG_HitRacer)) {
		m_unk0x1bc->VTable0x3c(&LRMSG_HitRacer, p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitAGoldenBrick)) {
		m_unk0x1bc->VTable0x3c(&g_hitAGoldenBrick, p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitABonusVortex)) {
		m_unk0x1bc->VTable0x3c(&g_hitABonusVortex, p_value);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitByCorkScrew)) {
		m_unk0x1bc->VTable0x3c(&g_hitByCorkScrew, p_value);
	}
	if (name->FUN_inline_Equals(&g_hitBySlizer)) {
		m_unk0x1bc->VTable0x3c(&g_hitBySlizer, p_value);
	}
	if (name->FUN_inline_Equals(&LRMSG_HitByBloodhound)) {
		m_unk0x1bc->VTable0x3c(&LRMSG_HitByBloodhound, p_value);
	}
	if (name->FUN_inline_Equals(&g_hitABonusPickup)) {
		m_unk0x1bc->VTable0x3c(&g_hitABonusPickup, p_value);
	}
	if (name->FUN_inline_Equals(&g_hitAnIceSpike)) {
		m_unk0x1bc->VTable0x3c(&g_hitAnIceSpike, p_value);
	}
	if (name->FUN_inline_Equals(&g_pitSurfaceContact)) {
		NotifyPitFix(*(float*) p_value);
	}
}

// FUNCTION: LEGORACERS2 0x443c00
int cLegoCar::SpecialCameraControl(int p_camera, int p_b)
{
	float limit = g_unk0x531590;
	if (m_unk0x214 & 4) {
		limit = g_unk0x531594;
	}
	limit = limit * m_unk0x244;
	float scale = m_unk0x244;
	if (limit > m_unk0x240) {
		m_unk0x240 = g_unk0x5790d4 * 10.0f + m_unk0x240;
		if (m_unk0x240 > limit) {
			m_unk0x240 = limit;
		}
	}
	else if (limit < m_unk0x240) {
		m_unk0x240 = m_unk0x240 - g_unk0x5790d4 * 3.0f;
		if (m_unk0x240 < limit) {
			m_unk0x240 = limit;
		}
	}
	((cLegoRacer*) m_unk0x1bc)->ProcessNormalRacerCamera((cCamera*) p_camera, (int*) p_b, m_unk0x240, scale);
	return 1;
}


// Length from three by-value components: the original loads the last two onto the FPU as copies,
// uses the first from memory and pops the copies after the root (b16 length idiom).
// match-only: the double parameters reproduce those copies; the real signature is unknown.
inline float FUN_inline_CarLen3(float p_x, double p_y, double p_z)
{
	return (float) sqrt((p_x * p_x + p_y * p_y) + p_z * p_z);
}

// FUNCTION: LEGORACERS2 0x443cd0
void cLegoCar::SendThatCarToTheFudgeFactory()
{
	if (FUN_inline_At<unsigned char>(m_unk0x1bc, 0xd8) & 4) {
		return;
	}
	int count = 0;
	// zeroed by the constructor: sum's pieces are numbered at the adds, after contact's (X16)
	sVec3C sum(0.0f, 0.0f, 0.0f);
	for (int i = 0; i < 4; i++) {
		if (FUN_inline_At<int>(m_wheels[i], 0x280) != 0) {
			Vector contact = FUN_inline_At<Vector>(m_wheels[i], 0x240);
			count++;
			sum.m_x += contact.m_x;
			sum.m_y += contact.m_y;
			sum.m_z += contact.m_z;
		}
	}
	cMobilePhysics* body = FUN_inline_BodyOf(this);
	FUN_inline_At<int>(this, 0x1d8) = count;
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
	Vector vel = FUN_inline_At<Vector>(this, 0x118);
	float fwdX = fwd.m_x; // b329: own copy of fwd.m_x for the dot (IL target deep11)
	if ((vel.m_z * fwd.m_z + vel.m_y * fwd.m_y) + vel.m_x * fwdX < 0.0f) {
		backwards = 1;
	}
	Vector up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;
	if (count == 4) {
		if (FUN_inline_At<int>(this, 0x1dc) == 1) {
			FUN_inline_At<int>(this, 0x1e0)++;
			return;
		}
		FUN_inline_At<int>(this, 0x1dc) = 1;
		FUN_inline_At<int>(this, 0x1e0) = 0;
		return;
	}
	FUN_inline_At<Vector>(this, 0x10c) *= 0.8f;
	FUN_inline_At<Vector>(this, 0x124) *= 0.8f;
	FUN_inline_At<Vector>(this, 0x160) *= 0.8f;
	int state = FUN_inline_At<int>(this, 0x1dc);
	if (count < 2) {
		if (state == -1) {
			return;
		}
		if (state == 0) {
			(*(int*) ((char*) this + 0x1e0))++;
			from = FUN_inline_At<Vector>(this, 0x1f8);
		}
		else {
			FUN_inline_At<int>(this, 0x1dc) = 0;
			FUN_inline_At<int>(this, 0x1e0) = 0;
			FUN_inline_At<Quaternion>(this, 0x1e4) = rot;
			from = FUN_inline_At<Vector>(this, 0x118);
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
			FUN_inline_At<Vector>(this, 0x1f8) = from;
		}
		sLegoCarParams* params = m_unk0x1bc;
		if (FUN_inline_At<unsigned char>(params, 0xd8) & 4) {
			up = FUN_inline_At<Vector>(params, 0x104);
		}
		else if (FUN_inline_At<void*>(gpRaceData, 0x48) != 0) {
			Vector pos = *body->GetPos();
			Vector hit;
			char scratch[12];
			// called on the real class: the inline forwarder cUnk0x4c4200::GetSupportPoint loads the object
			// before the arguments (scratch rotation, G4)
			if (((cTerrain2*) FUN_inline_At<void*>(gpRaceData, 0x48))->GetSupportPoint(&pos, (Vector*) scratch, &hit) != 0) {
				up = hit;
			}
		}
		target.CreateLineOfSightOri(from, sVec3C(0.0f, 0.0f, 0.0f), up, 0);
		// match-only: double locals and the dot written twice (a clamp macro in the original?) keep the
		// three matrix values on the FPU as copies, popped after the sum (b16 idiom, b13 double locals).
		double mx = m->m_m[0][1];
		double my = m->m_m[1][1];
		double mz = m->m_m[2][1];
		float d = (float) ((up.m_z * mz + up.m_y * my) + up.m_x * mx) < 0.0f ? 0.0f : (float) ((up.m_z * mz + up.m_y * my) + up.m_x * mx);
		rot.LinearInterpolatation(target, rot, (1.0f - d) * 0.08f);
	}
	else {
		if (state == 1) {
			FUN_inline_At<int>(this, 0x1e0)++;
		}
		else {
			FUN_inline_At<int>(this, 0x1dc) = 1;
			FUN_inline_At<int>(this, 0x1e0) = 0;
		}
		Vector* v = (Vector*) ((char*) this + 0x118);
		if ((fwd.m_z * v->m_z + fwd.m_y * v->m_y) + fwd.m_x * v->m_x < 0.3f) {
			return;
		}
		// rt6: the original sums (x*x + z*z) + y*y (runtime culprit, 1-ulp AI racer rotation at race frame 18)
		float len = FUN_inline_CarLen3(sum.m_x, sum.m_z, sum.m_y);
		if (len < 0.01f) {
			return;
		}
		double inv; // match-only: double keeps the factor on the FPU, popped after z (FP-A1 embed below)
		sum.m_x *= (inv = 1.0f / len);
		sum.m_y *= inv;
		sum.m_z *= inv;
		target.CreateLineOfSightOri(fwd, sVec3C(0.0f, 0.0f, 0.0f), sum, 0);
		rot.LinearInterpolatation(target, rot, 0.08f);
	}
	body->SetRot(&rot);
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
		float speed = FUN_inline_AbsBits(FUN_inline_WheelSlip(*wheel));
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

// Show / hide of an object (bit 3 of its flags; 0x2000000 is set whenever it is cleared).
inline void FUN_inline_Changed(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if (!(flags & 8)) {
		flags |= 0x2000000;
	}
}

inline void FUN_inline_Show(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if ((flags & 8) != 8) {
		flags |= 8;
		FUN_inline_Changed(p_object);
	}
}

inline void FUN_inline_Hide(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if (flags & 8) {
		flags &= ~8;
		FUN_inline_Changed(p_object);
	}
}

inline void FUN_inline_SetBit2(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if ((flags & 2) != 2) {
		flags |= 2;
	}
}

inline void FUN_inline_SetBit4(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if ((flags & 4) != 4) {
		flags |= 4;
	}
}

inline void FUN_inline_ClearBit2(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if (flags & 2) {
		flags &= ~2;
	}
}

inline void FUN_inline_ClearBit4(cObject* p_object)
{
	unsigned int& flags = p_object->m_flags;
	if (flags & 4) {
		flags &= ~4;
	}
}

// FUNCTION: LEGORACERS2 0x444370
void cLegoCar::DisableCar()
{
	FUN_inline_Show(this);
	FUN_inline_SetBit2(this);
	FUN_inline_SetBit4(this);
	FUN_004b9830((cCollisionObject*) *(int*) ((char*) this + 0x60));
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		cLegoWheel* thisWheel = *wheel;
		FUN_inline_Show(thisWheel);
		FUN_inline_SetBit2(thisWheel);
		FUN_inline_SetBit4(thisWheel);
		FUN_004b9830((cCollisionObject*) *(int*) ((char*) thisWheel + 0x60));
	}
	StopSounds();
}

// FUNCTION: LEGORACERS2 0x444440
void cLegoCar::EnableCar()
{
	FUN_inline_Hide(this);
	FUN_inline_ClearBit2(this);
	FUN_inline_ClearBit4(this);
	FUN_004b9850(*(int*) ((char*) this + 0x60));
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		cLegoWheel* thisWheel = *wheel;
		if (*m_unk0x1d0 <= 8) {
			FUN_inline_Hide(thisWheel);
		}
		FUN_inline_ClearBit2(thisWheel);
		FUN_inline_ClearBit4(thisWheel);
		FUN_004b9850(*(int*) ((char*) thisWheel + 0x60));
	}
	cMobilePhysics* body = FUN_inline_BodyOf(this);
	body->SetRot(m_unk0x1bc->VTable0x58());
	body->SetPos(m_unk0x1bc->VTable0x54());
	DamageChassis(g_unk0x5790d0 * 4.0f);
}

// FUNCTION: LEGORACERS2 0x444530
void cLegoCar::FUN_00444530(float p_amount)
{
	m_unk0x2bc -= p_amount;
	if (m_unk0x2bc <= 0.0f) {
		m_unk0x2bc = 0;
		m_unk0x298->FUN_0043f4a0(5.0f);
		m_voices[8]->VTable0x34();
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
		m_voices[5]->VTable0x34();
	}
	m_unk0x2ac = g_unk0x531598;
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
	m_voices[6]->VTable0x34();
}

// FUNCTION: LEGORACERS2 0x4447e0
void cLegoCar::PlayDetatchBrickSound()
{
	m_voices[7]->VTable0x34();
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
void cLegoCar::VTable0x4c()
{
	cCar::VTable0x4c();
	cLegoWheel** wheel = m_wheels;
	for (int i = 0; i < 4; i++, wheel++) {
		FUN_inline_BodyOf(*wheel)->VTable0x4c();
	}
	m_unk0x1f4 = 0;
}

// FUNCTION: LEGORACERS2 0x4449e0
void cLegoCar::DamageChassis(float p_value)
{
	m_unk0x1b0 = p_value;
	VTable0x4c();
}

// GLOBAL: LEGORACERS2 0x5315a0
const float g_unk0x5315a0 = 20.0f;

// The same length idiom summing y and z first (0x444a00).
// match-only: the double parameters reproduce the FPU copies; the real signature is unknown.
inline float FUN_inline_CarLen3Yzx(float p_x, double p_y, double p_z)
{
	float r = (float) sqrt((p_y * p_y + p_z * p_z) + p_x * p_x);
	return r;
}

static inline float FUN_inline_CarLenV(const Vector& p_v)
{
	return FUN_inline_CarLen3Yzx(p_v.m_x, p_v.m_y, p_v.m_z);
}

// FUNCTION: LEGORACERS2 0x444a00
void cLegoCar::Body0x3c(int p_a, int p_b)
{
	const int& mode = g_unk0x554450;
	sLegoCarContact* p_contact = (sLegoCarContact*) p_a;
	void* p_impact = (void*) p_b;
	int touching = 0;
	cMobilePhysics* other = p_contact->m_a;
	if (other == cObject::m_unk0x54) {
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
	FUN_inline_At<float>(p_impact, 0x14) = scale * FUN_inline_At<float>(p_impact, 0x14);
	FUN_inline_At<float>(p_impact, 0x18) = scale * FUN_inline_At<float>(p_impact, 0x18);
	FUN_inline_At<float>(p_impact, 0x1c) = scale * FUN_inline_At<float>(p_impact, 0x1c);
	FUN_inline_At<float>(p_impact, 0x20) = scale * FUN_inline_At<float>(p_impact, 0x20);
	FUN_inline_At<float>(p_impact, 0x24) = scale * FUN_inline_At<float>(p_impact, 0x24);
	FUN_inline_At<float>(p_impact, 0x28) = scale * FUN_inline_At<float>(p_impact, 0x28);
	float ratio = 1.0f;
	if (other->VTable0x00(0) != 0) {
		// match-only: 1-float struct copy forces integer mov [esp+0x2c] (dead p_a slot) instead of x87 residency (FX-R1)
		struct sMassCopy {
			float m_v;
		};
		sMassCopy otherMass = *(sMassCopy*) ((char*) other + 0x120);
		float sum = m_unk0x120;
		sum += otherMass.m_v;
		if (sum > 0.1f) {
			ratio = otherMass.m_v / sum;
		}
	}
	float speed = (float) sqrt(p_contact->m_unk0x30.FUN_00431ef0(p_contact->m_unk0x30)) * ratio;
	if (FUN_inline_At<int>(m_unk0x1bc, 0x1b4) != -1 && other->VTable0x00(0) != 0 && speed > g_unk0x5315a0) {
		m_unk0x1bc->TriggerShield(5.0f);
	}
	p_contact->m_a->GetPos();
	((cUnk0x54*) other)->GetSurfaceProps(); // mobilebody.cpp
	if ((mode == 6 || speed >= g_unk0x5315a0) && mode != 3 && FUN_inline_At<float>(this, 0x22c) == 0.0f) {
		Vector normal = p_contact->m_normal;
		Vector vel = m_unk0xc0;
		float len = FUN_inline_CarLenV(vel);
		if (len >= 0.001f) {
			normal.Normalise();
			float inv;
			vel.m_x *= (inv = 1.0f / len);
			vel.m_y *= inv;
			vel.m_z *= inv;
			float vx = vel.m_x;
			float value = ((normal.m_z * vel.m_z + normal.m_y * vel.m_y) + vx * normal.m_x) * speed * -1.0f;
			if (other->VTable0x00(0) == 0) {
				if (value < g_unk0x5315a0) {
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
			if (mode == 6 && FUN_inline_At<int>(m_unk0x1bc, 0x68) == 1) {
				if (touching) {
					other->m_owner->ProcessMessage(&LRMSG_HitRacer, 0);
				}
				else {
					FUN_inline_CarGame()->VTable0x70(speed);
				}
				return;
			}
			if (mode == 6) {
				return;
			}
			int type = FUN_inline_At<int>(gpRaceData, 8);
			if (type != 5) {
				float f = (1.0f / g_unk0x5315a0) * speed;
				if (type == 6 || type == 7) {
					f = (1.0f - FUN_inline_At<float>(this, 0x220) * 0.9f) * f;
				}
				FUN_inline_At<float>(this, 0x230) = f;
				FUN_inline_At<float>(this, 0x22c) = 0.2f;
				FUN_inline_At<Vector>(this, 0x234) = p_contact->m_normal;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x444d30
int cLegoCar::VTable0x34(sContact* p_contact)
{
	int params = (int) m_unk0x1bc;
	sLegoCarContact* contact = (sLegoCarContact*) p_contact;
	cObject* other = contact->m_a->m_owner;
	if (this == other) {
		other = contact->m_b->m_owner;
	}
	other->ProcessMessage(&LRMSG_HitRacer, (void*) params);
	return 0;
}

// FUNCTION: LEGORACERS2 0x444d70
float cLegoCar::GetSurfaceGrip()
{
	float cutoff = m_unk0x1bc->m_unk0x110;
	float grip = (1.0f - cutoff) * *m_unk0x1d4 + m_unk0x21c * 0.5f;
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
	float fade = FUN_inline_At<float>(this, 0x264);
	int mode = m_unk0x228;
	float pitchBase = speed * 0.0125f;
	float engineVolume0 = 0.8f - pitchBase;
	if (mode == 1 || mode == 2) {
		float pitch = speed * 0.011764706f;
		m_voices[0]->VTable0x1c(pitch + 0.75f);
		m_voices[1]->VTable0x1c(pitchBase + 0.6f);
	}
	else if (mode == 0) {
		// REAL BUG fixed (L3o): the original stores this product into t, so voice 1 gets t + 0.3f of the new t.
		pitchBase = speed * 0.011111111f;
		m_voices[0]->VTable0x1c(pitchBase + 0.7f);
		m_voices[1]->VTable0x1c(pitchBase + 0.3f);
	}
	else if (mode == 6) {
		// REAL BUG fixed (L3o): the original stores this into engineVolume1 (voice 1's volume), not into slip.
		engineVolume1 = (FUN_inline_At<float>(this, 0x224) * 0.1f) * 0.2f + speed * 0.016666668f;
		engineVolume0 = 0.0f;
		m_voices[0]->VTable0x1c(speed * 0.011764706f + 0.8f);
		m_voices[1]->VTable0x1c(speed * 0.011111111f + 0.5f);
	}
	else {
		if (mode == 5) {
			engineVolume0 = (FUN_inline_At<float>(this, 0x224) * 0.2f) * 0.2f + speed * 0.005f;
			engineVolume1 = (FUN_inline_At<float>(this, 0x224) * 0.1f) * 0.2f + speed * 0.0078125f;
		}
		float pitch = speed * 0.011764706f;
		m_voices[0]->VTable0x1c(pitch + 0.8f);
		m_voices[1]->VTable0x1c(pitchBase + 0.5f);
	}
	m_voices[0]->VTable0x18(engineVolume0, engineVolume0);
	m_voices[1]->VTable0x18(engineVolume1, engineVolume1);
	m_voices[0]->VTable0x34();
	m_voices[1]->VTable0x34();
	if (*m_unk0x1d0 != 0xd) {
		if (slip >= 3.0f) {
			if (fade < 0.6f) {
				fade = fade + 0.1f;
			}
			else {
				fade = 0.6f;
			}
			float rev = (slip - 3.0f) * 0.0009765625f;
			m_voices[2]->VTable0x1c(rev + 0.8f);
			float volume = fade + 0.4f;
			m_voices[2]->VTable0x18(volume, volume);
			m_voices[2]->VTable0x34();
		}
		else {
			if (fade <= 0.0f) {
				m_voices[2]->VTable0x38();
			}
			else {
				fade = fade - 0.2f;
			}
		}
	}
	FUN_inline_At<float>(this, 0x264) = fade;
	float boost = FUN_inline_At<float>(m_unk0x1bc, 0x194);
	if (boost > 0.0f) {
		if (FUN_inline_At<float>(this, 0x268) == 0.0f && boost > 0.25f) {
			m_voices[4]->VTable0x34();
		}
		FUN_inline_At<float>(this, 0x268) = FUN_inline_At<float>(this, 0x268) + 0.1f;
		if (FUN_inline_At<float>(this, 0x268) > 1.0f) {
			FUN_inline_At<float>(this, 0x268) = 1.0f;
		}
	}
	else {
		FUN_inline_At<float>(this, 0x268) = FUN_inline_At<float>(this, 0x268) - 0.1f;
		if (FUN_inline_At<float>(this, 0x268) < 0.0f) {
			FUN_inline_At<float>(this, 0x268) = 0.0f;
		}
	}
	if (FUN_inline_At<float>(this, 0x268) > 0.0f) {
		m_voices[3]->VTable0x34();
		float gain = FUN_inline_At<float>(this, 0x268) * 0.7f;
		m_voices[3]->VTable0x18(gain, gain);
	}
	else {
		m_voices[3]->VTable0x38();
	}
}

// FUNCTION: LEGORACERS2 0x445160
void cLegoCar::StopSounds()
{
	m_voices[0]->VTable0x38();
	m_voices[1]->VTable0x38();
	m_voices[2]->VTable0x38();
	m_voices[3]->VTable0x38();
	m_voices[5]->VTable0x38();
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
void cCarShellManager::FatalIfInitialised()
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
	m_items = (int*) operator new(m_count * 4);
	m_items[p_count] = m_unk0x10;
	for (int i = 0; i < p_count; i++) {
		Matrix rotMat;
		rotMat.FUN_004a4d30(p_bricks[i]->FUN_00440070());
		cLegoShellBrick* brick = p_bricks[i];
		pCollisionSystem->UpdatePosition((cCollisionObject*) *(int*) ((char*) brick + 0x60), brick->GetInitPosition(), (int) &rotMat, 1);
		m_items[i] = *(int*) ((char*) p_bricks[i] + 0x60);
	}
}

// FUNCTION: LEGORACERS2 0x4452e0
void cCarShellManager::FatalIfShutdown()
{
	delete m_items;
}

// FUNCTION: LEGORACERS2 0x4452f0
void cCarShellManager::FUN_004452f0(cLegoCar* p_car)
{
	FatalIfInitialised();
	m_unk0x18 = FUN_inline_Vec3(-2.0f, 0.0f, -2.0f);
	m_unk0x24 = FUN_inline_Vec3(2.0f, 3.0f, 2.0f);
	m_unk0x08 = *(int*) ((char*) p_car + 0x60);
	m_unk0x0c = *(int*) (*(int*) ((char*) p_car->m_unk0x48 + 8) + 0x40);
	m_unk0x10 = FUN_004b9810(m_unk0x0c, 0);
	FUN_004b9830((cCollisionObject*) m_unk0x10);
	cCarBrickManager* sub = p_car->m_unk0x298;
	FUN_00445240(*(cLegoShellBrick***) ((char*) sub + 0x64), *(int*) ((char*) sub + 0x60));
	FUN_004b98d0(&m_unk0x14, (int) m_items, m_count, (int) &m_unk0x18, (int) &m_unk0x24);
	SetShellSize();
	pCollisionSystem->ChangeShell((int*) m_unk0x08, (int) m_unk0x14);
	FUN_004b9830((cCollisionObject*) m_unk0x08);
	FUN_004b9850(m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x4453f0
void cCarShellManager::DeleteBricks()
{
	ShutDownObject();
	FUN_004b9890(&m_unk0x14);
	FatalIfShutdown();
	FUN_004b9870(&m_unk0x10);
	pCollisionSystem->ChangeShell((int*) m_unk0x08, m_unk0x0c);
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
	FUN_004b98d0(&m_unk0x14, (int) m_items, m_count, (int) &m_unk0x18, (int) &m_unk0x24);
	SetShellSize();
}

// FUNCTION: LEGORACERS2 0x4454b0
void cCarShellManager::AttachBrick(int p_index, cLegoShellBrick* p_brick)
{
	if (p_index < 0 || p_index > m_count + 1) {
		Fatal("Bad Brick Index.");
	}
	m_items[p_index] = *(int*) ((char*) p_brick + 0x60);
	Matrix rotMat;
	Quaternion* rot = p_brick->FUN_00440070();
	rotMat.FUN_004a4d30(rot);
	pCollisionSystem->UpdatePosition((cCollisionObject*) m_items[p_index], p_brick->GetInitPosition(), (int) &rotMat, 1);
	FUN_004b98d0(&m_unk0x14, (int) m_items, m_count, (int) &m_unk0x18, (int) &m_unk0x24);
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
	float loLenSq = lo.FUN_inline_LengthSq();
	float hiLenSq = hi.FUN_inline_LengthSq();
	if (loLenSq > hiLenSq) {
		hiLenSq = loLenSq;
	}
	m_unk0x30 = (float) sqrt(hiLenSq);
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

// The engine voice of the car parameters (sLegoCarParams+0x1ec): the playing flag and the voice.
// match-only: the two inline members are reconstructed from the dead `add reg, 0x1ec` (their this) and the
// parameters kept on the x87 stack; their names and exact boundaries are guesses.
struct sLegoCarEngineVoice {
	// Slot 0x30 of the voice from the engine load and the speed.
	void FUN_inline_SetLoad(float p_load, float p_speed)
	{
		if (m_voice) {
			if (p_load < 0.2f) {
				p_load = 0.2f;
			}
			float f = (p_speed / p_load - 100.0f) * g_unk0x531688;
			FUN_inline_EngineClamp(f, 0.0f, 0.5f);
			m_voice->VTable0x30(f);
		}
	}

	// Slot 0x2c of the voice from the gearing and the speed.
	void FUN_inline_SetRevs(float p_gear, float p_speed)
	{
		if (m_voice) {
			if (p_gear < 0.1f) {
				p_gear = 0.1f;
			}
			float f = (p_gear * p_speed - 1.0f) * g_unk0x531684;
			FUN_inline_EngineClamp(f, 0.0f, 1.0f);
			m_voice->VTable0x2c(f);
		}
	}

	int m_playing;             // 0x00 (0x1ec)
	cLegoEngineSound* m_voice; // 0x04 (0x1f0)
};

// FUNCTION: LEGORACERS2 0x445640
void cLegoCar::SetFeedback(float p_feedback)
{
	sLegoCarParams* params = m_unk0x1bc;
	float* tuning = &FUN_inline_At<float>(params, 0xe4);
	float acc = 0.0f;
	if (FUN_inline_At<int>(this, 0x1dc) == 0) {
		tuning = 0;
	}
	else {
		cLegoWheel** wheel = m_wheels;
		for (int i = 2; i != 0; i--, wheel++) {
			cLegoWheel* thisWheel = *wheel;
			if (thisWheel && FUN_inline_At<int>(thisWheel, 0x274) == 1) {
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
	if ((g_unk0x549bb8 & 3) == 0) {
		if (FUN_inline_At<float>(this, 0x2c4) > 0.0f) {
			float boost = FUN_inline_At<float>(this, 0x2c4);
			if (FUN_inline_At<cLegoEngineSound*>(params, 0x1f0) != 0 && boost >= 5.0f) {
				boost = (boost - 5.0f) * g_unk0x53168c;
				if (boost > 1.0f) {
					boost = 1.0f;
				}
				if (GetRandomWrapper()->m_float1.FUN_inline_Next01() > 0.5f) {
					boost = boost * -1.0f;
				}
				FUN_inline_At<cLegoEngineSound*>(params, 0x1f0)->VTable0x34(boost);
			}
			if (FUN_inline_At<int>(this, 0x2cc) != 0) {
				unsigned int last = FUN_inline_At<unsigned int>(this, 0x290);
				if (g_unk0x549bb8 - last > 3) {
					float size = FUN_inline_At<float>(this, 0x2c8);
					g_unk0x5544c8->StartCollSFX(FUN_inline_At<int>(this, 0x2cc), (Vector*) ((char*) this + 0x78), size);
					last = g_unk0x549bb8;
				}
				FUN_inline_At<unsigned int>(this, 0x290) = last;
				FUN_inline_At<int>(this, 0x2cc) = 0;
			}
		}
		FUN_inline_At<int>(this, 0x2c4) = 0;
		FUN_inline_At<int>(this, 0x2c8) = 0;
	}
	params = m_unk0x1bc;
	cLegoEngineSound* voice = FUN_inline_At<cLegoEngineSound*>(params, 0x1f0);
	if (voice) {
		float boost = FUN_inline_At<float>(params, 0x194);
		if (boost <= 0.0f) {
			voice->VTable0x54();
			FUN_inline_At<int>(params, 0x1ec) = 0;
		}
		else if (FUN_inline_At<int>(params, 0x1ec) == 0) {
			voice->VTable0x38(100.0f, 0.5f);
			FUN_inline_At<int>(params, 0x1ec) = 1;
		}
	}
	if ((g_unk0x549bb8 & 3) == 0) {
		FUN_inline_At<sLegoCarEngineVoice>(m_unk0x1bc, 0x1ec).FUN_inline_SetLoad(load, p_feedback);
	}
	if ((g_unk0x549bb8 & 3) == 0) {
		FUN_inline_At<sLegoCarEngineVoice>(m_unk0x1bc, 0x1ec).FUN_inline_SetRevs(revs, p_feedback);
	}
}

// Impact record handed to the other body's slot 3 (0x0c); 0x14 bytes.
struct sLegoCarImpact {
	float m_unk0x00;
	float m_unk0x04;
	float m_unk0x08;
	unsigned char m_colour[4]; // 0x0c
	short m_amount;            // 0x10
	struct {
		unsigned short m_bit0 : 1;
		unsigned short m_bit1 : 1;
		unsigned short m_unk2 : 14;
	} m_flags;                 // 0x12
};

// FUNCTION: LEGORACERS2 0x445990
void cLegoCar::CollisionEffectCallBack(int p_a)
{
	sLegoCarContact* contact = (sLegoCarContact*) p_a;
	cMobilePhysics* other = contact->m_b;
	if (other == cObject::m_unk0x54) {
		other = contact->m_a;
	}
	float impact = -contact->m_unk0x30.FUN_inline_Dot(contact->m_normal);
	FUN_inline_At<float>(this, 0x2c8) = impact + FUN_inline_At<float>(this, 0x2c8);
	if (other->VTable0x00(0) != 0) {
		float otherMass = *(float*) ((char*) other + 0x120);
		float myMass = m_unk0x120;
		impact = (otherMass / (myMass + otherMass)) * impact;
	}
	FUN_inline_At<float>(this, 0x2c4) = impact + FUN_inline_At<float>(this, 0x2c4);
	sLegoCarImpact rec;
	rec.m_unk0x00 = 1.0f;
	rec.m_unk0x04 = 0.0f;
	rec.m_unk0x08 = 0.0f;
	rec.m_colour[0] = 0;
	rec.m_colour[1] = 0;
	rec.m_colour[2] = 0;
	rec.m_colour[3] = 0;
	rec.m_amount = 0;
	// match-only: through a pointer the three flag updates stay a load / and / or / and / store chain on the
	// (uninitialised) word, as in the original (b76, minifig.cpp 0x451640).
	sLegoCarImpact* record = &rec;
	record->m_flags.m_bit0 = 0;
	record->m_flags.m_bit1 = 1;
	record->m_flags.m_unk2 = 0;
	((cMobileBodySurfaceView*) other)->VTable0x0c((int) &rec, (int) &m_pos, 0x3f800000);
	if (rec.m_amount > 0) {
		FUN_inline_At<int>(this, 0x2cc) = rec.m_amount;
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
			sUnk0x4c06d0* material = g_renderer->GetMaterial(*(short*) (entry + 4));
			if (material && !strcmp((char*) material + 0x4c, tracks)) {
				if (p_enable == 1) {
					g_unk0x5543f8.AddToTankTrackAnimator((int) p_model, this ? (cMobilePhysics*) this : 0, *(short*) (entry + 0x20));
				}
				else {
					g_unk0x5543f8.RemoveFromTankTrackAnimator((int) p_model);
				}
				return;
			}
		}
	}
}
