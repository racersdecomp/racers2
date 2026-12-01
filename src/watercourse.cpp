// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x53742c
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "maths.h"
#include "watercourse.h"

#include "bezier.h"
#include "camera.h"
#include "generalmobile.h"
#include "memmanager.h"
#include "overlay.h" // sVec2
#include <math.h>
#include <string.h>


// VC6 leaks the variable of a for loop into the enclosing scope; give it standard scoping.
#define for if (0) {} else for

// Compilation unit 0x500280 - 0x501b20. 0x500270 (jmp thunk) / 0x500280 is the compiler-generated
// dynamic initialiser of this unit's copy of DOUBLE_PI, from maths.h (not annotated).
// 0x501ac0 (jmp thunk) / 0x501ad0 is the static initialiser of g_waterCourseFactory.

// Scale of each of the four ripple octaves (16.16 fixed point multipliers).
// GLOBAL: LEGORACERS2 0x54ba4c
static int g_waterOctaves[4] = {65536, 32768, 16384, 50000};

// Shared sine table (256 entries over a full turn), filled on first use.
static inline float FUN_inline_SinTable(int p_index)
{
	if (g_sineTableReady == 0) {
		InitSineTable(g_sineTable, 0x100);
		g_sineTableReady = 1;
	}

	return g_sineTable[p_index];
}

// Render queue object at gpRenderer + 0x7c, as far as Render reads it.
struct sWaterCourseRenderSub {
	int m_unk0x00;
	char m_unk0x04[0x10];
	int m_unk0x14; // 0x14 shift
	int m_unk0x18;
	int m_unk0x1c; // 0x1c
};

