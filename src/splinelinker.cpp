#include "speedconv.h"
#include "maths.h"
#include "splinelinker.h"
#include "vec3init.h"
#include "bodybits.h"

#define AT(T, p, off) (*(T*) ((char*) (p) + (off)))

// Static initialisers: 0x4d6ae0/0x4d6af0 (2 pi, from maths.h), 0x4d7330/0x4d7340 (the factory).

// FUNCTION: LEGORACERS2 0x4d6b00
cSplineLinker::cSplineLinker(sSplineLinkerDesc* p_desc)
	: cObject(9, p_desc, 0), m_spline(0), m_target(0), m_unk0x94(p_desc->m_unk0x64), m_unk0xa0(p_desc->m_unk0x6c),
	  m_unk0xa4(p_desc->m_unk0x70), m_unk0xa8(p_desc->m_unk0x74), m_unk0xac(p_desc->m_unk0x78),
	  m_unk0xb0(p_desc->m_unk0x7c)
{
	m_unk0x98 = 0;
	m_unk0x9c = 0;
	if (p_desc->m_unk0x68) {
		m_unk0x9c = 4;
	}

	if (m_unk0xa0 != 0.0f) {
		m_unk0x9c |= 2;
	}

	if (m_unk0xa4 != 0.0f) {
		m_unk0x9c |= 8;
	}

	if (p_desc->m_unk0x80) {
		m_unk0x9c |= 0x10;
	}
}

// Whether a name is set (differs from the empty name).
static inline int FUN_inline_IsNamed(const String24* p_name)
{
	String24 empty(g_unk0x553888);
	return !p_name->FUN_inline_Equals(&empty);
}

// FUNCTION: LEGORACERS2 0x4d6c00
void cSplineLinker::InitialiseObject()
{
	cObject::InitialiseObject();
	m_name = *(String24*) &m_desc->m_placement;
	m_targetName = *(String24*) ((char*) m_desc + 0x4c);
	{
		if (FUN_inline_IsNamed(&m_name)) {
			m_spline = (cSplineObject*) FUN_004a37f0(&m_name, 1, 0);
		} else {
			m_unk0x9c |= 0x80;
		}
	}

	{
		if (FUN_inline_IsNamed(&m_targetName)) {
			cObject* target = FUN_004a37f0(&m_targetName, 1, 0);
			m_target = (cGeneralStatic*) target;
			FUN_inline_SyncBody(target->m_unk0x54);
			cSplineObject* spline = m_spline;
			if (spline) {
				float len = spline->m_length;
				m_length = len;
			} else {
				m_length = 0;
			}

			if (m_unk0x9c & 8) {
				if (m_unk0xa4 > 0.0f) {
					float halfLength = m_length * 0.5f;
					if (halfLength < m_unk0xa4) {
						m_unk0xa4 = halfLength;
					}
				} else {
					float halfLength = m_length * -0.5f;
					if (halfLength > m_unk0xa4) {
						m_unk0xa4 = halfLength;
					}
				}
			}

			m_unk0x98 = m_unk0xb0 * m_length * 0.01f;
			if (!(m_unk0x9c & 0x10)) {
				return;
			}

			if (!m_target) {
				return;
			}

			if (!spline) {
				return;
			}

			Vector pos = m_target->m_desc->m_placement.m_pos;
			Vector out;
			spline->GetPoint(&out, 0, 0);
			Vector offset = pos;
			offset -= out;
			m_unk0xb4 = offset;
			return;
		}

		m_unk0x9c |= 0x80;
	}
}

// FUNCTION: LEGORACERS2 0x4d6e30
int cSplineLinker::UpdateObject(float p_time)
{
	if (m_unk0x9c & 0x80) {
		return 0;
	}

	FollowSpline(m_spline, m_target, p_time);
	return 1;
}

