#ifndef CARBUILDERWHEEL_H
#define CARBUILDERWHEEL_H

#include "Engine/Objects/Object Control.h"
#include "Engine/Objects/Object Flags.h"
#include "Engine/Objects/GenStatic.h" // sInitGeneralStatic

class cLegoBrickObject;

// CreateALegoBrick builds its description from the PS2 inline constructors (Vector, Quaternion,
// sInitAtomPhysics, cObjectControl, sInitCObject, the description's own). All of them are CALLED there:
// the description constructor takes the model name BY VALUE and gets a string literal, and VC6 inlines
// nothing in a constructor call with an implicit conversion to a by-value class parameter (rule
// IMPLICIT-BYVAL-CTOR). So their out-of-line copies are emitted in this unit,
// right after CreateALegoBrick (0x404100 - 0x404260), and other units call them too.

// sObjectDesc::m_flags: cObjectControl (Object Flags.h; constructor 0x404150 in LegoBrick Utils.cpp).
void DestroyALegoBrick(cObject* p_object);
class cLegoBrickUtils {
public:
	static cLegoBrickObject* CreateALegoBrick(); // 0x403fd0 (PS2 cLegoBrickUtils::CreateALegoBrick)
	void DestroyALegoBrick(cLegoBrickObject*); // PS2 (no PC body; return type assumed)
};


#endif // CARBUILDERWHEEL_H
