// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x530ea8
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "maths.h"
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
extern float g_unk0x579114; // frame time step (texture.h)

// Static initialisers of this unit (in this order): 0x43b370/0x43b380 (g_twoPi, 0x56cbfc, from
// maths.h), 0x43b390/0x43b3a0, 0x43b3c0/0x43b3d0, 0x43b3f0/0x43b400, 0x43b420/0x43b430 and
// 0x43b450/0x43b460 (the float globals below), 0x43b480/0x43b490 (the factory).

// GLOBAL: LEGORACERS2 0x530eb4
const float c_unk0x530eb4 = 0.8f;
// GLOBAL: LEGORACERS2 0x530eb8
const float c_unk0x530eb8 = 0.25f;
// GLOBAL: LEGORACERS2 0x530ebc
const float c_unk0x530ebc = 0.2f;
// GLOBAL: LEGORACERS2 0x530ec4
const float c_unk0x530ec4 = 40.0f;
// GLOBAL: LEGORACERS2 0x530ec8
const float c_unk0x530ec8 = 1.3f;
// GLOBAL: LEGORACERS2 0x530ecc
const float c_unk0x530ecc = 1.5f;
// GLOBAL: LEGORACERS2 0x530ed0
const float c_unk0x530ed0 = 0.2f;
// GLOBAL: LEGORACERS2 0x530ed4
const float c_unk0x530ed4 = 4.0f;
// GLOBAL: LEGORACERS2 0x530ed8
const float c_unk0x530ed8 = 1.0f / 12.0f;

// GLOBAL: LEGORACERS2 0x56cbf4
const float g_unk0x56cbf4 = c_unk0x530eb4 * 3.0f - c_unk0x530eb4;
// GLOBAL: LEGORACERS2 0x56cbec
const float g_unk0x56cbec = 1.0f / c_unk0x530eb8;
// Fade speed of the brick (per second).
// GLOBAL: LEGORACERS2 0x56cbf8
const float g_unk0x56cbf8 = 1.0f / c_unk0x530ebc;
// Angle between the tilt of consecutive shards.
// GLOBAL: LEGORACERS2 0x56cc00
const float g_unk0x56cc00 = (g_pi * 2.0f) * c_unk0x530ed8;
// Speed of the bobbing of the shards (radians per second).
// GLOBAL: LEGORACERS2 0x56cbf0
const float g_unk0x56cbf0 = g_pi * 2.0f * 2.0;

// GLOBAL: LEGORACERS2 0x56cbd0
cRegisterGoldenBrick g_goldenBrickFactory = cRegisterGoldenBrick("cGoldenBrick");

// GLOBAL: LEGORACERS2 0x541e68
cObjectFactory* g_unk0x541e68 = &g_goldenBrickFactory;

// Sine table the original builds on first use (0x578cc0, guard 0x5790c0; shared with other units).
static int s_sineTableReady;
static float s_sineTable[0x100];

inline float* FUN_inline_SineTable()
{
	if (!s_sineTableReady) {
		InitSineTable(s_sineTable, 0x100);
		s_sineTableReady = 1;
	}

	return s_sineTable;
}

// 0x43b860 (sUnk0x08::sUnk0x08) and 0x43b880 (the tail of cRenderObject's constructor) are out-of-line
// copies of inline constructors, shared with 18 other units; 0x43b8a0 is cRenderObject's scalar deleting
// destructor. They come out of the cRenderObject constructor expanded in InitialiseObject below.

// FUNCTION: LEGORACERS2 0x43b4b0
cObject* cRegisterGoldenBrick::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cGoldenBrick(p_desc);
}

