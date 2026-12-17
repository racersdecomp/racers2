#include "speedconv.h"
#include "gamestatics.h"
#include "icecrystal.h"
#include "collisiongrid.h"

#include "maths.h"
#include "random.h"
#include <math.h>
#include "bergai.h"
#include "descinit.h"
#include "objflags.h"
#include "eventnames.h"


// Unit 0x485a10 - 0x486a90. 0x485a10 / 0x485a20 is the 2 pi initialiser pair (maths.h); the jmp
// thunk + initialiser pairs 0x485a30 / 0x485a40, 0x485a50 / 0x485a60, 0x485a80 / 0x485a90 belong to
// the globals below, 0x485ab0 -> 0x485ac0 is an empty constructor and 0x485ad0 -> 0x485ae0 fills
// the static description at 0x5740a8 (compiler-generated, not annotated).

// GLOBAL: LEGORACERS2 0x53374c
const float cWeaponIcespikes::m_MaxHeight = 5.0f;

// GLOBAL: LEGORACERS2 0x533750
const float cWeaponIcespikes::m_FudgeVertical = 2.0f;

// GLOBAL: LEGORACERS2 0x533754
const float cWeaponIcespikes::m_ShardSizeRandom = 0.2f;

// GLOBAL: LEGORACERS2 0x533758
const float cWeaponIcespikes::m_ShardVelMax = 3.0f;

// GLOBAL: LEGORACERS2 0x53375c
const float cWeaponIcespikes::m_ShardMaxRot = 0.08f;

// GLOBAL: LEGORACERS2 0x533760
const float cWeaponIcespikes::m_ShardBaseRadius = 2.4f;

// GLOBAL: LEGORACERS2 0x53373c
const float cWeaponIcespikes::m_RiseTime = 0.5f;

// GLOBAL: LEGORACERS2 0x533740
const float cWeaponIcespikes::m_HoldTime = 5.0f;

// GLOBAL: LEGORACERS2 0x533744
const float cWeaponIcespikes::m_MeltTime = 2.0f;

// GLOBAL: LEGORACERS2 0x533748
const float cWeaponIcespikes::m_ShatterTime = 1.4f;

// Set to 1 once the shard directions have been computed (0x485d40).
// GLOBAL: LEGORACERS2 0x5740a0
int cWeaponIcespikes::m_PositionsSet;

// GLOBAL: LEGORACERS2 0x5741c0
sIceShardDirs cWeaponIcespikes::m_ShardPositions[16];

// Description of the crystal ("Weapon slizer" is the name copied from the slizer disk), 0xf0 bytes,
// filled by the compiler's initialiser 0x485ae0.
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x5740a8
sInitLegoWeapon DefaultLWIcespikesInit = sInitLegoWeapon(sInitGeneralMobile(sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0), 10.0f, MatDiag(0.1f, 0.1f, 0.1f)),
	sFileName("game data\\arctic\\objects\\models\\bergs_icicle.md2"), 0), "Weapon slizer");

// FUNCTION: LEGORACERS2 0x485c90
cWeaponIcespikes::cWeaponIcespikes(sInitLegoWeapon* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = tWeaponIceCrystal;
	cWeaponIcespikes::m_PositionsSet = 0;
}

// FUNCTION: LEGORACERS2 0x485d00
sIceShardHead::sIceShardHead(int p_a)
{
	m_unk0x00 = p_a;
	m_unk0x08 = 0;
}

