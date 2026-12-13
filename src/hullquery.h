#ifndef HULLQUERY_H
#define HULLQUERY_H

#include "hullmodel.h"

// Query object of the hull tests at 0x50ad20 - 0x50b380 (the third argument of the hull search at
// 0x50b090): a vector at 0x24 and a bit mask at 0x94 that says which axes of it are used. Only
// those two fields are known; the name is a guess.
struct sUnk0x50b380 {
	char m_unk0x00[0x24];  // 0x00
	Vector m_unk0x24;       // 0x24
	char m_unk0x30[0x64];  // 0x30
	int m_unk0x94;         // 0x94 axis mask: bit 0 z, bit 1 y, bit 2 x; 0 or 7 all
};

int RayCubeIntersect(const Vector& p_origin, const Vector& p_dir, float& p_tmax, const Vector& p_centre, const Vector& p_half);

#endif // HULLQUERY_H
