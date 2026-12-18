#include "speedconv.h"
#include "startlights.h"
#include "awarddisplay.h"
#include "generalmobile.h"
#include "gameprogress.h"
#include "terrain.h"

// Static initialisers: 0x439070/0x439080 (2 pi, from maths.h), 0x439090/0x4390a0 and
// 0x4390c0/0x4390d0 (the two values below), 0x4390f0/0x439100 (the factory).

// GLOBAL: LEGORACERS2 0x56c2f0
cRegisterAwardDisplay RegisterAwardDisplay = cRegisterAwardDisplay("cAwardDisplay");

// GLOBAL: LEGORACERS2 0x541b64
cObjectFactory* pRegisterAwardDisplay = &RegisterAwardDisplay;

// cAwardDisplay::`scalar deleting destructor' (0x4391c0) is an ICF fold group: paired through the fold pin in
// third_party/strmbase/library_folds.txt (tools/foldsyms.py), whichever copy the linker keeps.

// 0x4391b0 cAwardDisplay::VTable0x50 is in-class (header).

// FUNCTION: LEGORACERS2 0x4391e0
void cAwardDisplay::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		m_model1 = cModel::Read(m_name1.m_name, 1, 0, 0);
		m_model2 = cModel::Read(m_name2.m_name, 1, 0, 0);
	}

	cGeneralStatic::InitialiseObject();

	if (IsAwardOn()) {
		m_unk0x1c0 = 1;
		m_pRenderObject->m_pModel = m_model2;
	}
}

// FUNCTION: LEGORACERS2 0x439250
void cAwardDisplay::ShutDownObject()
{
	m_pRenderObject->m_pModel = m_model1;
	((cGeneralMobile*) this)->cGeneralMobile::ShutDownObject(); // the original shares 0x4bcef0 with cGeneralMobile
	ModelTracker.DeleteModel(m_model2);
	ModelTracker.DeleteModel(m_model1);
}

// FUNCTION: LEGORACERS2 0x439290
int cAwardDisplay::UpdateObject(float p_time)
{
	int result = 0;

	if (m_unk0x1c0 == 0 && IsAwardOn()) {
		result = 1;
		m_unk0x1c0 = result;
		m_pRenderObject->m_pModel = m_model2;
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4392d0
int cAwardDisplay::IsAwardOn()
{
	cGoldenBrickAwards first = gTheGameManager.m_pStoryManager->m_unlocks;

	switch (m_type) {
	case 0:
	case 1:
	case 2:
	case 3:
		return first.HasGoldenBrickRace(gpRaceData->m_worldID, m_type + 1);
	case 4:
	case 5:
	case 6:
		return first.HasGoldenBrickHidden(gpRaceData->m_worldID, m_type - 4);
	case 7:
		break;
	default:
		return 0;
	}

	if (gpRaceData->m_worldID == tWorldXalax) {
		return gTheGameManager.m_pStoryManager->m_xalaxBossBeaten;
	}

	return gTheGameManager.m_pStoryManager->m_medals.HasCarUpgradeForWorld(gpRaceData->m_worldID);
}
