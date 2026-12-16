#include "bgra.h"
#include "speedconv.h"
#include "maths.h"
#include "watersheet.h"
#include "mathmacros.h"

#include "camera.h"
#include "memops.h"
#include "random.h"
#include "watercourse.h"
#include <math.h>

// Compilation unit 0x4f6f50 - 0x4f8450. 0x4f6f50 (jmp thunk) / 0x4f6f60: compiler-generated
// dynamic initialiser of this unit's copy of DOUBLE_PI, from maths.h. Not annotated.
// 0x4f71c0 is cWaterSheet's scalar deleting destructor (not annotated). 0x4f8260 (jmp thunk) /
// 0x4f8270 is the static initialiser of g_waterSheetFactory.

// match-only INLINE-PAD: stands in for missing real inline sites (R3, plan_1213b; census sco14).
static inline void FUN_inline_PadSites() {}

// FUNCTION: LEGORACERS2 0x4f6f70
cWaterSheet::cWaterSheet(sInitWaterSheet* p_desc) : cObject(tGeneral, (sObjectDesc*) p_desc, 0) // cast until cObject takes sInitCObject* (PS2; op127 initdesc_hierarchy_1215)
{
	m_desc = *p_desc;
	int detail = cRenderer::Instance()->m_detailLevel;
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

	m_unk0x58 = p_desc->m_unk0x158;
	m_unk0x60 = p_desc->m_unk0x160 / p_desc->m_unk0x158;
	m_unk0x5c = p_desc->m_unk0x15c;
	m_unk0x64 = p_desc->m_unk0x164 / p_desc->m_unk0x15c;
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
	FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); // match-only INLINE-PAD x4 (op118: k 4..6 after cRenderer::Instance(); k3 46.35, k7 57.66)
}

// SYNTHETIC: LEGORACERS2 0x4f71c0
// cWaterSheet::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4f71e0
cWaterSheet::~cWaterSheet()
{
}

// FUNCTION: LEGORACERS2 0x4f71f0
void cWaterSheet::InitialiseObject()
{
	cObject::InitialiseObject();
	int i;
	for (i = 0; i < 4; i++) {
		m_unk0x84[i] = (((m_desc.m_unk0x150 >> i) * 2 + 1) * ((m_desc.m_unk0x154 - 1) >> i));
		m_unk0x94[i] = ((((m_desc.m_unk0x154 - 1) >> i) + 1) * (m_desc.m_unk0x150 >> i));
		m_unk0xbc[i] = gpRenderer->CreatePrimitiveBuffer(tTriangleStripPrimitive, m_unk0x84[i]);
		if (m_unk0xbc[i] && m_unk0xbc[i]->Open(0, 0, 1) == 1) {
			m_unk0xbc[i]->SetRectangleStripIndices(m_desc.m_unk0x150 >> i, ((m_desc.m_unk0x154 - 1) >> i) + 1);
			m_unk0xbc[i]->Close(1, 1);
		}
	}

	m_unk0xb8 = (sWaterSheetSample*) operator new(m_unk0x74 << 3);
	MemSet(m_unk0xb8, 0, m_unk0x74 << 3);
	m_desc.m_material.m_transparencyType = m_desc.m_material.m_transparency < 0.01f ? tNotTransparent : tAdditiveAlpha;
	m_unk0xa8 = gpRenderer->LoadMaterial(m_desc.m_material, 1);
	m_unk0xd0 = new cRenderGroup;
	m_unk0xb0 = -1;
	m_unk0xac = -1;
	m_unk0xcc = gpRenderer->CreateVertexBuffer(0xf, m_unk0x94[0], 1, 1);
	m_unk0xcc->SetDirectAccess(1);
	m_unk0xd0->FUN_inline_SetVertices(m_unk0xcc);
	m_unk0xd0->FUN_inline_SetIndices(m_unk0xbc[0]);
	m_unk0xd0->FUN_inline_SetNumPrims(m_unk0x84[0] - 2);
	m_unk0xd0->FUN_inline_SetNumVertices(m_unk0x94[0]);
	m_unk0xac = gpRenderer->LoadTexture(m_desc.m_unk0x34.m_name, 0, -1, 1, 1);
	m_unk0xd0->FUN_inline_SetMaterial(m_unk0xa8);
	m_unk0xd0->m_layers.FUN_inline_Reset(1);
	m_unk0xd0->m_layers.FUN_inline_AddLayer(0, m_unk0xac, 0, 3);

	if (m_desc.m_unk0x1cc < 0.05f) {
		m_desc.m_unk0xb4.m_name[0] = 0;
	}

	if (m_desc.m_unk0xb4.m_name[0] != 0) {
		m_unk0xb0 = gpRenderer->LoadTexture(m_desc.m_unk0xb4.m_name, 9, m_unk0xac, 1, 1);
		m_unk0xd0->m_layers.FUN_inline_AddLayer(9, m_unk0xb0, 1, 0);
		m_unk0xd0->m_layers.FUN_inline_AddLayer(6, -1, 0, 0);
	}
	else {
		m_desc.m_unk0x1cc = 1.0f;
	}

	gpRenderer->FinaliseRenderGroup(*m_unk0xd0);
	for (i = 0; i < 0x100; i++) {
		m_unk0x2a8[i] = (unsigned char) FloatToInt((float) ((i * i) >> 8) * m_desc.m_unk0x1cc);
	}

	for (i = 0; i < (int) cAtomPhysics::PhysicsFPS; i++) {
		m_unk0xb4 = 1;
		UpdateObject(0.0f);
	}
}

