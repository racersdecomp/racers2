// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x5370e8
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "maths.h"
#include "watersheet.h"
#include "engineconsts.h" // g_unk0x52f49c defined here (external)

#include "camera.h"
#include "memops.h"
#include "random.h"
#include "watercourse.h"
#include <math.h>

// Compilation unit 0x4f6f50 - 0x4f8450. 0x4f6f50 (jmp thunk) / 0x4f6f60: compiler-generated
// dynamic initialiser of this unit's copy of DOUBLE_PI, from maths.h. Not annotated.
// 0x4f71c0 is cWaterSheet's scalar deleting destructor (not annotated). 0x4f8260 (jmp thunk) /
// 0x4f8270 is the static initialiser of g_waterSheetFactory.

struct sWaterSheetRenderSub {
	int m_unk0x00;
	char m_unk0x04[0x10];
	int m_unk0x14; // 0x14 shift
	int m_unk0x18;
	int m_unk0x1c; // 0x1c
};

// FUNCTION: LEGORACERS2 0x4f6f70
cWaterSheet::cWaterSheet(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	m_desc = *(sWaterSheetDesc*) p_desc;
	int detail = g_renderer->m_unk0x4d0;
	if (detail <= 3) {
		if (m_desc.m_unk0x150 > 1 && m_desc.m_unk0x154 > 1) {
			float damping = m_desc.m_unk0x1d0 * 0.5f;
			m_desc.m_unk0x150--;
			m_desc.m_unk0x154--;
			m_desc.m_unk0x1d0 = damping;
		}
	}
	else if (detail > 9) {
		if (m_desc.m_unk0x150 < 4 && m_desc.m_unk0x154 < 4) {
			float damping = m_desc.m_unk0x1d0;
			m_desc.m_unk0x150++;
			m_desc.m_unk0x154++;
			damping += damping;
			m_desc.m_unk0x1d0 = damping;
		}
	}

	int w = 1 << (m_desc.m_unk0x150 + 3);
	m_unk0x7c = 0;
	int h = 1 << (m_desc.m_unk0x154 + 3);
	m_desc.m_unk0x150 = w;
	m_desc.m_unk0x154 = h + 1;
	m_unk0x80 = m_desc.m_unk0x16c;
	m_unk0x74 = m_desc.m_unk0x154 * w;
	m_unk0x78 = w - 1;
	m_unk0x6c = (float) w / (float) m_desc.m_unk0x154;
	while (!(w & 1)) {
		w >>= 1;
		m_unk0x7c++;
	}

	sWaterSheetDesc* desc = (sWaterSheetDesc*) p_desc;
	m_unk0x58 = desc->m_unk0x158;
	m_unk0x60 = desc->m_unk0x160 / desc->m_unk0x158;
	m_unk0x5c = desc->m_unk0x15c;
	m_unk0x64 = desc->m_unk0x164 / desc->m_unk0x15c;
	float big = __max(m_unk0x58, m_unk0x5c);
	float half = big * 0.5f;
	float sq = half * half;
	m_unk0x68 = sqrt(sq + sq);
	for (int i = 0; i < 4; i++) {
		m_unk0x84[i] = 0;
		m_unk0x94[i] = 0;
		m_unk0xbc[i] = 0;
	}

	m_unk0xb8 = 0;
	m_unk0xcc = 0;
	m_unk0xd0 = 0;
	m_unk0xa4 = -1;
}

// SYNTHETIC: LEGORACERS2 0x4f71c0
// cWaterSheet::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4f71e0
cWaterSheet::~cWaterSheet()
{
}

// memops.h's MemSet with an int value: a constant value is then written into the fill code itself (0x4f71f0).
// match-only: a per-unit twin of the shared helper (its value parameter is unsigned for the other users).
static inline void FUN_inline_WsMemSet(void* p_dst, int p_val, int p_size)
{
	__asm {
		mov edx, p_size
		mov ecx, p_val
		and ecx, 0xff
		mov eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		mov ecx, edx
		mov edi, p_dst
		shr ecx, 2
		jecxz fill_tail
		rep stosd
fill_tail:
		mov ecx, edx
		and ecx, 3
		je fill_done
		rep stosb
fill_done:
	}
}

