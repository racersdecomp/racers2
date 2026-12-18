#include "speedconv.h"
#include "occlusion.h"

#include "app.h"
#include "checkpoint.h"
#include "camera.h"
#include "file.h"
#include "gridtrace.h"
#include "hullmodel.h"
#include "memmanager.h"
#include "asmmem.h"
#include "model.h"
#include "terrain2.h"
#include "timer.h"
#include "vec2.h"
#include "d3dbuffer.h"

// Static initialisers: 0x4d2c90/0x4d2ca0 (2 pi, from maths.h). 0x4d60c0/0x4d60d0 is a thunk to an
// empty static initialiser (not reproduced). The unit ends with the next unit's 2 pi pair
// (0x4d6290/0x4d62a0).

// GLOBAL: LEGORACERS2 0x67bafc
cOcclusionDeterminer* cOcclusionDeterminer::pOcclusionDeter;

// State shared between the member functions and the grid callbacks.
// GLOBAL: LEGORACERS2 0x67b854
cOcclusionDeterminer* gpOccluder;
// GLOBAL: LEGORACERS2 0x67b858
cTerrain2* gpTerrain;
// GLOBAL: LEGORACERS2 0x67b85c
int gExitCluster;
// GLOBAL: LEGORACERS2 0x67ba6c
int gNumInvisibleGrids;
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x67ba68
int gRayOccluded;
// GLOBAL: LEGORACERS2 0x67ba70
float gMaxGridHeight;
// GLOBAL: LEGORACERS2 0x67bae0
const Vector* pRayStart;
// GLOBAL: LEGORACERS2 0x67b864
float* pOcclusionDistance;
// GLOBAL: LEGORACERS2 0x67b84c
Vector* pOcclusionPosition;
// GLOBAL: LEGORACERS2 0x67b848
Vector* pOcclusionNormal;
// GLOBAL: LEGORACERS2 0x67b868
sOcclusionGrid gInvisibleGrids[0x20];

// 8 corners of a box, the function-local static of CompareGridToFrustum (its empty destructor is
// registered with atexit: 0x4d4690). The corners are the plain sVec3 (vec3.h, via terrain2.h): the element type
// must have no constructor. SetupCorners takes Vector* (PS2
// cOcclusionGridInfo::SetupCorners(Vector*)), so the array is passed as a Vector view. UNSURE-TYPE
struct sOcclusionCorners {
	~sOcclusionCorners() {}

	sVec3 m_corner[8]; // x, y, z
};

// Triangle test in gridtrace.cpp (0x4f8470; PS2 RayTriangleIntersect, Raytracing.cpp).
int __cdecl RayTriangleIntersect(const Vector& p_start, const Vector& p_dir, const Vector& p_v0, const Vector& p_v1,
	const Vector& p_v2, float& p_t, Vector& p_normal, Vector& p_hit);

// Source vertex buffer constructor in another unit (0x4b5f10) and its use here.
// The constructor (0x4b5f10) is in stubs_u2.cpp.

// Bytes of 2-bit values for one level of the tree (the log2 of the level's width is computed and not used).
inline int LevelBytes(int p_width, int p_height, char p_level)
{
	int width = p_width >> p_level;
	Power2Shift(width);
	return (((p_height >> p_level) * width) + 3) >> 2;
}

