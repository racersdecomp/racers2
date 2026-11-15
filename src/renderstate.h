#ifndef RENDERSTATE_H
#define RENDERSTATE_H

// Render-state lists built for each material by the large material builders 0x4e2850 / 0x4e4fd0.
// These are the tail of the compilation unit that starts at 0x4e1930 (see renderstate.cpp).
// All struct and class names here are guesses.

// One Direct3D 8 state assignment. The values stored by 0x4e4fd0 are unmistakably D3DRENDERSTATETYPE
// (27 ALPHABLENDENABLE, 15 ALPHATESTENABLE, 19 SRCBLEND, 20 DESTBLEND) for type 0 and
// D3DTEXTURESTAGESTATETYPE (1 COLOROP, 2 COLORARG1, 4 ALPHAOP, 18 MIPFILTER, 24
// TEXTURETRANSFORMFLAGS ...) for type 1.
// SIZE 0x10
struct sRenderState {
	sRenderState(int p_state, int p_value);              // 0x4e4e60: render state
	sRenderState(int p_state, int p_value, int p_stage); // 0x4e4e80: texture stage state
	~sRenderState() {} // see renderstate.cpp: the static arrays of 0x4e2850 / 0x4e4fd0 register atexit destructors

	int m_type;  // 0x00 0 = render state, 1 = texture stage state
	int m_state; // 0x04
	int m_value; // 0x08
	int m_stage; // 0x0c texture stage, type 1 only
};

// SIZE 0x14
struct sRenderStateNode {
	sRenderStateNode* FUN_004abea0(); // 0x4abea0: default state, called by the display constructor

	sRenderState m_state;     // 0x00
	sRenderStateNode* m_next; // 0x10
};

// SIZE 0x30
struct sRenderPass {
	void FUN_004e4ea0(int p_value, int p_index);
	void FUN_004e5e70(sRenderStateNode* p_node, int p_stage, int p_state, int p_value);
	void FUN_004e5ea0(sRenderStateNode* p_node); // push front

	int m_unk0x00[8];          // 0x00 -1 when unused
	sRenderStateNode* m_head;  // 0x20
	int m_unk0x24;             // 0x24
	int m_maxIndex;            // 0x28 highest index of m_unk0x00 that was set
	int m_unk0x2c;             // 0x2c
};

// SIZE 0xc4
struct sMaterial {
	sMaterial* FUN_004abeb0(); // 0x4abeb0: called by the display constructor

	sRenderPass m_passes[4]; // 0x00
	int m_numPasses;         // 0xc0
};

// Description passed to the material builders.
struct sMaterialDesc {
	char m_unk0x00[0x14]; // 0x00
	int m_id;             // 0x14 flags / material type; also indexes cMaterialList::m_index
};

// Owner of the material builders: the object returned by 0x4e27c0 is one of m_materials.
// Lives at offset 0x25148 of the class with vtable 0x535554.
// SIZE 0x3490
class cMaterialList {
public:
	void FUN_004e1960(); // not in this file
	int FUN_004e1c80(int p_type); // not in this file
	sMaterial* FUN_004e27c0(int p_id); // not in this file
	int FUN_004e4fd0(sMaterialDesc* p_desc, int p_unk);
	void FUN_004e5eb0(sMaterial* p_material, int p_pass, const sRenderState* p_states, int p_count);
	int FUN_004e5f30(sMaterial* p_material, sMaterialDesc* p_desc, int p_flag);
	void FUN_004e6360(int p_id, int p_other);

	sMaterial m_materials[32];       // 0x0000
	sRenderStateNode m_nodes[256];   // 0x1880
	unsigned char m_index[0x800];    // 0x2c80 id -> material, 0xff when none
	int m_numMaterials;              // 0x3480
	int m_numNodes;                  // 0x3484
	int m_savedNumMaterials;         // 0x3488
	int m_savedNumNodes;             // 0x348c
};

// The global at 0x58b140 (renderer / device?).
class cUnk0x58b140 {
public:
	int FUN_004e5f90(sMaterial* p_material, sMaterialDesc* p_desc, int p_flag);
};

// Class with vtable 0x535554 (37 slots); only its member at 0x25148 is used here.
class cUnk0x535554 {
public:
	int FUN_004e6380();

	char m_unk0x00[0x25148];         // 0x00000
	cMaterialList m_materialList;    // 0x25148
};

extern cUnk0x58b140 g_unk0x58b140;

#endif // RENDERSTATE_H
