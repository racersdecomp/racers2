#include "speedconv.h"
#include "cinematicmanager.h"
#include "cineslot.h"

#include "maths.h"

#include "secondaryfxmanager.h"
#include "cinematiccamera.h"

// The empty destructor is out of line: the shared bare ret 0x479030.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
cCinematicOperator::~cCinematicOperator()
{
}

// Unit 0x45b890 - 0x45c230. Static initialisers: 2 pi (0x45b890/0x45b8a0) and g_unk0x56f950
// (0x45b8b0/0x45b8c0).

// GLOBAL: LEGORACERS2 0x53246c
const float g_unk0x53246c = 0.85f;

extern char g_unk0x553888[];

// Description the director is constructed with (built by the initialiser 0x45b8c0, same form as
// cutscene.cpp's 0x572de0).
// GLOBAL: LEGORACERS2 0x56f950
sInitCObject g_unk0x56f950 = sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888));

// GLOBAL: LEGORACERS2 0x56f988
cCinematicDirector* cCinematicDirector::m_pInstance;

// The game's cinematic interface (PS2 cCinematicOperator::m_pGame, CinematicOperator.cpp).
// GLOBAL: LEGORACERS2 0x56fb34
cCinematicGameInterfaceLR2* cCinematicOperator::m_pGame;

// FUNCTION: LEGORACERS2 0x45b920
cCinematicDirector::cCinematicDirector()
	: cObject(tGeneral, (sObjectDesc*) &g_unk0x56f950, 0)
{
	m_viewportState = new cCinematicDirectorImp;
	m_viewportState->m_unk0x000 = 0;
	m_viewportState->m_cameraCount = 0;
}

// SYNTHETIC: LEGORACERS2 0x45b9b0
// cCinematicDirector::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x45b9d0
cCinematicDirector::~cCinematicDirector()
{
	delete m_viewportState;
}

// FUNCTION: LEGORACERS2 0x45ba20
cCinematicDirector* cCinematicDirector::Instance()
{
	if (!cCinematicDirector::m_pInstance) {
		cCinematicDirector::m_pInstance = new cCinematicDirector;
		cCinematicDirector::m_pInstance->InitialiseObject();
		cCinematicDirector::m_pInstance->m_flags.NoAutoDelete = 1;
	}

	return cCinematicDirector::m_pInstance;
}

// FUNCTION: LEGORACERS2 0x45ba70
void cCinematicDirector::Delete()
{
	if (cCinematicDirector::m_pInstance) {
		cCinematicDirector::m_pInstance->ShutDownObject();
		delete cCinematicDirector::m_pInstance;
		cCinematicDirector::m_pInstance = 0;
	}
}

// FUNCTION: LEGORACERS2 0x45baa0
void cCinematicDirector::InitialiseObject()
{
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		m_viewportState->m_unk0x000 = new cCinematicGameInterfaceLR2;
		m_viewportState->m_unk0x000->InitGameInterface();
		cCinematicOperator::m_pGame = m_viewportState->m_unk0x000;
	}

	cObject::InitialiseObject();
	m_viewportState->InitOperators();
	for (int i = 0; i < 16; i++) {
		m_viewportState->m_sorted[i] = &m_viewportState->m_entries[i];
	}
}

// FUNCTION: LEGORACERS2 0x45bb20
void cCinematicDirector::ShutDownObject()
{
	cObject::ShutDownObject();
	m_viewportState->m_unk0x000->ShutdownGameInterface();
	delete m_viewportState->m_unk0x000;
	m_viewportState->m_unk0x000 = 0;
}

// FUNCTION: LEGORACERS2 0x45bb60
void cCinematicDirector::RegisterCamera(cCinematicCamera* p_camera)
{
	if (m_viewportState->m_cameraCount < 0x40) {
		m_viewportState->m_cameras[m_viewportState->m_cameraCount] = p_camera;
		m_viewportState->m_cameraCount++;
	}
}

