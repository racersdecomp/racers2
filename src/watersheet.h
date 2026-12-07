#ifndef WATERSHEET_H
#define WATERSHEET_H

#include "model.h"
#include "name.h"
#include "objectlist.h"
#include "objflags.h"

extern char g_unk0x553888[]; // 0x80 bytes, empty name

// Unit 0x4f6f50 - 0x4f8450. A grid of water drawn as one mesh; the heights are simulated on the
// CPU (FUN_004f7c90 is the wave equation step). The names are guesses from the factory string
// "cWaterSheet" at 0x54b944 and the behaviour.

// Head of the description: flags 0, name "NoName", parent "" (the constructor is inline in the
// original: it copies the pieces).
struct sWaterSheetDescHead {
	sWaterSheetDescHead(const sObjectFlags& p_flags, const String24& p_name, const String24& p_parentName)
		: m_flags(p_flags), m_name(p_name), m_parentName(p_parentName)
	{
	}

	sObjectFlags m_flags; // 0x00
	String24 m_name;       // 0x04
	String24 m_parentName; // 0x1c
};

// Description of a water sheet, 0x1d4 bytes; the object keeps a copy of it at +0xd4.
// SIZE 0x1d4
struct sWaterSheetDesc {
	sWaterSheetDesc()
		: m_head(sObjectFlags(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), String24("NoName"), String24(g_unk0x553888))
	{
	}

	sWaterSheetDescHead m_head; // 0x00
	sFileName m_unk0x34;  // 0x34 the texture (the first layer)
	sFileName m_unk0xb4;  // 0xb4 the second texture (reflection?), empty = none
	Vector m_pos;      // 0x134
	Quaternion m_rot;      // 0x140
	int m_unk0x150;   // 0x150 grid width (log2 + 3 after construction: then 1 << that)
	int m_unk0x154;   // 0x154 grid height
	float m_unk0x158; // 0x158
	float m_unk0x15c; // 0x15c
	float m_unk0x160; // 0x160
	float m_unk0x164; // 0x164
	float m_unk0x168; // 0x168 strength of a drop
	int m_unk0x16c;   // 0x16c interval of the drops, 0 = none
	float m_unk0x170; // 0x170 damping
	sMaterialInfo m_material; // 0x174 (ambient 0x184 - 0x18c, opacity 0x1b8, blend flag 0x1bc)
	float m_unk0x1cc; // 0x1cc
	float m_unk0x1d0; // 0x1d0
};

// The description as the editor stores it: the same 0x194 bytes copied and the fields moved.
// SIZE 0x194
struct sWaterSheetFileRec {
	int m_w[0x65];
};

// Height and velocity of one grid point.
struct sWaterSheetSample {
	float m_unk0x00; // 0x00 height
	float m_unk0x04; // 0x04 velocity
};

// SIZE 0x3a8
// VTABLE: LEGORACERS2 0x5370f4
class cWaterSheet : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cWaterSheet(sObjectDesc* p_desc); // 0x4f6f70, out of line
	~cWaterSheet();                   // 0x4f71e0 (0x4f71c0 is the scalar deleting destructor)

	virtual void InitialiseObject();                  // 0x4f71f0 
	virtual int UpdateObject(float p_time);         // VTable0x18: 0x4f78b0 
	virtual void ShutDownObject();                  // 0x4f75c0
	virtual void Render();                 // 0x4f8050
	virtual void RenderDirectly(int p_a);             // VTable0x34: 0x4f81d0

	void Drop();                                                       // stub
	// One wave step of one cell. Inline: expanded at the first five sites of VTable0x18, called at the rest.
	// FUNCTION: LEGORACERS2 0x4f7c90
	void FUN_004f7c90(int p_a, int p_b, int p_c, int p_d, int p_e, int p_f)
	{
		int row = p_b << m_unk0x7c;
		float t = m_unk0xb8[(p_e << m_unk0x7c) + p_a].m_unk0x00 + m_unk0xb8[(p_f << m_unk0x7c) + p_a].m_unk0x00 +
				  m_unk0xb8[row + p_c].m_unk0x00 + m_unk0xb8[row + p_d].m_unk0x00;
		sWaterSheetSample* cell = &m_unk0xb8[row + p_a];
		t = (t * 0.25f - cell->m_unk0x00) * m_desc.m_unk0x1d0 + cell->m_unk0x04;
		cell->m_unk0x04 = t;
		t *= m_desc.m_unk0x170;
		cell->m_unk0x04 = t;
		t += cell->m_unk0x00;
		m_unk0x70 += t;
	}
	// The same step for an interior cell, through a pointer (neighbours one row up / down).
	void FUN_inline_Step(sWaterSheetSample*& p_cell)
	{
		float t = p_cell[m_desc.m_unk0x150].m_unk0x00 + p_cell[-m_desc.m_unk0x150].m_unk0x00 + p_cell[-1].m_unk0x00 +
				  p_cell[1].m_unk0x00;
		t = (t * 0.25f - p_cell->m_unk0x00) * m_desc.m_unk0x1d0 + p_cell->m_unk0x04;
		p_cell->m_unk0x04 = t;
		t *= m_desc.m_unk0x170;
		p_cell->m_unk0x04 = t;
		t += p_cell->m_unk0x00;
		m_unk0x70 += t;
		p_cell++;
	}
	void UpdateVertexBuffer();                                                       // stub
	int GetZOrder();

	float m_unk0x58;  // 0x58
	float m_unk0x5c;  // 0x5c
	float m_unk0x60;  // 0x60
	float m_unk0x64;  // 0x64
	float m_unk0x68;  // 0x68
	float m_unk0x6c;  // 0x6c
	float m_unk0x70;  // 0x70
	int m_unk0x74;    // 0x74
	int m_unk0x78;    // 0x78
	int m_unk0x7c;    // 0x7c
	int m_unk0x80;    // 0x80
	int m_unk0x84[4]; // 0x84
	int m_unk0x94[4]; // 0x94
	int m_unk0xa4;    // 0xa4
	int m_unk0xa8;    // 0xa8
	int m_unk0xac;    // 0xac
	int m_unk0xb0;    // 0xb0
	int m_unk0xb4;    // 0xb4
	sWaterSheetSample* m_unk0xb8;      // 0xb8
	cIndexBufferView* m_unk0xbc[4];    // 0xbc index buffers, one per level of detail
	cVertexBufferView* m_unk0xcc;      // 0xcc
	cRenderGroup* m_unk0xd0;        // 0xd0
	sWaterSheetDesc m_desc;            // 0xd4
	unsigned char m_unk0x2a8[0x100];   // 0x2a8
};

