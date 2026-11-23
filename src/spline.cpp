#define LR2_MODEL_UNIT // match-only: the original calls the cRenderGroup constructor out of line from array new (see model.cpp)
#include "speedconv.h"
#include "maths.h"
#include "spline.h"

#include <math.h>

#include "app.h"
#include "carbuilderwheel.h"
#include "vec3init.h"
#include "debug.h"
#include "memmanager.h"
#include "model.h"
#include "modelinstance.h"
#include "occlusion.h"
#include "asmmem.h"

// Static initialisers of this unit: 0x4d0b40/0x4d0b50 (2 pi, from maths.h), 0x4d0b60/0x4d0b70 (the factory),
// 0x4d0bd0/0x4d0be0 (g_splineBasis), 0x4d0c00/0x4d0c10 (g_splineIdentity), 0x4d0c60/0x4d0c70 (the
// model name). The unit ends at 0x4d2c90 with the occlusion unit's 2 pi pair.

// The vertex buffer of a model mesh, as far as this unit uses it (slots 0x04, 0x08, 0x10, 0x4c, 0x50,
// 0x78, 0x80, 0x90).
class cSplineVertexView {
public:
	virtual void V00() = 0;
	virtual int V04(int p_a, int p_b, int p_c, int p_d) = 0;
	virtual void V08(int p_a) = 0;
	virtual void V0c() = 0;
	virtual void V10(cSourceVertexBuffer* p_source, int p_offset) = 0;
	virtual void V14() = 0;
	virtual void V18() = 0;
	virtual void V1c() = 0;
	virtual void V20() = 0;
	virtual void V24() = 0;
	virtual void V28() = 0;
	virtual void V2c() = 0;
	virtual void V30() = 0;
	virtual void V34() = 0;
	virtual void V38() = 0;
	virtual void V3c() = 0;
	virtual void V40() = 0;
	virtual void V44() = 0;
	virtual void V48() = 0;
	virtual void V4c(int p_index) = 0;
	virtual void V50() = 0;
	virtual void V54() = 0;
	virtual void V58() = 0;
	virtual void V5c() = 0;
	virtual void V60() = 0;
	virtual void V64() = 0;
	virtual void V68() = 0;
	virtual void V6c() = 0;
	virtual void V70() = 0;
	virtual void V74() = 0;
	virtual void V78(const void* p_pos) = 0;
	virtual void V7c() = 0;
	virtual void V80(const void* p_normal) = 0;
	virtual void V84() = 0;
	virtual void V88() = 0;
	virtual void V8c() = 0;
	virtual void V90(int p_set, const void* p_uv) = 0;
};

class cSplineRenderer {
public:
	virtual void S00() = 0;
	virtual void S04() = 0;
	virtual void S08() = 0;
	virtual void S0c() = 0;
	virtual void S10() = 0;
	virtual void S14() = 0;
	virtual void S18() = 0;
	virtual void S1c() = 0;
	virtual void S20() = 0;
	virtual void S24() = 0;
	virtual void S28() = 0;
	virtual void S2c() = 0;
	virtual void S30() = 0;
	virtual void S34() = 0;
	virtual void S38() = 0;
	virtual void S3c() = 0;
	virtual void S40() = 0;
	virtual cSplineVertexView* S44(int p_a, int p_b, int p_c, int p_d) = 0;
	virtual void S48() = 0;
	virtual void S4c() = 0;
	virtual void S50() = 0;
	virtual void S54() = 0;
	virtual void S58() = 0;
	virtual void S5c() = 0;
	virtual void S60() = 0;
	virtual void S64() = 0;
	virtual void S68() = 0;
	virtual void S6c() = 0;
	virtual void S70() = 0;
	virtual void S74() = 0;
	virtual void S78() = 0;
	virtual void S7c() = 0;
	virtual void S80() = 0;
	virtual void S84() = 0;
	virtual void S88() = 0;
	virtual void S8c() = 0;
	virtual void S90() = 0;
	virtual void S94() = 0;
	virtual void S98() = 0;
	virtual void S9c() = 0;
	virtual void Sa0() = 0;
	virtual void Sa4() = 0;
	virtual void Sa8() = 0;
	virtual void Sac() = 0;
	virtual void Sb0() = 0;
	virtual void Sb4() = 0;
	virtual void Sb8() = 0;
	virtual void Sbc() = 0;
	virtual void Sc0() = 0;
	virtual void Sc4() = 0;
	virtual void Sc8() = 0;
	virtual void Scc() = 0;
	virtual void Sd0() = 0;
	virtual void Sd4() = 0;
	virtual void Sd8() = 0;
	virtual void Sdc() = 0;
	virtual void Se0() = 0;
	virtual void Se4() = 0;
	virtual void Se8() = 0;
	virtual void Sec() = 0;
	virtual void Sf0() = 0;
	virtual void Sf4() = 0;
	virtual void Sf8() = 0;
	virtual void Sfc() = 0;
	virtual cIndexBufferView* S100(int p_a, int p_b) = 0;
};


// 4 equal bytes copied as one dword.
struct sSplineColour {
	sSplineColour(unsigned char p_v)
	{
		m_c[0] = p_v;
		m_c[1] = p_v;
		m_c[2] = p_v;
		m_c[3] = p_v;
	}

