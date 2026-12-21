#include "Engine/Core/Speed Conversion.h"
#include "Engine/Render/SpotLightLinker.h"
#include "Engine/Core/maths.h"

// FUNCTION: LEGORACERS2 0x501b40
cSpotLightLinker::cSpotLightLinker(sInitSpotLightLinker* p_desc)
	: cObject(tGeneral, p_desc, 0), m_LightName(""), m_Speed(p_desc->m_Speed), m_Distance(0), m_StartPercent(p_desc->m_StartPercent), m_Flags(0)
{
}

// FUNCTION: LEGORACERS2 0x501ba0
void cSpotLightLinker::InitialiseObject()
{
	cObject::InitialiseObject();
	m_LightName = ((sInitSpotLightLinker*) pDesc)->m_LightName;
	String24 empty("");
	if (m_LightName == empty) {
		m_Flags |= 0x80;
	}
	else {
		m_pLight = (cSpotLight*) cObject::GetcObject(m_LightName, 1, 0);
		m_pSpline = (cSpline*) pParent;
		SetLength(m_pSpline->m_Length);
	}
}

// FUNCTION: LEGORACERS2 0x501c40
int cSpotLightLinker::UpdateObject(float p_time)
{
	if (m_Flags & 0x80) {
		return 0;
	}

	FollowSpline(m_pSpline, m_pLight, p_time);
	return 1;
}

// FUNCTION: LEGORACERS2 0x501c70
void cSpotLightLinker::FollowSpline(cSpline* p_curve, cSpotLight* p_light, float p_time)
{
	float t = p_time * m_Speed + m_Distance;
	if (t >= m_Length) {
		t = t - m_Length;
	}
	else if (t < 0.0f) {
		t = t + m_Length;
	}

	Vector position;
	int unused;
	p_curve->GetPointAtDistance(position, t, unused);
	m_Distance = t;

	if ((position -= m_pLight->m_Position).GetLengthSquared() > 0.0f) {
		position.Normalise();
		m_pLight->SetDirection(position);
		m_pLight->SetLightInfo();
	}
}

// VTABLE: LEGORACERS2 0x5374f8
class cRegisterSpotLightLinker : public cObjectFactory {
public:
	cRegisterSpotLightLinker() : cObjectFactory("cSpotLightLinker") {}
	// FUNCTION: LEGORACERS2 0x501d80
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) { return new cSpotLightLinker((sInitSpotLightLinker*) p_desc); }
};

// GLOBAL: LEGORACERS2 0x6f9bc8
static cRegisterSpotLightLinker RegisterSpotLightLinker;

// GLOBAL: LEGORACERS2 0x54ba8c
cObjectFactory* pRegisterSpotLightLinker = &RegisterSpotLightLinker;

