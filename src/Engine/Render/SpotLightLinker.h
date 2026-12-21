#ifndef SPOTLIGHTLINKER_H
#define SPOTLIGHTLINKER_H

#include "Engine/Render/Lighting.h"
#include "Engine/Splines/Splines.h"

// Description of a cSpotLightLinker: the common header, then the light's name, its speed along the path and its
// start position.
struct sInitSpotLightLinker : public sInitCObject { // UNSURE-NAME
	String24 m_LightName;     // 0x34
	float m_Speed;            // 0x4c UNSURE-NAME: distance per second
	float m_StartPercent;     // 0x50 UNSURE-NAME: start position, percent of the length
};

// Moves along its parent spline and keeps a spot light aimed at the moving point. 0x8c bytes.
// VTABLE: LEGORACERS2 0x5374a8 cSpotLightLinker
class cSpotLightLinker : public cObject {
public:
	cSpotLightLinker(sInitSpotLightLinker* p_desc);

	virtual void InitialiseObject();
	virtual int UpdateObject(float p_time); // VTable0x18

	void FollowSpline(cSpline* p_curve, cSpotLight* p_light, float p_time);

	// Sets the length of the path and the start position (m_startPercent percent of it).
	void SetLength(float p_length)
	{
		m_Length = p_length;
		m_Distance = m_Length * m_StartPercent * 0.01f;
	}

	String24 m_LightName;  // 0x58 UNSURE-NAME
	cSpline* m_pSpline;     // 0x70 UNSURE-NAME: the parent object
	cSpotLight* m_pLight;   // 0x74 UNSURE-NAME: found by m_lightName
	float m_Length;        // 0x78 UNSURE-NAME
	float m_Speed;         // 0x7c UNSURE-NAME
	float m_Distance;      // 0x80 UNSURE-NAME: distance along the spline
	float m_StartPercent;  // 0x84 UNSURE-NAME
	unsigned int m_Flags;  // 0x88 UNSURE-NAME: 0x80 disabled (no light name)
};

class cObjectFactory;
extern cObjectFactory* pRegisterSpotLightLinker;

#endif // SPOTLIGHTLINKER_H
