#define LR2_MODEL_UNIT // match-only: the original calls the sModelMesh constructor out of line from array new (see model.cpp)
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
extern sVec3Init g_unk0x6e4e58;

// GLOBAL: LEGORACERS2 0x67b7a8
cSplineFactory g_splineFactory = cSplineFactory("cSpline");

// GLOBAL: LEGORACERS2 0x54ab28
cObjectFactory* g_unk0x54ab28 = &g_splineFactory;

// GLOBAL: LEGORACERS2 0x67b710
cSplineBasis g_splineBasis(3, 1.2f);

struct sSplineIdentity : public sQuat {
	sSplineIdentity()
	{
		sVec3 zero;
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

// GLOBAL: LEGORACERS2 0x67b798
short g_unk0x67b798; // material of the path model

// GLOBAL: LEGORACERS2 0x67b7c4
short g_unk0x67b7c4; // arrow texture

// FUNCTION: LEGORACERS2 0x4d0b90
cObject* cSplineFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cSpline(p_desc);
}

// FUNCTION: LEGORACERS2 0x4d0c80
cSpline::cSpline(sObjectDesc* p_desc) : cObject(7, p_desc, 0)
{
	sSplineDescView* desc = (sSplineDescView*) p_desc;
	m_points = 0;
	m_closed = desc->m_closed;
	int count = desc->m_count;
	m_count = count;
	m_unk0x70 = -1;
	m_unk0x6c = -1;
	m_tension = desc->m_tension;
	m_model = 0;

	sSplinePoint* points = (sSplinePoint*) operator new(count << 5);
	if (points) {
		for (int i = 0; i <= count - 1; i++) {
			points[i].m_pos = g_unk0x6e4e20;
			points[i].m_up = g_unk0x6e4e58;
			points[i].m_flags = 0;
		}
	}

	m_points = points;
	m_basis = new cSplineBasis(3, m_tension);
	for (int i = 0; i < m_count; i++) {
		m_points[i] = desc->m_points[i];
	}

	FUN_004d1a20();
	if (FUN_0049a760()->VTable0x14()) {
		if (m_count < 2) {
			FUN_004ab2a0("Not enough control points");
		}

		sVec3 zero;
		zero.m_x = 0;
		zero.m_y = 0;
		zero.m_z = 0;
		FUN_004aa410((char*) &g_splineModelName, &zero.m_x, &g_splineIdentity.m_x, 1);
		cModel* model = new cModel;
		m_model = model;
		FUN_004d2670(model);
		m_unk0x48->m_unk0x08 = m_model;
	}
}

// FUNCTION: LEGORACERS2 0x4d0ee0
cSpline::~cSpline()
{
	if (FUN_0049a760()->VTable0x14() && m_unk0x48) {
		m_unk0x48->FUN_004a9b40();
		FUN_004aa530();
		g_renderer->FUN_004c1050(g_unk0x67b798);
		g_renderer->FUN_004c0ee0(g_unk0x67b7c4, 1);
	}

	operator delete(m_basis);
	operator delete(m_points);
}

// FUNCTION: LEGORACERS2 0x4d0e90
void cSpline::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	for (int i = 0; i < m_count; i++) {
		m_points[i] = ((sSplineDescView*) m_desc)->m_points[i];
	}

	FUN_004d1a20();
	m_unk0x70 = -1;
	m_unk0x6c = -1;
}

