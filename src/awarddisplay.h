#ifndef AWARDDISPLAY_H
#define AWARDDISPLAY_H

#include "generalstatic.h"
#include "hud.h"
#include "model.h"
#include "gmglobals.h"
#include "gameprogress.h"
#include "camera.h"
#include "particlepool.h"
#include "name.h"
#include "light.h"
#include "soundmanager.h"
#include "posobject.h"
#include "terrain.h"
#include "racemanager.h"
#include "objectfactory.h"

// The model loader (cModel::FUN_004a7d40) and the model cache ModelTracker (0x579168): model.h.

// The global at 0x554484 (cStoryManager, unlock sets at 0x1df4 / 0x1dfc): gameprogress.h.

// Parameters of a cAwardDisplay in its description (overlaying sObjectDesc::m_unk0x5c).
struct sAwardDisplayParams {
	sFileName m_model1; // 0x5c
	sFileName m_model2; // 0xdc
	int m_type;         // 0x15c
};

// Displays an award model that is swapped for a second one once the award is won. The name is
// a guess (the factory is registered as "cAwardDisplay").
// SIZE 0x1c4
// VTABLE: LEGORACERS2 0x530b30 cObject
// VTABLE: LEGORACERS2 0x530ae0 cAtomPhysics
class cAwardDisplay : public cGeneralStatic {
public:
	cAwardDisplay(sObjectDesc* p_desc)
		: cGeneralStatic(9, p_desc), m_name1(((sAwardDisplayParams*) &p_desc->m_unk0x5c)->m_model1),
		  m_name2(((sAwardDisplayParams*) &p_desc->m_unk0x5c)->m_model2),
		  m_type(((sAwardDisplayParams*) &p_desc->m_unk0x5c)->m_type), m_unk0x1c0(0)
	{
	}

	void InitialiseObject();
	int UpdateObject(float p_time); // VTable0x18
	void ShutDownObject();
	// GetObjectSize on the PS2 (multidef there: an in-class definition); a virtual slot 20.
	// FUNCTION: LEGORACERS2 0x4391b0
	virtual int GetObjectSize() { return sizeof(*this); } // VTable0x50

	int IsAwardOn();

	sFileName m_name1;  // 0xb4
	sFileName m_name2;  // 0x134
	cModel* m_model1;   // 0x1b4
	cModel* m_model2;   // 0x1b8
	int m_type;         // 0x1bc
	int m_unk0x1c0;     // 0x1c0
};

// VTABLE: LEGORACERS2 0x530ad0
class cRegisterAwardDisplay : public cObjectFactory {
public:
	cRegisterAwardDisplay(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x439120
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cAwardDisplay((sObjectDesc*) p_desc); }
};

#endif // AWARDDISPLAY_H
