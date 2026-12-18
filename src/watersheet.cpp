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

// match-only INLINE-PAD: stands in for missing real inline sites.
static inline void FUN_inline_PadSites() {}

// FUNCTION: LEGORACERS2 0x4f6f70
cWaterSheet::cWaterSheet(sInitWaterSheet* p_desc) : cObject(tGeneral, p_desc, 0)
{
	m_desc = *p_desc;
	int detail = cRenderer::Instance()->m_detailLevel;
	if (detail <= 3) {
		if (m_desc.m_gridW > 1 && m_desc.m_gridH > 1) {
			float speed = m_desc.m_waveSpeed * 0.5f;
			m_desc.m_gridW--;
			m_desc.m_gridH--;
			m_desc.m_waveSpeed = speed;
		}
	}
	else if (detail > 9) {
		if (m_desc.m_gridW < 4 && m_desc.m_gridH < 4) {
			float speed = m_desc.m_waveSpeed;
			m_desc.m_gridW++;
			m_desc.m_gridH++;
			speed += speed;
			m_desc.m_waveSpeed = speed;
		}
	}

	int w = 1 << (m_desc.m_gridW + 3);
	m_rowShift = 0;
	int h = 1 << (m_desc.m_gridH + 3);
	m_desc.m_gridW = w;
	m_desc.m_gridH = h + 1;
	m_dropCounter = m_desc.m_dropInterval;
	m_numSamples = m_desc.m_gridH * w;
	m_columnMask = w - 1;
	m_gridAspect = (float) w / (float) m_desc.m_gridH;
	while (!(w & 1)) {
		w >>= 1;
		m_rowShift++;
	}

	m_sheetSizeX = p_desc->m_sizeX;
	m_unk0x60 = p_desc->m_uScale / p_desc->m_sizeX;
	m_sheetSizeZ = p_desc->m_sizeZ;
	m_unk0x64 = p_desc->m_vScale / p_desc->m_sizeZ;
	float big = __max(m_sheetSizeX, m_sheetSizeZ);
	float half = big * 0.5f;
	float sq = half * half;
	m_radius = sqrt(sq + sq);
	for (int i = 0; i < 4; i++) {
		m_numIndices[i] = 0;
		m_numVertices[i] = 0;
		m_indexBuffers[i] = 0;
	}

	m_samples = 0;
	m_vertexBuffer = 0;
	m_renderGroup = 0;
	m_lod = -1;
	FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); // match-only INLINE-PAD x4 (k 4..6)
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
		m_numIndices[i] = (((m_desc.m_gridW >> i) * 2 + 1) * ((m_desc.m_gridH - 1) >> i));
		m_numVertices[i] = ((((m_desc.m_gridH - 1) >> i) + 1) * (m_desc.m_gridW >> i));
		m_indexBuffers[i] = gpRenderer->CreatePrimitiveBuffer(tTriangleStripPrimitive, m_numIndices[i]);
		if (m_indexBuffers[i] && m_indexBuffers[i]->Open(0, 0, 1) == 1) {
			m_indexBuffers[i]->SetRectangleStripIndices(m_desc.m_gridW >> i, ((m_desc.m_gridH - 1) >> i) + 1);
			m_indexBuffers[i]->Close(1, 1);
		}
	}

	m_samples = (sWaterSheetSample*) operator new(m_numSamples << 3);
	MemSet(m_samples, 0, m_numSamples << 3);
	m_desc.m_material.m_transparencyType = m_desc.m_material.m_transparency < 0.01f ? tNotTransparent : tAdditiveAlpha;
	m_materialId = gpRenderer->LoadMaterial(m_desc.m_material, 1);
	m_renderGroup = new cRenderGroup;
	m_secondTextureId = -1;
	m_textureId = -1;
	m_vertexBuffer = gpRenderer->CreateVertexBuffer(0xf, m_numVertices[0], 1, 1);
	m_vertexBuffer->SetDirectAccess(1);
	m_renderGroup->FUN_inline_SetVertices(m_vertexBuffer);
	m_renderGroup->FUN_inline_SetIndices(m_indexBuffers[0]);
	m_renderGroup->FUN_inline_SetNumPrims(m_numIndices[0] - 2);
	m_renderGroup->FUN_inline_SetNumVertices(m_numVertices[0]);
	m_textureId = gpRenderer->LoadTexture(m_desc.m_textureName.m_name, tMapTypeBase, -1, 1, 1);
	m_renderGroup->FUN_inline_SetMaterial(m_materialId);
	m_renderGroup->m_layers.FUN_inline_Reset(1);
	m_renderGroup->m_layers.FUN_inline_AddLayer(0, m_textureId, 0, 3);

	if (m_desc.m_reflectStrength < 0.05f) {
		m_desc.m_secondTextureName.m_name[0] = 0;
	}

	if (m_desc.m_secondTextureName.m_name[0] != 0) {
		m_secondTextureId = gpRenderer->LoadTexture(m_desc.m_secondTextureName.m_name, tMapTypeReflect, m_textureId, 1, 1);
		m_renderGroup->m_layers.FUN_inline_AddLayer(9, m_secondTextureId, 1, 0);
		m_renderGroup->m_layers.FUN_inline_AddLayer(6, -1, 0, 0);
	}
	else {
		m_desc.m_reflectStrength = 1.0f;
	}

	gpRenderer->FinaliseRenderGroup(*m_renderGroup);
	for (i = 0; i < 0x100; i++) {
		m_alphaTable[i] = (unsigned char) FloatToInt((float) ((i * i) >> 8) * m_desc.m_reflectStrength);
	}

	for (i = 0; i < (int) cAtomPhysics::PhysicsFPS; i++) {
		m_needsUpdate = 1;
		UpdateObject(0.0f);
	}
}

