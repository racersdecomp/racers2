// Material render-state lists and the material builders.
//
// Compilation unit: starts at 0x4e1930 (jmp thunk -> 0x4e1940, the compiler-generated dynamic
// initialiser of the unit's DOUBLE_PI) and ends at 0x4e6380; the next unit's initialiser is at
// 0x4e6390. The methods of the display class (cDisplay: 0x4e1e60 - 0x4e1fa0, 0x4e1f20 - 0x4e1f80,
// 0x4e24f0, 0x4e5f90, 0x4e6380) and of the material list that lives at cDisplay+0x25148
// (cMaterialList) are interleaved.
//
// 0x4e2850 (9639 bytes, material builder) and 0x4e4fd0 build materials from function-local static
// arrays of sRenderState. The arrays are registered with atexit, and their compiler-generated
// destructors are the 1-byte functions at 0x4e4ec0 - 0x4e4fc0 (for 0x4e2850) and 0x4e5d90 -
// 0x4e5e60 (for 0x4e4fd0); sRenderState therefore has an empty user destructor. The constructors and
// sRenderPass::FUN_004e4ea0 are inline (renderstate.h); their out-of-line COMDAT copies come from the
// call sites where the inliner's budget ran out in these two builders. The values of the arrays are
// what the original's initialisation code stores.

#include "maths.h"
#include "display.h"
#include "renderstate.h"
#include "engineconsts.h"
#include "secondaryfxmanager.h"

// Rounds with the FPU's current rounding mode (hand-written fistp in the original).
static inline float FUN_inline_Alpha(cDisplay* p_display)
{
	return p_display->m_unk0x24538[3];
}

static inline float FUN_inline_Fade(cDisplay* p_display)
{
	return p_display->m_unk0xc7a2c;
}

static inline int RoundToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// The address mode table at cDisplay+0x4fc, indexed by the address flag bits of a texture entry.
#define DISPLAY_ADDRESS_MODES ((int*) ((char*) &g_display + 0x4fc))

// FUNCTION: LEGORACERS2 0x4e1950
int FUN_004e1950(int p_value)
{
	return p_value;
}

// FUNCTION: LEGORACERS2 0x4e1960
void cMaterialList::FUN_004e1960()
{
	int i;
	int* index = (int*) m_index;
	for (i = 0; i < 0x200; i++) {
		index[i] = -1;
	}

	for (i = 0; i < 10; i++) {
		m_tiers[i].m_enabled = 0;
		m_tiers[i].m_priority = 1;
	}
	m_tiers[0].m_priority = 1;
	m_tiers[5].m_priority = 2;
	m_tiers[7].m_priority = 3;
	m_tiers[6].m_priority = 7;
	m_tiers[4].m_priority = 5;
	m_tiers[1].m_priority = 6;
	m_tiers[9].m_priority = 4;
	m_tiers[2].m_priority = 8;
	m_tiers[3].m_priority = 9;
	m_tiers[0].m_enabled = 1;

	sMaterialSlot* slot0 = &m_slots[0];
	slot0->m_op1 = 4;
	slot0->m_a = 2;
	slot0->m_b = 0;
	slot0->m_op2 = 4;
	slot0->m_c = 2;
	slot0->m_d = 0;
	slot0->m_e = 0;

	if ((g_display.m_curAdapter->m_caps.DevCaps & 0x4000) == 0) {
		sMaterialSlot* slot4 = &m_slots[4];
		slot4->m_op2 = 3;
		slot4->m_op1 = 7;
		slot4->m_a = 2;
		slot4->m_b = 1;
		slot4->m_c = 2;
		slot4->m_d = 1;
		slot4->m_e = 0;
		if (FUN_004e1dd0(4)) {
			m_tiers[4].m_enabled = 1;
		}

		sMaterialSlot* slot8 = &m_slots[8];
		slot8->m_op1 = 10;
		slot8->m_a = 0x12;
		slot8->m_b = 0x11;
		slot8->m_op2 = 3;
		slot8->m_c = 2;
		slot8->m_d = 1;
		slot8->m_e = 0;
		if (FUN_004e1dd0(8)) {
			m_tiers[8].m_enabled = 1;
		}

		sMaterialSlot* slot1 = &m_slots[1];
		slot1->m_op1 = 0xb;
		slot1->m_a = 2;
		slot1->m_b = 1;
		slot1->m_op2 = 3;
		slot1->m_c = 2;
		slot1->m_d = 1;
		slot1->m_e = 2;
		if (!FUN_004e1dd0(1)) {
			m_slots[1].m_op1 = 7;
		}
		if (FUN_004e1dd0(1)) {
			m_tiers[1].m_enabled = 1;
		}

		sMaterialSlot* slot2 = &m_slots[2];
		slot2->m_op1 = 0x12;
		slot2->m_a = 2;
		slot2->m_b = 1;
		slot2->m_op2 = 3;
		slot2->m_c = 2;
		slot2->m_d = 1;
		slot2->m_e = 0;
		if (FUN_004e1dd0(2)) {
			m_tiers[2].m_enabled = 1;
		}

		sMaterialSlot* slot5 = &m_slots[5];
		slot5->m_op1 = 4;
		slot5->m_a = 2;
		slot5->m_b = 1;
		slot5->m_op2 = 3;
		slot5->m_c = 2;
		slot5->m_d = 1;
		slot5->m_e = 0;
		if (FUN_004e1dd0(5)) {
			m_tiers[5].m_enabled = 1;
		}

		sMaterialSlot* slot6 = &m_slots[6];
		slot6->m_op1 = 0xd;
		slot6->m_a = 2;
		slot6->m_b = 1;
		slot6->m_op2 = 2;
		slot6->m_c = 2;
		slot6->m_d = 1;
		slot6->m_e = 0;
		if (FUN_004e1dd0(6)) {
			m_tiers[6].m_enabled = 1;
		}

		sMaterialSlot* slot7 = &m_slots[7];
		slot7->m_op1 = 0xe;
		slot7->m_a = 2;
		slot7->m_b = 1;
		slot7->m_op2 = 3;
		slot7->m_c = 2;
		slot7->m_d = 1;
		slot7->m_e = 0;
		if (FUN_004e1dd0(7)) {
			m_tiers[7].m_enabled = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4e1c30
unsigned int cMaterialList::FUN_004e1c30(unsigned int p_mask)
{
	unsigned int best = 0;
	unsigned int bestPriority = 0;
	unsigned int i;
	for (i = 0; i < 10; i++) {
		if (bestPriority <= (unsigned int) m_tiers[i].m_priority && (p_mask & (1 << i)) != 0) {
			bestPriority = m_tiers[i].m_priority;
			best = i;
		}
	}
	return ~(1 << best) & p_mask;
}

// FUNCTION: LEGORACERS2 0x4e1c80
int cMaterialList::FUN_004e1c80(int p_type)
{
	unsigned int bit = 0;
	switch (p_type) {
	case 1:
		bit = 0x1;
		break;
	case 2:
		bit = 0x2;
		break;
	case 3:
		bit = 0x4;
		break;
	case 4:
		bit = 0x8;
		break;
	case 5:
		bit = 0x10;
		break;
	case 6:
		bit = 0x20;
		break;
	case 7:
		bit = 0x40;
		break;
	case 8:
		bit = 0x80;
		break;
	case 9:
		bit = 0x100;
		break;
	case 10:
		bit = 0x200;
		break;
	case 11:
		bit = 0x400;
		break;
	case 12:
		bit = 0x800;
		break;
	case 13:
		bit = 0x1000;
		break;
	case 14:
		bit = 0x2000;
		break;
	case 15:
		bit = 0x4000;
		break;
	case 16:
		bit = 0x8000;
		break;
	case 17:
		bit = 0x10000;
		break;
	case 18:
		bit = 0x20000;
		break;
	case 19:
		bit = 0x40000;
		break;
	case 20:
		bit = 0x80000;
		break;
	case 21:
		bit = 0x100000;
		break;
	case 22:
		bit = 0x200000;
		break;
	case 23:
		bit = 0x400000;
		break;
	case 24:
		bit = 0x800000;
		break;
	}
	return (g_display.m_curAdapter->m_caps.TextureOpCaps & bit) != 0;
}

// FUNCTION: LEGORACERS2 0x4e1dd0
int cMaterialList::FUN_004e1dd0(int p_slot)
{
	if (FUN_004e1c80(m_slots[p_slot].m_op1)) {
		if (FUN_004e1c80(m_slots[p_slot].m_op2)) {
			return 1;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4e1e20
int cMaterialList::FUN_004e1e20(sTexSet* p_tex, int p_pass)
{
	sMaterial* material = FUN_004e24c0(p_tex->m_mask);
	if (material == 0) {
		return 0;
	}
	if (p_pass >= material->m_numPasses) {
		return 0;
	}
	return material->m_passes[p_pass].FUN_004e2160(p_tex);
}

// FUNCTION: LEGORACERS2 0x4e1e60
void cDisplay::FUN_004e1e60(int p_value)
{
	FUN_004e1fa0();

	int texture = m_unk0x22cdc[p_value];
	int* cache = (int*) m_stageTextures;
	if (cache[0] != texture) {
		cache[0] = texture;
		m_device->SetTexture(0, m_textures[texture].m_d3dTextures[1]);
	}
	SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE) 0x12, 2);
	SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE) 0xd, 3);
	SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE) 0xe, 3);
}

