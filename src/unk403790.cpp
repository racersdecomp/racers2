// Unit 0x403790 - 0x403870, between carbuildercollision.cpp and carbuilderbrick.cpp: the brick model / position
// helpers of cLegoBrickObject (the PS2 build has them in their own file, apart from the class's main file).
// Like every includer of maths.h it starts with the 2 pi initialiser 0x403790 / 0x4037a0 (compiler-generated, not
// annotated), reading this unit's pi 0x52f2fc and writing its 2 pi copy 0x5538b8.

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x52f2fc
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "carbuilderbrick.h"
#include "generalmobile.h"

#include "maths.h"

// FUNCTION: LEGORACERS2 0x4037b0
void cLegoBrickObject::ChangeBrickModel(int p_a, int p_b, cModel* p_model)
{
	if (p_model != 0) {
		m_unk0x48->m_unk0x08 = p_model;
		m_model = p_model;
		m_unk0xcc = p_a;
		m_unk0xd0 = p_b;
	}
}

// FUNCTION: LEGORACERS2 0x4037e0
cModel* cLegoBrickObject::GetModelPointer()
{
	return m_unk0x48->m_unk0x08;
}

// FUNCTION: LEGORACERS2 0x4037f0
void cLegoBrickObject::MoveThisBrick(const Vector* p_delta)
{
	cUnk0x54* base = (cUnk0x54*) ((char*) this + 0x58);
	Vector target = *base->GetPos();
	target += *p_delta;
	base->SetPos(&target);
}

// FUNCTION: LEGORACERS2 0x403850
void cLegoBrickObject::FUN_00403850(const Vector* p_pos)
{
	cUnk0x54* base = (cUnk0x54*) ((char*) this + 0x58);
	base->SetPos((Vector*) p_pos);
}