	unsigned char m_c[4];
};

extern sVec3Init g_unk0x6e4e20;
extern sVec3Init g_unk0x6e4e58nx;

// The spline points as the constructor allocates them: new[] of an inline default constructor (the orig's
// null test + `xor eax, eax` arm and the `i <= count - 1` loop are the vector-new expansion).
struct sSplinePointNew : public sSplinePoint {
	sSplinePointNew()
	{
		m_pos = g_unk0x6e4e20;
		m_up = g_unk0x6e4e58nx;
		m_flags = 0;
	}
};

// GLOBAL: LEGORACERS2 0x67b7a8
cRegisterSpline g_splineFactory = cRegisterSpline("cSpline");

// GLOBAL: LEGORACERS2 0x54ab28
cObjectFactory* g_unk0x54ab28 = &g_splineFactory;

// GLOBAL: LEGORACERS2 0x67b798
short g_unk0x67b798; // material of the path model

// GLOBAL: LEGORACERS2 0x67b7c4
short g_unk0x67b7c4; // arrow texture

// FUNCTION: LEGORACERS2 0x4d0b90
cObject* cRegisterSpline::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cSpline(p_desc);
}

// The initialisers 0x4d0be0 / 0x4d0c10 / 0x4d0c70 follow the factory function.
// GLOBAL: LEGORACERS2 0x67b710
cCubicSpline g_splineBasis(3, 1.2f);

struct sSplineIdentity : public Quaternion {
	sSplineIdentity()
	{
		Vector zero;
		zero.m_x = 0.0f;
		zero.m_y = 0.0f;
		zero.m_z = 0.0f;
		m_x = zero.m_x;
		m_y = zero.m_y;
		m_z = zero.m_z;
		m_w = 1.0f;
	}
};

// GLOBAL: LEGORACERS2 0x67b700
sSplineIdentity g_splineIdentity;

// GLOBAL: LEGORACERS2 0x67b7c8
sFileName g_splineModelName = sFileName("Game Data\\Editor Only\\Control Point\\Models\\1 meter white diamond.MD2");

// FUNCTION: LEGORACERS2 0x4d0c80
cSpline::cSpline(sObjectDesc* p_desc)
	: cObject(7, p_desc, 0), m_points(0), m_closed(((sSplineDescView*) p_desc)->m_closed),
	  m_count(((sSplineDescView*) p_desc)->m_count), m_tension(((sSplineDescView*) p_desc)->m_tension),
	  m_unk0x6c(m_unk0x70 = -1), m_model(0) // match-only: chained -1 gives the orig's 0x70-then-0x6c store order
{
	// members in the init list: the orig stores the vptr after them
	sSplineDescView* desc = (sSplineDescView*) p_desc;
	int count = m_count;

	m_points = new sSplinePointNew[count];
	m_basis = new cCubicSpline(3, m_tension);
	for (int i = 0; i < m_count; i++) {
		m_points[i] = desc->m_points[i];
	}

	CalculateSplineLength();
	if (GetApp()->VTable0x14()) {
		if (m_count < 2) {
			Fatal("Not enough control points");
		}

		Vector zero;
		zero.m_x = 0;
		zero.m_y = 0;
		zero.m_z = 0;
		CreateRenderObject((char*) &g_splineModelName, &zero.m_x, &g_splineIdentity.m_x, 1);
		cModel* model = new cModel;
		m_model = model;
		FUN_004d2670(model);
		m_unk0x48->m_unk0x08 = m_model;
	}
}

// FUNCTION: LEGORACERS2 0x4d0e90
void cSpline::InitialiseObject()
{
	cObject::InitialiseObject();
	for (int i = 0; i < m_count; i++) {
		m_points[i] = ((sSplineDescView*) m_desc)->m_points[i];
	}

	CalculateSplineLength();
	m_unk0x70 = -1;
	m_unk0x6c = -1;
}

// SYNTHETIC: LEGORACERS2 0x4d0e70
// cSpline::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4d0ee0
cSpline::~cSpline()
{
	if (GetApp()->VTable0x14() && m_unk0x48) {
		m_unk0x48->ShutDown();
		DeleteRenderObject();
		g_renderer->UnloadMaterial(g_unk0x67b798);
		g_renderer->UnloadTexture(g_unk0x67b7c4, 1);
	}

	operator delete(m_basis);
	operator delete(m_points);
}

// p_out += p_v * p_s, without a temporary.
static inline void FUN_inline_AddScaled(Vector& p_out, const Vector& p_v, float p_s)
{
	p_out.m_x = p_s * p_v.m_x + p_out.m_x;
	p_out.m_y = p_s * p_v.m_y + p_out.m_y;
	p_out.m_z = p_s * p_v.m_z + p_out.m_z;
}

