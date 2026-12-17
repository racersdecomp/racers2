#ifndef TERRAIN2_H
#define TERRAIN2_H

#include "renderer.h"
#include "modelinstance.h"
#include "profile.h"
#include "objectlist.h"
#include "objectfactory.h"
#include "vec3.h"

// cTGABitmap (the .tga loader, unit 0x4f5480 - 0x4f5d40): image.h.

struct cTGABitmap;
struct sSurface;
class cCollisionShell;
typedef cCollisionShell cUnk0x4fa8f0;
class cOcclusionDeterminer;
class cSourceVertexBuffer;
struct scTerrain;

// The 0x4a84 member's class is the occlusion map (occlusion.h), destroyed with delete.
typedef cOcclusionDeterminer sTerrainFreed;

// One cell of the height map: 8 bytes (unit 0x4c8160 - 0x4cc7f8, "cTerrain2").
struct sTerrainPoint {
	unsigned short m_height;  // 0x00
	char m_unk0x02;           // 0x02
	char m_unk0x03;           // 0x03
	char m_unk0x04;           // 0x04
	unsigned char m_flags;    // 0x05
	union {
		unsigned short m_nibbles; // 0x06 four 4-bit values
		struct {
			unsigned short m_n0 : 4;
			unsigned short m_n1 : 4;
			unsigned short m_n2 : 4;
			unsigned short m_n3 : 4;
		} m_bits;
	};
};

// Four edge flags (compared and stored as one int).
struct sTerrainEdgeFlags {
	union {
		int m_all;               // the four flags as one word
		struct {
			char m_unk0x00;
			char m_unk0x01;
			char m_unk0x02;
			char m_unk0x03;
		};
	};
};

// One mip level of one terrain tile, 0x20 bytes (tile + 0x90 + 0x20 * level).
struct sMapGrid {
	// op63: were file-local copies in terrainquery.cpp / terrainrender.cpp. UNSURE-NAME
	sTerrainPoint* GetPoint(int p_x, int p_z) { return &m_data[p_z * m_width + p_x]; }
	int GetNumPoints() { return m_height * m_width; }
	void CreateMipEdgeData(sMapGrid* p_next);               // 0x4cb100
	void SetMipEdges(sTerrainEdgeFlags* p_flags); // 0x4cb340

	sTerrainPoint* m_data;    // 0x00
	short m_width;            // 0x04
	short m_height;           // 0x06
	unsigned short* m_edges;  // 0x08
	short m_unk0x0c;          // 0x0c
	short m_unk0x0e;          // 0x0e
	short m_unk0x10;          // 0x10
	short m_unk0x12;          // 0x12
	short m_unk0x14;          // 0x14
	short m_unk0x16;          // 0x16
	short m_unk0x18;          // 0x18
	short m_unk0x1a;          // 0x1a
	sTerrainEdgeFlags m_flags; // 0x1c
};

void CreateMipVertex(sMapGrid* p_dst, sMapGrid* p_src, int p_x, int p_y);
void InterpolateHMapPoints(sTerrainPoint* p_out, sTerrainPoint** p_points, int* p_weights, int p_count, int p_centre);
void FUN_004cae70(unsigned short* p_out, const unsigned short* p_in, const int* p_weights, int p_count, int p_centre); // p_centre: pushed by both callers (1), never read

// A tile of the terrain, 0x120 bytes. Only the parts the functions here use are named.
// A corner position is plain data: the original builds `new sTerrainTile[n]` with an emptied constructor loop and no
// vector constructor iterator over m_corner (0x4cc300), so the corner's element type had no constructor (hdm2;
// [ID: CTOR-ARRAY-ITER]: an iterator nested in an expanded iterator is never inlined). A distinct ctor-free record,
// not a Vector twin: typing it Vector puts the iterator in (0x4cc300 100 -> 93.40, op175). GetVertexPos takes Vector&
// (PS2 cTerrain2::GetVertexPos(int,int,unsigned short,Vector&)), so CreateGridInfo views the corner as a Vector.
// PS2 agrees (op176): MW emits an empty element loop for a Vector array member (cWheelTrack::cWheelTrack 0x2fa8d0,
// Vector[2], stride 0xc), but sTerrGridInf::sTerrGridInf (0x308bf0, the same 0x120-byte tile, corners at +0x10
// stride 0x10) is a bare `jr ra` - its corner elements had no constructor on PS2 either. The position is the plain sVec3 (vec3.h). UNSURE-NAME UNSURE-TYPE
struct sTerrainCorner {
	sVec3 m_pos;      // 0x00 (UNSURE-TYPE)
	float m_unk0x0c;
};

