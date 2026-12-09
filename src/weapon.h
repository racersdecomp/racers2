#ifndef WEAPON_H
#define WEAPON_H

#include "generalmobile.h"
#include "soundmanager.h"
#include "thepits.h"
#include "pickup.h"
#include "aisupervisor.h"

// Object at kart+0x1f8: a float at 0x22c.
struct sWeaponKartExtra {
	char m_unk0x00[0x22c];
	float m_unk0x22c; // 0x22c
};

// The object that carries a weapon is the racer (aisupervisor.h cLegoRacer; pickup.h m_unk0x190).

// Base class of the weapon objects (cWeaponSlizer, cWeaponStealth, cWeaponIcespikes ...): the pickup base
// cLegoWeapon (pickup.h; constructor 0x4813c0, vtables 0x5334ec / 0x53349c).
typedef cLegoWeapon cWeapon;

#endif // WEAPON_H
