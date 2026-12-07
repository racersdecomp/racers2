#include "speedconv.h"
#include "occlusion.h"

#include "app.h"
#include "checkpoint.h"
#include "camera.h"
#include "file.h"
#include "gridtrace.h"
#include "hullmodel.h"
#include "memmanager.h"
#include "memops.h"
#include "asmmem.h"
#include "model.h"
#include "stubs.h"
#include "terrain2.h"
#include "timer.h"

// Static initialisers: 0x4d2c90/0x4d2ca0 (2 pi, from maths.h). 0x4d60c0/0x4d60d0 is a thunk to an
// empty static initialiser (not reproduced). The unit ends with the next unit's 2 pi pair
// (0x4d6290/0x4d62a0).

// Fields of the terrain (cTerrain2) that terrain2.h does not name.
#define TERRAIN_INT(p_terrain, p_offset) (*(int*) ((char*) (p_terrain) + (p_offset)))
#define TERRAIN_FLOAT(p_terrain, p_offset) (*(float*) ((char*) (p_terrain) + (p_offset)))
// The tile type byte: 0xe and 0xf are grids that are not drawn.
#define TERRAIN_PART(p_terrain) (*(cOcclusionPart**) ((char*) (p_terrain) + 0x54))
#define TILE_TYPE(p_tile) (((unsigned char*) (p_tile))[0x11e])

// The renderer gpRenderer, as far as this unit uses it (slots 0x44, 0xfc and 0x100).
class cOcclusionRenderer {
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
	virtual void* S44(int p_a, int p_b, int p_c, int p_d) = 0;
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
	virtual void SFC(cTerrain2* p_terrain, void* p_out, Vector* p_pos, int p_a, cRenderGroup* p_mesh, int p_b) = 0;
	virtual void* S100(int p_a, int p_b) = 0;
};

// The cUnk0x54 part of the terrain: slots 5 and 6 give its position and rotation matrix.
class cOcclusionPart {
public:
	virtual void S00() = 0;
	virtual void S04() = 0;
	virtual void S08() = 0;
	virtual void S0c() = 0;
	virtual void S10() = 0;
	virtual Vector* S14() = 0;
	virtual Matrix* S18() = 0;
};

// The vertex buffer view: slot 0x54 gives the position of a vertex.
class cOcclusionVertexView {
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
	virtual void S44() = 0;
	virtual void S48() = 0;
	virtual void S4c() = 0;
	virtual void S50() = 0;
	virtual float* S54(int p_index) = 0;
};

typedef void (__cdecl* tAppPrint)(cApplication* p_app, const char* p_format, ...);
#define APP_PRINT(app) ((tAppPrint) (*(void***) (app))[0x10 / 4])

// GLOBAL: LEGORACERS2 0x67bafc
cOcclusionDeterminer* g_unk0x67bafc;

// State shared between the member functions and the grid callbacks.
// GLOBAL: LEGORACERS2 0x67b854
cOcclusionDeterminer* g_unk0x67b854;
// GLOBAL: LEGORACERS2 0x67b858
cTerrain2* gpTerrain;
// GLOBAL: LEGORACERS2 0x67b85c
int g_unk0x67b85c;
// GLOBAL: LEGORACERS2 0x67ba6c
int g_unk0x67ba6c;
// GLOBAL: LEGORACERS2 0x67ba68
int g_unk0x67ba68;
// GLOBAL: LEGORACERS2 0x67ba70
float g_unk0x67ba70;
// GLOBAL: LEGORACERS2 0x67bae0
float* g_unk0x67bae0;
// GLOBAL: LEGORACERS2 0x67b864
float* g_unk0x67b864;
// GLOBAL: LEGORACERS2 0x67b84c
float* g_unk0x67b84c;
// GLOBAL: LEGORACERS2 0x67b848
float* g_unk0x67b848;
// GLOBAL: LEGORACERS2 0x67b868
sOcclusionGrid g_unk0x67b868[0x20];

// 8 corners of a box, the function-local static of CompareGridToFrustum (its empty destructor is
// registered with atexit: 0x4d4690).
struct sOcclusionCorners {
	~sOcclusionCorners() {}

	float m_corner[8][3]; // x, y, z; no element constructor (the original has no constructor loop, CTOR-ARRAY-ITER)
};

// Cross product helper (0x4d5be0, inline, defined after FUN_004d5720). Its out-of-line copy (called by
// contactresponse.cpp and hulltriangle.cpp) exists only because FUN_004d5720's fourth test is budget-cut into a call.
struct sVec3Cross : public Vector {
	inline sVec3Cross* FUN_004d5be0(const Vector* p_a, const Vector* p_b);
	// match-only: inline twin of the dot 0x431ef0 (out of line in hud.cpp; the original's header had it inline,
	// which cannot be reproduced without changing its other callers - an inline redefinition here is LNK2005).
	float FUN_inline_Dot(const Vector& p_other) const
	{
		return (p_other.m_x * m_x) + (p_other.m_y * m_y) + (p_other.m_z * m_z);
	}
};

// Triangle test in another unit (0x4f8470, stubs_u2.cpp).
int __cdecl RayTriangleIntersect(float* p_start, float* p_dir, float* p_v0, float* p_v1, float* p_v2, float* p_t, float* p_out2, float* p_out1);

// Source vertex buffer constructor in another unit (0x4b5f10) and its use here.
// The constructor (0x4b5f10) is in stubs_u2.cpp.

// A vertex buffer that allocates its own data (the allocation is part of the inlined constructor:
// the original does it inside the new-expression's non-null arm).
class cOwnedVertexBuffer : public cSourceVertexBuffer {
public:
	cOwnedVertexBuffer(unsigned short p_flags, short p_count) : cSourceVertexBuffer(p_flags, p_count, 0, 4)
	{
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		m_data = (unsigned char*) mm->GetMemory(m_count * m_stride, "cSourceVertexBuffer");
		m_owned = 1;
	}
};

inline cSourceVertexBuffer* FUN_inline_NewVertexBuffer(unsigned short p_flags, short p_count)
{
	return new cOwnedVertexBuffer(p_flags, p_count);
}

inline void FUN_inline_DeleteVertexBuffer(cSourceVertexBuffer* p_buffer)
{
	if (p_buffer) {
		if (p_buffer->m_owned && p_buffer->m_data) {
			{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); mm->Free(p_buffer->m_data); }
		}
		delete p_buffer;
	}
}