// FUNCTION: LEGORACERS2 0x4d0f60
void cSpline::GetPoint(Vector* p_out, int p_index, float p_t)
{
	int next = p_index + 1;
	if (next >= m_count) {
		if (m_closed != 0) {
			next = 0;
		}
		else {
			next = m_count - 1;
		}
	}

	if (m_points[p_index].m_flags & 1) {
		*p_out = m_points[next].m_pos;
		*p_out -= m_points[p_index].m_pos;
		*p_out *= p_t;
		*p_out += m_points[p_index].m_pos;
		return;
	}

	int prev;
	if (p_index > 0) {
		prev = p_index - 1;
	}
	else if (m_closed != 0) {
		prev = m_count - 1;
	}
	else {
		prev = 0;
	}

	int next2 = next + 1;
	if (next2 >= m_count) {
		if (m_closed != 0) {
			next2 = 0;
		}
		else {
			next2 = m_count - 1;
		}
	}

	float* b = m_basis->m_m;
	float w0 = b[0];
	float w1 = b[4];
	float w2 = b[8];
	float w3 = b[12];
	if (p_t != 0.0f) {
		float t2 = p_t * p_t;
		float t3 = t2 * p_t;
		w0 = t3 * b[3] + t2 * b[2] + p_t * b[1] + w0;
		w1 = t3 * b[7] + t2 * b[6] + p_t * b[5] + w1;
		w2 = t3 * b[11] + t2 * b[10] + p_t * b[9] + w2;
		w3 = t3 * b[15] + t2 * b[14] + p_t * b[13] + w3;
	}

	*p_out = m_points[prev].m_pos;
	*p_out *= w0;
	FUN_inline_AddScaled(*p_out, m_points[p_index].m_pos, w1);
	FUN_inline_AddScaled(*p_out, m_points[next].m_pos, w2);
	FUN_inline_AddScaled(*p_out, m_points[next2].m_pos, w3);
}

// FUNCTION: LEGORACERS2 0x4d11c0
void cSpline::GetDirection(Vector* p_out, int p_index, float p_t)
{
	int next = p_index + 1;
	if (next >= m_count) {
		if (m_closed != 0) {
			next = 0;
		}
		else {
			next = m_count - 1;
		}
	}

	if (m_points[p_index].m_flags & 1) {
		*p_out = m_points[next].m_pos;
		*p_out -= m_points[p_index].m_pos;
		return;
	}

	int prev;
	if (p_index > 0) {
		prev = p_index - 1;
	}
	else if (m_closed != 0) {
		prev = m_count - 1;
	}
	else {
		prev = 0;
	}

	int next2 = next + 1;
	if (next2 >= m_count) {
		if (m_closed != 0) {
			next2 = 0;
		}
		else {
			next2 = m_count - 1;
		}
	}

	float t2 = p_t * p_t;
	float w0 = t2 * m_basis->m_d[3] + p_t * m_basis->m_d[2] + m_basis->m_d[1];
	float w1 = t2 * m_basis->m_d[7] + p_t * m_basis->m_d[6] + m_basis->m_d[5];
	float w2 = t2 * m_basis->m_d[11] + p_t * m_basis->m_d[10] + m_basis->m_d[9];
	float w3 = t2 * m_basis->m_d[15] + p_t * m_basis->m_d[14] + m_basis->m_d[13];
	*p_out = m_points[prev].m_pos;
	*p_out *= w0;
	FUN_inline_AddScaled(*p_out, m_points[p_index].m_pos, w1);
	FUN_inline_AddScaled(*p_out, m_points[next].m_pos, w2);
	FUN_inline_AddScaled(*p_out, m_points[next2].m_pos, w3);
}

// FUNCTION: LEGORACERS2 0x4d1390
void cSpline::GetNormal(Vector* p_out, int p_index, float p_t)
{
	int next = p_index + 1;
	if (next >= m_count) {
		if (m_closed != 0) {
			next = 0;
		}
		else {
			next = m_count - 1;
		}
	}

	if (m_points[p_index].m_flags & 1) {
		*p_out = m_points[next].m_up;
		*p_out -= m_points[p_index].m_up;
		*p_out *= p_t;
		*p_out += m_points[p_index].m_up;
		return;
	}

	int prev;
	if (p_index > 0) {
		prev = p_index - 1;
	}
	else if (m_closed != 0) {
		prev = m_count - 1;
	}
	else {
		prev = 0;
	}

	int next2 = next + 1;
	if (next2 >= m_count) {
		if (m_closed != 0) {
			next2 = 0;
		}
		else {
			next2 = m_count - 1;
		}
	}

	float t2 = p_t;
	t2 *= p_t;
	float* b = m_basis->m_m;
	float t3 = t2;
	t3 *= p_t;
	float w0 = t3 * b[3] + t2 * b[2] + p_t * b[1] + b[0];
	float w1 = t3 * b[7] + t2 * b[6] + p_t * b[5] + b[4];
	float w2 = t3 * b[11] + t2 * b[10] + p_t * b[9] + b[8];
	float w3 = t3 * b[15] + t2 * b[14] + p_t * b[13] + b[12];
	*p_out = m_points[prev].m_up;
	*p_out *= w0;
	FUN_inline_AddScaled(*p_out, m_points[p_index].m_up, w1);
	FUN_inline_AddScaled(*p_out, m_points[next].m_up, w2);
	FUN_inline_AddScaled(*p_out, m_points[next2].m_up, w3);
}

// FUNCTION: LEGORACERS2 0x4d15e0
cCubicSpline::cCubicSpline(int p_type, float p_param)
	: m_param(p_param), m_type(p_type)
{
	CreateBasisMatrix();
}

