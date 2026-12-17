#include "speedconv.h"
#include "spotlightlinker.h"
#include "maths.h"

// FUNCTION: LEGORACERS2 0x501b40
cSpotLightLinker::cSpotLightLinker(sInitSpotLightLinker* p_desc)
	: cObject(tGeneral, p_desc, 0), m_lightName(g_emptyName), m_speed(p_desc->m_speed), m_distance(0), m_startPercent(p_desc->m_startPercent), m_flags(0)
{
}

// FUNCTION: LEGORACERS2 0x501ba0
void cSpotLightLinker::InitialiseObject()
{
	cObject::InitialiseObject();
	m_lightName = ((sInitSpotLightLinker*) m_desc)->m_lightName;
	String24 empty(g_emptyName);
	if (m_lightName == empty) {
		m_flags |= 0x80;
	}
	else {
		m_light = (cSpotLight*) cObject::GetcObject(m_lightName, 1, 0);
		m_spline = (cSpline*) m_parent;
		SetLength(m_spline->m_length);
	}
}

// FUNCTION: LEGORACERS2 0x501c40
int cSpotLightLinker::UpdateObject(float p_time)
{
	if (m_flags & 0x80) {
		return 0;
	}

	FollowSpline(m_spline, m_light, p_time);
	return 1;
}

// FUNCTION: LEGORACERS2 0x501c70
void cSpotLightLinker::FollowSpline(cSpline* p_curve, cSpotLight* p_light, float p_time)
{
	float t = p_time * m_speed + m_distance;
	if (t >= m_length) {
		t = t - m_length;
	}
	else if (t < 0.0f) {
		t = t + m_length;
	}

	Vector position;
	int unused;
	p_curve->GetPointAtDistance(position, t, unused);
	m_distance = t;

	if ((position -= m_light->m_position).GetLengthSquared() > 0.0f) {
		position.Normalise();
		m_light->SetDirection(position);
		m_light->SetLightInfo();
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
static cRegisterSpotLightLinker g_spotLightLinkerFactory;

// GLOBAL: LEGORACERS2 0x54ba8c
cObjectFactory* pRegisterSpotLightLinker = &g_spotLightLinkerFactory;