// Four floats built as one temporary and copied (the description's colours).
struct sWaterColour : public sMaterialColourValue {
	sWaterColour(float p_r, float p_g, float p_b, float p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
};

// FUNCTION: LEGORACERS2 0x500290
sWaterCourseDesc::sWaterCourseDesc()
	: m_head(0, String24("NoName"), String24(g_unk0x553888)), m_origin(0.0f, 0.0f, 0.0f)
{
	m_numPoints = 8;

	sVec3C p(-15.0f, 0.0f, 0.0f);
	for (int i = 0; i < m_numPoints; i++) {
		*(Vector*) &m_points[i].m_x = p;
		m_points[i].m_length = 1.0f;
		m_points[i].m_width = 5.0f;
		p += sVec3C(10.0f, 0.0f, 0.0f);
	}

	m_material.m_diffuse = sWaterColour(0.5f, 0.5f, 0.5f, 0.0f);
	m_material.m_ambient = sWaterColour(1.0f, 1.0f, 1.0f, 0.0f);
	m_material.m_specular = sWaterColour(0.2f, 0.2f, 0.2f, 0.0f);
	m_material.m_emissive = sWaterColour(0.0f, 0.0f, 0.0f, 0.0f);
	m_material.m_power = 10.0f;
	m_material.m_unk0x44 = 0.0f;
	m_material.m_unk0x48 = 0;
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

// Segment set-up accessors (inline members of the segment in the original, by the float argument temporaries).
static inline void FUN_inline_SetHeights(cWaterCourseGrid* p_seg, float* p_heights)
{
	p_seg->m_heights = p_heights;
}

static inline void FUN_inline_SetVertices(cWaterCourseGrid* p_seg, cWaterVertexBuffer* p_vertices)
{
	p_seg->m_vertices = p_vertices;
}

static inline void FUN_inline_SetOrigin(cWaterCourseGrid* p_seg, const sVec2& p_uv)
{
	*(sVec2*) &p_seg->m_u1 = p_uv;
	*(sVec2*) &p_seg->m_u0 = p_uv;
}

static inline void FUN_inline_SetExtent(cWaterCourseGrid* p_seg, const sVec2& p_extent)
{
	*(sVec2*) &p_seg->m_extentU = p_extent;
}

static inline const sVec2& FUN_inline_GetExtent(const cWaterCourseGrid* p_seg)
{
	return *(const sVec2*) &p_seg->m_extentU;
}

static inline void FUN_inline_SetGrid(cWaterCourseGrid* p_seg, int p_grid)
{
	p_seg->m_grid = p_grid;
	p_seg->m_built = 0;
}

// FUNCTION: LEGORACERS2 0x500580
void cWaterCourse::InitialiseObject()
{
	cObject::InitialiseObject();

	int count = m_desc.m_numPoints;
	int i;
	m_texture1 = -1;
	m_texture0 = -1;
	m_frame = 0;

	m_segments = new cWaterCourseGrid[count];
	m_material = ((cRenderer*) gpRenderer)->FUN_004c0770(&m_desc.m_material, 1);
	if (m_desc.m_texture0.m_name[0]) {
		m_texture0 = g_renderer->LoadTexture(m_desc.m_texture0.m_name, 0, -1, 1, 1);
	}

	if (m_desc.m_texture1.m_name[0]) {
		m_texture1 = g_renderer->LoadTexture(m_desc.m_texture1.m_name, 4, -1, 1, 1);
	}

	// The curve itself: one vertex per control point, drawn in the development build.
	m_pathMesh = new cRenderGroup;
	int segCount = m_desc.m_numPoints - 1;
	int numIndices = segCount * 3;
	cWaterVertexBuffer* pathVertices = g_waterRenderer->VTable0x44(0xb, m_desc.m_numPoints, 1, 1);
	cWaterIndexBuffer* pathIndices = g_waterRenderer->VTable0x100(0, numIndices);
	m_pathMesh->FUN_inline_SetVertices((cVertexBufferView*) pathVertices);
	m_pathMesh->FUN_inline_SetIndices(pathIndices);
	m_pathMesh->FUN_inline_SetNumPrims(segCount);
	m_pathMesh->FUN_inline_SetNumVertices(m_desc.m_numPoints);
	m_pathMesh->FUN_inline_SetMaterial(m_material);
	m_pathMesh->m_layers.FUN_inline_Reset(1);
	m_pathMesh->m_layers.FUN_inline_AddLayer(0, m_texture0, 0, 3);

	if (pathVertices->VTable0x04(0, 0, 1, 0) == 1) {
		for (i = 0; i < m_desc.m_numPoints; i++) {
			pathVertices->VTable0x74(i, (const Vector*) &m_desc.m_points[i]);
			Vector normal;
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
		short* temp = (short*) cMemorySystem::GetMemorySys()->GetMemoryHigh(numIndices * 2, "Temp indices");
		short* cursor = temp;
		for (int i = 0; i < segCount; i++) {
			*cursor++ = (short) i;
			*cursor++ = (short) (i + 1);
			*cursor++ = (short) (i + 1);
		}

		pathIndices->FUN_inline_AddIndices(temp, numIndices);
		cMemorySystem::GetMemorySys()->Free(temp);
		pathIndices->VTable0x08(1, 1);
	}

	m_pathMesh->FUN_inline_SetFlag(4);
	m_pathMesh->FUN_inline_SetFlag(2);
	m_pathMesh->FUN_inline_SetFlag(0x20);
	g_waterRenderer->VTable0x48(m_pathMesh);

	// The mesh every segment is drawn through: it shares one index buffer for the grid, the
	// vertex buffer is replaced by the segment's at draw time.
	m_gridMesh = new cRenderGroup;
	int grid = m_grid;
	int indexCount = (grid * 2 + 1) * (grid - 1);
	int vertexCount = grid * grid;
	int primCount = indexCount - 2;
	cWaterIndexBuffer* gridIndices = g_waterRenderer->VTable0x100(1, indexCount);
	if (gridIndices->VTable0x04(0, 0, 1) == 1) {
		gridIndices->SetRectangleStripIndices(m_grid, m_grid);
		gridIndices->VTable0x08(1, 1);
	}

	m_gridMesh->FUN_inline_SetIndices(gridIndices);
	m_gridMesh->FUN_inline_SetNumPrims(primCount);
	m_gridMesh->FUN_inline_SetNumVertices(vertexCount);
	m_gridMesh->FUN_inline_SetMaterial(m_material);
	m_gridMesh->m_layers.FUN_inline_Reset(2);
	m_gridMesh->m_layers.FUN_inline_AddLayer(0, m_texture0, 0, 3);
	if (m_texture1 != -1) {
		m_gridMesh->m_layers.FUN_inline_AddLayer(4, m_texture1, 1, 3);
	}

	// One grid per curve segment.
	sVec2 uv(0.0f, 0.0f);
	float prevT = 0.0f;
	for (i = 0; i < m_desc.m_numPoints; i++) {
		cWaterCourseGrid* seg = &m_segments[i];
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		FUN_inline_SetHeights(seg, (float*) mm->GetMemory(m_grid * 4, "Water course grid heights"));
		cWaterVertexBuffer* vb = g_waterRenderer->VTable0x44(0xb, vertexCount, 2, 1);
		FUN_inline_SetVertices(seg, vb);
		FUN_inline_SetOrigin(seg, uv);
		FUN_inline_SetExtent(seg, sVec2(0.0f, m_desc.m_points[i].m_length));

		float t = prevT;
		float nextT = (1.0f / (float) m_desc.m_numPoints) * (float) (i + 1);
		float step = (nextT - prevT) / (float) (m_grid - 1);
		if (vb->VTable0x04(0, 0, 1, 0) == 1) {
			vb->VTable0x4c(0);
			for (int row = 0; row < m_grid; row++) {
				Vector edges[2];
				GetCurveNormal(t, edges);
				Vector delta = edges[1];
				delta -= edges[0];
				delta *= 1.0f / (float) (m_grid - 1);
				for (int col = 0; col < m_grid; col++) {
					vb->VTable0x78(&edges[0]);
					Vector normal;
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
		seg->CentreGeometry(&m_desc.m_origin);
		seg->UpdateUVCoords(1, i, 0, m_desc.m_rippleBuild * 0.05f);
	}

	m_gridMesh->FUN_inline_SetVertices((cVertexBufferView*) m_segments[0].m_vertices);
	g_waterRenderer->VTable0x48(m_gridMesh);
}

// FUNCTION: LEGORACERS2 0x500d20
cWaterCourseGrid::cWaterCourseGrid()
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
void cWaterCourse::ShutDownObject()
{
	if (m_segments) {
		for (int i = m_desc.m_numPoints - 1; i >= 0; i--) {
			if (m_segments[i].m_vertices) {
				m_segments[i].m_vertices->VTable0x00();
			}

			if (m_segments[i].m_heights) {
				cMemorySystem* mm = cMemorySystem::GetMemorySys();
				mm->Free(m_segments[i].m_heights);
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

	g_renderer->UnloadTexture(m_texture1, 1);
	g_renderer->UnloadTexture(m_texture0, 1);
	g_renderer->UnloadMaterial(m_material);
	if (m_segments) {
		delete m_segments;
		m_segments = 0;
	}

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x500e60
int cWaterCourse::VTable0x18(float p_time)
{
	m_frame++;
	for (int i = 0; i < m_desc.m_numPoints; i++) {
		cWaterCourseGrid* seg = (cWaterCourseGrid*) ((char*) m_segments + i * 0x3c);
		float scroll = m_desc.m_scrollSpeed0 * 0.001f;
		if (m_desc.m_reverse == 0) {
			seg->m_v0 = scroll + seg->m_v0;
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
void cWaterCourseGrid::UpdateUVCoords(int p_mode, int p_index, int p_frame, float p_amplitude)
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
			char* leftVertex = m_vertices->VTable0x38(0);
			char* rightVertex = m_vertices->VTable0x38(0) + m_vertices->VTable0x48() + 4;
			int stride = m_vertices->VTable0x2c();
			float base = (float) ((m_grid - 1) * p_index) + (float) p_frame * 0.05f;
			for (int row = 0; row < m_grid; row++) {
				float height = m_heights[row];
				int phase = FUN_inline_FloatToInt(256.0f / (c_pi + c_pi) * ((float) row + base));
				for (int col = 0; col < m_grid; col++) {
					int index = ((g_waterOctaves[col & 3] * phase) >> 16) & 0xff;
					float wave = FUN_inline_SinTable(index) * p_amplitude;
					*(float*) (leftVertex + 4) = wave + height;
					*(float*) rightVertex = x;
					*(float*) (rightVertex + 8) = z;
					leftVertex += stride;
					rightVertex += stride;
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
void cWaterCourse::Render()
{
	if (m_desc.m_material.m_unk0x48 == 0) {
		VTable0x34(0);
		return;
	}

	sWaterCourseRenderSub* sub = (sWaterCourseRenderSub*) g_renderer->m_unk0x7c;
	cRenderer* renderer = g_renderer;
	renderer->m_unk0x7c->VTable0x00(5, 0, (cRenderGroup*) this, (sub->m_unk0x1c - 2) << sub->m_unk0x14);
}

// Quaternion from a vector part and w (the original builds the identity rotation from a zero vector).
struct sQuatV : public Quaternion {
	sQuatV(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

inline int FUN_inline_SphereVisible(cCamera* p_cam, const Vector* p_centre, float p_radius)
{
	return p_cam->m_unk0x270[0].IsSphereInside(p_centre, p_radius);
}

static inline int FUN_inline_IsSegmentOccluded(cOcclusionDeterminer* p_map, unsigned char* p_link)
{
	int cell = (signed char) p_link[0];
	return cell >= 0 && ((p_map->m_unk0xb0[cell].m_cells[*(short*) (p_link + 2)] >> p_link[1]) & 3) == 2;
}

// FUNCTION: LEGORACERS2 0x501270
void cWaterCourse::VTable0x34(int p_unused)
{
	cOcclusionDeterminer* map = g_unk0x67bafc;
	float amplitude = m_desc.m_rippleScale * 0.1f;
	int i;
	cWaterCourseGrid* seg;
	if (map && m_segments[0].m_cell == -1) {
		for (i = 0, seg = m_segments; i < m_desc.m_numPoints; i++, seg++) {
			((cUnk0x4d40a0*) map)->GetOcclusionLink(&seg->m_centre, seg->m_radius, (unsigned char*) &seg->m_cell);
		}
	}

	seg = m_segments;
	cWaterCourseGrid* base = seg; // match-only: second induction pointer for the fields
	for (i = 0; i < m_desc.m_numPoints; i++, seg++) {
		if (!FUN_inline_SphereVisible(gpCurrentCamera, &base[i].m_centre, base[i].m_radius)) {
			continue;
		}

		if (map && FUN_inline_IsSegmentOccluded(map, (unsigned char*) &base[i].m_cell)) {
			continue;
		}

		{
			seg->UpdateUVCoords(0, i, m_frame, amplitude);
			m_gridMesh->m_unk0x0c = (cVertexBufferView*) seg->m_vertices;
			Vector zero;
			zero.m_z = 0.0f;
			zero.m_y = 0.0f;
			zero.m_x = 0.0f;
			sQuatV rot(zero, 1.0f);
			g_waterRenderer->VTable0x2c(&rot, &base[i].m_centre);
			g_waterRenderer->VTable0x4c(m_gridMesh);
		}
	}

	m_gridMesh->m_unk0x0c = 0;
	if (GetApp()->VTable0x14()) {
		Vector zero;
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
void cWaterCourse::GetBezierPoint(sWaterCourseDesc* p_desc, Vector* p_pos, float* p_width, float p_t)
{
	int n = p_desc->m_numPoints - 1;
	Vector zero;
	zero.m_x = 0.0f;
	zero.m_y = 0.0f;
	zero.m_z = 0.0f;
	*p_pos = zero;
	*p_width = 0.0f;
	// The counter starts after the two stores, and the binomial is one local divided in place (not one expression):
	// both decide the frame (the counter's float copy below the locals, the binomial in a dead parameter's slot).
	for (int i = 0; i < n + 1; i++) {
		float binomial = FUN_0050d860(n);
		binomial /= FUN_0050d860(i);
		binomial /= FUN_0050d860(n - i);
		float weight = binomial * (float) pow(p_t, i);
		weight *= (float) pow(1.0f - p_t, n - i);
		// Indexed, not a cursor: c2 strength-reduces m_points[i] to a cursor biased one element ahead.
		p_pos->m_x = weight * p_desc->m_points[i].m_x + p_pos->m_x;
		p_pos->m_y = weight * p_desc->m_points[i].m_y + p_pos->m_y;
		p_pos->m_z = weight * p_desc->m_points[i].m_z + p_pos->m_z;
		*p_width = weight * p_desc->m_points[i].m_width + *p_width;
	}
}

// Difference of two points, returned by value (the original builds it in a temporary and copies it).
inline sVec3C FUN_inline_WaterSub(const Vector& p_a, const Vector& p_b)
{
	return sVec3C(p_a.m_x - p_b.m_x, p_a.m_y - p_b.m_y, p_a.m_z - p_b.m_z);
}

// Left and right edge of the ribbon at p_t: p_edges[0] and p_edges[1].
// FUNCTION: LEGORACERS2 0x501580
void cWaterCourse::GetCurveNormal(float p_t, Vector* p_edges)
{
	Vector pts[3]; // the curve at p_t, one step back / forward (one 36-byte object at the top of the frame)
	Vector dir;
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
		GetBezierPoint(&m_desc, &pts[0], &width, p_t);
		GetBezierPoint(&m_desc, &pts[1], &unused, p_t + 0.01f);
		dir = FUN_inline_WaterSub(pts[1], pts[0]);
	}
	else if (p_t > 0.99f) {
		// end of the curve: backward difference
		GetBezierPoint(&m_desc, &pts[0], &width, p_t);
		GetBezierPoint(&m_desc, &pts[1], &unused, p_t - 0.01f);
		dir = FUN_inline_WaterSub(pts[0], pts[1]);
	}
	else {
		// middle: central difference
		GetBezierPoint(&m_desc, &pts[0], &width, p_t);
		GetBezierPoint(&m_desc, &pts[1], &unused, p_t - 0.01f);
		GetBezierPoint(&m_desc, &pts[2], &unused, p_t + 0.01f);
		dir = FUN_inline_WaterSub(pts[0], pts[1]);
		dir += FUN_inline_WaterSub(pts[2], pts[0]);
	}

	dir.FUN_004a4c80();
	float curveWidth = width; // match-only: the original loads the (address-taken) width before it builds the perpendicular
	dir = sVec3C(dir.m_z, 0.0f, -dir.m_x);
	dir *= curveWidth * 0.5f;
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
void cWaterCourseGrid::CentreGeometry(const Vector* p_offset)
{
	Vector min;
	Vector max;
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
			Vector* vertex = m_vertices->VTable0x58();
			if (min.m_x > vertex->m_x) {
				min.m_x = vertex->m_x;
			}

			if (min.m_y > vertex->m_y) {
				min.m_y = vertex->m_y;
			}

			if (min.m_z > vertex->m_z) {
				min.m_z = vertex->m_z;
			}

			if (max.m_x < vertex->m_x) {
				max.m_x = vertex->m_x;
			}

			if (max.m_y < vertex->m_y) {
				max.m_y = vertex->m_y;
			}

			if (max.m_z < vertex->m_z) {
				max.m_z = vertex->m_z;
			}

			m_vertices->VTable0x50();
		}

		max -= min;
		max *= 0.5f;
		min += max;

		m_vertices->VTable0x4c(0);
		for (int n = count; n > 0; n--) {
			Vector* vertex = m_vertices->VTable0x58();
			vertex->m_x = vertex->m_x - min.m_x;
			vertex->m_y = vertex->m_y - min.m_y;
			vertex->m_z = vertex->m_z - min.m_z;
			m_vertices->VTable0x50();
		}

		for (int i = 0; i < m_grid; i++) {
			m_heights[i] = m_vertices->VTable0x54(m_grid * i)->m_y;
		}

		Vector* centre = &m_centre;
		*centre = min;
		centre->m_x = centre->m_x + p_offset->m_x;
		centre->m_y = p_offset->m_y + centre->m_y;
		centre->m_z = p_offset->m_z + centre->m_z;
		m_radius = FUN_inline_WaterLen3(max.m_x, max.m_y, max.m_z) * 1.2f;
		m_vertices->VTable0x08(1);
	}
}

// GLOBAL: LEGORACERS2 0x6f9ba8
cRegisterWaterCourse g_waterCourseFactory = cRegisterWaterCourse("cWaterCourse");

// GLOBAL: LEGORACERS2 0x54ba5c
cObjectFactory* g_unk0x54ba5c = &g_waterCourseFactory;