// FUNCTION: LEGORACERS2 0x4d1610
void cCubicSpline::CreateBasisMatrix()
{
	switch (m_type) {
	case 1:
		m_m[0] = 0.166667f;
		m_m[1] = -0.5f;
		m_m[2] = 0.5f;
		m_m[3] = -0.166667f;
		m_m[4] = 0.666667f;
		m_m[5] = 0.0f;
		m_m[6] = -1.0f;
		m_m[7] = 0.5f;
		m_m[8] = 0.166667f;
		m_m[9] = 0.5f;
		m_m[10] = 0.5f;
		m_m[11] = -0.5f;
		m_m[12] = 0.0f;
		m_m[13] = 0.0f;
		m_m[14] = 0.5f;
		m_m[15] = 0.166667f;
		break;
	case 2:
		m_m[0] = 0.0f;
		m_m[1] = -0.5f;
		m_m[2] = 1.0f;
		m_m[3] = -0.5f;
		m_m[4] = 1.0f;
		m_m[5] = 0.0f;
		m_m[6] = -2.5f;
		m_m[7] = 1.5f;
		m_m[8] = 0.0f;
		m_m[9] = 0.5f;
		m_m[10] = 2.0f;
		m_m[11] = -1.5f;
		m_m[12] = 0.0f;
		m_m[13] = 0.0f;
		m_m[14] = -0.5f;
		m_m[15] = 0.5f;
		break;
	case 4:
		m_m[0] = 1.0f;
		m_m[1] = -3.0f;
		m_m[2] = 3.0f;
		m_m[3] = -1.0f;
		m_m[4] = 0.0f;
		m_m[5] = 3.0f;
		m_m[6] = -6.0f;
		m_m[7] = 3.0f;
		m_m[8] = 0.0f;
		m_m[9] = 0.0f;
		m_m[10] = 3.0f;
		m_m[11] = -3.0f;
		m_m[12] = 0.0f;
		m_m[13] = 0.0f;
		m_m[14] = 0.0f;
		m_m[15] = 1.0f;
		break;
	default: {
		float scale = m_param;
		m_m[0] = 0.0f;
		m_m[1] = -1.0f / scale;
		m_m[2] = 2.0f / scale;
		m_m[3] = -1.0f / scale;
		m_m[4] = 1.0f;
		m_m[5] = 0.0f;
		m_m[6] = 1.0f / scale - 3.0f;
		m_m[7] = 2.0f - 1.0f / scale;
		m_m[8] = 0.0f;
		m_m[9] = 1.0f / scale;
		m_m[10] = 3.0f - 2.0f / scale;
		m_m[11] = 1.0f / scale - 2.0f;
		m_m[12] = 0.0f;
		m_m[13] = 0.0f;
		m_m[14] = -1.0f / scale;
		m_m[15] = 1.0f / scale;
		break;
	}
	}

	FUN_004d17d0();
}

// FUNCTION: LEGORACERS2 0x4d17d0
void cCubicSpline::FUN_004d17d0()
{
	for (int i = 0; i < 16; i += 4) {
		m_d[i] = 0.0f;
		m_d[i + 1] = m_m[i + 1];
		m_d[i + 2] = m_m[i + 2] + m_m[i + 2];
		m_d[i + 3] = m_m[i + 3] * 3.0f;
	}
}

// FUNCTION: LEGORACERS2 0x4d1800
void FUN_004d1800(Vector* p_tangent, Vector* p_up)
{
	Vector saved = *p_up;
	Vector c;
	c.FUN_inline_Cross(*p_tangent, *p_up);
	p_up->FUN_inline_Cross(c, *p_tangent);
	if (p_up->FUN_inline_LengthSqZyx() != 0.0f) {
		p_up->FUN_004a4c80();
	}
	else {
		*p_up = saved;
	}
}

// FUNCTION: LEGORACERS2 0x4d18c0
void FUN_004d18c0(short* p_material, short* p_texture)
{
	sMaterialParams desc;
	desc.m_emissive = 1.0f;
	*(unsigned int*) &desc.m_diffuse = *(unsigned int*) &sSplineColour(0x2e);
	*(unsigned int*) &desc.m_ambient = *(unsigned int*) &sSplineColour(0xff);
	*(unsigned int*) &desc.m_specular = *(unsigned int*) &sSplineColour(0xff);
	desc.m_power = 0.2f;
	desc.m_opacity = 0.0f;
	desc.m_blend = 0;
	*p_material = ((cRenderer*) gpRenderer)->FUN_004be050(&desc, 1);
	sFileName unused;
	*p_texture = g_renderer->LoadTexture("Game Data\\Editor Only\\Common\\Textures\\Arrow.tga", 0, -1, 1, 1);
}

// FUNCTION: LEGORACERS2 0x4d1980
void cSpline::MakeSectionVertices(int* p_cursor, int p_index)
{
	for (int i = 1; i <= 8; i++) {
		float t = (float) i * 0.125f;
		Vector pos;
		Vector up;
		Vector tangent;
		GetPoint(&pos, p_index, t);
		GetNormal(&up, p_index, t);
		GetDirection(&tangent, p_index, t);
		FUN_004d1800(&tangent, &up);
		AddVerticesForCrossSection(p_cursor, &pos, &tangent, &up);
	}
}

