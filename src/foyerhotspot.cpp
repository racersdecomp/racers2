#include "speedconv.h"
#include "foyerhotspot.h"
#include "foyer.h"
#include "gamemanager.h"

// Static initialisers: 0x43c230/0x43c240 (2 pi, from maths.h), 0x43c250/0x43c260 (the factory).

// GLOBAL: LEGORACERS2 0x56cc08
cRegisterFoyerHotSpot g_foyerHotSpotFactory = cRegisterFoyerHotSpot("cFoyerHotSpot");

// FUNCTION: LEGORACERS2 0x43c2f0
void cFoyerHotSpot::InitialiseObject()
{
	cObject::InitialiseObject();
	gTheGameManager.m_pFoyerManager->RegisterHotSpot(this);
}

// FUNCTION: LEGORACERS2 0x43c310
void cFoyerHotSpot::ShutDownObject()
{
	if (gTheGameManager.m_pFoyerManager) {
		gTheGameManager.m_pFoyerManager->UnregisterHotSpot(this);
	}

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x43c330
int cFoyerHotSpot::CheckObjectActivation(const Vector& p_pos) const
{
	Vector d = p_pos;
	d -= m_pos;

	float distSq = d.GetLengthSquared();
	if (m_radiusSq > distSq) {
		return 1;
	}

	return 0;
}