// FUNCTION: LEGORACERS2 0x4d2cb0
cOcclusionDeterminer::cOcclusionDeterminer(char* p_file, cTerrain2& p_terrain, int p_maxSize, int p_generate)
{
	m_pMesh = 0;
	m_pVbA = 0;
	m_pVbB = 0;
	if (cApplication::GetApp()->IsEditor() == 0) {
		cOcclusionDeterminer::pOcclusionDeter = this;
	}
	m_TargetExtraHeight = 10.0f;
	m_pTerrain = &p_terrain;
	m_Hidden = 0;
	m_ViewerExtraHeight = 5.0f;

	// The terrain's position and rotation (slots 5 and 6 of its cAtomPhysics part).
	Vector* pos = p_terrain.pPhysicsObject->GetPos();
	m_Origin = *pos;
	Matrix* rot = p_terrain.pPhysicsObject->GetMatrix();
	m_Rot = *rot;

	m_Width = p_terrain.m_TilesX;
	m_Height = p_terrain.m_TilesY;
	int big = m_Width > m_Height ? m_Width : m_Height;
	if (big > p_maxSize) {
		int excess = big - p_maxSize;
		m_Width -= excess;
		m_Height -= excess;
	}
	m_unk0xec = p_terrain.m_TilesY - 1;
	m_Log2Height = Power2Shift(p_terrain.m_TilesY);
	int tilesX = p_terrain.m_TilesX;
	m_Log2TilesPerCell = Power2Shift(tilesX) - Power2Shift(m_Width);

	m_ppVisibleList = 0;
	m_pInvisible = 0;
	m_InvisibleCount = 0;
	m_VisibleCount = 0;
	int i;
	for (int tile = 0; tile < p_terrain.m_TileCount; tile++) {
		if (p_terrain.m_pTiles[tile].m_Level != 7) {
			m_InvisibleCount++;
		}
	}

	if (m_InvisibleCount > 0) {
		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); m_pInvisible = (sOcclusionGrid*) mm->GetMemory(m_InvisibleCount << 4, "List of invisible terrain grids"); }
		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); m_ppVisibleList = (sOcclusionRow**) mm->GetMemory(m_InvisibleCount << 2, "List of invisible terrain grids"); }

		int y = 0;
		int count = 0;
		for (; y < p_terrain.m_TilesY; y++) {
			int x;
			for (x = 0; x < p_terrain.m_TilesX; x++) {
				if (p_terrain.GetGridInfo(x, y)->m_Level != 7) {
					m_pInvisible[count].m_X = x >> m_Log2TilesPerCell;
					m_pInvisible[count].m_Y = y >> m_Log2TilesPerCell;
					count++;
				}
			}
		}

		// Group the grids that touch each other.
		int group = 0;
		for (i = 0; i < m_InvisibleCount; i++) {
			int j = 0;
			if (i > 0) {
				sOcclusionGrid* other = m_pInvisible;
				int x = other[i].m_X;
				do {
					if (abs(other->m_X - x) < 2 && abs(other->m_Y - m_pInvisible[i].m_Y) < 2) {
						break;
					}
					j++;
					other++;
				} while (j < i);
			}
			m_pInvisible[i].m_Group = j;
			if (i == j) {
				m_pInvisible[i].m_Id = group;
				group++;
			}
		}

		for (i = 0; i < m_InvisibleCount; i++) {
			int j = i;
			while (m_pInvisible[j].m_Group != j) {
				j = m_pInvisible[j].m_Group;
			}
			m_pInvisible[i].m_Id = m_pInvisible[j].m_Id;
		}
	}

	int smaller = m_Width;
	if (m_Width >= m_Height) {
		smaller = m_Height;
	}
	if (smaller >= 2) {
		int tiles = p_terrain.m_TilesX / m_Width;
		m_TilesPerCell = tiles;
		m_CellSizeX = (float) ((p_terrain.m_TileW - 1) * tiles) * p_terrain.m_Scale.m_x;
		m_CellSizeZ = (float) ((p_terrain.m_TileH - 1) * tiles) * p_terrain.m_Scale.m_z;
		m_invSizeX = 1.0f / m_CellSizeX;
		m_invSizeZ = 1.0f / m_CellSizeZ;

		Matrix matrix;
		// UNSURE-REF: the identity test reads m_rot through the reference passed to the matrix assignment.
		const Quaternion& rot = m_Rot;
		matrix = rot;
		m_Matrix.Transpose(matrix);
		int identity;
		float w = rot.R;
		if (w == 1.0f && AbsBits(-rot.V.m_x) <= 0.0001f && AbsBits(-rot.V.m_y) <= 0.0001f &&
			AbsBits(-rot.V.m_z) <= 0.0001f) {
			identity = 1;
		}
		else {
			identity = 0;
		}
		m_Half.m_y = 0.0f;
		m_Rotated = identity == 0;
		m_Half.m_x = (float) m_Width * m_CellSizeX * 0.5f;
		m_Half.m_z = (float) m_Height * m_CellSizeZ * 0.5f;
		if (m_Rotated == 1) {
			m_Offset = m_Half;
		}
		else {
			m_Offset = m_Origin;
			m_Offset -= m_Half;
		}

		m_numLevels = Power2Shift(smaller) + 1;
		m_numRows = m_Height * m_Width + 1;
		m_VisSize = 0;
		for (i = 0; i < m_numLevels; i++) {
			int bytes = LevelBytes(m_Width, m_Height, (char) i);
			m_LevelBytes[i] = bytes;
			m_VisSize += bytes;
		}
		m_VisSize = m_VisSize * m_numRows;

		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); m_pRowsBase = (sOcclusionRow*) mm->GetMemory(m_numLevels * m_numRows * 8, "Occlusion quad trees"); }
		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); m_pVisData = (unsigned char*) mm->GetMemory(m_VisSize, "Occlusion quad tree visibility data"); }
		{
			int visBytes = m_VisSize;
			FILL_MEMORY(m_pVisData, 0, visBytes, vis);
		}

		unsigned char* cells = m_pVisData;
		sOcclusionRow* row = m_pRowsBase;
		for (i = 0; i < m_numRows; i++) {
			int level;
			for (level = 0; level < m_numLevels; level++) {
				int w = m_Width;
				row->m_pCells = cells;
				row->m_Level = (unsigned char) level;
				row->m_Log2Width = (char) Power2Shift(w >> row->m_Level);
				row++;
				cells += m_LevelBytes[level];
			}
		}

		int width = m_Width;
		int height = m_Height;
		m_pDefaultRows = m_pRowsBase + m_Width * m_Height * m_numLevels;
		m_pViewerRows = m_pDefaultRows;
		m_Log2Width = Power2Shift(width);
		for (i = 0; i < m_numLevels; i++) {
			m_Grid[i] = (cOcclusionGridInfo*) cMemorySystem::GetMemorySys()->GetMemory(height * width * 0x20, "Occlusion grid info");
			width = width >> 1;
			height = height >> 1;
		}

		if (p_generate == 0) {
			m_Ready = LoadInformation(p_file);
			if (m_Ready == 0) {
				SetupGridInformation(p_terrain);
				return;
			}
		}
		else {
			SetupGridInformation(p_terrain);
			CreateStaticInformation(p_terrain);
			SaveInformation(p_file);
			m_Ready = 1;
		}

		m_pMesh = new cRenderGroup;
		m_pMesh->m_pVertexBuffer = gpRenderer->CreateVertexBuffer(1, 0x10, 0, 1);
		m_pMesh->pPrimitiveBuffer = gpRenderer->CreatePrimitiveBuffer(tTriangleListPrimitive, 0x60);
	}
}

// FUNCTION: LEGORACERS2 0x4d34d0
cOcclusionDeterminer::~cOcclusionDeterminer()
{
	if (m_pMesh) {
		delete m_pMesh;
		m_pMesh = 0;
	}
	int i;
	for (i = m_numLevels - 1; i >= 0; i--) {
		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); mm->FreeMemory(m_Grid[i]); }
	}
	{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); mm->FreeMemory(m_pVisData); }
	{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); mm->FreeMemory(m_pRowsBase); }
	if (m_ppVisibleList) {
		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); mm->FreeMemory(m_ppVisibleList); }
	}
	if (m_pInvisible) {
		{ cMemorySystem* mm = cMemorySystem::GetMemorySys(); mm->FreeMemory(m_pInvisible); }
	}
	cOcclusionDeterminer::pOcclusionDeter = 0;
}

