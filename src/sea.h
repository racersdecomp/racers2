#ifndef SEA_H
#define SEA_H

#include "objectlist.h"
#include "carbuilderwheel.h"
#include "model.h"
#include "terrain2.h"
#include "seaviews.h"

// Unit 0x4fdd20 - 0x4ff8f0. The boundary at 0x4ff8e0 / 0x4ff8f0 belongs to the next unit, whose
// first function is the pi initialiser of the sound unit; 0x4fdd10 / 0x4fdd20 is this unit's own.
// The "cSea" object: a flat water surface drawn as a batch of cells that follow the terrain's
// tiles. The name comes from the factory string "cSea" at 0x54b9c4 and the "Sea level testing"
// allocation tag. The names of the members are guesses from the behaviour.

// Head of the description (flags, name, parent), the same pieces as the water sheet's and the
// waterfall's heads. The constructor is inline (the original copies the pieces).
// SIZE 0x34
struct sSeaDescHead {
	sSeaDescHead(const sObjectFlags& p_flags, const String24& p_name, const String24& p_parentName)
		: m_flags(p_flags), m_name(p_name), m_parentName(p_parentName)
	{
	}

	sObjectFlags m_flags;   // 0x00
	String24 m_name;         // 0x04
	String24 m_parentName;   // 0x1c
};

// Object description, 0x15c bytes. The default constructor builds the default one ("NoName", no
// parent) the way the original does before the real description is copied over it.
// SIZE 0x15c
struct sSeaDesc : public sSeaDescHead {
	sSeaDesc()
		: sSeaDescHead(sObjectFlags(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), String24("NoName"), String24(g_unk0x553888))
	{
	}

	String24 m_terrainName;  // 0x34 the terrain object whose tiles the sea follows
	sFileName m_texture;    // 0x4c
	sFileName m_texture2;   // 0xcc optional second texture
	float m_level;          // 0x14c height of the water
	float m_depth;          // 0x150 amplitude of the waves, also the depth below the level
	float m_border;         // 0x154 size of the skirt around the terrain
	unsigned char m_colour[4]; // 0x158 r, g, b, a
};

// A point or a size in the xz plane, 8 bytes (CreateRequiredGrids builds them as temporaries and copies
// them into the cells whole).
struct sSeaVec2 {
	sSeaVec2() {}
	sSeaVec2(float p_x, float p_z) : m_x(p_x), m_z(p_z) {}

	sSeaVec2& operator*=(float p_scale)
	{
		m_x *= p_scale;
		m_z *= p_scale;
		return *this;
	}

	sSeaVec2& operator-=(const sSeaVec2& p_other)
	{
		m_x -= p_other.m_x;
		m_z -= p_other.m_z;
		return *this;
	}

	float m_x; // 0x00
	float m_z; // 0x04
};

// One cell of the sea, 0x20 bytes: a rectangle in the xz plane that is drawn as a small grid.
// The empty constructor: the original's `new sSeaCell[n]` keeps the (dead) count of the emptied
// constructor loop.
// SIZE 0x20
struct sSeaCell {
	sSeaCell() {}

	sSeaVec2 m_pos;             // 0x00 x, z
	sSeaVec2 m_size;            // 0x08 width, depth
	float m_u;                  // 0x10
	float m_v;                  // 0x14
	signed char m_tileX;        // 0x18
	signed char m_tileY;        // 0x19
	signed char m_type;         // 0x1a 0 = inner, 1 = edge, 2 = skirt
	unsigned char m_flags;      // 0x1b bit 4 = blend with the terrain height, bit 5 = may be hidden by the terrain
	unsigned char m_colour[4];  // 0x1c vertex alpha at the corners (skirt cells)
};

// How finely a cell is subdivided. 0x18 bytes.
// SIZE 0x18
struct sSeaGrid {
	int m_columns;      // 0x00
	int m_rows;         // 0x04
	int m_vertices;     // 0x08
	int m_indices;      // 0x0c
	float m_stepX;      // 0x10
	float m_stepY;      // 0x14
};

// The eight corner points the terrain reports for a tile (a function-local static of
// CreateRequiredGrids, with an empty destructor).
struct sSeaCorners {
	~sSeaCorners() {}

	Vector m_points[8];
};

// Description LoadMaterial of the renderer takes to create the water material: all zero except a
// flag. 0x58 bytes on the stack.
// A D3DCOLORVALUE built in place (the original assigns each colour from a temporary).
struct sSeaColourValue {
	sSeaColourValue() {}
	sSeaColourValue(float p_r, float p_g, float p_b, float p_a) : m_r(p_r), m_g(p_g), m_b(p_b), m_a(p_a) {}