// FUNCTION: LEGORACERS2 0x4e1f20
int cDisplay::FUN_004e1f20(int p_value)
{
	switch (p_value) {
	case 2:
		return 1;
	case 3:
		return FUN_004e6380() != 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4e1f50
int cDisplay::FUN_004e1f50(int p_value)
{
	switch (p_value) {
	case 1:
		return 0;
	case 3:
		return FUN_004e6380() != 1;
	case 9:
		return 0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4e1f80
int cDisplay::FUN_004e1f80(int p_value)
{
	switch (p_value) {
	case 1:
		return 0;
	case 3:
		return 1;
	case 9:
		return 0;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4e1fa0
void cDisplay::FUN_004e1fa0()
{
	int texture = m_unk0x22cd8;
	int* cache = (int*) m_stageTextures;
	if (cache[0] != texture) {
		cache[0] = texture;
		m_device->SetTexture(0, m_textures[texture].m_d3dTextures[1]);
	}
	SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE) 0xb, 0);
	SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE) 1, 4);
	SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE) 2, 2);
	SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE) 3, 0);
	SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE) 4, 4);
	SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE) 5, 2);
	SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE) 6, 0);
	SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE) 0x12, 1);
	SetTextureStageState(1, (D3DTEXTURESTAGESTATETYPE) 1, 1);
	SetTextureStageState(1, (D3DTEXTURESTAGESTATETYPE) 4, 1);
}

// The body of sTexSet::FUN_004dede0 (displayrender.cpp), which the original expands inline here.
inline sTexEntry* FUN_inline_FindEntry(sTexSet* p_set, int p_id)
{
	for (short i = 0; i < p_set->m_count; i++) {
		if (p_set->m_entries[i].m_id == p_id) {
			return &p_set->m_entries[i];
		}
	}
	return 0;
}

// Applies the render states of a pass and sets up its textures. Returns m_unk0x2c.
// FUNCTION: LEGORACERS2 0x4e2160
int sRenderPass::FUN_004e2160(sTexSet* p_tex)
{
	for (sRenderStateNode* node = m_head; node != 0; node = node->m_next) {
		if (node->m_state.m_type == 1) {
			int st = node->m_state.m_stage; // match-only: scratch order of the inlined state test (G4)
			g_display.SetTextureStageState(
				st,
				(D3DTEXTURESTAGESTATETYPE) node->m_state.m_state,
				node->m_state.m_value
			);
		}
		else if (node->m_state.m_type == 0) {
			g_display.SetRenderState((D3DRENDERSTATETYPE) node->m_state.m_state, node->m_state.m_value);
		}
		else {
			int state;
			int alpha;
			switch (node->m_state.m_type) {
			case 2:
				// The shared empty function 0x479030 (reccmp names it cSecondaryEffectsManager::Render), called on
				// the display before the value is fetched.
				((cSecondaryEffectsManager*) &g_display)->cSecondaryEffectsManager::Render();
				{
				state = node->m_state.m_state;
				g_display.SetRenderState((D3DRENDERSTATETYPE) state, g_display.FUN_004dff90());
				}
				break;
			case 3:
				((cSecondaryEffectsManager*) &g_display)->cSecondaryEffectsManager::Render();
				{
				state = node->m_state.m_state;
				g_display.SetRenderState((D3DRENDERSTATETYPE) state, g_display.FUN_004dffa0());
				}
				break;
			case 4:
				{
				alpha = RoundToInt(g_display.m_unk0x24538[3] * 255.0f);
				state = node->m_state.m_state;
				g_display.SetRenderState((D3DRENDERSTATETYPE) state, alpha << 24 | 0xffffff);
				}
				break;
			case 5:
				{
				alpha = RoundToInt(FUN_inline_Alpha(&g_display) * g_display.m_unk0xc7a2c * 255.0f);
				state = node->m_state.m_state;
				g_display.SetRenderState((D3DRENDERSTATETYPE) state, alpha << 24 | 0xffffff);
				}
				break;
			case 6:
				g_display.SetRenderState(
					(D3DRENDERSTATETYPE) node->m_state.m_state,
					RoundToInt((1.0f - FUN_inline_Fade(&g_display)) * g_display.m_unk0x24538[3] * 255.0f) << 24 | 0xffffff
				);
				break;
			}
		}
	}

	// Two explicit walking pointers beside the counter, as the original has them (an indexed loop makes VC6 keep
	// one walker plus `this - cache`, which moved `this`, the stage and the entry to other registers). The
	// pointers are set up after the stage test (the original tests the stage first): an if + do-while.
	int stage = m_maxIndex;
	if (stage >= 0) {
		int* slot = &m_unk0x00[stage];
		int* cache = (int*) &g_display.m_stageTextures[stage];
		do {
			if (*slot != -1) {
				sTexEntry* entry = FUN_inline_FindEntry(p_tex, *slot);
				unsigned int texcoord = (((int) entry->m_flags6 & 0xfffffff0U) << 12) | ((int) entry->m_flags6 & 0xf);
				int texture = g_display.m_unk0x22cdc[entry->m_index];
				if (*cache != texture) {
					*cache = texture;
					g_display.m_device->SetTexture(stage, g_display.m_textures[texture].m_d3dTextures[1]);
				}

				g_display.SetTextureStageState(stage, (D3DTEXTURESTAGESTATETYPE) 0xd, DISPLAY_ADDRESS_MODES[entry->m_flags7 & 5]);
				g_display.SetTextureStageState(stage, (D3DTEXTURESTAGESTATETYPE) 0xe, DISPLAY_ADDRESS_MODES[entry->m_flags7 & 10]);
				g_display.SetTextureStageState(stage, (D3DTEXTURESTAGESTATETYPE) 0xb, texcoord);
				g_display.FUN_004dfb60((sTextureRef*) entry, stage);
			}
			stage--, slot--, cache--;
		} while (stage >= 0);
	}

	return m_unk0x2c;
}

