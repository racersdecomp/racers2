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

// Unit 0x45b890 - 0x45c230. Static initialisers: 2 pi (0x45b890/0x45b8a0) and g_cinematicManagerInit
// (0x45b8b0/0x45b8c0).

// GLOBAL: LEGORACERS2 0x53246c
const float g_unk0x53246c = 0.85f;
// cutscene.cpp's 0x572de0).
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56f950
sInitCObject g_cinematicManagerInit = sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName));

// GLOBAL: LEGORACERS2 0x56f988
cCinematicDirector* cCinematicDirector::m_pInstance;

// The game's cinematic interface (PS2 cCinematicOperator::m_pGame, CinematicOperator.cpp).
// GLOBAL: LEGORACERS2 0x56fb34
cCinematicGameInterfaceLR2* cCinematicOperator::m_pGame;

// FUNCTION: LEGORACERS2 0x45b920
cCinematicDirector::cCinematicDirector()
	: cObject(tGeneral, &g_cinematicManagerInit, 0)
{
	m_viewportState = new cCinematicDirectorImp;
	m_viewportState->m_pGame = 0;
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
		cCinematicDirector::m_pInstance->GetControl().SetNoAutoDelete(1);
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
	if (!(GetControl().GetMemAlloced())) {
		m_viewportState->m_pGame = new cCinematicGameInterfaceLR2;
		m_viewportState->m_pGame->InitGameInterface();
		cCinematicOperator::m_pGame = m_viewportState->m_pGame;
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
	m_viewportState->m_pGame->ShutdownGameInterface();
	delete m_viewportState->m_pGame;
	m_viewportState->m_pGame = 0;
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
	m_slotCount = m_pGame->GetNumViewports();
	cCinematicOperator* slot = m_slots;
	for (int i = 0; i < m_slotCount; i++, slot++) {
		slot->m_camera = m_pGame->GetViewportCamera(i);
		slot->m_entry = cCinematicOperator::m_ClearShot;
		slot->m_state = tViewportOff;
	}
}

// FUNCTION: LEGORACERS2 0x45bc10
void cCinematicDirector::SetViewportState(int p_slot, int p_mode)
{
	cCinematicOperator* slot = &m_viewportState->m_slots[p_slot];
	if (slot->m_state != p_mode) {
		slot->m_state = p_mode;
		if (!p_mode) {
			cObjectControl& flags = slot->m_camera->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
			flags.SetUpdateSleep(0);
			SetCameraFov(slot->m_camera, slot->m_baseFov);
		}
		else {
			cObjectControl& flags = slot->m_camera->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
			slot->m_baseFov = 100.0f;
			flags.SetUpdateSleep(1);
			slot->m_entry = cCinematicOperator::m_ClearShot;
			slot->m_entry.m_kind = tShotNone;
			slot->m_firstUpdate = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x45bca0
void cCinematicDirector::SetViewportReplaySpeed(int p_slot, float p_value)
{
	m_viewportState->m_slots[p_slot].m_replaySpeed = p_value;
}

// FUNCTION: LEGORACERS2 0x45bcc0
void cCinematicDirector::SetViewportShot(int p_slot, sCinematicShot& p_entry)
{
	m_viewportState->m_slots[p_slot].m_entry = p_entry;
	m_viewportState->m_slots[p_slot].InitializeShot();
}

// FUNCTION: LEGORACERS2 0x45bcf0
int cCinematicDirector::UpdateObject(float p_time)
{
	int i;
	int result = 0;
	for (i = 0; i < m_viewportState->m_slotCount; i++) {
		switch (m_viewportState->m_slots[i].m_state) {
		case tViewportDirected:
			m_viewportState->m_onlyHigherPriority = 0;
			result = 1;
			switch (m_viewportState->m_slots[i].UpdateShot(p_time)) {
			case tShotMayChange:
				m_viewportState->m_onlyHigherPriority = 1;
			case tShotMustChange:
				m_viewportState->SelectShot(i);
			}
			break;
		case tViewportExternal:
			result = 1;
			m_viewportState->m_slots[i].UpdateShot(p_time);
			break;
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x45bda0
int cCinematicDirectorImp::VerifyProposedShot(int p_slot, sCinematicShot* p_entry)
{
	if (m_slots[p_slot].m_entry.m_camera && m_slots[p_slot].m_entry.m_camera == p_entry->m_camera) {
		return 0;
	}

	return 1;
}

// Pick the camera that can see the followed object (and, when it moves, the point 1.5 s ahead of
// it) and is nearest to it. Stores the quantised distances of the winner (to the object / to the
// look-ahead point) in m_targetRange / m_aheadRange.
// FUNCTION: LEGORACERS2 0x45bdd0
cCinematicCamera* cCinematicDirectorImp::FindCameraForShot(sCinematicShot* p_entry)
{
	float bestDist = cCinematicCamera::MAX_DISTANCE_TO_CAMERA;
	float bestAhead = cCinematicCamera::MAX_DISTANCE_TO_CAMERA;
	cCinematicCamera* best = 0;
	cAtomPhysics* target = p_entry->m_followTarget;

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
			// a mobile body is a cMobilePhysics
			ahead.m_x = ((cMobilePhysics*) target)->m_vel.m_x * 1.5f + ahead.m_x;
			ahead.m_y = ((cMobilePhysics*) target)->m_vel.m_y * 1.5f + ahead.m_y;
			ahead.m_z = ((cMobilePhysics*) target)->m_vel.m_z * 1.5f + ahead.m_z;
			if (!camera->CanFilmPosition(ahead)) {
				continue;
			}
		}

		Vector c = camera->m_position;
		float dx = c.m_x - pos.m_x;
		float dy = c.m_y - pos.m_y;
		float dz = c.m_z - pos.m_z;
		float dist = dx * dx + dy * dy + dz * dz;
		if (dist < bestDist) {
			bestDist = dist;
			c = camera->m_position;
			dx = c.m_x - ahead.m_x;
			dy = c.m_y - ahead.m_y;
			dz = c.m_z - ahead.m_z;
			best = camera;
			bestAhead = dx * dx + dy * dy + dz * dz;
		}
	}
	m_targetRange = RangeForDistanceSquared(bestDist);
	m_aheadRange = RangeForDistanceSquared(bestAhead);
	return best;
}

// FUNCTION: LEGORACERS2 0x45bfb0
void cCinematicDirectorImp::SortShotList()
{
	if (m_sortedCount > 1) {
		for (int i = 1; i < m_sortedCount; i++) {
			sCinematicShot* key = m_sorted[i];
			int j = i;
			for (; j > 0; j--) {
				if (key->m_priority > m_sorted[j - 1]->m_priority) {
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
void cCinematicDirectorImp::SelectShot(int p_slot)
{
	m_sortedCount = m_pGame->BuildShotList(p_slot, 0x10, m_entries);
	SortShotList();
	for (int i = 0; i < m_sortedCount; i++) {
		sCinematicShot* entry = m_sorted[i];
		if (m_onlyHigherPriority == 1 && entry->m_priority <= m_slots[p_slot].m_entry.m_priority) {
			return;
		}

		cCinematicCamera* camera = entry->m_camera;
		if (!camera) {
			camera = FindCameraForShot(entry);
		}
		if (camera) {
			entry->m_camera = camera;
			SetShotParameters(entry);
			if (VerifyProposedShot(p_slot, entry)) {
				m_slots[p_slot].m_entry = *entry;
				m_slots[p_slot].InitializeShot();
				return;
			}
		}

		if (entry->m_priority == 10 || entry->m_priority == 8) {
			break;
		}
	}

	if (!m_onlyHigherPriority || m_sorted[0]->m_priority == 10) {
		SelectObjectBoundShot(p_slot);
	}
}

// FUNCTION: LEGORACERS2 0x45c100
void cCinematicDirectorImp::SelectObjectBoundShot(int p_slot)
{
	sCinematicShot* entry = &m_slots[p_slot].m_entry;
	if (entry->m_kind != tShotObjectStatic) {
		*entry = cCinematicOperator::m_ClearShot;
		entry->m_lookAtTarget = m_sorted[0]->m_followTarget;
		entry->m_kind = tShotObjectStatic;
		entry->m_zoomMode = tZoomDefault;
		entry->m_minDuration = 1.5f;
		entry->m_maxDuration = 3.4028235e38f;
		m_slots[p_slot].InitializeShot();
	}
}

// FUNCTION: LEGORACERS2 0x45c160
void cCinematicDirectorImp::SetShotParameters(sCinematicShot* p_entry)
{
	static const int s_table[3][3] = {{tZoomFixedSize, tZoomFixedSize, tZoomFixedSize},
		{tZoomFixedSize, tZoomFixedSize, tZoomFixedSize}, {tZoomFixedSize, tZoomFixedSize, tZoomFixedSize}};

	if (p_entry->m_kind != tShotNone) {
		if (p_entry->m_kind == tShotPathObject) {
			p_entry->m_zoomMode = tZoomDefault;
		}
		return;
	}

	cCinematicSpline* spline = p_entry->m_camera->GetSpline();
	if (spline) {
		p_entry->m_spline = spline;
		p_entry->m_kind = tShotPathObject;
		p_entry->m_zoomMode = tZoomDefault;
		return;
	}

	p_entry->m_kind = tShotFixedObject;
	if (p_entry->m_zoomMode == tZoomNone) {
		p_entry->m_zoomMode = s_table[m_targetRange][m_aheadRange];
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
	return m_viewportState->m_slots[p_slot].m_state;
}
