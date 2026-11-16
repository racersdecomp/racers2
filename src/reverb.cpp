#include "reverb.h"
#include "checkpoint.h"

// Static initialisers: 0x43cd60/0x43cd70 (2 pi, from maths.h), 0x43cd80/0x43cd90, 0x43cda0/0x43cdb0
// and 0x43cdd0/0x43cde0 (gamestatics.h), 0x43cea0/0x43ceb0 (cReverbArea factory), 0x43cf10/0x43cf20
// (cReverbGateway factory), 0x43dcf0/0x43dd00 (cReverbInit factory).

// GLOBAL: LEGORACERS2 0x54225c
int g_unk0x54225c = 1; // the default reverb effect

// FUNCTION: LEGORACERS2 0x43ce00
cReverbArea::cReverbArea(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_unk0x58(((sReverbAreaParams*) &p_desc->m_placement)->m_unk0x34),
	  m_unk0x5c(((sReverbAreaParams*) &p_desc->m_placement)->m_unk0x38),
	  m_effect(((sReverbAreaParams*) &p_desc->m_placement)->m_effect),
	  m_unk0x64(((sReverbAreaParams*) &p_desc->m_placement)->m_unk0x40), m_numGateways(0)
{
	cReverbManager* manager = g_unk0x5544bc;
	manager->m_areas[manager->m_numAreas] = this;
	manager->m_numAreas++;
}

// SYNTHETIC: LEGORACERS2 0x43ce60
// cReverbArea::`scalar deleting destructor'

// GLOBAL: LEGORACERS2 0x56cd58
cReverbAreaFactory g_reverbAreaFactory = cReverbAreaFactory("cReverbArea");
// GLOBAL: LEGORACERS2 0x542260
cObjectFactory* g_unk0x542260 = &g_reverbAreaFactory;

// FUNCTION: LEGORACERS2 0x43ced0
cObject* cReverbAreaFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cReverbArea(p_desc);
}

// GLOBAL: LEGORACERS2 0x56cd38
cReverbGatewayFactory g_reverbGatewayFactory = cReverbGatewayFactory("cReverbGateway");
// GLOBAL: LEGORACERS2 0x542264
cObjectFactory* g_unk0x542264 = &g_reverbGatewayFactory;

// FUNCTION: LEGORACERS2 0x43cf40
cObject* cReverbGatewayFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cReverbGateway(p_desc);
}

// The sVec3 subtraction of checkpoint.h (declared there; it sits in this unit). Was a stub: in the
// standalone exe the checkpoint distance was then |position| instead of |position - gate centre|.
// FUNCTION: LEGORACERS2 0x43d230
sVec3Sub& sVec3Sub::FUN_0043d230(const sVec3& p_other)
{
	m_x -= p_other.m_x;
	m_y -= p_other.m_y;
	m_z -= p_other.m_z;
	return *this;
}

// FUNCTION: LEGORACERS2 0x43d260
sBitSetInit::sBitSetInit(unsigned char p_group)
{
	unsigned int fill = 0;
	if (p_group == 0xfc) {
		fill = 0xffffffff;
	}

	for (int i = 0; i < 8; i++) {
		m_bits[i] = fill;
	}

	if (p_group != 0xfc) {
		FUN_004a3a60(p_group);
	}
}

