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

// Set once the shard start shapes have been computed.
// GLOBAL: LEGORACERS2 0x5740a0
int cWeaponIcespikes::m_PositionsSet;

// GLOBAL: LEGORACERS2 0x5741c0
sIceShardDirs cWeaponIcespikes::m_ShardPositions[16];

// Description of the spike weapon; its name string "Weapon slizer" is the slizer disk's.
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x5740a8
sInitLegoWeapon DefaultLWIcespikesInit = sInitLegoWeapon(sInitGeneralMobile(sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0), 10.0f, MatDiag(0.1f, 0.1f, 0.1f)),
	sFileName("game data\\arctic\\objects\\models\\bergs_icicle.md2"), 0), "Weapon slizer");

// FUNCTION: LEGORACERS2 0x485c90
cWeaponIcespikes::cWeaponIcespikes(sInitLegoWeapon* p_desc) : cWeapon(p_desc)
{
	m_Kind = tWeaponIceCrystal;
	cWeaponIcespikes::m_PositionsSet = 0;
}

// FUNCTION: LEGORACERS2 0x485d00
sIceShardHead::sIceShardHead(int p_type)
{
	m_Type = p_type;
	m_Flags = 0;
}

// FUNCTION: LEGORACERS2 0x485d40
void cWeaponIcespikes::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		m_TextureHandle = gpRenderer->LoadTexture("game data\\arctic\\textures\\icecrystal.tga", tMapTypeBase, -1, 1, 1);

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

		sIceShard* shard = m_Shards;
		for (int i = 16; i != 0; i--) {
			sIceVertex* v = shard->FUN_inline_Vertices();
			shard->m_Head.m_Blend = 2;
			v[0].m_Uv = uv0;
			v[1].m_Uv = uv1;
			v[2].m_Uv = uv2;
			v[0].m_Color = color;
			v[1].m_Color = color;
			v[2].m_Color = color;
			shard->m_Head.m_Texture = m_TextureHandle;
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
				dirs->m_Centre = up;
				p1.m_x = cosf(a) * cWeaponIcespikes::m_ShardBaseRadius;
				float b = a;
				b += ((g_pi + g_pi) * 0.0625f);
				p2.m_x = cosf(b) * cWeaponIcespikes::m_ShardBaseRadius;
				p1.m_z = sinf(a) * cWeaponIcespikes::m_ShardBaseRadius;
				p2.m_z = sinf(b) * cWeaponIcespikes::m_ShardBaseRadius;
				dirs->m_Outer1 = p1;
				dirs->m_Outer2 = p2;
				dirs->m_Inner = Vector(cosf(((g_pi + g_pi) * 0.0625f) * 0.5f + a) * (cWeaponIcespikes::m_ShardBaseRadius * 0.5f), cWeaponIcespikes::m_MaxHeight * 0.5f, sinf(((g_pi + g_pi) * 0.0625f) * 0.5f + a) * (cWeaponIcespikes::m_ShardBaseRadius * 0.5f));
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
	gpRenderer->UnloadTexture(m_TextureHandle, 1);
}