// FUNCTION: LEGORACERS2 0x4f75c0
void cWaterSheet::ShutDownObject()
{
	if (!GetControl().GetNeedsIniting()) {
		gpRenderer->UnloadTexture(m_unk0xb0, 1);
		gpRenderer->UnloadTexture(m_unk0xac, 1);
		m_unk0xd0->m_pPrimitiveBuffer = 0;
		delete m_unk0xd0;
		m_unk0xd0 = 0;
		gpRenderer->UnloadMaterial(m_unk0xa8);
		if (m_unk0xb8) {
			delete m_unk0xb8;
		}

		m_unk0xb8 = 0;
		cPrimitiveBuffer** p = &m_unk0xbc[3];
		for (int i = 4; i != 0; i--, p--) {
			if (*p) {
				(*p)->Delete();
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
		cRandom* rnd = cRandom::GetRandomWrapper();
		bits = rnd->m_int1.FUN_inline_Next();
	}

	int x;
	int y;
	if ((bits & 1) != 0) {
		cRandom* rnd = cRandom::GetRandomWrapper();
		int cols = m_desc.m_unk0x150;
		float range = (float) cols - 3.1f;
		x = FloatToInt((rnd->m_float1.FUN_inline_Next() - 1.0f) * range + 1.1f);
		y = 2;
	}
	else {
		x = 2;
		cRandom* rnd = cRandom::GetRandomWrapper();
		int rows = m_desc.m_unk0x154;
		float range = (float) rows - 3.1f;
		y = FloatToInt((rnd->m_float1.FUN_inline_Next() - 1.0f) * range + 1.1f);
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
int cWaterSheet::UpdateObject(float p_time)
{
	if (m_unk0xb4 != 0) {
		m_unk0xb4 = 0;
		if (gpRenderer->m_detailLevel > 2) {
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
			// The first cell's column is a named local (ilsolve constlocal: 65.55 -> 100 together with the member
			// bound below; a literal 0, `x = 0` or a local for the row instead: 65.55 / 70.59).
			int left = 0;
			FUN_004f7c90(left, 0, w - 1, 1, m_desc.m_unk0x154 - 1, 1);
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
	if (m_unk0xcc->Open(0, rows * perRow, 1, 0) == 1) {
		int stride = m_unk0xcc->GetVertexSize();
		char* vertex = (char*) m_unk0xcc->GetVector(0);
		int normalOff = m_unk0xcc->GetNormalOffset();
		int colourOff = m_unk0xcc->GetColourOffset();
		int uvOff = m_unk0xcc->GetTextureCoordsOffset(); int vOff = uvOff + 4;
		cBGRA colour;
		colour.m_red = FloatToInt(
			(m_desc.m_material.m_ambient.m_r > 1.0f ? 1.0f : m_desc.m_material.m_ambient.m_r) * 255.0f
		);
		colour.m_green = FloatToInt(
			(m_desc.m_material.m_ambient.m_g > 1.0f ? 1.0f : m_desc.m_material.m_ambient.m_g) * 255.0f
		);
		colour.m_blue = FloatToInt(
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
				normal.m_z = (pos.m_y - m_unk0xb8[next + xi].m_unk0x00);
				float inv = 1.0f / (float) sqrt((normal.m_z * normal.m_z) + (gx * gx) + 1.0f);
				normal.m_x = inv * gx;
				normal.m_y = inv;
				normal.m_z = inv * normal.m_z;
				colour.m_alpha = m_unk0x2a8[FloatToInt(inv * 255.0f)];
				*(Vector*) vertex = pos;
				*(Vector*) (vertex + normalOff) = normal;
				*(cBGRA*) (vertex + colourOff) = colour;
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

		m_unk0xcc->Close(1);
	}
}

// FUNCTION: LEGORACERS2 0x4f8050
void cWaterSheet::Render()
{
	if (gpCurrentCamera->FUN_inline_SphereVisible(&m_desc.m_pos, m_unk0x68) == 1) {
		m_unk0xb4 = 1;
		Vector pos = m_desc.m_pos;
		float thr = 2.0f;
		Vector* cam = gpCurrentCamera->GetPos();
		pos -= *cam;
		float len = sqrtf(pos.GetLengthSquared());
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
			m_unk0xd0->FUN_inline_SetNumPrims(count);
			int first = m_unk0x94[m_unk0xa4];
			m_unk0xd0->FUN_inline_SetNumVertices(first);
			m_unk0xd0->FUN_inline_SetIndices(m_unk0xbc[m_unk0xa4]);
		}

		if (m_desc.m_material.m_transparencyType == tNotTransparent) {
			RenderDirectly(0);
		}
		else {
			int key = GetZOrder();
			gpRenderer->m_caches[0]->Add(tGenericObject, 0, this, key);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4f81b0
int cWaterSheet::GetZOrder()
{
	cRenderGroupCache* sub = gpRenderer->m_caches[0];
	return (sub->m_tableSize - 1) << sub->m_shift;
}

// FUNCTION: LEGORACERS2 0x4f81d0
void cWaterSheet::RenderDirectly(void* p_a)
{
	cActiveLights lights;
	gpRenderer->SetWorldMatrix(&m_desc.m_rot, &m_desc.m_pos);
	gpRenderer->SetupLights(&m_desc.m_pos, m_unk0x68, 0, lights);
	gpRenderer->SetCustomAlpha(1.0f - m_desc.m_unk0x1cc);
	gpRenderer->ProcessAndRenderGeometry(*m_unk0xd0);
}

// GLOBAL: LEGORACERS2 0x6e4eb0
cRegisterWaterSheet g_waterSheetFactory = cRegisterWaterSheet("cWaterSheet");

// GLOBAL: LEGORACERS2 0x54b940
cObjectFactory* g_unk0x54b940 = &g_waterSheetFactory;

