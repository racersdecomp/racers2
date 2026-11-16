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

// The renderer g_unk0x549dfc, as far as this unit uses it (slots 0x44, 0xfc and 0x100).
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
	virtual void SFC(cTerrain2* p_terrain, void* p_out, sVec3* p_pos, int p_a, sModelMesh* p_mesh, int p_b) = 0;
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
	virtual sVec3* S14() = 0;
	virtual sMatrix33* S18() = 0;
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

typedef void (__cdecl* tAppPrint)(cApp* p_app, const char* p_format, ...);
#define APP_PRINT(app) ((tAppPrint) (*(void***) (app))[0x10 / 4])

// GLOBAL: LEGORACERS2 0x67bafc
cUnk0x67bafc* g_unk0x67bafc;

// State shared between the member functions and the grid callbacks.
// GLOBAL: LEGORACERS2 0x67b854
cUnk0x67bafc* g_unk0x67b854;
// GLOBAL: LEGORACERS2 0x67b858
cTerrain2* g_unk0x67b858;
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
// GLOBAL: LEGORACERS2 0x67baf0
sVec3 g_unk0x67baf0;
// GLOBAL: LEGORACERS2 0x67b864
float* g_unk0x67b864;
// GLOBAL: LEGORACERS2 0x67b84c
float* g_unk0x67b84c;
// GLOBAL: LEGORACERS2 0x67b848
float* g_unk0x67b848;
// GLOBAL: LEGORACERS2 0x67b850
int g_unk0x67b850;
// GLOBAL: LEGORACERS2 0x67bae8
int g_unk0x67bae8;
// GLOBAL: LEGORACERS2 0x67b868
sOcclusionGrid g_unk0x67b868[0x20];

// 8 corners of a box, the function-local static of FUN_004d4520 (its empty destructor is
// registered with atexit: 0x4d4690).
struct sOcclusionCorners {
	~sOcclusionCorners() {}

	sVec3 m_corner[8];
};

// Cross product helper (0x4d5be0, a plain function in this unit).
struct sVec3Cross : public sVec3 {
	sVec3Cross* FUN_004d5be0(const sVec3* p_a, const sVec3* p_b);
};

// Triangle test in another unit (0x4f8470, stubs_u2.cpp).
int __cdecl FUN_004f8470(float* p_start, float* p_dir, float* p_v0, float* p_v1, float* p_v2, float* p_t, float* p_out2, float* p_out1);

// Source vertex buffer constructor in another unit (0x4b5f10) and its use here.
// The constructor (0x4b5f10) is in stubs_u2.cpp.

