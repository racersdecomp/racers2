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

// UNIT-COUNT-PAD: 14 symbols; the file-context tie (G10) of the material builder 0x4e2850 (tools/header_pads.tsv).
// op126 (header batch 12-15), full cmp.sh per size after son96's bgra.h -1: 0 = 97.59, 9 = 95.00, 10..12 = 97.16,
// 13 = 94.76, 14 and 15 = 100.00, 16/17 = 99.81. The closure has no missing PS2 declaration (son98's cMaterial /
// cRenderer / cRenderCache candidates are already declared under FUN_ names). op130: 14 -> 30 because the 16
// constant (D3DTEXTURESTAGESTATETYPE) casts before the builder became D3DTSS_ enumerators (one symbol per explicit
// cast, vc6_g10.md 7.1; enum 14 = 97.35, enum 30 = 100.00). PS2 has no counterpart (PS2 Renderer Setup.cpp is empty
// stubs, no file statics); no strings or unexplained functions in 0x4e1930..0x4e2850. The real declarations are not identified.
// resolve-pads (g10solve --resolve-pads): was 30, exact D = 0-1,9,11,15-16,25,36-39,42,44
// resolve-pads (g10solve --resolve-pads): was 2, exact D = 3,14-17,20,22,42-43,51,53,57-58
// resolve-pads (g10solve --resolve-pads): was 5, exact D = 6-9,12,14,34-35,43,45,49-50,59
// resolve-pads (g10solve --resolve-pads): was 2, exact D = 2,13-16,19,21,41-42,50,52,56-57
// resolve-pads (g10solve --resolve-pads): was 4, exact D = 2,13-16,19,21,41-42,50,52,56-57
// resolve-pads (g10solve --resolve-pads): was 6, exact D = 8-9,17,19,23-24,33,44-47,50,52
extern int g_tempRsPad0, g_tempRsPad1, g_tempRsPad2, g_tempRsPad3, g_tempRsPad4, g_tempRsPad5, g_tempRsPad6, g_tempRsPad7, g_tempRsPad8, g_tempRsPad9, g_tempRsPad10, g_tempRsPad11, g_tempRsPad12, g_tempRsPad13;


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
	case D3DTOP_DISABLE:
		bit = D3DTEXOPCAPS_DISABLE;
		break;
	case D3DTOP_SELECTARG1:
		bit = D3DTEXOPCAPS_SELECTARG1;
		break;
	case D3DTOP_SELECTARG2:
		bit = D3DTEXOPCAPS_SELECTARG2;
		break;
	case D3DTOP_MODULATE:
		bit = D3DTEXOPCAPS_MODULATE;
		break;
	case D3DTOP_MODULATE2X:
		bit = D3DTEXOPCAPS_MODULATE2X;
		break;
	case D3DTOP_MODULATE4X:
		bit = D3DTEXOPCAPS_MODULATE4X;
		break;
	case D3DTOP_ADD:
		bit = D3DTEXOPCAPS_ADD;
		break;
	case D3DTOP_ADDSIGNED:
		bit = D3DTEXOPCAPS_ADDSIGNED;
		break;
	case D3DTOP_ADDSIGNED2X:
		bit = D3DTEXOPCAPS_ADDSIGNED2X;
		break;
	case D3DTOP_SUBTRACT:
		bit = D3DTEXOPCAPS_SUBTRACT;
		break;
	case D3DTOP_ADDSMOOTH:
		bit = D3DTEXOPCAPS_ADDSMOOTH;
		break;
	case D3DTOP_BLENDDIFFUSEALPHA:
		bit = D3DTEXOPCAPS_BLENDDIFFUSEALPHA;
		break;
	case D3DTOP_BLENDTEXTUREALPHA:
		bit = D3DTEXOPCAPS_BLENDTEXTUREALPHA;
		break;
	case D3DTOP_BLENDFACTORALPHA:
		bit = D3DTEXOPCAPS_BLENDFACTORALPHA;
		break;
	case D3DTOP_BLENDTEXTUREALPHAPM:
		bit = D3DTEXOPCAPS_BLENDTEXTUREALPHAPM;
		break;
	case D3DTOP_BLENDCURRENTALPHA:
		bit = D3DTEXOPCAPS_BLENDCURRENTALPHA;
		break;
	case D3DTOP_PREMODULATE:
		bit = D3DTEXOPCAPS_PREMODULATE;
		break;
	case D3DTOP_MODULATEALPHA_ADDCOLOR:
		bit = D3DTEXOPCAPS_MODULATEALPHA_ADDCOLOR;
		break;
	case D3DTOP_MODULATECOLOR_ADDALPHA:
		bit = D3DTEXOPCAPS_MODULATECOLOR_ADDALPHA;
		break;
	case D3DTOP_MODULATEINVALPHA_ADDCOLOR:
		bit = D3DTEXOPCAPS_MODULATEINVALPHA_ADDCOLOR;
		break;
	case D3DTOP_MODULATEINVCOLOR_ADDALPHA:
		bit = D3DTEXOPCAPS_MODULATEINVCOLOR_ADDALPHA;
		break;
	case D3DTOP_BUMPENVMAP:
		bit = D3DTEXOPCAPS_BUMPENVMAP;
		break;
	case D3DTOP_BUMPENVMAPLUMINANCE:
		bit = D3DTEXOPCAPS_BUMPENVMAPLUMINANCE;
		break;
	case D3DTOP_DOTPRODUCT3:
		bit = D3DTEXOPCAPS_DOTPRODUCT3;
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
int cMaterialList::FUN_004e1e20(cTextureBlends* p_tex, int p_pass)
{
	sMaterial* material = FUN_004e24c0(p_tex->m_effects);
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

	int texture = m_textureRedirection[p_value];
	int* cache = (int*) m_stageTextures;
	if (cache[0] != texture) {
		cache[0] = texture;
		m_device->SetTexture(0, m_textures[texture].m_d3dTextures[1]);
	}
	SetTextureStageState(0, D3DTSS_MIPFILTER, 2);
	SetTextureStageState(0, D3DTSS_ADDRESSU, 3);
	SetTextureStageState(0, D3DTSS_ADDRESSV, 3);
}

