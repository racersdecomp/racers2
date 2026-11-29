// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x533074
static const float c_starPi = 3.1415927f;
#define LR2_UNIT_PI c_starPi

#include "speedconv.h"
#include "shootingstars.h"

#include "camera.h"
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

// A colour value of the material description, built as a temporary and copied as one block.
struct sStarColour : public sMaterialColourValue {
	sStarColour(float p_r, float p_g, float p_b, float p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
};

// Stores a mesh count or id (16 bits) from an integer.
inline void FUN_inline_StarSetShort(short* p_dst, int p_value)
{
	*p_dst = (short) p_value;
}

// Empties the layer list of a mesh.
inline void FUN_inline_StarResetLayers(sModelMeshLayers* p_layers)
{
	p_layers->m_mask = 0;
	p_layers->m_count = 0;
	p_layers->m_unk0x07 = 1;
}

// Appends a layer, written field by field into its slot.
inline void FUN_inline_StarAddLayer(sModelMeshLayers* p_layers, int p_id, int p_texture, int p_a, int p_b)
{
	if (p_layers->m_count < 4) {
		sUnk0x08* layer = &p_layers->m_layers[p_layers->m_count++];
		layer->m_unk0x00 = p_id;
		layer->m_unk0x04.m_unk0x00 = (short) p_texture;
		layer->m_unk0x04.m_unk0x02 = (unsigned char) p_a;
		layer->m_unk0x04.m_unk0x03 = (unsigned char) p_b;
		p_layers->m_mask |= 1 << p_id;
	}
}

// Static initialisers: 0x479050 (2 pi, from maths.h), 0x479b50 (the factory).


// Defined further down, where the original has its initialiser 0x479b50: its name string follows the
// strings of the functions before it (D14).
extern cRegisterShootingStars g_shootingStarsFactory;

// GLOBAL: LEGORACERS2 0x5478f8
cObjectFactory* g_unk0x5478f8 = &g_shootingStarsFactory;

// FUNCTION: LEGORACERS2 0x479060
cShootingStars::cShootingStars(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	m_params = *(sShootingStarsDesc*) p_desc;
	m_mesh = 0;
	m_stars = 0;
}

// The three helpers below (and the setter calls for the two zero counts) are match-only stand-ins:
// the original calls the layer-list constructor of the mesh (0x479490) out of line, which under the
// inliner's nested share needs at least 11 more inline call sites after `new cRenderGroup` than plain
// member statements give (measured: 10 give the vector constructor iterator, 11 the call). Which
// accessors the original really had is unknown.
inline void FUN_inline_StarSetFlag(cRenderGroup* p_mesh, int p_flag)
{
	p_mesh->m_flags.m_word |= p_flag;
}

inline void FUN_inline_StarPut(short*& p_index, int p_value)
{
	*p_index++ = (short) p_value;
}

inline void FUN_inline_StarAdvance(cIndexBufferView* p_ib, int p_size)
{
	p_ib->m_unk0x14 = (short*) ((char*) p_ib->m_unk0x14 + p_size);
}

// FUNCTION: LEGORACERS2 0x479100
void cShootingStars::InitialiseObject()
{
	sMaterialInfo material;
	int i;

	cObject::InitialiseObject();

	m_stars = new sShootingStar[m_params.m_count];

	material.m_diffuse = sStarColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_ambient = sStarColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_specular = sStarColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_emissive = sStarColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_power = 0.0f;
	material.m_unk0x48 = 1;
	m_material = g_renderer->FUN_004c0770(&material, 1);

	m_mesh = new cRenderGroup;
	FUN_inline_StarSetShort(&m_mesh->m_unk0x04, m_material);
	int count = m_params.m_count;
	FUN_inline_StarSetShort(&m_mesh->m_unk0x00, 0);
	FUN_inline_StarSetShort(&m_mesh->m_unk0x02, 0);
	int numIndices = count * 6;
	void* vb = ((cV4Renderer*) gpRenderer)->VTable0x44(0xd, count * 4, 1, 1);
	m_mesh->m_unk0x0c = (cVertexBufferView*) vb;
	m_mesh->m_unk0x10 = ((cV4Renderer*) gpRenderer)->VTable0x100(0, numIndices);

	// One layer: id 0, no texture.
	FUN_inline_StarResetLayers(&m_mesh->m_layers);
	FUN_inline_StarAddLayer(&m_mesh->m_layers, 0, -1, 0, 0);
	FUN_inline_StarSetFlag(m_mesh, 0x20);
	FUN_inline_StarSetFlag(m_mesh, 0x40);

	cIndexBufferView* ib = m_mesh->m_unk0x10;
	if (ib->VTable0x04(0, numIndices, 1) == 1) {
		short* indices = (short*) cMemorySystem::GetMemorySys()->GetMemoryHigh(numIndices * 2, "Temp indices");
		int base = 0;
		short* p = indices;
		for (i = 0; i < m_params.m_count; i++) {
			FUN_inline_StarPut(p, base);
			FUN_inline_StarPut(p, base + 1);
			FUN_inline_StarPut(p, base + 2);
			FUN_inline_StarPut(p, base + 1);
			FUN_inline_StarPut(p, base + 3);
			FUN_inline_StarPut(p, base + 2);
			base += 4;
		}
		FUN_inline_Memcpy(ib->m_unk0x14, indices, numIndices * 2);
		FUN_inline_StarAdvance(ib, numIndices * 2);
		cMemorySystem::GetMemorySys()->Free(indices);
		ib->VTable0x08(1, 1);
	}

	m_color = *(unsigned int*) &sColor(0, 0xb0, 0xff, 0);
	m_dir = sVec3C(1.0f, 0.0f, 0.0f);
	m_threshold = 1.0f - m_params.m_rate / ((float) (int) g_unk0x579140 * 0.25f);
	((cV4Renderer*) gpRenderer)->VTable0x48(m_mesh);
}

// FUNCTION: LEGORACERS2 0x4794d0
void cShootingStars::ShutDownObject()
{
	if (m_mesh) {
		delete m_mesh;
		m_mesh = 0;
	}
	g_renderer->UnloadMaterial(m_material);
	if (m_stars) {
		delete m_stars;
		m_stars = 0;
	}
	cObject::ShutDownObject();
}

// The drop of the sky dome at a distance (k * d^2). The named result is a rounding point: without it c2 folds
// `a + d*d*-k` into `fsubp` with +k (esc1).
static inline float FUN_inline_StarDrop(float p_d)
{
	float drop = p_d * p_d * -8.138021e-06f;
	return drop;
}

// Float sine / cosine: the original multiplies the fresh fsin / fcos result in place (matching_rules X19).
static inline float TrigSin(float p_x)
{
	return (float) sin(p_x);
}

static inline float TrigCos(float p_x)
{
	return (float) cos(p_x);
}

// FUNCTION: LEGORACERS2 0x479540
int cShootingStars::VTable0x18(float p_time)
{
	cV4VertexBuffer* vb = (cV4VertexBuffer*) m_mesh->m_unk0x0c;
	int vertices = 0;
	sShootingStar* freeStar = 0;

	// uv after the first call, i before star: the original stores them through the zero register (esc1).
	sVec2 uv(0.0f, 0.0f);
	vb->VTable0x1c(1);
	if (vb->VTable0x04(0, 0, 1, 0) == 1) {
		vb->VTable0x4c(0);
		int i = 0;
		sShootingStar* star = m_stars;
		for (; i < m_params.m_count; i++, star++) {
			// match-only: the sign bit of the time tested as an integer (orig `not; test 0x80000000`)
			if (~*(unsigned int*) &star->m_time & 0x80000000) {
				Vector dir = m_dir;
				star->m_time = g_unk0x579114 + star->m_time;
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

					Vector out = star->m_pos;
					out *= -1.0f;
					Vector p = star->m_end;
					p -= star->m_pos;
					Vector side;
					side.FUN_inline_Cross(p, out);
					side.FUN_004a4c80();
					side *= 5.0f;

					p = star->m_pos;
					p.m_y = (FUN_inline_StarDrop(p.m_x) + FUN_inline_StarDrop(p.m_z)) + p.m_y;
					p.m_x = p.m_x - side.m_x;
					p.m_y = p.m_y - side.m_y;
					p.m_z = p.m_z - side.m_z;
					vb->VTable0x78(&p);
					vb->VTable0x88(&m_color);
					vb->VTable0x90(0, &uv);
					vb->VTable0x50();

					p = star->m_pos;
					p.m_y = (FUN_inline_StarDrop(p.m_x) + FUN_inline_StarDrop(p.m_z)) + p.m_y;
					p.m_x = side.m_x + p.m_x;
					p.m_y = side.m_y + p.m_y;
					p.m_z = side.m_z + p.m_z;
					vb->VTable0x78(&p);
					vb->VTable0x88(&m_color);
					vb->VTable0x90(0, &uv);
					vb->VTable0x50();

					p = star->m_end;
					p.m_y = (FUN_inline_StarDrop(p.m_x) + FUN_inline_StarDrop(p.m_z)) + p.m_y;
					p.m_x = p.m_x - side.m_x;
					p.m_y = p.m_y - side.m_y;
					p.m_z = p.m_z - side.m_z;
					vb->VTable0x78(&p);
					vb->VTable0x88(&m_color);
					vb->VTable0x90(0, &uv);
					vb->VTable0x50();

					p = star->m_end;
					p.m_y = (FUN_inline_StarDrop(p.m_x) + FUN_inline_StarDrop(p.m_z)) + p.m_y;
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

	if (GetRandomWrapper()->m_float1.FUN_inline_Next01() > m_threshold && freeStar) {
		float base = ((1.0f / (float) (int) g_unk0x579140) * 1536.0f) * 4.0f;
		freeStar->m_time = 0.0f;
		// match-only: no named `low`; one local fewer gives the first Next01's inline `this` the original's id
		// (vc6_numbering 10, X17).
		freeStar->m_speed = (base - base * 0.75f) * GetRandomWrapper()->m_float1.rand() + base * 0.75f;
		cRandom* rnd = GetRandomWrapper();
		float twoPi = c_starPi + c_starPi;
		float angle = rnd->m_float1.rand() * twoPi;
		float dist = GetRandomWrapper()->m_float1.FUN_inline_Next01() * 1536.0f + 3072.0f;
		freeStar->m_pos.m_y = 1536.0f;
		freeStar->m_pos.m_x = TrigSin(angle) * dist;
		freeStar->m_pos.m_z = TrigCos(angle) * dist;
		freeStar->m_end = freeStar->m_pos;
	}

	m_mesh->m_unk0x02 = (short) vertices;
	m_mesh->m_unk0x00 = (short) (vertices >> 1);
	return 0;
}

// FUNCTION: LEGORACERS2 0x479a90
void cShootingStars::Render()
{
	// The key comes from the queue read once; the submit goes through a second read of the renderer's
	// queue pointer via a named view (0x479a90: that keeps the original's two queue registers).
	cStarQueue* queue = (cStarQueue*) FUN_inline_EffectView()->m_unk0x7c;
	cUnk0x549dfcEffectView* view = FUN_inline_EffectView();
	((cStarQueue*) view->m_unk0x7c)->VTable0x00(5, 0, this, (queue->m_unk0x1c - 1) << queue->m_unk0x14);
}

inline Quaternion FUN_inline_Quat(const Vector& p_v, float p_w)
{
	Quaternion q;
	q.m_z = p_v.m_z;
	q.m_y = p_v.m_y;
	q.m_x = p_v.m_x;
	q.m_w = p_w;
	return q;
}

// FUNCTION: LEGORACERS2 0x479ac0
void cShootingStars::VTable0x34(int p_unused)
{
	if ((unsigned short) m_mesh->m_unk0x00 > 0) {
		Vector pos;
		pos.m_z = 0.0f;
		pos.m_y = 0.0f;
		pos.m_x = 0.0f;
		Quaternion rot;
		*(Vector*) &rot = pos;
		rot.m_w = 1.0f;
		((cV4Renderer*) gpRenderer)->VTable0x2c(&rot, &gpCurrentCamera->m_pos);
		((cV4Renderer*) gpRenderer)->VTable0x4c(m_mesh);
	}
}

// GLOBAL: LEGORACERS2 0x572710
cRegisterShootingStars g_shootingStarsFactory = cRegisterShootingStars("cShootingStars");

