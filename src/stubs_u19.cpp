// Placeholders for code outside unit u19 (0x4d0b40 - 0x4d2c90, splines) that spline.cpp calls.

#include "maths.h"
#include "model.h"

struct sSplineMaterialDesc;

class cSplineMaterialView {
public:
	short FUN_004be050(sSplineMaterialDesc* p_desc, int p_flag);
};

struct sSplineLayer : public sUnk0x08 {
	void FUN_004b5fd0(int p_id, short p_texture, unsigned char p_a, unsigned char p_b);
};

// Real body (the renderer's material creator is not decompiled).
// STUB: LEGORACERS2 0x4be050
short cSplineMaterialView::FUN_004be050(sSplineMaterialDesc* p_desc, int p_flag)
{
	return 0;
}

// Sets a layer of a mesh: the layer id, the texture and two bytes.
// STUB: LEGORACERS2 0x4b5fd0
void sSplineLayer::FUN_004b5fd0(int p_id, short p_texture, unsigned char p_a, unsigned char p_b)
{
	m_unk0x00 = p_id;
	m_unk0x04.m_unk0x00 = p_texture;
	m_unk0x04.m_unk0x02 = p_a;
	m_unk0x04.m_unk0x03 = p_b;
}
