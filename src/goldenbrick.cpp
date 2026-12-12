#include "speedconv.h"
#include "racestart.h"
#include "maths.h"
#include "mathmacros.h"
#include "generalmobile.h"

#include "eventnames.h"
#include "goldenbrick.h"
#include "memmanager.h"
#include "random.h"

#include <math.h>
#include <string.h>

// ci-ui merge: views of other units forward inline to the real classes.
#include "gameprogress.h"

extern char g_unk0x553888[];

// Static initialisers of this unit (in this order): 0x43b370/0x43b380 (DOUBLE_PI, 0x56cbfc, from
// maths.h), 0x43b390/0x43b3a0, 0x43b3c0/0x43b3d0, 0x43b3f0/0x43b400, 0x43b420/0x43b430 and
// 0x43b450/0x43b460 (the float globals below), 0x43b480/0x43b490 (the factory).

// GLOBAL: LEGORACERS2 0x530ebc
const float c_unk0x530ebc = 0.2f;
// GLOBAL: LEGORACERS2 0x530ec0
const int cGoldenBrick::m_NumShards = 6;
// GLOBAL: LEGORACERS2 0x530ec4
const float cGoldenBrick::m_ShardRotSpeed = 40.0f;
// GLOBAL: LEGORACERS2 0x530ec8
const float cGoldenBrick::m_ShardRadius = 1.3f;
// GLOBAL: LEGORACERS2 0x530ecc
const float cGoldenBrick::m_ShardOffsetY = 1.5f;
// GLOBAL: LEGORACERS2 0x530ed0
const float cGoldenBrick::m_ShardBounceSize = 0.2f;
// GLOBAL: LEGORACERS2 0x530ed4
const float cGoldenBrick::m_ShardBounceDeltaAng = 4.0f;
// GLOBAL: LEGORACERS2 0x530ed8
const float cGoldenBrick::m_ShardTiltAngle = 1.0f / 12.0f;

// Fade speed of the brick (per second).
// GLOBAL: LEGORACERS2 0x56cbf8
const float g_unk0x56cbf8 = 1.0f / c_unk0x530ebc;
// Angle between the tilt of consecutive shards.
// GLOBAL: LEGORACERS2 0x56cc00
const float g_unk0x56cc00 = (g_pi * 2.0f) * cGoldenBrick::m_ShardTiltAngle;
// Speed of the bobbing of the shards (radians per second).
// GLOBAL: LEGORACERS2 0x56cbf0
const float g_unk0x56cbf0 = g_pi * 2.0f * 2.0;

// GLOBAL: LEGORACERS2 0x56cbd0
cRegisterGoldenBrick g_goldenBrickFactory = cRegisterGoldenBrick("cGoldenBrick");

// GLOBAL: LEGORACERS2 0x541e68
cObjectFactory* g_unk0x541e68 = &g_goldenBrickFactory;

// 0x43b860 (cTextureBlend::cTextureBlend) and 0x43b880 (the tail of cRenderObject's constructor) are out-of-line
// copies of inline constructors, shared with 18 other units; 0x43b8a0 is cRenderObject's scalar deleting
// destructor. They come out of the cRenderObject constructor expanded in InitialiseObject below.