struct sTerrainTile {
	Vector m_centre;       // 0x00
	short m_originX;      // 0x0c
	short m_originY;      // 0x0e
	sTerrainCorner m_corner[8]; // 0x10 the eight corners (low and high of the four cell corners); [0] = min, [7] = max
	sMapGrid m_mip[4]; // 0x90
	char m_unk0x110[8];
	union {
		int m_layerWord;          // 0x118 the four layer ids as one word (-1 = empty)
		signed char m_layers[4];   // 0x118 texture layer ids, -1 ends the list
	};
	signed char m_lod;    // 0x11c mip level picked by the last RenderTerrain, -1 = not drawn. UNSURE-NAME
	char m_unk0x11d;
	union {
		unsigned char m_flags; // 0x11e
		struct {
			signed char m_same : 1;  // bit 0: same layers as the previous tile in the order
			signed char m_level : 7; // bits 1-7
		};
	};
	unsigned char m_layerCount; // 0x11f
};

// A cell rectangle, a model mesh and 4 more bytes, 0x48.
struct sTerrainMeshSlot {
	short m_rect[4];  // 0x00 the cells of the terrain this mesh covers: x0, z0, x1, z1
	cRenderGroup m_mesh; // 0x08
	int m_unk0x44;     // 0x44
};

// The model instance the terrain draws with: a cRenderObject (vtable 0x530f98) whose draw slot is
// overridden (vtable 0x5367f0: 0x43b8a0, 0x4c8f90). The base constructor 0x4c8e90 is an out-of-line
// copy of cRenderObject's inline constructor. The name is unknown.
// VTABLE: LEGORACERS2 0x5367f0
class cRenderTerrain : public cRenderObject {
public:
	// FUNCTION: LEGORACERS2 0x4c8f90
	virtual void Render()
	{
		String24 name(m_unk0xe4->m_name.m_name);
		sTimeBarHandle* handle = TimeBar_Start(name);
		gpRenderer->RenderTerrain((cTerrain2*) m_unk0xe4);
		TimeBar_Stop(handle);
	}

	// Defined in terrain2.cpp. The identity position / rotation temporaries are written in this constructor's
	// base initialiser, not at the `new` site: c2 lets the dead inner vector temporary and the position share
	// one slot only then (frame rule FR-8, notes/workers/frx1.md). The render flag is fixed (0) for a terrain.
	cRenderTerrain(cObject* p_owner, const char* p_name);

	cObject* m_unk0xe4; // 0xe4
};

// The terrain's description, PS2 sInitTerrain2 (cTerrain2::cTerrain2(sInitTerrain2*), HIGH; 0x164 bytes at least):
// the sInitCObject head, the placement, then the terrain's own fields (m_dir overlays sObjectDesc's last 4 bytes, so
// the struct cannot derive from sObjectDesc). Plan 12-15 D6.
struct sInitTerrain2 : public sInitCObject {
	sPlacementDesc m_placement;   // 0x34
	sFileName m_dir;              // 0x5c
	char m_unk0xdc[4];            // 0xdc
	Vector m_scale;               // 0xe0
	int m_tilesX;                 // 0xec
	int m_tilesY;                 // 0xf0
	float m_unk0xf4[4];           // 0xf4
	sMaterialParams m_material;   // 0x104
	unsigned int m_flags;         // 0x120
	int m_unk0x124[16];           // 0x124
};

// Engine terrain object: a cObject part and a cAtomPhysics part at +0x58, 0x4af0 bytes. Only what the
// functions here use is declared. The name comes from the factory string "cTerrain2".
// VTABLE: LEGORACERS2 0x536734
class cRegisterTerrain2 : public cObjectFactory {
public:
	cRegisterTerrain2(const char* p_name) : cObjectFactory(p_name) {}

	cObject* MakeGameObj(int p_unused, void* p_desc);
};

