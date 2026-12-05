// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x532f54
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "flarelist.h"

#include "maths.h"

// Compiler-generated: the maths.h 2 pi initialiser (0x476f10/0x476f20).

// FUNCTION: LEGORACERS2 0x476f30
void cEffectFlares::Initialise()
{
	int i;
	for (i = 0; i < 3; i++) {
		LoadFlareTexture(i, 1);
	}

	m_count = 0;
	m_Checking = 0;

	sFlareEntry* entry;
	for (i = 0, entry = m_entries; i < 0x100; i++, entry++) {
		entry->m_node = 0;
		entry->m_attach = 0;
	}
}

// FUNCTION: LEGORACERS2 0x476f70
void cEffectFlares::Shutdown()
{
	int i;
	for (i = 0; i < 0x100; i++) {
		g_unk0x67a318.FreeParticle(m_entries[i].m_node);
		m_entries[i].m_node = 0;
	}

	m_count = 0;

	for (i = 2; i >= 0; i--) {
		LoadFlareTexture(i, 0);
	}
}

// FUNCTION: LEGORACERS2 0x476fc0
int cEffectFlares::Update()
{
	sFlareEntry* entry = m_entries;
	for (int i = 0; i < m_count; entry++) {
		if (entry->m_node) {
			i++;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x476ff0
void cEffectFlares::Render()
{
	if (m_count) {
		sFlareEntry* entry = m_entries;
		FUN_inline_EffectView()->VTable0x68();

		for (int i = 0; i != m_count; entry++) {
			cParticle* node = entry->m_node;
			if (node) {
				if (entry->m_attach) {
					PositionFlareAtParent(entry);
				}

				Vector screen;
				FUN_inline_EffectView()->VTable0x60(&node->m_unk0x10, &screen);
				float angle = (screen.m_x + screen.m_y) * g_pi * 0.5f;
				node->m_unk0x40 = FUN_inline_FloatToInt(angle * (256.0f / (g_pi * 2.0f))) & 0xff;
				cUnk0x549dfcEffectView* view = FUN_inline_EffectView();
				int depth = view->FUN_004bdf00(&node->m_unk0x10);
				cUnk0x549dfcEffectView* view2 = FUN_inline_EffectView();
				view2->m_unk0x7c->VTable0x00(2, 0, node, depth);
				i++;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4770d0
void cEffectFlares::LoadFlareTexture(int p_index, int p_load)
{
	if (p_load) {
		switch (p_index) {
		case 0:
			m_textures[0] = FUN_inline_EffectView()->LoadTexture("game data\\common\\textures\\bh_flare.tga", 0, -1, 1, 1);
			break;
		case 1:
			m_textures[1] = FUN_inline_EffectView()->LoadTexture("Game Data\\Common\\Effects\\Common\\Textures\\flares\\light_flare.tga", 0, -1, 1, 1);
			break;
		case 2:
			m_textures[2] = FUN_inline_EffectView()->LoadTexture("Game Data\\Common\\Effects\\Common\\Textures\\flares\\floaty_flare.tga", 0, -1, 1, 1);
			break;
		}
	}
	else {
		FUN_inline_EffectView()->UnloadTexture(m_textures[p_index], 1);
	}
}

// Plain 4-byte colour POD (matches PS2 cParticle::SetColour(cBGRA) without a user copy ctor,
// so VC6 loads p_desc->m_color into eax without advancing the local-pass round-robin cursor).
struct sFlareColorPOD {
	unsigned char m_b;
	unsigned char m_g;
	unsigned char m_r;
	unsigned char m_a;
};

static inline void FUN_inline_SetFlareNodeColor(cParticle* p_node, sFlareColorPOD p_color)
{
	*(sFlareColorPOD*) &p_node->m_unk0x1c = p_color;
}

// FUNCTION: LEGORACERS2 0x477170
int cEffectFlares::StartFlare(sFlareDesc* p_desc)
{
	sFlareEntry* entry = m_entries;
	int i;
	for (i = 0; i < 0x100; i++) {
		if (!entry[i].m_node) {
			break;
		}
	}

	if (i == 0x100) {
		return -1;
	}

	cParticle* node = g_unk0x67a318.GetParticle();
	if (!node) {
		return -1;
	}

	m_count++;
	entry = &m_entries[i];
	entry->m_node = node;
	entry->m_attach = p_desc->m_attach;

	if (m_textures[p_desc->m_texture] == -1) {
		LoadFlareTexture(p_desc->m_texture, 1);
	}

	FUN_inline_SetFlareNodeColor(node, *(sFlareColorPOD*) &p_desc->m_color);
	entry->m_color = p_desc->m_color.m_value;
	node->m_unk0x48 = 2;
	node->FUN_inline_SetSize(p_desc->m_size, p_desc->m_size); // orig: fld size; fld size; fstp 0x38; fstp 0x3c
	node->m_unk0x34 = 1.0f;
	node->m_unk0x20 = sUnk0x67a318Tex(m_textures[p_desc->m_texture], sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));

	Vector zero = {0.0f, 0.0f, 0.0f};
	node->m_unk0x00 = zero;

	if (p_desc->m_attach) {
		entry->m_offset = p_desc->m_pos;
		PositionFlareAtParent(entry);
	}
	else {
		node->m_unk0x10 = p_desc->m_pos;
	}

	cRandomFloat* rf = &GetRandomWrapper()->m_float1;
	node->m_unk0x4cf = (rf->FUN_inline_Next() - 1.0f) * 0.5f;
	node->m_unk0x50 = 0.5f;
	node->m_unk0x54 = i;
	return i;
}

// FUNCTION: LEGORACERS2 0x477350
void cEffectFlares::StopFlare(int p_handle)
{
	if (p_handle >= 0 && p_handle < 0x100) {
		g_unk0x67a318.FreeParticle(m_entries[p_handle].m_node);
		m_entries[p_handle].m_node = 0;
		m_count--;
	}
}

// FUNCTION: LEGORACERS2 0x4773a0
void cEffectFlares::SetBrightness(int p_handle, float p_alpha)
{
	sColorBGRA color = *(sColorBGRA*) &m_entries[p_handle].m_color;
	color.FUN_inline_Scale(FUN_inline_ClampByte(FUN_inline_FloatToInt(p_alpha * 255.0f)));
	m_entries[p_handle].m_node->m_unk0x1c = *(unsigned int*) &color;
}

// FUNCTION: LEGORACERS2 0x477440
void cEffectFlares::PositionFlareAtParent(sFlareEntry* p_entry)
{
	Vector pos = p_entry->m_offset;
	Matrix matrix;
	matrix.FUN_004a4d30(&((sUnk0x48Placement*) p_entry->m_attach->m_unk0x48)->m_rot);
	pos.FUN_004a4e00(matrix);

	cParticle* node = p_entry->m_node;
	sUnk0x48Placement* placement = (sUnk0x48Placement*) p_entry->m_attach->m_unk0x48;
	pos += placement->m_pos;
	node->m_unk0x10 = pos;
}