	float m_r;
	float m_g;
	float m_b;
	float m_a;
};

struct sSeaMaterial {
	sSeaMaterial()
	{
		m_unk0x48 = 0;
		m_unk0x54 = 0;
		m_unk0x4c = 0;
	}

	sSeaColourValue m_diffuse;  // 0x00
	sSeaColourValue m_ambient;  // 0x10
	sSeaColourValue m_specular; // 0x20
	sSeaColourValue m_emissive; // 0x30
	float m_power;              // 0x40
	int m_unk0x44;      // 0x44
	int m_unk0x48;      // 0x48 set to 1
	char m_unk0x4c;     // 0x4c
	int m_unk0x50;      // 0x50
	int m_unk0x54;      // 0x54
};

// SIZE 0x260
// VTABLE: LEGORACERS2 0x5372b0
class cSea : public cObject {
public:
	cSea(sObjectDesc* p_desc); // 0x4fdd30, out of line

	virtual void InitialiseObject();           // 0x4fde10 initialise
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int VTable0x14() { return 0; } // 0x403910 (cObject returns 1)
	virtual int UpdateObject(float p_time);  // VTable0x18: 0x4fe3b0 update the waves
	virtual void ShutDownObject();           // 0x4fe320 shut down
	virtual void Render();           // 0x4fe440 queue for drawing
	virtual void RenderDirectly(int p_a);      // VTable0x34: 0x4fe480 draw

	void FlushVertexBatch();                   // flush the batch
	void RenderGrid(sSeaCell* p_cell);   // add a cell to the batch
	void CreateRequiredGrids();                   // find the cells

	sSeaDesc m_desc;               // 0x58
	sSeaCell* m_unk0x1b4;          // 0x1b4 cells
	int m_unk0x1b8;                // 0x1b8
	cRenderGroup* m_unk0x1bc;        // 0x1bc
	cSeaVertexBuffer* m_unk0x1c0;  // 0x1c0
	cSeaIndexBuffer* m_unk0x1c4;   // 0x1c4
	int m_unk0x1c8;                // 0x1c8 number of cells
	int m_unk0x1cc;                // 0x1cc number of inner cells
	int m_unk0x1d0;                // 0x1d0 number of edge cells
	int m_unk0x1d4;                // 0x1d4 number of skirt cells
	int m_unk0x1d8;                // 0x1d8 material
	int m_unk0x1dc;                // 0x1dc texture
	int m_unk0x1e0;                // 0x1e0 second texture
	sSeaGrid m_unk0x1e4[2];        // 0x1e4 skirt / edge grid, then inner grid
	int m_unk0x214;                // 0x214 vertices in the batch
	int m_unk0x218;                // 0x218 vertex capacity
	int m_unk0x21c;                // 0x21c indices in the batch
	int m_unk0x220;                // 0x220 index capacity
	float m_unk0x224;              // 0x224 texture scale
	float m_unk0x228;              // 0x228 terrain height scale
	float m_unk0x22c;              // 0x22c wave phase
	float m_unk0x230;              // 0x230 wave offset of the height
	float m_unk0x234;              // 0x234 fade distance
	float m_unk0x238;              // 0x238 texture scroll u
	float m_unk0x23c;              // 0x23c texture scroll v
	unsigned char m_unk0x240[4];   // 0x240 vertex colour (b, g, r, a)
	short* m_unk0x244;             // 0x244 index write pointer
	cTerrain2* m_unk0x248;         // 0x248
	int m_unk0x24c;                // 0x24c
	int m_unk0x250;                // 0x250 colour offset within a vertex
	int m_unk0x254;                // 0x254 texture coordinate offset
	int m_unk0x258;                // 0x258 vertex size
	char* m_unk0x25c;              // 0x25c vertex write pointer
};

// VTABLE: LEGORACERS2 0x537304
class cRegisterSea : public cObjectFactory {
public:
	cRegisterSea(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4ff880
	virtual cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cSea(p_desc); }
	// FUNCTION: LEGORACERS2 0x49a730 FOLDED
	virtual int GetVersionNum() { return 2; }                                                              // 0x49a730
	// FUNCTION: LEGORACERS2 0x4ff8b0
	virtual int ConvertInitDataToNewFormat(void* p_buffer, int* p_size, int p_c, unsigned int p_bufferSize)
	{
		if (p_c < 2) {
			sObjectDesc* desc = (sObjectDesc*) p_buffer;
			desc->m_parentName = ((sSeaDesc*) desc)->m_terrainName;
			return 1;
		}

		return 0;
	}
};

#endif // SEA_H
