#include "dustpuffs.h"

#include "debug.h"
#include "maths.h"

#include <string.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x4706f0/0x470700, g_twoPi at 0x571c94).

// The original path of this file, as its assertions embed it (see LR2_ASSERT_AT in stubs.h).
#define DUSTPUFFS_FILE "C:\\Dev\\Lego Racers 2\\Game Code\\Effects\\Dust Puffs.cpp"

// FUNCTION: LEGORACERS2 0x470710
cDustPuffs::cDustPuffs() : m_head(0), m_tail(0), m_texture(-1)
{
}

// FUNCTION: LEGORACERS2 0x470740
void cDustPuffs::VTable0x00()
{
	for (int i = 0; i < 0x200; i++) {
		m_nodes[i] = 0;
	}

	// Original line 47 of Dust Puffs.cpp.
	LR2_ASSERT_AT(47, DUSTPUFFS_FILE, !FUN_004707b0(), "Object Already Initialised");

	m_texture = FUN_inline_EffectView()->FUN_004c0b70("game data\\common\\textures\\Smoke\\smoke001.tga", 0, -1, 1, 1);
	m_head = 0;
	m_tail = 0;
	g_unk0x67a318.FUN_004bd480(this);
}

// FUNCTION: LEGORACERS2 0x4707b0
int cDustPuffs::FUN_004707b0()
{
	return m_texture != -1;
}

// FUNCTION: LEGORACERS2 0x4707c0
void cDustPuffs::FUN_004707c0()
{
	for (unsigned int i = 0; i < 0x200; i++) {
		m_head = i;
		if (FUN_00470ba0(m_nodes[i])) {
			FUN_00470bb0(i);
		}
		m_nodes[i] = 0;
	}

	m_head = 0;
	m_tail = 0;
}

// FUNCTION: LEGORACERS2 0x470810
void cDustPuffs::VTable0x10()
{
	FUN_004707c0();
	g_unk0x67a318.FUN_004bd4a0(this);
	FUN_inline_EffectView()->FUN_004c0ee0(m_texture, 1);
	m_texture = -1;
}

// FUNCTION: LEGORACERS2 0x470850
int cDustPuffs::VTable0x04()
{
	unsigned int end = FUN_inline_End();
	for (unsigned int i = m_head; i < end; i++) {
		if (!FUN_004708c0(m_nodes[i & 0x1ff])) {
			FUN_00470bb0(i & 0x1ff);
		}
	}

	return 1;
}

// The fade rates are function-local statics with dynamic (guarded) initialisers whose values the
// optimiser folds, which an inline call in the initialiser reproduces.
inline float FUN_inline_Recip(float p_x)
{
	return 1.0f / p_x;
}

// FUNCTION: LEGORACERS2 0x4708c0
int cDustPuffs::FUN_004708c0(sUnk0x67a318Node* p_node)
{
	if (!FUN_00470ba0(p_node)) {
		return 0;
	}

	// GLOBAL: LEGORACERS2 0x571c8c
	// ?$S5@?4??FUN_004708c0@cDustPuffs@@QAEHPAUsUnk0x67a318Node@@@Z@4EA

	// GLOBAL: LEGORACERS2 0x571c98
	// ?s_fadeIn@?4??FUN_004708c0@cDustPuffs@@QAEHPAUsUnk0x67a318Node@@@Z@4MA

	static float s_fadeIn = FUN_inline_Recip(5.0f);

	// GLOBAL: LEGORACERS2 0x571c90
	// ?s_fadeOut@?4??FUN_004708c0@cDustPuffs@@QAEHPAUsUnk0x67a318Node@@@Z@4MA

	static float s_fadeOut = FUN_inline_Recip(10.0f);

	int age = p_node->m_unk0x4c;
	if (age >= 15) {
		return 0;
	}

	float fade;
	if (age < 5) {
		fade = age * s_fadeIn;
	}
	else {
		fade = 1.0f - (age - 5) * s_fadeOut;
	}

	fade *= 255.0f;
	sColorBGRA color = *(sColorBGRA*) &p_node->m_unk0x0c;
	unsigned int alpha = FUN_inline_ClampByte(FUN_inline_FloatToInt(fade));
	color.FUN_inline_Scale(alpha);
	p_node->m_unk0x1c = *(unsigned int*) &color;
	p_node->m_unk0x4c++;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4709e0
void cDustPuffs::VTable0x08()
{
	FUN_inline_EffectView()->m_unk0x7c->VTable0x00(4, 0, this, 0);
}

// FUNCTION: LEGORACERS2 0x470a00
void cDustPuffs::VTable0x0c(int p_a)
{
	FUN_inline_EffectView()->VTable0x124(5);

	unsigned int end = FUN_inline_End();
	unsigned int i = m_head;

	for (; i < end; i++) {
		sUnk0x67a318Node* node = m_nodes[i & 0x1ff];
		if (FUN_00470ba0(node)) {
			FUN_inline_EffectView()->FUN_inline_SetSprite(node->m_unk0x20.m_unk0x00, node->m_unk0x48, node->m_unk0x38, node->m_unk0x34);
			break;
		}
	}

	for (i = m_head; i < end; i++) {
		sUnk0x67a318Node* node = m_nodes[i & 0x1ff];
		if (FUN_00470ba0(node)) {
			FUN_inline_EffectView()->VTable0x148(node);
		}
	}

	FUN_inline_EffectView()->VTable0x124(6);
}

// FUNCTION: LEGORACERS2 0x470ad0
void cDustPuffs::FUN_00470ad0(const sVec3* p_pos, const unsigned int* p_color, float p_size, float p_unused)
{
	if (FUN_inline_EffectView()->m_unk0x4d0 > 3) {
		sUnk0x67a318Node* node = FUN_00470c00();
		if (node) {
			node->m_unk0x1c = *p_color;
			node->m_unk0x0c = *p_color;
			node->m_unk0x38 = p_size;
			node->m_unk0x3c = p_size;
			node->m_unk0x34 = 0.25f;
			node->m_unk0x10 = *p_pos;
			node->m_unk0x4c = 0;
			node->m_unk0x48 = 2;
			node->m_unk0x20 = sUnk0x67a318Tex(m_texture, sVec2(0.0f, 0.0f), sVec2(1.0f, 1.0f));
		}
	}
}

// FUNCTION: LEGORACERS2 0x470ba0
int cDustPuffs::FUN_00470ba0(sUnk0x67a318Node* p_node)
{
	return p_node != 0;
}

// FUNCTION: LEGORACERS2 0x470bb0
int cDustPuffs::FUN_00470bb0(unsigned int p_index)
{
	if (!FUN_00470ba0(m_nodes[p_index])) {
		return 0;
	}

	g_unk0x67a318.FUN_004bd590(m_nodes[p_index]);
	m_nodes[p_index] = 0;
	m_head++;
	return 1;
}

// FUNCTION: LEGORACERS2 0x470c00
sUnk0x67a318Node* cDustPuffs::FUN_00470c00()
{
	sUnk0x67a318Node* node = g_unk0x67a318.FUN_004bd4f0();
	if (!node) {
		return 0;
	}

	if (m_tail >= 0xffffffff) {
		FUN_004707c0();
	}

	unsigned int index = m_tail++ & 0x1ff;
	if (FUN_00470ba0(m_nodes[index])) {
		FUN_00470bb0(index);
	}

	m_nodes[index] = node;
	return node;
}
