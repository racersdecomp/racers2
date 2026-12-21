#ifndef HULLQUERY_H
#define HULLQUERY_H

#include "Engine/Collision/Hull Model.h"

int RayCubeIntersect(const Vector& p_origin, const Vector& p_dir, float& p_tmax, const Vector& p_centre, const Vector& p_half);

#endif // HULLQUERY_H
