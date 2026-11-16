#include "maths.h"
#include "watersheet.h"
#include "engineconsts.h" // g_unk0x52f49c defined here (external)

#include "camera.h"
#include "memops.h"
#include "random.h"
#include "watercourse.h"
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
	h++;
	m_unk0x74 = h * w;
	m_desc.m_unk0x154 = h;
	m_unk0x80 = m_desc.m_unk0x16c;
	m_unk0x78 = w - 1;
	m_unk0x6c = (float) w / (float) h;
	for (; (w & 1) == 0; w >>= 1) {
		m_unk0x7c++;
	}

	sWaterSheetDesc* desc = (sWaterSheetDesc*) p_desc;
	m_unk0x58 = desc->m_unk0x158;
	m_unk0x60 = desc->m_unk0x160 / desc->m_unk0x158;
	m_unk0x5c = desc->m_unk0x15c;
	m_unk0x64 = desc->m_unk0x164 / desc->m_unk0x15c;
	float big;
	if (m_unk0x5c < m_unk0x58) {
		big = m_unk0x58;
	}
	else {
		big = m_unk0x5c;
	}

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

// FUNCTION: LEGORACERS2 0x4f71e0
cWaterSheet::~cWaterSheet()
{
}

// FUNCTION: LEGORACERS2 0x4f71f0
void cWaterSheet::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	int i;
	for (i = 0; i < 4; i++) {
		m_unk0x84[i] = (((m_desc.m_unk0x150 >> i) * 2 + 1) * ((m_desc.m_unk0x154 - 1) >> i));
		m_unk0x94[i] = ((((m_desc.m_unk0x154 - 1) >> i) + 1) * (m_desc.m_unk0x150 >> i));
		cWaterIndexBuffer* indices = (cWaterIndexBuffer*) g_renderer->VTable0x100(1, m_unk0x84[i]);
		m_unk0xbc[i] = indices;
		if (indices && indices->VTable0x04(0, 0, 1) == 1) {
			indices->FUN_004bdf80(m_desc.m_unk0x150 >> i, ((m_desc.m_unk0x154 - 1) >> i) + 1);
			m_unk0xbc[i]->VTable0x08(1, 1);
		}
	}

	m_unk0xb8 = (sWaterSheetSample*) operator new(m_unk0x74 << 3);
	MemSet(m_unk0xb8, 0, m_unk0x74 << 3);
	m_desc.m_material.m_unk0x48 = 0.01f <= m_desc.m_material.m_unk0x44;
	m_unk0xa8 = g_renderer->FUN_004c0770(&m_desc.m_material, 1);
	sModelMesh* mesh = new sModelMesh;
	m_unk0xd0 = mesh;
	m_unk0xb0 = -1;
	m_unk0xac = -1;
	m_unk0xcc = g_renderer->VTable0x44(0xf, m_unk0x94[0], 1, 1);
	m_unk0xcc->VTable0x1c(1);
	m_unk0xd0->m_unk0x0c = m_unk0xcc;
	m_unk0xd0->m_unk0x10 = m_unk0xbc[0];
	m_unk0xd0->m_unk0x00 = m_unk0x84[0] - 2;
	m_unk0xd0->m_unk0x02 = m_unk0x94[0];
	m_unk0xac = g_renderer->FUN_004c0b70(m_desc.m_unk0x34.m_name, 0, -1, 1, 1);
	m_unk0xd0->m_unk0x04 = m_unk0xa8;
	sModelMeshLayers& layers = m_unk0xd0->m_layers;
	layers.m_mask = 0;
	layers.m_count = 0;
	layers.m_unk0x07 = 1;
	{
		sUnk0x08 layer;
		layer.m_unk0x00 = 0;
		layer.m_unk0x04.m_unk0x00 = m_unk0xac;
		layer.m_unk0x04.m_unk0x02 = 0;
		layer.m_unk0x04.m_unk0x03 = 3;
		m_unk0xd0->m_layers.FUN_inline_Add(layer);
	}

	if (m_desc.m_unk0x1cc < 0.05f) {
		m_desc.m_unk0xb4.m_name[0] = 0;
	}

	if (m_desc.m_unk0xb4.m_name[0] != 0) {
		m_unk0xb0 = g_renderer->FUN_004c0b70(m_desc.m_unk0xb4.m_name, 9, m_unk0xac, 1, 1);
		sUnk0x08 layer;
		layer.m_unk0x00 = 9;
		layer.m_unk0x04.m_unk0x00 = (short) m_unk0xb0;
		layer.m_unk0x04.m_unk0x02 = 1;
		layer.m_unk0x04.m_unk0x03 = 0;
		m_unk0xd0->m_layers.FUN_inline_Add(layer);
		sUnk0x08 layer2;
		layer2.m_unk0x00 = 6;
		layer2.m_unk0x04.m_unk0x00 = -1;
		layer2.m_unk0x04.m_unk0x02 = 0;
		layer2.m_unk0x04.m_unk0x03 = 0;
		m_unk0xd0->m_layers.FUN_inline_Add(layer2);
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
		cIndexBufferView** p = &m_unk0xbc[3];
		for (int i = 4; i != 0; i--, p--) {
			if (*p) {
				(*p)->VTable0x00();
				*p = 0;
			}
		}
	}

	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x4f7690