// The description as the editor stores it (0x194 bytes): the same head and texture names, the
// other fields in another order, the material as its parameter block.
// SIZE 0x194
struct sWaterSheetFile {
	char m_head[0x34];        // 0x00
	sFileName m_unk0x34;      // 0x34
	sFileName m_unk0xb4;      // 0xb4
	Vector m_pos;              // 0x134
	int m_unk0x140;           // 0x140
	float m_unk0x144;         // 0x144
	float m_unk0x148;         // 0x148
	int m_unk0x14c;           // 0x14c
	float m_unk0x150;         // 0x150
	sMaterialParams m_params; // 0x154
	float m_unk0x170;         // 0x170
	float m_unk0x174;         // 0x174
	Quaternion m_rot;              // 0x178
	float m_unk0x188;         // 0x188
	int m_unk0x18c;           // 0x18c
	float m_unk0x190;         // 0x190
};

// VTABLE: LEGORACERS2 0x537148
class cRegisterWaterSheet : public cObjectFactory {
public:
	cRegisterWaterSheet(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4f8290
	virtual cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cWaterSheet(p_desc); }
	// FUNCTION: LEGORACERS2 0x49a730 FOLDED
	virtual int GetVersionNum() { return 2; }                            // 0x49a730
	// FUNCTION: LEGORACERS2 0x4f82c0
	virtual int ConvertInitDataToNewFormat(void* p_descV, int* p_size, int p_mode, unsigned int p_avail) // slot 3: convert an editor record
	{
		sWaterSheetDesc* p_desc = (sWaterSheetDesc*) p_descV;
		if (p_mode != 1 || p_avail < 0x1d4) {
			return 0;
		}

		*p_size = 0x1d4;
		sWaterSheetFile rec = *(sWaterSheetFile*) p_desc;
		p_desc->m_unk0x16c = rec.m_unk0x14c;
		p_desc->m_unk0x34 = rec.m_unk0x34;
		p_desc->m_unk0x160 = rec.m_unk0x188;
		p_desc->m_unk0x164 = rec.m_unk0x188;
		p_desc->m_unk0x150 = rec.m_unk0x140;
		p_desc->m_unk0x154 = rec.m_unk0x18c;
		p_desc->m_material.Convert(rec.m_params);
		p_desc->m_rot = rec.m_rot;
		p_desc->m_pos = rec.m_pos;
		p_desc->m_unk0x1d0 = rec.m_unk0x174;
		p_desc->m_unk0x1cc = rec.m_unk0x170;
		p_desc->m_unk0xb4 = rec.m_unk0xb4;
		p_desc->m_unk0x170 = rec.m_unk0x150;
		p_desc->m_unk0x168 = rec.m_unk0x148;
		p_desc->m_unk0x158 = rec.m_unk0x144;
		p_desc->m_unk0x15c = rec.m_unk0x190;
		return 1;
	}
};

#endif // WATERSHEET_H