// VTABLE: LEGORACERS2 0x536794 cObject
// VTABLE: LEGORACERS2 0x536744 cAtomPhysics
class cTerrain2 : public cObject, public cAtomPhysics {
public:
	cTerrain2(sInitTerrain2* p_desc);                          // 0x4c81e0
	virtual ~cTerrain2();                                      // 0x4c9210 (body)
	virtual void InitialiseObject();                               // 0x4c84c0
	virtual void ShutDownObject();                               // 0x4c8fe0
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int GetObjectSize() { return 0; }

	int GetCornerPoints(int p_x, int p_z, Vector* p_out);             // the four corners of a cell
	Vector GetPmin() const;            // 0x4c4140 bounds minimum (terrainquery.cpp)
	Vector GetPmax() const;            // 0x4c41a0 bounds maximum
	int GetSupportPoint(const Vector& p_pos, Vector& p_a, Vector& p_b); // 0x4c4200 the terrain surface under a point
	void BuildCollisionTerrain(scTerrain& p_hull, const Vector& p_centre, float p_radius);  // 0x4c4cb0
	int RayOccluded(const Vector& p_a, const Vector& p_end, float& p_t, Vector& p_out1, Vector& p_out2); // 0x4d6160 (occlusion.cpp)
	int BuildCollisionVertices(scTerrain& p_hull, int p_x0, int p_z0, int p_x1, int p_z1, float p_minY);
	void BuildCollisionTriangles(scTerrain& p_hull, int p_nx, int p_nz, float p_unused);
	void BuildCollisionMesh(scTerrain& p_hull, int p_x0, int p_z0, int p_x1, int p_z1, float p_minY);
	int GetTerrainCoverage(const Vector& p_pos, float p_radius, int& p_xMin, int& p_zMin, int& p_xMax, int& p_zMax);
	void CalcSurfaceNormal(Vector& p_out, int p_x, int p_y);   // normal at a cell
	void CreateLayerAlphaTempInf(unsigned char** p_out);                      // 0x4c9370
	void GetVertexPos(int p_x, int p_y, unsigned short p_h, Vector& p_out);
	void CreateMipLevels();
	sTerrainTile* GetGridInfo(int p_x, int p_y);
	void CreateMipEdges();
	void SetupMipDists();
	void SetupDynamicMipDists();
	sTerrainPoint* GetHeightmapPoint(int p_x, int p_y) const;
	sTerrainTile* GetHeightMapGrid(int p_x, int p_y) const;
	void GetSurfacePropsCoverage(int p_xMin, int p_zMin, int p_xMax, int p_zMax, sSurface& p_out);
	void GetSurfaceProps(cTGABitmap* p_image, int p_index, int p_value);
	void ApplyOffsetHeights();
	void GetTerrainHoles();
	void ReadTerrainData();
	void CreateGridInfo(unsigned char** p_levels);
	void CreateMip4Accels(class cFile* p_file);
	void GetGridVertices(cSourceVertexBuffer* p_out, int p_level, int p_x, int p_y, int& p_width, int& p_height); // grid vertices of a tile
	virtual void GetSurfacePropsAtPos(sSurface& p_out, const Vector& p_pos, float p_radius); // 0x4cb6d0: the surface under a sphere (cAtomPhysics slot 3)
	void WriteTerrainData();
	void eWriteDataToDisk(int p_a);
	void eInitEditorData();
	int DataFileExists();