// FUNCTION: LEGORACERS2 0x4e2490
void sRenderPass::FUN_004e2490()
{
	for (sRenderStateNode* node = m_head; node != 0; node = node->m_next) {
		if (node->m_state.m_type == 1 && node->m_state.m_state == 0x12) {
			node->m_state.m_value = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4e24c0
sMaterial* cMaterialList::FUN_004e24c0(int p_id)
{
	signed char index = (signed char) m_index[p_id];
	if (index != -1) {
		return &m_materials[index];
	}
	return 0;
}

// The body of sTexSet::FUN_004e2750 as 0x4e24f0 has it: expanded at its third site (the first two are
// calls), with the entry copy 0x4e2730 called (the nested inline share ran out there).
// match-only: an inline twin; the annotated out-of-line function stays (I8, I10).
static inline void FUN_inline_TexRemove(sTexSet* p_tex, int p_id)
{
	short count = p_tex->m_count;
	short i;
	for (i = 0; i < count; i++) {
		if (p_tex->m_entries[i].m_id == p_id) {
			int n = i;
			if (n < count - 1) {
				do {
					p_tex->m_entries[n].FUN_004e2730(p_tex->m_entries[n + 1]);
					i++;
					n = i;
				} while (n < p_tex->m_count - 1);
			}
			p_tex->m_count--;
			break;
		}
	}
	p_tex->m_mask = p_tex->m_mask & ~(1 << p_id);
}

// Finds a material for the description; when the hardware cannot do it, textures are dropped from
// the description (lowest tier first) and the builders are tried again.
// FUNCTION: LEGORACERS2 0x4e24f0
void cDisplay::FUN_004e24f0(sMaterialDesc* p_desc)
{
	sTexSet* tex = &p_desc->m_tex;
	unsigned int origMask = p_desc->m_tex.m_mask;
	int i;

	for (i = 0; i < p_desc->m_tex.m_count; i++) {
		VTable0x120((sTextureRef*) &p_desc->m_tex.m_entries[i], 0);
	}

	unsigned int id0 = tex->m_mask;
	cMaterialList* list = &m_materialList;
	if (list->FUN_004e24c0(id0) != 0) {
		return;
	}

	if (m_unk0x4d0 < 2) {
		unsigned int mask = tex->m_mask & 0xfffffdff;
		short j;
		for (j = 0; j < tex->m_count; j++) {
			int id = tex->m_entries[j].m_id;
			if ((mask & (1 << id)) == 0) {
				tex->FUN_004e2750(id);
			}
		}
		mask = id0 & mask;
		tex->m_mask = mask;
		mask = mask & 0xfffffffd;
		for (j = 0; j < tex->m_count; j++) {
			int id = tex->m_entries[j].m_id;
			if ((mask & (1 << id)) == 0) {
				tex->FUN_004e2750(id);
			}
		}
		tex->m_mask = tex->m_mask & mask;
	}

	for (;;) {
		if (list->FUN_004e2850(p_desc, m_nvidia) == 1) {
			list->FUN_004e6360(origMask, tex->m_mask);
			return;
		}
		if (list->FUN_004e4fd0(p_desc, m_nvidia) == 1) {
			list->FUN_004e6360(origMask, tex->m_mask);
			return;
		}

		unsigned int before = tex->m_mask;
		unsigned int kept = list->FUN_004e1c30(before);
		short k;
		for (k = 0; k < tex->m_count; k++) {
			if ((kept & (1 << tex->m_entries[k].m_id)) == 0) {
				FUN_inline_TexRemove(tex, tex->m_entries[k].m_id);
			}
		}

		tex->m_mask = tex->m_mask & kept;
		if (list->FUN_004e24c0(tex->m_mask) != 0) {
			list->FUN_004e6360(origMask, tex->m_mask);
			return;
		}
		if (tex->m_mask == before) {
			return;
		}
	}
}


// FUNCTION: LEGORACERS2 0x4e2730
sTexEntry& sTexEntry::FUN_004e2730(const sTexEntry& p_other)
{
	m_id = p_other.m_id;
	*(int*) &m_index = *(const int*) &p_other.m_index;
	return *this;
}

// FUNCTION: LEGORACERS2 0x4e2750
void sTexSet::FUN_004e2750(unsigned int p_id)
{
	short count = m_count;
	short i;
	for (i = 0; i < count; i++) {
		if ((unsigned int) m_entries[i].m_id == p_id) {
			int n = i;
			if (n < count - 1) {
				do {
					i++;
					m_entries[n].m_id = m_entries[n + 1].m_id;
					*(int*) &m_entries[n].m_index = *(int*) &m_entries[n + 1].m_index;
					n = i;
				} while (n < m_count - 1);
			}
			m_count--;
			break;
		}
	}
	m_mask = m_mask & ~(1 << p_id);
}

// The material id read through a small inline accessor (fx23): the material builders pass
// GetMaterialId(&p_desc->m_tex) to FUN_004e27c0. An inline call is different IL from the direct field read: it
// fixes the scratch register of the argument load in both builders (0x4e4fd0 97.7 -> 100) and, with its extra
// caller IL, the inliner budget and `this`'s register priority in 0x4e2850 (95.9 -> 98.7). Probably an inline
// member of sTexSet in the original (same IL); kept file-local so the header is untouched.
inline int GetMaterialId(sTexSet* p_tex) { return p_tex->m_mask; }

// FUNCTION: LEGORACERS2 0x4e27c0
sMaterial* cMaterialList::FUN_004e27c0(int p_id)
{
	m_index[p_id] = (unsigned char) m_numMaterials;
	sMaterial* material = &m_materials[m_numMaterials];
	material->m_numPasses = 0;
	for (int i = 0; i < 4; i++) {
		sRenderPass* pass = &material->m_passes[i];
		pass->m_head = 0;
		pass->m_unk0x2c = 1;
		pass->m_maxIndex = 0;
		for (int j = 0; j < 8; j++) {
			pass->m_unk0x00[j] = -1;
		}
	}
	m_savedNumMaterials = m_numMaterials;
	m_savedNumNodes = m_numNodes;
	return &m_materials[m_numMaterials++];
}

// The material builder for the first group of material ids: sets up the passes, the render state
// lists and the stage values of a material for the description's texture mask p_desc->m_tex.m_mask.
// Returns 1 when a material was built (FUN_004e5f30 validates it on the device).
// The per-case locals `id` and `caps` emit no code; they are front-end IL (xr11, XR11b): +45 and +25 IL raise the
// inliner budget (2 * IL size) so 53 of the sRenderState(int,int,int) array inits stay out of line, as in the original.
// FUNCTION: LEGORACERS2 0x4e2850
int cMaterialList::FUN_004e2850(sMaterialDesc* p_desc, int p_nvidia)
{
	sMaterial* material;
	sRenderStateNode* node;

	switch ((int) p_desc->m_tex.m_mask) {
	case 0:
		material = FUN_004e27c0(0);
		material->m_numPasses = 1;
		node = &m_nodes[m_numNodes++];
		material->m_passes[0].FUN_004e5e70(node, 0, 1, 1);
		return 1;
	case 1: {
		static sRenderState s_0067ca78[9] = {
			sRenderState(1, 4, 0),
			sRenderState(2, 2, 0),
			sRenderState(3, 0, 0),
			sRenderState(4, 4, 0),
			sRenderState(5, 2, 0),
			sRenderState(6, 0, 0),
			sRenderState(18, 2, 0),
			sRenderState(1, 1, 1),
			sRenderState(4, 1, 1),
		};
		int id = GetMaterialId(&p_desc->m_tex);
		material = FUN_004e27c0(id);
		material->m_numPasses = 1;
		FUN_004e5eb0(material, 0, s_0067ca78, 9);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		return FUN_004e5f30(material, p_desc, 1);
	}
	case 2: {
		static sRenderState s_0067cd10[10] = {
			sRenderState(1, 4, 0),
			sRenderState(2, 2, 0),
			sRenderState(3, 0, 0),
			sRenderState(4, 4, 0),
			sRenderState(5, 2, 0),
			sRenderState(6, 0, 0),
			sRenderState(18, 2, 0),
			sRenderState(24, 2, 0),
			sRenderState(1, 1, 1),
			sRenderState(4, 1, 1),
		};
		static sRenderState s_0067ca50[1] = {
			sRenderState(24, 0, 0),
		};
		int id = GetMaterialId(&p_desc->m_tex);
		material = FUN_004e27c0(id);
		material->m_numPasses = 2;
		FUN_004e5eb0(material, 0, s_0067cd10, 10);
		FUN_004e5eb0(material, 1, s_0067ca50, 1);
		material->m_passes[0].FUN_004e4ea0(1, 0);
		material->m_passes[1].m_unk0x2c = 0;
		return FUN_004e5f30(material, p_desc, 1);
	}
	case 0x200: {
		static sRenderState s_0067c040[9] = {
			sRenderState(1, 4, 0),
			sRenderState(2, 2, 0),
			sRenderState(3, 0, 0),
			sRenderState(4, 4, 0),
			sRenderState(5, 2, 0),
			sRenderState(6, 0, 0),
			sRenderState(18, 2, 0),
			sRenderState(1, 1, 1),
			sRenderState(4, 1, 1),
		};
		static sRenderState s_0067cd00[1] = {
			sRenderState(24, 0, 0),
		};
		int id = GetMaterialId(&p_desc->m_tex);
		material = FUN_004e27c0(id);
		material->m_numPasses = 2;
		FUN_004e5eb0(material, 0, s_0067c040, 9);
		FUN_004e5eb0(material, 1, s_0067cd00, 1);
		material->m_passes[0].FUN_004e4ea0(9, 0);
		material->m_passes[1].m_unk0x2c = 0;
		int caps = g_display.VTable0x0e8();
		if (caps == 0) {
			material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 0, 0x18, 2);
		}
		else {
			material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 0, 0x18, 3);
		}

		return FUN_004e5f30(material, p_desc, 1);
	}
	case 0x11:
		if (p_nvidia == 1) {
			static sRenderState s_0067c120[63] = {
				sRenderState(1, 4, 0),
				sRenderState(2, 2, 0),
				sRenderState(3, 0, 0),
				sRenderState(4, 4, 0),
				sRenderState(5, 2, 0),
				sRenderState(6, 0, 0),
				sRenderState(18, 2, 0),
				sRenderState(1, 7, 1),
				sRenderState(2, 0, 1),
				sRenderState(3, 0, 1),
				sRenderState(4, 7, 1),
				sRenderState(5, 0, 1),
				sRenderState(6, 0, 1),
				sRenderState(18, 2, 1),
				sRenderState(11, 2, 2),
				sRenderState(1, 4, 2),
				sRenderState(2, 2, 2),
				sRenderState(3, 2, 2),
				sRenderState(4, 4, 2),
				sRenderState(5, 2, 2),
				sRenderState(6, 2, 2),
				sRenderState(18, 2, 2),
				sRenderState(11, 3, 3),
				sRenderState(1, 2, 3),
				sRenderState(2, 0, 3),
				sRenderState(3, 0, 3),
				sRenderState(4, 2, 3),
				sRenderState(5, 0, 3),
				sRenderState(6, 0, 3),
				sRenderState(18, 2, 3),
				sRenderState(11, 4, 4),
				sRenderState(1, 4, 4),
				sRenderState(2, 1, 4),
				sRenderState(3, 0, 4),
				sRenderState(4, 4, 4),
				sRenderState(5, 1, 4),
				sRenderState(6, 0, 4),
				sRenderState(18, 2, 4),
				sRenderState(11, 5, 5),
				sRenderState(1, 7, 5),
				sRenderState(2, 19, 5),
				sRenderState(3, 3, 5),
				sRenderState(4, 7, 5),
				sRenderState(5, 19, 5),
				sRenderState(6, 3, 5),
				sRenderState(18, 2, 5),
				sRenderState(11, 6, 6),
				sRenderState(1, 4, 6),
				sRenderState(2, 3, 6),
				sRenderState(3, 3, 6),
				sRenderState(4, 4, 6),
				sRenderState(5, 3, 6),
				sRenderState(6, 3, 6),
				sRenderState(18, 2, 6),
				sRenderState(11, 7, 7),
				sRenderState(1, 2, 7),
				sRenderState(2, 3, 7),
				sRenderState(3, 3, 7),
				sRenderState(4, 2, 7),
				sRenderState(5, 3, 7),
				sRenderState(6, 3, 7),
				sRenderState(18, 2, 7),
				sRenderState(60, -1),
			};
			int id = GetMaterialId(&p_desc->m_tex);
			material = FUN_004e27c0(id);
			material->m_numPasses = 1;
			FUN_004e5eb0(material, 0, s_0067c120, 0x3f);
			material->m_passes[0].FUN_004e4ea0(0, 0);
			material->m_passes[0].FUN_004e4ea0(4, 1);
			return 1;
		}
		break;
	case 3:
		if (p_nvidia == 1) {
			static sRenderState s_0067c610[64] = {
				sRenderState(1, 4, 0),
				sRenderState(2, 2, 0),
				sRenderState(3, 0, 0),
				sRenderState(4, 4, 0),
				sRenderState(5, 2, 0),
				sRenderState(6, 0, 0),
				sRenderState(18, 2, 0),
				sRenderState(1, 7, 1),
				sRenderState(2, 0, 1),
				sRenderState(3, 0, 1),
				sRenderState(4, 7, 1),
				sRenderState(5, 0, 1),
				sRenderState(6, 0, 1),
				sRenderState(18, 2, 1),
				sRenderState(11, 2, 2),
				sRenderState(1, 4, 2),
				sRenderState(2, 2, 2),
				sRenderState(3, 2, 2),
				sRenderState(4, 4, 2),
				sRenderState(5, 2, 2),
				sRenderState(6, 2, 2),
				sRenderState(18, 2, 2),
				sRenderState(11, 3, 3),
				sRenderState(1, 2, 3),
				sRenderState(2, 0, 3),
				sRenderState(3, 0, 3),
				sRenderState(4, 2, 3),
				sRenderState(5, 0, 3),
				sRenderState(6, 0, 3),
				sRenderState(18, 2, 3),
				sRenderState(11, 4, 4),
				sRenderState(1, 4, 4),
				sRenderState(2, 1, 4),
				sRenderState(3, 0, 4),
				sRenderState(4, 4, 4),
				sRenderState(5, 1, 4),
				sRenderState(6, 0, 4),
				sRenderState(18, 2, 4),
				sRenderState(11, 5, 5),
				sRenderState(1, 7, 5),
				sRenderState(2, 19, 5),
				sRenderState(3, 3, 5),
				sRenderState(4, 7, 5),
				sRenderState(5, 19, 5),
				sRenderState(6, 3, 5),
				sRenderState(18, 2, 5),
				sRenderState(11, 6, 6),
				sRenderState(1, 4, 6),
				sRenderState(2, 3, 6),
				sRenderState(3, 3, 6),
				sRenderState(4, 4, 6),
				sRenderState(5, 3, 6),
				sRenderState(6, 3, 6),
				sRenderState(18, 2, 6),
				sRenderState(11, 7, 7),
				sRenderState(1, 2, 7),
				sRenderState(2, 3, 7),
				sRenderState(3, 3, 7),
				sRenderState(4, 2, 7),
				sRenderState(5, 3, 7),
				sRenderState(6, 3, 7),
				sRenderState(18, 2, 7),
				sRenderState(24, 2, 1),
				sRenderState(60, -1),
			};
			static sRenderState s_0067ca68[1] = {
				sRenderState(24, 0, 1),
			};
			int id = GetMaterialId(&p_desc->m_tex);
			material = FUN_004e27c0(id);
			material->m_numPasses = 2;
			FUN_004e5eb0(material, 0, s_0067c610, 0x40);
			FUN_004e5eb0(material, 1, s_0067ca68, 1);
			material->m_passes[0].FUN_004e4ea0(0, 0);
			material->m_passes[0].FUN_004e4ea0(1, 1);
			material->m_passes[1].m_unk0x2c = 0;
			return 1;
		}
		break;
	case 0x201:
		if (p_nvidia == 1) {
			static sRenderState s_0067d668[63] = {
				sRenderState(1, 4, 0),
				sRenderState(2, 2, 0),
				sRenderState(3, 0, 0),
				sRenderState(4, 4, 0),
				sRenderState(5, 2, 0),
				sRenderState(6, 0, 0),
				sRenderState(18, 2, 0),
				sRenderState(1, 7, 1),
				sRenderState(2, 0, 1),
				sRenderState(3, 0, 1),
				sRenderState(4, 7, 1),
				sRenderState(5, 0, 1),
				sRenderState(6, 0, 1),
				sRenderState(18, 2, 1),
				sRenderState(11, 2, 2),
				sRenderState(1, 4, 2),
				sRenderState(2, 2, 2),
				sRenderState(3, 2, 2),
				sRenderState(4, 4, 2),
				sRenderState(5, 2, 2),
				sRenderState(6, 2, 2),
				sRenderState(18, 2, 2),
				sRenderState(11, 3, 3),
				sRenderState(1, 2, 3),
				sRenderState(2, 0, 3),
				sRenderState(3, 0, 3),
				sRenderState(4, 2, 3),
				sRenderState(5, 0, 3),
				sRenderState(6, 0, 3),
				sRenderState(18, 2, 3),
				sRenderState(11, 4, 4),
				sRenderState(1, 4, 4),
				sRenderState(2, 1, 4),
				sRenderState(3, 0, 4),
				sRenderState(4, 4, 4),
				sRenderState(5, 1, 4),
				sRenderState(6, 0, 4),
				sRenderState(18, 2, 4),
				sRenderState(11, 5, 5),
				sRenderState(1, 7, 5),
				sRenderState(2, 19, 5),
				sRenderState(3, 3, 5),
				sRenderState(4, 7, 5),
				sRenderState(5, 19, 5),
				sRenderState(6, 3, 5),
				sRenderState(18, 2, 5),
				sRenderState(11, 6, 6),
				sRenderState(1, 4, 6),
				sRenderState(2, 3, 6),
				sRenderState(3, 3, 6),
				sRenderState(4, 4, 6),
				sRenderState(5, 3, 6),
				sRenderState(6, 3, 6),
				sRenderState(18, 2, 6),
				sRenderState(11, 7, 7),
				sRenderState(1, 2, 7),
				sRenderState(2, 3, 7),
				sRenderState(3, 3, 7),
				sRenderState(4, 2, 7),
				sRenderState(5, 3, 7),
				sRenderState(6, 3, 7),
				sRenderState(18, 2, 7),
				sRenderState(60, -1),
			};
			static sRenderState s_0067c600[1] = {
				sRenderState(24, 0, 1),
			};
			int id = GetMaterialId(&p_desc->m_tex);
			material = FUN_004e27c0(id);
			material->m_numPasses = 2;
			FUN_004e5eb0(material, 0, s_0067d668, 0x3f);
			FUN_004e5eb0(material, 1, s_0067c600, 1);
			material->m_passes[0].FUN_004e4ea0(0, 0);
			material->m_passes[0].FUN_004e4ea0(9, 1);
			material->m_passes[1].m_unk0x2c = 0;
			int caps = g_display.VTable0x0e8();
			if (caps == 0) {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 2);
			}
			else {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 3);
			}

			return 1;
		}
		break;
	case 0x241: {
		if (g_display.FUN_004aec70() == 1) {
			static sRenderState s_0067bd78[18] = {
				sRenderState(1, 4, 0),
				sRenderState(2, 2, 0),
				sRenderState(3, 0, 0),
				sRenderState(4, 3, 0),
				sRenderState(6, 0, 0),
				sRenderState(18, 2, 0),
				sRenderState(1, 16, 1),
				sRenderState(2, 2, 1),
				sRenderState(3, 1, 1),
				sRenderState(4, 3, 1),
				sRenderState(6, 3, 1),
				sRenderState(18, 2, 1),
				sRenderState(1, 1, 2),
				sRenderState(4, 1, 2),
				sRenderState(15, 0),
				sRenderState(141, 1),
				sRenderState(145, 1),
				sRenderState(4u, 60),
			};
			static sRenderState s_0067c560[3] = {
				sRenderState(141, 0),
				sRenderState(145, 0),
				sRenderState(24, 0, 1),
			};
			int id = GetMaterialId(&p_desc->m_tex);
			material = FUN_004e27c0(id);
			material->m_numPasses = 2;
			FUN_004e5eb0(material, 0, s_0067bd78, 0x12);
			FUN_004e5eb0(material, 1, s_0067c560, 3);
			material->m_passes[0].FUN_004e4ea0(0, 0);
			material->m_passes[0].FUN_004e4ea0(9, 1);
			material->m_passes[1].m_unk0x2c = 0;
			int caps = g_display.VTable0x0e8();
			if (caps == 0) {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 2);
			}
			else {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 3);
			}

			if (FUN_004e5f30(material, p_desc, 0) == 1) {
				return 1;
			}
		}

		static sRenderState s_0067da98[12] = {
			sRenderState(1, 4, 0),
			sRenderState(2, 2, 0),
			sRenderState(3, 0, 0),
			sRenderState(4, 3, 0),
			sRenderState(6, 3, 0),
			sRenderState(18, 2, 0),
			sRenderState(1, 1, 1),
			sRenderState(4, 1, 1),
			sRenderState(15, 0),
			sRenderState(141, 1),
			sRenderState(145, 1),
			sRenderState(5u, 60),
		};
		static sRenderState s_0067c0d0[5] = {
			sRenderState(1, 2, 0),
			sRenderState(27, 1),
			sRenderState(19, 5),
			sRenderState(20, 6),
			sRenderState(6u, 60),
		};
		static sRenderState s_0067d228[3] = {
			sRenderState(141, 0),
			sRenderState(145, 0),
			sRenderState(24, 0, 0),
		};
		int id = GetMaterialId(&p_desc->m_tex);
		material = FUN_004e27c0(id);
		material->m_numPasses = 3;
		FUN_004e5eb0(material, 0, s_0067da98, 0xc);
		FUN_004e5eb0(material, 1, s_0067c0d0, 5);
		FUN_004e5eb0(material, 2, s_0067d228, 3);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		material->m_passes[1].FUN_004e4ea0(9, 0);
		material->m_passes[2].m_unk0x2c = 0;
		int caps = g_display.VTable0x0e8();
		if (caps == 0) {
			material->m_passes[1].FUN_004e5e70(&m_nodes[m_numNodes++], 0, 0x18, 2);
		}
		else {
			material->m_passes[1].FUN_004e5e70(&m_nodes[m_numNodes++], 0, 0x18, 3);
		}

		return FUN_004e5f30(material, p_desc, 1);
	}
	case 0x205:
		if (p_nvidia == 1) {
			static sRenderState s_0067cf38[47] = {
				sRenderState(1, 4, 0),
				sRenderState(2, 2, 0),
				sRenderState(3, 0, 0),
				sRenderState(4, 4, 0),
				sRenderState(5, 2, 0),
				sRenderState(6, 0, 0),
				sRenderState(18, 2, 0),
				sRenderState(1, 7, 1),
				sRenderState(2, 19, 1),
				sRenderState(3, 3, 1),
				sRenderState(4, 7, 1),
				sRenderState(5, 19, 1),
				sRenderState(6, 3, 1),
				sRenderState(18, 2, 1),
				sRenderState(1, 4, 2),
				sRenderState(2, 2, 2),
				sRenderState(3, 2, 2),
				sRenderState(4, 4, 2),
				sRenderState(5, 3, 2),
				sRenderState(6, 3, 2),
				sRenderState(1, 2, 3),
				sRenderState(2, 34, 3),
				sRenderState(4, 2, 3),
				sRenderState(5, 3, 3),
				sRenderState(1, 4, 4),
				sRenderState(2, 1, 4),
				sRenderState(3, 0, 4),
				sRenderState(4, 4, 4),
				sRenderState(5, 1, 4),
				sRenderState(6, 0, 4),
				sRenderState(1, 7, 5),
				sRenderState(2, 0, 5),
				sRenderState(3, 0, 5),
				sRenderState(4, 7, 5),
				sRenderState(5, 3, 5),
				sRenderState(6, 3, 5),
				sRenderState(1, 4, 6),
				sRenderState(2, 3, 6),
				sRenderState(3, 3, 6),
				sRenderState(4, 4, 6),
				sRenderState(5, 3, 6),
				sRenderState(6, 3, 6),
				sRenderState(1, 2, 7),
				sRenderState(2, 3, 7),
				sRenderState(4, 2, 7),
				sRenderState(5, 3, 7),
				sRenderState(60, -1),
			};
			static sRenderState s_0067db58[1] = {
				sRenderState(24, 0, 1),
			};
			int id = GetMaterialId(&p_desc->m_tex);
			material = FUN_004e27c0(id);
			material->m_numPasses = 2;
			FUN_004e5eb0(material, 0, s_0067cf38, 0x2f);
			FUN_004e5eb0(material, 1, s_0067db58, 1);
			material->m_passes[0].FUN_004e4ea0(0, 0);
			material->m_passes[0].FUN_004e4ea0(9, 1);
			material->m_passes[1].m_unk0x2c = 0;
			int caps = g_display.VTable0x0e8();
			if (caps == 0) {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 2);
			}
			else {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 3);
			}

			return 1;
		}
		break;
	}

	return 0;
}