// FUNCTION: LEGORACERS2 0x4d1a20
float cSpline::CalculateSplineLength()
{
	float total = 0.0f;
	int count = m_count;
	if (m_closed == 0) {
		count--;
	}

	for (int i = 0; i < count; i++) {
		total = CalculateCurveLength(i, 1.0f, 0.0f, 1) + total;
	}

	m_length = total;
	return total;
}

// FUNCTION: LEGORACERS2 0x4d1a70
float cSpline::FUN_004d1a70()
{
	float total = 0.0f;
	int count = m_count;
	if (m_closed == 0) {
		count--;
	}

	if (count > 0) {
		float* length = &m_points[0].m_length;
		do {
			total = total + *length;
			length += 8;
			count--;
		} while (count != 0);
	}

	return m_length = total;
}

// match-only: a member-wise copy through references; `other` then has several uses and is computed in the
// flag-test block before `test [point+0x1c],1` as in the original (a plain `pos = other->m_pos` forwards it into
// the arm). The original also copies pos through the stack before the first fld; this form still does not.
inline void FUN_inline_CopyVec3(Vector& p_dst, const Vector& p_src)
{
	p_dst.m_x = p_src.m_x;
	p_dst.m_y = p_src.m_y;
	p_dst.m_z = p_src.m_z;
}

// FUNCTION: LEGORACERS2 0x4d1aa0
float cSpline::CalculateCurveLength(int p_index, float p_t, float p_t0, int p_store)
{
	if (p_t == 0.0f) {
		if (p_store != 0) {
			m_points[p_index].m_length = 0.0f;
		}

		return 0.0f;
	}

	if (p_index != m_unk0x6c) {
		m_unk0x70 = -1;
	}

	m_unk0x6c = p_index;
	sSplinePoint* point = &m_points[p_index];
	Vector delta = point->m_pos;
	int next = p_index + 1;
	if (next >= m_count) {
		if (m_closed != 0) {
			next = 0;
		}
		else {
			next = m_count - 1;
		}
	}

	if (next == p_index) {
		if (p_store != 0) {
			point->m_length = 0.0f;
		}

		return 0.0f;
	}

	sSplinePoint* other = &m_points[next];
	Vector pos;
	if (point->m_flags & 1) {
		// A straight segment.
		FUN_inline_CopyVec3(pos, other->m_pos);
		pos -= delta;
		pos *= p_t;
		float length = (float) sqrt(pos.m_y * pos.m_y + (pos.m_z * pos.m_z + pos.m_x * pos.m_x));
		if (p_store != 0) {
			point->m_length = length;
		}

		return length;
	}

	// A curve: summed in steps, the steps of the last query are cached.
	const float k_step = 0.0625f; // match-only: a local const makes the static's initialiser dynamic (guard + immediate store)
	static float step = k_step;
	float total = 0.0f;
	float s = p_t0;
	pos = delta;
	int i = 0;
	int inRange = 1;
	if (p_t0 < p_t) {
		Vector* cache = m_cache;
		float* cacheLen = m_cacheLen;
		do {
			s = step + s;
			if (s > p_t) {
				inRange = 0;
				s = p_t;
			}

			if (i <= m_unk0x70 && inRange) {
				pos = *cache;
				total = total + *cacheLen;
			}
			else {
				Vector cur;
				GetPoint(&cur, p_index, s);
				delta = cur;
				delta -= pos;
				pos = cur;
				float seg = (float) sqrt(delta.m_y * delta.m_y + (delta.m_z * delta.m_z + delta.m_x * delta.m_x));
				total = seg + total;
				if (inRange) {
					*cache = cur;
					*cacheLen = seg;
					m_unk0x70 = i;
				}
			}

			i++;
			cache++;
			cacheLen++;
		} while (s < p_t);
	}

	if (p_store != 0) {
		m_points[p_index].m_length = total;
	}

	return total;
}

// FUNCTION: LEGORACERS2 0x4d1d90
float cSpline::GetPointAtDistance(Vector* p_out, float p_distance, int* p_index)
{
	float dist = p_distance;
	if (dist > m_length) {
		if (m_closed) {
			dist -= m_length;
		}
		else {
			dist = m_length;
		}
	}
	else if (dist < 0.0f) {
		if (m_closed) {
			dist += m_length;
		}
		else {
			dist = 0.0f;
		}
	}

	int count = m_count;
	float acc = 0.0f;
	int index = 0;
	if (m_closed == 0) {
		count--;
	}

	// The start of the found segment lives in p_distance: when the search is skipped the original
	// subtracts the parameter itself.
	while (acc <= dist) {
		p_distance = acc;
		acc += m_points[index].m_length;
		index++;
		if (index == count) {
			break;
		}
	}

	dist = dist - p_distance;
	index--;
	float invLength = 1.0f / m_points[index].m_length;
	float t = invLength * dist;
	float got = dist;
	float error = 0.0f;
	float high = dist + 0.01f;
	float previous;
	float older;
	for (int iteration = 0; iteration < 6; iteration++) {
		previous = error;
		error = dist - got;
		float next;
		if (iteration < 2) {
			next = error * invLength + t;
			older = t;
		}
		else {
			if (error == previous) {
				next = (older + t) * 0.5f;
			}
			else {
				float ratio = error / previous;
				next = (t - ratio * older) / (1.0f - ratio);
			}

			older = t;
		}

		t = next;
		if (t < 0.0f) {
			t = 0.0f;
		}
		else if (t > 1.0f) {
			t = 1.0f;
		}

		got = CalculateCurveLength(index, t, 0.0f, 0);
		if (got <= high && got >= dist - 0.01f) {
			break;
		}
	}

	GetPoint(p_out, index, t);
	*p_index = index;
	return t;
}

