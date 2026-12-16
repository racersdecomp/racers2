#ifndef OCCLUSION_H
#define OCCLUSION_H

#include "maths.h"
#include "cullingplanes.h"
#include "objectlist.h"

class cSourceVertexBuffer;

// Terrain occlusion map (unit 0x4d2c90 - 0x4d62a0). A quad tree of boxes over the terrain cells
// (strings "Occlusion quad trees", "Generating occlusion information, please wait ...") plus a
// per-viewer-cell table of 2-bit visibility values for every box of every level. The camera asks
// it which boxes are hidden from the cell it stands in. The class name is the global it is kept
// in (0x67bafc), set by cOcclusionDeterminer::cOcclusionDeterminer when the application's slot 5 returns 0.

class cCamera;
struct cOcclusionLink;
class cTerrain2;
struct cRenderGroup;

// UNSURE-NAME: results of CompareGridToFrustum: inside the view, outside it, or look at the next level.
enum eOcclusionCellState { tCellInside = 0, tCellOutside = 4, tCellPartial = 8 };

// UNSURE-NAME (no PS2 enum): the 2-bit visibility of a box from a viewer cell; Mixed = look one level down.
enum eOcclusionVisibility {
	tVisibilityVisible = 0,
	tVisibilityPartial = 1,
	tVisibilityHidden = 2,
	tVisibilityMixed = 3
};

// Box of one cell at one level of the tree (0x20 bytes). While the bounds are built, [0..2] is the
// minimum and [4..6] the maximum; afterwards [0..2] is the centre, m_radius the half diagonal and
// m_half the half extents.
// SIZE 0x20
struct cOcclusionGridInfo {
	void SetupCorners(Vector* p_out);                      // the 8 corners, 0x4d5cd0
	void SetupCornersWithIncrement(Vector* p_out, float p_extraHeight); // the 8 corners, top raised, 0x4d5da0

	Vector m_centre;     // 0x00
	float m_radius;     // 0x0c
	Vector m_half;       // 0x10
	int m_state;        // 0x1c 0 = inside the view, 4 = outside, 8 = needs the next level
};

// One entry of the quad tree table: the 2-bit values for one level.
// SIZE 0x08
struct sOcclusionRow {
	unsigned char* m_cells;    // 0x00
	unsigned char m_level;     // 0x04
	char m_log2Width;          // 0x05 signed: 0x4d4a50 loads it with movsx
	short m_unk0x06;           // 0x06

	// The 2-bit visibility of cell (p_x, p_y) (op64: were file-local in occlusion.cpp). UNSURE-NAME
	unsigned int GetVisibility(int p_x, int p_y) const
	{
		int index = (p_y << m_log2Width) + p_x;
		return (m_cells[index >> 2] >> ((index & 3) << 1)) & 3;
	}
	void SetVisibility(int p_x, int p_y, int p_value)
	{
		unsigned int index = (p_y << m_log2Width) + p_x;
		unsigned char* cell = m_cells + (index >> 2);
		int shift = (index & 3) << 1;
		unsigned char keep = ~(3 << shift) & *cell;
		*cell = keep | ((p_value & 3) << shift);
	}
};

// A terrain grid that is not drawn (its tile's m_level is not 7), with the index of its group.
// SIZE 0x10
struct sOcclusionGrid {
	int m_x;     // 0x00
	int m_y;     // 0x04
	int m_group; // 0x08 first grid of the group (grids touching each other)
	int m_id;    // 0x0c number of the group
};

// The camera frustum in terrain space (five planes used): cullingplanes.h cCullingPlanes.

// Source vertex buffer: d3dbuffer.h cSourceVertexBuffer.

// SIZE 0x1b4
class cOcclusionDeterminer {
public:
	// Whether a link's grid cell is marked occluded (2) in the viewer's rows (op63: was watercourse.cpp's file-local
	// copy). UNSURE-NAME
	int IsLinkOccluded(const cOcclusionLink& p_link)
	{
		int cell = p_link.m_layer;
		return cell >= 0 && ((m_unk0xb0[cell].m_cells[p_link.m_index] >> p_link.m_bitShift) & 3) == tVisibilityHidden;
	}
	static cOcclusionDeterminer* pOcclusionDeter; // PS2 cOcclusionDeterminer::pOcclusionDeter (0x67bafc)
	cOcclusionDeterminer(char* p_file, cTerrain2& p_terrain, int p_maxSize, int p_generate); // 0x4d2cb0
	~cOcclusionDeterminer();                                                                      // 0x4d34d0

