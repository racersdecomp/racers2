#ifndef CARBUILDERWHEEL_H
#define CARBUILDERWHEEL_H

#include "objectlist.h"
#include "objflags.h"

class cLegoBrickObject;

// CreateALegoBrick builds its description from the PS2 inline constructors (Vector, Quaternion,
// sInitAtomPhysics, cObjectControl, sInitCObject, the description's own). All of them are CALLED there:
// the description constructor takes the model name BY VALUE and gets a string literal, and VC6 inlines
// nothing in a constructor call with an implicit conversion to a by-value class parameter (rule
// IMPLICIT-BYVAL-CTOR, notes/workers/fxi1.md). So their out-of-line copies are emitted in this unit,
// right after CreateALegoBrick (0x404100 - 0x404260), and other units call them too.

// sObjectDesc::m_flags: sObjectFlags (objflags.h; constructor 0x404150 in carbuilderwheel.cpp).

// The first 0x34 bytes of an sObjectDesc.
// SIZE 0x34
// The common description with the model file name of a static object (0x5c, sFileName): what
// sObjectDescInit builds. sObjectDesc itself stops at 0x60 because other descriptions derive from it.
// SIZE 0xdc
struct sObjectDescModel : public sObjectDesc {
	char m_unk0x60[0xdc - 0x60]; // 0x60 rest of the model file name
};

// Same layout as sObjectDesc.
// SIZE 0xdc
struct sObjectDescInit {
	// FUNCTION: LEGORACERS2 0x404260
	sObjectDescInit(const sInitCObject& p_head, const sPlacementDesc& p_placement, sFileName p_model)
		: m_head(p_head), m_placement(p_placement), m_model(p_model)
	{
	}

	sInitCObject m_head;      // 0x00
	sPlacementDesc m_placement;  // 0x34
	sFileName m_model;           // 0x5c
};

void FUN_004042a0(cObject* p_object);

extern char g_unk0x553888[];

// PS2 cLegoBrickUtils: a class of static helpers on PS2.
class cLegoBrickUtils {
public:
	static cLegoBrickObject* CreateALegoBrick(); // 0x403fd0 (PS2 cLegoBrickUtils::CreateALegoBrick)
};


#endif // CARBUILDERWHEEL_H
