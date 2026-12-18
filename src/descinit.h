#ifndef DESCINIT_H
#define DESCINIT_H

#include "name.h"
#include "generalmobile.h" // sInitGeneralMobile

// Static object descriptions built the way the original builds them: every part is a by-value temporary
// bound to a const reference and copied into the next level (V1/V2), all constructors inline. A global
// defined as `sInitSkeleton g = sInitSkeleton(...)` gets a dynamic initialiser that constructs the three
// file names, the placement, the name pair, copies them into an sInitGeneralMobile temporary and copies
// that into the global (0x44e4c0, 0x43dee0, 0x445ce0, 0x47bc10 ...). sInitGeneralMobile and its flags word live in
// generalmobile.h (op143: the reader twin sGeneralMobileDesc is gone).

// File names are passed as bare string literals: each converts to a const sFileName& temporary, and those are built
// first, right to left (rule C7; 0x44e4c0 builds skn, bsb, md2 first).

struct sDescQuat : public Quaternion {
	sDescQuat(const Vector& p_v, float p_w)
	{
		V = p_v;
		R = p_w;
	}
};


// PS2 sInitSkeleton (cSkeleton / cWalkerSkeleton / cLegoSkeleton / cMechSkeleton / cBergSkeleton /
// cLegoStomperMech ctors all take sInitSkeleton&; PS2 static InitBerg is 496 = 0x1f0 bytes). No PS2 DWARF layout:
// the sInitGeneralMobile base follows the sInitAmbientLight DWARF pattern (base, not head member). The skeleton
// ("bsb") file name is copied into the object (cSkeleton +0x204); the "skn" name follows (0x44e4c0 copies
// 0x3c/0x20/0x20 dwords). Was sBodyDescInit (this initialiser) + skeleton.h sSkeletonDesc + minifig.h
// sMiniFigBodyDesc (reader views) (op142).
// SIZE 0x1f0
struct sInitSkeleton : public sInitGeneralMobile {
	sInitSkeleton(const sInitGeneralMobile& p_desc, const sFileName& p_bsb, const sFileName& p_skn)
		: sInitGeneralMobile(p_desc), m_Bsb(p_bsb), m_Skn(p_skn)
	{
	}

	sFileName m_Bsb; // 0xf0 skeleton file
	sFileName m_Skn; // 0x170 skin file
};

// sInitLegoWeapon (the weapon / pickup description) lives in pickup.h, sInitWeaponSlizer in slizerdisk.h (op144, D3).

#endif // DESCINIT_H
