#ifndef GENERALSTATIC_H
#define GENERALSTATIC_H

#include "objectlist.h"

// PS2 sInitGeneralStatic (cGeneralStatic::cGeneralStatic(eObjType, sInitGeneralStatic*) [0x4a3cd0 HIGH]): head, placement
// and the model file name. No PS2 DWARF layout: the head is the sInitCObject base by the sInitAmbientLight DWARF pattern
// (like sObjectDesc, sInitGeneralMobile). Also the description type of the cGeneralStatic subclasses until each gets its
// PS2 sInitX (init/desc block D6). Moved from carbuilderwheel.h; its reader twin sObjectDescModel is gone (op143). The model is raw
// storage: the wheel-peg sites (0x46a2e0, 0x4011b0) build it with no model and set it per wheel, and neither the PC nor
// the PS2 code runs an sFileName default constructor there (lint3).
// SIZE 0xdc
struct sInitGeneralStatic : public sInitCObject {
	sInitGeneralStatic(const sInitCObject& p_head, const sPlacementDesc& p_placement)
		: sInitCObject(p_head), m_Placement(p_placement)
	{
	}
	// FUNCTION: LEGORACERS2 0x404260
	sInitGeneralStatic(const sInitCObject& p_head, const sPlacementDesc& p_placement, sFileName p_model)
		: sInitCObject(p_head), m_Placement(p_placement)
	{
		AsFileName(m_Model) = p_model;
	}

	sPlacementDesc m_Placement; // 0x34
	char m_Model[0x80];         // 0x5c sFileName
};

// Static scenery object, 0xb4 bytes.
// VTABLE: LEGORACERS2 0x5352ec cObject
// VTABLE: LEGORACERS2 0x53529c cAtomPhysics
class cGeneralStatic : public cObject, public cAtomPhysics {
public:
	cGeneralStatic(eObjType p_type, sInitGeneralStatic* p_desc);
	~cGeneralStatic();
	void InitialiseObject();
	void ShutDownObject(); // 0x4bcef0 in the original vtable, not in this file
};

class cObjectFactory;
extern cObjectFactory* pRegisterGenStatic;
extern cObjectFactory* pRegisterMergedGenStatic;

#endif // GENERALSTATIC_H