// FUNCTION: LEGORACERS2 0x4d0f60
void cSpline::FUN_004d0f60(sVec3* p_out, int p_index, float p_t)
{
	int count = m_count;
	int next = p_index + 1;
	if (count <= next) {
		if (m_closed == 0) {
			next = count - 1;
		}
		else {
			next = 0;
		}
	}

	sSplinePoint* points = m_points;
	if (points[p_index].m_flags & 1) {
		*p_out = points[next].m_pos;
		p_out->m_x = p_out->m_x - m_points[p_index].m_pos.m_x;
		p_out->m_y = p_out->m_y - m_points[p_index].m_pos.m_y;
		p_out->m_z = p_out->m_z - m_points[p_index].m_pos.m_z;
		float x = p_out->m_x;
		p_out->m_x = p_t * x;
		float y = p_out->m_y;
		p_out->m_y = p_t * y;
		float z = p_out->m_z;
		p_out->m_z = p_t * z;
		p_out->m_x = p_t * x + m_points[p_index].m_pos.m_x;
		p_out->m_y = p_t * y + m_points[p_index].m_pos.m_y;
		p_out->m_z = p_t * z + m_points[p_index].m_pos.m_z;
		return;
	}

	int prev;
	if (p_index < 1) {
		if (m_closed == 0) {
			prev = 0;
		}
		else {
			prev = count - 1;
		}
	}
	else {
		prev = p_index - 1;
	}

	int next2 = next + 1;
	if (count <= next2) {
		if (m_closed == 0) {
			next2 = count - 1;
		}
		else {
			next2 = 0;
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

	sVec3* a = &points[prev].m_pos;
	sVec3* c = &m_points[p_index].m_pos;
	sVec3* d = &m_points[next].m_pos;
	sVec3* e = &m_points[next2].m_pos;
	p_out->m_x = w0 * a->m_x;
	p_out->m_y = w0 * a->m_y;
	p_out->m_z = w0 * a->m_z;
	p_out->m_x = w1 * c->m_x + p_out->m_x;
	p_out->m_y = w1 * c->m_y + p_out->m_y;
	p_out->m_z = w1 * c->m_z + p_out->m_z;
	p_out->m_x = w2 * d->m_x + p_out->m_x;
	p_out->m_y = w2 * d->m_y + p_out->m_y;
	p_out->m_z = w2 * d->m_z + p_out->m_z;
	p_out->m_x = w3 * e->m_x + p_out->m_x;
	p_out->m_y = w3 * e->m_y + p_out->m_y;
	p_out->m_z = w3 * e->m_z + p_out->m_z;
}

// FUNCTION: LEGORACERS2 0x4d11c0
void cSpline::FUN_004d11c0(sVec3* p_out, int p_index, float p_t)
{
	int count = m_count;
	int next = p_index + 1;
	if (count <= next) {
		if (m_closed == 0) {
			next = count - 1;
		}
		else {
			next = 0;
		}
	}

	sSplinePoint* points = m_points;
	if (points[p_index].m_flags & 1) {
		*p_out = points[next].m_pos;
		p_out->m_x = p_out->m_x - m_points[p_index].m_pos.m_x;
		p_out->m_y = p_out->m_y - m_points[p_index].m_pos.m_y;
		p_out->m_z = p_out->m_z - m_points[p_index].m_pos.m_z;
		return;
	}

	int prev;
	if (p_index < 1) {
		if (m_closed == 0) {
			prev = 0;
		}
		else {
			prev = count - 1;
		}
	}
	else {
		prev = p_index - 1;
	}

	int next2 = next + 1;
	if (count <= next2) {
		if (m_closed == 0) {
			next2 = count - 1;
		}
		else {
			next2 = 0;
		}
	}

	float t2 = p_t * p_t;
	float* d = m_basis->m_d;
	float w0 = t2 * d[3] + p_t * d[2] + d[1];
	float w1 = t2 * d[7] + p_t * d[6] + d[5];
	float w2 = t2 * d[11] + p_t * d[10] + d[9];
	float w3 = t2 * d[15] + p_t * d[14] + d[13];
	sVec3* a = &points[prev].m_pos;
	sVec3* c = &m_points[p_index].m_pos;
	sVec3* n = &m_points[next].m_pos;
	sVec3* e = &m_points[next2].m_pos;
	p_out->m_x = w0 * a->m_x;
	p_out->m_y = w0 * a->m_y;
	p_out->m_z = w0 * a->m_z;
	p_out->m_x = w1 * c->m_x + p_out->m_x;
	p_out->m_y = w1 * c->m_y + p_out->m_y;
	p_out->m_z = w1 * c->m_z + p_out->m_z;
	p_out->m_x = w2 * n->m_x + p_out->m_x;
	p_out->m_y = w2 * n->m_y + p_out->m_y;
	p_out->m_z = w2 * n->m_z + p_out->m_z;
	p_out->m_x = w3 * e->m_x + p_out->m_x;
	p_out->m_y = w3 * e->m_y + p_out->m_y;
	p_out->m_z = w3 * e->m_z + p_out->m_z;
}

// FUNCTION: LEGORACERS2 0x4d1390
void cSpline::FUN_004d1390(sVec3* p_out, int p_index, float p_t)
{
	int count = m_count;
	int next = p_index + 1;
	if (count <= next) {
		if (m_closed == 0) {
			next = count - 1;
		}
		else {
			next = 0;
		}
	}

	sSplinePoint* points = m_points;
	if (points[p_index].m_flags & 1) {
		*p_out = points[next].m_up;
		p_out->m_x = p_out->m_x - m_points[p_index].m_up.m_x;
		p_out->m_y = p_out->m_y - m_points[p_index].m_up.m_y;
		p_out->m_z = p_out->m_z - m_points[p_index].m_up.m_z;
		float x = p_out->m_x;
		p_out->m_x = p_t * x;
		float y = p_out->m_y;
		p_out->m_y = p_t * y;
		float z = p_out->m_z;
		p_out->m_z = p_t * z;
		p_out->m_x = p_t * x + m_points[p_index].m_up.m_x;
		p_out->m_y = p_t * y + m_points[p_index].m_up.m_y;
		p_out->m_z = p_t * z + m_points[p_index].m_up.m_z;
		return;
	}

	int prev;
	if (p_index < 1) {
		if (m_closed == 0) {
			prev = 0;
		}
		else {
			prev = count - 1;
		}
	}
	else {
		prev = p_index - 1;
	}

	int next2 = next + 1;
	if (count <= next2) {
		if (m_closed == 0) {
			next2 = count - 1;
		}
		else {
			next2 = 0;
		}
	}

	float t2 = p_t * p_t;
	float* b = m_basis->m_m;
	float t3 = t2 * p_t;
	float w0 = t3 * b[3] + t2 * b[2] + p_t * b[1] + b[0];
	float w1 = t3 * b[7] + t2 * b[6] + p_t * b[5] + b[4];
	float w2 = t3 * b[11] + t2 * b[10] + p_t * b[9] + b[8];
	float w3 = t3 * b[15] + t2 * b[14] + p_t * b[13] + b[12];
	sVec3* a = &points[prev].m_up;
	sVec3* c = &m_points[p_index].m_up;
	sVec3* n = &m_points[next].m_up;
	sVec3* e = &m_points[next2].m_up;
	p_out->m_x = w0 * a->m_x;
	p_out->m_y = w0 * a->m_y;
	p_out->m_z = w0 * a->m_z;
	p_out->m_x = w1 * c->m_x + p_out->m_x;
	p_out->m_y = w1 * c->m_y + p_out->m_y;
	p_out->m_z = w1 * c->m_z + p_out->m_z;
	p_out->m_x = w2 * n->m_x + p_out->m_x;
	p_out->m_y = w2 * n->m_y + p_out->m_y;
	p_out->m_z = w2 * n->m_z + p_out->m_z;
	p_out->m_x = w3 * e->m_x + p_out->m_x;
	p_out->m_y = w3 * e->m_y + p_out->m_y;
	p_out->m_z = w3 * e->m_z + p_out->m_z;
}

// FUNCTION: LEGORACERS2 0x4d15e0
cSplineBasis::cSplineBasis(int p_type, float p_param)
	: m_param(p_param), m_type(p_type)
{
	FUN_004d1610();
}

// FUNCTION: LEGORACERS2 0x4d1610
void cSplineBasis::FUN_004d1610()
{
	unsigned int* r = (unsigned int*) this;
	int type = m_type;
	if (type == 1) {
		r[0] = 0x3e2aaac1;
		r[1] = 0xbf000000;
		r[2] = 0x3f000000;
		r[3] = 0xbe2aaac1;
		r[4] = 0x3f2aaab0;
		r[5] = 0x00000000;
		r[6] = 0xbf800000;
		r[7] = 0x3f000000;
		r[8] = 0x3e2aaac1;
		r[9] = 0x3f000000;
		r[10] = 0x3f000000;
		r[11] = 0xbf000000;
		r[12] = 0x00000000;
		r[13] = 0x00000000;
		r[14] = 0x3f000000;
		r[15] = 0x3e2aaac1;
		FUN_004d17d0();
		return;
	}

	if (type == 2) {
		r[0] = 0x00000000;
		r[1] = 0xbf000000;
		r[2] = 0x3f800000;
		r[3] = 0xbf000000;
		r[4] = 0x3f800000;
		r[5] = 0x00000000;
		r[6] = 0xc0200000;
		r[7] = 0x3fc00000;
		r[8] = 0x00000000;
		r[9] = 0x3f000000;
		r[10] = 0x40000000;
		r[11] = 0xbfc00000;
		r[12] = 0x00000000;
		r[13] = 0x00000000;
		r[14] = 0xbf000000;
		r[15] = 0x3f000000;
		FUN_004d17d0();
		return;
	}

	if (type == 4) {
		r[0] = 0x3f800000;
		r[1] = 0xc0400000;
		r[2] = 0x40400000;
		r[3] = 0xbf800000;
		r[4] = 0x00000000;
		r[5] = 0x40400000;
		r[6] = 0xc0c00000;
		r[7] = 0x40400000;
		r[8] = 0x00000000;
		r[9] = 0x00000000;
		r[10] = 0x40400000;
		r[11] = 0xc0400000;
		r[12] = 0x00000000;
		r[13] = 0x00000000;
		r[14] = 0x00000000;
		r[15] = 0x3f800000;
		FUN_004d17d0();
		return;
	}

	float param = m_param;
	float neg = -1.0f / param;
	m_m[4] = 1.0f;
	m_m[0] = 0.0f;
	m_m[5] = 0.0f;
	m_m[8] = 0.0f;
	m_m[12] = 0.0f;
	m_m[13] = 0.0f;
	m_m[1] = neg;
	float two = 2.0f / param;
	m_m[2] = two;
	m_m[3] = neg;
	param = 1.0f / param;
	float v = param - 3.0f;
	m_m[9] = param;
	m_m[15] = param;
	m_m[6] = v;
	m_m[7] = 2.0f - param;
	m_m[10] = 3.0f - two;
	m_m[11] = param - 2.0f;
	m_m[14] = neg;
	FUN_004d17d0();
}

// FUNCTION: LEGORACERS2 0x4d17d0
void cSplineBasis::FUN_004d17d0()
{
	float* row = &m_m[1];
	int i = 4;
	do {
		row[15] = 0.0f;
		row[16] = row[0];
		row[17] = row[1] + row[1];
		row[18] = row[2] * 3.0f;
		row += 4;
		i--;
	} while (i != 0);
}

// FUNCTION: LEGORACERS2 0x4d1800
void FUN_004d1800(sVec3* p_tangent, sVec3* p_up)
{
	sVec3 saved = *p_up;
	float c1 = p_up->m_y * p_tangent->m_x - p_tangent->m_y * p_up->m_x;
	float c2 = p_up->m_z * p_tangent->m_y - p_up->m_y * p_tangent->m_z;
	float c3 = p_up->m_x * p_tangent->m_z - p_up->m_z * p_tangent->m_x;
	float nx = c3 * p_tangent->m_z - c1 * p_tangent->m_y;
	float ny = c1 * p_tangent->m_x - c2 * p_tangent->m_z;
	float nz = c2 * p_tangent->m_y - c3 * p_tangent->m_x;
	p_up->m_x = nx;
	p_up->m_z = nz;
	p_up->m_y = ny;
	if (nx * nx + ny * ny + p_up->m_z * p_up->m_z == 0.0f) {
		*p_up = saved;
		return;
	}

	p_up->FUN_004a4c80();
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
	*p_material = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004be050(&desc, 1);
	sFileName unused;
	*p_texture = g_renderer->FUN_004c0b70("Game Data\\Editor Only\\Common\\Textures\\Arrow.tga", 0, -1, 1, 1);
}

// FUNCTION: LEGORACERS2 0x4d1980
void cSpline::FUN_004d1980(int* p_cursor, int p_index)
{
	for (int i = 1; i <= 8; i++) {
		float t = (float) i * 0.125f;
		sVec3 pos;
		sVec3 up;
		sVec3 tangent;
		FUN_004d0f60(&pos, p_index, t);
		FUN_004d1390(&up, p_index, t);
		FUN_004d11c0(&tangent, p_index, t);
		FUN_004d1800(&tangent, &up);
		FUN_004d1fc0(p_cursor, &pos, &tangent, &up);
	}
}

// FUNCTION: LEGORACERS2 0x4d1a20
float cSpline::FUN_004d1a20()
{
	float total = 0.0f;
	int count = m_count;
	if (m_closed == 0) {
		count--;
	}

	for (int i = 0; i < count; i++) {
		total = FUN_004d1aa0(i, 1.0f, 0.0f, 1) + total;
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

// FUNCTION: LEGORACERS2 0x4d1aa0
float cSpline::FUN_004d1aa0(int p_index, float p_t, float p_t0, int p_store)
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
	sVec3 delta = point->m_pos;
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
	sVec3 pos;
	if (point->m_flags & 1) {
		// A straight segment.
		pos = other->m_pos;
		pos -= delta;
		pos *= p_t;
		float length = (float) sqrt(pos.m_y * pos.m_y + (pos.m_z * pos.m_z + pos.m_x * pos.m_x));
		if (p_store != 0) {
			point->m_length = length;
		}

		return length;
	}

	// A curve: summed in steps, the steps of the last query are cached.
	const float k_step = 0.0625f;
	static float step = k_step;
	float total = 0.0f;
	float s = p_t0;
	pos = delta;
	int i = 0;
	int inRange = 1;
	if (p_t0 < p_t) {
		sVec3* cache = m_cache;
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
				sVec3 cur;
				FUN_004d0f60(&cur, p_index, s);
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
float cSpline::FUN_004d1d90(sVec3* p_out, float p_distance, int* p_index)
{
	float dist = p_distance;
	if (p_distance <= m_length) {
		if (p_distance < 0.0f) {
			if (m_closed == 0) {
				dist = 0.0f;
			}
			else {
				dist = p_distance + m_length;
			}
		}
	}
	else if (m_closed == 0) {
		dist = m_length;
	}
	else {
		dist = p_distance - m_length;
	}

	int count = m_count;
	int index = 0;
	if (m_closed == 0) {
		count--;
	}

	float start = p_distance;
	if (0.0f <= dist) {
		float* length = &m_points[0].m_length;
		float acc = 0.0f;
		float segment;
		do {
			start = acc;
			segment = *length;
			index++;
			length += 8;
			if (index == count) {
				break;
			}

			acc = start + segment;
		} while (start + segment <= dist);
	}

	dist = dist - start;
	index--;
	float invLength = 1.0f / m_points[index].m_length;
	float t = invLength * dist;
	float got = dist;
	float high = dist + 0.01f;
	float previous = 0.0f;
	float older = 0.0f;
	int iteration = 0;
	while (1) {
		float error = (float) (dist - got);
		float next;
		if (iteration < 2) {
			next = error * invLength + t;
		}
		else if (error == previous) {
			next = (older + t) * 0.5f;
		}
		else {
			float ratio = error / previous;
			next = (t - ratio * older) / (1.0f - ratio);
		}

		older = t;
		t = next;
		if (t < 0.0f) {
			t = 0.0f;
		}
		else if (1.0f < t) {
			t = 1.0f;
		}

		got = FUN_004d1aa0(index, t, 0.0f, 0);
		if (got <= high && dist - 0.01f <= got) {
			break;
		}

		iteration++;
		if (iteration > 5) {
			break;
		}

		previous = error;
	}

	FUN_004d0f60(p_out, index, t);
	*p_index = index;
	return t;
}

// FUNCTION: LEGORACERS2 0x4d1f70
void cSpline::FUN_004d1f70(int* p_cursor)
{
	sVec3 pos;
	sVec3 tangent;
	FUN_004d0f60(&pos, 0, 0.0f);
	FUN_004d11c0(&tangent, 0, 0.0f);
	FUN_004d1fc0(p_cursor, &pos, &tangent, &m_points[0].m_up);
}

// Vertex writers of the eight-vertex quad pair (FUN_004d1fc0); every value goes through one sVec3 there.
struct sSplineUV {
	float m_u;
	float m_v;
};

inline void FUN_inline_SetPos(cSourceVertexBuffer& p_vb, int p_i, const sVec3& p_v)
{
	*(sVec3*) (p_vb.m_data + p_vb.m_stride * p_i + p_vb.m_posOffset) = p_v;
}

inline void FUN_inline_SetNormal(cSourceVertexBuffer& p_vb, int p_i, const sVec3& p_v)
{
	*(sVec3*) (p_vb.m_data + p_vb.m_stride * p_i + p_vb.m_unk0x04) = p_v;
}

inline void FUN_inline_SetUV(cSourceVertexBuffer& p_vb, int p_i, const sVec3& p_uv)
{
	*(sSplineUV*) (p_vb.m_data + p_vb.m_stride * p_i + p_vb.m_unk0x0c) = *(const sSplineUV*) &p_uv;
}

// FUNCTION: LEGORACERS2 0x4d1fc0
void cSpline::FUN_004d1fc0(int* p_cursor, sVec3* p_pos, sVec3* p_tangent, sVec3* p_up)
{
	sVec3 t; // one scratch vector for every position, negated normal and uv pair (the original reuses one slot)
	sVec3 side;
	side.m_z = p_tangent->m_x * p_up->m_y - p_tangent->m_y * p_up->m_x;
	side.m_x = p_tangent->m_y * p_up->m_z - p_tangent->m_z * p_up->m_y;
	side.m_y = p_tangent->m_z * p_up->m_x - p_tangent->m_x * p_up->m_z;
	if (side.FUN_00431ef0(side) == 0.0f) {
		side = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
	}
	else {
		side.FUN_004a4c80();
	}
	side *= 0.5f;

	cSourceVertexBuffer source(0xb, 8, 2, 4);
	cMemManager* mm0 = cMemManager::GetInstance();
	source.m_data = (unsigned char*) mm0->Alloc(source.m_count * source.m_stride, "cSourceVertexBuffer");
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
		cMemManager* mm = cMemManager::GetInstance();
		mm->Free(source.m_data);
	}
}

// FUNCTION: LEGORACERS2 0x4d2670
void cSpline::FUN_004d2670(cModel* p_model)
{
	if (m_count < 2) {
		return;
	}

	FUN_004d18c0(&g_unk0x67b798, &g_unk0x67b7c4);
	p_model->m_magic = 0x314c444d;
	p_model->m_numGroups = 1;
	p_model->m_groups = new sModelGroup[1];
	p_model->m_groups->m_unk0x00 = 1;
	p_model->m_groups->m_numMeshes = 2;
	p_model->m_groups->m_meshes = new sModelMesh[2];

	sModelMesh* mesh = &p_model->m_groups->m_meshes[0];
	mesh->m_unk0x04 = g_unk0x67b798;
	mesh->m_layers.m_mask = 0;
	mesh->m_layers.m_count = 0;
	mesh->m_layers.m_unk0x07 = 1;
	short texture = g_unk0x67b7c4;
	sModelMeshLayers* layers = &mesh->m_layers;
	short layerCount = layers->m_count;
	if (layerCount < 4) {
		layers->m_count = layerCount + 1;
		layers->m_layers[layerCount].FUN_004b5fd0(0, texture, 0, 3);
		layers->m_mask = layers->m_mask | 1;
	}

	int segments;
	if (m_closed == 0) {
		segments = m_count - 1;
	}
	else {
		segments = m_count;
	}

	p_model->m_groups->m_meshes[0].m_unk0x00 = (short) (segments << 5);
	p_model->m_groups->m_meshes[0].m_unk0x02 = (short) (segments << 6);
	if (m_closed == 0) {
		p_model->m_groups->m_meshes[0].m_unk0x02 += 8;
	}

	mesh = &p_model->m_groups->m_meshes[0];
	mesh->m_unk0x0c = (cVertexBufferView*) ((cSplineRenderer*) g_unk0x549dfc)->S44(0xb, (unsigned short) mesh->m_unk0x02, 1, 1);
	int cursor = 0;
	if (m_closed == 0) {
		FUN_004d1f70(&cursor);
	}

	int i;
	for (i = 0; i < m_count - 1; i++) {
		FUN_004d1980(&cursor, i);
	}

	if (m_closed != 0) {
		FUN_004d1980(&cursor, m_count - 1);
	}

	mesh = &p_model->m_groups->m_meshes[0];
	mesh->m_unk0x10 = ((cSplineRenderer*) g_unk0x549dfc)->S100(0, (unsigned short) mesh->m_unk0x00 * 3);
	cIndexBufferView* indices = mesh->m_unk0x10;
	if (indices->VTable0x04(0, (unsigned short) p_model->m_groups->m_meshes[0].m_unk0x00 * 3, 1) == 1) {
		int total = segments * 8;
		if (m_closed != 0) {
			total--;
		}

		unsigned short k = 0;
		short idx[12];
		short* source = idx;
		int bytes = sizeof(idx);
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
			cIndexBufferView* target = p_model->m_groups->m_meshes[0].m_unk0x10;
			short* destination = target->m_unk0x14;
			COPY_VARS(destination, source, bytes, splQuad);
			target->m_unk0x14 = (short*) ((char*) target->m_unk0x14 + 0x18);
		}

		if (m_closed != 0) {
			short e = (short) k;
			idx[0] = e * 8 + 2;
			idx[1] = 0;
			idx[4] = 0;
			idx[2] = e * 8 + 6;
			idx[3] = e * 8 + 6;
			idx[7] = e * 8 + 7;
			idx[10] = e * 8 + 7;
			idx[5] = 4;
			idx[6] = e * 8 + 3;
			idx[8] = 1;
			idx[9] = 1;
			idx[11] = 5;
			cIndexBufferView* target = p_model->m_groups->m_meshes[0].m_unk0x10;
			short* destination = target->m_unk0x14;
			short* source = idx;
			int bytes = sizeof(idx);
			COPY_VARS(destination, source, bytes, splClose);
			target->m_unk0x14 = (short*) ((char*) target->m_unk0x14 + bytes);
		}

		p_model->m_groups->m_meshes[0].m_unk0x10->VTable0x08(1, 1);
	}

	// Mesh 1: a line from every control point to the point plus its up vector.
	mesh = &p_model->m_groups->m_meshes[1];
	mesh->m_unk0x04 = g_unk0x67b798;
	sModelMeshLayers* layers1 = &mesh->m_layers;
	layers1->m_mask = 0;
	layers1->m_count = 0;
	layers1->m_unk0x07 = 1;
	short count1 = layers1->m_count;
	if (count1 < 4) {
		layers1->m_count = count1 + 1;
		sUnk0x08* layer = &layers1->m_layers[count1];
		layer->m_unk0x00 = 0;
		layer->m_unk0x04.m_unk0x00 = -1;
		layer->m_unk0x04.m_unk0x02 = 0;
		layer->m_unk0x04.m_unk0x03 = 3;
		layers1->m_mask = layers1->m_mask | 1;
	}

	mesh->m_unk0x00 = (short) m_count;
	mesh->m_unk0x02 = (short) (m_count << 1);
	cSplineVertexView* vertices = ((cSplineRenderer*) g_unk0x549dfc)->S44(0xb, (unsigned short) mesh->m_unk0x02, 1, 0);
	mesh->m_unk0x0c = (cVertexBufferView*) vertices;
	if (vertices->V04(0, 0, 1, 0) == 1) {
		vertices = (cSplineVertexView*) mesh->m_unk0x0c;
		vertices->V4c(0);
		int n = 0;
		if (m_count > 0) {
			unsigned int j = 0;
			do {
				vertices = (cSplineVertexView*) mesh->m_unk0x0c;
				sSplinePoint* point = &m_points[j];
				vertices->V78(&point->m_pos);
				sVec3 normal;
				normal.m_x = 0.0f;
				normal.m_y = 0.0f;
				normal.m_z = 1.0f;
				vertices->V80(&normal);
				float uv[2];
				uv[0] = 0.0f;
				uv[1] = 0.0f;
				vertices->V90(0, uv);
				vertices->V50();
				point = &m_points[j];
				sVec3 end;
				end.m_z = point->m_up.m_z + point->m_pos.m_z;
				end.m_y = point->m_up.m_y + point->m_pos.m_y;
				end.m_x = point->m_up.m_x + point->m_pos.m_x;
				vertices->V78(&end);
				sVec3 normal2;
				normal2.m_x = 0.0f;
				normal2.m_y = 0.0f;
				normal2.m_z = 1.0f;
				vertices->V80(&normal2);
				float uv2[2];
				uv2[0] = 0.0f;
				uv2[1] = 0.0f;
				vertices->V90(0, uv2);
				vertices->V50();
				n++;
				j = n & 0xffff;
			} while ((int) j < m_count);
		}

		((cSplineVertexView*) mesh->m_unk0x0c)->V08(1);
	}

	cIndexBufferView* lines = ((cSplineRenderer*) g_unk0x549dfc)->S100(3, (unsigned short) mesh->m_unk0x00 << 1);
	mesh->m_unk0x10 = lines;
	if (lines->VTable0x04(0, 0, 1) == 1) {
		int n = 0;
		if (m_count > 0) {
			int pairIndex = 0;
			do {
				short pair[2];
				pair[0] = (short) pairIndex;
				pair[1] = (short) pairIndex + 1;
				cIndexBufferView* target = mesh->m_unk0x10;
				short* destination = target->m_unk0x14;
				FUN_inline_Memcpy(destination, pair, 4);
				target->m_unk0x14 = (short*) ((char*) target->m_unk0x14 + 4);
				n++;
				pairIndex += 2;
			} while ((int) (n & 0xffff) < m_count);
		}

		mesh->m_unk0x10->VTable0x08(1, 1);
	}

	p_model->m_radius = 10000.0f;
}
