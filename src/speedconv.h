#ifndef SPEEDCONV_H
#define SPEEDCONV_H

// Speed conversions for the game units: metres per second to miles per hour and to kilometres per hour.
// The header name and the constant / inline names are UNVERIFIED: the PS2 build folds both values into lui / ori
// pairs (UpdateSpeedo, ProcessNormalRacerCamera, cLegoWheel::UpdatePhysics), so the map names neither.
// Evidence (MEASURED, hdr12 / lay11): 211 of the original's game units have the .rdata triple
// [pi 3.1415927f, 2.2374146f, 3.6f] right after maths.h's pi; the 64 engine units have pi only. VC6 emits an
// internal-linkage const float only when something reads it, and an inline that nobody calls is enough, which is
// why every unit that includes this header gets both constants, in this order, after maths.h's pi.
#include "maths.h"

const float g_mpsToMph = 2.2374146f;
const float g_mpsToKmh = 3.6f;

inline float MpsToMph(float p_speed)
{
	return p_speed * g_mpsToMph;
}
inline float MpsToKmh(float p_speed)
{
	return p_speed * g_mpsToKmh;
}

#endif // SPEEDCONV_H
