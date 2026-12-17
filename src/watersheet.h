#ifndef WATERSHEET_H
#define WATERSHEET_H

#include "model.h"
#include "name.h"
#include "objectlist.h"
#include "objflags.h"
#include "objectfactory.h"

// Unit 0x4f6f50 - 0x4f8450. A grid of water drawn as one mesh; the heights are simulated on the
// CPU (StepCell is the wave equation step). Member names marked UNSURE-NAME are from behaviour.

// Description of a water sheet; the object keeps its own copy (m_desc).
// SIZE 0x1d4
struct sInitWaterSheet : public sInitCObject {
	sInitWaterSheet()
		: sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName))
	{
	}

	sFileName m_textureName;       // 0x34 first texture layer. UNSURE-NAME
	sFileName m_secondTextureName; // 0xb4 second layer, empty = none. UNSURE-NAME
	Vector m_pos;      // 0x134
	Quaternion m_rot;      // 0x140
	int m_gridW;   // 0x150 loaded as log2(width) - 3; the constructor turns it into the width
	int m_gridH;   // 0x154 likewise; the constructor stores height + 1
	float m_sizeX; // 0x158
	float m_sizeZ; // 0x15c
	float m_uScale; // 0x160
	float m_vScale; // 0x164
	float m_dropStrength; // 0x168 strength of a drop
	int m_dropInterval;   // 0x16c interval of the drops, 0 = none
	float m_damping; // 0x170 damping
	sMaterialInfo m_material; // 0x174 (ambient 0x184 - 0x18c, opacity 0x1b8, blend flag 0x1bc)
	float m_reflectStrength; // 0x1cc
	float m_waveSpeed; // 0x1d0
};

// Plain 0x194-byte block, the size of the editor record.
// SIZE 0x194
struct sWaterSheetFileRec {
	int m_w[0x65];
};

// Height and velocity of one grid point.
struct sWaterSheetSample {
	float m_height;   // 0x00 UNSURE-NAME
	float m_velocity; // 0x04 UNSURE-NAME
};

// SIZE 0x3a8
// VTABLE: LEGORACERS2 0x5370f4
class cWaterSheet : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cWaterSheet(sInitWaterSheet* p_desc); // 0x4f6f70, out of line (PS2 cWaterSheet(sInitWaterSheet*), HIGH)
	~cWaterSheet();                   // 0x4f71e0 (0x4f71c0 is the scalar deleting destructor)

	virtual void InitialiseObject();                  // 0x4f71f0 
	virtual int UpdateObject(float p_time);         // VTable0x18: 0x4f78b0 
	virtual void ShutDownObject();                  // 0x4f75c0
	virtual void Render();                 // 0x4f8050
	virtual void RenderDirectly(void* p_a);             // VTable0x34: 0x4f81d0

	void Drop(); // pushes a 3x3 patch near one edge down
	// One wave step of cell (column, row) with its four neighbour columns / rows. UpdateObject
	// expands it at the first five sites and calls the out-of-line copy at the rest. UNSURE-NAME
	// FUNCTION: LEGORACERS2 0x4f7c90
	void StepCell(int p_a, int p_b, int p_c, int p_d, int p_e, int p_f)
	{
		int row = p_b << m_rowShift;
		float t = m_samples[(p_e << m_rowShift) + p_a].m_height + m_samples[(p_f << m_rowShift) + p_a].m_height +
				  m_samples[row + p_c].m_height + m_samples[row + p_d].m_height;
		sWaterSheetSample* cell = &m_samples[row + p_a];
		t = (t * 0.25f - cell->m_height) * m_desc.m_waveSpeed + cell->m_velocity;
		cell->m_velocity = t;
		t *= m_desc.m_damping;
		cell->m_velocity = t;
		t += cell->m_height;
		m_averageHeight += t;
	}
	// The same step for an interior cell, through a pointer (neighbours one row up / down).
	void FUN_inline_Step(sWaterSheetSample*& p_cell)
	{
		float t = p_cell[m_desc.m_gridW].m_height + p_cell[-m_desc.m_gridW].m_height + p_cell[-1].m_height +
				  p_cell[1].m_height;
		t = (t * 0.25f - p_cell->m_height) * m_desc.m_waveSpeed + p_cell->m_velocity;
		p_cell->m_velocity = t;
		t *= m_desc.m_damping;
		p_cell->m_velocity = t;
		t += p_cell->m_height;
		m_averageHeight += t;
		p_cell++;
	}
	void UpdateVertexBuffer(); // rebuilds positions, normals, alpha and UVs for m_lod
	int GetZOrder();

	float m_sheetSizeX;                // 0x58 UNSURE-NAME
	float m_sheetSizeZ;                // 0x5c UNSURE-NAME
	float m_unk0x60;                   // 0x60 U scale over X size, never read
	float m_unk0x64;                   // 0x64 V scale over Z size, never read
	float m_radius;                    // 0x68 bounding sphere. UNSURE-NAME
	float m_gridAspect;                // 0x6c width / height, picks the edge for drops. UNSURE-NAME
	float m_averageHeight;             // 0x70 subtracted from every sample after a step. UNSURE-NAME
	int m_numSamples;                  // 0x74 UNSURE-NAME
	int m_columnMask;                  // 0x78 width - 1, wraps the column index. UNSURE-NAME
	int m_rowShift;                    // 0x7c log2 of the width. UNSURE-NAME
	int m_dropCounter;                 // 0x80 steps since the last drop. UNSURE-NAME
	int m_numIndices[4];               // 0x84 per level of detail. UNSURE-NAME
	int m_numVertices[4];              // 0x94 per level of detail. UNSURE-NAME
	int m_lod;                         // 0xa4 level the vertices are built for, -1 = rebuild. UNSURE-NAME
	int m_materialId;                  // 0xa8 UNSURE-NAME
	int m_textureId;                   // 0xac UNSURE-NAME
	int m_secondTextureId;             // 0xb0 UNSURE-NAME
	int m_needsUpdate;                 // 0xb4 set when drawn; only then is the next step run. UNSURE-NAME
	sWaterSheetSample* m_samples;      // 0xb8 UNSURE-NAME
	cPrimitiveBuffer* m_indexBuffers[4]; // 0xbc one per level of detail. UNSURE-NAME
	cVertexBuffer* m_vertexBuffer;     // 0xcc UNSURE-NAME
	cRenderGroup* m_renderGroup;       // 0xd0 UNSURE-NAME
	sInitWaterSheet m_desc;            // 0xd4
	unsigned char m_alphaTable[0x100]; // 0x2a8 vertex alpha, indexed by the normal's Y * 255. UNSURE-NAME
	int GetObjectSize(); // no PC body; absent from PS2 function list (cWaterSheet has no GetObjectSize there); unreferenced, kept as the slot-20 placeholder
};