// Absolute value through an unsigned copy of the bits (the original's code shape here).
inline float FUN_inline_OccAbs(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// Bytes of 2-bit values for one level of the tree (the log2 of the level's width is computed and not used).
inline int FUN_inline_LevelBytes(int p_width, int p_height, char p_level)
{
	int width = p_width >> p_level;
	Power2Shift(width);
	return (((p_height >> p_level) * width) + 3) >> 2;
}

// FUNCTION: LEGORACERS2 0x4d2cb0
cOcclusionDeterminer::cOcclusionDeterminer(const char* p_file, cTerrain2* p_terrain, int p_maxSize, int p_generate)
{
	m_mesh = 0;
	m_vbA = 0;
	m_vbB = 0;
	if (GetApp()->VTable0x14() == 0) {
		g_unk0x67bafc = this;
	}
	m_unk0xcc = 10.0f;
	m_terrain = p_terrain;
	m_hidden = 0;
	m_unk0xc8 = 5.0f;

	// The terrain's position and rotation (slots 5 and 6 of its cUnk0x54 part).
	Vector* pos = TERRAIN_PART(p_terrain)->S14();
	m_origin = *pos;
	m_rot = *TERRAIN_PART(p_terrain)->S18();

	int tilesX = p_terrain->m_tilesX;
	m_width = tilesX;
	int tilesY = p_terrain->m_tilesY;
	m_height = tilesY;
	int big = tilesY;
	if (tilesX > tilesY) {
		big = tilesX;
	}
	if (big > p_maxSize) {
		int excess = big - p_maxSize;
		m_width = tilesX - excess;
		m_height = m_height - excess;
	}
	m_log2Height = Power2Shift(p_terrain->m_tilesY);
	int lx = Power2Shift(p_terrain->m_tilesX); // match-only: names the first log2
	m_unk0xf4 = lx - Power2Shift(m_width);
	m_unk0xec = p_terrain->m_tilesY - 1;

	m_visibleList = 0;
	m_invisible = 0;
	m_invisibleCount = 0;
	m_visibleCount = 0;
	int i;
	for (i = 0; i < p_terrain->m_tileCount; i++) {
		if ((p_terrain->m_tiles[i].m_flags & 0xfe) != 0xe) {
			m_invisibleCount++;
		}
	}

	if (m_invisibleCount > 0) {
		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); m_invisible = (sOcclusionGrid*) mm->GetMemory(m_invisibleCount << 4, "List of invisible terrain grids"); }
		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); m_visibleList = (int**) mm->GetMemory(m_invisibleCount << 2, "List of invisible terrain grids"); }

		int y = 0;
		int count = 0;
		for (; y < p_terrain->m_tilesY; y++) {
			int x;
			for (x = 0; x < p_terrain->m_tilesX; x++) {
				if ((p_terrain->GetGridInfo(x, y)->m_flags & 0xfe) != 0xe) {
					m_invisible[count].m_x = x >> m_unk0xf4;
					m_invisible[count].m_y = y >> m_unk0xf4;
					count++;
				}
			}
		}

		// Group the grids that touch each other.
		int group = 0;
		for (i = 0; i < m_invisibleCount; i++) {
			int j = 0;
			if (i > 0) {
				sOcclusionGrid* other = m_invisible;
				int x = other[i].m_x;
				do {
					if (abs(other->m_x - x) < 2 && abs(other->m_y - m_invisible[i].m_y) < 2) {
						break;
					}
					j++;
					other++;
				} while (j < i);
			}
			m_invisible[i].m_group = j;
			if (i == j) {
				m_invisible[i].m_id = group;
				group++;
			}
		}

		for (i = 0; i < m_invisibleCount; i++) {
			sOcclusionGrid* grids = m_invisible;
			int j = i;
			int next = grids[i].m_group;
			while (next != j) {
				j = next;
				next = grids[j].m_group;
			}
			grids[i].m_id = grids[j].m_id;
		}
	}

	int smaller = m_width;
	if (m_width >= m_height) {
		smaller = m_height;
	}
	if (smaller >= 2) {
		int tiles = p_terrain->m_tilesX / m_width;
		m_tilesPerCell = tiles;
		m_cellSizeX = (float) ((p_terrain->m_tileW - 1) * tiles) * p_terrain->m_scaleX;
		m_cellSizeZ = (float) ((p_terrain->m_tileH - 1) * tiles) * p_terrain->m_scaleZ;
		m_invSizeX = 1.0f / m_cellSizeX;
		m_invSizeZ = 1.0f / m_cellSizeZ;

		Matrix matrix;
		matrix.FUN_004a4d30(&m_rot);
		m_matrix.Transpose(matrix);
		int identity;
		float w = m_rot.m_w;
		if (w == 1.0f && FUN_inline_OccAbs(-m_rot.m_x) <= 0.0001f && FUN_inline_OccAbs(-m_rot.m_y) <= 0.0001f &&
			FUN_inline_OccAbs(-m_rot.m_z) <= 0.0001f) {
			identity = 1;
		}
		else {
			identity = 0;
		}
		m_half.m_y = 0.0f;
		m_rotated = identity == 0;
		m_half.m_x = (float) m_width * m_cellSizeX * 0.5f;
		m_half.m_z = (float) m_height * m_cellSizeZ * 0.5f;
		if (m_rotated == 1) {
			m_offset = m_half;
		}
		else {
			m_offset = m_origin;
			m_offset -= m_half;
		}

		m_numLevels = Power2Shift(smaller) + 1;
		m_numRows = m_height * m_width + 1;
		m_visSize = 0;
		for (i = 0; i < m_numLevels; i++) {
			int bytes = FUN_inline_LevelBytes(m_width, m_height, (char) i);
			m_levelBytes[i] = bytes;
			m_visSize += bytes;
		}
		m_visSize = m_visSize * m_numRows;

		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); m_rowsBase = (sOcclusionRow*) mm->GetMemory(m_numLevels * m_numRows * 8, "Occlusion quad trees"); }
		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); m_visData = (unsigned char*) mm->GetMemory(m_visSize, "Occlusion quad tree visibility data"); }
		{
			int visBytes = m_visSize;
			FILL_MEMORY(m_visData, 0, visBytes, vis);
		}

		unsigned char* cells = m_visData;
		sOcclusionRow* row = m_rowsBase;
		for (i = 0; i < m_numRows; i++) {
			int level;
			for (level = 0; level < m_numLevels; level++) {
				int w = m_width;
				row->m_cells = cells;
				row->m_level = (unsigned char) level;
				row->m_log2Width = (char) Power2Shift(w >> row->m_level);
				row++;
				cells += m_levelBytes[level];
			}
		}

		int width = m_width;
		m_unk0xb4 = m_rowsBase + m_width * m_height * m_numLevels;
		m_unk0xb0 = m_unk0xb4;
		m_log2Width = Power2Shift(width);
		int height = m_height;
		for (i = 0; i < m_numLevels; i++) {
			m_grid[i] = (cOcclusionGridInfo*) cMemorySystem::GetMemorySys()->GetMemory(height * width * 0x20, "Occlusion grid info");
			width = width >> 1;
			height = height >> 1;
		}

		if (p_generate == 0) {
			m_ready = LoadInformation(p_file);
			if (m_ready == 0) {
				SetupGridInformation(p_terrain);
				return;
			}
		}
		else {
			SetupGridInformation(p_terrain);
			FUN_004d4a50(p_terrain);
			SaveInformation(p_file);
			m_ready = 1;
		}

		m_mesh = new cRenderGroup;
		m_mesh->m_unk0x0c = (cVertexBufferView*) ((cOcclusionRenderer*) gpRenderer)->S44(1, 0x10, 0, 1);
		m_mesh->m_unk0x10 = (cIndexBufferView*) ((cOcclusionRenderer*) gpRenderer)->S100(0, 0x60);
	}
}

// FUNCTION: LEGORACERS2 0x4d34d0
cOcclusionDeterminer::~cOcclusionDeterminer()
{
	if (m_mesh) {
		delete m_mesh;
		m_mesh = 0;
	}
	int i;
	for (i = m_numLevels - 1; i >= 0; i--) {
		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); mm->Free(m_grid[i]); }
	}
	{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); mm->Free(m_visData); }
	{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); mm->Free(m_rowsBase); }
	if (m_visibleList) {
		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); mm->Free(m_visibleList); }
	}
	if (m_invisible) {
		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); mm->Free(m_invisible); }
	}
	g_unk0x67bafc = 0;
}

inline void FUN_inline_Min3(Vector& p_a, const Vector& p_b)
{
	if (p_a.m_x > p_b.m_x) {
		p_a.m_x = p_b.m_x;
	}
	if (p_a.m_y > p_b.m_y) {
		p_a.m_y = p_b.m_y;
	}
	if (p_a.m_z > p_b.m_z) {
		p_a.m_z = p_b.m_z;
	}
}

inline void FUN_inline_Max3(Vector& p_a, const Vector& p_b)
{
	if (p_a.m_x < p_b.m_x) {
		p_a.m_x = p_b.m_x;
	}
	if (p_a.m_y < p_b.m_y) {
		p_a.m_y = p_b.m_y;
	}
	if (p_a.m_z < p_b.m_z) {
		p_a.m_z = p_b.m_z;
	}
}