// FUNCTION: LEGORACERS2 0x4e1f20
int cDisplay::DoesMapTypeUseAlphaChannel(int p_value)
{
	switch (p_value) {
	case tMapTypeGloss:
		return 1;
	case tMapTypeBump:
		return FUN_004e6380() != 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4e1f50
int cDisplay::DoesMapTypeHaveCoordSet(int p_value)
{
	switch (p_value) {
	case tMapTypeSpecular:
		return 0;
	case tMapTypeBump:
		return FUN_004e6380() != 1;
	case tMapTypeReflect:
		return 0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4e1f80
int cDisplay::DoesMapTypeModifyVertices(int p_value)
{
	switch (p_value) {
	case tMapTypeSpecular:
		return 0;
	case tMapTypeBump:
		return 1;
	case tMapTypeReflect:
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
	SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
	SetTextureStageState(0, D3DTSS_COLOROP, 4);
	SetTextureStageState(0, D3DTSS_COLORARG1, 2);
	SetTextureStageState(0, D3DTSS_COLORARG2, 0);
	SetTextureStageState(0, D3DTSS_ALPHAOP, 4);
	SetTextureStageState(0, D3DTSS_ALPHAARG1, 2);
	SetTextureStageState(0, D3DTSS_ALPHAARG2, 0);
	SetTextureStageState(0, D3DTSS_MIPFILTER, 1);
	SetTextureStageState(1, D3DTSS_COLOROP, 1);
	SetTextureStageState(1, D3DTSS_ALPHAOP, 1);
}

// Opaque white with the given alpha (inferred helper: the expression is written three times below; no PS2 pair).
inline int AlphaColour(int p_alpha) { return p_alpha << 24 | 0xffffff; }

// Applies the render states of a pass and sets up its textures. Returns m_unk0x2c.
// FUNCTION: LEGORACERS2 0x4e2160
int sRenderPass::FUN_004e2160(cTextureBlends* p_tex)
{
	for (sRenderStateNode* node = m_head; node != 0; node = node->m_next) {
		sRenderState* rs = &node->m_state;
		if (rs->m_type == 1) {
			g_display.SetTextureStageState(
				rs->m_stage,
				(D3DTEXTURESTAGESTATETYPE) rs->m_state,
				rs->m_value
			);
		}
		else if (rs->m_type == 0) {
			g_display.SetRenderState((D3DRENDERSTATETYPE) rs->m_state, rs->m_value);
		}
		else {
			int state;
			int alpha;
			switch (rs->m_type) {
			case c_renderStateSource2:
				// An empty display member (FOLDED 0x479030), called before the value is fetched.
				g_display.FUN_00479030();
				{
				state = rs->m_state;
				g_display.SetRenderState((D3DRENDERSTATETYPE) state, g_display.FUN_004dff90());
				}
				break;
			case c_renderStateSource3:
				g_display.FUN_00479030();
				{
				state = rs->m_state;
				g_display.SetRenderState((D3DRENDERSTATETYPE) state, g_display.FUN_004dffa0());
				}
				break;
			case c_renderStateAlpha:
				{
				alpha = FloatToInt(g_display.m_drawMaterial.Ambient.a * 255.0f);
				state = rs->m_state;
				g_display.SetRenderState((D3DRENDERSTATETYPE) state, AlphaColour(alpha));
				}
				break;
			case c_renderStateAlphaScaled:
				{
				alpha = FloatToInt(g_display.GetAmbientAlpha() * g_display.m_customAlpha * 255.0f);
				state = rs->m_state;
				g_display.SetRenderState((D3DRENDERSTATETYPE) state, AlphaColour(alpha));
				}
				break;
			case c_renderStateAlphaInvScaled:
				g_display.SetRenderState(
					(D3DRENDERSTATETYPE) rs->m_state,
					AlphaColour(FloatToInt((1.0f - g_display.GetFade()) * g_display.m_drawMaterial.Ambient.a * 255.0f))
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
				cTextureBlend* entry = p_tex->FUN_inline_FindBlend(*slot);
				unsigned int texcoord = (((int) entry->m_coordIndex & 0xfffffff0U) << 12) | ((int) entry->m_coordIndex & 0xf);
				int texture = g_display.m_textureRedirection[entry->m_textureIndex];
				if (*cache != texture) {
					*cache = texture;
					g_display.m_device->SetTexture(stage, g_display.m_textures[texture].m_d3dTextures[1]);
				}

				g_display.SetTextureStageState(stage, D3DTSS_ADDRESSU, g_display.m_unk0x4fc[entry->m_tilingInfo & 5]);
				g_display.SetTextureStageState(stage, D3DTSS_ADDRESSV, g_display.m_unk0x4fc[entry->m_tilingInfo & 10]);
				g_display.SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, texcoord);
				g_display.FUN_004dfb60(entry, stage);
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
		if (node->m_state.m_type == 1 && node->m_state.m_state == D3DTSS_MIPFILTER) {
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

// The material id read through a small inline accessor (fx23): the material builders pass
// GetMaterialId(&p_group->m_layers) to FUN_004e27c0. An inline call is different IL from the direct field read: it
// fixes the scratch register of the argument load in both builders (0x4e4fd0 97.7 -> 100) and, with its extra
// caller IL, the inliner budget and `this`'s register priority in 0x4e2850 (95.9 -> 98.7). Probably an inline
// member of cTextureBlends in the original (same IL); kept file-local so the header is untouched.
inline int GetMaterialId(cTextureBlends* p_tex) { return p_tex->m_effects; }

// FUNCTION: LEGORACERS2 0x4e2750
inline void cTextureBlends::FUN_004e2750(unsigned int p_id)
{
	short count = m_numEffects;
	short i;
	for (i = 0; i < count; i++) {
		if ((unsigned int) m_blends[i].m_effect == p_id) {
			int n = i;
			if (n < count - 1) {
				do {
					m_blends[n] = m_blends[n + 1];
					i++;
					n = i;
				} while (n < m_numEffects - 1);
			}
			m_numEffects--;
			break;
		}
	}
	m_effects = m_effects & ~(1 << p_id);
}

// Drops every texture whose kind is not in the mask, then narrows the mask. One helper used three times by
// 0x4e24f0 (nih1): the nested inline share (I2, ibud2 rule 4) calls the removal at the first two uses and
// expands it at the third, where the entry copy is called. The shares need the GetMaterialId reads in
// 0x4e24f0's retry loop (candidate sites after the third use).
inline void cTextureBlends::KeepKinds(unsigned int p_mask)
{
	for (short i = 0; i < m_numEffects; i++) {
		if ((p_mask & (1 << m_blends[i].m_effect)) == 0) {
			FUN_004e2750(m_blends[i].m_effect);
		}
	}
	m_effects = m_effects & p_mask;
}

// Finds a material for the description; when the hardware cannot do it, textures are dropped from
// the description (lowest tier first) and the builders are tried again.
// FUNCTION: LEGORACERS2 0x4e24f0
void cDisplay::CreateRenderSetup(cRenderGroup& p_group)
{
	cTextureBlends* tex = &p_group.m_layers;
	unsigned int origMask = p_group.m_layers.m_effects;
	int i;

	for (i = 0; i < p_group.m_layers.m_numEffects; i++) {
		SetTextureCoordModifier(&p_group.m_layers.m_blends[i], 0);
	}

	unsigned int id0 = tex->m_effects;
	cMaterialList* list = &m_materialList;
	if (list->FUN_004e24c0(id0) != 0) {
		return;
	}

	if (m_detailLevel < 2) {
		unsigned int keep = tex->m_effects & 0xfffffdff;
		tex->KeepKinds(keep);
		tex->KeepKinds(keep & 0xfffffffd);
	}

	for (;;) {
		if (list->FUN_004e2850(&p_group, m_nvidia) == 1) {
			list->FUN_004e6360(origMask, GetMaterialId(tex));
			return;
		}
		if (list->FUN_004e4fd0(&p_group, m_nvidia) == 1) {
			list->FUN_004e6360(origMask, GetMaterialId(tex));
			return;
		}

		unsigned int before = GetMaterialId(tex);
		unsigned int kept = list->FUN_004e1c30(before);
		tex->KeepKinds(kept);
		if (list->FUN_004e24c0(GetMaterialId(tex)) != 0) {
			list->FUN_004e6360(origMask, GetMaterialId(tex));
			return;
		}
		if (tex->m_effects == before) {
			return;
		}
	}
}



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
// lists and the stage values of a material for the description's texture mask p_group->m_layers.m_mask.
// Returns 1 when a material was built (FUN_004e5f30 validates it on the device).
// The per-case locals `id` and `caps` emit no code; they are front-end IL (xr11, XR11b): +45 and +25 IL raise the
// inliner budget (2 * IL size) so 53 of the sRenderState(int,int,int) array inits stay out of line, as in the original.
// FUNCTION: LEGORACERS2 0x4e2850
int cMaterialList::FUN_004e2850(cRenderGroup* p_group, int p_nvidia)
{
	sMaterial* material;
	sRenderStateNode* node;

	switch ((int) p_group->m_layers.m_effects) {
	case 0:
		material = FUN_004e27c0(0);
		material->m_numPasses = 1;
		node = &m_nodes[m_numNodes++];
		material->m_passes[0].FUN_004e5e70(node, 0, 1, 1);
		return 1;
	case (1 << tMapTypeBase): {
		// UNSURE-NAME
		static sRenderState s_opaqueStage0States[9] = {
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
		int id = GetMaterialId(&p_group->m_layers);
		material = FUN_004e27c0(id);
		material->m_numPasses = 1;
		FUN_004e5eb0(material, 0, s_opaqueStage0States, 9);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		return FUN_004e5f30(material, p_group, 1);
	}
	case (1 << tMapTypeSpecular): {
		// UNSURE-NAME
		static sRenderState s_blendStage0States[10] = {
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
		// UNSURE-NAME
		static sRenderState s_blendStage1States[1] = {
			sRenderState(24, 0, 0),
		};
		int id = GetMaterialId(&p_group->m_layers);
		material = FUN_004e27c0(id);
		material->m_numPasses = 2;
		FUN_004e5eb0(material, 0, s_blendStage0States, 10);
		FUN_004e5eb0(material, 1, s_blendStage1States, 1);
		material->m_passes[0].FUN_004e4ea0(1, 0);
		material->m_passes[1].m_unk0x2c = 0;
		return FUN_004e5f30(material, p_group, 1);
	}
	case (1 << tMapTypeReflect): {
		// match-only NAME-FIT: the name (unverified, no PS2 counterpart) puts this array's hash bucket directly before
		// s_0067c0d0 (case 0x241), as in the original .bss (0x67c040 + 9 states = 0x67c0d0). Original address 0x67c040.
		// UNSURE-NAME (NAME-FIT)
		static sRenderState s_baseStageStates[9] = {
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
		// UNSURE-NAME
		static sRenderState s_overlayStage1States[1] = {
			sRenderState(24, 0, 0),
		};
		int id = GetMaterialId(&p_group->m_layers);
		material = FUN_004e27c0(id);
		material->m_numPasses = 2;
		FUN_004e5eb0(material, 0, s_baseStageStates, 9);
		FUN_004e5eb0(material, 1, s_overlayStage1States, 1);
		material->m_passes[0].FUN_004e4ea0(9, 0);
		material->m_passes[1].m_unk0x2c = 0;
		int caps = g_display.AreCubeTexturesAvailable();
		if (caps == 0) {
			material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 0, 0x18, 2);
		}
		else {
			material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 0, 0x18, 3);
		}

		return FUN_004e5f30(material, p_group, 1);
	}
	case (1 << tMapTypeBase) | (1 << tMapTypeAdd):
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
			int id = GetMaterialId(&p_group->m_layers);
			material = FUN_004e27c0(id);
			material->m_numPasses = 1;
			FUN_004e5eb0(material, 0, s_0067c120, 0x3f);
			material->m_passes[0].FUN_004e4ea0(0, 0);
			material->m_passes[0].FUN_004e4ea0(4, 1);
			return 1;
		}
		break;
	case (1 << tMapTypeBase) | (1 << tMapTypeSpecular):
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
			int id = GetMaterialId(&p_group->m_layers);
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
	case (1 << tMapTypeBase) | (1 << tMapTypeReflect):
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
			int id = GetMaterialId(&p_group->m_layers);
			material = FUN_004e27c0(id);
			material->m_numPasses = 2;
			FUN_004e5eb0(material, 0, s_0067d668, 0x3f);
			FUN_004e5eb0(material, 1, s_0067c600, 1);
			material->m_passes[0].FUN_004e4ea0(0, 0);
			material->m_passes[0].FUN_004e4ea0(9, 1);
			material->m_passes[1].m_unk0x2c = 0;
			int caps = g_display.AreCubeTexturesAvailable();
			if (caps == 0) {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 2);
			}
			else {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 3);
			}

			return 1;
		}
		break;
	case (1 << tMapTypeBase) | (1 << tMapTypeAlphaMorph) | (1 << tMapTypeReflect): {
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
				sRenderState(c_renderStateAlpha, 60),
			};
			static sRenderState s_0067c560[3] = {
				sRenderState(141, 0),
				sRenderState(145, 0),
				sRenderState(24, 0, 1),
			};
			int id = GetMaterialId(&p_group->m_layers);
			material = FUN_004e27c0(id);
			material->m_numPasses = 2;
			FUN_004e5eb0(material, 0, s_0067bd78, 0x12);
			FUN_004e5eb0(material, 1, s_0067c560, 3);
			material->m_passes[0].FUN_004e4ea0(0, 0);
			material->m_passes[0].FUN_004e4ea0(9, 1);
			material->m_passes[1].m_unk0x2c = 0;
			int caps = g_display.AreCubeTexturesAvailable();
			if (caps == 0) {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 2);
			}
			else {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 3);
			}

			if (FUN_004e5f30(material, p_group, 0) == 1) {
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
			sRenderState(c_renderStateAlphaScaled, 60),
		};
		static sRenderState s_0067c0d0[5] = {
			sRenderState(1, 2, 0),
			sRenderState(27, 1),
			sRenderState(19, 5),
			sRenderState(20, 6),
			sRenderState(c_renderStateAlphaInvScaled, 60),
		};
		static sRenderState s_0067d228[3] = {
			sRenderState(141, 0),
			sRenderState(145, 0),
			sRenderState(24, 0, 0),
		};
		int id = GetMaterialId(&p_group->m_layers);
		material = FUN_004e27c0(id);
		material->m_numPasses = 3;
		FUN_004e5eb0(material, 0, s_0067da98, 0xc);
		FUN_004e5eb0(material, 1, s_0067c0d0, 5);
		FUN_004e5eb0(material, 2, s_0067d228, 3);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		material->m_passes[1].FUN_004e4ea0(9, 0);
		material->m_passes[2].m_unk0x2c = 0;
		int caps = g_display.AreCubeTexturesAvailable();
		if (caps == 0) {
			material->m_passes[1].FUN_004e5e70(&m_nodes[m_numNodes++], 0, 0x18, 2);
		}
		else {
			material->m_passes[1].FUN_004e5e70(&m_nodes[m_numNodes++], 0, 0x18, 3);
		}

		return FUN_004e5f30(material, p_group, 1);
	}
	case (1 << tMapTypeBase) | (1 << tMapTypeGloss) | (1 << tMapTypeReflect):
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
			int id = GetMaterialId(&p_group->m_layers);
			material = FUN_004e27c0(id);
			material->m_numPasses = 2;
			FUN_004e5eb0(material, 0, s_0067cf38, 0x2f);
			FUN_004e5eb0(material, 1, s_0067db58, 1);
			material->m_passes[0].FUN_004e4ea0(0, 0);
			material->m_passes[0].FUN_004e4ea0(9, 1);
			material->m_passes[1].m_unk0x2c = 0;
			int caps = g_display.AreCubeTexturesAvailable();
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

// The material builder for the second group of material ids (see FUN_004e2850).
// The cases are in the original's DECLARATION order (guard bits and atexit thunks of the statics: 0x11, 0x101,
// 0x21, nine unused, 0x201, 0x205, 3). VC6 lays the bodies of a compare-tree switch out by its own tree walk
// (here 0x11, 0x21, default, 0x205, 3, 0x201, 0x101), not in source order.
// FUNCTION: LEGORACERS2 0x4e4fd0
int cMaterialList::FUN_004e4fd0(cRenderGroup* p_group, int p_nvidia)
{
	sMaterial* material;
	sRenderStateNode* node;

	switch ((int) p_group->m_layers.m_effects) {
	case (1 << tMapTypeBase) | (1 << tMapTypeAdd): {
		// UNSURE-NAME
		static sRenderState s_detailStage0States[9] = {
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
		// UNSURE-NAME
		static sRenderState s_detailStage1States[4] = {
			sRenderState(27, 1),
			sRenderState(15, 0),
			sRenderState(19, 2),
			sRenderState(20, 2),
		};
		material = FUN_004e27c0(GetMaterialId(&p_group->m_layers));
		material->m_numPasses = 2;
		FUN_004e5eb0(material, 0, s_detailStage0States, 9);
		FUN_004e5eb0(material, 1, s_detailStage1States, 4);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		material->m_passes[1].FUN_004e4ea0(4, 0);
		return FUN_004e5f30(material, p_group, 1);
	}
	case (1 << tMapTypeBase) | (1 << tMapTypeSubtract): {
		// UNSURE-NAME
		static sRenderState s_alphaStage0States[8] = {
			sRenderState(1, 4, 0),
			sRenderState(2, 2, 0),
			sRenderState(3, 0, 0),
			sRenderState(4, 2, 0),
			sRenderState(5, 2, 0),
			sRenderState(18, 2, 0),
			sRenderState(1, 1, 1),
			sRenderState(4, 1, 1),
		};
		// UNSURE-NAME
		static sRenderState s_alphaStage1States[5] = {
			sRenderState(1, 2, 0),
			sRenderState(27, 1),
			sRenderState(15, 0),
			sRenderState(19, 1),
			sRenderState(20, 4),
		};
		material = FUN_004e27c0(GetMaterialId(&p_group->m_layers));
		material->m_numPasses = 2;
		FUN_004e5eb0(material, 0, s_alphaStage0States, 8);
		FUN_004e5eb0(material, 1, s_alphaStage1States, 5);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		material->m_passes[1].FUN_004e4ea0(8, 0);
		return FUN_004e5f30(material, p_group, 0);
	}
	case (1 << tMapTypeBase) | (1 << tMapTypeModulate): {
		// UNSURE-NAME
		static sRenderState s_bumpStage0States[7] = {
			sRenderState(1, 2, 0),
			sRenderState(2, 2, 0),
			sRenderState(4, 2, 0),
			sRenderState(5, 2, 0),
			sRenderState(18, 2, 0),
			sRenderState(1, 1, 1),
			sRenderState(4, 1, 1),
		};
		// UNSURE-NAME
		static sRenderState s_bumpStage1States[7] = {
			sRenderState(1, 4, 0),
			sRenderState(2, 2, 0),
			sRenderState(3, 0, 0),
			sRenderState(27, 1),
			sRenderState(15, 0),
			sRenderState(19, 1),
			sRenderState(20, 3),
		};
		material = FUN_004e27c0(GetMaterialId(&p_group->m_layers));
		material->m_numPasses = 2;
		FUN_004e5eb0(material, 0, s_bumpStage0States, 7);
		FUN_004e5eb0(material, 1, s_bumpStage1States, 7);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		material->m_passes[1].FUN_004e4ea0(5, 0);
		return FUN_004e5f30(material, p_group, 0);
	}
	case (1 << tMapTypeBase) | (1 << tMapTypeBump):
		return 0;
		{
			// original (count evidenced by the guard bits; contents guessed): UNREACHABLE. The original declared nine more dynamically initialised statics between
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
	case (1 << tMapTypeBase) | (1 << tMapTypeReflect): {
		// UNSURE-NAME
		static sRenderState s_envStage0States[9] = {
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
		// UNSURE-NAME
		static sRenderState s_envStage1States[4] = {
			sRenderState(27, 1),
			sRenderState(15, 0),
			sRenderState(19, 2),
			sRenderState(20, 2),
		};
		// UNSURE-NAME
		static sRenderState s_envStage2States[1] = {
			sRenderState(24, 0, 0),
		};
		material = FUN_004e27c0(GetMaterialId(&p_group->m_layers));
		material->m_numPasses = 3;
		FUN_004e5eb0(material, 0, s_envStage0States, 9);
		FUN_004e5eb0(material, 1, s_envStage1States, 4);
		FUN_004e5eb0(material, 2, s_envStage2States, 1);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		material->m_passes[1].FUN_004e4ea0(9, 0);
		material->m_passes[2].m_unk0x2c = 0;
		if (g_display.AreCubeTexturesAvailable() == 0) {
			material->m_passes[1].FUN_004e5e70(&m_nodes[m_numNodes++], 0, 0x18, 2);
		}
		else {
			material->m_passes[1].FUN_004e5e70(&m_nodes[m_numNodes++], 0, 0x18, 3);
		}

		return FUN_004e5f30(material, p_group, 1);
	}
	case (1 << tMapTypeBase) | (1 << tMapTypeGloss) | (1 << tMapTypeReflect):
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
			material = FUN_004e27c0(GetMaterialId(&p_group->m_layers));
			material->m_numPasses = 2;
			FUN_004e5eb0(material, 0, s_0067d4b0, 0xf);
			FUN_004e5eb0(material, 1, s_0067d2e8, 1);
			material->m_passes[0].FUN_004e4ea0(0, 0);
			material->m_passes[0].FUN_004e4ea0(9, 1);
			material->m_passes[1].m_unk0x2c = 0;
			if (g_display.AreCubeTexturesAvailable() == 0) {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 2);
			}
			else {
				material->m_passes[0].FUN_004e5e70(&m_nodes[m_numNodes++], 1, 0x18, 3);
			}

			return FUN_004e5f30(material, p_group, 0);
		}
	case (1 << tMapTypeBase) | (1 << tMapTypeSpecular): {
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
		material = FUN_004e27c0(GetMaterialId(&p_group->m_layers));
		material->m_numPasses = 3;
		FUN_004e5eb0(material, 0, s_0067d258, 9);
		FUN_004e5eb0(material, 1, s_0067d2f8, 5);
		FUN_004e5eb0(material, 2, s_0067dd00, 1);
		material->m_passes[0].FUN_004e4ea0(0, 0);
		material->m_passes[1].FUN_004e4ea0(1, 0);
		material->m_passes[2].m_unk0x2c = 0;
		return FUN_004e5f30(material, p_group, 1);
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
int cMaterialList::FUN_004e5f30(sMaterial* p_material, cRenderGroup* p_group, int p_flag)
{
	if (!g_display.FUN_004e5f90(p_material, p_group, p_flag)) {
		m_numMaterials = m_savedNumMaterials;
		m_numNodes = m_savedNumNodes;
		m_index[p_group->m_layers.m_effects] = 0xff;
		return 0;
	}

	return 1;
}

// Validates a material on the device: sets the passes up for a test triangle list and asks
// Direct3D whether it can render it (ValidateDevice), dropping the mip filter setting if it cannot.
// Returns 0 when the device cannot do the material. With p_flag 1 nothing is tested.
// FUNCTION: LEGORACERS2 0x4e5f90
int cDisplay::FUN_004e5f90(sMaterial* p_material, cRenderGroup* p_group, int p_flag)
{
	int result;
	if (p_flag == 1) {
		return 1;
	}
	{
		cTextureBlends* tex = &p_group->m_layers;
		cD3DVertexBuffer* source = (cD3DVertexBuffer*) p_group->m_pVertexBuffer;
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
		int fvf = source->m_entry->m_fvf;
		device->CreateVertexBuffer(source->GetVertexSize() * 3, 8, fvf, D3DPOOL_DEFAULT, &vertexBuffer);
		m_device->CreateIndexBuffer(6, 8, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &indexBuffer);

		int shader = source->m_entry->m_fvf;
		int stride = source->GetVertexSize();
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

		for (i = 0; i < tex->m_numEffects; i++) {
			if (tex->m_blends[i].m_textureIndex != -1) {
				cTexture* texture = &m_textures[m_textureRedirection[tex->m_blends[i].m_textureIndex]];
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

		for (i = tex->m_numEffects - 1; i >= 0; i--) {
			if (tex->m_blends[i].m_textureIndex != -1 && saved[i] == 0) {
				m_textures[m_textureRedirection[tex->m_blends[i].m_textureIndex]].ReleaseSystemCopy();
			}
		}

		indexBuffer->Release();
		vertexBuffer->Release();
		m_unk0xc761c = 0;
		if (m_unk0xc7620 != (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1)) {
			m_unk0xc7620 = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1;
			m_device->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1);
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

