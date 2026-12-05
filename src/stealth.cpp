// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x533d48
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi
#include "speedconv.h"
#include "gamestatics.h"
#include "pickupmanager.h"
#include "stealth.h"

#include "engineconsts.h"
#include "maths.h"
#include "sounddesc.h"

#include <math.h>

// Unit 0x48da50 - 0x48e470: the stealth weapon. The 2 pi initialiser is 0x48da50/0x48da60; each
// global initialiser below has its own jmp thunk (0x48da70, 0x48da90, ...). 0x48dfa0 - 0x48dfd0
// are the atexit destructors of the statics in FUN_0048dbf0. 0x48e460 is the compiler's
// this-adjusting thunk for the destructor in the cMobilePhysics vtable.

// GLOBAL: LEGORACERS2 0x533d58
const float g_unk0x533d58 = 3.0f;
// GLOBAL: LEGORACERS2 0x533d5c
const float g_unk0x533d5c = 5.0f;
// The fade keyframes: a value and the time (in thirds of the 3 s ramp) it is reached.
struct sStealthKey {
	float m_value;
	float m_time;
};
// GLOBAL: LEGORACERS2 0x533d60
const sStealthKey g_unk0x533d60[8] = {
	{0.5f, 0.0f},
	{0.0f, 0.0f},
	{0.85f, 0.167f},
	{0.5f, 0.333f},
	{0.95f, 0.5f},
	{0.75f, 0.667f},
	{1.0f, 0.833f},
	{0.9f, 1.0f},
};

// GLOBAL: LEGORACERS2 0x576920
float g_unk0x576920 = 1.0f / g_unk0x533d58;

// GLOBAL: LEGORACERS2 0x5766d8
float g_unk0x5766d8 = 1.0f / g_unk0x533d60[0].m_value;

// FUNCTION: LEGORACERS2 0x48db50
cWeaponStealth::cWeaponStealth(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 7;
}

// FUNCTION: LEGORACERS2 0x48db90
float cWeaponStealth::GetVersionNumber()
{
	float total = g_unk0x533d60[0].m_value;
	total += g_unk0x533d5c;
	total += g_unk0x533d58;
	return total;
}

// SYNTHETIC: LEGORACERS2 0x48dbb0
// cWeaponStealth::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x48dbd0 (the scalar deleting destructor 0x48dbb0 is generated)
cWeaponStealth::~cWeaponStealth()
{
}

// FUNCTION: LEGORACERS2 0x48dbf0
void cWeaponStealth::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		cUnk0x4af2f0* sm = FUN_004af2f0(1);
		String24 loopName("Stealth Loop");
		String24 stealName("Stealth Steal");
		static sFileName loopFile("Game Data\\sounds\\weapons\\loops\\Stealth.vag");
		static sFileName stealFile("Game Data\\sounds\\weapons\\Ststeal.vag");
		static sInitSoundEffect loopDesc(m_name, loopName, loopFile);
		static sInitSoundEffect stealDesc(m_name, stealName, stealFile);
		sm->SfxAddSound((sSoundDesc*) &loopDesc, this, 0);
		sm->SfxAddSound((sSoundDesc*) &stealDesc, this, 0);
		m_unk0x1a8 = sm->VTable0x44(this, &loopName);
		m_unk0x1ac = sm->VTable0x44(this, &stealName);
		m_unk0x1a8->VTable0x18(0.85f, 0.85f);
		m_unk0x1a8->VTable0x1c(1.0f);
		m_unk0x1a8->VTable0x08(0x5c0);
		m_unk0x1a8->VTable0x38();
		m_unk0x1ac->VTable0x18(1.0f, 1.0f);
		m_unk0x1ac->VTable0x1c(1.0f);
		m_unk0x1ac->VTable0x08(0x1c0);
		m_unk0x1ac->VTable0x38();
	}
	cWeapon::InitialiseObject();
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}
	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
}

// FUNCTION: LEGORACERS2 0x48dfe0
void cWeaponStealth::ShutDownObject()
{
	cWeapon::ShutDownObject();
	cUnk0x4af2f0* sm = FUN_004af2f0(1);
	sm->VTable0x3c(m_unk0x1ac);
	sm->VTable0x3c(m_unk0x1a8);
}

// FUNCTION: LEGORACERS2 0x48e020 FOLDED
void cWeaponStealth::ActivateWeapon(int p_a)
{
	cWeapon::ActivateWeapon(p_a);
}

// FUNCTION: LEGORACERS2 0x48e030
void cWeaponStealth::UseWeapon()
{
	m_unk0x184 = 5;
	m_unk0x188 = 0;
	m_unk0x190->m_unk0x70 = 0;
	m_unk0x190->m_unk0xd8 |= 0x80;
	m_unk0x194 = 0;
	m_unk0x198 = 0;
	m_unk0x19c = 0;
	m_unk0x1a0 = 0;
	m_unk0x1a4 = 0;
	m_unk0x1a8->VTable0x34();
}

