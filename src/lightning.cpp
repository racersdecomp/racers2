#include "maths.h"
#include "lightning.h"

#include "bezier.h"
#include "memmanager.h"
#include "random.h"
#include <math.h>

// This unit's pi in .rdata (maths.h g_pi as emitted here); match-only name so reccmp pairs it (rule D3).
// GLOBAL: LEGORACERS2 0x537238
static const float c_pi = 3.1415927f;

// One compilation unit (0x4fc750 - 0x4fdd10): cLightning. It opens with the maths.h initialiser
// (0x4fc750 jmp -> 0x4fc760, copy of g_twoPi at 0x6f9a50), not annotated. 0x4fce50 is the
// compiler-generated destructor of the static control-point array in FUN_004fcba0 (an empty
// function), and 0x4fdcb0 (jmp) / 0x4fdcc0 is the static initialiser of g_lightningFactory.

// The eight control points of the random Bezier curve (static of FUN_004fcba0, 0x6f99f0, guard
// bit 0 at 0x6f99ec). The empty destructor is what makes the compiler register 0x4fce50 with atexit.
struct sLightningControlPoints {
	~sLightningControlPoints() {}

	sVec3 m_points[8];
};

struct sLightningTexture {
	int m_texture;
	float m_uv[4];
};

inline float FUN_inline_Random01()
{
	return FUN_004b99b0()->m_float1.FUN_inline_Next() - 1.0f;
}

// Length of a vector from its components (by value: the original loads z, y, x and squares them on the FPU stack).
inline float FUN_inline_BoltLength(float p_x, float p_y, float p_z)
{
	return (float) sqrt((p_x * p_x + p_y * p_y) + p_z * p_z);
}

#define BOLT_MAX(a, b) ((a) > (b) ? (a) : (b))

// The same of a vector passed by reference: the original reloads the components through the pointer (the
// reference is a pointer the optimiser cannot see through, so nothing is forwarded from earlier stores).
inline float FUN_inline_BoltLengthV(const sVec3& p_v)
{
	return FUN_inline_BoltLength(p_v.m_x, p_v.m_y, p_v.m_z);
}

// One matrix element from a by-value float (the original copies each element through the FPU, in order).
inline void FUN_inline_BoltSet(float& p_out, float p_v)
{
	p_out = p_v;
}

// A matrix column from a vector passed by reference.
inline void FUN_inline_BoltColumn(sMatrix33& p_m, int p_col, const sVec3& p_v)
{
	FUN_inline_BoltSet(p_m.m_m[0][p_col], p_v.m_x);
	FUN_inline_BoltSet(p_m.m_m[1][p_col], p_v.m_y);
	FUN_inline_BoltSet(p_m.m_m[2][p_col], p_v.m_z);
}

// The wave's offset of one bolt point: (base + in) * wave. The base is a vector (x, 0, 0) whose constant
// components fold away; the float argument stays on the FPU stack over the three products.
inline void FUN_inline_BoltOffset(sVec3& p_out, const sVec3& p_in, const sVec3& p_base, float p_wave)
{
	p_out.m_x = (p_base.m_x + p_in.m_x) * p_wave;
	p_out.m_y = (p_base.m_y + p_in.m_y) * p_wave;
	p_out.m_z = (p_base.m_z + p_in.m_z) * p_wave;
}

// Mesh set-up accessors (as in watercourse.cpp / sea.cpp: inline members of the mesh in the original).
static inline void FUN_inline_SetVertices(sModelMesh* p_mesh, cVertexBufferView* p_vertices)
{
	p_mesh->m_unk0x0c = p_vertices;
}

static inline void FUN_inline_SetIndices(sModelMesh* p_mesh, cIndexBufferView* p_indices)
{
	p_mesh->m_unk0x10 = p_indices;
}

static inline cVertexBufferView* FUN_inline_GetVertices(sModelMesh* p_mesh)
{
	return p_mesh->m_unk0x0c;
}

static inline cIndexBufferView* FUN_inline_GetIndices(sModelMesh* p_mesh)
{
	return p_mesh->m_unk0x10;
}