// FUNCTION: LEGORACERS2 0x485d40
void cWeaponIcespikes::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		m_unk0x194 = gpRenderer->LoadTexture("game data\\arctic\\textures\\icecrystal.tga", 0, -1, 1, 1);

		// opaque white vertex colour (255 in every byte)
		int i255 = FloatToInt(255.0f);
		unsigned char col[4];
		col[3] = (unsigned char) i255;
		col[0] = (unsigned char) i255;
		col[1] = (unsigned char) i255;
		col[2] = (unsigned char) i255;
		unsigned int color = *(unsigned int*) col;
		cTextureUV uv0(0.0f, 1.0f);
		cTextureUV uv1(1.0f, 1.0f);
		cTextureUV uv2(1.0f, 0.0f);

		sIceShard* shard = m_unk0x198;
		for (int i = 16; i != 0; i--) {
			sIceVertex* v = shard->FUN_inline_Vertices();
			shard->m_unk0x00.m_unk0x04 = 2;
			v[0].m_uv = uv0;
			v[1].m_uv = uv1;
			v[2].m_uv = uv2;
			v[0].m_color = color;
			v[1].m_color = color;
			v[2].m_color = color;
			shard->m_unk0x00.m_unk0x0c = m_unk0x194;
			shard++;
		}

		if (cWeaponIcespikes::m_PositionsSet == 0) {
			cWeaponIcespikes::m_PositionsSet = 1;
			Vector up(0.0f, cWeaponIcespikes::m_MaxHeight, 0.0f);
			sIceShardDirs* dirs = cWeaponIcespikes::m_ShardPositions;
			Vector p1;
			Vector p2;
			p1.m_y = 0.0f;
			p2.m_y = 0.0f;
			float a = 0.0f;

			for (int i = 16; i != 0; i--) {
				dirs->m_centre = up;
				p1.m_x = cosf(a) * cWeaponIcespikes::m_ShardBaseRadius;
				float b = a;
				b += ((g_pi + g_pi) * 0.0625f);
				p2.m_x = cosf(b) * cWeaponIcespikes::m_ShardBaseRadius;
				p1.m_z = sinf(a) * cWeaponIcespikes::m_ShardBaseRadius;
				p2.m_z = sinf(b) * cWeaponIcespikes::m_ShardBaseRadius;
				dirs->m_outer1 = p1;
				dirs->m_outer2 = p2;
				dirs->m_inner = Vector(cosf(((g_pi + g_pi) * 0.0625f) * 0.5f + a) * (cWeaponIcespikes::m_ShardBaseRadius * 0.5f), cWeaponIcespikes::m_MaxHeight * 0.5f, sinf(((g_pi + g_pi) * 0.0625f) * 0.5f + a) * (cWeaponIcespikes::m_ShardBaseRadius * 0.5f));
				a = b;
				dirs++;
			}
		}
	}

	cWeapon::InitialiseObject();

	GetControl().SetRenderSleep(1);

	GetControl().SetUpdateSleep(1);

	GetControl().SetPhysicsSleep(1);
}

// FUNCTION: LEGORACERS2 0x485f90 FOLDED
void cWeaponIcespikes::ShutDownObject()
{
	cWeapon::ShutDownObject();
	gpRenderer->UnloadTexture(m_unk0x194, 1);
}

// FUNCTION: LEGORACERS2 0x485fb0
void cWeaponIcespikes::UseWeapon()
{
	m_state = tWeaponStateReleased;

	if (!DropASpike()) {
		DeactivateWeapon();
		return;
	}

	m_unk0x188 = tIceSpikeStateStart;

	GetControl().SetUpdateSleep(0);

	GetControl().SetRenderSleep(0);

	GetControl().SetPhysicsSleep(0);

	m_physicsGroup = m_unk0x190->m_physicsGroup;
	WakeWeaponCollision();
}

// FUNCTION: LEGORACERS2 0x486030
void cWeaponIcespikes::DeactivateWeapon()
{
	cWeapon::DeactivateWeapon();

	GetControl().SetUpdateSleep(1);

	GetControl().SetRenderSleep(1);

	GetControl().SetPhysicsSleep(1);
}