// Builds the boxes: the bounds of every terrain tile, then each level from the one below.
// FUNCTION: LEGORACERS2 0x4d3590
void cOcclusionDeterminer::SetupGridInformation(cTerrain2& p_terrain)
{
	cOcclusionGridInfo* cell = m_Grid[0];
	int y;
	int x;
	int ty;
	int tx;
	for (y = 0; y < m_Height; y++) {
		for (x = 0; x < m_Width; x++, cell++) {
			cell->m_Centre.m_x = 2.1474836e+09f;
			cell->m_Centre.m_y = 2.1474836e+09f;
			cell->m_Centre.m_z = 2.1474836e+09f;
			cell->m_Half.m_x = -2.1474836e+09f;
			cell->m_Half.m_y = -2.1474836e+09f;
			cell->m_Half.m_z = -2.1474836e+09f;
			for (ty = 0; ty < m_TilesPerCell; ty++) {
				for (tx = 0; tx < m_TilesPerCell; tx++) {
					sTerrainTile* tile = p_terrain.GetGridInfo(m_TilesPerCell * x + tx, m_TilesPerCell * y + ty);
					int c;
					for (c = 0; c < 8; c++) {
						if (cell->m_Centre.m_x > tile->m_Corner[c].m_Pos.m_X) {
							cell->m_Centre.m_x = tile->m_Corner[c].m_Pos.m_X;
						}
						if (cell->m_Centre.m_y > tile->m_Corner[c].m_Pos.m_Y) {
							cell->m_Centre.m_y = tile->m_Corner[c].m_Pos.m_Y;
						}
						if (cell->m_Centre.m_z > tile->m_Corner[c].m_Pos.m_Z) {
							cell->m_Centre.m_z = tile->m_Corner[c].m_Pos.m_Z;
						}
						if (cell->m_Half.m_x < tile->m_Corner[c].m_Pos.m_X) {
							cell->m_Half.m_x = tile->m_Corner[c].m_Pos.m_X;
						}
						if (cell->m_Half.m_y < tile->m_Corner[c].m_Pos.m_Y) {
							cell->m_Half.m_y = tile->m_Corner[c].m_Pos.m_Y;
						}
						if (cell->m_Half.m_z < tile->m_Corner[c].m_Pos.m_Z) {
							cell->m_Half.m_z = tile->m_Corner[c].m_Pos.m_Z;
						}
					}
				}
			}
		}
	}

	int level;
	for (level = 1; level < m_numLevels; level++) {
		cOcclusionGridInfo* dst = m_Grid[level];
		for (y = 0; y < (m_Height >> level); y++) {
			for (x = 0; x < (m_Width >> level); x++, dst++) {
				dst->m_Centre.m_x = 2.1474836e+09f;
				dst->m_Centre.m_y = 2.1474836e+09f;
				dst->m_Centre.m_z = 2.1474836e+09f;
				dst->m_Half.m_x = -2.1474836e+09f;
				dst->m_Half.m_y = -2.1474836e+09f;
				dst->m_Half.m_z = -2.1474836e+09f;
				for (ty = 0; ty < 2; ty++) {
					for (tx = 0; tx < 2; tx++) {
						cOcclusionGridInfo* src =
							GetGridInfo(level - 1, x * 2 + tx, ty + y * 2);
						dst->m_Centre.Min(src->m_Centre);
						dst->m_Half.Max(src->m_Half);
					}
				}
			}
		}
	}

	// The boxes hold min / max so far: turn them into centre / half size / radius.
	for (level = 0; level < m_numLevels; level++) {
		cOcclusionGridInfo* box = m_Grid[level];
		for (y = 0; y < (m_Height >> level); y++) {
			for (x = 0; x < (m_Width >> level); x++, box++) {
				Vector half = box->m_Half;
				half -= box->m_Centre;
				half *= 0.5f;
				Vector centre = box->m_Centre;
				centre += half;
				box->m_Centre = centre;
				box->m_Half = half;
				float r = half.GetLengthSquared();
				r = sqrtf(r);
				box->m_Radius = r;
			}
		}
	}
}

// Works out which boxes are hidden from the camera's position. Returns 1 if the camera is inside
// the map and not hidden.
// FUNCTION: LEGORACERS2 0x4d3a60
int cOcclusionDeterminer::SetViewpoint(cCamera& p_camera)
{
	m_VisibleCount = 0;
	m_pViewerRows = m_pDefaultRows;
	m_Hidden = 0;
	if (m_Ready == 0) {
		CreateViewingFrustumInformation(p_camera);
		return 0;
	}

	Vector pos = p_camera.RenderPos;
	if (m_Rotated == 1) {
		pos -= m_Origin;
		pos *= m_Matrix;
	}
	pos -= m_Offset;
	int cellX = FloatToInt(pos.m_x * m_invSizeX - 0.5f);
	int cellZ = FloatToInt(pos.m_z * m_invSizeZ - 0.5f);

	if (cellX >= 0 && cellZ >= 0 && cellX < m_Width && cellZ < m_Height) {
		cOcclusionGridInfo* cell = &m_Grid[0][(cellZ << m_Log2Width) + cellX];
		if ((m_ViewerExtraHeight + cell->m_Centre.m_y) + cell->m_Half.m_y < pos.m_y) {
			CreateViewingFrustumInformation(p_camera);
			return 0;
		}
		pos.m_x = pos.m_x + m_Offset.m_x;
		pos.m_z = pos.m_z + m_Offset.m_z;
		if (cell->m_Centre.m_y - cell->m_Half.m_y > pos.m_y) {
			m_Hidden = 1;
		}
		else {
			cVertexBuffer* vertices = m_pMesh->m_pVertexBuffer;
			cPrimitiveBuffer* indices = m_pMesh->pPrimitiveBuffer;
			(vertices)->Open(0, 0, 1, 0);
			indices->Open(0, 0, 1);
			Vector ray;
			gpRenderer->GetTerrainGeometry(m_pTerrain, &ray, &p_camera.RenderPos, 1, *m_pMesh, 1);
			if ((unsigned short) m_pMesh->NumFaces > 1) {
				unsigned short* index = indices->m_pVertexIndices;
				for (int i = 0; i < (unsigned short) m_pMesh->NumFaces; i++, index += 3) {
					Vector toEye = pos;
					toEye -= *vertices->GetVector(index[0]);
					Vector edge0 = *vertices->GetVector(index[1]);
					edge0 -= *vertices->GetVector(index[0]);
					Vector edge1 = *vertices->GetVector(index[2]);
					edge1 -= *vertices->GetVector(index[0]);
					Vector n;
					n.Cross(edge0, edge1);
					if (toEye.Dot(n) <= 0.0f) {
						m_Hidden = 1;
						break;
					}
				}
			}
			else {
				m_Hidden = 1;
			}
			indices->Close(0, 1);
			(vertices)->Close(0);
		}

		if (m_Hidden == 0) {
			m_pViewerRows = &m_pRowsBase[(m_Width * cellZ + cellX) * m_numLevels];
		}
		CreateViewingFrustumInformation(p_camera);
		if (m_Hidden == 1) {
			SetupVisibleGridList(pos);
			return 0;
		}
		return 1;
	}
	CreateViewingFrustumInformation(p_camera);
	return 0;
}

// FUNCTION: LEGORACERS2 0x4d3e10
int cOcclusionDeterminer::GetGridCluster(int p_x, int p_y)
{
	int i;
	for (i = 0; i < m_InvisibleCount; i++) {
		if (m_pInvisible[i].m_X == p_x && m_pInvisible[i].m_Y == p_y) {
			return m_pInvisible[i].m_Id;
		}
	}
	return 0;
}

// Grid callback of the line walk in SetupVisibleGridList: finds the highest box top along the line.
// FUNCTION: LEGORACERS2 0x4d3e60
int __cdecl ExitGridCheck(int p_x, int p_y)
{
	int shift = gpOccluder->m_Log2TilesPerCell;
	cTerrain2* terrain = gpOccluder->m_pTerrain;
	sTerrainTile* tile = terrain->GetGridInfo(p_x << shift, p_y << shift);
	if (tile->m_Level == 7) {
		cOcclusionGridInfo* cell = &gpOccluder->m_Grid[0][(p_y << gpOccluder->m_Log2Width) + p_x];
		float top = cell->m_Half.m_y + cell->m_Centre.m_y;
		if (gMaxGridHeight < top) {
			gMaxGridHeight = top;
			return 1;
		}
	}
	else {
		if (gpOccluder->GetGridCluster(p_x, p_y) != gExitCluster) {
			gMaxGridHeight = 2.1474836e+09f;
			return 0;
		}
	}
	return 1;
}