// FUNCTION: LEGORACERS2 0x48e090
void cWeaponStealth::DeactivateWeapon()
{
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
	cWeapon::DeactivateWeapon();
	if (m_unk0x190) {
		m_unk0x190->m_unk0x70 = 0;
		m_unk0x190->m_unk0x80 = 1;
	}
	m_unk0x190->m_unk0xd8 &= ~0x80;
	m_unk0x1a8->VTable0x38();
	m_unk0x1ac->VTable0x38();
}

// FUNCTION: LEGORACERS2 0x48e120
int cWeaponStealth::UpdateObject(float p_time)
{
	int result = cWeapon::UpdateObject(p_time);
	if (m_unk0x184 >= 5) {
		SetPos(m_unk0x190->VTable0x54());
		int one = 1;
		switch (m_unk0x188) {
		case 2:
			m_unk0x194 += p_time;
			p_time = CalcFadeValue(m_unk0x19c, m_unk0x1a0, m_unk0x194 * g_unk0x5766d8);
			if (m_unk0x194 > g_unk0x533d60[0].m_value) {
				p_time = 0;
				DeactivateWeapon();
				if (m_unk0x1a4) {
					m_unk0x1a4->StealWeaponFinish((int) m_unk0x190);
				}
			}
			m_unk0x190->m_unk0x70 = p_time;
			break;
		case 1:
			m_unk0x194 += p_time;
			if (m_unk0x194 > g_unk0x533d5c) {
				m_unk0x188 = 2;
				m_unk0x194 = 0;
				m_unk0x19c = m_unk0x190->FUN_inline_Unk0x70();
				m_unk0x1a0 = 0;
				m_unk0x190->m_unk0x80 = one;
				break;
			}
			break;
		case 0:
			m_unk0x194 += p_time;
			if (m_unk0x194 > g_unk0x533d58 * g_unk0x533d60[m_unk0x198 + 1].m_time) {
				do {
					int n = m_unk0x198 + 1;
					m_unk0x198 = n;
					if (n <= 6) {
						m_unk0x19c = g_unk0x533d60[n].m_value;
						m_unk0x1a0 = g_unk0x533d60[n + 1].m_value;
						if (n == 6) {
							cWeaponOwner* owner = m_unk0x190;
							int t = owner->m_unk0xa8;
							owner->m_unk0x80 = 0;
							owner->m_unk0x84 = t;
						}
					} else {
						m_unk0x188 = one;
						m_unk0x194 = 0;
						m_unk0x1a0 = g_unk0x533d60[7].m_value;
						m_unk0x19c = g_unk0x533d60[7].m_value;
						break;
					}
				} while (g_unk0x533d58 * g_unk0x533d60[m_unk0x198 + 1].m_time < m_unk0x194);
			}
			if (m_unk0x198 <= 6) {
				p_time = (g_unk0x576920 * m_unk0x194 - g_unk0x533d60[m_unk0x198].m_time) /
					(g_unk0x533d60[m_unk0x198 + 1].m_time - g_unk0x533d60[m_unk0x198].m_time);
				m_unk0x190->m_unk0x70 = CalcFadeValue(m_unk0x19c, m_unk0x1a0, p_time);
			}
			break;
		}
		return one;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x48e360
float cWeaponStealth::CalcFadeValue(float p_from, float p_to, float p_t)
{
	return (float) sin((p_t - 0.5f) * g_pi) * ((p_to - p_from) * 0.5f) + (p_from + p_to) * 0.5f;
}

// FUNCTION: LEGORACERS2 0x48e3a0
void cWeaponStealth::ProcessMessage(const String24* p_event, void* p_data)
{
	if (m_unk0x184 == 5) {
		const char* name = p_event->m_name;
		const char* expected = LRMSG_HitRacer.m_name;
		int i = 0;
		do {
			if (expected[i] == name[i]) {
				if (name[i]) {
					i++;
				} else {
					break;
				}
			} else {
				return;
			}
		} while (i < 0x18);
		{
			if (m_unk0x188 == 1 && !m_unk0x1a4) {
				cStealthVictim* victim = (cStealthVictim*) g_unk0x5544a4->DoesRacerHaveAWeapon((cObject*) p_data);
				if (victim && victim->StealWeapon()) {
					m_unk0x1a4 = victim;
					m_unk0x188 = 2;
					m_unk0x194 = 0;
					m_unk0x19c = m_unk0x190->FUN_inline_Unk0x70();
					m_unk0x1a0 = 0;
					m_unk0x190->m_unk0x80 = 1;
					m_unk0x1a8->VTable0x38();
					m_unk0x1ac->VTable0x34();
				}
			}
		}
	}
}
