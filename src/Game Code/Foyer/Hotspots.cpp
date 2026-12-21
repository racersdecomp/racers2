#include "Engine/Core/Speed Conversion.h"
#include "Game Code/Foyer/Hotspots.h"
#include "Game Code/Foyer/foyer.h"
#include "Game Code/Game Control/Game Data.h"

// Static initialisers: 0x43c230/0x43c240 (2 pi, from maths.h), 0x43c250/0x43c260 (the factory).

// GLOBAL: LEGORACERS2 0x56cc08
cRegisterFoyerHotSpot RegisterFoyerHotSpot = cRegisterFoyerHotSpot("cFoyerHotSpot");

// FUNCTION: LEGORACERS2 0x43c2f0
void cFoyerHotSpot::InitialiseObject()
{
	cObject::InitialiseObject();
	gTheGameManager.pFoyerManager->RegisterHotSpot(this);
}

// FUNCTION: LEGORACERS2 0x43c310
void cFoyerHotSpot::ShutDownObject()
{
	if (gTheGameManager.pFoyerManager) {
		gTheGameManager.pFoyerManager->UnregisterHotSpot(this);
	}

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x43c330
int cFoyerHotSpot::CheckObjectActivation(const Vector& p_pos) const
{
	Vector d = p_pos;
	d -= m_Pos;

	float distSq = d.GetLengthSquared();
	if (m_RadiusSq > distSq) {
		return 1;
	}

	return 0;
}