void cWaterSheet::FUN_004f7690()
{
	unsigned int bits;
	if (m_unk0x6c <= 2.0f) {
		if (m_unk0x6c < 0.5f) {
			bits = 0;
		}
		else {
			bits = FUN_004b99b0()->m_int1.FUN_inline_Next();
		}
	}
	else {
		bits = 1;
	}

	int x;
	int y;
	if ((bits & 1) == 0) {
		x = 2;
		float range = (float) m_desc.m_unk0x154 - 3.1f;
		y = FUN_inline_FloatToInt((FUN_004b99b0()->m_float1.FUN_inline_Next() - 1.0f) * range + 1.1f);
	}
	else {
		float range = (float) m_desc.m_unk0x150 - 3.1f;
		x = FUN_inline_FloatToInt((FUN_004b99b0()->m_float1.FUN_inline_Next() - 1.0f) * range + 1.1f);
		y = 2;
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
					FUN_004f7690();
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
					count--;
					sample->m_unk0x00 = (sample->m_unk0x04 - m_unk0x70) + sample->m_unk0x00;
					sample++;
				} while (count != 0);
			}

			m_unk0xa4 = -1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f7d10
void cWaterSheet::FUN_004f7d10()
{
	int lod = m_unk0xa4;
	int rowStep = m_desc.m_unk0x150 << lod;
	int perRow = m_desc.m_unk0x150 >> lod;
	float x0 = m_unk0x58 * -0.5f;
	int step = 1 << lod;
	int rows = (m_desc.m_unk0x154 - 1) >> lod;
	float dx = 1.0f / (float) (perRow - 1);
	float dy = 1.0f / (float) rows;
	float sizeX = m_unk0x58;
	float sizeY = m_unk0x5c;
	float uScale = m_desc.m_unk0x160;
	float vScale = m_desc.m_unk0x164;
	if (m_unk0xcc->VTable0x04(0, (rows + 1) * perRow, 1, 0) == 1) {
		int stride = m_unk0xcc->VTable0x2c();
		float* pos = m_unk0xcc->VTable0x54(0);
		int normalOff = m_unk0xcc->VTable0x40();
		int colourOff = m_unk0xcc->VTable0x44();
		int uvOff = m_unk0xcc->VTable0x48();
		float r;
		if (m_desc.m_material.m_ambient.m_r <= 1.0f) {
			r = m_desc.m_material.m_ambient.m_r;
		}
		else {
			r = 1.0f;
		}

		float g;
		if (m_desc.m_material.m_ambient.m_g <= 1.0f) {
			g = m_desc.m_material.m_ambient.m_g;
		}
		else {
			g = 1.0f;
		}

		unsigned char g8 = (unsigned char) FUN_inline_FloatToInt(g * 255.0f);
		unsigned char r8 = (unsigned char) FUN_inline_FloatToInt(r * 255.0f);
		float b;
		if (m_desc.m_material.m_ambient.m_b <= 1.0f) {
			b = m_desc.m_material.m_ambient.m_b;
		}
		else {
			b = 1.0f;
		}

		unsigned char b8 = (unsigned char) FUN_inline_FloatToInt(b * 255.0f);
		unsigned int rgb = ((unsigned int) r8 << 16) | ((unsigned int) g8 << 8) | b8;
		float z = m_unk0x5c * -0.5f;
		float v = 0.0f;
		int cur = 0;
		int next = rowStep;
		int last;
		do {
			last = next;
			float u = 0.0f;
			unsigned int* colour = (unsigned int*) ((char*) pos + colourOff);
			int xi = step;
			float h = m_unk0xb8[cur].m_unk0x00;
			float x = x0;
			while (1) {
				float h1 = m_unk0xb8[cur + xi].m_unk0x00;
				float gx = h - h1;
				float gy = h - m_unk0xb8[next + xi].m_unk0x00;
				float inv = 1.0f / (float) sqrt(gx * gx + gy * gy + 1.0f);
				unsigned int alpha = m_unk0x2a8[FUN_inline_FloatToInt(inv * 255.0f)];
				unsigned int argb = (alpha << 24) | rgb;
				float uOff = inv * gx * -0.05f;
				pos[0] = x;
				pos[1] = h;
				pos[2] = z;
				float* normal = (float*) ((char*) pos + normalOff);
				normal[0] = inv * gx;
				normal[1] = inv;
				normal[2] = inv * gy;
				*colour = argb;
				float* uv = (float*) ((char*) pos + uvOff);
				uv[0] = uOff + u;
				uv[1] = inv * gy * -0.05f + v;
				x = x + dx * sizeX;
				pos = (float*) ((char*) pos + stride);
				colour = (unsigned int*) ((char*) colour + stride);
				u = u + dx * uScale;
				xi = (xi + step) & m_unk0x78;
				if (xi == step) {
					break;
				}

				h = h1;
			}

			z = z + dy * sizeY;
			int after = next + rowStep;
			cur = next;
			v = v + dy * vScale;
			next = after;
			if (m_unk0x74 <= after) {
				next = after - m_unk0x74;
			}
		} while (last != 0);

		m_unk0xcc->VTable0x08(1);
	}
}