// Builds the boxes: the bounds of every terrain tile, then each level from the one below.
// FUNCTION: LEGORACERS2 0x4d3590
void cOcclusionDeterminer::SetupGridInformation(cTerrain2* p_terrain)
{
	cOcclusionGridInfo* cell = m_grid[0];
	int y;
	int x;
	int ty;
	int tx;
	for (y = 0; y < m_height; y++) {
		for (x = 0; x < m_width; x++, cell++) {
			cell->m_centre.m_x = 2.1474836e+09f;
			cell->m_centre.m_y = 2.1474836e+09f;
			cell->m_centre.m_z = 2.1474836e+09f;
			cell->m_half.m_x = -2.1474836e+09f;
			cell->m_half.m_y = -2.1474836e+09f;
			cell->m_half.m_z = -2.1474836e+09f;
			for (ty = 0; ty < m_tilesPerCell; ty++) {
				for (tx = 0; tx < m_tilesPerCell; tx++) {
					sTerrainTile* tile = p_terrain->GetGridInfo(m_tilesPerCell * x + tx, m_tilesPerCell * y + ty);
					int c;
					for (c = 0; c < 8; c++) {
						if (cell->m_centre.m_x > tile->m_corner[c].m_pos.m_x) {
							cell->m_centre.m_x = tile->m_corner[c].m_pos.m_x;
						}
						if (cell->m_centre.m_y > tile->m_corner[c].m_pos.m_y) {
							cell->m_centre.m_y = tile->m_corner[c].m_pos.m_y;
						}
						if (cell->m_centre.m_z > tile->m_corner[c].m_pos.m_z) {
							cell->m_centre.m_z = tile->m_corner[c].m_pos.m_z;
						}
						if (cell->m_half.m_x < tile->m_corner[c].m_pos.m_x) {
							cell->m_half.m_x = tile->m_corner[c].m_pos.m_x;
						}
						if (cell->m_half.m_y < tile->m_corner[c].m_pos.m_y) {
							cell->m_half.m_y = tile->m_corner[c].m_pos.m_y;
						}
						if (cell->m_half.m_z < tile->m_corner[c].m_pos.m_z) {
							cell->m_half.m_z = tile->m_corner[c].m_pos.m_z;
						}
					}
				}
			}
		}
	}

	int level;
	for (level = 1; level < m_numLevels; level++) {
		cOcclusionGridInfo* dst = m_grid[level];
		for (y = 0; y < (m_height >> level); y++) {
			for (x = 0; x < (m_width >> level); x++, dst++) {
				dst->m_centre.m_x = 2.1474836e+09f;
				dst->m_centre.m_y = 2.1474836e+09f;
				dst->m_centre.m_z = 2.1474836e+09f;
				dst->m_half.m_x = -2.1474836e+09f;
				dst->m_half.m_y = -2.1474836e+09f;
				dst->m_half.m_z = -2.1474836e+09f;
				for (ty = 0; ty < 2; ty++) {
					for (tx = 0; tx < 2; tx++) {
						cOcclusionGridInfo* src =
							FUN_inline_Cell(level - 1, x * 2 + tx, ty + y * 2);
						FUN_inline_Min3(dst->m_centre, src->m_centre);
						FUN_inline_Max3(dst->m_half, src->m_half);
					}
				}
			}
		}
	}

	// The boxes hold min / max so far: turn them into centre / half size / radius.
	for (level = 0; level < m_numLevels; level++) {
		cOcclusionGridInfo* box = m_grid[level];
		for (y = 0; y < (m_height >> level); y++) {
			for (x = 0; x < (m_width >> level); x++, box++) {
				Vector half = box->m_half;
				half -= box->m_centre;
				half *= 0.5f;
				Vector centre = box->m_centre;
				centre += half;
				box->m_centre = centre;
				box->m_half = half;
				float r = half.FUN_inline_LengthSq();
				r = (float) sqrt(r);
				box->m_radius = r;
			}
		}
	}
}

// Cross product stored z, x, y (inline twin of 0x4d5be0) and the dot 0x431ef0.
struct sOccVec : public Vector {
	void FUN_inline_Cross(const Vector& p_a, const Vector& p_b)
	{
		m_z = p_b.m_y * p_a.m_x - p_a.m_y * p_b.m_x;
		m_x = p_b.m_z * p_a.m_y - p_b.m_y * p_a.m_z;
		m_y = p_a.m_z * p_b.m_x - p_b.m_z * p_a.m_x;
	}
	float FUN_inline_Dot(const Vector& p_other) const
	{
		return (p_other.m_x * m_x) + (p_other.m_y * m_y) + (p_other.m_z * m_z);
	}
};

// Works out which boxes are hidden from the camera's position. Returns 1 if the camera is inside
// the map and not hidden.
// FUNCTION: LEGORACERS2 0x4d3a60
int cOcclusionDeterminer::SetViewpoint(cCamera* p_camera)
{
	m_visibleCount = 0;
	m_unk0xb0 = m_unk0xb4;
	m_hidden = 0;
	if (m_ready == 0) {
		FUN_004d46a0(p_camera);
		return 0;
	}

	Vector pos = p_camera->m_pos;
	if (m_rotated == 1) {
		pos -= m_origin;
		pos.FUN_004a4e00(m_matrix);
	}
	pos -= m_offset;
	int cellX = FUN_inline_FloatToInt(pos.m_x * m_invSizeX - 0.5f);
	int cellZ = FUN_inline_FloatToInt(pos.m_z * m_invSizeZ - 0.5f);

	if (cellX >= 0 && cellZ >= 0 && cellX < m_width && cellZ < m_height) {
		cOcclusionGridInfo* cell = &m_grid[0][(cellZ << m_log2Width) + cellX];
		if ((m_unk0xc8 + cell->m_centre.m_y) + cell->m_half.m_y < pos.m_y) {
			FUN_004d46a0(p_camera);
			return 0;
		}
		pos.m_x = pos.m_x + m_offset.m_x;
		pos.m_z = pos.m_z + m_offset.m_z;
		if (cell->m_centre.m_y - cell->m_half.m_y > pos.m_y) {
			m_hidden = 1;
		}
		else {
			cOcclusionVertexView* vertices = (cOcclusionVertexView*) m_mesh->m_unk0x0c;
			cIndexBufferView* indices = m_mesh->m_unk0x10;
			((cVertexBufferView*) vertices)->VTable0x04(0, 0, 1, 0);
			indices->VTable0x04(0, 0, 1);
			char ray[12];
			((cOcclusionRenderer*) gpRenderer)->SFC(m_terrain, ray, &p_camera->m_pos, 1, m_mesh, 1);
			if ((unsigned short) m_mesh->m_unk0x00 > 1) {
				unsigned short* index = (unsigned short*) indices->m_unk0x10;
				for (int i = 0; i < (unsigned short) m_mesh->m_unk0x00; i++, index += 3) {
					Vector toEye = pos;
					toEye -= *(Vector*) vertices->S54(index[0]);
					Vector edge0 = *(Vector*) vertices->S54(index[1]);
					edge0 -= *(Vector*) vertices->S54(index[0]);
					Vector edge1 = *(Vector*) vertices->S54(index[2]);
					edge1 -= *(Vector*) vertices->S54(index[0]);
					Vector n;
					n.FUN_inline_Cross(edge0, edge1);
					if (toEye.FUN_inline_Dot(n) <= 0.0f) {
						m_hidden = 1;
						break;
					}
				}
			}
			else {
				m_hidden = 1;
			}
			indices->VTable0x08(0, 1);
			((cVertexBufferView*) vertices)->VTable0x08(0);
		}

		if (m_hidden == 0) {
			m_unk0xb0 = (sOcclusionRow*) ((char*) m_rowsBase + (m_width * cellZ + cellX) * m_numLevels * 8);
		}
		FUN_004d46a0(p_camera);
		if (m_hidden == 1) {
			SetupVisibleGridList(&pos);
			return 0;
		}
		return 1;
	}
	FUN_004d46a0(p_camera);
	return 0;
}

// FUNCTION: LEGORACERS2 0x4d3e10
int cOcclusionDeterminer::GetGridCluster(int p_x, int p_y)
{
	int i;
	for (i = 0; i < m_invisibleCount; i++) {
		if (m_invisible[i].m_x == p_x && m_invisible[i].m_y == p_y) {
			return m_invisible[i].m_id;
		}
	}
	return 0;
}