// FUNCTION: LEGORACERS2 0x43b4e0
cGoldenBrick::cGoldenBrick(sObjectDesc* p_desc)
	: cGeneralStatic(9, p_desc), m_state(0), m_fade(0.0f), m_inst(0), m_angle(0.0f), m_counter(0)
{
	for (int i = 0; i < 2; i++) {
		m_shards[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43b540
int cGoldenBrick::GetObjectSize()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x43b550
void cGoldenBrick::InitialiseObject()
{
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		if (((cStoryManager*) g_unk0x554484)->RegisterGoldenBrick(this)) {
			FUN_0043c140(1);

			m_inst = new cRenderObject(this, g_unk0x553888);

			char name[] = "game data\\common\\models\\Pickups\\gbshard_01.MD2";
			for (int i = 0; i < 2; i++) {
				name[40] = (char) ((i + 1) / 10) + '0';
				name[41] = (char) ((i + 1) % 10) + '0';
				m_shards[i] = cModel::FUN_004a7d40(name, 0, 0, 0);
			}

			m_rot = Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f);
			m_counter = 0;
			CalculateRotationQuat(m_spin, Vector(0.0f, 1.0f, 0.0f), (g_pi + g_pi) * (1.0f / m_NumShards));
			CalculateRotationQuat(m_step, Vector(0.0f, -1.0f, 0.0f), (((cGoldenBrick::m_ShardRotSpeed * g_pi) + (cGoldenBrick::m_ShardRotSpeed * g_pi)) * (1.0f / 60.0f)) * cAtomPhysics::PhysicsDeltaTime);
			CalculateRotationQuat(m_tilt, Vector(1.0f, 0.0f, 0.0f), g_unk0x56cc00);
		}
		else {
			SwitchVisOnOff(0);
		}

		m_spawnTimer = 0.0f;
		m_spawnInterval = 20.0f;
		m_head = 0;
		m_count = 0x55;
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		m_nodes = (cParticle**) mm->GetMemory(m_count * 4, "Golden brick dust particles");
		int j;
		for (j = 0; j < m_count; j++) {
			m_nodes[j] = 0;
		}

		m_texture = cRenderer::Instance()->LoadTexture("game data\\arctic\\textures\\snowflakes\\snowflake2.tga", 0, -1, 1, 1);
	}

	cGeneralStatic::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x43b8c0
void cGoldenBrick::ShutDownObject()
{
	((cGeneralMobile*) this)->cGeneralMobile::ShutDownObject(); // the original shares 0x4bcef0 with cGeneralMobile
	cRenderer::Instance()->UnloadTexture(m_texture, 1);

	int i;
	for (i = 0; i < m_count; i++) {
		gParticleManager.FreeParticle(m_nodes[i]);
		m_nodes[i] = 0;
	}
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_nodes);

	for (i = 1; i >= 0; i--) {
		if (m_shards[i]) {
			ModelTracker.DeleteModel(m_shards[i]);
			m_shards[i] = 0;
		}
	}

	if (m_inst) {
		delete m_inst;
		m_inst = 0;
	}

	if (g_unk0x554484) {
		((cStoryManager*) g_unk0x554484)->UnregisterGoldenBrick(this);
	}
}

// A value in [0, p_max) from the cosmetic float stream (PS2 cRandqfloat::GetScaledRand(float));
// file-local while random.h keeps its member version.
static inline float FUN_inline_RandScaled(float p_max, cRandom* p_rnd)
{
	return p_rnd->m_float1.FUN_inline_Next01() * p_max;
}

// FUNCTION: LEGORACERS2 0x43b980
int cGoldenBrick::UpdateObject(float p_time)
{
	if (m_state) {
		m_rot.FUN_004a5500(m_step);
		m_counter++;
		if (m_counter >= 0x2000) {
			m_rot.Normalise();
			m_counter = 0;
		}

		m_angle = g_unk0x56cbf0 * p_time + m_angle;
		if (m_angle > g_pi * 2.0f) {
			m_angle -= g_pi * 2.0f;
		}

		m_spawnTimer = cAtomPhysics::PhysicsDeltaMS + m_spawnTimer;
		while (m_spawnTimer > m_spawnInterval) {
			m_spawnTimer -= m_spawnInterval;
			cParticle** slot = &m_nodes[m_head];
			m_head++;
			if (m_head == m_count) {
				m_head = 0;
			}

			if (!*slot) {
				*slot = gParticleManager.GetParticle();
			}

			cParticle* node = *slot;
			if (node) {
				// the original computes 2 pi before the Rand call and keeps it in a stack float (X6)
				cRandom* random = cRandom::GetRandomWrapper();
				float twoPi = g_pi * 2.0f;
				float phi = (random->m_float1.rand() * twoPi); // match-only: one paren layer = T+1, flips the RNG imul operand order
				float theta = FUN_inline_RandScaled(TWO_PI, cRandom::GetRandomWrapper());
				float sinTheta = (float) ((sin(theta))); // match-only DOUBLE-PAREN: likely FSIN(x)

				Vector offset;
				offset.m_x = ((float) sin(phi) * sinTheta) * 1.5f; // match-only DOUBLE-PAREN: likely FSIN(x)
				offset.m_y = (float) cos(theta) * -1.5f;
				offset.m_z = (float) cos(phi) * sinTheta * 1.5f;

				offset += *GetPos();

				node->m_xSize = 0.25f;
				node->m_ySize = 0.25f;
				node->GetPosition() = offset;
				node->m_maxSize = 0.5f;
				node->m_colourStore = cBGRA(0xffffff00);
				node->m_transparency = 4;
				node->m_texture = cTextureRect(m_texture, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
				node->m_userInts[0] = 0x800000;
				int life = FloatToInt(cAtomPhysics::Physics30FPSRatio * 50.0f);
				node->m_userInts[1] = node->m_userInts[0] / life;
			}
		}

		cParticle** p = m_nodes;
		for (int i = 0; i < m_count; i++, p++) {
			cParticle* node = *p;
			if (node) {
				node->m_userInts[0] -= node->m_userInts[1];
			}
		}

		switch (m_state) { // LS9: sub/dec chain, case 3 body laid out first
		case 3:
			m_fade = g_unk0x56cbf8 * p_time + m_fade;
			if (m_fade > 1.0f) {
				m_state = 0;
				m_fade = 1.0f;
				SwitchVisOnOff(0);
				return 0;
			}
			break;
		case 2:
			m_fade -= g_unk0x56cbf8 * p_time;
			if (m_fade < 0.0f) {
				m_state = 1;
				m_fade = 0.0f;
			}
			break;
		}
	}

	return 0;
}

// Random number in [0, 1) from a cRandomFloat. In the original this is an out-of-line member
// (ecx = the generator) that is only called from FUN_0043b980's first use.
// FUNCTION: LEGORACERS2 0x43bcb0
float cRandomFloat::rand()
{
	return FUN_inline_Next() - 1.0f;
}

// FUNCTION: LEGORACERS2 0x43bce0
void cGoldenBrick::Render()
{
	if (m_state && m_pRenderObject) {
		if (IsVisible()) {
			if (m_fade > 0.0f) {
				FUN_inline_SetFade(m_pRenderObject, m_fade);
			}

			m_pRenderObject->Render();

			Vector base = *GetPos();
			base.m_y = cGoldenBrick::m_ShardOffsetY + base.m_y;
			Vector offset(0.0f, 0.0f, cGoldenBrick::m_ShardRadius);

			Matrix matrix;
			matrix.FUN_004a4d30(m_rot);
			offset.FUN_004a4e00(matrix);

			Quaternion q = m_rot;
			float angle = m_angle;

			int i = 0;
			do {
				Vector shardPos = base;
				shardPos += offset;
				shardPos.m_y = sinf(angle) * cGoldenBrick::m_ShardBounceSize + shardPos.m_y;

				Quaternion shardRot = q;
				shardRot.FUN_004a5500(m_tilt);
				RenderShard(shardPos, shardRot, m_shards[i & 1]);

				if (i == 5) {
					break;
				}

				matrix.FUN_004a4d30(m_spin);
				offset.FUN_004a4e00(matrix);
				q.FUN_004a5500(m_spin);
				angle = cGoldenBrick::m_ShardBounceDeltaAng + angle;
				i++;
			} while (i < m_NumShards);

			int group = gpRenderer->GetZOrder(GetPos());
			cRenderer::Instance()->m_caches[0]->Add(5, 0, this, group);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43bee0
void cGoldenBrick::RenderDirectly(void* p_a)
{
	cRenderer::Instance()->SetRenderPipeline(5);

	cParticle** p = m_nodes;
	int i = 0;
	for (; i < m_count; i++, p++) {
		if (*p) {
			gpRenderer->SetupParticleRendering((*p)->m_texture.m_page, (*p)->m_transparency, (*p)->FUN_inline_GetXSize(), (*p)->FUN_inline_GetMaxSize());
			break;
		}
	}

	for (; i < m_count; i++, p++) {
		if (*p) {
			int age = (*p)->m_userInts[0];
			if (age > 0) {
				cBGRA color = (*p)->GetColourStore();
				int index = (age >> 16) & 0xff;
				unsigned int alpha = FUN_inline_ClampByte(FloatToInt(SineLookup(index) * 255.0f));
				color.FUN_inline_Scale(alpha);
				(*p)->m_colour = color;
				cRenderer::Instance()->RenderParticle(**p);
			}
		}
	}

	cRenderer::Instance()->SetRenderPipeline(6);
}

// FUNCTION: LEGORACERS2 0x43c060
void cGoldenBrick::RenderShard(const Vector& p_pos, const Quaternion& p_rot, cModel* p_model)
{
	cRenderObject* saved = m_pRenderObject;
	m_pRenderObject = m_inst;
	m_pRenderObject->SetPosition(p_pos);
	m_pRenderObject->SetOrientation(p_rot);
	m_pRenderObject->m_pModel = p_model;

	if (IsVisible() == 1) {
		float dist = m_pRenderObject->m_dist;
		m_pRenderObject->m_projectedRadius = gpRenderer->FUN_inline_Size(dist, p_model->m_radius);
		m_pRenderObject->m_lights.m_lightMask = -1;
		p_model->RenderDirectly(*m_pRenderObject);
	}

	m_pRenderObject->m_pModel = 0;
	m_pRenderObject = saved;
}

// FUNCTION: LEGORACERS2 0x43c100
int cGoldenBrick::PreventCollisionImpulse(sContact* p_contact)
{
	if (m_state == 1) {
		cObject* other = p_contact->m_shapeA->m_owner;
		if (this == other) {
			other = p_contact->m_shapeB->m_owner;
		}

		other->ProcessMessage(&g_hitAGoldenBrick, this);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x43c140
void cGoldenBrick::FUN_0043c140(int p_collected)
{
	if (p_collected != 0) {
		SwitchVisOnOff(1);
		m_state = 2;
		m_fade = 1.0f;
	}
	else {
		m_state = 3;
		m_fade = 0.0f;
	}
}

// FUNCTION: LEGORACERS2 0x43c190
void cGoldenBrick::GoldenBrickCollected()
{
	FUN_0043c140(0);
}

// FUNCTION: LEGORACERS2 0x43c1a0
void cGoldenBrick::CalculateRotationQuat(Quaternion& p_out, const Vector& p_axis, float p_angle)
{
	Vector v = p_axis;
	p_angle = p_angle * 0.5f;
	v.Normalise();
	v *= sinf(p_angle);
	Quaternion q;
	*(Vector*) &q = v;
	q.m_w = cosf(p_angle);
	p_out = q;
}