// FUNCTION: LEGORACERS2 0x45bb90
void cCinematicDirectorImp::InitOperators()
{
	m_slotCount = m_unk0x000->GetNumViewports();
	cCinematicOperator* slot = m_slots;
	for (int i = 0; i < m_slotCount; i++, slot++) {
		slot->m_unk0x04 = (cCineSlotObject*) m_unk0x000->GetViewportCamera(i);
		slot->m_entry = cCinematicOperator::m_ClearShot;
		slot->m_unk0x00 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x45bc10
void cCinematicDirector::SetViewportState(int p_slot, int p_mode)
{
	cCinematicOperator* slot = &m_viewportState->m_slots[p_slot];
	if (slot->m_unk0x00 != p_mode) {
		slot->m_unk0x00 = p_mode;
		if (!p_mode) {
			cObjectControl& flags = slot->m_unk0x04->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
			if (flags.FUN_inline_Bits() & 4) {
				flags.FUN_inline_SetMask(~4, 0);
			}
			FUN_inline_SetUnk0x1a4(slot->m_unk0x04, slot->m_unk0x0c);
		}
		else {
			cObjectControl& flags = slot->m_unk0x04->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
			slot->m_unk0x0c = 100.0f;
			if ((flags.FUN_inline_Bits() & 4) != 4) {
				flags.FUN_inline_Or(4);
			}
			slot->m_entry = cCinematicOperator::m_ClearShot;
			slot->m_entry.m_unk0x00 = 0;
			slot->m_unk0x90 = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x45bca0
void cCinematicDirector::SetViewportReplaySpeed(int p_slot, float p_value)
{
	m_viewportState->m_slots[p_slot].m_unk0x8c = p_value;
}

// FUNCTION: LEGORACERS2 0x45bcc0
void cCinematicDirector::FUN_0045bcc0(int p_slot, sCineEntry* p_entry)
{
	m_viewportState->m_slots[p_slot].m_entry = *p_entry;
	m_viewportState->m_slots[p_slot].InitializeShot();
}

// FUNCTION: LEGORACERS2 0x45bcf0
int cCinematicDirector::UpdateObject(float p_time)
{
	int i;
	int result = 0;
	for (i = 0; i < m_viewportState->m_slotCount; i++) {
		switch (m_viewportState->m_slots[i].m_unk0x00) {
		case 1:
			m_viewportState->m_unk0xc14 = 0;
			result = 1;
			switch (m_viewportState->m_slots[i].UpdateShot(p_time)) {
			case 1:
				m_viewportState->m_unk0xc14 = 1;
			case 2:
				m_viewportState->SelectObjectBoundShot(i);
			}
			break;
		case 2:
			result = 1;
			m_viewportState->m_slots[i].UpdateShot(p_time);
			break;
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x45bda0
int cCinematicDirectorImp::FUN_0045bda0(int p_slot, sCineEntry* p_entry)
{
	if (m_slots[p_slot].m_entry.m_unk0x50 && m_slots[p_slot].m_entry.m_unk0x50 == p_entry->m_unk0x50) {
		return 0;
	}

	return 1;
}

// Pick the camera that can see the followed object (and, when it moves, the point 1.5 s ahead of
// it) and is nearest to it. Stores the quantised distances of the winner (to the object / to the
// look-ahead point) in m_unk0xc18 / m_unk0xc1c.
// FUNCTION: LEGORACERS2 0x45bdd0
cCinematicCamera* cCinematicDirectorImp::FindCameraForShot(sCineEntry* p_entry)
{
	float bestDist = cCinematicCamera::MAX_DISTANCE_TO_CAMERA;
	float bestAhead = cCinematicCamera::MAX_DISTANCE_TO_CAMERA;
	cCinematicCamera* best = 0;
	cCineTarget* target = p_entry->m_unk0x34;

	for (int i = 0; i < m_cameraCount; i++) {
		Vector pos = *target->GetPos();
		cCinematicCamera* camera = m_cameras[i];
		if (!camera->CanFilmPosition(pos)) {
			continue;
		}
		Vector ahead;
		ahead.m_x = pos.m_x;
		ahead.m_y = pos.m_y;
		ahead.m_z = pos.m_z;
		if (target->IsMobile(0)) {
			ahead.m_x = ((float*) target)[0x30] * 1.5f + ahead.m_x;
			ahead.m_y = ((float*) target)[0x31] * 1.5f + ahead.m_y;
			ahead.m_z = ((float*) target)[0x32] * 1.5f + ahead.m_z;
			if (!camera->CanFilmPosition(ahead)) {
				continue;
			}
		}

		Vector c = camera->m_unk0x58;
		float dx = c.m_x - pos.m_x;
		float dy = c.m_y - pos.m_y;
		float dz = c.m_z - pos.m_z;
		float dist = dx * dx + dy * dy + dz * dz;
		if (dist < bestDist) {
			bestDist = dist;
			c = camera->m_unk0x58;
			dx = c.m_x - ahead.m_x;
			dy = c.m_y - ahead.m_y;
			dz = c.m_z - ahead.m_z;
			best = camera;
			bestAhead = dx * dx + dy * dy + dz * dz;
		}
	}
	m_unk0xc18 = RangeForDistanceSquared(bestDist);
	m_unk0xc1c = RangeForDistanceSquared(bestAhead);
	return best;
}

// FUNCTION: LEGORACERS2 0x45bfb0
void cCinematicDirectorImp::SortShotList()
{
	if (m_sortedCount > 1) {
		for (int i = 1; i < m_sortedCount; i++) {
			sCineEntry* key = m_sorted[i];
			int j = i;
			for (; j > 0; j--) {
				if (key->m_unk0x04 > m_sorted[j - 1]->m_unk0x04) {
					m_sorted[j] = m_sorted[j - 1];
				}
				else {
					break;
				}
			}
			m_sorted[j] = key;
		}
	}
}

// FUNCTION: LEGORACERS2 0x45c010
void cCinematicDirectorImp::SelectObjectBoundShot(int p_slot)
{
	m_sortedCount = m_unk0x000->BuildShotList(p_slot, 0x10, m_entries);
	SortShotList();
	for (int i = 0; i < m_sortedCount; i++) {
		sCineEntry* entry = m_sorted[i];
		if (m_unk0xc14 == 1 && entry->m_unk0x04 <= m_slots[p_slot].m_entry.m_unk0x04) {
			return;
		}

		cCinematicCamera* camera = entry->m_unk0x50;
		if (!camera) {
			camera = FindCameraForShot(entry);
		}
		if (camera) {
			entry->m_unk0x50 = camera;
			FUN_0045c160(entry);
			if (FUN_0045bda0(p_slot, entry)) {
				m_slots[p_slot].m_entry = *entry;
				m_slots[p_slot].InitializeShot();
				return;
			}
		}

		if (entry->m_unk0x04 == 10 || entry->m_unk0x04 == 8) {
			break;
		}
	}

	if (!m_unk0xc14 || m_sorted[0]->m_unk0x04 == 10) {
		FUN_0045c100(p_slot);
	}
}

// FUNCTION: LEGORACERS2 0x45c100
void cCinematicDirectorImp::FUN_0045c100(int p_slot)
{
	sCineEntry* entry = &m_slots[p_slot].m_entry;
	if (entry->m_unk0x00 != 4) {
		*entry = cCinematicOperator::m_ClearShot;
		entry->m_unk0x14 = m_sorted[0]->m_unk0x34;
		entry->m_unk0x00 = 4;
		entry->m_unk0x08 = 1;
		entry->m_unk0x54 = 1.5f;
		entry->m_unk0x58 = 3.4028235e38f;
		m_slots[p_slot].InitializeShot();
	}
}

// FUNCTION: LEGORACERS2 0x45c160
void cCinematicDirectorImp::FUN_0045c160(sCineEntry* p_entry)
{
	static const int s_table[3][3] = {{7, 7, 7}, {7, 7, 7}, {7, 7, 7}};

	if (p_entry->m_unk0x00 != 0) {
		if (p_entry->m_unk0x00 == 8) {
			p_entry->m_unk0x08 = 1;
		}
		return;
	}

	cCinematicSpline* spline = p_entry->m_unk0x50->FUN_0045b5c0();
	if (spline) {
		p_entry->m_unk0x48 = spline;
		p_entry->m_unk0x00 = 8;
		p_entry->m_unk0x08 = 1;
		return;
	}

	p_entry->m_unk0x00 = 2;
	if (p_entry->m_unk0x08 == 0) {
		p_entry->m_unk0x08 = s_table[m_unk0xc18][m_unk0xc1c];
	}
}

// FUNCTION: LEGORACERS2 0x45c1d0
int cCinematicDirectorImp::RangeForDistanceSquared(float p_value)
{
	if (cCinematicCamera::MAX_DISTANCE_TO_CAMERA * 0.6f > p_value) {
		return 0;
	}

	float range = cCinematicCamera::MAX_DISTANCE_TO_CAMERA;
	if (range * g_unk0x53246c > p_value) {
		return 1;
	}

	return 2;
}

// FUNCTION: LEGORACERS2 0x45c210
int cCinematicDirector::GetViewportState(int p_slot) const
{
	return m_viewportState->m_slots[p_slot].m_unk0x00;
}