// Grid callback of the line walk in SetupVisibleGridList: finds the highest box top along the line.
// FUNCTION: LEGORACERS2 0x4d3e60
int __cdecl ExitGridCheck(int p_x, int p_y)
{
	int shift = g_unk0x67b854->m_unk0xf4;
	cTerrain2* terrain = g_unk0x67b854->m_terrain;
	sTerrainTile* tile = terrain->GetGridInfo(p_x << shift, p_y << shift);
	if ((TILE_TYPE(tile) & 0xfe) == 0xe) {
		cOcclusionGridInfo* cell = &g_unk0x67b854->m_grid[0][(p_y << g_unk0x67b854->m_log2Width) + p_x];
		float top = cell->m_half.m_y + cell->m_centre.m_y;
		if (g_unk0x67ba70 < top) {
			g_unk0x67ba70 = top;
			return 1;
		}
	}
	else {
		if (g_unk0x67b854->GetGridCluster(p_x, p_y) != g_unk0x67b85c) {
			g_unk0x67ba70 = 2.1474836e+09f;
			return 0;
		}
	}
	return 1;
}

// Lists the rows of the invisible grids that can be seen from p_pos.
// FUNCTION: LEGORACERS2 0x4d3f00
void cOcclusionDeterminer::SetupVisibleGridList(Vector* p_pos)
{
	float px = m_invSizeX * p_pos->m_x;
	float pz = m_invSizeZ * p_pos->m_z;
	gpTerrain = m_terrain;
	g_unk0x67b854 = this;
	m_visibleCount = 0;
	sOcclusionGrid* entry = m_invisible;
	for (int i = 0; i < m_invisibleCount; i++, entry++) {
		int gx = entry->m_x;
		int gy = entry->m_y;
		cOcclusionGridInfo* cell = FUN_inline_Cell(0, gx, gy);
		float top = cell->m_half.m_y + cell->m_centre.m_y;
		if ((GetTerrainGridVisibility(gx, gy) & 4) == 0) {
			g_unk0x67b85c = GetGridCluster(gx, gy);
			for (int corner = 0; corner < 4; corner++) {
				g_unk0x67ba70 = -2.1474836e+09f;
				sVec2 delta;
				delta.m_x = (float) ((corner & 1) + gx) - px;
				delta.m_y = (float) ((corner >> 1 & 1) + gy) - pz;
				Rasterise(px, pz, delta.m_x, delta.m_y, m_width, m_height, ExitGridCheck);
				if (g_unk0x67ba70 > top) {
					break;
				}
			}
			if (g_unk0x67ba70 > top) {
				m_visibleList[m_visibleCount] = (int*) ((char*) m_rowsBase + (entry->m_y * m_width + entry->m_x) * m_numLevels * 8);
				m_visibleCount++;
			}
		}
	}
}

// Finds the level and the 2-bit cell that hold p_pos (within p_radius). Writes a 4-byte
// reference (the object's m_unk0x4c..) to p_out; returns 1 if the position is in the map.
// FUNCTION: LEGORACERS2 0x4d40a0
int cOcclusionDeterminer::GetOcclusionLink(Vector* p_pos, float p_radius, unsigned char* p_out)
{
	int level = 0;
	int cellX;
	int cellZ;
	p_out[0] = 0xfe;
	p_out[1] = 0;
	*(short*) (p_out + 2) = 0;
	if (m_ready == 1) {
		Vector pos = *p_pos;
		if (m_rotated == 1) {
			pos -= m_origin;
			pos.FUN_004a4e00(m_matrix);
		}

		pos -= m_offset;
		cellX = FUN_inline_FloatToInt(pos.m_x * m_invSizeX - 0.5f);
		cellZ = FUN_inline_FloatToInt(pos.m_z * m_invSizeZ - 0.5f);
		if (cellX >= 0 && cellZ >= 0 && cellX < m_width && cellZ < m_height) {
			pos.m_x -= m_half.m_x;
			pos.m_z -= m_half.m_z;
			float minX = pos.m_x - p_radius;
			float maxX = pos.m_x + p_radius;
			float minZ = pos.m_z - p_radius;
			float maxZ = pos.m_z + p_radius;
			float top = pos.m_y + p_radius;
			for (level = 0; level < m_numLevels; level++, cellX = cellX >> 1, cellZ = cellZ >> 1) {
				cOcclusionGridInfo* cell = (cOcclusionGridInfo*) ((char*) m_grid[level] + ((cellZ << (m_log2Width - level)) + cellX) * 0x20);
				Vector& centre = cell->m_centre;
				Vector min;
				min.m_x = centre.m_x - cell->m_half.m_x;
				min.m_y = centre.m_y - cell->m_half.m_y;
				min.m_z = centre.m_z - cell->m_half.m_z;
				Vector max;
				max.m_x = centre.m_x + cell->m_half.m_x;
				float cy = centre.m_y;
				max.m_y = cy + cell->m_half.m_y;
				max.m_z = centre.m_z + cell->m_half.m_z;
				if (minX >= min.m_x && maxX <= max.m_x && minZ >= min.m_z && maxZ <= max.m_z && top >= min.m_y &&
					max.m_y + m_unk0xcc >= top) {
					unsigned char log2 = *((unsigned char*) m_rowsBase + 5 + level * 8);
					int index = (cellZ << log2) + cellX;
					p_out[1] = (unsigned char) ((index & 3) << 1);
					*(short*) (p_out + 2) = (short) (index >> 2);
					p_out[0] = (unsigned char) level;
					return 1;
				}
			}
		}
	}

	return 0;
}

// The 2-bit value of (p_x, p_y) in a row of the quad tree table; 3 = look one level down.
inline unsigned int FUN_inline_RowBits(sOcclusionRow* p_row, int p_x, int p_y, int p_level)
{
	int index = ((p_y >> p_level) << p_row->m_log2Width) + (p_x >> p_level);
	unsigned int bits = (p_row->m_cells[index >> 2] >> ((index & 3) << 1)) & 3;
	while (bits == 3) {
		p_level--;
		p_row--;
		index = ((p_y >> p_level) << p_row->m_log2Width) + (p_x >> p_level);
		bits = (p_row->m_cells[index >> 2] >> ((index & 3) << 1)) & 3;
	}
	return bits;
}

// The visibility state of the cell (p_x, p_y): the box state of the highest level that is not
// 8, with bit 0 added when the invisible grids cannot see it (0x100 list) or the viewer's row
// says so.
// FUNCTION: LEGORACERS2 0x4d42e0
unsigned int cOcclusionDeterminer::GetTerrainGridVisibility(int p_x, int p_y)
{
	int shift = m_unk0xf4;
	int x = p_x >> shift;
	p_y >>= shift;
	unsigned int state; // read unassigned when there are no levels, as in the original
	int i;
	for (i = m_numLevels - 1; i > -1; i--) { // match-only: the original tests against 0 (test/js); -1 keeps constant 0 out of a register here
		state = m_grid[i][((p_y >> i) << (m_log2Width - i)) + (x >> i)].m_state;
		if (state != 8) {
			break;
		}
	}
	if (i <= -1) { // match-only: see the loop above
		i = 0;
	}
	if (state != 4) {
		unsigned int value;
		if (m_unk0xb0 != m_unk0xb4) {
			value = FUN_inline_RowBits(&m_unk0xb0[i], x, p_y, i);
		}
		else {
			int count = m_visibleCount;
			value = 0;
			int level = i;
			sOcclusionRow** list = (sOcclusionRow**) m_visibleList;
			for (i = 0; i < count; i++) {
				unsigned int bits = FUN_inline_RowBits(&list[i][level], x, p_y, level);
				if (bits == 0) {
					return state;
				}
				value |= bits;
			}
			if (value == 3) {
				return state | 1;
			}
		}
		return value | state;
	}
	return state;
}

