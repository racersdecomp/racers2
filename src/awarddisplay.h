#ifndef AWARDDISPLAY_H
#define AWARDDISPLAY_H

#include "generalstatic.h"
#include "hud.h"
#include "model.h"
#include "startlights.h"

// The model loader (cModel::FUN_004a7d40) and the model cache g_modelCache (0x579168): model.h.

// The global at 0x554484 (cUnk0x554484, with the pairs at 0x1df4 / 0x1dfc): startlights.h.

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
// VTABLE: LEGORACERS2 0x530ae0 cUnk0x54
class cAwardDisplay : public cGeneralStatic {
public:
	cAwardDisplay(sObjectDesc* p_desc)
		: cGeneralStatic(9, p_desc), m_name1(((sAwardDisplayParams*) &p_desc->m_unk0x5c)->m_model1),
		  m_name2(((sAwardDisplayParams*) &p_desc->m_unk0x5c)->m_model2),
		  m_type(((sAwardDisplayParams*) &p_desc->m_unk0x5c)->m_type), m_unk0x1c0(0)
	{
	}

	void FUN_004a2f10();
	int VTable0x18(float p_time);
	void FUN_004a2fe0();
	int VTable0x50();

	int FUN_004392d0();

	sFileName m_name1;  // 0xb4
	sFileName m_name2;  // 0x134
	cModel* m_model1;   // 0x1b4
	cModel* m_model2;   // 0x1b8
	int m_type;         // 0x1bc
	int m_unk0x1c0;     // 0x1c0
};

// VTABLE: LEGORACERS2 0x530ad0
class cAwardDisplayFactory : public cObjectFactory {
public:
	cAwardDisplayFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // AWARDDISPLAY_H
