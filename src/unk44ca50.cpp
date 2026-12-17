#include "speedconv.h"
#include "gamestatics.h"
#include "startlights.h"
#include "unk44ca50.h"
#include "mobilebody.h"
#include "aisupervisor.h"

#include "maths.h"

// Unit 0x44ca50 - 0x44cc60. Static initialisers in order: 2 pi (0x44ca50/0x44ca60), NoName
// (0x44ca70/0x44ca80), then the floats at 0x44ca90, 0x44cac0, 0x44caf0, 0x44cb20 and 0x44cb50.

// GLOBAL: LEGORACERS2 0x531b04
const float cMagnaTrack::m_MaxTimer = 1.0f;

// GLOBAL: LEGORACERS2 0x56ecc8
float cMagnaTrack::m_MaxTimerInv = 1.0f / cMagnaTrack::m_MaxTimer;

// FUNCTION: LEGORACERS2 0x44cb80
cMagnaTrack::cMagnaTrack()
{
	m_timer = 0;
	m_fade = 0;
	m_owner = 0;
}

// FUNCTION: LEGORACERS2 0x44cb90
void cMagnaTrack::Reset()
{
	m_timer = 0;
	m_fade = 0;
	Vector v;
	v.m_x = 0;
	v.m_y = 1.0f;
	v.m_z = 0;
	m_up = v;
}

// FUNCTION: LEGORACERS2 0x44cbe0
void cMagnaTrack::Update()
{
	if (m_owner->m_surface.m_type == 100) {
		m_owner->m_racerFlags |= 4;
		m_timer = m_MaxTimer;
	}

	if (m_timer != 0) {
		m_timer -= cMobilePhysics::DeltaTime;
		if (m_timer < 0) {
			m_timer = 0;
			if (m_owner) {
				m_owner->m_racerFlags &= ~4;
			}
		}

		m_fade = (m_timer + m_timer) * m_MaxTimerInv;
		if (m_fade > 1.0f) {
			m_fade = 1.0f;
		}
	}
}