#include "display.h"

// The material builder for the second group of material ids (see FUN_004e2850).
// The cases are in the original's DECLARATION order (guard bits and atexit thunks of the statics: 0x11, 0x101,
// 0x21, nine unused, 0x201, 0x205, 3). VC6 lays the bodies of a compare-tree switch out by its own tree walk
// (here 0x11, 0x21, default, 0x205, 3, 0x201, 0x101), not in source order.
// FUNCTION: LEGORACERS2 0x4e4fd0
int cMaterialList::FUN_004e4fd0(sMaterialDesc* p_desc, int p_nvidia)
{
	sMaterial* material;
	sRenderStateNode* node;

	switch ((int) p_desc->m_tex.m_mask) {
	case 0x11: {
		static sRenderState s_0067cc70[9] = {
			sRenderState(1, 4, 0),
			sRenderState(2, 2, 0),
			sRenderState(3, 0, 0),
			sRenderState(4, 4, 0),
			sRenderState(5, 2, 0),
			sRenderState(6, 0, 0),
			sRenderState(18, 2, 0),
			sRenderState(1, 1, 1),
			sRenderState(4, 1, 1),
		};
		static sRenderState s_0067da58[4] = {
			sRenderState(27, 1),
			sRenderState(15, 0),
			sRenderState(19, 2),
			sRenderState(20, 2),
		};
		material = FUN_004e27c0(GetMaterialId(&p_desc->m_tex));
		material->m_numPasses = 2;
		FUN_004e5eb0(material, 0, s_0067cc70, 9);
		FUN_004e5eb0(material, 1, s_0067da58, 4);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		material->m_passes[1].FUN_004e4ea0(4, 0);
		return FUN_004e5f30(material, p_desc, 1);
	}
	case 0x101: {
		static sRenderState s_0067cdb0[8] = {
			sRenderState(1, 4, 0),
			sRenderState(2, 2, 0),
			sRenderState(3, 0, 0),
			sRenderState(4, 2, 0),
			sRenderState(5, 2, 0),
			sRenderState(18, 2, 0),
			sRenderState(1, 1, 1),
			sRenderState(4, 1, 1),
		};
		static sRenderState s_0067cee8[5] = {
			sRenderState(1, 2, 0),
			sRenderState(27, 1),
			sRenderState(15, 0),
			sRenderState(19, 1),
			sRenderState(20, 4),
		};
		unsigned int mask = p_desc->m_tex.m_mask; // match-only: names the value (IL edit, 92.54 -> 96.12)
		material = FUN_004e27c0(mask);
		material->m_numPasses = 2;
		FUN_004e5eb0(material, 0, s_0067cdb0, 8);
		FUN_004e5eb0(material, 1, s_0067cee8, 5);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		material->m_passes[1].FUN_004e4ea0(8, 0);
		return FUN_004e5f30(material, p_desc, 0);
	}
	case 0x21: {
		static sRenderState s_0067d5f8[7] = {
			sRenderState(1, 2, 0),
			sRenderState(2, 2, 0),
			sRenderState(4, 2, 0),
			sRenderState(5, 2, 0),
			sRenderState(18, 2, 0),
			sRenderState(1, 1, 1),
			sRenderState(4, 1, 1),
		};
		static sRenderState s_0067c590[7] = {
			sRenderState(1, 4, 0),
			sRenderState(2, 2, 0),
			sRenderState(3, 0, 0),
			sRenderState(27, 1),
			sRenderState(15, 0),
			sRenderState(19, 1),
			sRenderState(20, 3),
		};
		material = FUN_004e27c0(GetMaterialId(&p_desc->m_tex));
		material->m_numPasses = 2;
		FUN_004e5eb0(material, 0, s_0067d5f8, 7);
		FUN_004e5eb0(material, 1, s_0067c590, 7);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		material->m_passes[1].FUN_004e4ea0(5, 0);
		return FUN_004e5f30(material, p_desc, 0);
	}
	case 9:
		return 0;
		{
			// match-only: UNREACHABLE. The original declared nine more dynamically initialised statics between
			// case 0x21's and case 0x201's (its guard bits skip nine: 0x40 / 0x80 of the first guard byte and
			// 1..0x40 of the second; statics in dead code take a guard bit but no storage and no atexit thunk),
			// and their inline constructors used up the inliner budget: the original runs out in case 3 (the
			// last case in source order) after two elements of its first array and CALLS the constructors and
			// sRenderPass::FUN_004e4ea0 from there. Only the COUNT (nine) and the total initialiser cost (52
			// three-argument elements here) are evidenced; what the arrays held is unknown - presumably the
			// disabled body of material 9.
			static sRenderState s_unused0[44] = {
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
				sRenderState(1, 1, 0),
			};
			static sRenderState s_unused1[1] = {
				sRenderState(1, 1, 0),
			};
			static sRenderState s_unused2[1] = {
				sRenderState(1, 1, 0),
			};
			static sRenderState s_unused3[1] = {
				sRenderState(1, 1, 0),
			};
			static sRenderState s_unused4[1] = {
				sRenderState(1, 1, 0),
			};
			static sRenderState s_unused5[1] = {
				sRenderState(1, 1, 0),
			};
			static sRenderState s_unused6[1] = {
				sRenderState(1, 1, 0),
			};
			static sRenderState s_unused7[1] = {
				sRenderState(1, 1, 0),
			};
			static sRenderState s_unused8[1] = {
				sRenderState(1, 1, 0),
			};
		}
	case 0x201: {
		static sRenderState s_0067d358[9] = {
			sRenderState(1, 4, 0),
			sRenderState(2, 2, 0),
			sRenderState(3, 0, 0),
			sRenderState(4, 4, 0),
			sRenderState(5, 2, 0),
			sRenderState(6, 0, 0),
			sRenderState(18, 2, 0),
			sRenderState(1, 1, 1),
			sRenderState(4, 1, 1),
		};
		static sRenderState s_0067ca10[4] = {
			sRenderState(27, 1),
			sRenderState(15, 0),
			sRenderState(19, 2),
			sRenderState(20, 2),
		};
		static sRenderState s_0067cc58[1] = {
			sRenderState(24, 0, 0),
		};
		material = FUN_004e27c0(GetMaterialId(&p_desc->m_tex));
		material->m_numPasses = 3;
		FUN_004e5eb0(material, 0, s_0067d358, 9);
		FUN_004e5eb0(material, 1, s_0067ca10, 4);
		FUN_004e5eb0(material, 2, s_0067cc58, 1);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		material->m_passes[1].FUN_004e4ea0(9, 0);
		material->m_passes[2].m_unk0x2c = 0;
		if (g_display.VTable0x0e8() == 0) {
			material->m_passes[1].FUN_004e5e70(&m_nodes[m_numNodes++], 0, 0x18, 2);
		}
		else {
			material->m_passes[1].FUN_004e5e70(&m_nodes[m_numNodes++], 0, 0x18, 3);
		}

		return FUN_004e5f30(material, p_desc, 1);
	}
	case 0x205:
		if (g_display.FUN_004aec70() == 1) {
			static sRenderState s_0067d4b0[15] = {
				sRenderState(1, 4, 0),
				sRenderState(2, 2, 0),
				sRenderState(3, 0, 0),
				sRenderState(4, 2, 0),
				sRenderState(5, 2, 0),
				sRenderState(18, 2, 0),
				sRenderState(1, 18, 1),
				sRenderState(2, 2, 1),
				sRenderState(3, 1, 1),
				sRenderState(4, 3, 1),
				sRenderState(5, 2, 1),
				sRenderState(6, 1, 1),
				sRenderState(18, 2, 1),
				sRenderState(1, 1, 2),
				sRenderState(4, 1, 2),
			};
			static sRenderState s_0067d2e8[1] = {
				sRenderState(24, 0, 1),
			};
			material = FUN_004e27c0(GetMaterialId(&p_desc->m_tex));
			material->m_numPasses = 2;
			FUN_004e5eb0(material, 0, s_0067d4b0, 0xf);
			FUN_004e5eb0(material, 1, s_0067d2e8, 1);
			material->m_passes[0].FUN_004e4ea0(0, 0);
			material->m_passes[0].FUN_004e4ea0(9, 1);
			material->m_passes[1].m_unk0x2c = 0;
			if (g_display.VTable0x0e8() == 0) {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 2);
			}
			else {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 3);
			}

			return FUN_004e5f30(material, p_desc, 0);
		}
	case 3: {
		static sRenderState s_0067d258[9] = {
			sRenderState(1, 4, 0),
			sRenderState(2, 2, 0),
			sRenderState(3, 0, 0),
			sRenderState(4, 4, 0),
			sRenderState(5, 2, 0),
			sRenderState(6, 0, 0),
			sRenderState(18, 2, 0),
			sRenderState(1, 1, 1),
			sRenderState(4, 1, 1),
		};
		static sRenderState s_0067d2f8[5] = {
			sRenderState(24, 2, 0),
			sRenderState(27, 1),
			sRenderState(15, 0),
			sRenderState(19, 2),
			sRenderState(20, 2),
		};
		static sRenderState s_0067dd00[1] = {
			sRenderState(24, 0, 0),
		};
		material = FUN_004e27c0(GetMaterialId(&p_desc->m_tex));
		material->m_numPasses = 3;
		FUN_004e5eb0(material, 0, s_0067d258, 9);
		FUN_004e5eb0(material, 1, s_0067d2f8, 5);
		FUN_004e5eb0(material, 2, s_0067dd00, 1);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		material->m_passes[1].FUN_004e4ea0(1, 0);
		material->m_passes[2].m_unk0x2c = 0;
		return FUN_004e5f30(material, p_desc, 1);
	}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4e5e70