static inline void FUN_inline_SetNumPrims(sModelMesh* p_mesh, int p_count)
{
	p_mesh->m_unk0x00 = (short) p_count;
}

static inline void FUN_inline_SetNumVertices(sModelMesh* p_mesh, int p_count)
{
	p_mesh->m_unk0x02 = (short) p_count;
}

static inline void FUN_inline_SetMaterial(sModelMesh* p_mesh, int p_material)
{
	p_mesh->m_unk0x04 = (short) p_material;
}

static inline void FUN_inline_SetFlag(sModelMesh* p_mesh, int p_flag)
{
	p_mesh->m_unk0x06 |= p_flag;
}

static inline void FUN_inline_ResetLayers(sModelMeshLayers* p_layers, unsigned char p_unk)
{
	p_layers->m_mask = 0;
	p_layers->m_count = 0;
	p_layers->m_unk0x07 = p_unk;
}

static inline void FUN_inline_AddLayer(sModelMeshLayers* p_layers, int p_id, int p_texture, unsigned char p_a, unsigned char p_b)
{
	if (p_layers->m_count < 4) {
		sUnk0x08* layer = &p_layers->m_layers[p_layers->m_count++];
		layer->m_unk0x00 = p_id;
		layer->m_unk0x04.m_unk0x00 = p_texture;
		layer->m_unk0x04.m_unk0x02 = p_a;
		layer->m_unk0x04.m_unk0x03 = p_b;
		p_layers->m_mask |= 1 << p_id;
	}
}

// FUNCTION: LEGORACERS2 0x4fc770
void cLightningBolt::FUN_004fc770(sLightningDesc* p_desc, int p_material, int p_texture)
{
	m_desc = p_desc;

	cRandom* random = FUN_004b99b0();
	float twoPi = c_pi + c_pi;
	m_unk0x7b8 = (random->m_float1.FUN_inline_Next() - 1.0f) * twoPi;
	m_unk0x7bc = c_pi * 0.016666668f;

	random = FUN_004b99b0();
	float r = random->m_float1.FUN_inline_Next() - 1.0f;
	m_unk0x7c0 = ((r + r + 1.0f) * c_pi) / (float) m_desc->m_numPoints;

	cLightningRenderer* renderer;
	int i;
	sModelMesh* mesh = new sModelMesh;
	m_unk0x7c8 = mesh;
	m_unk0x7d0 = m_desc->m_numPoints << 2;
	m_unk0x7cc = m_desc->m_numPoints * 4 - 4;
	int indexCount = m_unk0x7cc * 3;
	FUN_inline_SetMaterial(mesh, p_material);
	FUN_inline_SetNumPrims(m_unk0x7c8, m_unk0x7cc);
	FUN_inline_SetNumVertices(m_unk0x7c8, m_unk0x7d0);

	renderer = (cLightningRenderer*) g_unk0x549dfc;
	FUN_inline_SetVertices(m_unk0x7c8, (cVertexBufferView*) renderer->VTable0x44(9, m_unk0x7d0, 1, 1));
	renderer = (cLightningRenderer*) g_unk0x549dfc;
	FUN_inline_SetIndices(m_unk0x7c8, renderer->VTable0x100(0, indexCount));
	FUN_inline_SetFlag(m_unk0x7c8, 0x20);
	FUN_inline_ResetLayers(&m_unk0x7c8->m_layers, 1);
	FUN_inline_AddLayer(&m_unk0x7c8->m_layers, 0, p_texture, 0, 3);

	i = 0;
	cIndexBufferView* indexBuffer = FUN_inline_GetIndices(m_unk0x7c8);
	if (indexBuffer->VTable0x04(0, 0, 1) == 1) {
		int bytes = indexCount * 2;
		short* indices = (short*) cMemManager::GetInstance()->FUN_004a40d0(bytes, "Temp indices");
		short* p = indices;
		if (0 < (m_unk0x7cc & ~3)) {
			do {
				int base = i * 4;
				*p++ = (short) base;
				*p++ = (short) (base + 1);
				*p++ = (short) (base + 5);
				*p++ = (short) base;
				*p++ = (short) (base + 5);
				*p++ = (short) (base + 4);
				*p++ = (short) (base + 3);
				*p++ = (short) (base + 2);
				*p++ = (short) (base + 6);
				*p++ = (short) (base + 3);
				*p++ = (short) (base + 6);
				*p++ = (short) (base + 7);
				i++;
			} while (i < (m_unk0x7cc >> 2));
		}

		FUN_inline_Memcpy(indexBuffer->m_unk0x14, indices, bytes);
		indexBuffer->m_unk0x14 = (short*) ((char*) indexBuffer->m_unk0x14 + bytes);
		cMemManager::GetInstance()->Free(indices);
		indexBuffer->VTable0x08(1, 1);
	}

	i = 0;
	cLightningVertexBuffer* vertices = (cLightningVertexBuffer*) FUN_inline_GetVertices(m_unk0x7c8);
	if (vertices->VTable0x04(0, 0, 1, 0) == 1) {
		vertices->VTable0x4c(0);
		if (0 < (m_unk0x7d0 & ~3)) {
			do {
				// match-only: each uv is its own temporary built in the argument list (orig: four slots)
				vertices->VTable0x90(0, &sVec2(0.0f, 0.0f));
				vertices->VTable0x50();
				vertices->VTable0x90(0, &sVec2(1.0f, 0.0f));
				vertices->VTable0x50();
				vertices->VTable0x90(0, &sVec2(0.0f, 1.0f));
				vertices->VTable0x50();
				vertices->VTable0x90(0, &sVec2(1.0f, 1.0f));
				vertices->VTable0x50();
				i++;
			} while (i < (m_unk0x7d0 >> 2));
		}

		vertices->VTable0x08(1);
		i = 0;
	}

	renderer = (cLightningRenderer*) g_unk0x549dfc;
	renderer->VTable0x48(m_unk0x7c8);
	m_unk0x7c4 = i;
	m_unk0x604 = FUN_inline_FloatToInt((float) (int) g_unk0x579140 * m_desc->m_unk0x60);
	m_unk0x608 = i;

	int n = 2;
	do {
		m_unk0x600 = i;
		FUN_004fcba0(1);
		n--;
	} while (n);
}

