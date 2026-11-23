#ifndef CARBUILDERWHEEL_H
#define CARBUILDERWHEEL_H

#include "objectlist.h"
#include "objflags.h"

class cLegoBrickObject;

// Constructors that build an sObjectDesc piece by piece. They are ordinary (not inline) functions
// defined in carbuilderwheel.cpp after CreateALegoBrick, and other units call them too (0x404100 from
// 74 places, 0x404150 from 10). In the original they are probably constructors of Vector, Quaternion,
// sPlacementDesc and sObjectDesc themselves; here they are derived helper types so the shared
// aggregates in maths.h / stubs.h / objectlist.h keep no constructors.

// (named sVec3InitCB: vec3init.h has the inline sVec3Init)
struct sVec3InitCB : public Vector {
	// FUNCTION: LEGORACERS2 0x404100
	sVec3InitCB(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

struct sQuatInit : public Quaternion {
	sQuatInit(const Vector& p_v, float p_w);
};

struct sPlacementDescInit : public sPlacementDesc {
	sPlacementDescInit(const Vector& p_pos, const Quaternion& p_rot, float p_a, float p_b, float p_c);
};

// sObjectDesc::m_flags: sObjectFlags (objflags.h; constructor 0x404150 in carbuilderwheel.cpp).

// The first 0x34 bytes of an sObjectDesc.
// SIZE 0x34
// The common description with the model file name of a static object (0x5c, sFileName): what
// sObjectDescInit builds. sObjectDesc itself stops at 0x60 because other descriptions derive from it.
// SIZE 0xdc
struct sObjectDescModel : public sObjectDesc {
	char m_unk0x60[0xdc - 0x60]; // 0x60 rest of the model file name
};

struct sObjectDescHeadCB {
	sObjectDescHeadCB(const sObjectFlags& p_flags, const String24& p_name, const String24& p_parentName);

	sObjectFlags m_flags;   // 0x00
	String24 m_name;         // 0x04
	String24 m_parentName;   // 0x1c
};

// Same layout as sObjectDesc.
// SIZE 0xdc
struct sObjectDescInit {
	sObjectDescInit(const sObjectDescHeadCB& p_head, const sPlacementDesc& p_placement, sFileName p_model);

	sObjectDescHeadCB m_head;      // 0x00
	sPlacementDesc m_placement;  // 0x34
	sFileName m_model;           // 0x5c
};

cLegoBrickObject* CreateALegoBrick();
void FUN_004042a0(cObject* p_object);

extern char g_unk0x553888[];

#endif // CARBUILDERWHEEL_H