// Tests a box against the five planes. Returns 4 if it is outside, 0 if completely inside, 8 if
// it needs the next level (8 = intersects).
// FUNCTION: LEGORACERS2 0x4d4520
int cOcclusionDeterminer::CompareGridToFrustum(cOcclusionGridInfo* p_info)
{
#define DIST(n, pt, p) (((p)[0] - (pt).m_x) * (n).m_x + ((p)[1] - (pt).m_y) * (n).m_y + ((p)[2] - (pt).m_z) * (n).m_z)
	sOcclusionFrustum* frustum = &m_frustum;
	float negRadius = -p_info->m_radius;
	int i;
	Vector* n;
	for (n = frustum->m_normals; n < frustum->m_normalsEnd; n++) {
		Vector* pt = n + 6;
		if ((p_info->m_centre.m_z - pt->m_z) * n->m_z + ((p_info->m_centre.m_x - pt->m_x) * n->m_x + (p_info->m_centre.m_y - pt->m_y) * n->m_y) <= negRadius) {
			return 4;
		}
	}

	// Names and declaration order from the PS2 symbol data; the two flag accumulators are statics as well.
	static sOcclusionCorners Corners;
	static float* pCorner;
	static float* pCornerEnd = &Corners.m_corner[7][0];
	static int ClipFlags;
	static int ClipFlagsOr;
	static int ClipFlagsAnd;
	ClipFlagsOr = 0;
	ClipFlagsAnd = -1;
	p_info->SetupCorners((float*) Corners.m_corner);
	for (pCorner = (float*) Corners.m_corner; pCorner <= pCornerEnd; pCorner += 3) {
		for (i = 0; i < frustum->m_count; i++) {
			float dist = DIST(frustum->m_normals[i], frustum->m_points[i], pCorner);
			if ((*(unsigned int*) &dist & 0x80000000) != 0) {
				ClipFlags = 1 << i;
				goto next;
			}
		}
		ClipFlags = 0;
	next:
		ClipFlagsOr = ClipFlagsOr | ClipFlags;
		ClipFlagsAnd = ClipFlagsAnd & ClipFlags;
	}
	if (ClipFlagsOr == 0) {
		return 0;
	}
	return ClipFlagsAnd != 0 ? 4 : 8;
}

// Sets up the camera frustum in terrain space and classifies the boxes of the top level (and
// below, where they straddle a plane).
// Sets a frustum's plane count and the end of its used normals.
inline void FUN_inline_SetFrustumCount(sOcclusionFrustum* p_frustum, int p_count)
{
	p_frustum->m_count = p_count;
	p_frustum->m_normalsEnd = &p_frustum->m_normals[p_count];
}

// FUNCTION: LEGORACERS2 0x4d46a0
int cOcclusionDeterminer::FUN_004d46a0(cCamera* p_camera)
{
	int level = m_numLevels - 1;
	int below = level - 1;
	int width = m_width >> level;
	int height = m_height >> level;
	cOcclusionGridInfo* cell = FUN_inline_Cell(level, 0, 0);
	Vector pos = p_camera->m_pos;
	Matrix camera;
	camera.FUN_004a4d30(&p_camera->m_rot);
	pos -= m_origin;
	pos.FUN_004a4e00(m_matrix);
	Matrix product;
	product.GetMatMul(camera, m_matrix);

	sOcclusionFrustum* dst = &m_frustum;
	FUN_inline_SetFrustumCount(&m_frustum, 5);
	sOcclusionFrustum* src = (sOcclusionFrustum*) &p_camera->m_unk0x1d8;
	for (int i = 0; i < dst->m_count; i++) {
		Vector normal = src->m_normals[i];
		Vector point = src->m_points[i];
		normal.FUN_004a4e00(product);
		point.FUN_004a4e00(product);
		point += pos;
		dst->m_normals[i] = normal;
		dst->m_points[i] = point;
	}

	int y;
	for (y = 0; y < height; y++) {
		int x;
		for (x = 0; x < width; x++) {
			int state = CompareGridToFrustum(cell);
			if (state == 8 && below >= 0) {
				FUN_004d48e0(below, x, y);
			}
			cell->m_state = state;
			cell++;
		}
	}
	return 1;
}

// Classifies the four boxes under one box of the level above (recursing where they straddle).
// FUNCTION: LEGORACERS2 0x4d48e0
void cOcclusionDeterminer::FUN_004d48e0(int p_level, int p_x, int p_y)
{
	p_x <<= 1;
	p_y <<= 1;
	int next = p_level - 1;
	int nextX = p_x + 1;
	int nextY = p_y + 1;
	cOcclusionGridInfo* cell = FUN_inline_Cell(p_level, p_x, p_y);
	if (next >= 0) {
		cell->m_state = CompareGridToFrustum(cell);
		if (cell->m_state == 8) {
			FUN_004d48e0(next, p_x, p_y);
		}
		cell++;
		cell->m_state = CompareGridToFrustum(cell);
		if (cell->m_state == 8) {
			FUN_004d48e0(next, nextX, p_y);
		}
		cell += (m_width >> p_level) - 1;
		cell->m_state = CompareGridToFrustum(cell);
		if (cell->m_state == 8) {
			FUN_004d48e0(next, p_x, nextY);
		}
		cell++;
		cell->m_state = CompareGridToFrustum(cell);
		if (cell->m_state == 8) {
			FUN_004d48e0(next, nextX, nextY);
		}
	}
	else {
		cell->m_state = CompareGridToFrustum(cell);
		cell++;
		cell->m_state = CompareGridToFrustum(cell);
		cell += (m_width >> p_level) - 1;
		cell->m_state = CompareGridToFrustum(cell);
		cell++;
		cell->m_state = CompareGridToFrustum(cell);
	}
}

// The 2-bit visibility of the cell (p_x, p_y) in a row of the table.
inline unsigned int FUN_inline_GetVisibility(const sOcclusionRow* p_row, int p_x, int p_y)
{
	int index = (p_y << p_row->m_log2Width) + p_x;
	return (p_row->m_cells[index >> 2] >> ((index & 3) << 1)) & 3;
}

// Stores the 2-bit visibility of the cell (p_x, p_y) in a row of the table.
inline void FUN_inline_SetVisibility(sOcclusionRow* p_row, int p_x, int p_y, int p_value)
{
	unsigned int index = (p_y << p_row->m_log2Width) + p_x;
	unsigned char* cell = p_row->m_cells + (index >> 2);
	int shift = (index & 3) << 1;
	unsigned char keep = ~(3 << shift) & *cell;
	*cell = keep | ((p_value & 3) << shift);
}

// Generates the visibility data: for every viewer cell, the 2-bit visibility of every cell, then
// the upper levels from the lower ones. Reports progress through the application.
// FUNCTION: LEGORACERS2 0x4d4a50
void cOcclusionDeterminer::FUN_004d4a50(cTerrain2* p_terrain)
{
	cApplication* app = GetApp();
	APP_PRINT(app)(app, "Generating occlusion information, please wait ...");
	float start = (float) (int) gpTimer()->VTable0x08();

	m_vbB = FUN_inline_NewVertexBuffer(1, 0x1000);
	m_vbA = FUN_inline_NewVertexBuffer(1, 0x121);

	int total = m_width * m_height;
	// x / y are the loop counters of the whole function: the level loops below reuse them for the cells
	// (frame: {y, cell y} and {x, cell x} share slots in the original; csx1).
	int done;
	int y;
	int x;
	for (y = 0, done = 0; y < m_height; y++) {
		for (x = 0; x < m_width; x++, done++) {
			int rowIndex;
			for (rowIndex = 0; rowIndex < m_height; rowIndex++) {
				int col;
				for (col = 0; col < m_width; col++) {
					FUN_004d4f40(p_terrain, col, rowIndex, x, y);
				}
			}

			cMDTimer* timer = gpTimer();
			float progress = (float) done / total;
			float minutes = ((float) (int) timer->VTable0x08() - start) * 1.6666667e-05f;
			if (minutes > 5.0f && progress > 0.0f) {
				minutes = (1.0f / progress) * minutes;
				cApplication* printer = GetApp();
				APP_PRINT(printer)(printer, "Generating occlusion information, %0.1f%% complete, %0.0f minutes left",
					progress * 100.0f, minutes - minutes * progress);
			}
			else {
				cApplication* printer = GetApp();
				APP_PRINT(printer)(printer, "Generating occlusion information, %0.1f%% complete", progress * 100.0f);
			}
		}
	}

	// Upper levels: col cell is hidden / visible only when all four cells below agree (3 otherwise).
	int row;
	for (row = 0; row < m_numRows; row++) {
		int level;
		for (level = 1; level < m_numLevels; level++) {
			sOcclusionRow* rows = &m_rowsBase[m_numLevels * row + level];
			for (y = 0; y < (m_height >> level); y++) {
				for (x = 0; x < (m_width >> level); x++) {
					int same = 1;
					// The level below through col NAMED pointer: both inline expansions then read m_log2Width / m_cells
					// through one symbol and c2 CSEs the two loads (`rows - 1` written at each call = one inline
					// parameter temp per site, no CSE; csx1 rule CSE-INL). `<< 1` here vs `* 2` in the loop keeps the two
					// doublings separate expressions (the original recomputes y * 2 for the loop).
					sOcclusionRow* below = rows - 1;
					unsigned int value = FUN_inline_GetVisibility(below, x << 1, y << 1);
					int j;
					for (j = 0; j < 2; j++) {
						int i;
						for (i = 0; i < 2; i++) {
							if (FUN_inline_GetVisibility(below, x * 2 + i, y * 2 + j) != value) {
								same = 0;
							}
						}
					}
					// The result as col ternary (not `value = 3` in col one-armed if): the else arm is one more block
					// that `value` and the loop ranges live through while c2 colours (deep10: 65.62 -> 71.12).
					FUN_inline_SetVisibility(rows, x, y, same == 1 ? value : 3);
				}
			}
		}
	}

	FUN_inline_DeleteVertexBuffer(m_vbA);
	FUN_inline_DeleteVertexBuffer(m_vbB);
}

