// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x537238
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi
// This unit's copy of maths.h's 2 pi (named so its .bss slot follows UpdateBezier's ControlPoints, as in the
// original: rule D10).
// GLOBAL: LEGORACERS2 0x6f9a50
static const float c_twoPi = c_pi * 2.0f;
#define LR2_UNIT_TWOPI c_twoPi

#include "speedconv.h"
#include "maths.h"
#include "lightning.h"

#include "bezier.h"
#include "memmanager.h"
#include "random.h"
#include <math.h>


// One compilation unit (0x4fc750 - 0x4fdd10): cLightning. It opens with the maths.h initialiser
// (0x4fc750 jmp -> 0x4fc760, copy of DOUBLE_PI at 0x6f9a50, c_twoPi above). 0x4fce50 is the
// compiler-generated destructor of the static control-point array in UpdateBezier (an empty
// function), and 0x4fdcb0 (jmp) / 0x4fdcc0 is the static initialiser of g_lightningFactory.

// The eight control points of the random Bezier curve (static of UpdateBezier, 0x6f99f0, guard
// bit 0 at 0x6f99ec). The empty destructor is what makes the compiler register 0x4fce50 with atexit.
struct sLightningControlPoints {
	~sLightningControlPoints() {}

	Vector m_points[8];
};

struct sLightningTexture {
	int m_texture;
	float m_uv[4];
};

inline float FUN_inline_Random01()
{
	return GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f;
}

// Length of a vector from its components (by value: the original loads z, y, x and squares them on the FPU stack).
inline float FUN_inline_BoltLength(float p_x, float p_y, float p_z)
{
	return (float) sqrt((p_x * p_x + p_y * p_y) + p_z * p_z);
}

#define BOLT_MAX(a, b) ((a) > (b) ? (a) : (b))

// The same of a vector passed by reference: the original reloads the components through the pointer (the
// reference is a pointer the optimiser cannot see through, so nothing is forwarded from earlier stores).
inline float FUN_inline_BoltLengthV(const Vector& p_v)
{
	return FUN_inline_BoltLength(p_v.m_x, p_v.m_y, p_v.m_z);
}

// One matrix element from a by-value float (the original copies each element through the FPU, in order).
inline void FUN_inline_BoltSet(float& p_out, float p_v)
{
	p_out = p_v;
}

// A matrix column from a vector passed by reference.
inline void FUN_inline_BoltColumn(Matrix& p_m, int p_col, const Vector& p_v)
{
	FUN_inline_BoltSet(p_m.m_m[0][p_col], p_v.m_x);
	FUN_inline_BoltSet(p_m.m_m[1][p_col], p_v.m_y);
	FUN_inline_BoltSet(p_m.m_m[2][p_col], p_v.m_z);
}