// FUNCTION: LEGORACERS2 0x4f71f0
void cWaterSheet::InitialiseObject()
{
	cObject::InitialiseObject();
	int i;
	for (i = 0; i < 4; i++) {
		m_unk0x84[i] = (((m_desc.m_unk0x150 >> i) * 2 + 1) * ((m_desc.m_unk0x154 - 1) >> i));
		m_unk0x94[i] = ((((m_desc.m_unk0x154 - 1) >> i) + 1) * (m_desc.m_unk0x150 >> i));
		m_unk0xbc[i] = (cWaterIndexBuffer*) g_renderer->VTable0x100(1, m_unk0x84[i]);
		if (m_unk0xbc[i] && m_unk0xbc[i]->VTable0x04(0, 0, 1) == 1) {
			((cWaterIndexBuffer*) m_unk0xbc[i])->SetRectangleStripIndices(m_desc.m_unk0x150 >> i, ((m_desc.m_unk0x154 - 1) >> i) + 1);
			m_unk0xbc[i]->VTable0x08(1, 1);
		}
	}

	m_unk0xb8 = (sWaterSheetSample*) operator new(m_unk0x74 << 3);
	FUN_inline_WsMemSet(m_unk0xb8, 0, m_unk0x74 << 3);
	m_desc.m_material.m_unk0x48 = m_desc.m_material.m_unk0x44 < 0.01f ? 0 : 1;
	m_unk0xa8 = g_renderer->FUN_004c0770(&m_desc.m_material, 1);
	m_unk0xd0 = new cRenderGroup;
	m_unk0xb0 = -1;
	m_unk0xac = -1;
	m_unk0xcc = g_renderer->VTable0x44(0xf, m_unk0x94[0], 1, 1);
	m_unk0xcc->VTable0x1c(1);
	m_unk0xd0->FUN_inline_SetVertices(m_unk0xcc);
	m_unk0xd0->FUN_inline_SetIndices(m_unk0xbc[0]);
	m_unk0xd0->FUN_inline_SetNumPrims(m_unk0x84[0] - 2);
	m_unk0xd0->FUN_inline_SetNumVertices(m_unk0x94[0]);
	m_unk0xac = g_renderer->LoadTexture(m_desc.m_unk0x34.m_name, 0, -1, 1, 1);
	m_unk0xd0->FUN_inline_SetMaterial(m_unk0xa8);
	m_unk0xd0->m_layers.FUN_inline_Reset(1);
	m_unk0xd0->m_layers.FUN_inline_AddLayer(0, m_unk0xac, 0, 3);

	if (m_desc.m_unk0x1cc < 0.05f) {
		m_desc.m_unk0xb4.m_name[0] = 0;
	}

	if (m_desc.m_unk0xb4.m_name[0] != 0) {
		m_unk0xb0 = g_renderer->LoadTexture(m_desc.m_unk0xb4.m_name, 9, m_unk0xac, 1, 1);
		m_unk0xd0->m_layers.FUN_inline_AddLayer(9, m_unk0xb0, 1, 0);
		m_unk0xd0->m_layers.FUN_inline_AddLayer(6, -1, 0, 0);
	}
	else {
		m_desc.m_unk0x1cc = 1.0f;
	}

	g_renderer->VTable0x48(m_unk0xd0);
	for (i = 0; i < 0x100; i++) {
		m_unk0x2a8[i] = (unsigned char) FUN_inline_FloatToInt((float) ((i * i) >> 8) * m_desc.m_unk0x1cc);
	}

	for (i = 0; i < (int) g_unk0x579140; i++) {
		m_unk0xb4 = 1;
		VTable0x18(0.0f);
	}
}

