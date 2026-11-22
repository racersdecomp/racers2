#ifndef HULLQUERY_H
#define HULLQUERY_H

#include "hullmodel.h"

// Query object of the hull tests at 0x50ad20 - 0x50b380 (the third argument of the hull search at
// 0x50b090): a vector at 0x24 and a bit mask at 0x94 that says which axes of it are used. Only
// those two fields are known; the name is a guess.
struct sUnk0x50b380 {
	void FUN_0050b380(float p_scale, Vector* p_out); // p_out = the masked axes of m_unk0x24, scaled

	char m_unk0x00[0x24];  // 0x00
	Vector m_unk0x24;       // 0x24
	char m_unk0x30[0x64];  // 0x30
	int m_unk0x94;         // 0x94 axis mask: bit 0 z, bit 1 y, bit 2 x; 0 or 7 all
};

int RayCubeIntersect(float* p_origin, float* p_dir, float* p_tmax, float* p_centre, float* p_half);

#endif // HULLQUERY_H
