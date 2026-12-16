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

// A file name built through an inline constructor: the original's file-name arguments are evaluated like the
// other inline-built temporaries (right to left, before the plain ones), which a plain sFileName(p) is not
// (0x44e4c0: skn, bsb, md2 first). match-only (notes/match_only_inventory.md)
struct sDescFileName : public sFileName {
	sDescFileName(const char* p_name) : sFileName(p_name) {}
};


struct sDescQuat : public Quaternion {
	sDescQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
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
		: sInitGeneralMobile(p_desc), m_bsb(p_bsb), m_skn(p_skn)
	{
	}

	sFileName m_bsb; // 0xf0 skeleton file
	sFileName m_skn; // 0x170 skin file
};

// A weapon / pickup description (0x481050, 0x481210, 0x481760, 0x485ae0): the mobile description is built
// as a temporary (plain sFileName model: built after the names), copied into the global, then the name is
// replaced ("Weapon slizer"). The weapon ctors take it as sInitGeneralMobile* (PS2 sInitLegoWeapon: block D3).
// SIZE 0xf0
struct sWeaponDescInit : public sInitGeneralMobile {
	sWeaponDescInit(const sInitGeneralMobile& p_desc, const char* p_name) : sInitGeneralMobile(p_desc)
	{
		m_name = String24(p_name);
	}
};

// A cSpinner description (spinner.h sSpinnerDesc layout) stored straight into a global (0x4835e0): the head is
// copied from a temporary, the two vectors from inline-built temporaries, the floats as immediates.
// SIZE 0x60
struct sSpinnerDescInit {
	sSpinnerDescInit(const sInitCObject& p_head, const Vector& p_axis, float p_speed, const Vector& p_direction,
		float p_range, float p_moveSpeed, float p_start)
		: m_head(p_head), m_axis(p_axis), m_speed(p_speed), m_direction(p_direction), m_range(p_range),
		  m_moveSpeed(p_moveSpeed), m_start(p_start)
	{
	}

	sInitCObject m_head; // 0x00
	Vector m_axis;             // 0x34
	float m_speed;            // 0x40
	Vector m_direction;        // 0x44
	float m_range;            // 0x50
	float m_moveSpeed;        // 0x54
	float m_start;            // 0x58
	int m_unk0x5c;            // 0x5c (not set by the initialiser)
};

#endif // DESCINIT_H
