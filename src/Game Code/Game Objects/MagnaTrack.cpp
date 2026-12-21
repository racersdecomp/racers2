#include "Engine/Core/Speed Conversion.h"
#include "Game Code/Game Objects/Game Statics.h"
#include "Game Code/Game Control/Race Start.h"
#include "Game Code/Game Objects/MagnaTrack.h"
#include "Engine/Physics/Rigid Physics.h"
#include "Game Code/Game Objects/Lego Racer.h"

#include "Engine/Core/maths.h"

// Unit 0x44ca50 - 0x44cc60. Static initialisers in order: 2 pi (0x44ca50/0x44ca60), NoName
// (0x44ca70/0x44ca80), then the floats at 0x44ca90, 0x44cac0, 0x44caf0, 0x44cb20 and 0x44cb50.

// GLOBAL: LEGORACERS2 0x531b04
const float cMagnaTrack::m_MaxTimer = 1.0f;

// GLOBAL: LEGORACERS2 0x56ecc8
float cMagnaTrack::m_MaxTimerInv = 1.0f / cMagnaTrack::m_MaxTimer;

// FUNCTION: LEGORACERS2 0x44cb80
cMagnaTrack::cMagnaTrack()
{
	m_Timer = 0;
	m_Fade = 0;
	m_pOwner = 0;
}

// FUNCTION: LEGORACERS2 0x44cb90
void cMagnaTrack::Reset()
{
	m_Timer = 0;
	m_Fade = 0;
	Vector v;
	v.x = 0;
	v.y = 1.0f;
	v.z = 0;
	m_Up = v;
}

// FUNCTION: LEGORACERS2 0x44cbe0
void cMagnaTrack::Update()
{
	if (m_pOwner->m_Surface.m_Type == 100) {
		m_pOwner->m_RacerFlags |= 4;
		m_Timer = m_MaxTimer;
	}

	if (m_Timer != 0) {
		m_Timer -= cMobilePhysics::DeltaTime;
		if (m_Timer < 0) {
			m_Timer = 0;
			if (m_pOwner) {
				m_pOwner->m_RacerFlags &= ~4;
			}
		}

		m_Fade = (m_Timer + m_Timer) * m_MaxTimerInv;
		if (m_Fade > 1.0f) {
			m_Fade = 1.0f;
		}
	}
}
