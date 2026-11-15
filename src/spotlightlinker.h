#ifndef SPOTLIGHTLINKER_H
#define SPOTLIGHTLINKER_H

#include "light.h"

// The parent object of a cSpotLightLinker: something with a length at 0x68 and a position along
// itself (0x4d1d90). The name is unknown.
class cUnk0x4d1d90 : public cObject {
public:
	float FUN_004d1a20();
	float FUN_004d1a70();
	float FUN_004d1aa0(int p_i, float p_a, int p_b, int p_c);
	float FUN_004d1d90(sVec3* p_position, float p_t, float* p_unused);

	sVec3* m_unk0x58;     // 0x58 points, 0x20 apart (w/g15)
	int m_unk0x5c;        // 0x5c
	int m_unk0x60;        // 0x60 point count
	char m_unk0x64[0x4];
	float m_unk0x68;      // 0x68 length
};

// Moves a spot light along its parent object. 0x8c bytes.
// VTABLE: LEGORACERS2 0x5374a8 cSpotLightLinker
class cSpotLightLinker : public cObject {
public:
	cSpotLightLinker(sObjectDesc* p_desc);

	virtual void FUN_004a2f10();
	virtual int VTable0x18(float p_time);

	void FUN_00501c70(cUnk0x4d1d90* p_curve, cSpotLight* p_light, float p_time);

	sName24 m_unk0x58;         // 0x58
	cUnk0x4d1d90* m_unk0x70;   // 0x70
	cSpotLight* m_unk0x74;     // 0x74
	float m_unk0x78;           // 0x78
	float m_unk0x7c;           // 0x7c
	float m_unk0x80;           // 0x80
	float m_unk0x84;           // 0x84
	unsigned int m_unk0x88;    // 0x88
};

#endif // SPOTLIGHTLINKER_H