// FUNCTION: LEGORACERS2 0x4d1f70
void cSpline::FUN_004d1f70(int* p_cursor)
{
	Vector pos;
	Vector tangent;
	GetPoint(&pos, 0, 0.0f);
	GetDirection(&tangent, 0, 0.0f);
	AddVerticesForCrossSection(p_cursor, &pos, &tangent, &m_points[0].m_up);
}

// Vertex writers of the eight-vertex quad pair (AddVerticesForCrossSection); every value goes through one Vector there.
struct sSplineUV {
	float m_u;
	float m_v;
};

inline void FUN_inline_SetPos(cSourceVertexBuffer& p_vb, int p_i, const Vector& p_v)
{
	*(Vector*) (p_vb.m_data + p_vb.m_stride * p_i + p_vb.m_posOffset) = p_v;
}

inline void FUN_inline_SetNormal(cSourceVertexBuffer& p_vb, int p_i, const Vector& p_v)
{
	*(Vector*) (p_vb.m_data + p_vb.m_stride * p_i + p_vb.m_unk0x04) = p_v;
}

inline void FUN_inline_SetUV(cSourceVertexBuffer& p_vb, int p_i, const Vector& p_uv)
{
	*(sSplineUV*) (p_vb.m_data + p_vb.m_stride * p_i + p_vb.m_unk0x0c) = *(const sSplineUV*) &p_uv;
}

// FUNCTION: LEGORACERS2 0x4d1fc0
void cSpline::AddVerticesForCrossSection(int* p_cursor, Vector* p_pos, Vector* p_tangent, Vector* p_up)
{
	Vector t; // one scratch vector for every position, negated normal and uv pair (the original reuses one slot)
	Vector side;
		side.FUN_inline_Cross(*p_tangent, *p_up);
	if (side.FUN_00431ef0(side) == 0.0f) {
		side = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
	}
	else {
		side.FUN_004a4c80();
	}
	side *= 0.5f;

	cSourceVertexBuffer source(0xb, 8, 2, 4);
	cMemorySystem* mm0 = cMemorySystem::GetMemorySys();
	source.m_data = (unsigned char*) mm0->GetMemory(source.m_count * source.m_stride, "cSourceVertexBuffer");
	source.m_owned = 1;

	// Eight vertices: the top side on the left, then the right (position, normal, texture coordinates).
	t.m_x = side.m_x + p_pos->m_x;
	t.m_y = side.m_y + p_pos->m_y;
	t.m_z = side.m_z + p_pos->m_z;
	FUN_inline_SetPos(source, 0, t);
	FUN_inline_SetNormal(source, 0, *p_up);
	t.m_x = 0.0f;
	t.m_y = 1.0f;
	FUN_inline_SetUV(source, 0, t);
	t.m_x = side.m_x + p_pos->m_x;
	t.m_y = side.m_y + p_pos->m_y;
	t.m_z = side.m_z + p_pos->m_z;
	FUN_inline_SetPos(source, 1, t);
	t.m_x = -p_up->m_x;
	t.m_y = -p_up->m_y;
	t.m_z = -p_up->m_z;
	FUN_inline_SetNormal(source, 1, t);
	t.m_x = 0.89f;
	t.m_y = 0.88f;
	FUN_inline_SetUV(source, 1, t);
	t.m_x = side.m_x + p_pos->m_x;
	t.m_y = side.m_y + p_pos->m_y;
	t.m_z = side.m_z + p_pos->m_z;
	FUN_inline_SetPos(source, 2, t);
	FUN_inline_SetNormal(source, 2, *p_up);
	t.m_x = 0.0f;
	t.m_y = 0.0f;
	FUN_inline_SetUV(source, 2, t);
	t.m_x = side.m_x + p_pos->m_x;
	t.m_y = side.m_y + p_pos->m_y;
	t.m_z = side.m_z + p_pos->m_z;
	FUN_inline_SetPos(source, 3, t);
	t.m_x = -p_up->m_x;
	t.m_y = -p_up->m_y;
	t.m_z = -p_up->m_z;
	FUN_inline_SetNormal(source, 3, t);
	t.m_x = 0.88f;
	t.m_y = 0.88f;
	FUN_inline_SetUV(source, 3, t);
	t.m_x = p_pos->m_x - side.m_x;
	t.m_y = p_pos->m_y - side.m_y;
	t.m_z = p_pos->m_z - side.m_z;
	FUN_inline_SetPos(source, 4, t);
	FUN_inline_SetNormal(source, 4, *p_up);
	t.m_x = 1.0f;
	t.m_y = 1.0f;
	FUN_inline_SetUV(source, 4, t);
	t.m_x = p_pos->m_x - side.m_x;
	t.m_y = p_pos->m_y - side.m_y;
	t.m_z = p_pos->m_z - side.m_z;
	FUN_inline_SetPos(source, 5, t);
	t.m_x = -p_up->m_x;
	t.m_y = -p_up->m_y;
	t.m_z = -p_up->m_z;
	FUN_inline_SetNormal(source, 5, t);
	t.m_x = 0.89f;
	t.m_y = 0.89f;
	FUN_inline_SetUV(source, 5, t);
	t.m_x = p_pos->m_x - side.m_x;
	t.m_y = p_pos->m_y - side.m_y;
	t.m_z = p_pos->m_z - side.m_z;
	FUN_inline_SetPos(source, 6, t);
	FUN_inline_SetNormal(source, 6, *p_up);
	t.m_x = 1.0f;
	t.m_y = 0.0f;
	FUN_inline_SetUV(source, 6, t);
	t.m_x = p_pos->m_x - side.m_x;
	t.m_y = p_pos->m_y - side.m_y;
	t.m_z = p_pos->m_z - side.m_z;
	FUN_inline_SetPos(source, 7, t);
	t.m_x = -p_up->m_x;
	t.m_y = -p_up->m_y;
	t.m_z = -p_up->m_z;
	FUN_inline_SetNormal(source, 7, t);
	t.m_x = 0.88f;
	t.m_y = 0.89f;
	FUN_inline_SetUV(source, 7, t);

	((cSplineVertexView*) m_model->m_groups->m_meshes[0].m_unk0x0c)->V10(&source, *p_cursor);
	*p_cursor = *p_cursor + 8;
	if (source.m_owned && source.m_data) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->Free(source.m_data);
	}
}