// SYNTHETIC: LEGORACERS2 0x43d290
// cReverbGateway::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x43d2d0
int cReverbGateway::FUN_0043d2d0(const sVec3* p_start, const sVec3* p_dir, const sVec3* p_end, float* p_t)
{
	sVec3 q;
	sVec3 d;
	sVec3 e;
	sVec3 e1;

	if (m_unk0xa0 != 1) {
		d = *p_start;
		d -= m_pos;
		if (d.FUN_00431ef0(d) <= m_radiusSq) {
			e = m_pos;
			e -= *p_start;
			float t0 = e.FUN_inline_Dot(m_normal);
			*p_t = t0;

			e1 = m_pos;
			e1 -= *p_end;
			float t1 = e1.FUN_inline_Dot(m_normal);
			if (t1 != 0.0f) {
				int crossing = 1;
				if (t0 == 0.0f) {
					q = *p_start;
					*p_t = -t1;
				}
				else if ((t0 < 0.0f && t1 > 0.0f) || (t0 > 0.0f && t1 < 0.0f)) {
					float s = t0 / ((m_normal.m_z * p_dir->m_z) + (m_normal.m_y * p_dir->m_y) + (p_dir->m_x * m_normal.m_x));
					q = *p_start;
					q.m_x = s * p_dir->m_x + q.m_x;
					q.m_y = s * p_dir->m_y + q.m_y;
					q.m_z = s * p_dir->m_z + q.m_z;
				}
				else {
					crossing = 0;
				}

				if (crossing) {
					sVec3* prev = &m_corners[3];
					sVec3* cur = &m_corners[0];
					for (int i = 0; i < 4; prev = cur, i++, cur++) {
						sVec3 a = *prev;
						a -= q;
						sVec3 b = *cur;
						b -= q;
						sVec3 cross;
						cross.FUN_inline_Cross(a, b);
						if (cross.FUN_inline_Dot(m_normal) < 0.0f) {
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
int cReverbGateway::FUN_0043d5d0(const sVec3* p_pos)
{
	if (m_unk0xa0 == 2) {
		return 1;
	}

	sVec3 d = m_pos;
	d -= *p_pos;
	if (d.FUN_inline_Dot(m_normal) < 0.0f) {
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x43d660
int cReverbArea::FUN_0043d660(const sVec3* p_pos, int p_flag)
{
	if (m_unk0x64 != p_flag) {
		return 0;
	}

	if (m_numGateways == 0) {
		return 0;
	}

	for (int i = 0; i < m_numGateways; i++) {
		if (!m_gateways[i]->FUN_0043d5d0(p_pos)) {
			return 0;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x43d6c0
int cReverbArea::FUN_0043d6c0(const sVec3* p_start, const sVec3* p_dir, const sVec3* p_end, float* p_t)
{
	for (int i = 0; i < m_numGateways; i++) {
		if (m_gateways[i]->FUN_0043d2d0(p_start, p_dir, p_end, p_t)) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x43d720
cReverbManager::cReverbManager(sObjectDesc* p_desc) : cObject(0xd, p_desc, 0)
{
	FUN_0043d750();
}

// FUNCTION: LEGORACERS2 0x43d750
void cReverbManager::FUN_0043d750()
{
	m_numAreas = 0;
	m_unk0x7c = 0.0f;
	m_unk0x80 = 0.0f;
	m_defaultEffect = g_unk0x54225c;

	for (int i = 0; i < 2; i++) {
		m_current[i] = 0;
		m_listeners[i] = 0;
	}

	m_currentEffect = g_unk0x54225c;
	m_unk0xb4 = 1;
	m_unk0xb8 = 8;
}

// FUNCTION: LEGORACERS2 0x43d7b0
void cReverbManager::FUN_0043d7b0(int p_effect, float p_a, float p_b)
{
	m_defaultEffect = p_effect;
	m_unk0x7c = p_a;
	m_unk0x80 = p_b;

	int count = cObjectList::FUN_004a2dd0()->FUN_004ab1c0();
	for (int i = 0; i < count; i++) {
		m_listeners[i] = cObjectList::FUN_004a2dd0()->FUN_004ab220(i);
	}

	m_current[0] = 0;
	m_current[1] = 0;
	m_unk0xb8 = 8;
	m_unk0xb4 = 1;
}

// FUNCTION: LEGORACERS2 0x43d830
int cReverbManager::FUN_0043d830(cObject* p_listener)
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
int cReverbManager::FUN_0043d870(int p_index, sVec3 p_pos)
{
	p_pos -= m_lastPos[p_index];

	if (p_pos.FUN_inline_LengthSq() > 4.0f) {
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x43dad0
void cReverbManager::FUN_0043dad0(int p_index, cReverbArea* p_area)
{
	if (m_current[p_index] != p_area) {
		m_current[p_index] = p_area;

		if (p_index == 0 && g_unk0x53e3c0->m_unk0x00 != 1) {
			m_currentEffect = p_area->m_effect;
			FUN_004af2f0(1)->VTable0x28(m_current[0]->m_unk0x58, m_current[0]->m_unk0x5c);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43db30
void cReverbManager::FUN_0043db30(int p_index, int p_flag)
{
	if (p_flag != 0 || m_current[p_index] != 0) {
		m_current[p_index] = 0;

		if (p_flag != 0 || (p_index == 0 && g_unk0x53e3c0->m_unk0x00 != 1)) {
			m_currentEffect = m_defaultEffect;
			FUN_004af2f0(1)->VTable0x28(m_unk0x7c, m_unk0x80);
		}
	}
}

// FUNCTION: LEGORACERS2 0x43dba0
void cReverbManager::FUN_0043dba0()
{
	m_currentEffect = 1;
	FUN_004af2f0(1)->VTable0x28(0, 0);
}

// FUNCTION: LEGORACERS2 0x43dbc0
void cReverbManager::FUN_0043dbc0()
{
	cReverbArea* area = m_current[0];
	if (area != 0) {
		m_current[0] = 0;
		FUN_0043dad0(0, area);
	}
	else {
		FUN_0043db30(0, 1);
	}
}

// FUNCTION: LEGORACERS2 0x43dbf0
void cReverbManager::FUN_0043dbf0(int p_index, const sVec3* p_pos)
{
	cReverbArea* area = FUN_0043dc40(p_pos);
	if (area == 0) {
		FUN_0043db30(p_index, 0);
		return;
	}

	FUN_0043dad0(p_index, area);
}

// FUNCTION: LEGORACERS2 0x43dc30
void cReverbManager::FUN_0043dc30()
{
	m_unk0xb4 = 1;
}

// FUNCTION: LEGORACERS2 0x43dc40
cReverbArea* cReverbManager::FUN_0043dc40(const sVec3* p_pos)
{
	int flag;
	cUnk0x4c4140* unk = (cUnk0x4c4140*) g_unk0x53e3c0->m_unk0x48;
	if (unk) {
		sVec3 a;
		sVec3 b;
		unk->FUN_004c4200(p_pos, &a, &b);
		if (p_pos->m_y < a.m_y) {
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
		if (m_areas[i]->FUN_0043d660(p_pos, flag)) {
			found = m_areas[i];
			break;
		}
	}

	return found;
}

// FUNCTION: LEGORACERS2 0x43dcd0
int FUN_0043dcd0()
{
	if (g_unk0x5544bc != 0) {
		return g_unk0x5544bc->m_currentEffect;
	}

	return g_unk0x54225c;
}

// GLOBAL: LEGORACERS2 0x56cd98
cReverbInitFactory g_reverbInitFactory = cReverbInitFactory("cReverbInit");
// GLOBAL: LEGORACERS2 0x542268
cObjectFactory* g_unk0x542268 = &g_reverbInitFactory;

// FUNCTION: LEGORACERS2 0x43dd20
cObject* cReverbInitFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cReverbInit(p_desc);
}

// FUNCTION: LEGORACERS2 0x43dd60
void cReverbInit::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	sReverbInitParams* params = (sReverbInitParams*) m_desc;
	g_unk0x5544bc->FUN_0043d7b0(params->m_effect, params->m_unk0x50, params->m_unk0x54);
	g_unk0x5544bc->FUN_0043db30(0, 1);
}

// FUNCTION: LEGORACERS2 0x43dda0
void cReverbInit::FUN_004a2fe0()
{
	cObject::FUN_004a2fe0();
	if (g_unk0x5544bc) {
		g_unk0x5544bc->m_currentEffect = g_unk0x54225c;
	}

	FUN_004af2f0(1)->VTable0x28(0, 0);
}

// FUNCTION: LEGORACERS2 0x43d8d0
int cReverbManager::VTable0x18(float p_time)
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

	int count = cObjectList::FUN_004a2dd0()->FUN_004ab1c0();
	cReverbArea** current = m_current;
	sVec3* last = m_lastPos;
	for (int i = 0; i < count; i++, current++, last++) {
		cObject* listener = cObjectList::FUN_004a2dd0()->FUN_004ab220(i);
		const sVec3* src = ((sPosSource*) ((char*) listener + 0x58))->VTable0x14();
		sVec3 pos = *src;
		if (m_unk0xb4 == 0 && FUN_0043d870(i, *src) == 0) {
			sVec3 d = pos;
			d -= *last;
			int index = -1;
			float t = 0.0f;
			if (*current != 0) {
				if (!(*current)->FUN_0043d6c0(last, &d, &pos, &t)) {
					goto next;
				}

			found:
				if (t <= 0.0f) {
					FUN_0043db30(i, 0);
				}
				else if (index >= 0) {
					FUN_0043dad0(i, m_areas[index]);
				}
			}
			else {
				index = 0;
				if (index < m_numAreas) {
					cReverbArea** area = m_areas;
					do {
						if (area[0]->FUN_0043d6c0(last, &d, &pos, &t)) {
							goto found;
						}

						index++;
						area++;
					} while (index < m_numAreas);
				}
			}
		}
		else {
			FUN_0043dbf0(i, &pos);
		}

	next:
		*last = pos;
	}

	m_unk0xb4 = 0;
	return 1;
}