// FUNCTION: LEGORACERS2 0x4f75c0
void cWaterSheet::ShutDownObject()
{
	if (!GetControl().GetNeedsIniting()) {
		gpRenderer->UnloadTexture(m_secondTextureId, 1);
		gpRenderer->UnloadTexture(m_textureId, 1);
		m_renderGroup->m_pPrimitiveBuffer = 0;
		delete m_renderGroup;
		m_renderGroup = 0;
		gpRenderer->UnloadMaterial(m_materialId);
		if (m_samples) {
			delete m_samples;
		}

		m_samples = 0;
		cPrimitiveBuffer** p = &m_indexBuffers[3];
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
	if (m_gridAspect > 2.0f) {
		bits = 1;
	}
	else if (m_gridAspect < 0.5f) {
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
		int cols = m_desc.m_gridW;
		float range = (float) cols - 3.1f;
		x = FloatToInt((rnd->m_float1.FUN_inline_Next() - 1.0f) * range + 1.1f);
		y = 2;
	}
	else {
		x = 2;
		cRandom* rnd = cRandom::GetRandomWrapper();
		int rows = m_desc.m_gridH;
		float range = (float) rows - 3.1f;
		y = FloatToInt((rnd->m_float1.FUN_inline_Next() - 1.0f) * range + 1.1f);
	}

	int row = y - 1;
	m_samples[(row << m_rowShift) + x - 1].m_velocity -= m_desc.m_dropStrength;
	m_samples[(row << m_rowShift) + x].m_velocity -= m_desc.m_dropStrength;
	m_samples[(row << m_rowShift) + x + 1].m_velocity -= m_desc.m_dropStrength;
	m_samples[(y << m_rowShift) + x - 1].m_velocity -= m_desc.m_dropStrength;
	m_samples[(y << m_rowShift) + x].m_velocity -= m_desc.m_dropStrength;
	m_samples[(y << m_rowShift) + x + 1].m_velocity -= m_desc.m_dropStrength;
	row = y + 1;
	m_samples[(row << m_rowShift) + x - 1].m_velocity -= m_desc.m_dropStrength;
	m_samples[(row << m_rowShift) + x].m_velocity -= m_desc.m_dropStrength;
	m_samples[(row << m_rowShift) + x + 1].m_velocity -= m_desc.m_dropStrength;
}

// FUNCTION: LEGORACERS2 0x4f78b0
int cWaterSheet::UpdateObject(float p_time)
{
	if (m_needsUpdate != 0) {
		m_needsUpdate = 0;
		if (gpRenderer->m_detailLevel > 2) {
			int w = m_desc.m_gridW;
			if (m_desc.m_dropInterval != 0) {
				m_dropCounter++;
				if (m_dropCounter >= m_desc.m_dropInterval) {
					m_dropCounter = 0;
					Drop();
				}
			}

			m_averageHeight = 0.0f;

			// One wave step over the grid: first row, middle rows (interior cells through a walking
			// pointer), last row. The rows and columns wrap around.
			int x;
			int y;
			// The first cell's column must stay a named local, and the loop bound below the member.
			int left = 0;
			StepCell(left, 0, w - 1, 1, m_desc.m_gridH - 1, 1);
			for (x = 1; x < m_desc.m_gridW - 1; x++) {
				StepCell(x, 0, x - 1, x + 1, m_desc.m_gridH - 1, 1);
			}

			StepCell(x, 0, x - 1, 0, m_desc.m_gridH - 1, 1);

			sWaterSheetSample* p = &m_samples[m_desc.m_gridW];
			for (y = 1; y < m_desc.m_gridH - 1; y++) {
				StepCell(0, y, w - 1, 1, y - 1, y + 1);
				p++;
				for (x = 1; x < m_desc.m_gridW - 1; x++) {
					FUN_inline_Step(p);
				}

				StepCell(w - 1, y, w - 2, 0, y - 1, y + 1);
				p++;
			}

			StepCell(0, y, w - 1, 1, m_desc.m_gridH - 2, 0);
			for (x = 1; x < m_desc.m_gridW - 1; x++) {
				StepCell(x, y, x - 1, x + 1, m_desc.m_gridH - 2, 0);
			}

			StepCell(x, y, x - 1, 0, m_desc.m_gridH - 2, 0);

			int count = m_numVertices[0];
			m_averageHeight = m_averageHeight / (float) count;
			sWaterSheetSample* sample = m_samples;
			if (count > 0) {
				do {
					sample->m_height = (sample->m_velocity - m_averageHeight) + sample->m_height;
					sample++;
				} while (--count != 0);
			}

			m_lod = -1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f7d10
void cWaterSheet::UpdateVertexBuffer()
{
	int step = 1 << m_lod;
	float x0 = m_sheetSizeX * -0.5f;
	int rowStep = m_desc.m_gridW << m_lod;
	int perRow = m_desc.m_gridW >> m_lod;
	int rows = ((m_desc.m_gridH - 1) >> m_lod) + 1;
	float dx = 1.0f / (float) (perRow - 1);
	float dy = 1.0f / (float) (rows - 1);
	float xStep = dx * m_sheetSizeX;
	float zStep = dy * m_sheetSizeZ;
	float uStep = dx * m_desc.m_uScale;
	float vStep = dy * m_desc.m_vScale;
	if (m_vertexBuffer->Open(0, rows * perRow, 1, 0) == 1) {
		int stride = m_vertexBuffer->GetVertexSize();
		char* vertex = (char*) m_vertexBuffer->GetVector(0);
		int normalOff = m_vertexBuffer->GetNormalOffset();
		int colourOff = m_vertexBuffer->GetColourOffset();
		int uvOff = m_vertexBuffer->GetTextureCoordsOffset(); int vOff = uvOff + 4;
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
		pos.m_z = m_sheetSizeZ * -0.5f;
		float v = 0.0f;
		int cur = 0;
		int next = rowStep;
		do {
			pos.m_x = x0;
			float u = 0.0f;
			int xi = step;
			float h = m_samples[cur].m_height;
			do {
				pos.m_y = h;
				h = m_samples[cur + xi].m_height;
				float gx = pos.m_y - h;
				normal.m_z = (pos.m_y - m_samples[next + xi].m_height);
				float inv = 1.0f / (float) sqrt((normal.m_z * normal.m_z) + (gx * gx) + 1.0f);
				normal.m_x = inv * gx;
				normal.m_y = inv;
				normal.m_z = inv * normal.m_z;
				colour.m_alpha = m_alphaTable[FloatToInt(inv * 255.0f)];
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
				xi = (xi + step) & m_columnMask;
			} while (xi != step);

			pos.m_z += zStep;
			cur = next;
			next += rowStep;
			v += vStep;
			if (next >= m_numSamples) {
				next -= m_numSamples;
			}
		} while (cur != 0);

		m_vertexBuffer->Close(1);
	}
}

// FUNCTION: LEGORACERS2 0x4f8050
void cWaterSheet::Render()
{
	if (gpCurrentCamera->FUN_inline_SphereVisible(&m_desc.m_pos, m_radius) == 1) {
		m_needsUpdate = 1;
		Vector pos = m_desc.m_pos;
		float thr = 2.0f;
		Vector* cam = gpCurrentCamera->GetPos();
		pos -= *cam;
		float len = sqrtf(pos.GetLengthSquared());
		float dist = len / m_radius;
		int lod = 3;
		for (int i = 0; i < 4; i++) {
			if (dist < thr) {
				lod = i;
				break;
			}

			thr += thr;
		}

		if (m_lod != lod) {
			m_lod = lod;
			UpdateVertexBuffer();
			int count = m_numIndices[m_lod] - 2;
			m_renderGroup->FUN_inline_SetNumPrims(count);
			int first = m_numVertices[m_lod];
			m_renderGroup->FUN_inline_SetNumVertices(first);
			m_renderGroup->FUN_inline_SetIndices(m_indexBuffers[m_lod]);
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
	gpRenderer->SetupLights(&m_desc.m_pos, m_radius, 0, lights);
	gpRenderer->SetCustomAlpha(1.0f - m_desc.m_reflectStrength);
	gpRenderer->ProcessAndRenderGeometry(*m_renderGroup);
}

// GLOBAL: LEGORACERS2 0x6e4eb0
cRegisterWaterSheet g_waterSheetFactory = cRegisterWaterSheet("cWaterSheet");

// GLOBAL: LEGORACERS2 0x54b940
cObjectFactory* pRegisterWaterSheet = &g_waterSheetFactory;