// FUNCTION: LEGORACERS2 0x4fcba0
void cLightningBolt::FUN_004fcba0(int p_init)
{
	if (m_unk0x600 != 0) {
		int i = 0;
		if (0 < m_desc->m_numPoints) {
			do {
				m_unk0x300[i].m_x += m_unk0x480[i].m_x;
				m_unk0x300[i].m_y += m_unk0x480[i].m_y;
				m_unk0x300[i].m_z += m_unk0x480[i].m_z;
				i++;
			} while (i < m_desc->m_numPoints);
		}

		m_unk0x600--;
		return;
	}

	float t = 0.0f;
	float step = 1.0f / (float) (m_desc->m_numPoints - 1);
	float invPeriod = 1.0f / (float) m_unk0x604;
	static sLightningControlPoints s_points;
	float extent = m_desc->m_unk0x5c;
	float half = extent * 0.5f;
	for (int k = 0; k < 8; k++) {
		s_points.m_points[k].m_x = FUN_inline_Random01() * extent - half;
		s_points.m_points[k].m_y = 0.0f;
		s_points.m_points[k].m_z = FUN_inline_Random01() * extent - half;
	}

	m_unk0x608 ^= 1;
	sVec3* newer = (sVec3*) ((char*) this + m_unk0x608 * 0x180);
	sVec3* older = (sVec3*) ((char*) this + (m_unk0x608 ^ 1) * 0x180);
	if (p_init == 1) {
		int i = 0;
		if (0 < m_desc->m_numPoints) {
			do {
				FUN_0050d890(s_points.m_points, 8, t, older);
				t += step;
				i++;
				older++;
			} while (i < m_desc->m_numPoints);
		}

		older = (sVec3*) ((char*) this + (m_unk0x608 ^ 1) * 0x180);
		t = 0.0f;
	}

	int i = 0;
	if (0 < m_desc->m_numPoints) {
		sVec3* vel = &m_unk0x480[0];
		do {
			FUN_0050d890(s_points.m_points, 8, t, newer);
			m_unk0x300[i].m_x = older->m_x;
			m_unk0x300[i].m_y = older->m_y;
			m_unk0x300[i].m_z = older->m_z;
			i++;
			vel->m_x = (newer->m_x - older->m_x) * invPeriod;
			vel->m_y = 0.0f;
			vel->m_z = (newer->m_z - older->m_z) * invPeriod;
			t += step;
			vel++;
			newer++;
			older++;
		} while (i < m_desc->m_numPoints);
	}

	m_unk0x600 = m_unk0x604;
}