void sRenderPass::FUN_004e5e70(sRenderStateNode* p_node, int p_stage, int p_state, int p_value)
{
	p_node->m_state.m_state = p_state;
	p_node->m_state.m_stage = p_stage;
	p_node->m_state.m_type = 1;
	p_node->m_state.m_value = p_value;
	FUN_004e5ea0(p_node);
}

// FUNCTION: LEGORACERS2 0x4e5ea0
void sRenderPass::FUN_004e5ea0(sRenderStateNode* p_node)
{
	p_node->m_next = m_head;
	m_head = p_node;
}

// FUNCTION: LEGORACERS2 0x4e5eb0
void cMaterialList::FUN_004e5eb0(sMaterial* p_material, int p_pass, const sRenderState* p_states, int p_count)
{
	sRenderPass* pass = &p_material->m_passes[p_pass];
	for (int i = 0; i < p_count; i++, p_states++) {
		sRenderState* state = &m_nodes[m_numNodes].m_state;
		state->m_type = p_states->m_type;
		state->m_state = p_states->m_state;
		state->m_value = p_states->m_value;
		state->m_stage = p_states->m_stage;
		pass->FUN_004e5ea0(&m_nodes[m_numNodes++]);
	}
}

// FUNCTION: LEGORACERS2 0x4e5f30
int cMaterialList::FUN_004e5f30(sMaterial* p_material, sMaterialDesc* p_desc, int p_flag)
{
	if (!g_display.FUN_004e5f90(p_material, p_desc, p_flag)) {
		m_numMaterials = m_savedNumMaterials;
		m_numNodes = m_savedNumNodes;
		m_index[p_desc->m_tex.m_mask] = 0xff;
		return 0;
	}

	return 1;
}