// FUNCTION: LEGORACERS2 0x485fb0
void cWeaponIcespikes::UseWeapon()
{
	m_State = tWeaponStateReleased;

	if (!DropASpike()) {
		DeactivateWeapon();
		return;
	}

	m_SubState = tIceSpikeStateStart;

	GetControl().SetUpdateSleep(0);

	GetControl().SetRenderSleep(0);

	GetControl().SetPhysicsSleep(0);

	PhysicsGroup = m_pOwnerRacer->m_PhysicsGroup;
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

	if (m_State >= tWeaponStateReleased) {
		m_SpikePosition = m_BasePosition;
		m_SpikePosition.m_y = m_HeightOffset + m_SpikePosition.m_y;

		int state = m_SubState;
		switch (state) {
		case tIceSpikeStateRising: {
			float time = p_time + m_Timer;
			m_Timer = time;
			float rise = time * (1.0f / cWeaponIcespikes::m_RiseTime);
			m_HeightOffset = rise * cWeaponIcespikes::m_MaxHeight;

			if (time > cWeaponIcespikes::m_RiseTime) {
				m_Timer = 0.0f;
				m_SubState = tIceSpikeStateHolding;
				m_HeightOffset = cWeaponIcespikes::m_MaxHeight;
			}

			m_BasePosition.m_x = cRandom::GetRandomWrapper()->FUN_inline_RandSigned(0.1f, 0.05f) + m_BasePosition.m_x;
			m_BasePosition.m_z = cRandom::GetRandomWrapper()->FUN_inline_RandSigned(0.1f, 0.05f) + m_BasePosition.m_z;
			break;
		}
		case tIceSpikeStateHolding: {
			float time = p_time + m_Timer;
			m_Timer = time;

			if (time > cWeaponIcespikes::m_HoldTime) {
				m_Timer = 0.0f;
				m_SubState = tIceSpikeStateMelting;
			}
			break;
		}
		case tIceSpikeStateMelting: {
			float time = p_time + m_Timer;
			m_Timer = time;
			float invMelt = 1.0f / cWeaponIcespikes::m_MeltTime;
			float frac = invMelt * time;
			m_HeightOffset = (1.0f - frac) * cWeaponIcespikes::m_MaxHeight;

			if (time > cWeaponIcespikes::m_MeltTime) {
				DeactivateWeapon();
			}
			break;
		}
		case tIceSpikeStateShattered: {
			float time = p_time + m_Timer;
			m_Timer = time;
			float offset = (1.0f - (2.0f / cWeaponIcespikes::m_MeltTime) * time) * cWeaponIcespikes::m_MaxHeight;
			m_HeightOffset = offset;

			if (offset < 0.0f) {
				m_HeightOffset = 0.0f;
			}

			if (time > cWeaponIcespikes::m_ShatterTime) {
				DeactivateWeapon();
			}

			float fade = 2.0f - (2.0f / cWeaponIcespikes::m_MeltTime) * m_Timer;
			if (fade > 1.0f) {
				fade = 1.0f;
			}

			int fadeInt = FloatToInt(fade * 255.0f);
			unsigned char col[4];
			col[3] = (unsigned char) fadeInt;
			col[0] = (unsigned char) fadeInt;
			col[1] = (unsigned char) fadeInt;
			col[2] = (unsigned char) fadeInt;
			m_ShardColour = *(int*) col;

			sIceShard* shard = m_Shards;
			Vector* vel = &Vel;
			for (int i = 16; i != 0; i--) {
				sIceVertex* vertices = shard->FUN_inline_Vertices();
				*vel = shard->m_Velocity;
				*vel *= p_time;

				float cosA = shard->m_SpinCos;
				float sinA = shard->m_SpinSin;
				Vector pivot = shard->m_Centre;

				for (int j = 0; j < 3; j++) {
					Vector relative = vertices[j].m_Pos;
					relative -= shard->m_Centre;
					float y = relative.m_y;
					relative.m_y = y * cosA - relative.m_z * sinA;
					relative.m_z = relative.m_z * cosA + y * sinA;
					relative += pivot;
					relative += *vel;
					vertices[j].m_Pos = relative;
				}

				shard->m_Centre += *vel;
				float fall = cMobilePhysics::AccelDueToGravity * p_time;
				shard->m_Velocity.m_y = fall + shard->m_Velocity.m_y;
				int colour = m_ShardColour;
				vertices[0].m_Color = colour;
				vertices[1].m_Color = colour;
				vertices[2].m_Color = colour;
				shard++;
			}
			break;
		}
		default:
			m_Timer = 0.0f;
			m_SubState = tIceSpikeStateRising;
			break;
		}

		SetPos(m_SpikePosition);
		result = 1;
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4864c0
void cWeaponIcespikes::Render()
{
	if (m_State == tWeaponStateReleased && m_SubState > tIceSpikeStateStart) {
		if (m_SubState >= tIceSpikeStateShattered) {
			sIceShard* shard = m_Shards;

			for (int i = 16; i != 0; i--) {
				cRenderer* renderer = gpRenderer;
				renderer->Caches[0]->Add(tPolygon, 0, shard, 100);
				shard++;
			}
		} else {
			cObject::Render();
		}
	}
}

// match-only (B12, son322): wrapper type for the two function-local statics of DropASpike. MEASURED: with plain
// `static [const] Vector` (copy-init, const and non-const tried) the function stays 100% but the .bss placement of the
// two statics moves and datacheck fails (orig: Empty is +8 after ForwardDir.z; ours +0x10, 8 extra bytes of other
// statics between them). The wrapper type name is part of the local-static .bss key (fab11 5.9). The empty destructor is
// not needed for the atexit stub (VC6 registers one for any local static with a constructor). Real form not identified:
// needs the original cross-unit .bss key order (globalorder.py) to find the true type name.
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
	cLegoRacer* owner = m_pOwnerRacer;

	if (owner->m_RacerType != tRacerTypeArcticBoss) {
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

	m_BasePosition = spikePos;
	m_BasePosition.m_y = m_BasePosition.m_y - (cWeaponIcespikes::m_MaxHeight + cWeaponIcespikes::m_FudgeVertical);
	m_HeightOffset = 0.0f;
	SetPos(m_BasePosition);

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
	m_SubState = tIceSpikeStateShattered;
	m_Timer = 0.0f;
	SleepWeaponCollision();

	sIceShard* shard = m_Shards;
	sIceShardDirs* dirs = cWeaponIcespikes::m_ShardPositions;

	for (int i = 0; i < 16; i++) {
		shard->m_Centre = dirs->m_Centre;
		shard->m_Centre += m_SpikePosition;

		for (int j = 0; j < 3; j++) {
			Vector local;
			switch (j) {
			default:
				local = dirs->m_Centre;
				break;
			case 2:
				local = dirs->m_Outer2;
				break;
			case 1:
				local = dirs->m_Outer1;
				break;
			}

			local.m_x = FUN_inline_SignedRandFloatCall(cWeaponIcespikes::m_ShardSizeRandom) + local.m_x;
			local.m_y = FUN_inline_SignedRandFloatCall(cWeaponIcespikes::m_ShardSizeRandom) + local.m_y;
			local.m_z = FUN_inline_SignedRandFloatCall(cWeaponIcespikes::m_ShardSizeRandom) + local.m_z;
			local += m_SpikePosition;
			shard->FUN_inline_Vertices()[j].m_Pos = local;
		}

		shard->m_Velocity.m_x = FUN_inline_SignedRandFloat(cWeaponIcespikes::m_ShardVelMax);
		shard->m_Velocity.m_y = FUN_inline_SignedRandFloat(cWeaponIcespikes::m_ShardVelMax + cWeaponIcespikes::m_ShardVelMax);
		shard->m_Velocity.m_z = FUN_inline_SignedRandFloat(cWeaponIcespikes::m_ShardVelMax);
		float spin = FUN_inline_SignedRandFloat(cWeaponIcespikes::m_ShardMaxRot);
		shard->m_SpinSin = sinf(spin);
		shard->m_SpinCos = cosf(spin);

		shard++;
		dirs++;
	}
}

// FUNCTION: LEGORACERS2 0x486a20
int cWeaponIcespikes::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	cObject* other = p_contact->m_Objects[0]->pOwner;

	if (this == other) {
		other = p_contact->m_Objects[1]->pOwner;
	}

	if (!other->pPhysicsObject->IsMobile(0)) {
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

// Identical to cWeaponOilslick::ActivateWeapon; the vtables share one copy.
// FUNCTION: LEGORACERS2 0x488b00 FOLDED
void cWeaponIcespikes::ActivateWeapon(cLegoRacer* p_a)
{
	cLegoWeapon::ActivateWeapon(p_a);
	m_State = tWeaponStateReady;
}

// FUNCTION: LEGORACERS2 0x473140 FOLDED
int cWeaponIcespikes::PreparePhysics()
{
	return 0;
}
