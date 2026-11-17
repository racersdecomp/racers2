#include "maths.h"
#include "watercourse.h"

#include "bezier.h"
#include "camera.h"
#include "generalmobile.h"
#include "memmanager.h"
#include "overlay.h" // sVec2
#include <math.h>
#include <string.h>

// This unit's pi in .rdata (maths.h g_pi as emitted here); match-only name so reccmp pairs it (rule D3).
// GLOBAL: LEGORACERS2 0x53742c
static const float c_pi = 3.1415927f;

// VC6 leaks the variable of a for loop into the enclosing scope; give it standard scoping.
#define for if (0) {} else for

// Compilation unit 0x500280 - 0x501b20. 0x500270 (jmp thunk) / 0x500280 is the compiler-generated
// dynamic initialiser of this unit's copy of g_twoPi, from maths.h (not annotated).
// 0x501ac0 (jmp thunk) / 0x501ad0 is the static initialiser of g_waterCourseFactory.

// Scale of each of the four ripple octaves (16.16 fixed point multipliers).
// GLOBAL: LEGORACERS2 0x54ba4c
static int g_waterOctaves[4] = {65536, 32768, 16384, 50000};

// Shared sine table (256 entries over a full turn), filled on first use.
static inline float FUN_inline_SinTable(int p_index)
{
	if (g_sineTableReady == 0) {
		FUN_004a5e10(g_sineTable, 0x100);
		g_sineTableReady = 1;
	}

	return g_sineTable[p_index];
}

// Render queue object at g_unk0x549dfc + 0x7c, as far as FUN_004aa790 reads it.
struct sWaterCourseRenderSub {
	int m_unk0x00;
	char m_unk0x04[0x10];
	int m_unk0x14; // 0x14 shift
	int m_unk0x18;
	int m_unk0x1c; // 0x1c
};

// Four floats built as one temporary and copied (the description's colours).
struct sWaterColour {
	sWaterColour(float p_r, float p_g, float p_b, float p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}

	float m_r; // 0x00
	float m_g; // 0x04
	float m_b; // 0x08
	float m_a; // 0x0c
};

// FUNCTION: LEGORACERS2 0x500290
sWaterCourseDesc::sWaterCourseDesc() : m_head(0, sName24("NoName"), sName24(g_unk0x553888))
{
	m_origin.FUN_inline_Set(0.0f, 0.0f, 0.0f);
	m_unk0x188 = 0;
	m_unk0x194 = 0;
	m_unk0x18c = 0;
	m_numPoints = 8;

	sVec3C p(-15.0f, 0.0f, 0.0f);
	for (int i = 0; i < m_numPoints; i++) {
		*(sVec3*) &m_points[i].m_x = p;
		m_points[i].m_length = 1.0f;
		m_points[i].m_width = 5.0f;
		p += sVec3C(10.0f, 0.0f, 0.0f);
	}

	*(sWaterColour*) m_colour0 = sWaterColour(0.5f, 0.5f, 0.5f, 0.0f);
	*(sWaterColour*) m_unk0x150 = sWaterColour(1.0f, 1.0f, 1.0f, 0.0f);
	*(sWaterColour*) m_unk0x160 = sWaterColour(0.2f, 0.2f, 0.2f, 0.0f);
	*(sWaterColour*) m_unk0x170 = sWaterColour(0.0f, 0.0f, 0.0f, 0.0f);
	m_unk0x180 = 10.0f;
	m_unk0x184 = 0;
	m_unk0x188 = 0;
	m_texture0.m_name[0] = 0;
	m_scrollSpeed0 = 1.0f;
	m_scrollSpeed1 = 1.0f;
	m_rippleScale = 1.0f;
	m_rippleBuild = 1.0f;
	m_unk0x1a8 = 0;
	m_texture1.m_name[0] = 0;
	m_detail = 1;
	m_reverse = 0;
}