// 10000.0f, the radius of the generated models (defined in aitrack.cpp); loaded, not folded, in the original.
extern const float g_unk0x535458;

static inline void FUN_inline_SetNumGroups(cModel* p_model, int p_count)
{
	p_model->m_numGroups = p_count;
	p_model->m_groups = new sModelGroup[p_count];
	p_model->m_groups[0].m_unk0x00 = 1;
}

static inline short FUN_inline_GetNumVertices(cRenderGroup* p_mesh)
{
	return p_mesh->m_unk0x02;
}

static inline int FUN_inline_LockIndices(cRenderGroup* p_mesh, int p_count, int p_flag)
{
	return p_mesh->FUN_inline_GetIndices()->VTable0x04(0, p_count, p_flag);
}

// The engine's inline copy with an unsigned byte count (the count stays in a stack temporary).
static inline void FUN_inline_CopyBytes(void* p_dst, const void* p_src, unsigned int p_size)
{
	__asm {
		mov edx, p_size
		mov edi, p_dst
		mov ecx, edx
		mov esi, p_src
		shr ecx, 2
		jecxz copy_tail
		rep movsd
copy_tail:
		mov ecx, edx
		and ecx, 3
		je copy_done
		rep movsb
copy_done:
	}
}

static inline void FUN_inline_WriteIndices(cIndexBufferView* p_ib, const void* p_src, unsigned int p_size)
{
	FUN_inline_CopyBytes(p_ib->m_unk0x14, p_src, p_size);
	p_ib->m_unk0x14 = (short*) ((char*) p_ib->m_unk0x14 + p_size);
}

// The group array of a model / the mesh array of a group (the original reloads both at every mesh 0 use).
static inline sModelGroup* FUN_inline_GetGroups(cModel* p_model)
{
	return p_model->m_groups;
}

static inline cRenderGroup* FUN_inline_GetMeshes(sModelGroup* p_group)
{
	return p_group->m_meshes;
}

