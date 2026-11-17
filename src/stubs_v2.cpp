// Stubs for code outside the v2 unit (materialfx.cpp).

#include "model.h"

// Hue (0 - 359), saturation and value (0 - 0x3ff) to a colour dword (b, g, r, a in memory order),
// in 10 bit fixed point.
// FUNCTION: LEGORACERS2 0x4be460
unsigned char* cUnk0x549dfcView::FUN_004be460(void* p_out, int p_hue, int p_saturation, int p_value)
{
	int sector = (p_hue / 60) * 0x400;
	int fraction = (p_hue * 0x400) / 60 - (p_hue / 60) * 0x400;
	int p = ((0x400 - p_saturation) * p_value) / 0x400;
	int q = (0x400 - (fraction * p_saturation) / 0x400) * p_value / 0x400;
	int t = (0x400 - ((0x400 - fraction) * p_saturation) / 0x400) * p_value / 0x400;
	int r;
	int g;
	int b;

	switch (sector) {
	case 0:
		r = p_value;
		g = t;
		b = p;
		break;
	case 0x400:
		r = q;
		g = p_value;
		b = p;
		break;
	case 0x800:
		r = p;
		g = p_value;
		b = t;
		break;
	case 0xc00:
		r = p;
		g = q;
		b = p_value;
		break;
	case 0x1000:
		r = t;
		g = p;
		b = p_value;
		break;
	case 0x1400:
		r = p_value;
		g = p;
		b = q;
		break;
	}

	// No default: for a hue of 360 or more the original reads r, g and b from their (never written) home slot,
	// which is the saturation argument's - the value this function had there before.
	// match-only: the colour bytes are built in the saturation argument's slot.
	unsigned char* color = (unsigned char*) &p_saturation;
	color[2] = (unsigned char) (r >> 2);
	color[1] = (unsigned char) (g >> 2);
	color[0] = (unsigned char) (b >> 2);
	color[3] = 0xff;
	*(unsigned int*) p_out = *(unsigned int*) color;
	return (unsigned char*) p_out;
}