// A vector that is not (nearly) parallel to the direction, to build the side vector from. Written as a helper:
// inline, it reproduces the original's symbol numbering (operand order of the cross products after it).
// Absolute value through an integer copy of the bits. The original copies the float argument with fld/fstp
// (a copy of a local) and masks it in a register (dhm1, FR-16 reverse case: model.h's in-place Abs on the
// member left a dead integer home store).
static inline float FUN_inline_AbsBits2(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

inline void FUN_inline_PickRef(Vector& p_ref, const Vector& p_dir)
{
	p_ref = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	float z = p_dir.m_z;
	if (FUN_inline_AbsBits2(z) > 0.9f) {
		p_ref = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
	}
}

static inline void FUN_inline_BoltCross(Vector& p_out, const Vector& p_a, const Vector& p_b)
{
	p_out.m_z = (p_a.m_x * p_b.m_y) - (p_a.m_y * p_b.m_x);
	p_out.m_x = (p_a.m_y * p_b.m_z) - (p_a.m_z * p_b.m_y);
	p_out.m_y = (p_a.m_z * p_b.m_x) - (p_a.m_x * p_b.m_z);
}

// FUNCTION: LEGORACERS2 0x4fc770
void cLightningThread::Initialise(sLightningDesc* p_desc, int p_material, int p_texture)
{
	m_desc = p_desc;

	cRandom* random = GetRandomWrapper();
	float twoPi = c_pi + c_pi;
	m_unk0x7b8 = (random->m_float1.FUN_inline_Next() - 1.0f) * twoPi;
	m_unk0x7bc = c_pi * 0.016666668f;

	random = GetRandomWrapper();
	cRandomFloat& generator = random->m_float1;
	generator.m_seed = generator.m_seed * generator.m_mul + generator.m_add;
	unsigned int bits = (generator.m_seed & generator.m_mask) | *(unsigned int*) &generator.m_scale;
	float random01 = *(float*) &bits - 1.0f;
	m_unk0x7c0 = ((random01 + random01 + 1.0f) * c_pi) / (float) m_desc->m_numPoints;

	cLightningRenderer* renderer;
	int i;
	cRenderGroup* mesh = new cRenderGroup;
	m_unk0x7c8 = mesh;
	m_unk0x7d0 = m_desc->m_numPoints << 2;
	m_unk0x7cc = m_desc->m_numPoints * 4 - 4;
	int indexCount = m_unk0x7cc * 3;
	mesh->FUN_inline_SetMaterial(p_material);
	m_unk0x7c8->FUN_inline_SetNumPrims(m_unk0x7cc);
	m_unk0x7c8->FUN_inline_SetNumVertices(m_unk0x7d0);

	renderer = (cLightningRenderer*) gpRenderer;
	m_unk0x7c8->FUN_inline_SetVertices((cVertexBufferView*) renderer->VTable0x44(9, m_unk0x7d0, 1, 1));
	renderer = (cLightningRenderer*) gpRenderer;
	m_unk0x7c8->FUN_inline_SetIndices(renderer->VTable0x100(0, indexCount));
	m_unk0x7c8->FUN_inline_SetFlag(0x20);
	m_unk0x7c8->m_layers.FUN_inline_Reset(1);
	m_unk0x7c8->m_layers.FUN_inline_AddLayer(0, p_texture, 0, 3);

	i = 0;
	cIndexBufferView* indexBuffer = m_unk0x7c8->FUN_inline_GetIndices();
	if (indexBuffer->VTable0x04(0, 0, 1) == 1) {
		short* indices = (short*) cMemorySystem::GetMemorySys()->GetMemoryHigh(indexCount * 2, "Temp indices");
		short* index = indices;
		for (i = 0; i < (m_unk0x7cc >> 2); i++) {
			short base = (short) (i * 4);
			*index++ = base;
			*index++ = (short) (base + 1);
			*index++ = (short) (base + 5);
			*index++ = base;
			*index++ = (short) (base + 5);
			*index++ = (short) (base + 4);
			*index++ = (short) (base + 3);
			*index++ = (short) (base + 2);
			*index++ = (short) (base + 6);
			*index++ = (short) (base + 3);
			*index++ = (short) (base + 6);
			*index++ = (short) (base + 7);
		}

		indexBuffer->FUN_inline_AddIndices(indices, indexCount);
		cMemorySystem::GetMemorySys()->Free(indices);
		indexBuffer->VTable0x08(1, 1);
	}

	i = 0;
	cLightningVertexBuffer* vertices = (cLightningVertexBuffer*) m_unk0x7c8->FUN_inline_GetVertices();
	if (vertices->VTable0x04(0, 0, 1, 0) == 1) {
		vertices->VTable0x4c(0);
		for (i = 0; i < (m_unk0x7d0 >> 2); i++) {
			// match-only: each uv is its own temporary built in the argument list (orig: four slots)
			vertices->VTable0x90(0, &sVec2(0.0f, 0.0f));
			vertices->VTable0x50();
			vertices->VTable0x90(0, &sVec2(1.0f, 0.0f));
			vertices->VTable0x50();
			vertices->VTable0x90(0, &sVec2(0.0f, 1.0f));
			vertices->VTable0x50();
			vertices->VTable0x90(0, &sVec2(1.0f, 1.0f));
			vertices->VTable0x50();
		}

		vertices->VTable0x08(1);
		i = 0;
	}

	renderer = (cLightningRenderer*) gpRenderer;
	renderer->VTable0x48(m_unk0x7c8);
	m_unk0x7c4 = i;
	m_unk0x604 = FUN_inline_FloatToInt((float) (int) g_unk0x579140 * m_desc->m_unk0x60);
	m_unk0x608 = i;

	int n = 2;
	do {
		m_unk0x600 = i;
		UpdateBezier(1);
		n--;
	} while (n);
}

// FUNCTION: LEGORACERS2 0x4fcba0
void cLightningThread::UpdateBezier(int p_init)
{
	if (m_unk0x600 == 0) {
		float t = 0.0f;
		// Named intermediates (last, span, period): same code, they set the RNG imul operand tie of the
		// second Random01 below (matching_rules X15).
		int last = m_desc->m_numPoints - 1;
		float span = (float) last;
		float step = 1.0f / span;
		float period = (float) m_unk0x604;
		float invPeriod = 1.0f / period;
		static sLightningControlPoints ControlPoints;
		float extent = m_desc->m_unk0x5c;
		float half = extent * 0.5f;
		for (int point = 0; point < 8; point++) {
			ControlPoints.m_points[point].m_x = FUN_inline_Random01() * extent - half;
			ControlPoints.m_points[point].m_y = 0.0f;
			ControlPoints.m_points[point].m_z = FUN_inline_Random01() * extent - half;
		}

		m_unk0x608 ^= 1;
		Vector* newer = (Vector*) ((char*) this + m_unk0x608 * 0x180);
		Vector* older = (Vector*) ((char*) this + (m_unk0x608 ^ 1) * 0x180);
		if (p_init == 1) {
			int i = 0;
			if (0 < m_desc->m_numPoints) {
				do {
					FUN_0050d890(ControlPoints.m_points, 8, t, *older);
					t += step;
					i++;
					older++;
				} while (i < m_desc->m_numPoints);
			}

			older = (Vector*) ((char*) this + (m_unk0x608 ^ 1) * 0x180);
			t = 0.0f;
		}

		for (int i = 0; i < m_desc->m_numPoints; i++, newer++, older++) {
			FUN_0050d890(ControlPoints.m_points, 8, t, *newer);
			*(Vector*) &m_unk0x300[i] = *older;
			m_unk0x480[i].m_x = (newer->m_x - older->m_x) * invPeriod;
			m_unk0x480[i].m_y = 0.0f;
			m_unk0x480[i].m_z = (newer->m_z - older->m_z) * invPeriod;
			t += step;
		}

		m_unk0x600 = m_unk0x604;
	}
	else {
		for (int i = 0; i < m_desc->m_numPoints; i++) {
			m_unk0x300[i] += m_unk0x480[i];
		}

		m_unk0x600--;
	}
}

// FUNCTION: LEGORACERS2 0x4fce60
int cLightningThread::Update()
{
	float half = m_desc->m_unk0x64 * 0.5f;
	UpdateBezier(0);

	sLightningDesc* desc = m_desc;
	Vector step = desc->m_end;
	step -= desc->m_start;
	Vector dir = step;
	step *= 1.0f / (float) desc->m_numPoints;
	dir.Normalise();

	desc = m_desc;
	Vector pos = desc->m_start;
	*(Vector*) &m_unk0x610[0] = desc->m_start;
	*(Vector*) &m_unk0x610[desc->m_numPoints - 1] = desc->m_end;

	int i = 1;
	if (1 < m_desc->m_numPoints - 1) {
		do {
			pos += step;
			{
				cRandom* r = GetRandomWrapper();
				float w = m_desc->m_unk0x64;
				m_unk0x610[i].m_x = ((r->m_float1.FUN_inline_Next() - 1.0f) * w + pos.m_x) - half;
			}
			{
				cRandom* r = GetRandomWrapper();
				float w = m_desc->m_unk0x64;
				// The step written out (not FUN_inline_Next): c2 then loads m_seed first, as the original (sm1).
				cRandomFloat& f = r->m_float1;
				f.m_seed = f.m_mul * f.m_seed + f.m_add;
				unsigned int bits = (f.m_seed & f.m_mask) | *(unsigned int*) &f.m_scale;
				m_unk0x610[i].m_y = ((*(float*) &bits - 1.0f) * w + pos.m_y) - half;
			}
			{
				cRandom* r = GetRandomWrapper();
				float w = m_desc->m_unk0x64;
				m_unk0x610[i].m_z = ((r->m_float1.FUN_inline_Next() - 1.0f) * w + pos.m_z) - half;
			}
			i++;
		} while (i < m_desc->m_numPoints - 1);
	}

	Vector ref;
	FUN_inline_PickRef(ref, dir);

	FUN_inline_BoltCross(m_unk0x790, ref, dir);
	m_unk0x790.Normalise();
	m_unk0x79c.FUN_inline_Cross(m_unk0x790, dir);
	m_unk0x79c.Normalise();

	FUN_inline_BoltColumn(m_unk0x7d4, 0, m_unk0x790);
	FUN_inline_BoltColumn(m_unk0x7d4, 1, dir);
	FUN_inline_BoltColumn(m_unk0x7d4, 2, m_unk0x79c);

	Vector offset;
	int phaseIndex = 0;
	int n = m_desc->m_numPoints;
	int phaseStep = 0x800000 / (n - 1);
	half = m_unk0x7b8;		// the wave phase reuses `half` (one variable in the original; res5, ilsolve E1)
	Vector base;
	base.m_x = m_desc->m_unk0x58;
	base.m_y = 0.0f;
	base.m_z = 0.0f;
	i = 0;
	if (0 < n) {
		do {
			if (g_sineTableReady == 0) {
				InitSineTable(g_sineTable, 0x100);
				g_sineTableReady = 1;
			}

			float wave = (float) sin(half) * g_sineTable[phaseIndex >> 16];
			phaseIndex += phaseStep;
			half += m_unk0x7c0;
			// The wave's offset of the point, (base + in) * wave, and the add written out: the loop's
			// strength-reduced pointer then anchors at the point's z as in the original (ANC1).
			offset.m_x = (base.m_x + m_unk0x300[i].m_x) * wave;
			offset.m_y = (base.m_y + m_unk0x300[i].m_y) * wave;
			offset.m_z = (base.m_z + m_unk0x300[i].m_z) * wave;
			offset.FUN_004a4e00(m_unk0x7d4);
			sVec3C& pt = m_unk0x610[i];
			pt.m_x += offset.m_x;
			pt.m_y += offset.m_y;
			pt.m_z += offset.m_z;
			i++;
		} while (i < m_desc->m_numPoints);
	}

	desc = m_desc;
	m_unk0x7b8 = m_unk0x7bc + m_unk0x7b8;
	Vector* centre = &m_unk0x7a8;
	*centre = desc->m_end;
	*centre -= desc->m_start;
	*centre *= 0.5f;
	desc = m_desc;
	// A max macro: the original evaluates the length twice and keeps the other operand in a stack temporary.
	float radius = BOLT_MAX(FUN_inline_BoltLengthV(m_unk0x7a8), desc->m_unk0x64 * 0.5f + desc->m_unk0x5c + desc->m_unk0x58);

	m_unk0x7b4 = desc->m_unk0x6c + desc->m_unk0x6c + radius;
	*centre += desc->m_start;
	m_unk0x7c4 = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4fd400
void cLightningThread::FUN_004fd400()
{
	if (m_unk0x7c4 == 0) {
		cLightningVertexBuffer* vertices = (cLightningVertexBuffer*) m_unk0x7c8->m_unk0x0c;
		m_unk0x790 *= m_desc->m_unk0x54;
		m_unk0x79c *= m_desc->m_unk0x54;
		if (vertices->VTable0x04(0, 0, 1, 0) == 1) {
			char* out = (char*) vertices->VTable0x38(0) + vertices->VTable0x3c();
			int stride = vertices->VTable0x2c();
			int n = m_desc->m_numPoints;
			Vector* point = m_unk0x610;
			if (0 < n) {
				do {
					*(float*) out = point->m_x + m_unk0x790.m_x;
					*(float*) (out + 4) = m_unk0x790.m_y + point->m_y;
					*(float*) (out + 8) = point->m_z + m_unk0x790.m_z;
					out += stride;
					*(float*) out = point->m_x - m_unk0x790.m_x;
					*(float*) (out + 4) = point->m_y - m_unk0x790.m_y;
					*(float*) (out + 8) = point->m_z - m_unk0x790.m_z;
					out += stride;
					*(float*) out = point->m_x + m_unk0x79c.m_x;
					*(float*) (out + 4) = m_unk0x79c.m_y + point->m_y;
					*(float*) (out + 8) = point->m_z + m_unk0x79c.m_z;
					out += stride;
					*(float*) out = point->m_x - m_unk0x79c.m_x;
					*(float*) (out + 4) = point->m_y - m_unk0x79c.m_y;
					*(float*) (out + 8) = point->m_z - m_unk0x79c.m_z;
					out += stride;
					point++;
					n--;
				} while (n != 0);
			}

			vertices->VTable0x08(1);
		}

		m_unk0x7c4 = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4fd580
void cLightningThread::Render()
{
	if (gpCurrentCamera->m_unk0x270[0].FUN_inline_IsVisible(&m_unk0x7a8, m_unk0x7b4)) {
		FUN_004fd400();
		cLightningRenderer* renderer = (cLightningRenderer*) gpRenderer;
		renderer->VTable0x4c(m_unk0x7c8);
	}
}

// FUNCTION: LEGORACERS2 0x4fd600
void cLightningThread::Shutdown()
{
	cRenderGroup* mesh = m_unk0x7c8;
	if (mesh) {
		delete mesh;
		m_unk0x7c8 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4fd630
cLightning::cLightning(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	m_desc = *(sLightningDesc*) p_desc;
}

// A colour value of the material description, built as a temporary and copied as one block.
struct sLightningColour : public sMaterialColourValue {
	sLightningColour(float p_r, float p_g, float p_b, float p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
};

// FUNCTION: LEGORACERS2 0x4fd730
void cLightning::InitialiseObject()
{
	int i = 0;
	sMaterialInfo material;

	cObject::InitialiseObject();

	material.m_diffuse = sLightningColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_ambient = sLightningColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_specular = sLightningColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_emissive = sLightningColour(1.0f, 1.0f, 1.0f, 1.0f);
	material.m_power = 0.0f;
	material.m_unk0x44 = 0.0f;
	material.m_unk0x48 = 4;
	m_unk0x20b4 = 1;
	m_unk0x20a8 = ((cRenderer*) gpRenderer)->LoadMaterial(&material, 0);
	m_unk0x20ac = ((cLightningRenderer*) gpRenderer)
					  ->LoadTexture("game data\\common\\textures\\lightning.tga", 0, -1, 1, 1);
	m_unk0x20b0 = ((cLightningRenderer*) gpRenderer)
					  ->LoadTexture("game data\\common\\effects\\common\\textures\\flares\\big_flare.tga", 0, -1, 1, 1);

	Vector delta = m_desc.m_end;
	delta.m_x -= m_desc.m_start.m_x;
	delta.m_y -= m_desc.m_start.m_y;
	delta.m_z -= m_desc.m_start.m_z;
	if (delta.m_x * delta.m_x + (delta.m_y * delta.m_y + delta.m_z * delta.m_z) < 0.001f) {
		m_desc.m_end = m_desc.m_start;
		m_desc.m_end += FUN_inline_Vec3(1.0f, 0.0f, 0.0f); // y / z self-copies in the original (L3m)
	}

	for (; i < 2; i++) {
		m_unk0x20b8[i] = g_unk0x67a318.GetParticle();
		if (m_unk0x20b8[i]) {
			Vector* pos = &m_unk0x20b8[i]->m_unk0x10;
			*pos = i == 0 ? m_desc.m_start : m_desc.m_end;
			m_unk0x20b8[i]->m_unk0x20 = sUnk0x67a318Tex(m_unk0x20b0, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
			m_unk0x20b8[i]->FUN_inline_SetSize(m_desc.m_unk0x6c, m_desc.m_unk0x6c);
			m_unk0x20b8[i]->m_unk0x48 = 4;
			*(float*) &m_unk0x20b8[i]->m_unk0x44 = -0.01f;
		}
	}

	for (i = 0; i < m_desc.m_numBolts; i++) {
		m_unk0x058[i].Initialise(&m_desc, m_unk0x20a8, m_unk0x20ac);
	}

	UpdateObject(0.0f);
}

// FUNCTION: LEGORACERS2 0x4fda30
int cLightning::UpdateObject(float p_time)
{
	// Named intermediates (r, bolt, nd, chance): they compile to the same code but set the RNG imul
	// operand tie (matching_rules X15); the dead-local padding they replace was match-only.
	float random01 = FUN_inline_Random01();
	float scale = (random01 * m_desc.m_unk0x6c) + m_desc.m_unk0x6c;
	int i = 0;
	if (0 < m_desc.m_numBolts) {
		do {
			cLightningThread* bolt = &m_unk0x058[i];
			bolt->Update();
			i++;
		} while (i < m_desc.m_numBolts);
	}

	cParticle** node = m_unk0x20b8;
	int n = 2;
	do {
		cParticle* nd = *node;
		if (nd) {
			nd->FUN_inline_SetSize(scale, scale);
		}

		node++;
		n--;
	} while (n);

	if (m_desc.m_unk0x68 != 1.0f) {
		float chance = FUN_inline_Random01();
		if (chance < m_desc.m_unk0x68) {
			m_unk0x20b4 ^= 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4fdb20
void cLightning::Render()
{
	if (m_unk0x20b4) {
		if (m_unk0x20b8[0]) {
			cLightningRenderer* renderer = (cLightningRenderer*) gpRenderer;
			int dist = ((cRenderer*) gpRenderer)->FUN_004bdf00(&m_desc.m_start);
			renderer = (cLightningRenderer*) gpRenderer;
			renderer->m_unk0x7c->VTable0x00(5, 0, this, dist);
		}

		// A second test of the same particle (not nested in the first): the start address is
		// computed again for this call (nesting lets c2 keep it in a register across both).
		if (m_unk0x20b8[0]) {
			cLightningRenderer* renderer = (cLightningRenderer*) gpRenderer;
			int dist = ((cRenderer*) gpRenderer)->FUN_004bdf00(&m_desc.m_start);
			renderer = (cLightningRenderer*) gpRenderer;
			renderer->m_unk0x7c->VTable0x00(2, 0, m_unk0x20b8[0], dist);
		}

		if (m_unk0x20b8[1]) {
			cLightningRenderer* renderer = (cLightningRenderer*) gpRenderer;
			int dist = ((cRenderer*) gpRenderer)->FUN_004bdf00(&m_desc.m_end);
			renderer = (cLightningRenderer*) gpRenderer;
			renderer->m_unk0x7c->VTable0x00(2, 0, m_unk0x20b8[1], dist);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4fdbd0
void cLightning::RenderDirectly(int p_a)
{
	cLightningRenderer* renderer = (cLightningRenderer*) gpRenderer;
	renderer->VTable0x34();
	int i = 0;
	if (0 < m_desc.m_numBolts) {
		do {
			m_unk0x058[i].Render();
			i++;
		} while (i < m_desc.m_numBolts);
	}
}

// FUNCTION: LEGORACERS2 0x4fdc10
void cLightning::ShutDownObject()
{
	for (int i = m_desc.m_numBolts - 1; i >= 0; i--) {
		m_unk0x058[i].Shutdown();
	}

	if (m_unk0x20b8[1]) {
		g_unk0x67a318.FreeParticle(m_unk0x20b8[1]);
	}

	if (m_unk0x20b8[0]) {
		g_unk0x67a318.FreeParticle(m_unk0x20b8[0]);
	}

	cLightningRenderer* renderer = (cLightningRenderer*) gpRenderer;
	renderer->UnloadTexture(m_unk0x20b0, 1);
	renderer = (cLightningRenderer*) gpRenderer;
	renderer->UnloadTexture(m_unk0x20ac, 1);
	renderer = (cLightningRenderer*) gpRenderer;
	renderer->UnloadMaterial(m_unk0x20a8);
	cObject::ShutDownObject();
}

// GLOBAL: LEGORACERS2 0x6f99d0
cRegisterLightning g_lightningFactory = cRegisterLightning("cLightning");

// GLOBAL: LEGORACERS2 0x54b974
cObjectFactory* g_unk0x54b974 = &g_lightningFactory;

