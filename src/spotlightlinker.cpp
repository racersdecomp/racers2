#include "speedconv.h"
#include "spotlightlinker.h"
#include "maths.h"

// FUNCTION: LEGORACERS2 0x501b40
cSpotLightLinker::cSpotLightLinker(sObjectDesc* p_desc)
	: cObject(tGeneral, p_desc, 0), m_unk0x58(g_emptyName), m_unk0x7c(((sSpotLightLinkerDesc*) p_desc)->m_unk0x4c), m_unk0x80(0), m_unk0x84(((sSpotLightLinkerDesc*) p_desc)->m_unk0x50), m_unk0x88(0)
{
}

// FUNCTION: LEGORACERS2 0x501ba0
void cSpotLightLinker::InitialiseObject()
{
	cObject::InitialiseObject();
	m_unk0x58 = ((sSpotLightLinkerDesc*) m_desc)->m_lightName;
	String24 empty(g_emptyName);
	if (m_unk0x58.FUN_inline_Equals(&empty)) {
		m_unk0x88 |= 0x80;
	}
	else {
		m_unk0x74 = (cSpotLight*) cObject::GetcObject(m_unk0x58, 1, 0);
		m_unk0x70 = (cUnk0x4d1d90*) m_parent;
		SetLength(m_unk0x70->m_length);
	}
}

// FUNCTION: LEGORACERS2 0x501c40
int cSpotLightLinker::UpdateObject(float p_time)
{
	if (m_unk0x88 & 0x80) {
		return 0;
	}

	FollowSpline(m_unk0x70, m_unk0x74, p_time);
	return 1;
}

// FUNCTION: LEGORACERS2 0x501c70
void cSpotLightLinker::FollowSpline(cUnk0x4d1d90* p_curve, cSpotLight* p_light, float p_time)
{
	float t = p_time * m_unk0x7c + m_unk0x80;
	if (t >= m_unk0x78) {
		t = t - m_unk0x78;
	}
	else if (t < 0.0f) {
		t = t + m_unk0x78;
	}

	Vector position;
	int unused;
	p_curve->GetPointAtDistance(position, t, unused);
	m_unk0x80 = t;

	if ((position -= m_unk0x74->m_position).GetLengthSquared() > 0.0f) {
		position.Normalise();
		m_unk0x74->SetDirection(position);
		m_unk0x74->SetLightInfo();
	}
}

// VTABLE: LEGORACERS2 0x5374f8
class cRegisterSpotLightLinker : public cObjectFactory {
public:
	cRegisterSpotLightLinker() : cObjectFactory("cSpotLightLinker") {}
	// FUNCTION: LEGORACERS2 0x501d80
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) { return new cSpotLightLinker((sObjectDesc*) p_desc); }
};

// GLOBAL: LEGORACERS2 0x6f9bc8
static cRegisterSpotLightLinker g_spotLightLinkerFactory;

// GLOBAL: LEGORACERS2 0x54ba8c
cObjectFactory* g_unk0x54ba8c = &g_spotLightLinkerFactory;