// Lists the rows of the invisible grids that can be seen from p_pos.
// FUNCTION: LEGORACERS2 0x4d3f00
void cOcclusionDeterminer::SetupVisibleGridList(const Vector& p_pos)
{
	float px = m_invSizeX * p_pos.m_x;
	float pz = m_invSizeZ * p_pos.m_z;
	gpTerrain = m_pTerrain;
	gpOccluder = this;
	m_VisibleCount = 0;
	sOcclusionGrid* entry = m_pInvisible;
	for (int i = 0; i < m_InvisibleCount; i++, entry++) {
		int gx = entry->m_X;
		int gy = entry->m_Y;
		cOcclusionGridInfo* cell = GetGridInfo(0, gx, gy);
		float top = cell->m_Half.m_y + cell->m_Centre.m_y;
		if ((GetTerrainGridVisibility(gx, gy) & 4) == 0) {
			gExitCluster = GetGridCluster(gx, gy);
			for (int corner = 0; corner < 4; corner++) {
				gMaxGridHeight = -2.1474836e+09f;
				sPoint delta;
				delta.m_X = (float) ((corner & 1) + gx) - px;
				delta.m_Y = (float) ((corner >> 1 & 1) + gy) - pz;
				Rasterise(px, pz, delta.m_X, delta.m_Y, m_Width, m_Height, ExitGridCheck);
				if (gMaxGridHeight > top) {
					break;
				}
			}
			if (gMaxGridHeight > top) {
				m_ppVisibleList[m_VisibleCount] = &m_pRowsBase[(entry->m_Y * m_Width + entry->m_X) * m_numLevels];
				m_VisibleCount++;
			}
		}
	}
}

// Finds the level and the 2-bit cell that hold p_pos (within p_radius). Writes a 4-byte
// reference (the object's m_unk0x4c..) to p_out; returns 1 if the position is in the map.
// FUNCTION: LEGORACERS2 0x4d40a0
int cOcclusionDeterminer::GetOcclusionLink(const Vector& p_pos, float p_radius, cOcclusionLink& p_out)
{
	int level = 0;
	int cellX;
	int cellZ;
	p_out.Layer = -2;
	p_out.BitShift = 0;
	p_out.Index = 0;
	if (m_Ready == 1) {
		Vector pos = p_pos;
		if (m_Rotated == 1) {
			pos -= m_Origin;
			pos *= m_Matrix;
		}

		pos -= m_Offset;
		cellX = FloatToInt(pos.m_x * m_invSizeX - 0.5f);
		cellZ = FloatToInt(pos.m_z * m_invSizeZ - 0.5f);
		if (cellX >= 0 && cellZ >= 0 && cellX < m_Width && cellZ < m_Height) {
			pos.m_x -= m_Half.m_x;
			pos.m_z -= m_Half.m_z;
			float minX = pos.m_x - p_radius;
			float maxX = pos.m_x + p_radius;
			float minZ = pos.m_z - p_radius;
			float maxZ = pos.m_z + p_radius;
			float top = pos.m_y + p_radius;
			for (level = 0; level < m_numLevels; level++, cellX = cellX >> 1, cellZ = cellZ >> 1) {
				cOcclusionGridInfo* cell = GetGridInfo(level, cellX, cellZ);
				Vector& centre = cell->m_Centre; // UNSURE-REF: reference local reproduces original order; author intent unverified
				Vector min;
				min.m_x = centre.m_x - cell->m_Half.m_x;
				min.m_y = centre.m_y - cell->m_Half.m_y;
				min.m_z = centre.m_z - cell->m_Half.m_z;
				Vector max;
				max.m_x = centre.m_x + cell->m_Half.m_x;
				float cy = centre.m_y;
				max.m_y = cy + cell->m_Half.m_y;
				max.m_z = centre.m_z + cell->m_Half.m_z;
				if (minX >= min.m_x && maxX <= max.m_x && minZ >= min.m_z && maxZ <= max.m_z && top >= min.m_y &&
					max.m_y + m_TargetExtraHeight >= top) {
					unsigned char log2 = m_pRowsBase[level].m_Log2Width;
					int index = (cellZ << log2) + cellX;
					p_out.BitShift = (unsigned char) ((index & 3) << 1);
					p_out.Index = (short) (index >> 2);
					p_out.Layer = (signed char) level;
					return 1;
				}
			}
		}
	}

	return 0;
}

// The 2-bit value of (p_x, p_y) in a row of the quad tree table; 3 = look one level down.
inline unsigned int GetRowBits(sOcclusionRow* p_row, int p_x, int p_y, int p_level)
{
	int index = ((p_y >> p_level) << p_row->m_Log2Width) + (p_x >> p_level);
	unsigned int bits = (p_row->m_pCells[index >> 2] >> ((index & 3) << 1)) & 3;
	while (bits == tVisibilityMixed) {
		p_level--;
		p_row--;
		index = ((p_y >> p_level) << p_row->m_Log2Width) + (p_x >> p_level);
		bits = (p_row->m_pCells[index >> 2] >> ((index & 3) << 1)) & 3;
	}
	return bits;
}

// The visibility state of the cell (p_x, p_y): the box state of the highest level that is not
// 8, with bit 0 added when the invisible grids cannot see it (0x100 list) or the viewer's row
// says so.
// FUNCTION: LEGORACERS2 0x4d42e0
unsigned int cOcclusionDeterminer::GetTerrainGridVisibility(int p_x, int p_y)
{
	int shift = m_Log2TilesPerCell;
	int x = p_x >> shift;
	p_y >>= shift;
	unsigned int state; // read unassigned when there are no levels, as in the original
	int i;
	for (i = m_numLevels - 1; i >= 0; i--) {
		state = GetGridInfo(i, x >> i, p_y >> i)->m_State;
		if (state != tCellPartial) {
			break;
		}
	}
	if (i < 0) {
		i = 0;
	}
	switch (state) {
	case tCellOutside:
		break;
	default: {
		unsigned int value;
		if (m_pViewerRows != m_pDefaultRows) {
			value = GetRowBits(&m_pViewerRows[i], x, p_y, i);
		}
		else {
			int count = m_VisibleCount;
			if (count <= 0) {
				break;
			}
			value = 0;
			int level = i;
			for (i = 0; i < count; i++) {
				// PS2 re-reads m_visibleList at each step: the member is spelled at the use
				unsigned int bits = GetRowBits(m_ppVisibleList[i] + level, x, p_y, level);
				if (bits == tVisibilityVisible) {
					return state;
				}
				value |= bits;
			}
			if (value == tVisibilityMixed) {
				return state | 1;
			}
		}
		return value | state;
	}
	}
	return state;
}

