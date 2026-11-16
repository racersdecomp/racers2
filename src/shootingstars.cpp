#include "shootingstars.h"

#include "effectsmanager.h"
#include "memmanager.h"
#include "profile.h"
#include "maths.h"
#include "random.h"
#include "v4renderer.h"

#include <math.h>

extern float g_unk0x579114; // frame time

// The draw queue at renderer + 0x7c.
class cStarQueue {
public:
	virtual void VTable0x00(int p_type, int p_a, void* p_item, int p_b) = 0;

	int m_unk0x04;
	int m_unk0x08;
	int m_unk0x0c;
	int m_unk0x10;
	int m_unk0x14; // 0x14 shift
	int m_unk0x18;
	int m_unk0x1c; // 0x1c count
};

// Material description for the renderer (0x58 bytes, mostly zero).
struct sStarMaterial {
	sStarMaterial()
	{
		for (int i = 0; i < 22; i++) {
			m_dw[i] = 0;
		}
	}

	int m_dw[22];
};

// Static initialisers: 0x479050 (2 pi, from maths.h), 0x479b50 (the factory).

// This unit's pi (0x533074); the copy maths.h makes is only used by its 2 pi initialiser.
// GLOBAL: LEGORACERS2 0x533074
const float c_starPi = 3.1415927f;

// GLOBAL: LEGORACERS2 0x572710
cShootingStarsFactory g_shootingStarsFactory = cShootingStarsFactory("cShootingStars");

// GLOBAL: LEGORACERS2 0x5478f8
cObjectFactory* g_unk0x5478f8 = &g_shootingStarsFactory;

// FUNCTION: LEGORACERS2 0x479060
cShootingStars::cShootingStars(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	m_params = *(sShootingStarsDesc*) p_desc;
	m_mesh = 0;
	m_stars = 0;
}

// FUNCTION: LEGORACERS2 0x479100
void cShootingStars::FUN_004a2f10()
{
	int i;
	int count;

	cObject::FUN_004a2f10();

	count = m_params.m_count;
	sShootingStar* stars = (sShootingStar*) operator new(count << 5);
	if (stars) {
		for (i = 0; i < count; i++) {
			stars[i].m_time = -1.0f;
		}
	}
	m_stars = stars;

	sStarMaterial material;
	material.m_dw[18] = 1;
	m_material = g_renderer->FUN_004c0770(&material, 1);

	m_mesh = new sModelMesh;
	m_mesh->m_unk0x04 = (short) m_material;
	m_mesh->m_unk0x00 = 0;
	m_mesh->m_unk0x02 = 0;

	count = m_params.m_count;
	m_mesh->m_unk0x0c = (cVertexBufferView*) ((cV4Renderer*) g_unk0x549dfc)->VTable0x44(0xd, count << 2, 1, 1);
	m_mesh->m_unk0x10 = ((cV4Renderer*) g_unk0x549dfc)->VTable0x100(0, count * 6);

	// One layer: id 0, no texture.
	sModelMeshLayers* layers = &m_mesh->m_layers;
	layers->m_mask = 0;
	layers->m_count = 0;
	layers->m_unk0x07 = 1;
	if (layers->m_count < 4) {
		sUnk0x08* layer = &layers->m_layers[layers->m_count];
		layers->m_count++;
		layer->m_unk0x00 = 0;
		layer->m_unk0x04.m_unk0x00 = -1;
		layer->m_unk0x04.m_unk0x02 = 0;
		layer->m_unk0x04.m_unk0x03 = 0;
		layers->m_mask |= 1;
	}
	((unsigned char*) &m_mesh->m_unk0x06)[0] |= 0x20;
	((unsigned char*) &m_mesh->m_unk0x06)[0] |= 0x40;

	cIndexBufferView* ib = m_mesh->m_unk0x10;
	if (ib->VTable0x04(0, count * 6, 1) == 1) {
		unsigned int size = count * 12;
		cMemManager::GetInstance();
		short* indices = (short*) cMemManager::GetInstance()->FUN_004a40d0(size, "Temp indices");
		short base = 0;
		short* p = indices;
		for (i = 0; i < m_params.m_count; i++) {
			p[0] = base;
			p[1] = base + 1;
			p[2] = base + 2;
			p[3] = base + 1;
			p[4] = base + 3;
			p[5] = base + 2;
			base += 4;
			p += 6;
		}
		FUN_inline_Memcpy(ib->m_unk0x14, indices, size);
		ib->m_unk0x14 = (short*) ((char*) ib->m_unk0x14 + size);
		cMemManager::GetInstance()->Free(indices);
		ib->VTable0x08(1, 1);
	}

	sColor color(0, 0xb0, 0xff, 0);
	m_color = *(unsigned int*) &color;
	m_dir[0] = 1.0f;
	m_dir[1] = 0.0f;
	m_dir[2] = 0.0f;
	m_threshold = 1.0f - m_params.m_rate / ((float) (int) g_unk0x579140 * 0.25f);
	((cV4Renderer*) g_unk0x549dfc)->VTable0x48(m_mesh);
}