	void SetupGridInformation(cTerrain2& p_terrain);
	// The box at (x, y) of a level (SetupGridInformation reads the level below through it: `level - 1` stays a value).
	cOcclusionGridInfo* FUN_inline_Cell(int p_level, int p_x, int p_y)
	{
		return &m_grid[p_level][(p_y << (m_log2Width - p_level)) + p_x];
	}
	int SetViewpoint(cCamera& p_camera);
	int GetGridCluster(int p_x, int p_y);
	void SetupVisibleGridList(const Vector& p_pos);
	int GetOcclusionLink(const Vector& p_pos, float p_radius, cOcclusionLink& p_out);
	unsigned int GetTerrainGridVisibility(int p_x, int p_y);
	int CompareGridToFrustum(cOcclusionGridInfo* p_info);
	int CreateViewingFrustumInformation(cCamera& p_camera);
	void CreateViewingFrustumInformation(int p_level, int p_x, int p_y);
	void CreateStaticInformation(cTerrain2& p_terrain);
	void CreateStaticInformation(cTerrain2& p_terrain, int p_x1, int p_y1, int p_x2, int p_y2);
	int CreateStaticInformation2(cTerrain2& p_terrain, int p_x1, int p_y1, int p_x2, int p_y2);
	void GetPolygons(cTerrain2& p_terrain, int p_x, int p_y, int& p_count);
	int IsPolygonBackFacing(int p_quad, Vector& p_point); // PS2 signature
	int GetWorldGridCoordinates(int p_x, int p_y, Vector* p_out);
	void SaveInformation(char* p_file);
	int LoadInformation(char* p_file);

	cTerrain2* m_terrain;                 // 0x00
	int m_ready;                          // 0x04 the visibility data exists
	int m_rotated;                        // 0x08 the terrain is rotated in the world
	int m_hidden;                         // 0x0c the viewer is hidden from everything
	Vector m_origin;                       // 0x10 terrain position
	Vector m_offset;                       // 0x1c corner of the map, in terrain space
	Vector m_half;                         // 0x28 half size of the map
	Quaternion m_rot;                          // 0x34 terrain rotation
	Matrix m_matrix;                   // 0x44 transpose of the terrain rotation
	cOcclusionGridInfo* m_grid[8];            // 0x68 boxes, one array per level
	int m_levelBytes[8];                  // 0x88 bytes of visibility data per viewer cell and level
	int m_log2Width;                      // 0xa8
	sOcclusionRow* m_rowsBase;            // 0xac one row per level per viewer cell, plus a default
	sOcclusionRow* m_unk0xb0;             // 0xb0 the rows of the viewer's cell (objectrender.cpp)
	sOcclusionRow* m_unk0xb4;             // 0xb4 the default (outside the map) rows
	unsigned char* m_visData;             // 0xb8
	int m_numRows;                        // 0xbc viewer cells + 1
	int m_numLevels;                      // 0xc0
	int m_visSize;                        // 0xc4
	float m_unk0xc8;                      // 0xc8 5.0
	float m_unk0xcc;                      // 0xcc 10.0
	int m_width;                          // 0xd0 cells
	int m_height;                         // 0xd4
	float m_cellSizeX;                    // 0xd8
	float m_cellSizeZ;                    // 0xdc
	float m_invSizeX;                     // 0xe0
	float m_invSizeZ;                     // 0xe4
	int m_tilesPerCell;                   // 0xe8
	int m_unk0xec;                        // 0xec height - 1
	int m_log2Height;                     // 0xf0
	int m_unk0xf4;                        // 0xf4 log2 of m_tilesPerCell PS2? Polygons
	sOcclusionGrid* m_invisible;          // 0xf8
	int m_invisibleCount;                 // 0xfc
	sOcclusionRow** m_visibleList;        // 0x100 rows of the invisible grids that can be seen
	int m_visibleCount;                   // 0x104
	cCullingPlanes m_frustum;          // 0x108
	cRenderGroup* m_mesh;                   // 0x1a0
	int m_unk0x1a4;                       // 0x1a4
	int m_unk0x1a8;                       // 0x1a8
	cSourceVertexBuffer* m_vbA;           // 0x1ac terrain grid vertices
	cSourceVertexBuffer* m_vbB;           // 0x1b0 quads
	void CalculateStatistics(); // PS2, unreferenced (no PC code) (hdr28)
	void DrawBoundingBoxes(); // PS2 link map only (dead-stripped: no body, return type unknown, void assumed)
	int GetGridInfo(int p_x, int p_z, int p_level); // PS2 (no PC pair: dropped or inlined on PC) (hdr28)
};


#endif // OCCLUSION_H
