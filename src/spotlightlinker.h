#ifndef SPOTLIGHTLINKER_H
#define SPOTLIGHTLINKER_H

#include "light.h"
#include "spline.h"

// The parent object of a cSpotLightLinker: something with a length at 0x68 and a position along
// itself (0x4d1d90). The name is unknown.
typedef cSpline cUnk0x4d1d90;

// Moves a spot light along its parent object. 0x8c bytes.
// VTABLE: LEGORACERS2 0x5374a8 cSpotLightLinker
class cSpotLightLinker : public cObject {
public:
	cSpotLightLinker(sObjectDesc* p_desc);

	virtual void InitialiseObject();
	virtual int VTable0x18(float p_time);

	void FollowSpline(cUnk0x4d1d90* p_curve, cSpotLight* p_light, float p_time);

	String24 m_unk0x58;         // 0x58
	cUnk0x4d1d90* m_unk0x70;   // 0x70
	cSpotLight* m_unk0x74;     // 0x74
	float m_unk0x78;           // 0x78
	float m_unk0x7c;           // 0x7c
	float m_unk0x80;           // 0x80
	float m_unk0x84;           // 0x84
	unsigned int m_unk0x88;    // 0x88
};

#endif // SPOTLIGHTLINKER_H
