#ifndef WEAPON_H
#define WEAPON_H

#include "Game Code/Weapons/Lego Weapons.h"

// The object that carries a weapon is the racer (Lego Racer.h cLegoRacer; Lego Weapons.h m_ownerRacer).

// Base class of the weapon objects (cWeaponSlizer, cWeaponStealth, cWeaponIcespikes ...): the pickup base
// cLegoWeapon (Lego Weapons.h; constructor 0x4813c0, vtables 0x5334ec / 0x53349c).
typedef cLegoWeapon cWeapon;

#endif // WEAPON_H