// FUNCTION: LEGORACERS2 0x486080
int cWeaponIcespikes::UpdateObject(float p_time)
{
	int result = cWeapon::UpdateObject(p_time);

	if (m_state >= tWeaponStateReleased) {
		m_unk0x9e8 = m_unk0x9dc;
		m_unk0x9e8.m_y = m_unk0x9d8 + m_unk0x9e8.m_y;

		int state = m_unk0x188;
		switch (state) {
		case tIceSpikeStateRising: {
			float time = p_time + m_unk0x18c;
			m_unk0x18c = time;
			float rise = time * (1.0f / cWeaponIcespikes::m_RiseTime);
			m_unk0x9d8 = rise * cWeaponIcespikes::m_MaxHeight;

			if (time > cWeaponIcespikes::m_RiseTime) {
				m_unk0x18c = 0.0f;
				m_unk0x188 = tIceSpikeStateHolding;
				m_unk0x9d8 = cWeaponIcespikes::m_MaxHeight;
			}

			m_unk0x9dc.m_x = cRandom::GetRandomWrapper()->FUN_inline_RandSigned(0.1f, 0.05f) + m_unk0x9dc.m_x;
			m_unk0x9dc.m_z = cRandom::GetRandomWrapper()->FUN_inline_RandSigned(0.1f, 0.05f) + m_unk0x9dc.m_z;
			break;
		}
		case tIceSpikeStateHolding: {
			float time = p_time + m_unk0x18c;
			m_unk0x18c = time;

			if (time > cWeaponIcespikes::m_HoldTime) {
				m_unk0x18c = 0.0f;
				m_unk0x188 = tIceSpikeStateMelting;
			}
			break;
		}
		case tIceSpikeStateMelting: {
			float time = p_time + m_unk0x18c;
			m_unk0x18c = time;
			float invMelt = 1.0f / cWeaponIcespikes::m_MeltTime;
			float frac = invMelt * time;
			m_unk0x9d8 = (1.0f - frac) * cWeaponIcespikes::m_MaxHeight;

			if (time > cWeaponIcespikes::m_MeltTime) {
				DeactivateWeapon();
			}
			break;
		}
		case tIceSpikeStateShattered: {
			float time = p_time + m_unk0x18c;
			m_unk0x18c = time;
			float offset = (1.0f - (2.0f / cWeaponIcespikes::m_MeltTime) * time) * cWeaponIcespikes::m_MaxHeight;
			m_unk0x9d8 = offset;

			if (offset < 0.0f) {
				m_unk0x9d8 = 0.0f;
			}

			if (time > cWeaponIcespikes::m_ShatterTime) {
				DeactivateWeapon();
			}

			float fade = 2.0f - (2.0f / cWeaponIcespikes::m_MeltTime) * m_unk0x18c;
			if (fade > 1.0f) {
				fade = 1.0f;
			}

			int fadeInt = FloatToInt(fade * 255.0f);
			unsigned char col[4];
			col[3] = (unsigned char) fadeInt;
			col[0] = (unsigned char) fadeInt;
			col[1] = (unsigned char) fadeInt;
			col[2] = (unsigned char) fadeInt;
			m_unk0x9f4 = *(int*) col;

			sIceShard* shard = m_unk0x198;
			Vector* vel = &m_vel;
			for (int i = 16; i != 0; i--) {
				sIceVertex* vertices = shard->FUN_inline_Vertices();
				*vel = shard->m_unk0x70;
				*vel *= p_time;

				float cosA = shard->m_unk0x80;
				float sinA = shard->m_unk0x7c;
				Vector pivot = shard->m_unk0x58;

				for (int j = 0; j < 3; j++) {
					Vector relative = vertices[j].m_pos;
					relative -= shard->m_unk0x58;
					float y = relative.m_y;
					relative.m_y = y * cosA - relative.m_z * sinA;
					relative.m_z = relative.m_z * cosA + y * sinA;
					relative += pivot;
					relative += *vel;
					vertices[j].m_pos = relative;
				}

				shard->m_unk0x58 += *vel;
				float fall = cMobilePhysics::AccelDueToGravity * p_time;
				shard->m_unk0x70.m_y = fall + shard->m_unk0x70.m_y;
				int colour = m_unk0x9f4;
				vertices[0].m_color = colour;
				vertices[1].m_color = colour;
				vertices[2].m_color = colour;
				shard++;
			}
			break;
		}
		default:
			m_unk0x18c = 0.0f;
			m_unk0x188 = tIceSpikeStateRising;
			break;
		}

		SetPos(m_unk0x9e8);
		result = 1;
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4864c0
void cWeaponIcespikes::Render()
{
	if (m_state == tWeaponStateReleased && m_unk0x188 > tIceSpikeStateStart) {
		if (m_unk0x188 >= tIceSpikeStateShattered) {
			sIceShard* shard = m_unk0x198;

			for (int i = 16; i != 0; i--) {
				cRenderer* renderer = gpRenderer;
				renderer->m_caches[0]->Add(tPolygon, 0, shard, 100);
				shard++;
			}
		} else {
			cObject::Render();
		}
	}
}

// A vector with a destructor, as the function-local statics of DropASpike have.
struct sIceStaticVec : public Vector {
	sIceStaticVec(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
	~sIceStaticVec() {}
};

// FUNCTION: LEGORACERS2 0x486510
int cWeaponIcespikes::DropASpike()
{
	cLegoRacer* owner = m_unk0x190;

	if (owner->m_racerType != tRacerTypeArcticBoss) {
		return 0;
	}

	Vector position = *owner->GetPosition();
	Vector spikePos = *((cLegoBergRacer*) owner)->GetLastGroundContact();
	Vector direction = *((cLegoBergRacer*) owner)->GetSurfaceNormal();
	Vector delta = position;
	delta -= spikePos;

	if (delta.m_x * delta.m_x + delta.m_y * delta.m_y + delta.m_z * delta.m_z > 64.0f) {
		return 0;
	}

	m_unk0x9dc = spikePos;
	m_unk0x9dc.m_y = m_unk0x9dc.m_y - (cWeaponIcespikes::m_MaxHeight + cWeaponIcespikes::m_FudgeVertical);
	m_unk0x9d8 = 0.0f;
	SetPos(m_unk0x9dc);

	static const sIceStaticVec Empty(0.0f, 0.0f, 0.0f);
	static const sIceStaticVec ForwardDir(0.0f, 0.0f, 1.0f);

	Quaternion rot;
	rot.CreateLineOfSightOri(ForwardDir, Empty, direction, 0);
	SetRot(rot);
	return 1;
}

// FUNCTION: LEGORACERS2 0x486700
void cWeaponIcespikes::ShatterSpike()
{
	m_unk0x188 = tIceSpikeStateShattered;
	m_unk0x18c = 0.0f;
	SleepWeaponCollision();

	sIceShard* shard = m_unk0x198;
	sIceShardDirs* dirs = cWeaponIcespikes::m_ShardPositions;

	for (int i = 0; i < 16; i++) {
		shard->m_unk0x58 = dirs->m_centre;
		shard->m_unk0x58 += m_unk0x9e8;

		for (int j = 0; j < 3; j++) {
			Vector local;
			switch (j) {
			default:
				local = dirs->m_centre;
				break;
			case 2:
				local = dirs->m_outer2;
				break;
			case 1:
				local = dirs->m_outer1;
				break;
			}

			local.m_x = FUN_inline_SignedRandFloatCall(cWeaponIcespikes::m_ShardSizeRandom) + local.m_x;
			local.m_y = FUN_inline_SignedRandFloatCall(cWeaponIcespikes::m_ShardSizeRandom) + local.m_y;
			local.m_z = FUN_inline_SignedRandFloatCall(cWeaponIcespikes::m_ShardSizeRandom) + local.m_z;
			local += m_unk0x9e8;
			shard->FUN_inline_Vertices()[j].m_pos = local;
		}

		shard->m_unk0x70.m_x = FUN_inline_SignedRandFloat(cWeaponIcespikes::m_ShardVelMax);
		shard->m_unk0x70.m_y = FUN_inline_SignedRandFloat(cWeaponIcespikes::m_ShardVelMax + cWeaponIcespikes::m_ShardVelMax);
		shard->m_unk0x70.m_z = FUN_inline_SignedRandFloat(cWeaponIcespikes::m_ShardVelMax);
		float spin = FUN_inline_SignedRandFloat(cWeaponIcespikes::m_ShardMaxRot);
		shard->m_unk0x7c = sinf(spin);
		shard->m_unk0x80 = cosf(spin);

		shard++;
		dirs++;
	}
}

// FUNCTION: LEGORACERS2 0x486a20
int cWeaponIcespikes::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	cObject* other = p_contact->m_objects[0]->m_owner;

	if (this == other) {
		other = p_contact->m_objects[1]->m_owner;
	}

	if (!other->m_pPhysicsObject->IsMobile(0)) {
		return 1;
	}

	other->ProcessMessage(g_hitAnIceSpike, this);
	ShatterSpike();
	return 0;
}

// FUNCTION: LEGORACERS2 0x486a70 FOLDED
int cWeaponIcespikes::UpdatePhysics()
{
	return 1;
}

// Same code as cWeaponOilslick::VTable0x58 (0x488b00), which the original's vtable shares.
// FUNCTION: LEGORACERS2 0x488b00 FOLDED
void cWeaponIcespikes::ActivateWeapon(cLegoRacer* p_a)
{
	cLegoWeapon::ActivateWeapon(p_a);
	m_state = tWeaponStateReady;
}

// FUNCTION: LEGORACERS2 0x473140 FOLDED
int cWeaponIcespikes::PreparePhysics()
{
	return 0;
}