// A vertex buffer that allocates its own data (the allocation is part of the inlined constructor:
// the original does it inside the new-expression's non-null arm).
class cOwnedVertexBuffer : public cSourceVertexBuffer {
public:
	cOwnedVertexBuffer(unsigned short p_flags, short p_count) : cSourceVertexBuffer(p_flags, p_count, 0, 4)
	{
		m_data = (unsigned char*) cMemManager::GetInstance()->Alloc(m_count * m_stride, "cSourceVertexBuffer");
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
			{ cMemManager* mm = cMemManager::GetInstance(); mm->Free(p_buffer->m_data); }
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

// FUNCTION: LEGORACERS2 0x4d2cb0
cUnk0x67bafc::cUnk0x67bafc(const char* p_file, cTerrain2* p_terrain, int p_maxSize, int p_generate)
{
	m_mesh = 0;
	m_vbA = 0;
	m_vbB = 0;
	if (FUN_0049a760()->VTable0x14() == 0) {
		g_unk0x67bafc = this;
	}
	m_unk0xcc = 10.0f;
	m_terrain = p_terrain;
	m_hidden = 0;
	m_unk0xc8 = 5.0f;

	// The terrain's position and rotation (slots 5 and 6 of its cUnk0x54 part).
	sVec3* pos = TERRAIN_PART(p_terrain)->S14();
	m_origin = *pos;
	m_rot.FUN_004a55f0(*TERRAIN_PART(p_terrain)->S18());

	int tilesX = TERRAIN_INT(p_terrain, 0x1bc);
	m_width = tilesX;
	int tilesY = TERRAIN_INT(p_terrain, 0x1c0);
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
	m_unk0xec = TERRAIN_INT(p_terrain, 0x1c0) - 1;
	m_log2Height = FUN_004a5df0(TERRAIN_INT(p_terrain, 0x1c0));
	m_unk0xf4 = FUN_004a5df0(TERRAIN_INT(p_terrain, 0x1bc)) - FUN_004a5df0(m_width);

	m_visibleList = 0;
	m_invisible = 0;
	m_invisibleCount = 0;
	m_visibleCount = 0;
	int i;
	for (i = 0; i < TERRAIN_INT(p_terrain, 0x1c4); i++) {
		if ((TILE_TYPE((char*) TERRAIN_INT(p_terrain, 0x1d0) + i * 0x120) & 0xfe) != 0xe) {
			m_invisibleCount++;
		}
	}

	if (m_invisibleCount > 0) {
		{ cMemManager* mm = cMemManager::GetInstance(); m_invisible = (sOcclusionGrid*) mm->Alloc(m_invisibleCount << 4, "List of invisible terrain grids"); }
		{ cMemManager* mm = cMemManager::GetInstance(); m_visibleList = (int**) mm->Alloc(m_invisibleCount << 2, "List of invisible terrain grids"); }

		int count = 0;
		int y;
		for (y = 0; y < TERRAIN_INT(p_terrain, 0x1c0); y++) {
			int x;
			for (x = 0; x < TERRAIN_INT(p_terrain, 0x1bc); x++) {
				sTerrainTile* tile = p_terrain->FUN_004ca850(x, y);
				if ((TILE_TYPE(tile) & 0xfe) != 0xe) {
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
			int next = grids[i].m_group;
			int j = i;
			if (next != i) {
				do {
					j = next;
					next = grids[j].m_group;
				} while (next != j);
			}
			grids[i].m_id = grids[j].m_id;
		}
	}

	int smaller = m_width;
	if (m_width >= m_height) {
		smaller = m_height;
	}
	if (smaller >= 2) {
		int tiles = TERRAIN_INT(p_terrain, 0x1bc) / m_width;
		m_tilesPerCell = tiles;
		m_cellSizeX = (float) ((TERRAIN_INT(p_terrain, 0x1c8) - 1) * tiles) * p_terrain->m_scaleX;
		m_cellSizeZ = (float) ((TERRAIN_INT(p_terrain, 0x1cc) - 1) * tiles) * p_terrain->m_scaleZ;
		m_invSizeX = 1.0f / m_cellSizeX;
		m_invSizeZ = 1.0f / m_cellSizeZ;

		sMatrix33 matrix;
		matrix.FUN_004a4d30(&m_rot);
		m_matrix.FUN_004a5040(matrix);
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

		m_numLevels = FUN_004a5df0(smaller) + 1;
		m_numRows = m_height * m_width + 1;
		m_visSize = 0;
		for (i = 0; i < m_numLevels; i++) {
			char level = (char) i;
			int width = m_width >> level;
			FUN_004a5df0(width);
			int bytes = (((m_height >> level) * width) + 3) >> 2;
			m_levelBytes[i] = bytes;
			m_visSize += bytes;
		}
		m_visSize = m_visSize * m_numRows;

		{ cMemManager* mm = cMemManager::GetInstance(); m_rowsBase = (sOcclusionRow*) mm->Alloc(m_numLevels * m_numRows * 8, "Occlusion quad trees"); }
		{ cMemManager* mm = cMemManager::GetInstance(); m_visData = (unsigned char*) mm->Alloc(m_visSize, "Occlusion quad tree visibility data"); }
		{
			int visBytes = m_visSize;
			FILL_MEMORY(m_visData, 0, visBytes, vis);
		}

		unsigned char* cells = m_visData;
		sOcclusionRow* row = m_rowsBase;
		for (i = 0; i < m_numRows; i++) {
			int level;
			for (level = 0; level < m_numLevels; level++) {
				row->m_cells = cells;
				row->m_level = (unsigned char) level;
				row->m_log2Width = (unsigned char) FUN_004a5df0(m_width >> row->m_level);
				row++;
				cells += m_levelBytes[level];
			}
		}

		int width = m_width;
		int height = m_height;
		m_unk0xb4 = m_rowsBase + m_width * m_height * m_numLevels;
		m_unk0xb0 = m_unk0xb4;
		m_log2Width = FUN_004a5df0(width);
		for (i = 0; i < m_numLevels; i++) {
			m_grid[i] = (sOcclusionCell*) cMemManager::GetInstance()->Alloc(height * width * 0x20, "Occlusion grid info");
			width = width >> 1;
			height = height >> 1;
		}

		if (p_generate == 0) {
			m_ready = FUN_004d5f30(p_file);
			if (m_ready == 0) {
				FUN_004d3590(p_terrain);
				return;
			}
		}
		else {
			FUN_004d3590(p_terrain);
			FUN_004d4a50(p_terrain);
			FUN_004d5e50(p_file);
			m_ready = 1;
		}

		m_mesh = new sModelMesh;
		m_mesh->m_unk0x0c = (cVertexBufferView*) ((cOcclusionRenderer*) g_unk0x549dfc)->S44(1, 0x10, 0, 1);
		m_mesh->m_unk0x10 = (cIndexBufferView*) ((cOcclusionRenderer*) g_unk0x549dfc)->S100(0, 0x60);
	}
}

// FUNCTION: LEGORACERS2 0x4d34d0
cUnk0x67bafc::~cUnk0x67bafc()
{
	if (m_mesh) {
		delete m_mesh;
		m_mesh = 0;
	}
	int i;
	for (i = m_numLevels - 1; i >= 0; i--) {
		{ cMemManager* mm = cMemManager::GetInstance(); mm->Free(m_grid[i]); }
	}
	{ cMemManager* mm = cMemManager::GetInstance(); mm->Free(m_visData); }
	{ cMemManager* mm = cMemManager::GetInstance(); mm->Free(m_rowsBase); }
	if (m_visibleList) {
		{ cMemManager* mm = cMemManager::GetInstance(); mm->Free(m_visibleList); }
	}
	if (m_invisible) {
		{ cMemManager* mm = cMemManager::GetInstance(); mm->Free(m_invisible); }
	}
	g_unk0x67bafc = 0;
}

inline void FUN_inline_Min3(sVec3& p_a, const sVec3& p_b)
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

inline void FUN_inline_Max3(sVec3& p_a, const sVec3& p_b)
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
void cUnk0x67bafc::FUN_004d3590(cTerrain2* p_terrain)
{
	sOcclusionCell* cell = m_grid[0];
	int y;
	int x;
	int ty;
	int tx;
	for (y = 0; y < m_height; y++) {
		for (x = 0; x < m_width; x++) {
			cell->m_centre.m_x = 2.1474836e+09f;
			cell->m_centre.m_y = 2.1474836e+09f;
			cell->m_centre.m_z = 2.1474836e+09f;
			cell->m_half.m_x = -2.1474836e+09f;
			cell->m_half.m_y = -2.1474836e+09f;
			cell->m_half.m_z = -2.1474836e+09f;
			for (ty = 0; ty < m_tilesPerCell; ty++) {
				for (tx = 0; tx < m_tilesPerCell; tx++) {
					sTerrainTile* tile = p_terrain->FUN_004ca850(m_tilesPerCell * x + tx, m_tilesPerCell * y + ty);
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
			cell++;
		}
	}

	int level;
	for (level = 1; level < m_numLevels; level++) {
		sOcclusionCell* dst = m_grid[level];
		for (y = 0; y < (m_height >> level); y++) {
			for (x = 0; x < (m_width >> level); x++) {
				dst->m_centre.m_x = 2.1474836e+09f;
				dst->m_centre.m_y = 2.1474836e+09f;
				dst->m_centre.m_z = 2.1474836e+09f;
				dst->m_half.m_x = -2.1474836e+09f;
				dst->m_half.m_y = -2.1474836e+09f;
				dst->m_half.m_z = -2.1474836e+09f;
				for (ty = 0; ty < 2; ty++) {
					for (tx = 0; tx < 2; tx++) {
						sOcclusionCell* src =
							FUN_inline_Cell(level - 1, x * 2 + tx, ty + y * 2);
						FUN_inline_Min3(dst->m_centre, src->m_centre);
						FUN_inline_Max3(dst->m_half, src->m_half);
					}
				}
				dst++;
			}
		}
	}

	// The boxes hold min / max so far: turn them into centre / half size / radius.
	for (level = 0; level < m_numLevels; level++) {
		sOcclusionCell* box = m_grid[level];
		for (y = 0; y < (m_height >> level); y++) {
			for (x = 0; x < (m_width >> level); x++) {
				sVec3 half = box->m_half;
				half -= box->m_centre;
				half *= 0.5f;
				sVec3 centre = box->m_centre;
				centre += half;
				box->m_centre = centre;
				box->m_half = half;
				box->m_radius = (float) sqrt(half.m_x * half.m_x + half.m_z * half.m_z + half.m_y * half.m_y);
				box++;
			}
		}
	}
}

// Works out which boxes are hidden from the camera's position. Returns 1 if the camera is inside
// the map and not hidden.
// FUNCTION: LEGORACERS2 0x4d3a60
int cUnk0x67bafc::FUN_004d3a60(cCamera* p_camera)
{
	m_visibleCount = 0;
	m_unk0xb0 = m_unk0xb4;
	m_hidden = 0;
	if (m_ready == 0) {
		FUN_004d46a0(p_camera);
		return 0;
	}

	sVec3 pos;
	pos.m_x = p_camera->m_pos.m_x;
	pos.m_y = p_camera->m_pos.m_y;
	pos.m_z = p_camera->m_pos.m_z;
	if (m_rotated == 1) {
		pos.m_x = pos.m_x - m_origin.m_x;
		pos.m_y = pos.m_y - m_origin.m_y;
		pos.m_z = pos.m_z - m_origin.m_z;
		pos.FUN_004a4e00(m_matrix);
	}
	pos.m_x = pos.m_x - m_offset.m_x;
	pos.m_y = pos.m_y - m_offset.m_y;
	pos.m_z = pos.m_z - m_offset.m_z;
	int cellX = FUN_inline_FloatToInt(pos.m_x * m_invSizeX - 0.5f);
	float cellZf = pos.m_z * m_invSizeZ - 0.5f;
	int cellZ = FUN_inline_FloatToInt(cellZf);

	sOcclusionCell* cell;
	if (cellX < 0 || cellZ < 0 || m_width <= cellX || m_height <= cellZ ||
		(cell = &m_grid[0][(cellZ << m_log2Width) + cellX], (m_unk0xc8 + cell->m_centre.m_y) + cell->m_half.m_y < pos.m_y)) {
		FUN_004d46a0(p_camera);
		return 0;
	}

	pos.m_x = pos.m_x + m_offset.m_x;
	pos.m_z = pos.m_z + m_offset.m_z;
	if (cell->m_centre.m_y - cell->m_half.m_y <= pos.m_y) {
		cVertexBufferView* vertices = m_mesh->m_unk0x0c;
		cIndexBufferView* indices = m_mesh->m_unk0x10;
		vertices->VTable0x04(0, 0, 1, 0);
		indices->VTable0x04(0, 0, 1);
		char ray[12];
		((cOcclusionRenderer*) g_unk0x549dfc)->SFC(m_terrain, ray, &p_camera->m_pos, 1, m_mesh, 1);
		if ((unsigned short) m_mesh->m_unk0x00 < 2) {
			m_hidden = 1;
		}
		else {
			unsigned short* index = (unsigned short*) indices->m_unk0x10;
			int i = 0;
			if ((unsigned short) m_mesh->m_unk0x00 != 0) {
				do {
					cOcclusionVertexView* view = (cOcclusionVertexView*) vertices;
					float* p;
					float dx, dy, dz, ax, ay, az, bx, by, bz;
					p = view->S54(index[0]);
					dx = pos.m_x - p[0];
					dy = pos.m_y - p[1];
					dz = pos.m_z - p[2];
					p = view->S54(index[1]);
					ax = p[0];
					ay = p[1];
					az = p[2];
					p = view->S54(index[0]);
					ax = ax - p[0];
					ay = ay - p[1];
					az = az - p[2];
					p = view->S54(index[2]);
					bx = p[0];
					by = p[1];
					bz = p[2];
					p = view->S54(index[0]);
					bz = bz - p[2];
					float nz = (by - p[1]) * ax - (bx - p[0]) * ay;
					float nx = bz * ay - (by - p[1]) * az;
					if ((dz * nz + dy * ((bx - p[0]) * az - bz * ax)) + nx * dx <= 0.0f) {
						m_hidden = 1;
						break;
					}
					i++;
					index += 3;
				} while (i < (int) (unsigned short) m_mesh->m_unk0x00);
			}
		}
		indices->VTable0x08(0, 1);
		vertices->VTable0x08(0);
	}
	else {
		m_hidden = 1;
	}

	if (m_hidden == 0) {
		m_unk0xb0 = (sOcclusionRow*) ((char*) m_rowsBase + (m_width * cellZ + cellX) * m_numLevels * 8);
	}
	FUN_004d46a0(p_camera);
	if (m_hidden == 1) {
		FUN_004d3f00(&pos);
		return 0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d3e10
int cUnk0x67bafc::FUN_004d3e10(int p_x, int p_y)
{
	int i;
	for (i = 0; i < m_invisibleCount; i++) {
		if (m_invisible[i].m_x == p_x && m_invisible[i].m_y == p_y) {
			return m_invisible[i].m_id;
		}
	}
	return 0;
}

// Grid callback of the line walk in FUN_004d3f00: finds the highest box top along the line.
// FUNCTION: LEGORACERS2 0x4d3e60
int __cdecl FUN_004d3e60(int p_x, int p_y)
{
	int shift = g_unk0x67b854->m_unk0xf4;
	cTerrain2* terrain = g_unk0x67b854->m_terrain;
	sTerrainTile* tile = terrain->FUN_004ca850(p_x << shift, p_y << shift);
	if ((TILE_TYPE(tile) & 0xfe) == 0xe) {
		sOcclusionCell* cell = &g_unk0x67b854->m_grid[0][(p_y << g_unk0x67b854->m_log2Width) + p_x];
		float top = cell->m_half.m_y + cell->m_centre.m_y;
		if (g_unk0x67ba70 < top) {
			g_unk0x67ba70 = top;
			return 1;
		}
	}
	else {
		if (g_unk0x67b854->FUN_004d3e10(p_x, p_y) != g_unk0x67b85c) {
			g_unk0x67ba70 = 2.1474836e+09f;
			return 0;
		}
	}
	return 1;
}

// Lists the rows of the invisible grids that can be seen from p_pos.
// FUNCTION: LEGORACERS2 0x4d3f00
void cUnk0x67bafc::FUN_004d3f00(sVec3* p_pos)
{
	float invX = m_invSizeX;
	float x = p_pos->m_x;
	int i = 0;
	float invZ = m_invSizeZ;
	float z = p_pos->m_z;
	g_unk0x67b858 = m_terrain;
	g_unk0x67b854 = this;
	m_visibleCount = 0;
	sOcclusionGrid* entry = m_invisible;
	if (0 < m_invisibleCount) {
		do {
			int gy = entry->m_y;
			int gx = entry->m_x;
			sOcclusionCell* cell = &m_grid[0][(gy << m_log2Width) + gx];
			float top = cell->m_half.m_y + cell->m_centre.m_y;
			unsigned int state = FUN_004d42e0(gx, gy);
			if ((state & 4) == 0) {
				g_unk0x67b85c = FUN_004d3e10(gx, gy);
				unsigned int corner = 0;
				do {
					g_unk0x67ba70 = -2.1474836e+09f;
					FUN_004f88f0(invX * x, invZ * z, (float) (int) ((corner & 1) + gx) - invX * x,
						(float) (int) (((int) corner >> 1 & 1U) + gy) - invZ * z, m_width, m_height, FUN_004d3e60);
					if (top < g_unk0x67ba70) {
						goto add;
					}
					corner++;
				} while ((int) corner < 4);
				if (top < g_unk0x67ba70) {
				add:
					m_visibleList[m_visibleCount] = (int*) ((char*) m_rowsBase + (entry->m_y * m_width + entry->m_x) * m_numLevels * 8);
					m_visibleCount++;
				}
			}
			i++;
			entry++;
		} while (i < m_invisibleCount);
	}
}

// Finds the level and the 2-bit cell that hold p_pos (within p_radius). Writes a 4-byte
// reference (the object's m_unk0x4c..) to p_out; returns 1 if the position is in the map.
// FUNCTION: LEGORACERS2 0x4d40a0
int cUnk0x67bafc::FUN_004d40a0(sVec3* p_pos, float p_radius, unsigned char* p_out)
{
	int level = 0;
	p_out[0] = 0xfe;
	p_out[1] = 0;
	*(short*) (p_out + 2) = 0;
	if (m_ready == 1) {
		float x = p_pos->m_x;
		float y = p_pos->m_y;
		float z = p_pos->m_z;
		if (m_rotated == 1) {
			x = x - m_origin.m_x;
			y = y - m_origin.m_y;
			z = z - m_origin.m_z;
			((sVec3*) &x)->FUN_004a4e00(m_matrix);
		}
		x = x - m_offset.m_x;
		z = z - m_offset.m_z;
		int cellX = FUN_inline_FloatToInt(x * m_invSizeX - 0.5f);
		int cellZ = FUN_inline_FloatToInt(z * m_invSizeZ - 0.5f);
		if (cellX >= 0 && cellZ >= 0 && cellX < m_width && cellZ < m_height) {
			x = x - m_half.m_x;
			z = z - m_half.m_z;
			float minX = x - p_radius;
			x = x + p_radius;
			float minZ = z - p_radius;
			z = z + p_radius;
			float top = (y - m_offset.m_y) + p_radius;
			if (0 < m_numLevels) {
				int shift = m_log2Width;
				sOcclusionCell** grid = &m_grid[0];
				do {
					sOcclusionCell* cell = (sOcclusionCell*) ((char*) *grid + ((cellZ << (shift & 0x1f)) + cellX) * 0x20);
					if (cell->m_centre.m_x - cell->m_half.m_x <= minX && x <= cell->m_centre.m_x + cell->m_half.m_x &&
						cell->m_centre.m_z - cell->m_half.m_z <= minZ && z <= cell->m_centre.m_z + cell->m_half.m_z &&
						cell->m_centre.m_y - cell->m_half.m_y <= top &&
						top <= (cell->m_centre.m_y + cell->m_half.m_y) + m_unk0xcc) {
						unsigned char log2 = *((unsigned char*) m_rowsBase + 5 + level * 8);
						p_out[0] = (unsigned char) level;
						int index = (cellZ << (log2 & 0x1f)) + cellX;
						p_out[1] = (unsigned char) ((index & 3) << 1);
						*(short*) (p_out + 2) = (short) (index >> 2);
						return 1;
					}
					grid++;
					level++;
					shift--;
					cellX = cellX >> 1;
					cellZ = cellZ >> 1;
				} while (level < m_numLevels);
			}
		}
	}
	return 0;
}

// The visibility state of the cell (p_x, p_y): the box state of the highest level that is not
// 8, with bit 0 added when the invisible grids cannot see it (0x100 list) or the viewer's row
// says so.
// FUNCTION: LEGORACERS2 0x4d42e0
unsigned int cUnk0x67bafc::FUN_004d42e0(int p_x, int p_y)
{
	int shift = m_unk0xf4;
	p_y = p_y >> shift;
	int x = p_x >> shift;
	int level = m_numLevels - 1;
	unsigned int state;
	if (level >= 0) {
		sOcclusionCell** grid = &m_grid[level];
		int diff = m_log2Width - level;
		do {
			state = ((sOcclusionCell*) ((char*) *grid + (((p_y >> level) << diff) + (x >> level)) * 0x20))->m_state;
			if (state != 8) {
				goto found;
			}
			level--;
			grid--;
			diff++;
		} while (level >= 0);
	}
	level = 0;
found:
	if (state == 4) {
		return 4;
	}
	unsigned int value;
	if (m_unk0xb0 == m_unk0xb4) {
		int count = m_visibleCount;
		if (count < 1) {
			return state;
		}
		value = 0;
		unsigned int accumulated = 0;
		int i = 0;
		if (0 < count) {
			int** list = m_visibleList;
			while (1) {
				int* row = (int*) (*list + level * 2);
				int index = ((p_y >> level) << *(unsigned char*) ((char*) *list + 5 + level * 8)) + (x >> level);
				unsigned char bits = *(unsigned char*) ((index >> 2) + row[0]) >> ((index & 3) << 1);
				int l = level;
				while ((bits & 3) == 3) {
					l--;
					index = ((p_y >> l) << *(unsigned char*) ((char*) row - 3)) + (x >> l);
					bits = *(unsigned char*) ((index >> 2) + row[-2]) >> ((index & 3) << 1);
					row -= 2;
				}
				if ((bits & 3) == 0) {
					return state;
				}
				value = accumulated | (bits & 3);
				i++;
				list++;
				if (count <= i) {
					break;
				}
				accumulated = value;
			}
			if (value == 3) {
				return state | 1;
			}
		}
	}
	else {
		int* row = (int*) ((char*) m_unk0xb0 + level * 8);
		int index = ((p_y >> level) << *((unsigned char*) row + 5)) + (x >> level);
		unsigned char bits = *(unsigned char*) ((index >> 2) + row[0]) >> ((index & 3) << 1);
		while ((value = bits & 3) == 3) {
			level--;
			index = ((p_y >> level) << *((unsigned char*) row - 3)) + (x >> level);
			bits = *(unsigned char*) ((index >> 2) + row[-2]) >> ((index & 3) << 1);
			row -= 2;
		}
	}
	return value | state;
}

// Tests a box against the five planes. Returns 4 if it is outside, 0 if completely inside, 8 if
// it needs the next level (8 = intersects).
// FUNCTION: LEGORACERS2 0x4d4520
int cUnk0x67bafc::FUN_004d4520(float* p_box)
{
	sVec3* normal;
	for (normal = m_frustum.m_normals; normal < m_frustum.m_normalsEnd; normal++) {
		sVec3* point = normal + 6;
		if (((p_box[0] - point->m_x) * normal->m_x + (p_box[1] - point->m_y) * normal->m_y) +
				(p_box[2] - point->m_z) * normal->m_z <= -p_box[3]) {
			return 4;
		}
	}

	static sOcclusionCorners s_corners;
	static float* s_cursor;
	static int s_mask;
	g_unk0x67bae8 = 0;
	g_unk0x67b850 = -1;
	((sOcclusionCell*) p_box)->FUN_004d5cd0((float*) s_corners.m_corner);
	s_cursor = (float*) s_corners.m_corner;
	float* corner = (float*) s_corners.m_corner;
	while (corner <= (float*) &s_corners.m_corner[7]) {
		int i = 0;
		if (0 < m_frustum.m_count) {
			sVec3* n = m_frustum.m_normals;
			sVec3* point = m_frustum.m_points;
			do {
				float dot = ((corner[0] - point->m_x) * n->m_x + (corner[1] - point->m_y) * n->m_y) +
							(corner[2] - point->m_z) * n->m_z;
				if ((*(unsigned int*) &dot & 0x80000000) != 0) {
					s_mask = 1 << i;
					goto next;
				}
				i++;
				n++;
				point++;
			} while (i < m_frustum.m_count);
		}
		s_mask = 0;
	next:
		corner += 3;
		g_unk0x67bae8 = g_unk0x67bae8 | s_mask;
		g_unk0x67b850 = g_unk0x67b850 & s_mask;
		s_cursor = corner;
	}
	if (g_unk0x67bae8 == 0) {
		return 0;
	}
	return (-(g_unk0x67b850 != 0) & 0xfffffffc) + 8;
}

// Sets up the camera frustum in terrain space and classifies the boxes of the top level (and
// below, where they straddle a plane).
// FUNCTION: LEGORACERS2 0x4d46a0
int cUnk0x67bafc::FUN_004d46a0(cCamera* p_camera)
{
	int level = m_numLevels - 1;
	int below = m_numLevels - 2;
	int width = m_width >> level;
	int height = m_height >> level;
	float px = p_camera->m_pos.m_x;
	float py = p_camera->m_pos.m_y;
	float pz = p_camera->m_pos.m_z;
	sOcclusionCell* cell = (sOcclusionCell*) ((char*) m_grid[level] + ((0 << (m_log2Width - level)) * 0x20));
	sMatrix33 camera;
	camera.FUN_004a4d30(&p_camera->m_rot);
	sVec3 pos;
	pos.m_x = px - m_origin.m_x;
	pos.m_y = py - m_origin.m_y;
	pos.m_z = pz - m_origin.m_z;
	pos.FUN_004a4e00(m_matrix);
	sMatrix33 product;
	product.FUN_004a4ea0(camera, m_matrix);

	int i = 0;
	m_frustum.m_count = 5;
	m_frustum.m_normalsEnd = &m_frustum.m_normals[5];
	sVec3* normals = (sVec3*) &p_camera->m_unk0x1d8[0];
	if (0 < m_frustum.m_count) {
		while (1) {
			sVec3 normal = normals[i];
			sVec3 point = normals[i + 6];
			normal.FUN_004a4e00(product);
			point.FUN_004a4e00(product);
			point.m_x = point.m_x + pos.m_x;
			point.m_y = point.m_y + pos.m_y;
			point.m_z = point.m_z + pos.m_z;
			m_frustum.m_normals[i] = normal;
			m_frustum.m_points[i] = point;
			i++;
			if (m_frustum.m_count <= i) {
				break;
			}
		}
	}

	int y;
	for (y = 0; y < height; y++) {
		int x;
		for (x = 0; x < width; x++) {
			int state = FUN_004d4520((float*) cell);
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
void cUnk0x67bafc::FUN_004d48e0(int p_level, int p_x, int p_y)
{
	p_x = p_x * 2;
	int y = p_y * 2;
	sOcclusionCell* cell = (sOcclusionCell*) ((char*) m_grid[p_level] + (((y << (m_log2Width - p_level)) + p_x) * 0x20));
	int next = p_level - 1;
	if (next < 0) {
		cell[0].m_state = FUN_004d4520((float*) &cell[0]);
		cell[1].m_state = FUN_004d4520((float*) &cell[1]);
		cell += m_width >> p_level;
		cell[0].m_state = FUN_004d4520((float*) &cell[0]);
		cell[1].m_state = FUN_004d4520((float*) &cell[1]);
		return;
	}
	int y1 = y + 1;
	int x1 = p_x + 1;
	int state = FUN_004d4520((float*) &cell[0]);
	cell[0].m_state = state;
	if (state == 8) {
		FUN_004d48e0(next, p_x, y);
	}
	state = FUN_004d4520((float*) &cell[1]);
	cell[1].m_state = state;
	if (state == 8) {
		FUN_004d48e0(next, x1, y);
	}
	cell += m_width >> p_level;
	state = FUN_004d4520((float*) &cell[0]);
	cell[0].m_state = state;
	if (state == 8) {
		FUN_004d48e0(next, p_x, y1);
	}
	state = FUN_004d4520((float*) &cell[1]);
	cell[1].m_state = state;
	if (state == 8) {
		FUN_004d48e0(next, x1, y1);
	}
}

// Generates the visibility data: for every viewer cell, the 2-bit visibility of every cell, then
// the upper levels from the lower ones. Reports progress through the application.
// FUNCTION: LEGORACERS2 0x4d4a50
void cUnk0x67bafc::FUN_004d4a50(cTerrain2* p_terrain)
{
	cApp* app = FUN_0049a760();
	APP_PRINT(app)(app, "Generating occlusion information, please wait ...");
	float start = (float) (int) FUN_004b2960()->VTable0x08();

	m_vbB = FUN_inline_NewVertexBuffer(1, 0x1000);
	m_vbA = FUN_inline_NewVertexBuffer(1, 0x121);

	int total = m_width * m_height;
	int done = 0;
	int y;
	for (y = 0; y < m_height; y++) {
		int x;
		for (x = 0; x < m_width; x++) {
			int b;
			for (b = 0; b < m_height; b++) {
				int a;
				for (a = 0; a < m_width; a++) {
					FUN_004d4f40(p_terrain, a, b, x, y);
				}
			}

			float progress = (float) done / total;
			float minutes = ((float) (int) FUN_004b2960()->VTable0x08() - start) * 1.6666667e-05f;
			if (minutes > 5.0f && progress > 0.0f) {
				minutes = (1.0f / progress) * minutes;
				cApp* printer = FUN_0049a760();
				APP_PRINT(printer)(printer, "Generating occlusion information, %0.1f%% complete, %0.0f minutes left",
					progress * 100.0f, minutes - minutes * progress);
			}
			else {
				cApp* printer = FUN_0049a760();
				APP_PRINT(printer)(printer, "Generating occlusion information, %0.1f%% complete", progress * 100.0f);
			}
			done++;
		}
	}

	// Upper levels: a cell is hidden / visible only when all four cells below agree (3 otherwise).
	int row;
	for (row = 0; row < m_numRows; row++) {
		int level;
		for (level = 1; level < m_numLevels; level++) {
			int cy = 0;
			int* entry = (int*) ((char*) m_rowsBase + (m_numLevels * row + level) * 8);
			if (0 < (m_height >> level)) {
				do {
					int cx = 0;
					if (0 < (m_width >> level)) {
						do {
							int same = 1;
							int index = ((cy * 2) << *((unsigned char*) entry - 3)) + cx * 2;
							unsigned char value = *(unsigned char*) ((index >> 2) + entry[-2]) >> ((index & 3) << 1) & 3;
							int sy = cy * 2;
							int rows = 2;
							do {
								int cols = 2;
								index = (sy << *((unsigned char*) entry - 3)) + cx * 2;
								do {
									if ((*(unsigned char*) ((index >> 2) + entry[-2]) >> ((index & 3) << 1) & 3) != value) {
										same = 0;
									}
									index++;
									cols--;
								} while (cols != 0);
								sy++;
								rows--;
							} while (rows != 0);
							if (!same) {
								value = 3;
							}
							unsigned int target = (cy << *((unsigned char*) entry + 5)) + cx;
							unsigned char* byte = (unsigned char*) ((target >> 2) + entry[0]);
							int shift = (target & 3) << 1;
							cx++;
							*byte = ~(3 << shift) & *byte | value << shift;
						} while (cx < (m_width >> level));
					}
					cy++;
				} while (cy < (m_height >> level));
			}
		}
	}

	FUN_inline_DeleteVertexBuffer(m_vbA);
	FUN_inline_DeleteVertexBuffer(m_vbB);
}

// Hit test of one of the quads against a point; see FUN_004d5310.
// FUNCTION: LEGORACERS2 0x4d4ec0
int __cdecl FUN_004d4ec0(int p_x, int p_y)
{
	sTerrainTile* tile = g_unk0x67b858->FUN_004ca850(p_x, p_y);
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
void cUnk0x67bafc::FUN_004d4f40(cTerrain2* p_terrain, int p_x1, int p_y1, int p_x2, int p_y2)
{
	sOcclusionRow* row = (sOcclusionRow*) ((char*) m_rowsBase + (m_width * p_y2 + p_x2) * m_numLevels * 8);
	unsigned char* byte;
	unsigned char keep;
	unsigned char value;
	int shift;
	if (p_x2 == p_x1 && p_y2 == p_y1) {
		unsigned int index = (p_y1 << (row->m_log2Width & 0x1f)) + p_x1;
		shift = (index & 3) << 1;
		byte = row->m_cells + (index >> 2);
		keep = ~(3 << shift) & *byte;
		value = 0;
	}
	else {
		g_unk0x67b858 = p_terrain;
		int result = FUN_004d5310(p_terrain, p_x1, p_y1, p_x2, p_y2);
		if (result != 0) {
			g_unk0x67ba6c = 0;
			unsigned int a = 0;
			do {
				unsigned int b = 0;
				do {
					int sh = m_unk0xf4;
					float startX = (float) (int) ((p_x2 + (a & 1)) << (sh & 0x1f));
					float startZ = (float) (int) (((b & 1) + p_y2) << (sh & 0x1f));
					float dirX = (float) (((((int) a >> 1) + p_x1) << (sh & 0x1f))) - startX;
					float dirZ = (float) (((((int) b >> 1) + p_y1) << (sh & 0x1f))) - startZ;
					FUN_004f88f0(startX, startZ, dirX, dirZ, TERRAIN_INT(p_terrain, 0x1bc), TERRAIN_INT(p_terrain, 0x1c0),
						FUN_004d4ec0);
					b++;
				} while ((int) b < 4);
				a++;
			} while ((int) a < 4);

			int groups = 0;
			if (0 < g_unk0x67ba6c) {
				int i = 0;
				sOcclusionGrid* grid = &g_unk0x67b868[0];
				int count = g_unk0x67ba6c;
				do {
					int j = 0;
					if (&g_unk0x67b868[0] < grid) {
						sOcclusionGrid* other = &g_unk0x67b868[0];
						do {
							int dx = abs(other->m_x - grid->m_x);
							if (dx < 0) {
								dx = -dx;
							}
							if (dx < 2) {
								int dy = other->m_y - grid->m_y;
								if (dy < 0) {
									dy = -dy;
								}
								if (dy < 2) {
									break;
								}
							}
							j++;
							other++;
						} while (j < i);
						count = g_unk0x67ba6c;
					}
					if (j == i) {
						grid->m_group = 1;
						groups++;
					}
					i++;
					grid++;
				} while (i < count);

				if (0 < groups) {
					i = 0;
					sOcclusionCell* cell = &m_grid[0][(p_y2 << m_log2Width) + p_x2];
					sOcclusionGrid* g = &g_unk0x67b868[0];
					do {
						int sh = m_unk0xf4;
						int gx = g->m_x >> (sh & 0x1f);
						int gy = g->m_y >> (sh & 0x1f);
						float boxB[24];
						float boxG[24];
						cell->FUN_004d5da0(boxB, m_unk0xc8);
						m_grid[0][(gy << m_log2Width) + gx].FUN_004d5da0(boxG, 0.0f);
						int outer = 4;
						float* from = &boxB[12];
						do {
							int inner = 4;
							float* to = &boxG[12];
							do {
								float t = 1.0f;
								sVec3 out1;
								sVec3 out2;
								if (((sUnk0x4faef0Owner*) p_terrain)->FUN_004d6160(from, to, &t, &out1.m_x, &out2.m_x) == 0) {
									goto done;
								}
								inner++;
								to += 3;
							} while (inner < 8);
							outer++;
							from += 3;
						} while (outer < 8);
					done:
						if (outer != 8) {
							int visible = FUN_004d5310(p_terrain, p_x1, p_y1, gx, gy);
							if (visible == 0) {
								result = 0;
								break;
							}
							if (visible == 1) {
								result = 1;
							}
						}
						i++;
						g++;
					} while (i < g_unk0x67ba6c);
				}
			}
		}
		unsigned int index = (p_y1 << (row->m_log2Width & 0x1f)) + p_x1;
		shift = (index & 3) << 1;
		byte = row->m_cells + (index >> 2);
		keep = ~(3 << shift) & *byte;
		value = (unsigned char) result & 3;
	}
	*byte = keep | value << shift;
}

// FUNCTION: LEGORACERS2 0x4d5310
int cUnk0x67bafc::FUN_004d5310(cTerrain2* p_terrain, int p_x1, int p_y1, int p_x2, int p_y2)
{
	float boxB[24];
	float boxA[24];
	m_grid[0][(p_y2 << m_log2Width) + p_x2].FUN_004d5da0(boxB, m_unk0xc8);
	sOcclusionCell* cellA = &m_grid[0][(p_y1 << m_log2Width) + p_x1];
	cellA->FUN_004d5da0(boxA, m_unk0xcc);

	int outer = 4;
	float* from = &boxB[12];
	int inner;
	sVec3 out1;
	sVec3 out2;
	float t;
	do {
		inner = 4;
		float* to = &boxA[12];
		do {
			t = 1.0f;
			if (((sUnk0x4faef0Owner*) p_terrain)->FUN_004d6160(from, to, &t, &out1.m_x, &out2.m_x) == 0) {
				goto clear;
			}
			inner++;
			to += 3;
		} while (inner < 8);
		from += 3;
		outer++;
	} while (outer < 8);
clear:
	if (outer == 8) {
		return 2;
	}

	cellA->FUN_004d5da0(boxA, 0.001f);
	outer = 4;
	from = &boxB[12];
	do {
		inner = 4;
		float* to = &boxA[12];
		do {
			t = 1.0f;
			if (((sUnk0x4faef0Owner*) p_terrain)->FUN_004d6160(from, to, &t, &out1.m_x, &out2.m_x) == 0) {
				int count;
				FUN_004d54f0(p_terrain, p_x1, p_y1, &count);
				int quad = 0;
				if (count < 1) {
					return 1;
				}
				do {
					int k = 0;
					float* corner = boxB;
					do {
						if (FUN_004d5720(quad, corner) == 0) {
							return 0;
						}
						k++;
						corner += 3;
					} while (k < 8);
					quad++;
				} while (quad < count);
				return 1;
			}
			inner++;
			to += 3;
		} while (inner < 8);
		from += 3;
		outer++;
	} while (outer < 8);
	return 1;
}

// Fills the quads vertex buffer (m_vbB) with the terrain quads of the grid at (p_x, p_y).
// FUNCTION: LEGORACERS2 0x4d54f0
void cUnk0x67bafc::FUN_004d54f0(cTerrain2* p_terrain, int p_x, int p_y, int* p_count)
{
	int shift = m_unk0xf4;
	*p_count = 0;
	m_vbB->m_cursor = m_vbB->m_data;
	int n = m_tilesPerCell;
	int a = 0;
	if (0 < n) {
		do {
			int b = 0;
			if (0 < n) {
				int baseY = a + (p_y << (shift & 0x1f));
				do {
					int width;
					int height;
					p_terrain->FUN_004ca880(m_vbA, 0, b + (p_x << (shift & 0x1f)), baseY, &width, &height);
					int r = 0;
					if (0 < height - 1) {
						do {
							int step = 0;
							if (0 < width - 1) {
								do {
									cSourceVertexBuffer* source = m_vbA;
									float* from = (float*) ((r * width + step) * source->m_stride + source->m_data + source->m_posOffset);
									float* to = (float*) (m_vbB->m_cursor + m_vbB->m_posOffset);
									to[0] = from[0];
									to[1] = from[1];
									to[2] = from[2];
									m_vbB->m_cursor += m_vbB->m_stride;
									source = m_vbA;
									from = (float*) ((step + 1 + r * width) * source->m_stride + source->m_data + source->m_posOffset);
									to = (float*) (m_vbB->m_cursor + m_vbB->m_posOffset);
									to[0] = from[0];
									to[1] = from[1];
									to[2] = from[2];
									m_vbB->m_cursor += m_vbB->m_stride;
									source = m_vbA;
									from = (float*) (((r + 1) * width + step) * source->m_stride + source->m_data + source->m_posOffset);
									to = (float*) (m_vbB->m_cursor + m_vbB->m_posOffset);
									to[0] = from[0];
									to[1] = from[1];
									to[2] = from[2];
									m_vbB->m_cursor += m_vbB->m_stride;
									source = m_vbA;
									from = (float*) ((step + 1 + (r + 1) * width) * source->m_stride + source->m_data + source->m_posOffset);
									to = (float*) (m_vbB->m_cursor + m_vbB->m_posOffset);
									to[0] = from[0];
									to[1] = from[1];
									to[2] = from[2];
									m_vbB->m_cursor += m_vbB->m_stride;
									step++;
									(*p_count)++;
								} while (step < width - 1);
							}
							r++;
						} while (r < height - 1);
					}
					b++;
				} while (b < m_tilesPerCell);
			}
			n = m_tilesPerCell;
			a++;
		} while (a < n);
	}
}

// Tests p_point against the four edges of a quad of m_vbB and the quad's plane (inside = 1).
// FUNCTION: LEGORACERS2 0x4d5720
int cUnk0x67bafc::FUN_004d5720(int p_quad, float* p_point)
{
	cSourceVertexBuffer* vb = m_vbB;
	int base = p_quad * 4;
	float* v0 = (float*) (vb->m_stride * base + vb->m_data + vb->m_posOffset);
	float* v1 = (float*) (vb->m_stride * (base + 1) + vb->m_data + vb->m_posOffset);
	float* v2 = (float*) (vb->m_stride * (base + 2) + vb->m_data + vb->m_posOffset);
	float* v3 = (float*) (vb->m_stride * (base + 3) + vb->m_data + vb->m_posOffset);

	{
		sVec3 origin;
		origin.m_x = v0[0];
		origin.m_y = v0[1];
		origin.m_z = v0[2];
		sVec3 a;
		a.m_x = v1[0] - origin.m_x;
		a.m_y = v1[1] - origin.m_y;
		a.m_z = v1[2] - origin.m_z;
		sVec3 b;
		b.m_x = v2[0] - origin.m_x;
		b.m_y = v2[1] - origin.m_y;
		b.m_z = v2[2] - origin.m_z;
		sVec3 d;
		d.m_x = p_point[0] - origin.m_x;
		d.m_y = p_point[1] - origin.m_y;
		d.m_z = p_point[2] - origin.m_z;
		sVec3 n;
		n.m_z = a.m_y * b.m_x - b.m_y * a.m_x;
		n.m_x = a.m_z * b.m_y - a.m_y * b.m_z;
		n.m_y = b.m_z * a.m_x - a.m_z * b.m_x;
		if (0.0f <= n.m_z * d.m_z + n.m_y * d.m_y + n.m_x * d.m_x) {
			return 0;
		}
	}
	{
		sVec3 origin;
		origin.m_x = v1[0];
		origin.m_y = v1[1];
		origin.m_z = v1[2];
		sVec3 a;
		a.m_x = v3[0] - origin.m_x;
		a.m_y = v3[1] - origin.m_y;
		a.m_z = v3[2] - origin.m_z;
		sVec3 b;
		b.m_x = v0[0] - origin.m_x;
		b.m_y = v0[1] - origin.m_y;
		b.m_z = v0[2] - origin.m_z;
		sVec3 d;
		d.m_x = p_point[0] - origin.m_x;
		d.m_y = p_point[1] - origin.m_y;
		d.m_z = p_point[2] - origin.m_z;
		sVec3 n;
		n.m_z = a.m_y * b.m_x - b.m_y * a.m_x;
		n.m_x = a.m_z * b.m_y - a.m_y * b.m_z;
		n.m_y = b.m_z * a.m_x - a.m_z * b.m_x;
		if (0.0f <= n.m_z * d.m_z + n.m_y * d.m_y + n.m_x * d.m_x) {
			return 0;
		}
	}

	sVec3 origin;
	origin.m_x = v3[0];
	origin.m_y = v3[1];
	origin.m_z = v3[2];
	sVec3 a;
	a.m_x = v2[0] - origin.m_x;
	a.m_y = v2[1] - origin.m_y;
	a.m_z = v2[2] - origin.m_z;
	sVec3 b;
	b.m_x = v1[0] - origin.m_x;
	b.m_y = v1[1] - origin.m_y;
	b.m_z = v1[2] - origin.m_z;
	sVec3 d;
	d.m_x = p_point[0] - origin.m_x;
	d.m_y = p_point[1] - origin.m_y;
	d.m_z = p_point[2] - origin.m_z;
	sVec3 n;
	n.m_z = a.m_y * b.m_x - b.m_y * a.m_x;
	n.m_x = a.m_z * b.m_y - a.m_y * b.m_z;
	n.m_y = b.m_z * a.m_x - a.m_z * b.m_x;
	if (0.0f <= n.FUN_00431ef0(d)) {
		return 0;
	}

	sVec3 c;
	c.m_x = v2[0];
	c.m_y = v2[1];
	c.m_z = v2[2];
	sVec3Sub e;
	e.m_x = v0[0];
	e.m_y = v0[1];
	e.m_z = v0[2];
	sVec3Sub f;
	f.m_x = v3[0];
	f.m_y = v3[1];
	f.m_z = v3[2];
	e.FUN_0043d230(c);
	f.FUN_0043d230(c);
	sVec3Sub g;
	g.m_x = p_point[0];
	g.m_z = p_point[2];
	g.m_y = p_point[1];
	g.FUN_0043d230(c);
	sVec3Cross cross;
	cross.FUN_004d5be0(&f, &e);
	if (0.0f <= cross.FUN_00431ef0(g)) {
		return 0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d5be0
sVec3Cross* sVec3Cross::FUN_004d5be0(const sVec3* p_a, const sVec3* p_b)
{
	float x = p_b->m_z * p_a->m_y - p_b->m_y * p_a->m_z;
	float bx = p_b->m_x;
	float y = bx * p_a->m_z - p_a->m_x * p_b->m_z;
	m_z = p_a->m_x * p_b->m_y - p_b->m_x * p_a->m_y;
	m_y = y;
	m_x = x;
	return this;
}

// The 8 corners of the cell (p_x, p_y)'s box, rotated into the world.
// FUNCTION: LEGORACERS2 0x4d5c30
int cUnk0x67bafc::FUN_004d5c30(int p_x, int p_y, float* p_out)
{
	int shift = m_unk0xf4;
	m_grid[0][((p_y >> shift) << m_log2Width) + (p_x >> shift)].FUN_004d5da0(p_out, m_unk0xcc);
	int i;
	for (i = 0; i < 8; i++) {
		sMatrix33 matrix;
		matrix.FUN_004a4d30(&m_rot);
		((sVec3*) (p_out + i * 3))->FUN_004a4e00(matrix);
		p_out[i * 3] = p_out[i * 3] + m_origin.m_x;
		p_out[i * 3 + 1] = p_out[i * 3 + 1] + m_origin.m_y;
		p_out[i * 3 + 2] = p_out[i * 3 + 2] + m_origin.m_z;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d5cd0
void sOcclusionCell::FUN_004d5cd0(float* p_out)
{
	float minX = m_centre.m_x - m_half.m_x;
	float minY = m_centre.m_y - m_half.m_y;
	float minZ = m_centre.m_z - m_half.m_z;
	float maxX = m_half.m_x + m_centre.m_x;
	float maxY = m_centre.m_y + m_half.m_y;
	float maxZ = m_centre.m_z + m_half.m_z;
	p_out[6] = minX;
	p_out[7] = minY;
	p_out[8] = minZ;
	p_out[0x12] = minX;
	p_out[0xf] = maxX;
	p_out[0xc] = minX;
	p_out[0x10] = maxY;
	p_out[0] = minX;
	p_out[0x11] = maxZ;
	p_out[0x15] = maxX;
	p_out[9] = maxX;
	p_out[3] = maxX;
	p_out[0x13] = maxY;
	p_out[0x16] = maxY;
	p_out[0xd] = maxY;
	p_out[10] = minY;
	p_out[4] = minY;
	p_out[1] = minY;
	p_out[0x14] = minZ;
	p_out[0x17] = minZ;
	p_out[0xb] = minZ;
	p_out[0xe] = maxZ;
	p_out[5] = maxZ;
	p_out[2] = maxZ;
}

// FUNCTION: LEGORACERS2 0x4d5da0
void sOcclusionCell::FUN_004d5da0(float* p_out, float p_extraHeight)
{
	float minX = m_centre.m_x - m_half.m_x;
	float minY = m_centre.m_y - m_half.m_y;
	float minZ = m_centre.m_z - m_half.m_z;
	float maxX = m_half.m_x + m_centre.m_x;
	float centreY = m_centre.m_y;
	float halfY = m_half.m_y;
	float maxZ = m_centre.m_z + m_half.m_z;
	p_out[0x15] = maxX;
	p_out[9] = maxX;
	p_out[0xf] = maxX;
	p_out[3] = maxX;
	p_out[0x12] = minX;
	p_out[10] = minY;
	p_out[0xc] = minX;
	p_out[6] = minX;
	p_out[0] = minX;
	p_extraHeight = centreY + halfY + p_extraHeight;
	p_out[4] = minY;
	p_out[7] = minY;
	p_out[1] = minY;
	p_out[0x17] = minZ;
	p_out[0x16] = p_extraHeight;
	p_out[0x13] = p_extraHeight;
	p_out[0x10] = p_extraHeight;
	p_out[0xd] = p_extraHeight;
	p_out[0xb] = minZ;
	p_out[0x14] = minZ;
	p_out[8] = minZ;
	p_out[0x11] = maxZ;
	p_out[0xe] = maxZ;
	p_out[5] = maxZ;
	p_out[2] = maxZ;
}

// Saves the map: version 3, the size, the visibility data and the boxes of every level.
// FUNCTION: LEGORACERS2 0x4d5e50
void cUnk0x67bafc::FUN_004d5e50(const char* p_file)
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
int cUnk0x67bafc::FUN_004d5f30(const char* p_file)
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
	if (FUN_004f8470(p_start, p_dir, p_quad, p_quad + 3, p_quad + 6, p_t, p_out2, p_out1)) {
		return 1;
	}
	return FUN_004f8470(p_start, p_dir, p_quad + 6, p_quad + 3, p_quad + 9, p_t, p_out2, p_out1) != 0;
}

// Grid callback of FUN_004d6160: tests the segment against the cell's terrain quad.
// FUNCTION: LEGORACERS2 0x4d60e0
int __cdecl FUN_004d60e0(int p_x, int p_y)
{
	float quad[12];
	if (g_unk0x67b858->FUN_004c3f40(p_x, p_y, quad)) {
		if (FUN_004d6050(quad, g_unk0x67bae0, &g_unk0x67baf0.m_x, g_unk0x67b864, g_unk0x67b84c, g_unk0x67b848)) {
			g_unk0x67ba68 = 1;
			((sVec3*) g_unk0x67b848)->FUN_004a4c80();
			return 0;
		}
	}
	return 1;
}

// Casts the segment p_a .. p_end through the terrain grid. Returns 1 if it hits a quad (hit
// point in p_out1, the normalised direction in p_out2).
// FUNCTION: LEGORACERS2 0x4d6160
int sUnk0x4faef0Owner::FUN_004d6160(float* p_a, float* p_end, float* p_t, float* p_out1, float* p_out2)
{
	g_unk0x67ba68 = 0;
	g_unk0x67bae0 = p_a;
	g_unk0x67baf0.m_x = p_end[0];
	g_unk0x67baf0.m_y = p_end[1];
	g_unk0x67baf0.m_z = p_end[2];
	g_unk0x67baf0.m_x = g_unk0x67baf0.m_x - p_a[0];
	g_unk0x67baf0.m_y = g_unk0x67baf0.m_y - p_a[1];
	g_unk0x67baf0.m_z = g_unk0x67baf0.m_z - p_a[2];
	g_unk0x67b864 = p_t;
	g_unk0x67b848 = p_out2;
	g_unk0x67b84c = p_out1;
	g_unk0x67b858 = (cTerrain2*) this;
	if (g_unk0x67baf0.m_x * g_unk0x67baf0.m_x + g_unk0x67baf0.m_z * g_unk0x67baf0.m_z +
			g_unk0x67baf0.m_y * g_unk0x67baf0.m_y < 0.00001f) {
		return 0;
	}
	float scaleX = 1.0f / TERRAIN_FLOAT(this, 0x138);
	float scaleZ = 1.0f / TERRAIN_FLOAT(this, 0x140);
	float az = p_a[2];
	FUN_004f88f0(p_a[0] * scaleX + TERRAIN_FLOAT(this, 0x164), az * scaleZ + TERRAIN_FLOAT(this, 0x168),
		g_unk0x67baf0.m_x * scaleX, g_unk0x67baf0.m_z * scaleZ, TERRAIN_INT(this, 0x15c), TERRAIN_INT(this, 0x160),
		FUN_004d60e0);
	return g_unk0x67ba68;
}