// Tests a box against the five planes. Returns 4 if it is outside, 0 if completely inside, 8 if
// it needs the next level (8 = intersects).
// FUNCTION: LEGORACERS2 0x4d4520
int cOcclusionDeterminer::CompareGridToFrustum(cOcclusionGridInfo* p_info)
{
#define DIST(n, pt, p) (((p)->m_X - (pt).m_x) * (n).m_x + ((p)->m_Y - (pt).m_y) * (n).m_y + ((p)->m_Z - (pt).m_z) * (n).m_z)
	cCullingPlanes* frustum = &m_Frustum;
	float negRadius = -p_info->m_Radius;
	int i;
	Vector* n;
	for (n = frustum->Normals; n < frustum->pEndNormal; n++) {
		Vector* pt = n + 6;
		if ((p_info->m_Centre.m_z - pt->m_z) * n->m_z + ((p_info->m_Centre.m_x - pt->m_x) * n->m_x + (p_info->m_Centre.m_y - pt->m_y) * n->m_y) <= negRadius) {
			return tCellOutside;
		}
	}

	// Names and declaration order from the PS2 symbol data; the two flag accumulators are statics as well.
	static sOcclusionCorners Corners;
	static sVec3* pCorner;
	static sVec3* pCornerEnd = &Corners.m_corner[7];
	static int ClipFlags;
	static int ClipFlagsOr;
	static int ClipFlagsAnd;
	ClipFlagsOr = 0;
	ClipFlagsAnd = -1;
	p_info->SetupCorners((Vector*) Corners.m_corner);
	for (pCorner = Corners.m_corner; pCorner <= pCornerEnd; pCorner++) {
		for (i = 0; i < frustum->NumPlanes; i++) {
			float dist = DIST(frustum->Normals[i], frustum->Positions[i], pCorner);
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
		return tCellInside;
	}
	return ClipFlagsAnd != 0 ? tCellOutside : tCellPartial;
}

// Sets up the camera frustum in terrain space and classifies the boxes of the top level (and
// below, where they straddle a plane).
// Sets a frustum's plane count and the end of its used normals.
inline void SetFrustumCount(cCullingPlanes* p_frustum, int p_count)
{
	p_frustum->NumPlanes = p_count;
	p_frustum->pEndNormal = &p_frustum->Normals[p_count];
}

// FUNCTION: LEGORACERS2 0x4d46a0
int cOcclusionDeterminer::CreateViewingFrustumInformation(cCamera& p_camera)
{
	int level = m_numLevels - 1;
	int below = level - 1;
	int width = m_Width >> level;
	int height = m_Height >> level;
	cOcclusionGridInfo* cell = GetGridInfo(level, 0, 0);
	Vector pos = p_camera.RenderPos;
	Matrix camera;
	camera = p_camera.RenderOri;
	pos -= m_Origin;
	pos *= m_Matrix;
	Matrix product;
	product.GetMatMul(camera, m_Matrix);

	cCullingPlanes* dst = &m_Frustum;
	SetFrustumCount(&m_Frustum, 5);
	cCullingPlanes* src = &p_camera.CullingPlanes;
	for (int i = 0; i < dst->NumPlanes; i++) {
		Vector normal = src->Normals[i];
		Vector point = src->Positions[i];
		normal *= product;
		point *= product;
		point += pos;
		dst->Normals[i] = normal;
		dst->Positions[i] = point;
	}

	int y;
	for (y = 0; y < height; y++) {
		int x;
		for (x = 0; x < width; x++) {
			int state = CompareGridToFrustum(cell);
			if (state == tCellPartial && below >= 0) {
				CreateViewingFrustumInformation(below, x, y);
			}
			cell->m_State = state;
			cell++;
		}
	}
	return 1;
}

// Classifies the four boxes under one box of the level above (recursing where they straddle).
// FUNCTION: LEGORACERS2 0x4d48e0
void cOcclusionDeterminer::CreateViewingFrustumInformation(int p_level, int p_x, int p_y)
{
	p_x <<= 1;
	p_y <<= 1;
	int next = p_level - 1;
	int nextX = p_x + 1;
	int nextY = p_y + 1;
	cOcclusionGridInfo* cell = GetGridInfo(p_level, p_x, p_y);
	if (next >= 0) {
		cell->m_State = CompareGridToFrustum(cell);
		if (cell->m_State == tCellPartial) {
			CreateViewingFrustumInformation(next, p_x, p_y);
		}
		cell++;
		cell->m_State = CompareGridToFrustum(cell);
		if (cell->m_State == tCellPartial) {
			CreateViewingFrustumInformation(next, nextX, p_y);
		}
		cell += (m_Width >> p_level) - 1;
		cell->m_State = CompareGridToFrustum(cell);
		if (cell->m_State == tCellPartial) {
			CreateViewingFrustumInformation(next, p_x, nextY);
		}
		cell++;
		cell->m_State = CompareGridToFrustum(cell);
		if (cell->m_State == tCellPartial) {
			CreateViewingFrustumInformation(next, nextX, nextY);
		}
	}
	else {
		cell->m_State = CompareGridToFrustum(cell);
		cell++;
		cell->m_State = CompareGridToFrustum(cell);
		cell += (m_Width >> p_level) - 1;
		cell->m_State = CompareGridToFrustum(cell);
		cell++;
		cell->m_State = CompareGridToFrustum(cell);
	}
}

// Generates the visibility data: for every viewer cell, the 2-bit visibility of every cell, then
// the upper levels from the lower ones. Reports progress through the application.
// FUNCTION: LEGORACERS2 0x4d4a50
void cOcclusionDeterminer::CreateStaticInformation(cTerrain2& p_terrain)
{
	cApplication* app = cApplication::GetApp();
	app->DisplayStatus("Generating occlusion information, please wait ...");
	float start = (float) (int) gpTimer()->GetTimeInMilliSeconds();

	m_pVbB = new cSourceVertexBuffer(1, 0x1000, 0, 4);
	m_pVbA = new cSourceVertexBuffer(1, 0x121, 0, 4);

	int total = m_Width * m_Height;
	// x / y are the loop counters of the whole function: the level loops below reuse them for the cells
	// (they share stack slots).
	int done;
	int y;
	int x;
	for (y = 0, done = 0; y < m_Height; y++) {
		for (x = 0; x < m_Width; x++, done++) {
			int rowIndex;
			for (rowIndex = 0; rowIndex < m_Height; rowIndex++) {
				int col;
				for (col = 0; col < m_Width; col++) {
					CreateStaticInformation(p_terrain, col, rowIndex, x, y);
				}
			}

			cMDTimer* timer = gpTimer();
			float progress = (float) done / total;
			float minutes = ((float) (int) timer->GetTimeInMilliSeconds() - start) * 1.6666667e-05f;
			if (minutes > 5.0f && progress > 0.0f) {
				minutes = (1.0f / progress) * minutes;
				cApplication* printer = cApplication::GetApp();
				printer->DisplayStatus("Generating occlusion information, %0.1f%% complete, %0.0f minutes left",
					progress * 100.0f, minutes - minutes * progress);
			}
			else {
				cApplication* printer = cApplication::GetApp();
				printer->DisplayStatus("Generating occlusion information, %0.1f%% complete", progress * 100.0f);
			}
		}
	}

	// Upper levels: col cell is hidden / visible only when all four cells below agree (3 otherwise).
	int row;
	for (row = 0; row < m_numRows; row++) {
		int level;
		for (level = 1; level < m_numLevels; level++) {
			sOcclusionRow* rows = &m_pRowsBase[m_numLevels * row + level];
			for (y = 0; y < (m_Height >> level); y++) {
				for (x = 0; x < (m_Width >> level); x++) {
					int same = 1;
					// The level below through col NAMED pointer: both inline expansions then read m_log2Width / m_cells
					// through one symbol and c2 CSEs the two loads (`rows - 1` written at each call = one inline
					// parameter temp per site, no CSE). `<< 1` here vs `* 2` in the loop keeps the two
					// doublings separate expressions (the original recomputes y * 2 for the loop).
					sOcclusionRow* below = rows - 1;
					unsigned int value = below->GetVisibility(x << 1, y << 1);
					int j;
					for (j = 0; j < 2; j++) {
						int i;
						for (i = 0; i < 2; i++) {
							if (below->GetVisibility(x * 2 + i, y * 2 + j) != value) {
								same = 0;
							}
						}
					}
					// Written as a ternary on purpose: an `if` without an else compiles differently.
					rows->SetVisibility(x, y, same == 1 ? value : tVisibilityMixed);
				}
			}
		}
	}

	delete m_pVbA;
	delete m_pVbB;
}

// Hit test of one of the quads against a point; see CreateStaticInformation2.
// FUNCTION: LEGORACERS2 0x4d4ec0
int __cdecl InvisibleGridCheck(int p_x, int p_y)
{
	sTerrainTile* tile = gpTerrain->GetGridInfo(p_x, p_y);
	if (tile->m_Level != 7 && gNumInvisibleGrids < 0x20) {
		int i;
		for (i = 0; i < gNumInvisibleGrids; i++) {
			if (gInvisibleGrids[i].m_X == p_x && gInvisibleGrids[i].m_Y == p_y) {
				return 1;
			}
		}
		gInvisibleGrids[gNumInvisibleGrids].m_X = p_x;
		gInvisibleGrids[gNumInvisibleGrids].m_Y = p_y;
		gInvisibleGrids[gNumInvisibleGrids].m_Group = 0;
		gNumInvisibleGrids++;
	}
	return 1;
}

// Casts the visibility rays between two cells' boxes. Returns 2 if every ray from the first box
// to the second is blocked by the terrain, 1 if they are only partly visible (checked against the
// quads), 0 if visible.
// FUNCTION: LEGORACERS2 0x4d4f40
void cOcclusionDeterminer::CreateStaticInformation(cTerrain2& p_terrain, int p_x1, int p_y1, int p_x2, int p_y2)
{
	sOcclusionRow* row = &m_pRowsBase[(m_Width * p_y2 + p_x2) * m_numLevels];
	if (p_x2 == p_x1 && p_y2 == p_y1) {
		row->SetVisibility(p_x1, p_y1, tVisibilityVisible);
	}
	else {
		gpTerrain = &p_terrain;
		Vector dir;
		dir.m_y = 0.0f;
		int result = CreateStaticInformation2(p_terrain, p_x1, p_y1, p_x2, p_y2);
		if (result != tVisibilityVisible) {
			// Walk the 16 rays between the corners of the two cells and collect the undrawn grids they cross.
			gNumInvisibleGrids = 0;
			int a;
			for (a = 0; a < 4; a++) {
				for (int b = 0; b < 4; b++) {
					Vector start;
					start.m_x = (float) ((p_x2 + (a & 1)) << m_Log2TilesPerCell);
					start.m_y = 0.0f;
					start.m_z = (float) ((p_y2 + (b & 1)) << m_Log2TilesPerCell);
					dir.m_x = (float) ((p_x1 + (a >> 1)) << m_Log2TilesPerCell);
					dir.m_z = (float) ((p_y1 + (b >> 1)) << m_Log2TilesPerCell);
					dir -= start;
					Rasterise(start.m_x, start.m_z, dir.m_x, dir.m_z, p_terrain.m_TilesX,
						p_terrain.m_TilesY, InvisibleGridCheck);
				}
			}

			// The first grid of each group of touching grids.
			int groups = 0;
			int i;
			// original: this guard is the author's (only this loop has it).
			if (gNumInvisibleGrids > 0) {
				for (i = 0; i < gNumInvisibleGrids; i++) {
					int j;
					for (j = 0; j < i; j++) {
						if (abs(gInvisibleGrids[j].m_X - gInvisibleGrids[i].m_X) < 2 &&
							abs(gInvisibleGrids[j].m_Y - gInvisibleGrids[i].m_Y) < 2) {
							break;
						}
					}

					if (j == i) {
						gInvisibleGrids[i].m_Group = 1;
						groups++;
					}
				}
			}

			if (groups > 0) {
				cOcclusionGridInfo* cell = &m_Grid[0][(p_y2 << m_Log2Width) + p_x2];
				for (i = 0; i < gNumInvisibleGrids; i++) {
					int gx = gInvisibleGrids[i].m_X >> m_Log2TilesPerCell;
					int gy = gInvisibleGrids[i].m_Y >> m_Log2TilesPerCell;
					Vector boxB[8];
					Vector boxG[8];
					cOcclusionGridInfo* other = &m_Grid[0][(gy << m_Log2Width) + gx];
					cell->SetupCornersWithIncrement(boxB, m_ViewerExtraHeight);
					other->SetupCornersWithIncrement(boxG, 0.0f);
					int outer;
					for (outer = 4; outer < 8; outer++) {
						int inner;
						for (inner = 4; inner < 8; inner++) {
							float t = 1.0f;
							Vector out1;
							Vector out2;
							if (p_terrain
									.RayOccluded(boxB[outer], boxG[inner], t, out1, out2) == 0) {
								break;
							}
						}

						if (inner < 8) {
							break;
						}
					}

					if (outer != 8) {
						int visible = CreateStaticInformation2(p_terrain, p_x1, p_y1, gx, gy);
						if (visible == tVisibilityVisible) {
							result = tVisibilityVisible;
							break;
						}

						if (visible == tVisibilityPartial) {
							result = tVisibilityPartial;
						}
					}
				}
			}
		}

		row->SetVisibility(p_x1, p_y1, result);
	}
}

// FUNCTION: LEGORACERS2 0x4d5310
int cOcclusionDeterminer::CreateStaticInformation2(cTerrain2& p_terrain, int p_x1, int p_y1, int p_x2, int p_y2)
{
	Vector boxB[8];
	Vector boxA[8];
	cOcclusionGridInfo* cellA = &m_Grid[0][(p_y1 << m_Log2Width) + p_x1];
	m_Grid[0][(p_y2 << m_Log2Width) + p_x2].SetupCornersWithIncrement(boxB, m_ViewerExtraHeight);
	cellA->SetupCornersWithIncrement(boxA, m_TargetExtraHeight);

	int i;
	int j;
	int count;
	float hitT;
	Vector out1;
	Vector out2;
	for (i = 4; i < 8; i++) {
		for (j = 4; j < 8; j++) {
			hitT = 1.0f;
			if (p_terrain.RayOccluded(boxB[i], boxA[j], hitT, out1, out2) == 0) {
				break;
			}
		}
		if (j < 8) {
			break;
		}
	}
	if (i == 8) {
		return tVisibilityHidden;
	}

	cellA->SetupCornersWithIncrement(boxA, 0.001f);
	for (i = 4; i < 8; i++) {
		for (j = 4; j < 8; j++) {
			hitT = 1.0f;
			if (p_terrain.RayOccluded(boxB[i], boxA[j], hitT, out1, out2) == 0) {
				GetPolygons(p_terrain, p_x1, p_y1, count);
				for (int quad = 0; quad < count; quad++) {
					for (int corner = 0; corner < 8; corner++) {
						if (IsPolygonBackFacing(quad, boxB[corner]) == 0) {
							return tVisibilityVisible;
						}
					}
				}
				return tVisibilityPartial;
			}
		}
	}
	return tVisibilityPartial;
}

// Fills the quads vertex buffer (m_vbB) with the terrain quads of the grid at (p_x, p_y).
// FUNCTION: LEGORACERS2 0x4d54f0
void cOcclusionDeterminer::GetPolygons(cTerrain2& p_terrain, int p_x, int p_y, int& p_count)
{
	int shift = m_Log2TilesPerCell;
	p_count = 0;
	p_x <<= shift;
	p_y <<= shift;
	m_pVbB->m_pCursor = m_pVbB->m_pData;
	for (int tileY = 0; tileY < m_TilesPerCell; tileY++) {
		for (int tileX = 0; tileX < m_TilesPerCell; tileX++) {
			int width;
			int height;
			p_terrain.GetGridVertices(m_pVbA, 0, tileX + p_x, tileY + p_y, width, height);
			for (int row = 0; row < height - 1; row++) {
				for (int step = 0; step < width - 1; step++) {
					*m_pVbB->GetVector() = *m_pVbA->GetVector(row * width + step);
					m_pVbB->SetNextVertex();
					*m_pVbB->GetVector() = *m_pVbA->GetVector(row * width + step + 1);
					m_pVbB->SetNextVertex();
					*m_pVbB->GetVector() = *m_pVbA->GetVector((row + 1) * width + step);
					m_pVbB->SetNextVertex();
					*m_pVbB->GetVector() = *m_pVbA->GetVector((row + 1) * width + step + 1);
					m_pVbB->SetNextVertex();
					(p_count)++;
				}
			}
		}
	}
}


// Position of vertex p_index of a source vertex buffer. A free function: through the member
// cSourceVertexBuffer::GetVector(int) (a `this` parameter) the inline budget of 0x4d5720 is cut one place early.
// UNSURE-NAME
inline Vector* VertexPosition(cSourceVertexBuffer* p_vb, int p_index) // HELPER-FIT
{
	return (Vector*) (p_vb->m_pData + p_vb->m_Stride * p_index + p_vb->m_PositionOffset);
}

// Tests p_point against the four edges of a quad of m_vbB and the quad's plane (inside = 1).
// Four written-out edge tests with the inline operator-= (0x43d230), Cross (0x4d5be0) and Dot (0x431ef0); the
// original's inline budget runs out part-way, so the later tests call them.
// The quad index is the parameter shifted in place and post-incremented per vertex (`shl edx, 2` / `inc edx`).

// FUNCTION: LEGORACERS2 0x4d5720
int cOcclusionDeterminer::IsPolygonBackFacing(int p_quad, Vector& p_point)
{
	p_quad <<= 2;
	Vector* corner0 = VertexPosition(m_pVbB, p_quad++);
	Vector* corner1 = VertexPosition(m_pVbB, p_quad++);
	Vector* corner2 = VertexPosition(m_pVbB, p_quad++);
	Vector* corner3 = VertexPosition(m_pVbB, p_quad);

	Vector origin = *corner0;
	Vector edge0 = *corner1;
	Vector edge1 = *corner2;
	Vector toPoint;
	Vector n;

	edge0 -= origin;
	edge1 -= origin;
	toPoint = p_point;
	toPoint -= origin;
	n.Cross(edge1, edge0);
	if (n.Dot(toPoint) >= 0.0f) {
		return 0;
	}
	origin = *corner1;
	edge0 = *corner3;
	edge1 = *corner0;
	edge0 -= origin;
	edge1 -= origin;
	toPoint = p_point;
	toPoint -= origin;
	n.Cross(edge1, edge0);
	if (n.Dot(toPoint) >= 0.0f) {
		return 0;
	}
	origin = *corner3;
	edge0 = *corner2;
	edge1 = *corner1;
	edge0 -= origin;
	edge1 -= origin;
	toPoint = p_point;
	toPoint -= origin;
	n.Cross(edge1, edge0);
	if (n.Dot(toPoint) >= 0.0f) {
		return 0;
	}
	origin = *corner2;
	edge0 = *corner0;
	edge1 = *corner3;
	edge0 -= origin;
	edge1 -= origin;
	toPoint = p_point;
	toPoint -= origin;
	n.Cross(edge1, edge0);
	if (n.Dot(toPoint) >= 0.0f) {
		return 0;
	}
	return 1;
}

// The 8 corners of the cell (p_x, p_y)'s box, rotated into the world.
// FUNCTION: LEGORACERS2 0x4d5c30
int cOcclusionDeterminer::GetWorldGridCoordinates(int p_x, int p_y, Vector* p_out)
{
	int shift = m_Log2TilesPerCell;
	m_Grid[0][((p_y >> shift) << m_Log2Width) + (p_x >> shift)].SetupCornersWithIncrement(p_out, m_TargetExtraHeight);
	int i;
	for (i = 0; i < 8; i++) {
		Matrix matrix;
		matrix = m_Rot;
		p_out[i] *= matrix;
		p_out[i].m_x = p_out[i].m_x + m_Origin.m_x;
		p_out[i].m_y = p_out[i].m_y + m_Origin.m_y;
		p_out[i].m_z = p_out[i].m_z + m_Origin.m_z;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d5cd0
void cOcclusionGridInfo::SetupCorners(Vector* p_out)
{
	Vector lo = Vector(m_Centre.m_x - m_Half.m_x, m_Centre.m_y - m_Half.m_y, m_Centre.m_z - m_Half.m_z);
	Vector hi = Vector(m_Centre.m_x + m_Half.m_x, m_Centre.m_y + m_Half.m_y, m_Centre.m_z + m_Half.m_z);
	p_out[2] = lo;
	p_out[5] = hi;
	p_out[0].m_x = p_out[4].m_x = p_out[6].m_x = lo.m_x;
	p_out[1].m_x = p_out[3].m_x = p_out[7].m_x = hi.m_x;
	p_out[4].m_y = p_out[6].m_y = p_out[7].m_y = hi.m_y;
	p_out[0].m_y = p_out[1].m_y = p_out[3].m_y = lo.m_y;
	p_out[3].m_z = p_out[6].m_z = p_out[7].m_z = lo.m_z;
	p_out[0].m_z = p_out[1].m_z = p_out[4].m_z = hi.m_z;
}

// FUNCTION: LEGORACERS2 0x4d5da0
void cOcclusionGridInfo::SetupCornersWithIncrement(Vector* p_out, float p_extraHeight)
{
	Vector lo = Vector(m_Centre.m_x - m_Half.m_x, m_Centre.m_y - m_Half.m_y, m_Centre.m_z - m_Half.m_z);
	Vector hi = Vector(m_Centre.m_x + m_Half.m_x, m_Centre.m_y + m_Half.m_y, m_Centre.m_z + m_Half.m_z);
	p_out[0].m_x = p_out[2].m_x = p_out[4].m_x = p_out[6].m_x = lo.m_x;
	p_out[1].m_x = p_out[3].m_x = p_out[5].m_x = p_out[7].m_x = hi.m_x;
	p_out[0].m_y = p_out[1].m_y = p_out[2].m_y = p_out[3].m_y = lo.m_y;
	p_out[4].m_y = p_out[5].m_y = p_out[6].m_y = p_out[7].m_y = hi.m_y + p_extraHeight;
	p_out[2].m_z = p_out[3].m_z = p_out[6].m_z = p_out[7].m_z = lo.m_z;
	p_out[0].m_z = p_out[1].m_z = p_out[4].m_z = p_out[5].m_z = hi.m_z;
}

// Saves the map: version 3, the size, the visibility data and the boxes of every level.
// FUNCTION: LEGORACERS2 0x4d5e50
void cOcclusionDeterminer::SaveInformation(char* p_file)
{
	int result;
	cFile file(p_file, tFileWrite, &result);
	int width = m_Width;
	int height = m_Height;
	int version = 3;
	file.Write(&version, 4);
	file.Write(&m_Width, 4);
	file.Write(&m_Height, 4);
	file.Write(m_pVisData, m_VisSize);
	int i;
	for (i = 0; i < m_numLevels; i++) {
		file.Write(m_Grid[i], height * width * 0x20);
		width = width >> 1;
		height = height >> 1;
	}
}

// Loads the map; returns 0 if the file is missing or does not match.
// FUNCTION: LEGORACERS2 0x4d5f30
int cOcclusionDeterminer::LoadInformation(char* p_file)
{
	int result;
	cFile file(p_file, tFileRead, &result);
	int version;
	int width;
	int height;
	if (result != 0 && (file.Read(&version, 4, 1), version == 3)) {
		file.Read(&width, 4, 1);
		file.Read(&height, 4, 1);
		if (width == m_Width && height == m_Height) {
			file.Read(m_pVisData, m_VisSize, 1);
			int i;
			for (i = 0; i < m_numLevels; i++) {
				file.Read(m_Grid[i], height * width * 0x20, 1);
				width = width >> 1;
				height = height >> 1;
			}
			return 1;
		}
	}
	return 0;
}

// Tests a segment against the two triangles of a terrain cell quad. PS2 RayIntersectCell (dead-stripped there, it takes references).
// FUNCTION: LEGORACERS2 0x4d6050
int __cdecl RayIntersectCell(Vector* p_quad, const Vector* p_start, const Vector* p_dir, float* p_t, Vector* p_position, Vector* p_normal)
{
	if (RayTriangleIntersect(*p_start, *p_dir, p_quad[0], p_quad[1], p_quad[2], *p_t, *p_normal, *p_position)) {
		return 1;
	}
	return RayTriangleIntersect(*p_start, *p_dir, p_quad[2], p_quad[1], p_quad[3], *p_t, *p_normal, *p_position) != 0;
}

// The segment direction of RayOccluded. A Vector with the empty default constructor: the original
// has its ret-only initialiser (0x4d60c0 / 0x4d60d0) here, between RayIntersectCell and
// ProcessTerrainCell, so it is defined here.
// GLOBAL: LEGORACERS2 0x67baf0
Vector RayDir;

// Grid callback of RayOccluded: tests the segment against the cell's terrain quad.
// FUNCTION: LEGORACERS2 0x4d60e0
int __cdecl ProcessTerrainCell(int p_x, int p_y)
{
	Vector quad[4];
	if (gpTerrain->GetCornerPoints(p_x, p_y, quad)) {
		if (RayIntersectCell(quad, pRayStart, &RayDir, pOcclusionDistance, pOcclusionPosition, pOcclusionNormal)) {
			gRayOccluded = 1;
			pOcclusionNormal->Normalise();
			return 0;
		}
	}
	return 1;
}

// Casts the segment p_a .. p_end through the terrain grid. Returns 1 if it hits a quad (hit
// point in p_out1, the normalised direction in p_out2).
// FUNCTION: LEGORACERS2 0x4d6160
int cTerrain2::RayOccluded(const Vector& p_start, const Vector& p_end, float& p_t, Vector& p_out1, Vector& p_out2)
{
	gRayOccluded = 0;
	pRayStart = &p_start;
	RayDir.m_x = p_end.m_x;
	RayDir.m_y = p_end.m_y;
	RayDir.m_z = p_end.m_z;
	RayDir.m_x = RayDir.m_x - p_start.m_x;
	RayDir.m_y = RayDir.m_y - p_start.m_y;
	RayDir.m_z = RayDir.m_z - p_start.m_z;
	pOcclusionDistance = &p_t;
	pOcclusionNormal = &p_out2;
	pOcclusionPosition = &p_out1;
	gpTerrain = this;
	float yy = RayDir.m_y * RayDir.m_y;
	if (RayDir.m_x * RayDir.m_x + RayDir.m_z * RayDir.m_z + yy < 0.00001f) {
		return 0;
	}
	cTerrain2* terrain = this;
	float scaleX = 1.0f / terrain->m_Scale.m_x;
	float scaleZ = 1.0f / terrain->m_Scale.m_z;
	float az = p_start.m_z;
	float ax = p_start.m_x;
	Rasterise(ax * scaleX + m_HalfWidth, az * scaleZ + m_HalfHeight,
		RayDir.m_x * scaleX, RayDir.m_z * scaleZ, m_Width, m_Height,
		ProcessTerrainCell);
	return gRayOccluded;
}