// FUNCTION: LEGORACERS2 0x5004e0
cWaterCourse::cWaterCourse(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	memcpy(&m_desc, p_desc, sizeof(m_desc));
	m_pathMesh = 0;
	m_gridMesh = 0;
	m_segments = 0;
	if (g_renderer->m_unk0x4d0 <= 4) {
		if (--m_desc.m_detail < 1) {
			m_desc.m_detail = 1;
		}
	}

	m_grid = (1 << (m_desc.m_detail + 2)) + 1;
}

// Mesh set-up accessors. The original reloads the mesh pointer for every field, narrows int arguments at the
// store and adds layers through a pointer to the layer block: inline members of the mesh, used by value here.
static inline void FUN_inline_SetVertices(sModelMesh* p_mesh, cVertexBufferView* p_vertices)
{
	p_mesh->m_unk0x0c = p_vertices;
}

static inline void FUN_inline_SetIndices(sModelMesh* p_mesh, cIndexBufferView* p_indices)
{
	p_mesh->m_unk0x10 = p_indices;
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

// Segment set-up accessors (inline members of the segment in the original, by the float argument temporaries).
static inline void FUN_inline_SetHeights(sWaterSegment* p_seg, float* p_heights)
{
	p_seg->m_heights = p_heights;
}

static inline void FUN_inline_SetVertices(sWaterSegment* p_seg, cWaterVertexBuffer* p_vertices)
{
	p_seg->m_vertices = p_vertices;
}

static inline void FUN_inline_SetOrigin(sWaterSegment* p_seg, const sVec2& p_uv)
{
	*(sVec2*) &p_seg->m_u1 = p_uv;
	*(sVec2*) &p_seg->m_u0 = p_uv;
}

static inline void FUN_inline_SetExtent(sWaterSegment* p_seg, const sVec2& p_extent)
{
	*(sVec2*) &p_seg->m_extentU = p_extent;
}

static inline const sVec2& FUN_inline_GetExtent(const sWaterSegment* p_seg)
{
	return *(const sVec2*) &p_seg->m_extentU;
}

static inline void FUN_inline_SetGrid(sWaterSegment* p_seg, int p_grid)
{
	p_seg->m_grid = p_grid;
	p_seg->m_built = 0;
}

// FUNCTION: LEGORACERS2 0x500580
void cWaterCourse::FUN_004a2f10()
{
	cObject::FUN_004a2f10();

	int count = m_desc.m_numPoints;
	int i;
	m_texture1 = -1;
	m_texture0 = -1;
	m_frame = 0;

	m_segments = new sWaterSegment[count];
	m_material = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004c0770((sMaterialInfo*) m_desc.m_colour0, 1);
	if (m_desc.m_texture0.m_name[0]) {
		m_texture0 = g_renderer->FUN_004c0b70(m_desc.m_texture0.m_name, 0, -1, 1, 1);
	}

	if (m_desc.m_texture1.m_name[0]) {
		m_texture1 = g_renderer->FUN_004c0b70(m_desc.m_texture1.m_name, 4, -1, 1, 1);
	}

	// The curve itself: one vertex per control point, drawn in the development build.
	m_pathMesh = new sModelMesh;
	int segCount = m_desc.m_numPoints - 1;
	int numIndices = segCount * 3;
	cWaterVertexBuffer* pathVertices = g_waterRenderer->VTable0x44(0xb, m_desc.m_numPoints, 1, 1);
	cWaterIndexBuffer* pathIndices = g_waterRenderer->VTable0x100(0, numIndices);
	FUN_inline_SetVertices(m_pathMesh, (cVertexBufferView*) pathVertices);
	FUN_inline_SetIndices(m_pathMesh, pathIndices);
	FUN_inline_SetNumPrims(m_pathMesh, segCount);
	FUN_inline_SetNumVertices(m_pathMesh, m_desc.m_numPoints);
	FUN_inline_SetMaterial(m_pathMesh, m_material);
	FUN_inline_ResetLayers(&m_pathMesh->m_layers, 1);
	FUN_inline_AddLayer(&m_pathMesh->m_layers, 0, m_texture0, 0, 3);

	if (pathVertices->VTable0x04(0, 0, 1, 0) == 1) {
		for (i = 0; i < m_desc.m_numPoints; i++) {
			pathVertices->VTable0x74(i, (const sVec3*) &m_desc.m_points[i]);
			sVec3 normal;
			normal.FUN_inline_Set(0.0f, 0.0f, -1.0f);
			pathVertices->VTable0x7c(i, &normal);
			float uv[2];
			uv[0] = 0.0f;
			uv[1] = 0.0f;
			pathVertices->VTable0x8c(i, 0, uv);
		}

		pathVertices->VTable0x08(1);
	}

	if (pathIndices->VTable0x04(0, 0, 1) == 1) {
		short* temp = (short*) cMemManager::GetInstance()->FUN_004a40d0(numIndices * 2, "Temp indices");
		short* p = temp;
		for (int i = 0; i < segCount; i++) {
			*p++ = (short) i;
			*p++ = (short) (i + 1);
			*p++ = (short) (i + 1);
		}

		FUN_inline_Memcpy(pathIndices->m_unk0x14, temp, numIndices * 2);
		pathIndices->m_unk0x14 = (short*) ((char*) pathIndices->m_unk0x14 + numIndices * 2);
		cMemManager::GetInstance()->Free(temp);
		pathIndices->VTable0x08(1, 1);
	}

	FUN_inline_SetFlag(m_pathMesh, 4);
	FUN_inline_SetFlag(m_pathMesh, 2);
	FUN_inline_SetFlag(m_pathMesh, 0x20);
	g_waterRenderer->VTable0x48(m_pathMesh);

	// The mesh every segment is drawn through: it shares one index buffer for the grid, the
	// vertex buffer is replaced by the segment's at draw time.
	m_gridMesh = new sModelMesh;
	int grid = m_grid;
	int indexCount = (grid * 2 + 1) * (grid - 1);
	int vertexCount = grid * grid;
	int primCount = indexCount - 2;
	cWaterIndexBuffer* gridIndices = g_waterRenderer->VTable0x100(1, indexCount);
	if (gridIndices->VTable0x04(0, 0, 1) == 1) {
		gridIndices->FUN_004bdf80(m_grid, m_grid);
		gridIndices->VTable0x08(1, 1);
	}

	FUN_inline_SetIndices(m_gridMesh, gridIndices);
	FUN_inline_SetNumPrims(m_gridMesh, primCount);
	FUN_inline_SetNumVertices(m_gridMesh, vertexCount);
	FUN_inline_SetMaterial(m_gridMesh, m_material);
	FUN_inline_ResetLayers(&m_gridMesh->m_layers, 2);
	FUN_inline_AddLayer(&m_gridMesh->m_layers, 0, m_texture0, 0, 3);
	if (m_texture1 != -1) {
		FUN_inline_AddLayer(&m_gridMesh->m_layers, 4, m_texture1, 1, 3);
	}

	// One grid per curve segment.
	sVec2 uv(0.0f, 0.0f);
	float prevT = 0.0f;
	for (i = 0; i < m_desc.m_numPoints; i++) {
		sWaterSegment* seg = &m_segments[i];
		cMemManager* mm = cMemManager::GetInstance();
		FUN_inline_SetHeights(seg, (float*) mm->Alloc(m_grid * 4, "Water course grid heights"));
		cWaterVertexBuffer* vb = g_waterRenderer->VTable0x44(0xb, vertexCount, 2, 1);
		FUN_inline_SetVertices(seg, vb);
		FUN_inline_SetOrigin(seg, uv);
		FUN_inline_SetExtent(seg, sVec2(0.0f, m_desc.m_points[i].m_length));

		float t = prevT;
		float step = ((1.0f / (float) m_desc.m_numPoints) * (float) (i + 1) - prevT) / (float) (m_grid - 1);
		if (vb->VTable0x04(0, 0, 1, 0) == 1) {
			vb->VTable0x4c(0);
			for (int row = 0; row < m_grid; row++) {
				sVec3 edges[2];
				FUN_00501580(t, edges);
				sVec3 delta = edges[1];
				delta -= edges[0];
				delta *= 1.0f / (float) (m_grid - 1);
				for (int col = 0; col < m_grid; col++) {
					vb->VTable0x78(&edges[0]);
					sVec3 normal;
					normal.FUN_inline_Set(0.0f, 1.0f, 0.0f);
					vb->VTable0x80(&normal);
					vb->VTable0x50();
					edges[0] += delta;
				}

				prevT = t;
				t = step + t;
			}

			vb->VTable0x08(1);
		}

		uv += FUN_inline_GetExtent(seg);
		FUN_inline_SetGrid(seg, m_grid);
		seg->FUN_00501880(&m_desc.m_origin);
		seg->FUN_00500f30(1, i, 0, m_desc.m_rippleBuild * 0.05f);
	}

	FUN_inline_SetVertices(m_gridMesh, (cVertexBufferView*) m_segments[0].m_vertices);
	g_waterRenderer->VTable0x48(m_gridMesh);
}

// FUNCTION: LEGORACERS2 0x500d20
sWaterSegment::sWaterSegment()
{
	m_vertices = 0;
	m_heights = 0;
	m_cell = -1;
	m_shift = 0;
	m_offset = 0;
	m_radius = 0.0f;
	m_built = 0;
}

// FUNCTION: LEGORACERS2 0x500d40
void cWaterCourse::FUN_004a2fe0()
{
	if (m_segments) {
		for (int i = m_desc.m_numPoints - 1; i >= 0; i--) {
			sWaterSegment* seg = &m_segments[i];
			if (seg->m_vertices) {
				seg->m_vertices->VTable0x00();
			}

			if (m_segments[i].m_heights) {
				cMemManager::GetInstance()->Free(m_segments[i].m_heights);
				m_segments[i].m_heights = 0;
			}
		}
	}

	if (m_gridMesh) {
		m_gridMesh->m_unk0x0c = 0;
		if (m_gridMesh) {
			delete m_gridMesh;
		}

		m_gridMesh = 0;
	}

	if (m_pathMesh) {
		delete m_pathMesh;
		m_pathMesh = 0;
	}

	g_renderer->FUN_004c0ee0(m_texture1, 1);
	g_renderer->FUN_004c0ee0(m_texture0, 1);
	g_renderer->FUN_004c1050(m_material);
	if (m_segments) {
		delete m_segments;
		m_segments = 0;
	}

	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x500e60
int cWaterCourse::VTable0x18(float p_time)
{
	m_frame++;
	for (int i = 0; i < m_desc.m_numPoints; i++) {
		sWaterSegment* seg = (sWaterSegment*) ((char*) m_segments + i * 0x3c);
		float a = m_desc.m_scrollSpeed0 * 0.001f;
		if (m_desc.m_reverse == 0) {
			seg->m_v0 = a + seg->m_v0;
			seg->m_v1 = m_desc.m_scrollSpeed1 * 0.001f + seg->m_v1;
		}
		else {
			seg->m_v0 -= m_desc.m_scrollSpeed0 * 0.001f;
			seg->m_v1 -= m_desc.m_scrollSpeed1 * 0.001f;
		}

		if (seg->m_v0 >= 8.0f) {
			seg->m_v0 = seg->m_v0 - 8.0f;
		}

		if (seg->m_v1 >= 8.0f) {
			seg->m_v1 = seg->m_v1 - 8.0f;
		}

		seg->m_built = 0;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x500f30
void sWaterSegment::FUN_00500f30(int p_mode, int p_index, int p_frame, float p_amplitude)
{
	if (p_mode == 1) {
		// Texture coordinates of both layers, with a ripple in u.
		if (m_vertices->VTable0x04(0, 0, 0, 0) == 1) {
			sVec2 uv0 = *(sVec2*) &m_u0;
			sVec2 uv1 = *(sVec2*) &m_u1;
			sVec2 step(1.0f / (float) (m_grid - 1), m_extentV / (float) (m_grid - 1));
			m_vertices->VTable0x4c(0);
			for (int row = 0; row < m_grid; row++) {
				uv0.m_x = m_u0;
				uv1.m_x = m_u1;
				for (int col = 0; col < m_grid; col++) {
					sVec2 uv = uv0;
					uv.m_x = (float) sin(((float) g_waterOctaves[col & 3] * 1.52587890625e-05f) *
										(float) ((m_grid - 1) * p_index + row)) * p_amplitude + uv0.m_x;
					m_vertices->VTable0x90(0, (float*) &uv);
					uv = uv1;
					uv.m_x = (float) sin(((float) g_waterOctaves[(col + 1) & 3] * 1.52587890625e-05f) *
										(float) ((m_grid - 1) * p_index + row)) * p_amplitude + uv1.m_x;
					m_vertices->VTable0x90(1, (float*) &uv);
					m_vertices->VTable0x50();
					uv0.m_x = step.m_x + uv0.m_x;
					uv1.m_x = step.m_x + uv1.m_x;
				}

				uv0.m_y = step.m_y + uv0.m_y;
				uv1.m_y = step.m_y + uv1.m_y;
			}

			m_vertices->VTable0x08(1);
			return;
		}
	}
	else if (m_built == 0) {
		// Heights, and the scrolled texture coordinates of the second vertex stream.
		if (m_vertices->VTable0x04(0, 0, 0, 0) == 1) {
			float x = m_v0;
			float z = m_v1;
			float dv = m_extentV / (float) (m_grid - 1);
			char* a = m_vertices->VTable0x38(0);
			char* b = m_vertices->VTable0x38(0) + m_vertices->VTable0x48() + 4;
			int stride = m_vertices->VTable0x2c();
			float base = (float) ((m_grid - 1) * p_index) + (float) p_frame * 0.05f;
			for (int row = 0; row < m_grid; row++) {
				float height = m_heights[row];
				int phase = FUN_inline_FloatToInt(256.0f / (c_pi + c_pi) * ((float) row + base));
				for (int col = 0; col < m_grid; col++) {
					int index = ((g_waterOctaves[col & 3] * phase) >> 16) & 0xff;
					*(float*) (a + 4) = FUN_inline_SinTable(index) * p_amplitude + height;
					*(float*) b = x;
					*(float*) (b + 8) = z;
					a += stride;
					b += stride;
				}

				x = dv + x;
				z = dv + z;
			}

			m_vertices->VTable0x08(1);
		}

		m_built = 1;
	}
}

// FUNCTION: LEGORACERS2 0x501230
void cWaterCourse::FUN_004aa790()
{
	if (m_desc.m_unk0x188 == 0) {
		VTable0x34(0);
		return;
	}

	sWaterCourseRenderSub* sub = (sWaterCourseRenderSub*) g_renderer->m_unk0x7c;
	g_renderer->m_unk0x7c->VTable0x00(5, 0, (sModelMesh*) this, (sub->m_unk0x1c - 2) << sub->m_unk0x14);
}

// Quaternion from a vector part and w (the original builds the identity rotation from a zero vector).
struct sQuatV : public sQuat {
	sQuatV(const sVec3& p_v, float p_w)
	{
		*(sVec3*) this = p_v;
		m_w = p_w;
	}
};

inline int FUN_inline_SphereVisible(const sVec3* p_centre, float p_radius)
{
	return g_unk0x679ef0->m_unk0x270[0].FUN_004aa730(p_centre, p_radius);
}

// FUNCTION: LEGORACERS2 0x501270
void cWaterCourse::VTable0x34(int p_unused)
{
	cUnk0x67bafc* map = g_unk0x67bafc;
	float amplitude = m_desc.m_rippleScale * 0.1f;
	int i;
	sWaterSegment* seg;
	if (map && m_segments[0].m_cell == -1) {
		for (i = 0, seg = m_segments; i < m_desc.m_numPoints; i++, seg++) {
			((cUnk0x4d40a0*) map)->FUN_004d40a0(&seg->m_centre, seg->m_radius, (unsigned char*) &seg->m_cell);
		}
	}

	seg = m_segments;
	sWaterSegment* base = seg; // match-only: second induction pointer for the fields
	for (i = 0; i < m_desc.m_numPoints; i++, seg++) {
		if (!FUN_inline_SphereVisible(&base[i].m_centre, base[i].m_radius)) {
			continue;
		}

		if (map) {
			int cell = base[i].m_cell;
			if (cell >= 0 && ((map->m_unk0xb0[cell].m_cells[base[i].m_offset] >> base[i].m_shift) & 3) == 2) {
				continue;
			}
		}

		{
			seg->FUN_00500f30(0, i, m_frame, amplitude);
			m_gridMesh->m_unk0x0c = (cVertexBufferView*) seg->m_vertices;
			sVec3 zero;
			zero.m_z = 0.0f;
			zero.m_y = 0.0f;
			zero.m_x = 0.0f;
			sQuatV rot(zero, 1.0f);
			g_waterRenderer->VTable0x2c(&rot, &base[i].m_centre);
			g_waterRenderer->VTable0x4c(m_gridMesh);
		}
	}

	m_gridMesh->m_unk0x0c = 0;
	if (FUN_0049a760()->VTable0x14()) {
		sVec3 zero;
		zero.m_z = 0.0f;
		zero.m_y = 0.0f;
		zero.m_x = 0.0f;
		sQuatV rot(zero, 1.0f);
		g_waterRenderer->VTable0x2c(&rot, &m_desc.m_origin);
		g_waterRenderer->VTable0x4c(m_pathMesh);
	}
}

// Point on the Bezier curve at p_t (0 - 1) and the width of the ribbon there.
// FUNCTION: LEGORACERS2 0x501460
void cWaterCourse::FUN_00501460(sWaterCourseDesc* p_desc, sVec3* p_pos, float* p_width, float p_t)
{
	sVec3 zero;
	zero.m_x = 0.0f;
	zero.m_y = 0.0f;
	zero.m_z = 0.0f;
	*p_pos = zero;
	*p_width = 0.0f;
	int n = p_desc->m_numPoints - 1;
	int i = 0;
	if (0 < n + 1) {
		float omt = 1.0f - p_t;
		do {
			float binomial = FUN_0050d860(n) / FUN_0050d860(i) / FUN_0050d860(n - i);
			float w = binomial * (float) pow(p_t, i) * (float) pow(omt, n - i);
			sWaterPoint* point = &p_desc->m_points[i];
			p_pos->m_x = w * point->m_x + p_pos->m_x;
			p_pos->m_y = w * point->m_y + p_pos->m_y;
			p_pos->m_z = w * point->m_z + p_pos->m_z;
			*p_width = w * point->m_width + *p_width;
			i++;
		} while (i < n + 1);
	}
}

// Difference of two points, returned by value (the original builds it in a temporary and copies it).
inline sVec3C FUN_inline_WaterSub(const sVec3& p_a, const sVec3& p_b)
{
	return sVec3C(p_a.m_x - p_b.m_x, p_a.m_y - p_b.m_y, p_a.m_z - p_b.m_z);
}

// Left and right edge of the ribbon at p_t: p_edges[0] and p_edges[1].
// FUNCTION: LEGORACERS2 0x501580
void cWaterCourse::FUN_00501580(float p_t, sVec3* p_edges)
{
	sVec3 pts[3]; // the curve at p_t, one step back / forward (one 36-byte object at the top of the frame)
	sVec3 dir;
	float width;
	float unused;

	// The clamped values jump straight to the forward / backward code (VC6 threads the constant compares;
	// 0.99 is a literal: the threading needs its value).
	if (p_t < 0.0f) {
		p_t = 0.0f;
	}
	else if (p_t > 1.0f) {
		p_t = 1.0f;
	}

	if (p_t < 0.01f) {
		// start of the curve: forward difference
		FUN_00501460(&m_desc, &pts[0], &width, p_t);
		FUN_00501460(&m_desc, &pts[1], &unused, p_t + 0.01f);
		dir = FUN_inline_WaterSub(pts[1], pts[0]);
	}
	else if (p_t > 0.99f) {
		// end of the curve: backward difference
		FUN_00501460(&m_desc, &pts[0], &width, p_t);
		FUN_00501460(&m_desc, &pts[1], &unused, p_t - 0.01f);
		dir = FUN_inline_WaterSub(pts[0], pts[1]);
	}
	else {
		// middle: central difference
		FUN_00501460(&m_desc, &pts[0], &width, p_t);
		FUN_00501460(&m_desc, &pts[1], &unused, p_t - 0.01f);
		FUN_00501460(&m_desc, &pts[2], &unused, p_t + 0.01f);
		dir = FUN_inline_WaterSub(pts[0], pts[1]);
		dir += FUN_inline_WaterSub(pts[2], pts[0]);
	}

	dir.FUN_004a4c80();
	dir = sVec3C(dir.m_z, 0.0f, -dir.m_x);
	dir *= width * 0.5f;
	p_edges[1] = pts[0];
	p_edges[0] = pts[0];
	p_edges[0] -= dir;
	p_edges[1] += dir;
	p_edges[1].m_y = pts[0].m_y;
	p_edges[0].m_y = pts[0].m_y;
}

// Length through double copies of y and z (the original keeps both on the x87 stack: fld st(0); fmul st(1)).
inline float FUN_inline_WaterLen3(float p_x, double p_y, double p_z)
{
	double z = p_z;
	double y = p_y;
	return (float) sqrt((y * y + z * z) + p_x * p_x);
}

// Centres the grid's vertices on their bounding box, keeps the heights and the bounding sphere.
// FUNCTION: LEGORACERS2 0x501880
void sWaterSegment::FUN_00501880(const sVec3* p_offset)
{
	sVec3 min;
	sVec3 max;
	min.m_x = 2147483648.0f;
	min.m_y = 2147483648.0f;
	min.m_z = 2147483648.0f;
	max.m_x = -2147483648.0f;
	max.m_y = -2147483648.0f;
	max.m_z = -2147483648.0f;

	int count = m_vertices->VTable0x30();
	if (m_vertices->VTable0x04(0, 0, 0, 0) == 1) {
		m_vertices->VTable0x4c(0);
		for (int n = count; n > 0; n--) {
			sVec3* p = m_vertices->VTable0x58();
			if (min.m_x > p->m_x) {
				min.m_x = p->m_x;
			}

			if (min.m_y > p->m_y) {
				min.m_y = p->m_y;
			}

			if (min.m_z > p->m_z) {
				min.m_z = p->m_z;
			}

			if (max.m_x < p->m_x) {
				max.m_x = p->m_x;
			}

			if (max.m_y < p->m_y) {
				max.m_y = p->m_y;
			}

			if (max.m_z < p->m_z) {
				max.m_z = p->m_z;
			}

			m_vertices->VTable0x50();
		}

		max -= min;
		max *= 0.5f;
		min += max;

		m_vertices->VTable0x4c(0);
		for (int n = count; n > 0; n--) {
			sVec3* p = m_vertices->VTable0x58();
			p->m_x = p->m_x - min.m_x;
			p->m_y = p->m_y - min.m_y;
			p->m_z = p->m_z - min.m_z;
			m_vertices->VTable0x50();
		}

		for (int i = 0; i < m_grid; i++) {
			m_heights[i] = m_vertices->VTable0x54(m_grid * i)->m_y;
		}

		sVec3* centre = &m_centre;
		*centre = min;
		centre->m_x = centre->m_x + p_offset->m_x;
		centre->m_y = p_offset->m_y + centre->m_y;
		centre->m_z = p_offset->m_z + centre->m_z;
		m_radius = FUN_inline_WaterLen3(max.m_x, max.m_y, max.m_z) * 1.2f;
		m_vertices->VTable0x08(1);
	}
}

// GLOBAL: LEGORACERS2 0x6f9ba8
cWaterCourseFactory g_waterCourseFactory = cWaterCourseFactory("cWaterCourse");

// GLOBAL: LEGORACERS2 0x54ba5c
cObjectFactory* g_unk0x54ba5c = &g_waterCourseFactory;

// FUNCTION: LEGORACERS2 0x501af0
cObject* cWaterCourseFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cWaterCourse(p_desc);
}