// FUNCTION: LEGORACERS2 0x43b4e0
cGoldenBrick::cGoldenBrick(sObjectDesc* p_desc)
	: cGeneralStatic(9, p_desc), m_state(0), m_fade(0.0f), m_inst(0), m_angle(0.0f), m_counter(0)
{
	for (int i = 0; i < 2; i++) {
		m_shards[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x43b540
int cGoldenBrick::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x43b550
void cGoldenBrick::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		if (((cStoryManager*) g_unk0x554484)->FUN_004111b0((cSaveTracked*) this)) {
			FUN_0043c140(1);

			m_inst = new cRenderObject(this, g_unk0x553888);

			char name[] = "game data\\common\\models\\Pickups\\gbshard_01.MD2";
			for (int i = 0; i < 2; i++) {
				name[40] = (char) ((i + 1) / 10) + '0';
				name[41] = (char) ((i + 1) % 10) + '0';
				m_shards[i] = cModel::FUN_004a7d40(name, 0, 0, 0);
			}

			{
				Quaternion rot;
				rot.m_x = 0.0f;
				rot.m_y = 0.0f;
				rot.m_z = 0.0f;
				rot.m_w = 1.0f;
				m_rot = rot;
			}
			m_counter = 0;
			{
				Vector axis = {0.0f, 1.0f, 0.0f};
				CalculateRotationQuat(&m_spin, &axis, (c_pi + c_pi) * (1.0f / 6.0f));
			}
			{
				Vector axis = {0.0f, -1.0f, 0.0f};
				CalculateRotationQuat(&m_step, &axis, (((c_unk0x530ec4 * c_pi) + (c_unk0x530ec4 * c_pi)) * (1.0f / 60.0f)) * g_unk0x5790d0);
			}
			{
				Vector axis = {1.0f, 0.0f, 0.0f};
				CalculateRotationQuat(&m_tilt, &axis, g_unk0x56cc00);
			}
		}
		else {
			FUN_00439b50(0);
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

		m_texture = FUN_inline_EffectView()->LoadTexture("game data\\arctic\\textures\\snowflakes\\snowflake2.tga", 0, -1, 1, 1);
	}

	cGeneralStatic::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x43b8c0
void cGoldenBrick::ShutDownObject()
{
	((cGeneralMobile*) this)->cGeneralMobile::ShutDownObject(); // the original shares 0x4bcef0 with cGeneralMobile
	FUN_inline_EffectView()->UnloadTexture(m_texture, 1);

	int i;
	for (i = 0; i < m_count; i++) {
		g_unk0x67a318.FreeParticle(m_nodes[i]);
		m_nodes[i] = 0;
	}
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->Free(m_nodes);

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
		((cStoryManager*) g_unk0x554484)->FUN_00411230((cSaveTracked*) this);
	}
}

// The [1, 2) step of the generator's second float stream, written on the generator itself: the original
// addresses the stream's fields from the generator pointer (no stream pointer is formed, unlike 0x45c380).
static inline float FUN_inline_RandNext1(cRandom* p_rnd)
{
	p_rnd->m_float1.m_seed = p_rnd->m_float1.m_seed * p_rnd->m_float1.m_mul + p_rnd->m_float1.m_add;
	unsigned int bits = (p_rnd->m_float1.m_seed & p_rnd->m_float1.m_mask) | *(unsigned int*) &p_rnd->m_float1.m_scale;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x43b980
int cGoldenBrick::VTable0x18(float p_time)
{
	if (m_state) {
		m_rot.FUN_004a5500(m_step);
		m_counter++;
		if (m_counter >= 0x2000) {
			m_rot.Normalise();
			m_counter = 0;
		}

		m_angle = g_unk0x56cbf0 * p_time + m_angle;
		if (m_angle > c_pi * 2.0f) {
			m_angle -= c_pi * 2.0f;
		}

		m_spawnTimer = g_unk0x579114 + m_spawnTimer;
		while (m_spawnTimer > m_spawnInterval) {
			m_spawnTimer -= m_spawnInterval;
			cParticle** slot = &m_nodes[m_head];
			m_head++;
			if (m_head == m_count) {
				m_head = 0;
			}

			if (!*slot) {
				*slot = g_unk0x67a318.GetParticle();
			}

			cParticle* node = *slot;
			if (node) {
				// the original computes 2 pi before the Rand call and keeps it in a stack float (X6)
				cRandom* random = GetRandomWrapper();
				float twoPi = c_pi * 2.0f;
				float phi = random->m_float1.rand() * twoPi;
				float theta = (FUN_inline_RandNext1(GetRandomWrapper()) - 1.0f) * (c_pi * 2.0f);
				float sinTheta = (float) sin(theta);

				Vector offset;
				offset.m_x = (float) sin(phi) * sinTheta * 1.5f;
				offset.m_y = (float) cos(theta) * -1.5f;
				offset.m_z = (float) cos(phi) * sinTheta * 1.5f;

				Vector* pos = ((cUnk0x54*) ((char*) this + 0x58))->GetPos(); // no null test (S23)
				offset.m_x = offset.m_x + pos->m_x;
				offset.m_y = offset.m_y + pos->m_y;
				offset.m_z = offset.m_z + pos->m_z;

				node->m_unk0x38 = 0.25f;
				node->m_unk0x3c = 0.25f;
				node->m_unk0x10 = offset;
				node->m_unk0x34 = 0.5f;
				node->m_unk0x0c = 0xffffff00;
				node->m_unk0x48 = 4;
				node->m_unk0x20 = sUnk0x67a318Tex(m_texture, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
				node->m_unk0x4c = 0x800000;
				int life = FUN_inline_FloatToInt(g_unk0x579128 * 50.0f);
				*(int*) &node->m_unk0x50 = node->m_unk0x4c / life;
			}
		}

		cParticle** p = m_nodes;
		for (int i = 0; i < m_count; i++, p++) {
			cParticle* node = *p;
			if (node) {
				node->m_unk0x4c -= *(int*) &node->m_unk0x50;
			}
		}

		switch (m_state) { // LS9: sub/dec chain, case 3 body laid out first
		case 3:
			m_fade = g_unk0x56cbf8 * p_time + m_fade;
			if (m_fade > 1.0f) {
				m_state = 0;
				m_fade = 1.0f;
				FUN_00439b50(0);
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
	if (m_state && m_unk0x48) {
		if (IsVisible()) {
			if (m_fade > 0.0f) {
				FUN_inline_SetFade(m_unk0x48, m_fade);
			}

			m_unk0x48->Render();

			cUnk0x54* body = (cUnk0x54*) ((char*) this + 0x58);
			Vector base = *body->GetPos();
			base.m_y = c_unk0x530ecc + base.m_y;
			sVec3C offset(0.0f, 0.0f, c_unk0x530ec8);

			Matrix matrix;
			matrix.FUN_004a4d30(&m_rot);
			offset.FUN_004a4e00(matrix);

			Quaternion q = m_rot;
			float angle = m_angle;

			int i = 0;
			do {
				Vector shardPos = base;
				shardPos += offset;
				shardPos.m_y = (float) sin(angle) * c_unk0x530ed0 + shardPos.m_y;

				Quaternion shardRot = q;
				shardRot.FUN_004a5500(m_tilt);
				RenderShard(&shardPos, &shardRot, m_shards[i & 1]);

				if (i == 5) {
					break;
				}

				matrix.FUN_004a4d30(&m_spin);
				offset.FUN_004a4e00(matrix);
				q.FUN_004a5500(m_spin);
				angle = c_unk0x530ed4 + angle;
				i++;
			} while (i < 6);

			int group = g_renderer->FUN_004bdf00(body->GetPos());
			FUN_inline_EffectView()->m_unk0x7c->VTable0x00(5, 0, this, group);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43bee0
void cGoldenBrick::VTable0x34(int p_a)
{
	FUN_inline_EffectView()->VTable0x124(5);

	cParticle** p = m_nodes;
	int i = 0;
	for (; i < m_count; i++, p++) {
		if (*p) {
			FUN_inline_EffectView()->FUN_inline_SetSprite((*p)->m_unk0x20.m_unk0x00, (*p)->m_unk0x48, (*p)->m_unk0x38, (*p)->m_unk0x34);
			break;
		}
	}

	for (; i < m_count; i++, p++) {
		if (*p) {
			int age = (*p)->m_unk0x4c;
			if (age > 0) {
				sColorBGRA color = *(sColorBGRA*) &(*p)->m_unk0x0c;
				int index = (age >> 16) & 0xff;
				unsigned int alpha = FUN_inline_ClampByte(FUN_inline_FloatToInt(FUN_inline_SineTable()[index] * 255.0f));
				color.FUN_inline_Scale(alpha);
				(*p)->m_unk0x1c = *(unsigned int*) &color;
				FUN_inline_EffectView()->VTable0x148(*p);
			}
		}
	}

	FUN_inline_EffectView()->VTable0x124(6);
}

// FUNCTION: LEGORACERS2 0x43c060
void cGoldenBrick::RenderShard(const Vector* p_pos, const Quaternion* p_rot, cModel* p_model)
{
	cRenderObject* saved = m_unk0x48;
	m_unk0x48 = m_inst;
	m_unk0x48->SetPosition((int) p_pos);
	m_unk0x48->SetOrientation((int) p_rot);
	m_unk0x48->m_unk0x08 = p_model;

	if (IsVisible() == 1) {
		float dist = m_unk0x48->m_dist;
		m_unk0x48->m_unk0xbc = g_renderer->FUN_inline_Size(dist, p_model->m_radius);
		m_unk0x48->m_unk0xd4 = -1;
		p_model->RenderDirectly(m_unk0x48);
	}

	m_unk0x48->m_unk0x08 = 0;
	m_unk0x48 = saved;
}

// FUNCTION: LEGORACERS2 0x43c100
int cGoldenBrick::VTable0x34(sContact* p_contact)
{
	if (m_state == 1) {
		cObject* other = p_contact->m_shapeA->m_owner;
		if (this == other) {
			other = p_contact->m_shapeB->m_owner;
		}

		other->VTable0x3c(&g_hitAGoldenBrick, this);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x43c140
void cGoldenBrick::FUN_0043c140(int p_collected)
{
	if (p_collected != 0) {
		FUN_00439b50(1);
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
void cGoldenBrick::CalculateRotationQuat(Quaternion* p_out, const Vector* p_axis, float p_angle)
{
	Quaternion q;
	*(Vector*) &q = *p_axis;
	p_angle = p_angle * 0.5f;
	q.FUN_004a4c80();
	float s = (float) sin(p_angle);
	q.m_x = q.m_x * s;
	q.m_y = q.m_y * s;
	q.m_z = q.m_z * s;
	q.m_w = (float) cos(p_angle);
	*p_out = q;
}
