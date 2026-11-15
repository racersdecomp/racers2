// Placeholders for code that cWaterCourse (watercourse.cpp, unit 0x500280) calls but that belongs
// to other units. Remove each one when the real unit arrives.

#include "watercourse.h"

// The sine table and its ready flag belong to maths.cpp's unit (0x578cc0 follows its g_twoPi at
// 0x578cbc); they are not annotated here because the owner will define them.
float g_unk0x578cc0[256];
int g_unk0x5790c0;

// STUB: LEGORACERS2 0x50d860
float FUN_0050d860(int p_n)
{
	float f = 1.0f;
	int i;
	for (i = 1; i <= p_n; i++) {
		f = f * (float) i;
	}

	return f;
}

// STUB: LEGORACERS2 0x4c0770
int cWaterRenderer::FUN_004c0770(const float* p_colour, int p_flag)
{
	return 0;
}

// Triangle strip over a p_width x p_height grid of vertices, two rows per pass, with a repeated
// index at each turn. Written from the disassembly (0x4bdf80, renderer unit).
// STUB: LEGORACERS2 0x4bdf80
void cWaterIndexBuffer::FUN_004bdf80(int p_width, int p_height)
{
	short* p = m_unk0x10;
	int total = (p_width * 2 + 1) * (p_height - 1);
	if (((char*) m_unk0x14 - (char*) p) >> 1 < total) {
		m_unk0x14 = p + total;
	}

	int a = 0;
	int b = p_width;
	int i;
	for (int pass = (p_height - 1) >> 1; pass > 0; pass--) {
		for (i = p_width; i > 0; i--) {
			*p++ = (short) a++;
			*p++ = (short) b++;
		}

		*p = p[-1];
		p++;
		int c = b - 1;
		int d = p_width + c;
		for (i = p_width; i > 0; i--) {
			*p++ = (short) c--;
			*p++ = (short) d--;
		}

		*p = p[-1];
		p++;
		a = d + 1;
		b = p_width + a;
	}
}
