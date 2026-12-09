#ifndef RENDERSTATE_H
#define RENDERSTATE_H

// Render-state lists built for each material by the large material builders 0x4e2850 / 0x4e4fd0.
// These are the tail of the compilation unit that starts at 0x4e1930 (see renderstate.cpp).
// All struct and class names here are guesses.

// One Direct3D 8 state assignment. The values stored by 0x4e4fd0 are unmistakably D3DRENDERSTATETYPE
// (27 ALPHABLENDENABLE, 15 ALPHATESTENABLE, 19 SRCBLEND, 20 DESTBLEND) for type 0 and
// D3DTEXTURESTAGESTATETYPE (1 COLOROP, 2 COLORARG1, 4 ALPHAOP, 18 MIPFILTER, 24
// TEXTURETRANSFORMFLAGS ...) for type 1.
// The m_type values 2 - 6 of a computed render state (sRenderPass::FUN_004e2160): 2 and 3 read cDisplay::FUN_004dff90 /
// FUN_004dffa0, 4 = the alpha of cDisplay::m_unk0x24538 as the top byte, 5 = that alpha scaled by cDisplay::m_unk0xc7a2c,
// 6 = scaled by 1 - m_unk0xc7a2c. Names are ours.
enum eRenderStateSource {
	c_renderStateSource2 = 2,
	c_renderStateSource3 = 3,
	c_renderStateAlpha = 4,
	c_renderStateAlphaScaled = 5,
	c_renderStateAlphaInvScaled = 6
};

// SIZE 0x10
struct sRenderState {
	sRenderState() : m_type(7) {} // the state of a fresh list node (0x4abea0)
	// Inline in the original; out of line (COMDAT) where the inliner's budget ran out in the material builders.
	// FUNCTION: LEGORACERS2 0x4e4e60
	sRenderState(int p_state, int p_value) // render state
	{
		m_type = 0;
		m_state = p_state;
		m_value = p_value;
	}

	// FUNCTION: LEGORACERS2 0x4e4e80
	sRenderState(int p_state, int p_value, int p_stage) // texture stage state
	{
		m_type = 1;
		m_state = p_state;
		m_value = p_value;
		m_stage = p_stage;
	}

	// A render state whose value is computed when the pass is applied (sRenderPass::FUN_004e2160; see
	// eRenderStateSource). m_value is not stored. Small enough to stay inline after the builders' inliner budget
	// ran out.
	sRenderState(eRenderStateSource p_source, int p_state)
	{
		m_type = p_source;
		m_state = p_state;
	}

	~sRenderState() {} // see renderstate.cpp: the static arrays of 0x4e2850 / 0x4e4fd0 register atexit destructors

	int m_type;  // 0x00 0 = render state, 1 = texture stage state
	int m_state; // 0x04
	int m_value; // 0x08
	int m_stage; // 0x0c texture stage, type 1 only
};

// SIZE 0x14
struct sRenderStateNode {
	// Inline; the out-of-line copy is the element constructor of the material list's node array (iterator).
	// FUNCTION: LEGORACERS2 0x4abea0
	sRenderStateNode() {}

	sRenderState m_state;     // 0x00
	sRenderStateNode* m_next; // 0x10
};

struct sTexSet;

// SIZE 0x30
struct sRenderPass {
	// Inline in the original (out of line where the budget ran out).
	// FUNCTION: LEGORACERS2 0x4e4ea0
	void FUN_004e4ea0(int p_value, int p_index)
	{
		m_unk0x00[p_index] = p_value;
		if (m_maxIndex < p_index) {
			m_maxIndex = p_index;
		}
	}

	void FUN_004e5e70(sRenderStateNode* p_node, int p_stage, int p_state, int p_value);
	void FUN_004e5ea0(sRenderStateNode* p_node); // push front
	void FUN_004e2490();                         // sets the value of every MIPFILTER (0x12) texture stage state to 1
	int FUN_004e2160(sTexSet* p_tex);     // applies the pass to the display