// The drop of the sky dome at a distance (k * d^2).
static inline float FUN_inline_StarDrop(float p_d)
{
	return p_d * p_d * -8.138021e-06f;
}

// FUNCTION: LEGORACERS2 0x479540
int cShootingStars::VTable0x18(float p_time)
{
	cV4VertexBuffer* vb = (cV4VertexBuffer*) m_mesh->m_unk0x0c;
	sVec2 uv(0.0f, 0.0f);
	int vertices = 0;
	sShootingStar* freeStar = 0;

	vb->VTable0x1c(1);
	if (vb->VTable0x04(0, 0, 1, 0) == 1) {
		vb->VTable0x4c(0);
		sShootingStar* star = m_stars;
		for (int i = 0; i < m_params.m_count; i++, star++) {
			// match-only: the sign bit of the time tested as an integer (orig `not; test 0x80000000`)
			if (~*(unsigned int*) &star->m_time & 0x80000000) {
				star->m_time = g_unk0x579114 + star->m_time;
				sVec3 dir = *(sVec3*) m_dir;
				if (star->m_time < 250.0f) {
					star->m_end.m_x = dir.m_x * star->m_speed + star->m_end.m_x;
					star->m_end.m_y = dir.m_y * star->m_speed + star->m_end.m_y;
					star->m_end.m_z = dir.m_z * star->m_speed + star->m_end.m_z;
				}
				if (star->m_time >= 1250.0f) {
					star->m_time = -1.0f;
				}
				else {
					((unsigned char*) &m_color)[3] = (unsigned char) FUN_inline_FloatToInt((star->m_time < 250.0f ? 0.5f : (1250.0f - star->m_time) * 0.0005f) * 255.0f);

					sVec3 out = star->m_pos;
					out *= -1.0f;
					sVec3 p = star->m_end;
					p -= star->m_pos;
					sVec3 side;
					side.FUN_inline_Cross(p, out);
					side.FUN_004a4c80();
					side *= 5.0f;

					p = star->m_pos;
					p.m_y = (FUN_inline_StarDrop(p.m_z) + FUN_inline_StarDrop(p.m_x)) + p.m_y;
					p.m_x = p.m_x - side.m_x;
					p.m_y = p.m_y - side.m_y;
					p.m_z = p.m_z - side.m_z;
					vb->VTable0x78(&p);
					vb->VTable0x88(&m_color);
					vb->VTable0x90(0, &uv);
					vb->VTable0x50();

					p = star->m_pos;
					p.m_y = (FUN_inline_StarDrop(p.m_z) + FUN_inline_StarDrop(p.m_x)) + p.m_y;
					p.m_x = side.m_x + p.m_x;
					p.m_y = side.m_y + p.m_y;
					p.m_z = side.m_z + p.m_z;
					vb->VTable0x78(&p);
					vb->VTable0x88(&m_color);
					vb->VTable0x90(0, &uv);
					vb->VTable0x50();

					p = star->m_end;
					p.m_y = (FUN_inline_StarDrop(p.m_z) + FUN_inline_StarDrop(p.m_x)) + p.m_y;
					p.m_x = p.m_x - side.m_x;
					p.m_y = p.m_y - side.m_y;
					p.m_z = p.m_z - side.m_z;
					vb->VTable0x78(&p);
					vb->VTable0x88(&m_color);
					vb->VTable0x90(0, &uv);
					vb->VTable0x50();

					p = star->m_end;
					p.m_y = (FUN_inline_StarDrop(p.m_z) + FUN_inline_StarDrop(p.m_x)) + p.m_y;
					p.m_x = side.m_x + p.m_x;
					p.m_y = side.m_y + p.m_y;
					p.m_z = side.m_z + p.m_z;
					vb->VTable0x78(&p);
					vb->VTable0x88(&m_color);
					vb->VTable0x90(0, &uv);
					vb->VTable0x50();

					vertices += 4;
				}
			}
			else {
				freeStar = star;
			}
		}
		vb->VTable0x08(1);
	}
	vb->VTable0x1c(0);

	if (FUN_004b99b0()->m_float1.FUN_inline_Next01() > m_threshold && freeStar) {
		freeStar->m_time = 0.0f;
		float base = ((1.0f / (float) (int) g_unk0x579140) * 1536.0f) * 4.0f;
		float low = base * 0.75f;
		freeStar->m_speed = (base - low) * FUN_004b99b0()->m_float1.FUN_0043bcb0() + low;
		cRandom* rnd = FUN_004b99b0();
		float twoPi = c_starPi + c_starPi;
		float angle = rnd->m_float1.FUN_0043bcb0() * twoPi;
		float dist = FUN_004b99b0()->m_float1.FUN_inline_Next01() * 1536.0f + 3072.0f;
		freeStar->m_pos.m_y = 1536.0f;
		freeStar->m_pos.m_x = sin(angle) * dist;
		freeStar->m_pos.m_z = cos(angle) * dist;
		freeStar->m_end = freeStar->m_pos;
	}

	m_mesh->m_unk0x02 = (short) vertices;
	m_mesh->m_unk0x00 = (short) (vertices >> 1);
	return 0;
	int cmp2_d0 = 0; // match-only: dead locals shift the RNG imul operand tie (unfixable_audit 2)
	int cmp2_d1 = 1; // match-only
	int cmp2_d2 = 2; // match-only
	int cmp2_d3 = 3; // match-only
	int cmp2_d4 = 4; // match-only
	int cmp2_d5 = 5; // match-only
	int cmp2_d6 = 6; // match-only
}