// A rotation from a vector part and w (inline constructor).
struct sQuatLinkVW : public Quaternion {
	sQuatLinkVW(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

// p_out = p_in * p_s (the scale stays on the FPU stack).
inline void FUN_inline_LinkScale(Vector& p_out, const Vector& p_in, float p_s)
{
	p_out.m_x = p_s * p_in.m_x;
	p_out.m_y = p_s * p_in.m_y;
	p_out.m_z = p_s * p_in.m_z;
}

// The velocity that takes the body to p_pos in p_time.
inline void FUN_inline_LinkAim(cUnk0x54* p_body, Vector& p_velocity, const Vector& p_pos, float p_time)
{
	Vector delta = p_pos;
	delta -= *p_body->GetPos();
	delta *= 1.0f / p_time;
	p_velocity = delta;
}

// Linear momentum from the velocity; the angular momentum is given.
inline void FUN_inline_LinkMomenta(cGeneralStatic* p_target, const Vector& p_angular)
{
	FUN_inline_LinkScale(AT(Vector, p_target, 0x10c), AT(Vector, p_target, 0x118), AT(float, p_target, 0x178));
	AT(Vector, p_target, 0x100) = p_angular;
}

// FUNCTION: LEGORACERS2 0x4d6e60
void cSplineLinker::FollowSpline(cSplineObject* p_spline, cGeneralStatic* p_target, float p_time)
{
	float distance = p_time * m_unk0x94 + m_unk0x98;
	if (distance >= m_length) {
		distance = distance - m_length;
	}
	else if (distance < 0.0f) {
		distance = distance + m_length;
	}

	Vector point;
	int segment;
	float fraction = p_spline->GetPointAtDistance(&point, distance, &segment);
	m_unk0x98 = distance;

	sQuatLinkVW rot(sVec3Init(0.0f, 0.0f, 0.0f), 1.0f);
	if (m_unk0x9c & 4) {
		Vector from;
		Vector to;
		Vector up;
		if (m_unk0x9c & 8) {
			// 'to' stays unset on this path, as in the original.
			p_spline->GetPointAtDistance(&from, distance, &segment);
		}
		else {
			p_spline->GetDirection(&from, segment, fraction);
			to = sVec3Init(0.0f, 0.0f, 0.0f);
		}

		p_spline->GetNormal(&up, segment, fraction);
		if (m_unk0x94 < 0.0f) {
			up *= -1.0f;
		}

		rot.CreateLineOfSightOri(from, to, up, 0);
	}

	sVec3Init pos(m_unk0xa8, m_unk0xac, 0.0f);
	Matrix matrix;
	matrix.FUN_004a4d30(&rot);
	pos.FUN_004a4e00(matrix);
	pos += point;
	if (m_unk0x9c & 0x10) {
		pos += m_unk0xb4;
	}

	cUnk0x54* body = (cUnk0x54*) ((char*) p_target + 0x58);
	if (body->VTable0x00(0)) {
		// The body is simulated: give it the velocity that reaches the point in this step.
		FUN_inline_LinkAim(body, AT(Vector, p_target, 0x118), pos, p_time);
		Vector& spin = AT(Vector, p_target, 0x124);
		spin = sVec3Init(0.0f, 0.0f, 0.0f);
		FUN_inline_LinkMomenta(p_target, sVec3Init(0.0f, 0.0f, 0.0f));
	}

	FUN_inline_LinkAim(body, AT(Vector, p_target, 0x118), pos, p_time);

	body->SetPos(&pos);
	if (m_unk0x9c & 4) {
		body->SetRot(&rot);
	}
}

// FUNCTION: LEGORACERS2 0x4d7260
void cSplineLinker::SetDistOffsetReal(float p_speed)
{
	m_unk0x94 = p_speed;
}

// FUNCTION: LEGORACERS2 0x4d7270
void cSplineLinker::StartMotion(cSplineObject* p_spline, cGeneralStatic* p_target, int p_flag, float p_speed)
{
	if (p_flag) {
		m_unk0x9c = 4;
	} else {
		m_unk0x9c = 0;
	}

	m_unk0x94 = p_speed;
	m_spline = p_spline;
	m_target = p_target;
	FUN_inline_SyncBody((cUnk0x54*) ((char*) p_target + 0x58));
	float len = m_spline->m_length;
	m_length = len;
	m_unk0x98 = 0;
}

// FUNCTION: LEGORACERS2 0x4d7300
void cSplineLinker::StopMotion()
{
	cGeneralStatic* target = m_target;
	if (target) {
		cUnk0x54* body = (cUnk0x54*) ((char*) target + 0x58);
		FUN_inline_SetBit0(body, 0);
	}

	m_unk0x9c |= 0x80;
}

// GLOBAL: LEGORACERS2 0x67bb20
cRegisterSplineLinker g_splineLinkerFactory = cRegisterSplineLinker("cSplineLinker");

// GLOBAL: LEGORACERS2 0x54acb8
cObjectFactory* g_unk0x54acb8 = &g_splineLinkerFactory;

// FUNCTION: LEGORACERS2 0x4d7390
int cRegisterSplineLinker::ConvertInitDataToNewFormat(void* p_aV, int* p_bV, int p_command, unsigned int p_dV)
{
	int p_a = (int) p_aV;
	int p_b = (int) p_bV;
	int p_d = (int) p_dV;
	sSplineLinkerDesc* desc = (sSplineLinkerDesc*) p_a;
	switch (p_command) {
	case 2:
		if ((unsigned int) p_d < 0x84) {
			return 0;
		}

		*(unsigned int*) p_b = 0x84;
		desc->m_unk0x74 = 0;
		desc->m_unk0x78 = 0;
		desc->m_unk0x7c = 0;
		return 1;
	}

	return 0;
}