// FUNCTION: LEGORACERS2 0x4f75c0
void cWaterSheet::ShutDownObject()
{
	if ((m_flags & 1) == 0) {
		g_renderer->UnloadTexture(m_unk0xb0, 1);
		g_renderer->UnloadTexture(m_unk0xac, 1);
		m_unk0xd0->m_unk0x10 = 0;
		delete m_unk0xd0;
		m_unk0xd0 = 0;
		g_renderer->UnloadMaterial(m_unk0xa8);
		if (m_unk0xb8) {
			delete m_unk0xb8;
		}

		m_unk0xb8 = 0;
		cIndexBufferView** p = &m_unk0xbc[3];
		for (int i = 4; i != 0; i--, p--) {
			if (*p) {
				(*p)->VTable0x00();
				*p = 0;
			}
		}
	}

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x4f7690
void cWaterSheet::Drop()
{
	unsigned int bits;
	if (m_unk0x6c > 2.0f) {
		bits = 1;
	}
	else if (m_unk0x6c < 0.5f) {
		bits = 0;
	}
	else {
		cRandom* rnd = GetRandomWrapper();
		bits = rnd->m_int1.FUN_inline_Next();
	}

	int x;
	int y;
	if ((bits & 1) != 0) {
		cRandom* rnd = GetRandomWrapper();
		int cols = m_desc.m_unk0x150;
		float range = (float) cols - 3.1f;
		x = FUN_inline_FloatToInt((rnd->m_float1.FUN_inline_Next() - 1.0f) * range + 1.1f);
		y = 2;
	}
	else {
		x = 2;
		cRandom* rnd = GetRandomWrapper();
		int rows = m_desc.m_unk0x154;
		float range = (float) rows - 3.1f;
		y = FUN_inline_FloatToInt((rnd->m_float1.FUN_inline_Next() - 1.0f) * range + 1.1f);
	}

	int row = y - 1;
	m_unk0xb8[(row << m_unk0x7c) + x - 1].m_unk0x04 -= m_desc.m_unk0x168;
	m_unk0xb8[(row << m_unk0x7c) + x].m_unk0x04 -= m_desc.m_unk0x168;
	m_unk0xb8[(row << m_unk0x7c) + x + 1].m_unk0x04 -= m_desc.m_unk0x168;
	m_unk0xb8[(y << m_unk0x7c) + x - 1].m_unk0x04 -= m_desc.m_unk0x168;
	m_unk0xb8[(y << m_unk0x7c) + x].m_unk0x04 -= m_desc.m_unk0x168;
	m_unk0xb8[(y << m_unk0x7c) + x + 1].m_unk0x04 -= m_desc.m_unk0x168;
	row = y + 1;
	m_unk0xb8[(row << m_unk0x7c) + x - 1].m_unk0x04 -= m_desc.m_unk0x168;
	m_unk0xb8[(row << m_unk0x7c) + x].m_unk0x04 -= m_desc.m_unk0x168;
	m_unk0xb8[(row << m_unk0x7c) + x + 1].m_unk0x04 -= m_desc.m_unk0x168;
}

// FUNCTION: LEGORACERS2 0x4f78b0
int cWaterSheet::VTable0x18(float p_time)
{
	if (m_unk0xb4 != 0) {
		m_unk0xb4 = 0;
		if (g_renderer->m_unk0x4d0 > 2) {
			int w = m_desc.m_unk0x150;
			if (m_desc.m_unk0x16c != 0) {
				m_unk0x80++;
				if (m_unk0x80 >= m_desc.m_unk0x16c) {
					m_unk0x80 = 0;
					Drop();
				}
			}

			m_unk0x70 = 0.0f;

			// The wave step (FUN_004f7c90, an inline member) is written out per cell class: first row,
			// middle rows (interior cells through a walking pointer), last row. The original inlines
			// the first five sites and calls the copy at 0x4f7c90 for the last row.
			int x;
			int y;
			FUN_004f7c90(0, 0, w - 1, 1, m_desc.m_unk0x154 - 1, 1);
			for (x = 1; x < m_desc.m_unk0x150 - 1; x++) {
				FUN_004f7c90(x, 0, x - 1, x + 1, m_desc.m_unk0x154 - 1, 1);
			}

			FUN_004f7c90(x, 0, x - 1, 0, m_desc.m_unk0x154 - 1, 1);

			sWaterSheetSample* p = &m_unk0xb8[m_desc.m_unk0x150];
			for (y = 1; y < m_desc.m_unk0x154 - 1; y++) {
				FUN_004f7c90(0, y, w - 1, 1, y - 1, y + 1);
				p++;
				for (x = 1; x < m_desc.m_unk0x150 - 1; x++) {
					FUN_inline_Step(p);
				}

				FUN_004f7c90(w - 1, y, w - 2, 0, y - 1, y + 1);
				p++;
			}

			FUN_004f7c90(0, y, w - 1, 1, m_desc.m_unk0x154 - 2, 0);
			for (x = 1; x < m_desc.m_unk0x150 - 1; x++) {
				FUN_004f7c90(x, y, x - 1, x + 1, m_desc.m_unk0x154 - 2, 0);
			}

			FUN_004f7c90(x, y, x - 1, 0, m_desc.m_unk0x154 - 2, 0);

			int count = m_unk0x94[0];
			m_unk0x70 = m_unk0x70 / (float) count;
			sWaterSheetSample* sample = m_unk0xb8;
			if (count > 0) {
				do {
					sample->m_unk0x00 = (sample->m_unk0x04 - m_unk0x70) + sample->m_unk0x00;
					sample++;
				} while (--count != 0);
			}

			m_unk0xa4 = -1;
		}
	}

	return 0;
}

// Vertex colour of the sheet as the vertex buffer stores it.
struct sWaterSheetColour {
	unsigned char m_b;
	unsigned char m_g;
	unsigned char m_r;
	unsigned char m_a;
};

// FUNCTION: LEGORACERS2 0x4f7d10
void cWaterSheet::UpdateVertexBuffer()
{
	int step = 1 << m_unk0xa4;
	float x0 = m_unk0x58 * -0.5f;
	int rowStep = m_desc.m_unk0x150 << m_unk0xa4;
	int perRow = m_desc.m_unk0x150 >> m_unk0xa4;
	int rows = ((m_desc.m_unk0x154 - 1) >> m_unk0xa4) + 1;
	float dx = 1.0f / (float) (perRow - 1);
	float dy = 1.0f / (float) (rows - 1);
	float xStep = dx * m_unk0x58;
	float zStep = dy * m_unk0x5c;
	float uStep = dx * m_desc.m_unk0x160;
	float vStep = dy * m_desc.m_unk0x164;
	if (m_unk0xcc->VTable0x04(0, rows * perRow, 1, 0) == 1) {
		int stride = m_unk0xcc->VTable0x2c();
		char* vertex = (char*) m_unk0xcc->VTable0x54(0);
		int normalOff = m_unk0xcc->VTable0x40();
		int colourOff = m_unk0xcc->VTable0x44();
		int uvOff = m_unk0xcc->VTable0x48(); int vOff = uvOff + 4;
		sWaterSheetColour colour;
		colour.m_r = FUN_inline_FloatToInt(
			(m_desc.m_material.m_ambient.m_r > 1.0f ? 1.0f : m_desc.m_material.m_ambient.m_r) * 255.0f
		);
		colour.m_g = FUN_inline_FloatToInt(
			(m_desc.m_material.m_ambient.m_g > 1.0f ? 1.0f : m_desc.m_material.m_ambient.m_g) * 255.0f
		);
		colour.m_b = FUN_inline_FloatToInt(
			(m_desc.m_material.m_ambient.m_b > 1.0f ? 1.0f : m_desc.m_material.m_ambient.m_b) * 255.0f
		);
		Vector pos;
		Vector normal;
		pos.m_z = m_unk0x5c * -0.5f;
		float v = 0.0f;
		int cur = 0;
		int next = rowStep;
		do {
			pos.m_x = x0;
			float u = 0.0f;
			int xi = step;
			float h = m_unk0xb8[cur].m_unk0x00;
			do {
				pos.m_y = h;
				h = m_unk0xb8[cur + xi].m_unk0x00;
				float gx = pos.m_y - h;
				normal.m_z = pos.m_y - m_unk0xb8[next + xi].m_unk0x00;
				float inv = 1.0f / (float) sqrt(normal.m_z * normal.m_z + gx * gx + 1.0f);
				normal.m_x = inv * gx;
				normal.m_y = inv;
				normal.m_z = inv * normal.m_z;
				colour.m_a = m_unk0x2a8[FUN_inline_FloatToInt(inv * 255.0f)];
				*(Vector*) vertex = pos;
				*(Vector*) (vertex + normalOff) = normal;
				*(sWaterSheetColour*) (vertex + colourOff) = colour;
				float du = normal.m_x * -0.05f;
				*(float*) (vertex + uvOff) = du + u;
				float dv = normal.m_z * -0.05f;
				*(float*) (vertex + vOff) = dv + v;
				vertex += stride;
				pos.m_x += xStep;
				u += uStep;
				xi = (xi + step) & m_unk0x78;
			} while (xi != step);

			pos.m_z += zStep;
			cur = next;
			next += rowStep;
			v += vStep;
			if (next >= m_unk0x74) {
				next -= m_unk0x74;
			}
		} while (cur != 0);

		m_unk0xcc->VTable0x08(1);
	}
}

static inline int FUN_inline_WsVisible(cCamera* p_camera, const Vector* p_pos, float p_radius)
{
	return p_camera->m_unk0x270[0].IsSphereInside(p_pos, p_radius);
}

// FUNCTION: LEGORACERS2 0x4f8050
void cWaterSheet::Render()
{
	if (FUN_inline_WsVisible(gpCurrentCamera, &m_desc.m_pos, m_unk0x68) == 1) {
		m_unk0xb4 = 1;
		Vector pos = m_desc.m_pos;
		float thr = 2.0f;
		Vector* cam = gpCurrentCamera->GetPos();
		pos -= *cam;
		float len = sqrt(pos.FUN_inline_LengthSq());
		float dist = len / m_unk0x68;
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
			UpdateVertexBuffer();
			int count = m_unk0x84[m_unk0xa4] - 2;
			m_unk0xd0->m_unk0x00 = count;
			int first = m_unk0x94[m_unk0xa4];
			m_unk0xd0->m_unk0x02 = first;
			m_unk0xd0->m_unk0x10 = (cIndexBufferView*) m_unk0xbc[m_unk0xa4];
		}

		if (m_desc.m_material.m_unk0x48 == 0) {
			VTable0x34(0);
		}
		else {
			int key = GetZOrder();
			g_renderer->m_unk0x7c->VTable0x00(5, 0, (cRenderGroup*) this, key);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4f81b0
int cWaterSheet::GetZOrder()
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
cRegisterWaterSheet g_waterSheetFactory = cRegisterWaterSheet("cWaterSheet");

// GLOBAL: LEGORACERS2 0x54b940
cObjectFactory* g_unk0x54b940 = &g_waterSheetFactory;

// FUNCTION: LEGORACERS2 0x4f8290
cObject* cRegisterWaterSheet::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cWaterSheet(p_desc);
}

// The description as the editor stores it (0x194 bytes): the same head and texture names, the
// other fields in another order, the material as its parameter block.
// SIZE 0x194
struct sWaterSheetFile {
	char m_head[0x34];        // 0x00
	sFileName m_unk0x34;      // 0x34
	sFileName m_unk0xb4;      // 0xb4
	Vector m_pos;              // 0x134
	int m_unk0x140;           // 0x140
	float m_unk0x144;         // 0x144
	float m_unk0x148;         // 0x148
	int m_unk0x14c;           // 0x14c
	float m_unk0x150;         // 0x150
	sMaterialParams m_params; // 0x154
	float m_unk0x170;         // 0x170
	float m_unk0x174;         // 0x174
	Quaternion m_rot;              // 0x178
	float m_unk0x188;         // 0x188
	int m_unk0x18c;           // 0x18c
	float m_unk0x190;         // 0x190
};

// FUNCTION: LEGORACERS2 0x4f82c0
int cRegisterWaterSheet::VTable0x0c(void* p_descV, int* p_size, int p_mode, unsigned int p_avail)
{
	sWaterSheetDesc* p_desc = (sWaterSheetDesc*) p_descV;
	if (p_mode != 1 || p_avail < 0x1d4) {
		return 0;
	}

	*p_size = 0x1d4;
	sWaterSheetFile rec = *(sWaterSheetFile*) p_desc;
	p_desc->m_unk0x16c = rec.m_unk0x14c;
	p_desc->m_unk0x34 = rec.m_unk0x34;
	p_desc->m_unk0x160 = rec.m_unk0x188;
	p_desc->m_unk0x164 = rec.m_unk0x188;
	p_desc->m_unk0x150 = rec.m_unk0x140;
	p_desc->m_unk0x154 = rec.m_unk0x18c;
	p_desc->m_material.Convert(rec.m_params);
	p_desc->m_rot = rec.m_rot;
	p_desc->m_pos = rec.m_pos;
	p_desc->m_unk0x1d0 = rec.m_unk0x174;
	p_desc->m_unk0x1cc = rec.m_unk0x170;
	p_desc->m_unk0xb4 = rec.m_unk0xb4;
	p_desc->m_unk0x170 = rec.m_unk0x150;
	p_desc->m_unk0x168 = rec.m_unk0x148;
	p_desc->m_unk0x158 = rec.m_unk0x144;
	p_desc->m_unk0x15c = rec.m_unk0x190;
	return 1;
}