// FUNCTION: LEGORACERS2 0x4794d0
void cShootingStars::FUN_004a2fe0()
{
	if (m_mesh) {
		delete m_mesh;
		m_mesh = 0;
	}
	g_renderer->FUN_004c1050(m_material);
	if (m_stars) {
		delete m_stars;
		m_stars = 0;
	}
	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x479a90
void cShootingStars::FUN_004aa790()
{
	cStarQueue* queue = (cStarQueue*) FUN_inline_EffectView()->m_unk0x7c;
	queue->VTable0x00(5, 0, this, (queue->m_unk0x1c - 1) << (queue->m_unk0x14 & 0x1f));
}

inline sQuat FUN_inline_Quat(const sVec3& p_v, float p_w)
{
	sQuat q;
	q.m_z = p_v.m_z;
	q.m_y = p_v.m_y;
	q.m_x = p_v.m_x;
	q.m_w = p_w;
	return q;
}

// FUNCTION: LEGORACERS2 0x479ac0
void cShootingStars::VTable0x34(int p_unused)
{
	if (m_mesh->m_unk0x00 != 0) {
		sVec3 pos;
		pos.m_z = 0.0f;
		pos.m_y = 0.0f;
		pos.m_x = 0.0f;
		sQuat rot = FUN_inline_Quat(pos, 1.0f);
		((cV4Renderer*) g_unk0x549dfc)->VTable0x2c(&rot, &g_unk0x679ef0->m_pos);
		((cV4Renderer*) g_unk0x549dfc)->VTable0x4c(m_mesh);
	}
}

// FUNCTION: LEGORACERS2 0x479b70
cObject* cShootingStarsFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cShootingStars(p_desc);
}