	sFileName m_dir;                  // 0xb4
	int m_numTexLayers;               // 0x134 number of texture layers (name from the "NumTexLayers < 1" check)
	Vector m_scale;                   // 0x138 grid cell size (x, height unit, z)
	Vector m_invScale;                // 0x144 1 / m_scale per axis. UNSURE-NAME
	Vector m_baseScale;               // 0x150 m_scale before the height scale. UNSURE-NAME
	int m_width;                      // 0x15c
	int m_height;                     // 0x160
	float m_unk0x164;                 // 0x164 offset of the grid origin PS2? CornerPoints
	float m_unk0x168;                 // 0x168
	int m_unk0x16c;                   // 0x16c lowest height (bounds)
	int m_unk0x170;                   // 0x170 highest height (bounds)
	int m_rotated;                    // 0x174 the terrain is rotated in the world
	Vector m_origin;                   // 0x178 corner of the map in the world
	Vector m_offset;                   // 0x184 half the map size
	Matrix m_matrix;               // 0x190 inverse rotation
	float m_unk0x1b4;                 // 0x1b4 1 / tile width
	float m_unk0x1b8;                 // 0x1b8 1 / tile height
	int m_tilesX;                     // 0x1bc
	int m_tilesY;                     // 0x1c0
	int m_tileCount;                  // 0x1c4
	int m_tileW;                      // 0x1c8 cells per tile along x
	int m_tileH;                      // 0x1cc
	sTerrainTile* m_tiles;            // 0x1d0
	int m_unk0x1d4;                   // 0x1d4
	int m_unk0x1d8;                   // 0x1d8 PS2? TerrainHoles
	float m_unk0x1dc[4];              // 0x1dc
	float m_unk0x1ec;                 // 0x1ec
	float m_unk0x1f0;                 // 0x1f0
	float m_unk0x1f4;                 // 0x1f4
	sTerrainMeshSlot m_meshes[0x100];     // 0x1f8
	float m_unk0x49f8[4];             // 0x49f8 copied from the description; texture u0, v0, u1, v1 (RenderTerrain)
	cRenderGroup* m_unk0x4a08;          // 0x4a08
	int m_unk0x4a0c;                  // 0x4a0c renderer handle
	int m_unk0x4a10;                  // 0x4a10 renderer handle
	int m_unk0x4a14;                  // 0x4a14
	int m_layerIds[16];               // 0x4a18 renderer handles, one per texture layer
	int m_unk0x4a58;                  // 0x4a58 renderer handle
	sMaterialParams m_material;      // 0x4a5c
	sTerrainPoint* GetPoint(int p_x, int p_y) { return &m_points[p_y * m_width + p_x]; } // op64 (terrain2.cpp). UNSURE-NAME
	sTerrainPoint* m_points;          // 0x4a78
	sTerrainTile** m_textureOrder;    // 0x4a7c tiles sorted by texture layers ("Texture ordering for terrain"). UNSURE-NAME
	cUnk0x4fa8f0* m_unk0x4a80;        // 0x4a80 collision shell
	sTerrainFreed* m_unk0x4a84;       // 0x4a84
	unsigned short* m_unk0x4a88;      // 0x4a88
	short* m_unk0x4a8c;               // 0x4a8c
	int m_surfacePropsCoverage[16];              // 0x4a90
	int m_unk0x4ad0;                  // 0x4ad0
	int m_unk0x4ad4;                  // 0x4ad4
	int m_unk0x4ad8;                  // 0x4ad8
	int m_unk0x4adc;                  // 0x4adc
	int m_unk0x4ae0;                  // 0x4ae0
	void* m_unk0x4ae4;                // 0x4ae4

	int m_numEdgeMips;                // 0x4ae8 mip levels with edge data (CreateMipEdges). UNSURE-NAME
	int m_numMips;                    // 0x4aec mip levels (CreateMipLevels). UNSURE-NAME
	int RayOccludedWorld(const Vector& p_from, const Vector& p_to, float& p_t, Vector& p_point, Vector& p_normal); // PS2, unreferenced (no PC code) (hdr29)
	void eCreateOcclusion(); // PS2, unreferenced (no PC code) (hdr29)
	void eGetClosestPoint(const Vector& p_pos, int& p_x, int& p_z); // PS2, unreferenced (no PC code) (hdr29)
	void eGetHeight(int p_x, int p_z, unsigned short& p_height); // PS2, unreferenced (no PC code) (hdr29)
	void eGetVertPosition(int p_x, int p_z, Vector& p_pos); // PS2, unreferenced (no PC code) (hdr29)
	void eResetOffsetFlags(); // PS2, unreferenced (no PC code) (hdr29)
	void eSetHeight(int p_x, int p_z, const unsigned short& p_height); // PS2, unreferenced (no PC code) (hdr29)
	void eSetOffset(int p_x, int p_z, short p_offset); // PS2, unreferenced (no PC code) (hdr29)
	void eSetVertPosition(int p_x, int p_z, const Vector& p_pos); // PS2, unreferenced (no PC code) (hdr29)
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
};

// FUNCTION: LEGORACERS2 0x4c81b0
inline cObject* cRegisterTerrain2::MakeGameObj(int p_unused, void* p_desc)
{
	return new cTerrain2((sInitTerrain2*) p_desc);
}

#endif // TERRAIN2_H