// Hit test of one of the quads against a point; see CreateStaticInformation2.
// FUNCTION: LEGORACERS2 0x4d4ec0
int __cdecl InvisibleGridCheck(int p_x, int p_y)
{
	sTerrainTile* tile = gpTerrain->GetGridInfo(p_x, p_y);
	if ((TILE_TYPE(tile) & 0xfe) != 0xe && g_unk0x67ba6c < 0x20) {
		int i;
		for (i = 0; i < g_unk0x67ba6c; i++) {
			if (g_unk0x67b868[i].m_x == p_x && g_unk0x67b868[i].m_y == p_y) {
				return 1;
			}
		}
		g_unk0x67b868[g_unk0x67ba6c].m_x = p_x;
		g_unk0x67b868[g_unk0x67ba6c].m_y = p_y;
		g_unk0x67b868[g_unk0x67ba6c].m_group = 0;
		g_unk0x67ba6c++;
	}
	return 1;
}

// Casts the visibility rays between two cells' boxes. Returns 2 if every ray from the first box
// to the second is blocked by the terrain, 1 if they are only partly visible (checked against the
// quads), 0 if visible.
// FUNCTION: LEGORACERS2 0x4d4f40
void cOcclusionDeterminer::FUN_004d4f40(cTerrain2* p_terrain, int p_x1, int p_y1, int p_x2, int p_y2)
{
	sOcclusionRow* row = (sOcclusionRow*) ((char*) m_rowsBase + (m_width * p_y2 + p_x2) * m_numLevels * 8);
	if (p_x2 == p_x1 && p_y2 == p_y1) {
		FUN_inline_SetVisibility(row, p_x1, p_y1, 0);
	}
	else {
		gpTerrain = p_terrain;
		Vector dir;
		dir.m_y = 0.0f;
		int result = CreateStaticInformation2(p_terrain, p_x1, p_y1, p_x2, p_y2);
		if (result != 0) {
			// Walk the 16 rays between the corners of the two cells and collect the undrawn grids they cross.
			g_unk0x67ba6c = 0;
			int a;
			for (a = 0; a < 4; a++) {
				for (int b = 0; b < 4; b++) {
					Vector start;
					start.m_x = (float) ((p_x2 + (a & 1)) << m_unk0xf4);
					start.m_y = 0.0f;
					start.m_z = (float) ((p_y2 + (b & 1)) << m_unk0xf4);
					dir.m_x = (float) ((p_x1 + (a >> 1)) << m_unk0xf4);
					dir.m_z = (float) ((p_y1 + (b >> 1)) << m_unk0xf4);
					dir -= start;
					Rasterise(start.m_x, start.m_z, dir.m_x, dir.m_z, p_terrain->m_tilesX,
						p_terrain->m_tilesY, InvisibleGridCheck);
				}
			}

			// The first grid of each group of touching grids.
			int groups = 0;
			int i;
			// match-only: the redundant guard reproduces the original loop entry (LOOPOPT-GATE)
			if (g_unk0x67ba6c > 0) {
				for (i = 0; i < g_unk0x67ba6c; i++) {
					int j;
					for (j = 0; j < i; j++) {
						if (abs(g_unk0x67b868[j].m_x - g_unk0x67b868[i].m_x) < 2 &&
							abs(g_unk0x67b868[j].m_y - g_unk0x67b868[i].m_y) < 2) {
							break;
						}
					}

					if (j == i) {
						g_unk0x67b868[i].m_group = 1;
						groups++;
					}
				}
			}

			if (groups > 0) {
				cOcclusionGridInfo* cell = &m_grid[0][(p_y2 << m_log2Width) + p_x2];
				for (i = 0; i < g_unk0x67ba6c; i++) {
					int gx = g_unk0x67b868[i].m_x >> m_unk0xf4;
					int gy = g_unk0x67b868[i].m_y >> m_unk0xf4;
					float boxB[24];
					float boxG[24];
					cOcclusionGridInfo* other = &m_grid[0][(gy << m_log2Width) + gx];
					cell->SetupCornersWithIncrement(boxB, m_unk0xc8);
					other->SetupCornersWithIncrement(boxG, 0.0f);
					int outer;
					for (outer = 4; outer < 8; outer++) {
						int inner;
						for (inner = 4; inner < 8; inner++) {
							float t = 1.0f;
							Vector out1;
							Vector out2;
							if (p_terrain
									->RayOccluded(&boxB[outer * 3], &boxG[inner * 3], &t, &out1.m_x, &out2.m_x) == 0) {
								break;
							}
						}

						if (inner < 8) {
							break;
						}
					}

					if (outer != 8) {
						int visible = CreateStaticInformation2(p_terrain, p_x1, p_y1, gx, gy);
						if (visible == 0) {
							result = 0;
							break;
						}

						if (visible == 1) {
							result = 1;
						}
					}
				}
			}
		}

		FUN_inline_SetVisibility(row, p_x1, p_y1, result);
	}
}

// FUNCTION: LEGORACERS2 0x4d5310
int cOcclusionDeterminer::CreateStaticInformation2(cTerrain2* p_terrain, int p_x1, int p_y1, int p_x2, int p_y2)
{
	float boxB[24];
	float boxA[24];
	cOcclusionGridInfo* cellA = &m_grid[0][(p_y1 << m_log2Width) + p_x1];
	m_grid[0][(p_y2 << m_log2Width) + p_x2].SetupCornersWithIncrement(boxB, m_unk0xc8);
	cellA->SetupCornersWithIncrement(boxA, m_unk0xcc);

	int i;
	int j;
	int count;
	float hitT;
	Vector out1;
	Vector out2;
	for (i = 4; i < 8; i++) {
		for (j = 4; j < 8; j++) {
			hitT = 1.0f;
			if (p_terrain->RayOccluded(&boxB[i * 3], &boxA[j * 3], &hitT, &out1.m_x, &out2.m_x) == 0) {
				break;
			}
		}
		if (j < 8) {
			break;
		}
	}
	if (i == 8) {
		return 2;
	}

	cellA->SetupCornersWithIncrement(boxA, 0.001f);
	for (i = 4; i < 8; i++) {
		for (j = 4; j < 8; j++) {
			hitT = 1.0f;
			if (p_terrain->RayOccluded(&boxB[i * 3], &boxA[j * 3], &hitT, &out1.m_x, &out2.m_x) == 0) {
				GetPolygons(p_terrain, p_x1, p_y1, &count);
				for (int quad = 0; quad < count; quad++) {
					for (int corner = 0; corner < 8; corner++) {
						if (FUN_004d5720(quad, &boxB[corner * 3]) == 0) {
							return 0;
						}
					}
				}
				return 1;
			}
		}
	}
	return 1;
}

