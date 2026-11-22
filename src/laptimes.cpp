#include "laptimes.h"

#include "maths.h"
#include "memmanager.h"
#include "objflags.h"

#include <stdio.h>

// 0x4c1630 / 0x4c1640: maths.h initialiser thunk (not annotated).

// FUNCTION: LEGORACERS2 0x4c1650
cTimerText::cTimerText(float p_time, char p_separator)
{
	m_text[5] = p_separator;
	m_text[2] = p_separator;
	m_text[8] = 0;
	ConvertTimeToText(p_time);
}

// FUNCTION: LEGORACERS2 0x4c1680
void cTimerText::FUN_004c1680(char p_c)
{
	m_text[1] = p_c;
	m_text[0] = p_c;
	m_text[4] = p_c;
	m_text[3] = p_c;
	m_text[7] = p_c;
	m_text[6] = p_c;
}

// FUNCTION: LEGORACERS2 0x4c16a0
void cTimerText::ConvertTimeToText(float p_time)
{
	if (p_time < 0.0f) {
		FUN_004c1680('-');
		return;
	}

	int seconds = FUN_inline_FloatToInt(p_time - 0.49f);
	int minutes = seconds / 60;
	seconds -= minutes * 60;
	int hundredths = FUN_inline_FloatToInt(p_time * 100.0f) % 100;

	m_text[0] = (minutes / 10) % 10 + '0';
	m_text[1] = minutes % 10 + '0';
	m_text[3] = (seconds / 10) % 10 + '0';
	m_text[4] = seconds % 10 + '0';
	m_text[6] = (hundredths / 10) % 10 + '0';
	m_text[7] = hundredths % 10 + '0';
}

// FUNCTION: LEGORACERS2 0x4c17b0
cLapTimer::cLapTimer(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_paused(1), m_total(0, 0), m_lap(0, 0), m_lastLap(0),
	  m_unk0x70(0), m_maxLaps(((sLapTimerDesc*) p_desc)->m_maxLaps), m_numLaps(0), m_laps(0),
	  m_maxBest(((sLapTimerDesc*) p_desc)->m_maxBest), m_numBest(0), m_best(0)
{
}

// FUNCTION: LEGORACERS2 0x4c1820
int cLapTimer::VTable0x50()
{
	return sizeof(cLapTimer);
}

// FUNCTION: LEGORACERS2 0x4c1830
int cLapTimer::VTable0x18(float p_dt)
{
	if (m_paused) {
		return 0;
	}

	m_total.m_frac += p_dt;
	while (m_total.m_frac > 1.0f) {
		m_total.m_frac -= 1.0f;
		m_total.m_sec += 1.0f;
	}

	m_lap.m_frac += p_dt;
	while (m_lap.m_frac > 1.0f) {
		m_lap.m_frac -= 1.0f;
		m_lap.m_sec += 1.0f;
	}

	return 1;
}

// 0x4c18c0: cLapTimer's scalar deleting destructor (compiler-generated).

// FUNCTION: LEGORACERS2 0x4c18e0
void cLapTimer::InitialiseObject()
{
	cObject::InitialiseObject();
	m_paused = 1;
	m_lastLap = 0;
	m_unk0x70 = 0;
	m_numLaps = 0;
	m_numBest = 0;
	m_laps = 0;
	m_best = 0;
	m_maxBest = ((sLapTimerDesc*) m_desc)->m_maxBest;
	m_maxLaps = ((sLapTimerDesc*) m_desc)->m_maxLaps;
}

// SYNTHETIC: LEGORACERS2 0x4c18c0
// cLapTimer::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4c1920
cLapTimer::~cLapTimer()
{
}

// FUNCTION: LEGORACERS2 0x4c1930
int cLapTimer::FUN_004c1930()
{
	float time = m_lap.m_sec + m_lap.m_frac;
	int best = 0;

	if (m_numBest == 0 || time < m_best[0]) {
		best = 1;
	}

	if (m_numLaps < m_maxLaps) {
		m_laps[m_numLaps] = time;
		m_numLaps++;
	}

	if (m_numBest < m_maxBest || (m_numBest > 0 && time < m_best[m_numBest - 1])) {
		float* dst = &m_best[m_numBest];
		if (m_numBest == m_maxBest) {
			dst--;
		}

		float* src = dst - 1;
		while (src >= m_best && time < *src) {
			*dst-- = *src--;
		}

		*dst = time;
		if (m_numBest < m_maxBest) {
			m_numBest++;
		}
	}

	m_lastLap = time;
	m_lap = sLapClock(0, 0);
	return best;
}

// FUNCTION: LEGORACERS2 0x4c1a10
cLapTimerManager::cLapTimerManager(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	m_pool = 0;
	m_poolUsed = 0;
	for (int i = 0; i < 8; i++) {
		m_timers[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4c1a50
int cLapTimerManager::VTable0x50()
{
	return sizeof(cLapTimerManager);
}

// FUNCTION: LEGORACERS2 0x4c1a60
void cLapTimerManager::InitialiseObject()
{
	if ((m_flags & 0x800000) == 0) {
		char name[16];
		m_pool = (float*) cMemorySystem::GetMemorySys()->GetMemory(0x1e0, "LapTimesMemStore");

		sObjectDescHeader header(0xe, String24(g_unk0x553888), m_name);
		sLapTimerDesc desc(header);
		desc.m_maxLaps = 0;
		desc.m_maxBest = 0;

		for (int i = 0; i < 8; i++) {
			sprintf(name, "Lap Timer %d", i);
			desc.m_header.m_name = String24(name);
			m_timers[i] = new cLapTimer((sObjectDesc*) &desc);
			m_timers[i]->m_flags |= 0x400000;
		}
	}

	cObject::InitialiseObject();

	for (int i = 0; i < 8; i++) {
		m_timers[i]->InitialiseObject();
	}
}

// FUNCTION: LEGORACERS2 0x4c1b80
void cLapTimerManager::ShutDownObject()
{
	int i;
	for (i = 7; i >= 0; i--) {
		m_timers[i]->ShutDownObject();
	}

	cObject::ShutDownObject();

	for (i = 7; i >= 0; i--) {
		delete m_timers[i];
	}

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->Free(m_pool);
}

// FUNCTION: LEGORACERS2 0x4c1be0
cLapTimer* cLapTimerManager::GetLapTimer(int p_maxLaps, int p_maxBest)
{
	cLapTimer** p = m_timers;
	int i = 0;
	for (; i < 8; i++, p++) {
		cLapTimer* timer = *p;
		if (((timer->m_flags >> 2) & 4) | (timer->m_flags & 4)) {
			FUN_004c1c50(timer, p_maxLaps, p_maxBest);
			timer->m_total.m_frac = 0;
			timer->m_total.m_sec = 0;
			timer->m_lap.m_frac = 0;
			timer->m_lap.m_sec = 0;
			timer->m_numBest = 0;
			timer->m_numLaps = 0;
			FUN_inline_ClearFlag(&timer->m_flags, 4);
			return timer;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4c1c50
void cLapTimerManager::FUN_004c1c50(cLapTimer* p_timer, int p_maxLaps, int p_maxBest)
{
	if (p_maxLaps > 0) {
		p_timer->m_laps = m_pool + m_poolUsed;
		m_poolUsed += p_maxLaps;
	}

	if (p_maxBest > 0) {
		p_timer->m_best = m_pool + m_poolUsed;
		m_poolUsed += p_maxBest;
	}

	p_timer->m_maxLaps = p_maxLaps;
	p_timer->m_maxBest = p_maxBest;
}