// Validates a material on the device: sets the passes up for a test triangle list and asks
// Direct3D whether it can render it (ValidateDevice), dropping the mip filter setting if it cannot.
// Returns 0 when the device cannot do the material. With p_flag 1 nothing is tested.
// FUNCTION: LEGORACERS2 0x4e5f90
int cDisplay::FUN_004e5f90(sMaterial* p_material, sMaterialDesc* p_desc, int p_flag)
{
	int result;
	if (p_flag == 1) {
		return 1;
	}
	{
		sTexSet* tex = &p_desc->m_tex;
		cRenderSource* source = p_desc->m_source;
		result = 1;
		IDirect3DVertexBuffer8* vertexBuffer;
		IDirect3DIndexBuffer8* indexBuffer;
		IDirect3DBaseTexture8* saved[4]; // 4 in the original (frame 0x64); more entries would overrun it
		DWORD validatePasses;
		D3DMATERIAL8 d3dMaterial;
		int i;

		ResetStates();

		// the original's store order: per colour b, g, r, a
		d3dMaterial.Ambient.b = 0.5f;
		d3dMaterial.Ambient.g = 0.5f;
		d3dMaterial.Ambient.r = 0.5f;
		d3dMaterial.Ambient.a = 0.5f;
		d3dMaterial.Diffuse.b = 1.0f;
		d3dMaterial.Diffuse.g = 1.0f;
		d3dMaterial.Diffuse.r = 1.0f;
		d3dMaterial.Diffuse.a = 0.5f;
		d3dMaterial.Emissive.b = 0.1f;
		d3dMaterial.Emissive.g = 0.1f;
		d3dMaterial.Emissive.r = 0.1f;
		d3dMaterial.Emissive.a = 0.5f;
		d3dMaterial.Specular.b = 0.2f;
		d3dMaterial.Specular.g = 0.2f;
		d3dMaterial.Specular.r = 0.2f;
		d3dMaterial.Specular.a = 0.5f;
		d3dMaterial.Power = 0.3f;
		m_device->SetMaterial(&d3dMaterial);

		IDirect3DDevice8* device = m_device; // C1: the original loads the device before the arguments
		int fvf = source->m_unk0x30[2];
		device->CreateVertexBuffer(source->VTable0x2c() * 3, 8, fvf, D3DPOOL_DEFAULT, &vertexBuffer);
		m_device->CreateIndexBuffer(6, 8, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &indexBuffer);

		int shader = source->m_unk0x30[2];
		int stride = source->VTable0x2c();
		if (vertexBuffer == 0) {
			m_unk0xc761c = 0;
			if (m_unk0xc7620 != shader) {
				m_unk0xc7620 = shader;
				m_device->SetVertexShader(shader);
			}
		} else if ((IDirect3DVertexBuffer8*) m_unk0xc761c != vertexBuffer) {
			m_unk0xc761c = (int) vertexBuffer;
			m_device->SetStreamSource(0, vertexBuffer, stride);
			if (m_unk0xc7620 != shader) {
				m_unk0xc7620 = shader;
				m_device->SetVertexShader(shader);
			}
		}
		m_device->SetIndices(indexBuffer, 0);

		for (i = 0; i < tex->m_count; i++) {
			if (tex->m_entries[i].m_index != -1) {
				cTexture* texture = &m_textures[m_unk0x22cdc[tex->m_entries[i].m_index]];
				saved[i] = texture->m_d3dTextures[1];
				if (saved[i] == 0) {
					FUN_004d9160(texture);
					texture->FUN_004da020();
				}
			}
		}

		int pass = 1;
		int valid = m_materialList.FUN_004e1e20(tex, 0);
		while (valid == 1) {
			if (FUN_004e1950(m_device->ValidateDevice(&validatePasses)) != 0) {
				for (i = 0; i < p_material->m_numPasses; i++) {
					p_material->m_passes[i].FUN_004e2490();
				}
				if (FUN_004e1950(m_device->ValidateDevice(&validatePasses)) != 0) {
					ResetStates();
					result = 0;
					break;
				}
			}
			valid = m_materialList.FUN_004e1e20(tex, pass++);
		}

		for (i = tex->m_count - 1; i >= 0; i--) {
			if (tex->m_entries[i].m_index != -1 && saved[i] == 0) {
				cTexture* texture = &m_textures[m_unk0x22cdc[tex->m_entries[i].m_index]];
				IDirect3DBaseTexture8* d3dTexture = texture->m_d3dTextures[1];
				if (d3dTexture != 0) {
					if (texture->m_d3d.m_cube == 1) {
						d3dTexture->Release();
					} else {
						d3dTexture->Release();
					}
					texture->m_d3dTextures[1] = 0;
				}
			}
		}

		indexBuffer->Release();
		vertexBuffer->Release();
		m_unk0xc761c = 0;
		if (m_unk0xc7620 != 0x1c4) {
			m_unk0xc7620 = 0x1c4;
			m_device->SetVertexShader(0x1c4);
		}
		m_device->SetIndices(0, 0);
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x4e6360
void cMaterialList::FUN_004e6360(int p_id, int p_other)
{
	m_index[p_id] = m_index[p_other];
}

// FUNCTION: LEGORACERS2 0x4e6380
int cDisplay::FUN_004e6380()
{
	return m_materialList.FUN_004e1c80(0x18);
}

