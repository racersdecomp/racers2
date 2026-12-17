#ifndef SPOTLIGHTLINKER_H
#define SPOTLIGHTLINKER_H

#include "light.h"
#include "spline.h"

// The parent object of a cSpotLightLinker: something with a length at 0x68 and a position along
// itself (0x4d1d90). The name is unknown.
typedef cSpline cUnk0x4d1d90;

// Description of a cSpotLightLinker: the common 0x34-byte header, then the light's name and two percentages.
// Read through the object description passed to the factory (like light.h sInitSpotLight).
struct sSpotLightLinkerDesc {
	cObjectControl m_flags;   // 0x00
	String24 m_name;          // 0x04
	String24 m_parentName;    // 0x1c
	String24 m_lightName;     // 0x34
	float m_unk0x4c;          // 0x4c
	float m_unk0x50;          // 0x50
};

// Moves a spot light along its parent object. 0x8c bytes.
// VTABLE: LEGORACERS2 0x5374a8 cSpotLightLinker
class cSpotLightLinker : public cObject {
public:
	cSpotLightLinker(sObjectDesc* p_desc);

	virtual void InitialiseObject();
	virtual int UpdateObject(float p_time); // VTable0x18

	void FollowSpline(cUnk0x4d1d90* p_curve, cSpotLight* p_light, float p_time);

	// Sets the length of the path and the start offset (m_unk0x84 percent of it).
	void SetLength(float p_length)
	{
		m_unk0x78 = p_length;
		m_unk0x80 = m_unk0x78 * m_unk0x84 * 0.01f;
	}

	String24 m_unk0x58;         // 0x58
	cUnk0x4d1d90* m_unk0x70;   // 0x70
	cSpotLight* m_unk0x74;     // 0x74
	float m_unk0x78;           // 0x78
	float m_unk0x7c;           // 0x7c
	float m_unk0x80;           // 0x80
	float m_unk0x84;           // 0x84
	unsigned int m_unk0x88;    // 0x88
};

class cObjectFactory;
extern cObjectFactory* g_unk0x54ba8c;

#endif // SPOTLIGHTLINKER_H