	int m_unk0x00[8];          // 0x00 -1 when unused; index = texture stage, value = texture slot id of the material
	sRenderStateNode* m_head;  // 0x20
	int m_unk0x24;             // 0x24
	int m_maxIndex;            // 0x28 highest index of m_unk0x00 that was set
	int m_unk0x2c;             // 0x2c returned by FUN_004e2160
};

// SIZE 0xc4
struct sMaterial {
	sMaterial(); // 0x4abeb0: called by the display constructor

	sRenderPass m_passes[4]; // 0x00
	int m_numPasses;         // 0xc0
};

// One texture of a material description (the sTextureRef at its start is what cDisplay::FUN_004dfb60 reads).
// SIZE 0x08
struct sTexEntry {
	inline sTexEntry& FUN_004e2730(const sTexEntry& p_other); // copy (renderstate.cpp)

	int m_id;                    // 0x00 texture kind (bit number in the mask)
	short m_index;               // 0x04 texture index or -1
	signed char m_flags6;        // 0x06 low nibble and high nibble go to the texcoord index (stage state 0xb)
	unsigned char m_flags7;      // 0x07 address mode bits (stage states 0xd / 0xe)
};

// The part of the material description at +0x14.
struct sTexSet {
	inline void FUN_004e2750(unsigned int p_id);      // remove the entry with this id and clear its mask bit
	inline void FUN_inline_KeepKinds(unsigned int p_mask); // remove every entry whose kind is not in the mask
	sTexEntry* FUN_004dede0(int p_id);    // entry of that kind, or 0 (displayrender.cpp)

	unsigned int m_mask;         // 0x00 material id: set of texture kinds (bit n = kind n); also indexes cMaterialList::m_index
	short m_count;               // 0x04 number of entries
	short m_unk0x06;             // 0x06
	sTexEntry m_entries[8];      // 0x08
};

// Description passed to the material builders. The first part is a draw call (see cDisplay's sDrawCall).
class cRenderSource;
struct sMaterialDesc {
	char m_unk0x00[0x0c];        // 0x00
	cRenderSource* m_source;     // 0x0c vertex source used by the validation draw
	int m_unk0x10;               // 0x10
	sTexSet m_tex;               // 0x14
};

// Entry of the tier table at 0x3490.
struct sMaterialTier {
	int m_enabled;   // 0x00
	int m_priority;  // 0x04
};

// Entry of the texture stage setups at 0x34e0.
struct sMaterialSlot {
	int m_op1;       // 0x00 D3DTEXTUREOP that has to be supported
	int m_a;         // 0x04
	int m_b;         // 0x08
	int m_op2;       // 0x0c second D3DTEXTUREOP that has to be supported
	int m_c;         // 0x10
	int m_d;         // 0x14
	int m_e;         // 0x18
};

// Owner of the material builders: the object returned by 0x4e27c0 is one of m_materials.
// Lives at offset 0x25148 of cDisplay.
// SIZE 0x3620
class cMaterialList {
public:
	// The counts are stored in member declaration order, before m_unk0x35f8's constructor (0x479490):
	// init-list form (inl2; 0x4ab9e0).
	cMaterialList() : m_numMaterials(0), m_numNodes(0) {}

	void FUN_004e1960();           // initialises the index table and the capability tables
	unsigned int FUN_004e1c30(unsigned int p_mask); // drops the best supported tier from the mask
	int FUN_004e1c80(int p_type);  // is the texture operation supported by the current adapter
	int FUN_004e1dd0(int p_slot);
	int FUN_004e1e20(sTexSet* p_tex, int p_pass);
	sMaterial* FUN_004e24c0(int p_id);
	sMaterial* FUN_004e27c0(int p_id);
	int FUN_004e2850(sMaterialDesc* p_desc, int p_nvidia);
	int FUN_004e4fd0(sMaterialDesc* p_desc, int p_nvidia);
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
	sMaterialTier m_tiers[10];       // 0x3490
	sMaterialSlot m_slots[9];        // 0x34e0
	char m_unk0x35dc[0x35f8 - 0x35dc]; // 0x35dc
	sModelMeshLayers m_unk0x35f8;    // 0x35f8 (its constructor 0x479490 is called from cDisplay's)
};

#endif // RENDERSTATE_H
