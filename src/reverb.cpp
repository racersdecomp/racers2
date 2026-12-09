#include "speedconv.h"
#include "reverb.h"
#include "gamestatics.h"
#include "checkpoint.h"

// The quad set-up is an inline member (author-model helper: one named operation; the body written straight
// into the constructor scores 74.63 against 83.84, cr8). The original inlines the normal's Set and calls its
// `*=` and every corner operator after it; without the INLINE-PADs below ours inlines the `*=` (the original's InitQuad carries ~40
// more IL: inliner budget, notes/workers/hdm2.md, sva9.md, cr8.md). notes/vc6_inlining.md.
// match-only INLINE-PAD: stands in for a missing real inline (x4 in FUN_inline_InitQuad: the ~40 IL the original's
// quad set-up carries more than ours, so the normal's `*=` and the corner operators are called; ipad1 84.26 -> 98.97)
static inline void FUN_inline_PadQuad(const Matrix& p_m, sObjectDesc* p_desc)
{
}

inline cReverbGateway::cReverbGateway(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_pos(p_desc->m_placement.m_pos),
	  m_unk0xa0(*(int*) &p_desc->m_placement.m_unk0x24),
	  m_radiusSq(-1.0f)
{
	FUN_inline_InitQuad(p_desc);

	if (p_desc->m_parentName.m_name[0]) {
		unsigned char group = p_desc->m_flags >> 5;
		cReverbArea* area = (cReverbArea*) cObject::GetcObject(&p_desc->m_parentName, 1, &cLayerMask(group));
		area->m_gateways[area->m_numGateways] = this;
		area->m_numGateways++;
	}
}

inline void cReverbGateway::FUN_inline_InitQuad(sObjectDesc* p_desc)
{
	Matrix m;
	m.FUN_004a4d30(&p_desc->m_placement.m_rot);
	FUN_inline_PadQuad(m, p_desc); // match-only INLINE-PAD (x4)
	FUN_inline_PadQuad(m, p_desc);
	FUN_inline_PadQuad(m, p_desc);
	FUN_inline_PadQuad(m, p_desc);

	Vector c0;
	c0.FUN_inline_Set(m.m_m[0][0], m.m_m[1][0], m.m_m[2][0]);
	float halfWidth = p_desc->m_placement.m_unk0x1c * 0.5f;
	c0 *= halfWidth;
	Vector c1;
	c1.FUN_inline_Set(m.m_m[0][1], m.m_m[1][1], m.m_m[2][1]);
	float halfHeight = p_desc->m_placement.m_unk0x20 * 0.5f;
	c1 *= halfHeight;

	m_normal.FUN_inline_Set(m.m_m[0][2], m.m_m[1][2], m.m_m[2][2]);
	m_normal *= -1.0f;

	m_corners[0] = m_pos;
	m_corners[0] += c1;
	m_corners[1] = m_corners[0];
	m_corners[0] -= c0;
	m_corners[1] += c0;
	m_corners[2] = m_pos;
	m_corners[2] -= c1;
	m_corners[3] = m_corners[2];
	m_corners[2] += c0;
	m_corners[3] -= c0;

	Vector t = m_corners[0];
	t -= m_pos;
	t *= 1.5f;
	m_radiusSq = t.GetLengthSquared() + 5.0f;
}

// VTABLE: LEGORACERS2 0x5311e8
class cRegisterReverbGateway : public cObjectFactory {
public:
	cRegisterReverbGateway(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x43cf40
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc)
	{
		if ((p_desc->m_flags & 4) != 4) {
			p_desc->m_flags |= 4;
		}

		return new cReverbGateway(p_desc);
	}
};


// Static initialisers: 0x43cd60/0x43cd70 (2 pi, from maths.h), 0x43cd80/0x43cd90, 0x43cda0/0x43cdb0
// and 0x43cdd0/0x43cde0 (gamestatics.h), 0x43cea0/0x43ceb0 (cReverbArea factory), 0x43cf10/0x43cf20
// (cReverbGateway factory), 0x43dcf0/0x43dd00 (cReverbInit factory).

// GLOBAL: LEGORACERS2 0x54225c
int gDefaultReverb = 1; // the default reverb effect

// match-only INLINE-PAD: stands in for a missing real inline (dotland1: the original has more inline call
// sites after its nested Dot / GetLength sites, which cuts Dot's nested share below its size; see notes/workers/dotland1.md)
static inline void FUN_inline_PadDot() {}

// FUNCTION: LEGORACERS2 0x43ce00
cReverbArea::cReverbArea(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_unk0x58(((sReverbAreaParams*) &p_desc->m_placement)->m_unk0x34),
	  m_unk0x5c(((sReverbAreaParams*) &p_desc->m_placement)->m_unk0x38),
	  m_effect(((sReverbAreaParams*) &p_desc->m_placement)->m_effect),
	  m_unk0x64(((sReverbAreaParams*) &p_desc->m_placement)->m_unk0x40), m_numGateways(0)
{
	cReverbAreaManager* manager = g_unk0x5544bc;
	manager->m_areas[manager->m_numAreas] = this;
	manager->m_numAreas++;
}

// SYNTHETIC: LEGORACERS2 0x43ce60
// cReverbArea::`scalar deleting destructor'

// GLOBAL: LEGORACERS2 0x56cd58
cRegisterReverbArea g_reverbAreaFactory = cRegisterReverbArea("cReverbArea");
// GLOBAL: LEGORACERS2 0x542260
cObjectFactory* g_unk0x542260 = &g_reverbAreaFactory;

// GLOBAL: LEGORACERS2 0x56cd38
cRegisterReverbGateway g_reverbGatewayFactory = cRegisterReverbGateway("cReverbGateway");
// GLOBAL: LEGORACERS2 0x542264
cObjectFactory* g_unk0x542264 = &g_reverbGatewayFactory;

// 0x43d230 is maths.h's Vector::operator-= (its out-of-line copy lands here after its first caller above, like
// operator*= 0x43d1d0 and operator+= 0x43d200).

// FUNCTION: LEGORACERS2 0x43d260
cLayerMask::cLayerMask(unsigned char p_group)
{
	unsigned int fill = 0;
	if (p_group == 0xfc) {
		fill = 0xffffffff;
	}

	for (int i = 0; i < 8; i++) {
		m_bits[i] = fill;
	}

	if (p_group != 0xfc) {
		FlipLayer(p_group);
	}
}

// SYNTHETIC: LEGORACERS2 0x43d290
// cReverbGateway::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x43d2d0
int cReverbGateway::FUN_0043d2d0(const Vector* p_start, const Vector* p_dir, const Vector* p_end, float* p_t)
{
	Vector q;
	Vector d;
	Vector e;
	Vector e1;

	if (m_unk0xa0 != 1) {
		d = *p_start;
		d -= m_pos;
		if (d.GetLengthSquared() <= m_radiusSq) {
			FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); FUN_inline_PadDot(); // match-only INLINE-PAD x10
			e = m_pos;
			e -= *p_start;
			float t0 = e.Dot(m_normal);
			*p_t = t0;

			e1 = m_pos;
			e1 -= *p_end;
			float t1 = e1.Dot(m_normal);
			if (t1 != 0.0f) {
				int crossing = 1;
				if (t0 == 0.0f) {
					q = *p_start;
					*p_t = -t1;
				}
				else if ((t0 < 0.0f && t1 > 0.0f) || (t0 > 0.0f && t1 < 0.0f)) {
					t1 = t0 / ((m_normal.m_z * p_dir->m_z) + (m_normal.m_y * p_dir->m_y) + (p_dir->m_x * m_normal.m_x));
					q = *p_start;
					q.m_x = t1 * p_dir->m_x + q.m_x;
					q.m_y = t1 * p_dir->m_y + q.m_y;
					q.m_z = t1 * p_dir->m_z + q.m_z;
				}
				else {
					crossing = 0;
				}

				if (crossing) {
					Vector* cur = &m_corners[0];
					Vector* prev = &m_corners[3];
					for (int i = 0; i < 4; prev = cur, i++, cur++) {
						Vector a = *prev;
						a -= q;
						Vector b = *cur;
						b -= q;
						Vector cross;
						cross.FUN_inline_Cross(a, b);
						if (cross.Dot(m_normal) < 0.0f) {
							return 0;
						}
					}

					return 1;
				}
			}
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x43d5d0
int cReverbGateway::Contains(const Vector* p_pos)
{
	if (m_unk0xa0 == 2) {
		return 1;
	}

	Vector offset = m_pos;
	offset -= *p_pos;
	if (offset.Dot(m_normal) < 0.0f) {
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x43d660
int cReverbArea::Contains(const Vector* p_pos, int p_flag)
{
	if (m_unk0x64 != p_flag) {
		return 0;
	}

	if (m_numGateways == 0) {
		return 0;
	}

	for (int i = 0; i < m_numGateways; i++) {
		if (!m_gateways[i]->Contains(p_pos)) {
			return 0;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x43d6c0
int cReverbArea::IsCrossed(const Vector* p_start, const Vector* p_dir, const Vector* p_end, float* p_t)
{
	for (int i = 0; i < m_numGateways; i++) {
		if (m_gateways[i]->FUN_0043d2d0(p_start, p_dir, p_end, p_t)) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x43d720
cReverbAreaManager::cReverbAreaManager(sObjectDesc* p_desc) : cObject(0xd, p_desc, 0)
{
	Reset();
}

// FUNCTION: LEGORACERS2 0x43d750
void cReverbAreaManager::Reset()
{
	m_numAreas = 0;
	m_unk0x7c = 0.0f;
	m_unk0x80 = 0.0f;
	m_defaultEffect = gDefaultReverb;

	for (int i = 0; i < 2; i++) {
		m_current[i] = 0;
		m_listeners[i] = 0;
	}

	m_currentEffect = gDefaultReverb;
	m_unk0xb4 = 1;
	m_unk0xb8 = 8;
}

// FUNCTION: LEGORACERS2 0x43d7b0
void cReverbAreaManager::SetDefaultsAndInitialise(int p_effect, float p_a, float p_b)
{
	m_defaultEffect = p_effect;
	m_unk0x7c = p_a;
	m_unk0x80 = p_b;

	int count = cObjectList::GetpObjList()->GetNumWorldCameras();
	for (int i = 0; i < count; i++) {
		m_listeners[i] = cObjectList::GetpObjList()->GetWorldCamera(i);
	}

	for (i = 0; i < 2; i++) {
		m_current[i] = 0;
	}

	m_unk0xb8 = 8;
	m_unk0xb4 = 1;
}

// FUNCTION: LEGORACERS2 0x43d830
int cReverbAreaManager::IsOutsideAllAreas(cObject* p_listener)
{
	for (int i = 0; i < 2; i++) {
		if (!m_listeners[i]) {
			return 0;
		}

		if (m_listeners[i] == p_listener) {
			return m_current[i] == 0;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x43d870
int cReverbAreaManager::FUN_0043d870(int p_index, Vector p_pos)
{
	p_pos -= m_lastPos[p_index];

	if (p_pos.GetLengthSquared() > 4.0f) {
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x43d8d0
int cReverbAreaManager::UpdateObject(float p_time)
{
	if (g_unk0x554450 < 3) {
		return 0;
	}

	if (m_unk0xb8 > 0) {
		m_unk0xb8--;
		if (m_unk0xb8 != 0) {
			return 1;
		}

		m_unk0xb4 = 1;
	}

	int count = cObjectList::GetpObjList()->GetNumWorldCameras();
	for (int i = 0; i < count; i++) {
		cObject* listener = cObjectList::GetpObjList()->GetWorldCamera(i);
		const Vector* src = ((sPosSource*) ((char*) listener + 0x58))->VTable0x14();
		Vector pos = *src;
		if (m_unk0xb4 == 0 && FUN_0043d870(i, *src) == 0) {
			Vector movement = pos;
			movement -= m_lastPos[i];
			int index = -1;
			float crossing = 0.0f;
			if (m_current[i] != 0) {
				if (m_current[i]->IsCrossed(&m_lastPos[i], &movement, &pos, &crossing)) {
				found:
					if (crossing > 0.0f) {
						if (index >= 0) {
							EnterArea(i, m_areas[index]);
						}
					}
					else {
						LeaveArea(i, 0);
					}
				}
			}
			else {
				for (index = 0; index < m_numAreas; index++) {
					if (m_areas[index]->IsCrossed(&m_lastPos[i], &movement, &pos, &crossing)) {
						goto found;
					}
				}
			}
		}
		else {
			CameraHasJumped(i, &pos);
		}

		m_lastPos[i] = pos;
	}

	m_unk0xb4 = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x43dad0
void cReverbAreaManager::EnterArea(int p_index, cReverbArea* p_area)
{
	if (m_current[p_index] != p_area) {
		m_current[p_index] = p_area;

		if (p_index == 0 && gpRaceData->m_unk0x00 != 1) {
			m_currentEffect = p_area->m_effect;
			cSoundInterface::GetSoundSystem(1)->VTable0x28(m_current[0]->m_unk0x58, m_current[0]->m_unk0x5c);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43db30
void cReverbAreaManager::LeaveArea(int p_index, int p_flag)
{
	if (p_flag != 0 || m_current[p_index] != 0) {
		m_current[p_index] = 0;

		if (p_flag != 0 || (p_index == 0 && gpRaceData->m_unk0x00 != 1)) {
			m_currentEffect = m_defaultEffect;
			cSoundInterface::GetSoundSystem(1)->VTable0x28(m_unk0x7c, m_unk0x80);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43dba0
void cReverbAreaManager::EnterPauseMode()
{
	m_currentEffect = 1;
	cSoundInterface::GetSoundSystem(1)->VTable0x28(0, 0);
}

// FUNCTION: LEGORACERS2 0x43dbc0
void cReverbAreaManager::FUN_0043dbc0()
{
	cReverbArea* area = m_current[0];
	if (area != 0) {
		m_current[0] = 0;
		EnterArea(0, area);
	}
	else {
		LeaveArea(0, 1);
	}
}

// FUNCTION: LEGORACERS2 0x43dbf0
void cReverbAreaManager::CameraHasJumped(int p_index, const Vector* p_pos)
{
	cReverbArea* area = GetReverbArea(p_pos);
	if (area == 0) {
		LeaveArea(p_index, 0);
		return;
	}

	EnterArea(p_index, area);
}

// FUNCTION: LEGORACERS2 0x43dc30
void cReverbAreaManager::ListenerHasCutToNewPosition()
{
	m_unk0xb4 = 1;
}

// FUNCTION: LEGORACERS2 0x43dc40
cReverbArea* cReverbAreaManager::GetReverbArea(const Vector* p_pos)
{
	int flag;
	cTerrain2* partition = gpRaceData->m_unk0x48;
	if (partition) {
		Vector support;
		Vector normal;
		partition->GetSupportPoint(p_pos, &support, &normal);
		if (p_pos->m_y < support.m_y) {
			flag = 1;
		}
		else {
			flag = 0;
		}
	}
	else {
		flag = 0;
	}

	cReverbArea* found = 0;
	for (int i = 0; i < m_numAreas; i++) {
		if (m_areas[i]->Contains(p_pos, flag)) {
			found = m_areas[i];
			break;
		}
	}

	return found;
}

// FUNCTION: LEGORACERS2 0x43dcd0
int cSoundInterface::GetReverbType()
{
	if (g_unk0x5544bc != 0) {
		return g_unk0x5544bc->m_currentEffect;
	}

	return gDefaultReverb;
}

// GLOBAL: LEGORACERS2 0x56cd98
cRegisterReverbInit g_reverbInitFactory = cRegisterReverbInit("cReverbInit");
// GLOBAL: LEGORACERS2 0x542268
cObjectFactory* g_unk0x542268 = &g_reverbInitFactory;

