#include "maths.h"
#include "watersheet.h"

#include "cameraview.h"
#include <math.h>

// Compilation unit 0x4f6f50 - 0x4f8450. 0x4f6f50 (jmp thunk) / 0x4f6f60: compiler-generated
// dynamic initialiser of this unit's copy of g_twoPi, from maths.h. Not annotated.
// 0x4f71c0 is cWaterSheet's scalar deleting destructor (not annotated). 0x4f8260 (jmp thunk) /
// 0x4f8270 is the static initialiser of g_waterSheetFactory.

struct sWaterSheetRenderSub {
	int m_unk0x00;
	char m_unk0x04[0x10];
	int m_unk0x14; // 0x14 shift
	int m_unk0x18;
	int m_unk0x1c; // 0x1c
};

// STUB: LEGORACERS2 0x4f6f70
cWaterSheet::cWaterSheet(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
}

// FUNCTION: LEGORACERS2 0x4f71e0
cWaterSheet::~cWaterSheet()
{
}

// STUB: LEGORACERS2 0x4f71f0
void cWaterSheet::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
}

// FUNCTION: LEGORACERS2 0x4f75c0
void cWaterSheet::FUN_004a2fe0()
{
	if ((m_flags & 1) == 0) {
		g_renderer->FUN_004c0ee0(m_unk0xb0, 1);
		g_renderer->FUN_004c0ee0(m_unk0xac, 1);
		m_unk0xd0->m_unk0x10 = 0;
		delete m_unk0xd0;
		m_unk0xd0 = 0;
		g_renderer->FUN_004c1050(m_unk0xa8);
		if (m_unk0xb8) {
			delete m_unk0xb8;
		}

		m_unk0xb8 = 0;
		cWaterSheetBuffer** p = &m_unk0xbc[3];
		for (int i = 4; i != 0; i--, p--) {
			if (*p) {
				(*p)->VTable0x00();
				*p = 0;
			}
		}
	}

	cObject::FUN_004a2fe0();
}

// STUB: LEGORACERS2 0x4f7690
void cWaterSheet::FUN_004f7690()
{
}

// STUB: LEGORACERS2 0x4f78b0
int cWaterSheet::VTable0x18(float p_time)
{
	return 0;
}

// GLOBAL: LEGORACERS2 0x52f49c
const float g_unk0x52f49c = 0.25f;

// FUNCTION: LEGORACERS2 0x4f7c90
void cWaterSheet::FUN_004f7c90(int p_a, int p_b, int p_c, int p_d, int p_e, int p_f)
{
	int row = p_b << m_unk0x7c;
	float t = m_unk0xb8[(p_e << m_unk0x7c) + p_a].m_unk0x00 + m_unk0xb8[(p_f << m_unk0x7c) + p_a].m_unk0x00 +
			  m_unk0xb8[row + p_c].m_unk0x00 + m_unk0xb8[row + p_d].m_unk0x00;
	sWaterSheetSample* cell = &m_unk0xb8[row + p_a];
	t = (t * g_unk0x52f49c - cell->m_unk0x00) * m_desc.m_unk0x1d0 + cell->m_unk0x04;
	cell->m_unk0x04 = t;
	t *= m_desc.m_unk0x170;
	cell->m_unk0x04 = t;
	t += cell->m_unk0x00;
	m_unk0x70 += t;
}

// STUB: LEGORACERS2 0x4f7d10
void cWaterSheet::FUN_004f7d10()
{
}

// The camera object at g_unk0x679ef0 + 0x58 (only slot 5 is used here).
class cWaterSheetCamera {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual sVec3* VTable0x14() = 0; // camera position
};

struct sWaterSheetCameraView {
	char m_unk0x00[0x58];
	int m_camera; // 0x58 (the object's vptr)
};

// FUNCTION: LEGORACERS2 0x4f8050
void cWaterSheet::VTable0x30()
{
	float radius = m_unk0x68;
	if (g_unk0x679ef0->m_frustum.FUN_004aa730(&m_desc.m_pos, radius) == 1) {
		m_unk0xb4 = 1;
		sVec3 pos = m_desc.m_pos;
		float thr = 2.0f;
		sVec3* cam = ((cWaterSheetCamera*) &((sWaterSheetCameraView*) g_unk0x679ef0)->m_camera)->VTable0x14();
		pos -= *cam;
		float dist = sqrt(pos.m_z * pos.m_z + pos.m_y * pos.m_y + pos.m_x * pos.m_x) / m_unk0x68;
		int lod = 3;
		for (int i = 0; i < 4; i++) {
			if (dist < thr) {
				lod = i;
				break;
			}

			thr += thr;
		}

		if (m_unk0xa4 != lod) {
			m_unk0xa4 = lod;
			FUN_004f7d10();
			m_unk0xd0->m_unk0x00 = m_unk0x84[m_unk0xa4] - 2;
			m_unk0xd0->m_unk0x02 = m_unk0x94[m_unk0xa4];
			m_unk0xd0->m_unk0x10 = (cIndexBufferView*) m_unk0xbc[m_unk0xa4];
		}

		if (m_desc.m_unk0x1bc == 0) {
			VTable0x34(0);
		}
		else {
			g_renderer->m_unk0x7c->VTable0x00(5, (cUnk0x48*) this, 0, FUN_004f81b0());
		}
	}
}

// FUNCTION: LEGORACERS2 0x4f81b0
int cWaterSheet::FUN_004f81b0()
{
	sWaterSheetRenderSub* sub = (sWaterSheetRenderSub*) g_renderer->m_unk0x7c;
	return (sub->m_unk0x1c - 1) << sub->m_unk0x14;
}

// FUNCTION: LEGORACERS2 0x4f81d0
void cWaterSheet::VTable0x34(int p_a)
{
	int result[4] = {-1, 0, 0, 0};
	g_renderer->VTable0x2c(&m_desc.m_rot, &m_desc.m_pos);
	g_renderer->VTable0x3c(&m_desc.m_pos, m_unk0x68, 0, result);
	g_renderer->VTable0x12c(1.0f - m_desc.m_unk0x1cc);
	g_renderer->VTable0x4c(m_unk0xd0);
}

// GLOBAL: LEGORACERS2 0x6e4eb0
cWaterSheetFactory g_waterSheetFactory("cWaterSheet");

// FUNCTION: LEGORACERS2 0x4f8290
cObject* cWaterSheetFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cWaterSheet(p_desc);
}

// STUB: LEGORACERS2 0x4f82c0
int cWaterSheetFactory::VTable0x0c(int p_a, int p_b, int p_c, int p_d)
{
	return 0;
}