// FUNCTION: LEGORACERS2 0x4d2670
void cSpline::FUN_004d2670(cModel* p_model)
{
	if (m_count < 2) {
		return;
	}

	FUN_004d18c0(&g_unk0x67b798, &g_unk0x67b7c4);
	p_model->m_magic = 0x314c444d;
	FUN_inline_SetNumGroups(p_model, 1);
	FUN_inline_GetGroups(p_model)->m_numMeshes = 2;
	FUN_inline_GetGroups(p_model)->m_meshes = new cRenderGroup[2];

	FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model))[0].FUN_inline_SetMaterial(g_unk0x67b798);
	FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model))[0].m_layers.FUN_inline_Reset(1);
	FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model))[0].m_layers.FUN_inline_AddLayer(0, g_unk0x67b7c4, 0, 3);

	int segments = m_closed != 0 ? m_count : m_count - 1;

	// A shift here and `* 8` below: the original computes the product twice from `segments` (kept in memory).
	int quads = segments << 3;
	FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model))[0].FUN_inline_SetNumPrims(quads * 4);
	FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model))[0].FUN_inline_SetNumVertices(quads * 8);
	if (m_closed == 0) {
		FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model))[0].m_unk0x02 += 8;
	}

	cRenderGroup* mesh = FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model));
	mesh->FUN_inline_SetVertices((cVertexBufferView*) ((cSplineRenderer*) gpRenderer)->S44(0xb, (unsigned short) FUN_inline_GetNumVertices(mesh), 1, 1));
	unsigned short k; // one counter for the three index / vertex loops (one slot in the original)
	int cursor = 0;
	if (m_closed == 0) {
		FUN_004d1f70(&cursor);
	}

	int i;
	for (i = 0; i < m_count - 1; i++) {
		MakeSectionVertices(&cursor, i);
	}

	if (m_closed != 0) {
		MakeSectionVertices(&cursor, m_count - 1);
	}

	mesh = FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model));
	int numIndices = (unsigned short) mesh->FUN_inline_GetNumPrims() * 3;
	mesh->FUN_inline_SetIndices(((cSplineRenderer*) gpRenderer)->S100(0, numIndices));
	if (FUN_inline_LockIndices(&FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model))[0], (unsigned short) FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model))[0].FUN_inline_GetNumPrims() * 3, 1) == 1) {
		int total = segments * 8;
		if (m_closed != 0) {
			total--;
		}

		k = 0;
		short idx[12];
		for (k = 0; k < total; k++) {
			idx[0] = k * 8 + 2;
			idx[1] = k * 8 + 8;
			idx[2] = k * 8 + 6;
			idx[3] = k * 8 + 6;
			idx[4] = k * 8 + 8;
			idx[5] = k * 8 + 12;
			idx[6] = k * 8 + 3;
			idx[7] = k * 8 + 7;
			idx[8] = k * 8 + 9;
			idx[9] = k * 8 + 9;
			idx[10] = k * 8 + 7;
			idx[11] = k * 8 + 13;
			FUN_inline_WriteIndices(FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model))[0].FUN_inline_GetIndices(), idx, sizeof(idx));
		}

		if (m_closed != 0) {
			short e = (short) k;
			idx[0] = e * 8 + 2;
			idx[1] = 0;
			idx[2] = e * 8 + 6;
			idx[3] = e * 8 + 6;
			idx[4] = 0;
			idx[5] = 4;
			idx[6] = e * 8 + 3;
			idx[7] = e * 8 + 7;
			idx[8] = 1;
			idx[9] = 1;
			idx[10] = e * 8 + 7;
			idx[11] = 5;
			FUN_inline_WriteIndices(FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model))[0].FUN_inline_GetIndices(), idx, sizeof(idx));
		}

		FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model))[0].m_unk0x10->VTable0x08(1, 1);
	}

	// Mesh 1: a line from every control point to the point plus its up vector.
	mesh = &FUN_inline_GetMeshes(FUN_inline_GetGroups(p_model))[1];
	mesh->FUN_inline_SetMaterial(g_unk0x67b798);
	mesh->m_layers.FUN_inline_Reset(1);
	mesh->m_layers.FUN_inline_AddLayer(0, -1, 0, 3);
	mesh->FUN_inline_SetNumPrims(m_count);
	mesh->FUN_inline_SetNumVertices(m_count * 2);
	cSplineVertexView* vertices = ((cSplineRenderer*) gpRenderer)->S44(0xb, (unsigned short) FUN_inline_GetNumVertices(mesh), 1, 0);
	mesh->m_unk0x0c = (cVertexBufferView*) vertices;
	if (vertices->V04(0, 0, 1, 0) == 1) {
		((cSplineVertexView*) mesh->FUN_inline_GetVertices())->V4c(0);
		for (k = 0; k < m_count; k++) {
			((cSplineVertexView*) mesh->FUN_inline_GetVertices())->V78(&m_points[k].m_pos);
			sVec3C normal(0.0f, 0.0f, 1.0f);
			((cSplineVertexView*) mesh->FUN_inline_GetVertices())->V80(&normal);
			float uv[2];
			uv[0] = 0.0f;
			uv[1] = 0.0f;
			((cSplineVertexView*) mesh->FUN_inline_GetVertices())->V90(0, uv);
			((cSplineVertexView*) mesh->FUN_inline_GetVertices())->V50();
			sVec3C end(m_points[k].m_up.m_x + m_points[k].m_pos.m_x, m_points[k].m_up.m_y + m_points[k].m_pos.m_y, m_points[k].m_up.m_z + m_points[k].m_pos.m_z);
			((cSplineVertexView*) mesh->FUN_inline_GetVertices())->V78(&end);
			sVec3C normal2(0.0f, 0.0f, 1.0f);
			((cSplineVertexView*) mesh->FUN_inline_GetVertices())->V80(&normal2);
			float uv2[2];
			uv2[0] = 0.0f;
			uv2[1] = 0.0f;
			((cSplineVertexView*) mesh->FUN_inline_GetVertices())->V90(0, uv2);
			((cSplineVertexView*) mesh->FUN_inline_GetVertices())->V50();
		}

		((cSplineVertexView*) mesh->FUN_inline_GetVertices())->V08(1);
	}

	cIndexBufferView* lines = ((cSplineRenderer*) gpRenderer)->S100(3, (unsigned short) mesh->FUN_inline_GetNumPrims() << 1);
	mesh->m_unk0x10 = lines;
	if (lines->VTable0x04(0, 0, 1) == 1) {
		for (k = 0; k < m_count; k++) {
			short pair[2];
			pair[0] = k * 2;
			pair[1] = k * 2 + 1;
			FUN_inline_WriteIndices(mesh->FUN_inline_GetIndices(), pair, sizeof(pair));
		}

		mesh->m_unk0x10->VTable0x08(1, 1);
	}

	float radius = g_unk0x535458;
	p_model->m_radius = radius;
}
