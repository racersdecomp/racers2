#include "speedconv.h"
#include "gamestatics.h"
#include "pickupmanager.h"
#include "stealth.h"

#include "maths.h"
#include "soundmanager.h" // sInitSoundEffect
#include "aisupervisor.h"
#include "eventnames.h"

#include <math.h>

// Unit 0x48da50 - 0x48e470: the stealth weapon. The 2 pi initialiser is 0x48da50/0x48da60; each
// global initialiser below has its own jmp thunk (0x48da70, 0x48da90, ...). 0x48dfa0 - 0x48dfd0
// are the atexit destructors of the statics in cWeaponStealth::InitialiseObject. 0x48e460 is the compiler's
// this-adjusting thunk for the destructor in the cMobilePhysics vtable.

// GLOBAL: LEGORACERS2 0x533d58
const float cWeaponStealth::m_FadeDownTime = 3.0f;
// GLOBAL: LEGORACERS2 0x533d5c
const float cWeaponStealth::m_StealthTime = 5.0f;
// The fade keyframes: a value and the time (in thirds of the 3 s ramp) it is reached.
struct sStealthKey {
	float m_value;
	float m_time;
};
// GLOBAL: LEGORACERS2 0x533d60
const sStealthKey StealthFadeTable[8] = {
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
float cWeaponStealth::m_FadeDownTimeInv = 1.0f / cWeaponStealth::m_FadeDownTime;

// GLOBAL: LEGORACERS2 0x5766d8
float cWeaponStealth::m_FadeUpTimeInv = 1.0f / StealthFadeTable[0].m_value;

// FUNCTION: LEGORACERS2 0x48db50
cWeaponStealth::cWeaponStealth(sInitLegoWeapon* p_desc) : cWeapon(p_desc)
{
	m_kind = tWeaponStealth;
}

// FUNCTION: LEGORACERS2 0x48db90
float cWeaponStealth::GetTotalWeaponEffectTime()
{
	float total = StealthFadeTable[0].m_value;
	total += cWeaponStealth::m_StealthTime;
	total += cWeaponStealth::m_FadeDownTime;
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
	if (!(GetControl().GetMemAlloced())) {
		cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
		String24 loopName("Stealth Loop");
		String24 stealName("Stealth Steal");
		static sFileName SFXFileLoop("Game Data\\sounds\\weapons\\loops\\Stealth.vag");
		static sFileName SFXFileSteal("Game Data\\sounds\\weapons\\Ststeal.vag");
		static sInitSoundEffect SFXLoop(loopName, SFXFileLoop, m_name);
		static sInitSoundEffect SFXSteal(stealName, SFXFileSteal, m_name);
		sm->SfxAddSound(&SFXLoop, this, 0);
		sm->SfxAddSound(&SFXSteal, this, 0);
		m_unk0x1a8 = sm->SfxGetSound(this, &loopName);
		m_unk0x1ac = sm->SfxGetSound(this, &stealName);
		m_unk0x1a8->SetVol(0.85f, 0.85f);
		m_unk0x1a8->SetPitch(1.0f);
		m_unk0x1a8->SetFlags(0x5c0);
		m_unk0x1a8->StopSound();
		m_unk0x1ac->SetVol(1.0f, 1.0f);
		m_unk0x1ac->SetPitch(1.0f);
		m_unk0x1ac->SetFlags(0x1c0);
		m_unk0x1ac->StopSound();
	}
	cWeapon::InitialiseObject();
	GetControl().SetRenderSleep(1);
	GetControl().SetUpdateSleep(1);
	GetControl().SetPhysicsSleep(1);
}

// FUNCTION: LEGORACERS2 0x48dfe0
void cWeaponStealth::ShutDownObject()
{
	cWeapon::ShutDownObject();
	cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
	sm->SfxRemoveSound(m_unk0x1ac);
	sm->SfxRemoveSound(m_unk0x1a8);
}

// FUNCTION: LEGORACERS2 0x48e020 FOLDED
void cWeaponStealth::ActivateWeapon(cLegoRacer* p_a)
{
	cWeapon::ActivateWeapon(p_a);
}

// FUNCTION: LEGORACERS2 0x48e030
void cWeaponStealth::UseWeapon()
{
	m_state = tWeaponStateInUse;
	m_subState = tStealthFadeDown;
	m_ownerRacer->m_fadeValue = 0;
	m_ownerRacer->m_racerFlags |= 0x80;
	m_unk0x194 = 0;
	m_unk0x198 = 0;
	m_unk0x19c = 0;
	m_unk0x1a0 = 0;
	m_unk0x1a4 = 0;
	m_unk0x1a8->StartSound();
}

// FUNCTION: LEGORACERS2 0x48e090
void cWeaponStealth::DeactivateWeapon()
{
	GetControl().SetRenderSleep(1);
	GetControl().SetPhysicsSleep(1);
	cWeapon::DeactivateWeapon();
	if (m_ownerRacer) {
		m_ownerRacer->m_fadeValue = 0;
		m_ownerRacer->m_renderInAllCameras = 1;
	}
	m_ownerRacer->m_racerFlags &= ~0x80;
	m_unk0x1a8->StopSound();
	m_unk0x1ac->StopSound();
}

// FUNCTION: LEGORACERS2 0x48e120
int cWeaponStealth::UpdateObject(float p_time)
{
	int result = cWeapon::UpdateObject(p_time);
	if (m_state >= tWeaponStateInUse) {
		SetPos(*m_ownerRacer->GetPosition());
		int one = 1;
		switch (m_subState) {
		case tStealthFadeUp:
			m_unk0x194 += p_time;
			p_time = CalcFadeValue(m_unk0x19c, m_unk0x1a0, m_unk0x194 * cWeaponStealth::m_FadeUpTimeInv);
			if (m_unk0x194 > StealthFadeTable[0].m_value) {
				p_time = 0;
				DeactivateWeapon();
				if (m_unk0x1a4) {
					m_unk0x1a4->StealWeaponFinish(m_ownerRacer);
				}
			}
			m_ownerRacer->m_fadeValue = p_time;
			break;
		case tStealthActive:
			m_unk0x194 += p_time;
			if (m_unk0x194 > cWeaponStealth::m_StealthTime) {
				m_subState = tStealthFadeUp;
				m_unk0x194 = 0;
				m_unk0x19c = m_ownerRacer->FUN_inline_GetFadeValue();
				m_unk0x1a0 = 0;
				m_ownerRacer->m_renderInAllCameras = one;
				break;
			}
			break;
		case tStealthFadeDown:
			m_unk0x194 += p_time;
			if (m_unk0x194 > cWeaponStealth::m_FadeDownTime * StealthFadeTable[m_unk0x198 + 1].m_time) {
				do {
					int n = m_unk0x198 + 1;
					m_unk0x198 = n;
					if (n <= 6) {
						m_unk0x19c = StealthFadeTable[n].m_value;
						m_unk0x1a0 = StealthFadeTable[n + 1].m_value;
						if (n == 6) {
							cLegoRacer* owner = m_ownerRacer;
							cCamera* camera = owner->m_camera;
							owner->m_renderInAllCameras = 0;
							owner->m_renderCamera = camera;
						}
					} else {
						m_subState = one;
						m_unk0x194 = 0;
						m_unk0x1a0 = StealthFadeTable[7].m_value;
						m_unk0x19c = StealthFadeTable[7].m_value;
						break;
					}
				} while (cWeaponStealth::m_FadeDownTime * StealthFadeTable[m_unk0x198 + 1].m_time < m_unk0x194);
			}
			if (m_unk0x198 <= 6) {
				p_time = (cWeaponStealth::m_FadeDownTimeInv * m_unk0x194 - StealthFadeTable[m_unk0x198].m_time) /
					(StealthFadeTable[m_unk0x198 + 1].m_time - StealthFadeTable[m_unk0x198].m_time);
				m_ownerRacer->m_fadeValue = CalcFadeValue(m_unk0x19c, m_unk0x1a0, p_time);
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
	return sinf((p_t - 0.5f) * g_pi) * ((p_to - p_from) * 0.5f) + (p_from + p_to) * 0.5f;
}

// FUNCTION: LEGORACERS2 0x48e3a0
void cWeaponStealth::ProcessMessage(String24& p_event, void* p_data)
{
	if (m_state == tWeaponStateInUse) {
		const char* name = p_event.m_name;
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
			if (m_subState == tStealthActive && !m_unk0x1a4) {
				cLegoWeapon* victim = gTheGameManager.m_pWeaponsManager->DoesRacerHaveAWeapon((cLegoRacer*) p_data);
				if (victim && victim->StealWeapon()) {
					m_unk0x1a4 = victim;
					m_subState = tStealthFadeUp;
					m_unk0x194 = 0;
					m_unk0x19c = m_ownerRacer->FUN_inline_GetFadeValue();
					m_unk0x1a0 = 0;
					m_ownerRacer->m_renderInAllCameras = 1;
					m_unk0x1a8->StopSound();
					m_unk0x1ac->StartSound();
				}
			}
		}
	}
}
