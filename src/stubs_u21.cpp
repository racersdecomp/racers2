// Placeholders for code that cWaterCourse (watercourse.cpp, unit 0x500280) calls but that belongs
// to other units. Remove each one when the real unit arrives.

#include "watercourse.h"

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