// Position of vertex p_index / of the vertex at the cursor, and the cursor's step.
inline Vector* FUN_inline_VbAt(cSourceVertexBuffer* p_vb, int p_index)
{
	return (Vector*) (p_index * p_vb->m_stride + p_vb->m_data + p_vb->m_posOffset);
}

inline Vector* FUN_inline_VbCur(cSourceVertexBuffer* p_vb)
{
	return (Vector*) (p_vb->m_cursor + p_vb->m_posOffset);
}

inline void FUN_inline_VbNext(cSourceVertexBuffer* p_vb)
{
	p_vb->m_cursor += p_vb->m_stride;
}

// Fills the quads vertex buffer (m_vbB) with the terrain quads of the grid at (p_x, p_y).
// FUNCTION: LEGORACERS2 0x4d54f0
void cOcclusionDeterminer::GetPolygons(cTerrain2* p_terrain, int p_x, int p_y, int* p_count)
{
	int shift = m_unk0xf4;
	*p_count = 0;
	p_x <<= shift;
	p_y <<= shift;
	m_vbB->m_cursor = m_vbB->m_data;
	for (int tileY = 0; tileY < m_tilesPerCell; tileY++) {
		for (int tileX = 0; tileX < m_tilesPerCell; tileX++) {
			int width;
			int height;
			p_terrain->GetGridVertices(m_vbA, 0, tileX + p_x, tileY + p_y, &width, &height);
			for (int row = 0; row < height - 1; row++) {
				for (int step = 0; step < width - 1; step++) {
					*FUN_inline_VbCur(m_vbB) = *FUN_inline_VbAt(m_vbA, row * width + step);
					FUN_inline_VbNext(m_vbB);
					*FUN_inline_VbCur(m_vbB) = *FUN_inline_VbAt(m_vbA, row * width + step + 1);
					FUN_inline_VbNext(m_vbB);
					*FUN_inline_VbCur(m_vbB) = *FUN_inline_VbAt(m_vbA, (row + 1) * width + step);
					FUN_inline_VbNext(m_vbB);
					*FUN_inline_VbCur(m_vbB) = *FUN_inline_VbAt(m_vbA, (row + 1) * width + step + 1);
					FUN_inline_VbNext(m_vbB);
					(*p_count)++;
				}
			}
		}
	}
}


// Tests p_point against the four edges of a quad of m_vbB and the quad's plane (inside = 1).
// Four written-out edge tests with the inline operator-= (0x43d230), cross (0x4d5be0) and dot (0x431ef0). The
// original's inline budget (caller ~530 IL, budget ~1060, charged sequentially) runs out at the third test: there
// it calls the dot, and in the fourth test every -=, the cross and the dot. With plain Vector* vertex pointers
// the budget cut falls exactly there (fx24, measured with tools/inlprobe.py); the two dots that the original
// calls are written as calls because our dot is an inline twin (the real 0x431ef0 is out of line in hud.cpp).
// The quad index is the parameter shifted in place and post-incremented per vertex (`shl edx, 2` / `inc edx`).

// Position of vertex p_index of a source vertex buffer.
inline Vector* FUN_inline_VertexPos(cSourceVertexBuffer* p_vb, int p_index)
{
	return (Vector*) (p_vb->m_stride * p_index + p_vb->m_data + p_vb->m_posOffset);
}

// match-only (fx30): component reads through inline accessors. Each accessor read is a float value passed through an
// inline unchanged, which adds one x87 pseudo entry (0x162) to c2's scheduling list without emitting code. Test 3 of
// 0x4d5720 needs exactly that many extra entries before the dot's `lea edx`: its block then fills the 81-entry
// scheduling window right after the `lea edx`, so the dot's `push edx` / `lea ecx` start the next window and stay glued
// to the call (vc6_scheduling.md 8.2 / 8.4 window cut). Five accessor reads (all but a.y) = the original; six = one too
// many (the `lea edx` moves too). The bytes equal sVec3Cross::FUN_004d5be0's inline expansion.
inline float FUN_inline_VecX(const Vector* p_v) { return p_v->m_x; }
inline float FUN_inline_VecY(const Vector* p_v) { return p_v->m_y; }
inline float FUN_inline_VecZ(const Vector* p_v) { return p_v->m_z; }

inline void FUN_inline_CrossByAccessors(Vector* p_out, const Vector* p_a, const Vector* p_b)
{
	float x = p_a->m_y * FUN_inline_VecZ(p_b) - FUN_inline_VecY(p_b) * FUN_inline_VecZ(p_a);
	float y = FUN_inline_VecX(p_b) * FUN_inline_VecZ(p_a) - FUN_inline_VecX(p_a) * FUN_inline_VecZ(p_b);
	p_out->m_z = FUN_inline_VecX(p_a) * FUN_inline_VecY(p_b) - FUN_inline_VecX(p_b) * p_a->m_y;
	p_out->m_x = x;
	p_out->m_y = y;
}