// FUNCTION: LEGORACERS2 0x4fce60
int cLightningBolt::FUN_004fce60()
{
	float half = m_desc->m_unk0x64 * 0.5f;
	FUN_004fcba0(0);

	sLightningDesc* desc = m_desc;
	sVec3 step = desc->m_end;
	step -= desc->m_start;
	sVec3 dir = step;
	step *= 1.0f / (float) desc->m_numPoints;
	dir.FUN_004a4c80();

	desc = m_desc;
	sVec3 pos = desc->m_start;
	*(sVec3*) &m_unk0x610[0] = desc->m_start;
	*(sVec3*) &m_unk0x610[desc->m_numPoints - 1] = desc->m_end;

	int i = 1;
	if (1 < m_desc->m_numPoints - 1) {
		do {
			pos += step;
			{
				cRandom* r = FUN_004b99b0();
				float w = m_desc->m_unk0x64;
				m_unk0x610[i].m_x = ((r->m_float1.FUN_inline_Next() - 1.0f) * w + pos.m_x) - half;
			}
			{
				cRandom* r = FUN_004b99b0();
				float w = m_desc->m_unk0x64;
				m_unk0x610[i].m_y = ((r->m_float1.FUN_inline_Next() - 1.0f) * w + pos.m_y) - half;
			}
			{
				cRandom* r = FUN_004b99b0();
				float w = m_desc->m_unk0x64;
				m_unk0x610[i].m_z = ((r->m_float1.FUN_inline_Next() - 1.0f) * w + pos.m_z) - half;
			}
			i++;
		} while (i < m_desc->m_numPoints - 1);
	}

	// A vector that is not (nearly) parallel to the direction, to build the side vector from.
	sVec3 ref = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	if (FUN_inline_Abs(dir.m_z) > 0.9f) {
		ref = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
	}

	m_unk0x790.FUN_inline_Cross(ref, dir);
	m_unk0x790.FUN_004a4c80();
	m_unk0x79c.FUN_inline_Cross(m_unk0x790, dir);
	m_unk0x79c.FUN_004a4c80();

	FUN_inline_BoltColumn(m_unk0x7d4, 0, m_unk0x790);
	FUN_inline_BoltColumn(m_unk0x7d4, 1, dir);
	FUN_inline_BoltColumn(m_unk0x7d4, 2, m_unk0x79c);

	sVec3 offset;
	int phaseIndex = 0;
	int n = m_desc->m_numPoints;
	int phaseStep = 0x800000 / (n - 1);
	float phase = m_unk0x7b8;
	sVec3 base;
	base.m_x = m_desc->m_unk0x58;
	base.m_y = 0.0f;
	base.m_z = 0.0f;
	i = 0;
	if (0 < n) {
		do {
			if (g_sineTableReady == 0) {
				FUN_004a5e10(g_sineTable, 0x100);
				g_sineTableReady = 1;
			}

			float wave = (float) sin(phase) * g_sineTable[phaseIndex >> 16];
			phaseIndex += phaseStep;
			phase += m_unk0x7c0;
			FUN_inline_BoltOffset(offset, m_unk0x300[i], base, wave);
			offset.FUN_004a4e00(m_unk0x7d4);
			m_unk0x610[i] += offset;
			i++;
		} while (i < m_desc->m_numPoints);
	}

	desc = m_desc;
	m_unk0x7b8 = m_unk0x7bc + m_unk0x7b8;
	sVec3* centre = &m_unk0x7a8;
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
void cLightningBolt::FUN_004fd400()
{
	if (m_unk0x7c4 == 0) {
		float width = m_desc->m_unk0x54;
		cLightningVertexBuffer* vertices = (cLightningVertexBuffer*) m_unk0x7c8->m_unk0x0c;
		m_unk0x790.m_x = width * m_unk0x790.m_x;
		m_unk0x790.m_y = width * m_unk0x790.m_y;
		m_unk0x790.m_z = width * m_unk0x790.m_z;
		width = m_desc->m_unk0x54;
		m_unk0x79c.m_x = width * m_unk0x79c.m_x;
		m_unk0x79c.m_y = width * m_unk0x79c.m_y;
		m_unk0x79c.m_z = width * m_unk0x79c.m_z;
		if (vertices->VTable0x04(0, 0, 1, 0) == 1) {
			char* out = (char*) vertices->VTable0x38(0) + vertices->VTable0x3c();
			int stride = vertices->VTable0x2c();
			int n = m_desc->m_numPoints;
			sVec3* point = m_unk0x610;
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
void cLightningBolt::FUN_004fd580()
{
	if (g_unk0x679ef0->m_unk0x270[0].FUN_inline_IsVisible(&m_unk0x7a8, m_unk0x7b4)) {
		FUN_004fd400();
		cLightningRenderer* renderer = (cLightningRenderer*) g_unk0x549dfc;
		renderer->VTable0x4c(m_unk0x7c8);
	}
}

// FUNCTION: LEGORACERS2 0x4fd600
void cLightningBolt::FUN_004fd600()
{
	sModelMesh* mesh = m_unk0x7c8;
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
void cLightning::FUN_004a2f10()
{
	int i = 0;
	sMaterialInfo material;

	cObject::FUN_004a2f10();

	material.m_diffuse = sLightningColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_ambient = sLightningColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_specular = sLightningColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_emissive = sLightningColour(1.0f, 1.0f, 1.0f, 1.0f);
	material.m_power = 0.0f;
	material.m_unk0x44 = 0.0f;
	material.m_unk0x48 = 4;
	m_unk0x20b4 = 1;
	m_unk0x20a8 = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004c0770(&material, 0);
	m_unk0x20ac = ((cLightningRenderer*) g_unk0x549dfc)
					  ->FUN_004c0b70("game data\\common\\textures\\lightning.tga", 0, -1, 1, 1);
	m_unk0x20b0 = ((cLightningRenderer*) g_unk0x549dfc)
					  ->FUN_004c0b70("game data\\common\\effects\\common\\textures\\flares\\big_flare.tga", 0, -1, 1, 1);

	sVec3 delta = m_desc.m_end;
	delta.m_x -= m_desc.m_start.m_x;
	delta.m_y -= m_desc.m_start.m_y;
	delta.m_z -= m_desc.m_start.m_z;
	if (delta.m_x * delta.m_x + (delta.m_y * delta.m_y + delta.m_z * delta.m_z) < 0.001f) {
		m_desc.m_end = m_desc.m_start;
		m_desc.m_end += FUN_inline_Vec3(1.0f, 0.0f, 0.0f); // y / z self-copies in the original (L3m)
	}

	for (; i < 2; i++) {
		m_unk0x20b8[i] = g_unk0x67a318.FUN_004bd4f0();
		if (m_unk0x20b8[i]) {
			sVec3* pos = &m_unk0x20b8[i]->m_unk0x10;
			*pos = i == 0 ? m_desc.m_start : m_desc.m_end;
			m_unk0x20b8[i]->m_unk0x20 = sUnk0x67a318Tex(m_unk0x20b0, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
			m_unk0x20b8[i]->FUN_inline_SetSize(m_desc.m_unk0x6c, m_desc.m_unk0x6c);
			m_unk0x20b8[i]->m_unk0x48 = 4;
			*(float*) &m_unk0x20b8[i]->m_unk0x44 = -0.01f;
		}
	}

	for (i = 0; i < m_desc.m_numBolts; i++) {
		m_unk0x058[i].FUN_004fc770(&m_desc, m_unk0x20a8, m_unk0x20ac);
	}

	VTable0x18(0.0f);
}

// FUNCTION: LEGORACERS2 0x4fda30
int cLightning::VTable0x18(float p_time)
{
	// Named intermediates (r, bolt, nd, chance): they compile to the same code but set the RNG imul
	// operand tie (matching_rules X15); the dead-local padding they replace was match-only.
	float r = FUN_inline_Random01();
	float scale = (r * m_desc.m_unk0x6c) + m_desc.m_unk0x6c;
	int i = 0;
	if (0 < m_desc.m_numBolts) {
		do {
			cLightningBolt* bolt = &m_unk0x058[i];
			bolt->FUN_004fce60();
			i++;
		} while (i < m_desc.m_numBolts);
	}

	sUnk0x67a318Node** node = m_unk0x20b8;
	int n = 2;
	do {
		sUnk0x67a318Node* nd = *node;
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
void cLightning::FUN_004aa790()
{
	if (m_unk0x20b4) {
		if (m_unk0x20b8[0]) {
			cLightningRenderer* renderer = (cLightningRenderer*) g_unk0x549dfc;
			int dist = renderer->FUN_004bdf00(&m_desc.m_start);
			renderer = (cLightningRenderer*) g_unk0x549dfc;
			renderer->m_unk0x7c->VTable0x00(5, 0, this, dist);
			if (m_unk0x20b8[0]) {
				renderer = (cLightningRenderer*) g_unk0x549dfc;
				dist = renderer->FUN_004bdf00(&m_desc.m_start);
				renderer = (cLightningRenderer*) g_unk0x549dfc;
				renderer->m_unk0x7c->VTable0x00(2, 0, m_unk0x20b8[0], dist);
			}
		}

		if (m_unk0x20b8[1]) {
			cLightningRenderer* renderer = (cLightningRenderer*) g_unk0x549dfc;
			int dist = renderer->FUN_004bdf00(&m_desc.m_end);
			renderer = (cLightningRenderer*) g_unk0x549dfc;
			renderer->m_unk0x7c->VTable0x00(2, 0, m_unk0x20b8[1], dist);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4fdbd0
void cLightning::VTable0x34(int p_a)
{
	cLightningRenderer* renderer = (cLightningRenderer*) g_unk0x549dfc;
	renderer->VTable0x34();
	int i = 0;
	if (0 < m_desc.m_numBolts) {
		do {
			m_unk0x058[i].FUN_004fd580();
			i++;
		} while (i < m_desc.m_numBolts);
	}
}

// FUNCTION: LEGORACERS2 0x4fdc10
void cLightning::FUN_004a2fe0()
{
	for (int i = m_desc.m_numBolts - 1; i >= 0; i--) {
		m_unk0x058[i].FUN_004fd600();
	}

	if (m_unk0x20b8[1]) {
		g_unk0x67a318.FUN_004bd590(m_unk0x20b8[1]);
	}

	if (m_unk0x20b8[0]) {
		g_unk0x67a318.FUN_004bd590(m_unk0x20b8[0]);
	}

	cLightningRenderer* renderer = (cLightningRenderer*) g_unk0x549dfc;
	renderer->FUN_004c0ee0(m_unk0x20b0, 1);
	renderer = (cLightningRenderer*) g_unk0x549dfc;
	renderer->FUN_004c0ee0(m_unk0x20ac, 1);
	renderer = (cLightningRenderer*) g_unk0x549dfc;
	renderer->FUN_004c1050(m_unk0x20a8);
	cObject::FUN_004a2fe0();
}

// GLOBAL: LEGORACERS2 0x6f99d0
cLightningFactory g_lightningFactory = cLightningFactory("cLightning");

// GLOBAL: LEGORACERS2 0x54b974
cObjectFactory* g_unk0x54b974 = &g_lightningFactory;

// FUNCTION: LEGORACERS2 0x4fdce0
cObject* cLightningFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cLightning(p_desc);
}