// FUNCTION: LEGORACERS2 0x4f8050
void cWaterSheet::FUN_004aa790()
{
	float radius = m_unk0x68;
	if (g_unk0x679ef0->m_unk0x270[0].FUN_004aa730(&m_desc.m_pos, radius) == 1) {
		m_unk0xb4 = 1;
		sVec3 pos = m_desc.m_pos;
		float thr = 2.0f;
		sVec3* cam = ((cMobileBody*) g_unk0x679ef0)->GetPos();
		pos -= *cam;
		float dist = sqrt(pos.m_x * pos.m_x + (pos.m_y * pos.m_y + pos.m_z * pos.m_z)) / m_unk0x68;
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

		if (m_desc.m_material.m_unk0x48 == 0) {
			VTable0x34(0);
		}
		else {
			g_renderer->m_unk0x7c->VTable0x00(5, 0, (sModelMesh*) this, FUN_004f81b0());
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
cWaterSheetFactory g_waterSheetFactory = cWaterSheetFactory("cWaterSheet");

// GLOBAL: LEGORACERS2 0x54b940
cObjectFactory* g_unk0x54b940 = &g_waterSheetFactory;

// FUNCTION: LEGORACERS2 0x4f8290
cObject* cWaterSheetFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cWaterSheet(p_desc);
}

// FUNCTION: LEGORACERS2 0x4f82c0
int cWaterSheetFactory::VTable0x0c(void* p_descV, int* p_size, int p_mode, unsigned int p_avail)
{
	sWaterSheetDesc* p_desc = (sWaterSheetDesc*) p_descV;
	if (p_mode != 1 || p_avail < 0x1d4) {
		return 0;
	}

	*p_size = 0x1d4;
	sWaterSheetFileRec rec = *(sWaterSheetFileRec*) p_desc;
	int* w = rec.m_w;
	int* d = (int*) p_desc;
	d[0x16c / 4] = w[0x14c / 4];
	for (int i = 0; i < 0x20; i++) {
		d[0x34 / 4 + i] = w[0x34 / 4 + i];
	}

	d[0x150 / 4] = w[0x140 / 4];
	d[0x160 / 4] = w[0x188 / 4];
	d[0x164 / 4] = w[0x188 / 4];
	d[0x154 / 4] = w[0x18c / 4];
	p_desc->m_material.FUN_004c11e0(*(sMaterialParams*) &w[0x154 / 4]);
	d[0x140 / 4] = w[0x178 / 4];
	d[0x144 / 4] = w[0x17c / 4];
	d[0x148 / 4] = w[0x180 / 4];
	d[0x14c / 4] = w[0x184 / 4];
	d[0x134 / 4] = w[0x134 / 4];
	d[0x138 / 4] = w[0x138 / 4];
	d[0x13c / 4] = w[0x13c / 4];
	d[0x1d0 / 4] = w[0x174 / 4];
	d[0x1cc / 4] = w[0x170 / 4];
	d[0x168 / 4] = w[0x148 / 4];
	for (int j = 0; j < 0x20; j++) {
		d[0xb4 / 4 + j] = w[0xb4 / 4 + j];
	}

	d[0x158 / 4] = w[0x144 / 4];
	d[0x170 / 4] = w[0x150 / 4];
	d[0x15c / 4] = w[0x190 / 4];
	return 1;
}
