#ifndef CARBUILDERWHEEL_H
#define CARBUILDERWHEEL_H

#include "objectlist.h"

class cCarBuilderBrick;

// Constructors that build an sObjectDesc piece by piece. They are ordinary (not inline) functions
// defined in carbuilderwheel.cpp after FUN_00403fd0, and other units call them too (0x404100 from
// 74 places, 0x404150 from 10). In the original they are probably constructors of sVec3, sQuat,
// sPlacementDesc and sObjectDesc themselves; here they are derived helper types so the shared
// aggregates in maths.h / stubs.h / objectlist.h keep no constructors.

struct sVec3Init : public sVec3 {
	sVec3Init(float p_x, float p_y, float p_z);
};

struct sQuatInit : public sQuat {
	sQuatInit(const sVec3& p_v, float p_w);
};

struct sPlacementDescInit : public sPlacementDesc {
	sPlacementDescInit(const sVec3& p_pos, const sQuat& p_rot, float p_a, float p_b, float p_c);
};

// sObjectDesc::m_flags.
// SIZE 0x04
struct sObjectFlags {
	sObjectFlags(int p_a, int p_b, int p_c, int p_d, unsigned char p_e, int p_f, unsigned char p_g, int p_h, int p_i, int p_j);

	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
	unsigned int m_bit2 : 1;
	unsigned int m_bit3 : 1; // visible
	unsigned int m_bit4 : 1;
	unsigned int m_bits5 : 8;
	unsigned int m_bits13 : 8;
	unsigned int m_bit21 : 1;
	unsigned int m_bit22 : 1;
	unsigned int m_bit23 : 1;
	unsigned int m_bit24 : 1;
	unsigned int m_bit25 : 1;
	unsigned int m_bits26 : 6;
};

// The first 0x34 bytes of an sObjectDesc.
// SIZE 0x34
// The common description with the model file name of a static object (0x5c, sFileName): what
// sObjectDescInit builds. sObjectDesc itself stops at 0x60 because other descriptions derive from it.
// SIZE 0xdc
struct sObjectDescModel : public sObjectDesc {
	char m_unk0x60[0xdc - 0x60]; // 0x60 rest of the model file name
};

struct sObjectDescHead {
	sObjectDescHead(const sObjectFlags& p_flags, const sName24& p_name, const sName24& p_parentName);

	sObjectFlags m_flags;   // 0x00
	sName24 m_name;         // 0x04
	sName24 m_parentName;   // 0x1c
};

// Same layout as sObjectDesc.
// SIZE 0xdc
struct sObjectDescInit {
	sObjectDescInit(const sObjectDescHead& p_head, const sPlacementDesc& p_placement, sFileName p_model);

	sObjectDescHead m_head;      // 0x00
	sPlacementDesc m_placement;  // 0x34
	sFileName m_model;           // 0x5c
};

cCarBuilderBrick* FUN_00403fd0();
void FUN_004042a0(cObject* p_object);

extern char g_unk0x553888[];

#endif // CARBUILDERWHEEL_H
