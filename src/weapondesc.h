#ifndef WEAPONDESC_H
#define WEAPONDESC_H

#include "descinit.h"

// Descriptions built from descinit.h temporaries for the weapon units. Kept out of descinit.h: adding them
// there shifted a G10 register tie in mech.cpp (0x446790 100 -> 99.05), which includes descinit.h.

// A weapon / pickup description (0x481050, 0x481210, 0x481760, 0x485ae0): the mobile description is built
// as a temporary (plain sFileName model: built after the names), copied into the global, then the name is
// replaced ("Weapon slizer"). Users cast the address to sGeneralMobileDesc*.
// SIZE 0xf0
struct sWeaponDescInit : public sMobileDescInit {
	sWeaponDescInit(const sMobileDescInit& p_desc, const char* p_name) : sMobileDescInit(p_desc)
	{
		m_head.m_name = String24(p_name);
	}
};

// A cSpinner description (spinner.h sSpinnerDesc layout) stored straight into a global (0x4835e0): the head is
// copied from a temporary, the two vectors from inline-built temporaries, the floats as immediates.
// SIZE 0x60
struct sSpinnerDescInit {
	sSpinnerDescInit(const sObjectDescHeader& p_head, const Vector& p_axis, float p_speed, const Vector& p_direction,
		float p_range, float p_moveSpeed, float p_start)
		: m_head(p_head), m_axis(p_axis), m_speed(p_speed), m_direction(p_direction), m_range(p_range),
		  m_moveSpeed(p_moveSpeed), m_start(p_start)
	{
	}

	sObjectDescHeader m_head; // 0x00
	Vector m_axis;             // 0x34
	float m_speed;            // 0x40
	Vector m_direction;        // 0x44
	float m_range;            // 0x50
	float m_moveSpeed;        // 0x54
	float m_start;            // 0x58
	int m_unk0x5c;            // 0x5c (not set by the initialiser)
};

#endif // WEAPONDESC_H