// FUNCTION: LEGORACERS2 0x4d5720
int cOcclusionDeterminer::FUN_004d5720(int p_quad, float* p_point)
{
	p_quad <<= 2;
	Vector* corner0 = FUN_inline_VertexPos(m_vbB, p_quad++);
	Vector* corner1 = FUN_inline_VertexPos(m_vbB, p_quad++);
	Vector* corner2 = FUN_inline_VertexPos(m_vbB, p_quad++);
	Vector* corner3 = FUN_inline_VertexPos(m_vbB, p_quad);
	Vector* point = (Vector*) p_point;

	Vector origin = *corner0;
	Vector edge0 = *corner1;
	Vector edge1 = *corner2;
	Vector toPoint;
	sVec3Cross n;

	edge0 -= origin;
	edge1 -= origin;
	toPoint = *point;
	toPoint -= origin;
	n.FUN_004d5be0(&edge1, &edge0);
	if (n.FUN_inline_Dot(toPoint) >= 0.0f) {
		return 0;
	}
	origin = *corner1;
	edge0 = *corner3;
	edge1 = *corner0;
	edge0 -= origin;
	edge1 -= origin;
	toPoint = *point;
	toPoint -= origin;
	n.FUN_004d5be0(&edge1, &edge0);
	if (n.FUN_inline_Dot(toPoint) >= 0.0f) {
		return 0;
	}
	origin = *corner3;
	edge0 = *corner2;
	edge1 = *corner1;
	edge0 -= origin;
	edge1 -= origin;
	toPoint = *point;
	toPoint -= origin;
	FUN_inline_CrossByAccessors(&n, &edge1, &edge0); // match-only: see FUN_inline_CrossByAccessors
	// match-only: the budget-cut call of the dot, written by hand (the inline twin cannot be cut into it)
	if (n.FUN_00431ef0(toPoint) >= 0.0f) {
		return 0;
	}
	origin = *corner2;
	edge0 = *corner0;
	edge1 = *corner3;
	edge0 -= origin;
	edge1 -= origin;
	toPoint = *point;
	toPoint -= origin;
	n.FUN_004d5be0(&edge1, &edge0);
	// match-only: the budget-cut call of the dot, written by hand (the inline twin cannot be cut into it)
	if (n.FUN_00431ef0(toPoint) >= 0.0f) {
		return 0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d5be0
inline sVec3Cross* sVec3Cross::FUN_004d5be0(const Vector* p_a, const Vector* p_b)
{
	const Vector* b = p_b;
	float x = p_a->m_y * p_b->m_z - b->m_y * p_a->m_z;
	float y = p_b->m_x * p_a->m_z - p_a->m_x * b->m_z;
	m_z = p_a->m_x * b->m_y - b->m_x * p_a->m_y;
	m_x = x;
	m_y = y;
	return this;
}

// The 8 corners of the cell (p_x, p_y)'s box, rotated into the world.
// FUNCTION: LEGORACERS2 0x4d5c30
int cOcclusionDeterminer::GetWorldGridCoordinates(int p_x, int p_y, float* p_out)
{
	int shift = m_unk0xf4;
	m_grid[0][((p_y >> shift) << m_log2Width) + (p_x >> shift)].SetupCornersWithIncrement(p_out, m_unk0xcc);
	int i;
	for (i = 0; i < 8; i++) {
		Matrix matrix;
		matrix.FUN_004a4d30(&m_rot);
		((Vector*) (p_out + i * 3))->FUN_004a4e00(matrix);
		p_out[i * 3] = p_out[i * 3] + m_origin.m_x;
		p_out[i * 3 + 1] = p_out[i * 3 + 1] + m_origin.m_y;
		p_out[i * 3 + 2] = p_out[i * 3 + 2] + m_origin.m_z;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d5cd0
void cOcclusionGridInfo::SetupCorners(float* p_out)
{
	Vector lo = FUN_inline_Vec3(m_centre.m_x - m_half.m_x, m_centre.m_y - m_half.m_y, m_centre.m_z - m_half.m_z);
	Vector hi = FUN_inline_Vec3(m_centre.m_x + m_half.m_x, m_centre.m_y + m_half.m_y, m_centre.m_z + m_half.m_z);
	((Vector*) p_out)[2] = lo;
	((Vector*) p_out)[5] = hi;
	p_out[0] = p_out[12] = p_out[18] = lo.m_x;
	p_out[3] = p_out[9] = p_out[21] = hi.m_x;
	p_out[13] = p_out[19] = p_out[22] = hi.m_y;
	p_out[1] = p_out[4] = p_out[10] = lo.m_y;
	p_out[11] = p_out[20] = p_out[23] = lo.m_z;
	p_out[2] = p_out[5] = p_out[14] = hi.m_z;
}

// FUNCTION: LEGORACERS2 0x4d5da0
void cOcclusionGridInfo::SetupCornersWithIncrement(float* p_out, float p_extraHeight)
{
	Vector lo = FUN_inline_Vec3(m_centre.m_x - m_half.m_x, m_centre.m_y - m_half.m_y, m_centre.m_z - m_half.m_z);
	Vector hi = FUN_inline_Vec3(m_centre.m_x + m_half.m_x, m_centre.m_y + m_half.m_y, m_centre.m_z + m_half.m_z);
	p_out[0] = p_out[6] = p_out[12] = p_out[18] = lo.m_x;
	p_out[3] = p_out[9] = p_out[15] = p_out[21] = hi.m_x;
	p_out[1] = p_out[4] = p_out[7] = p_out[10] = lo.m_y;
	p_out[13] = p_out[16] = p_out[19] = p_out[22] = hi.m_y + p_extraHeight;
	p_out[8] = p_out[11] = p_out[20] = p_out[23] = lo.m_z;
	p_out[2] = p_out[5] = p_out[14] = p_out[17] = hi.m_z;
}

// Saves the map: version 3, the size, the visibility data and the boxes of every level.
// FUNCTION: LEGORACERS2 0x4d5e50
void cOcclusionDeterminer::SaveInformation(const char* p_file)
{
	int result;
	cFile file(p_file, 1, &result);
	int width = m_width;
	int height = m_height;
	int version = 3;
	file.Write(&version, 4);
	file.Write(&m_width, 4);
	file.Write(&m_height, 4);
	file.Write(m_visData, m_visSize);
	int i;
	for (i = 0; i < m_numLevels; i++) {
		file.Write(m_grid[i], height * width * 0x20);
		width = width >> 1;
		height = height >> 1;
	}
}

// Loads the map; returns 0 if the file is missing or does not match.
// FUNCTION: LEGORACERS2 0x4d5f30
int cOcclusionDeterminer::LoadInformation(const char* p_file)
{
	int result;
	cFile file(p_file, 0, &result);
	int version;
	int width;
	int height;
	if (result != 0 && (file.FUN_004a2290(&version, 4, 1), version == 3)) {
		file.FUN_004a2290(&width, 4, 1);
		file.FUN_004a2290(&height, 4, 1);
		if (width == m_width && height == m_height) {
			file.FUN_004a2290(m_visData, m_visSize, 1);
			int i;
			for (i = 0; i < m_numLevels; i++) {
				file.FUN_004a2290(m_grid[i], height * width * 0x20, 1);
				width = width >> 1;
				height = height >> 1;
			}
			return 1;
		}
	}
	return 0;
}

// Tests a segment against the two triangles of a terrain cell quad.
// FUNCTION: LEGORACERS2 0x4d6050
int __cdecl FUN_004d6050(float* p_quad, float* p_start, float* p_dir, float* p_t, float* p_out1, float* p_out2)
{
	if (RayTriangleIntersect(p_start, p_dir, p_quad, p_quad + 3, p_quad + 6, p_t, p_out2, p_out1)) {
		return 1;
	}
	return RayTriangleIntersect(p_start, p_dir, p_quad + 6, p_quad + 3, p_quad + 9, p_t, p_out2, p_out1) != 0;
}

// The segment direction of RayOccluded. A Vector with the empty default constructor: the original
// has its ret-only initialiser (0x4d60c0 / 0x4d60d0) here, between FUN_004d6050 and
// ProcessTerrainCell, so it is defined here.
// GLOBAL: LEGORACERS2 0x67baf0
Vector g_unk0x67baf0;

// Grid callback of RayOccluded: tests the segment against the cell's terrain quad.
// FUNCTION: LEGORACERS2 0x4d60e0
int __cdecl ProcessTerrainCell(int p_x, int p_y)
{
	float quad[12];
	if (gpTerrain->GetCornerPoints(p_x, p_y, quad)) {
		if (FUN_004d6050(quad, g_unk0x67bae0, &g_unk0x67baf0.m_x, g_unk0x67b864, g_unk0x67b84c, g_unk0x67b848)) {
			g_unk0x67ba68 = 1;
			((Vector*) g_unk0x67b848)->Normalise();
			return 0;
		}
	}
	return 1;
}

// Casts the segment p_a .. p_end through the terrain grid. Returns 1 if it hits a quad (hit
// point in p_out1, the normalised direction in p_out2).
// FUNCTION: LEGORACERS2 0x4d6160
int cTerrain2::RayOccluded(float* p_start, float* p_end, float* p_t, float* p_out1, float* p_out2)
{
	g_unk0x67ba68 = 0;
	g_unk0x67bae0 = p_start;
	g_unk0x67baf0.m_x = p_end[0];
	g_unk0x67baf0.m_y = p_end[1];
	g_unk0x67baf0.m_z = p_end[2];
	g_unk0x67baf0.m_x = g_unk0x67baf0.m_x - p_start[0];
	g_unk0x67baf0.m_y = g_unk0x67baf0.m_y - p_start[1];
	g_unk0x67baf0.m_z = g_unk0x67baf0.m_z - p_start[2];
	g_unk0x67b864 = p_t;
	g_unk0x67b848 = p_out2;
	g_unk0x67b84c = p_out1;
	gpTerrain = this;
	float yy = g_unk0x67baf0.m_y * g_unk0x67baf0.m_y;
	if (g_unk0x67baf0.m_x * g_unk0x67baf0.m_x + g_unk0x67baf0.m_z * g_unk0x67baf0.m_z + yy < 0.00001f) {
		return 0;
	}
	cTerrain2* terrain = this;
	float scaleX = 1.0f / terrain->m_scaleX;
	float scaleZ = 1.0f / terrain->m_scaleZ;
	float az = p_start[2];
	float ax = p_start[0];
	Rasterise(ax * scaleX + TERRAIN_FLOAT(this, 0x164), az * scaleZ + TERRAIN_FLOAT(this, 0x168),
		g_unk0x67baf0.m_x * scaleX, g_unk0x67baf0.m_z * scaleZ, TERRAIN_INT(this, 0x15c), TERRAIN_INT(this, 0x160),
		ProcessTerrainCell);
	return g_unk0x67ba68;
}