// The description as the editor stores it: the same head and texture names, the other fields in
// another order, the material as its parameter block. Field names follow the fields they convert to
// (UNSURE-NAME).
// SIZE 0x194
struct sWaterSheetFile {
	char m_head[0x34];        // 0x00
	sFileName m_textureName;      // 0x34
	sFileName m_secondTextureName;      // 0xb4
	Vector m_pos;              // 0x134
	int m_gridW;           // 0x140
	float m_sizeX;         // 0x144
	float m_dropStrength;         // 0x148
	int m_dropInterval;           // 0x14c
	float m_damping;         // 0x150
	sMaterialParams m_params; // 0x154
	float m_reflectStrength;         // 0x170
	float m_waveSpeed;         // 0x174
	Quaternion m_rot;              // 0x178
	float m_uvScale;         // 0x188
	int m_gridH;           // 0x18c
	float m_sizeZ;         // 0x190
};

// VTABLE: LEGORACERS2 0x537148
class cRegisterWaterSheet : public cObjectFactory {
public:
	cRegisterWaterSheet(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4f8290
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) { return new cWaterSheet((sInitWaterSheet*) p_desc); }
	// FUNCTION: LEGORACERS2 0x49a730 FOLDED
	virtual int GetVersionNum() { return 2; }                            // 0x49a730
	// FUNCTION: LEGORACERS2 0x4f82c0
	virtual int ConvertInitDataToNewFormat(void* p_descV, unsigned int& p_size, int p_mode, unsigned int p_avail) // slot 3: convert an editor record
	{
		sInitWaterSheet* p_desc = (sInitWaterSheet*) p_descV;
		if (p_mode != 1 || p_avail < 0x1d4) {
			return 0;
		}

		p_size = 0x1d4;
		sWaterSheetFile rec = *(sWaterSheetFile*) p_desc;
		p_desc->m_dropInterval = rec.m_dropInterval;
		p_desc->m_textureName = rec.m_textureName;
		p_desc->m_uScale = rec.m_uvScale;
		p_desc->m_vScale = rec.m_uvScale;
		p_desc->m_gridW = rec.m_gridW;
		p_desc->m_gridH = rec.m_gridH;
		p_desc->m_material.Convert(rec.m_params);
		p_desc->m_rot = rec.m_rot;
		p_desc->m_pos = rec.m_pos;
		p_desc->m_waveSpeed = rec.m_waveSpeed;
		p_desc->m_reflectStrength = rec.m_reflectStrength;
		p_desc->m_secondTextureName = rec.m_secondTextureName;
		p_desc->m_damping = rec.m_damping;
		p_desc->m_dropStrength = rec.m_dropStrength;
		p_desc->m_sizeX = rec.m_sizeX;
		p_desc->m_sizeZ = rec.m_sizeZ;
		return 1;
	}
};

extern cObjectFactory* pRegisterWaterSheet;

#endif // WATERSHEET_H
