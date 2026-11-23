// This unit's copies of maths.h's pi and 2 pi (maths.h's g_pi / DOUBLE_PI are made aliases of them, rule D3).
// The 2 pi copy is named here because the alignment of VTable0x18's g_unk0x67a048[i - 1] store (displacement
// 0x67a044) made its pairing ambiguous.
// GLOBAL: LEGORACERS2 0x536120
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi
// GLOBAL: LEGORACERS2 0x67a044
static const float c_twoPi = c_pi * 2.0f;
#define LR2_UNIT_TWOPI c_twoPi

#include "speedconv.h"
#include "checkpoint.h"
#include "generalmobile.h"

#include <math.h>
#include <stdio.h>

// Static initialisers: 0x4bb9d0/0x4bb9e0 (2 pi, from maths.h); 0x4bcc10/0x4bcc20 and
// 0x4bccb0/0x4bccc0 build the factories. 0x4bcd80 is the compiler-generated cUnk0x54 adjustor
// thunk for the deleting destructor (sub ecx, 0x58; jmp 0x4391c0).

// Defined further down, where the original has its initialiser 0x4bcc20: its name string follows the
// strings of the functions before it (D14).
extern cRegisterCheckPointSupervisor g_checkPointSupervisorFactory;

// GLOBAL: LEGORACERS2 0x54a3dc
cObjectFactory* g_unk0x54a3dc = &g_checkPointSupervisorFactory;

// Defined further down, where the original has its initialiser 0x4bccc0: its name string follows the
// strings of the functions before it (D14).
extern cRegisterCheckPoint g_checkPointFactory;

// GLOBAL: LEGORACERS2 0x54a3e0
cObjectFactory* g_unk0x54a3e0 = &g_checkPointFactory;

// Racer indices in race order (s_order[place - 1]), rebuilt by cCheckPointSupervisor::VTable0x18.
// GLOBAL: LEGORACERS2 0x67a048
int g_unk0x67a048[8];

// Nonzero: draw the links between checkpoints (VisualiseCPLinks). The name puts it after g_unk0x67a048 in .bss as in
// the original (D10 hash bucket 0x3b4 > 0x38b; the address-style name sorted it before the array, so the array's
// `[place * 4 - 4]` displacement was the flag's own address and the equivalence tester paired it with the flag).
// GLOBAL: LEGORACERS2 0x67a068
int g_drawGateLinks;

// FUNCTION: LEGORACERS2 0x4bb9f0
cCheckPoint::cCheckPoint(sCheckPointDesc* p_desc)
	: cGeneralStatic(9, p_desc), m_index(p_desc->m_index), m_progress(p_desc->m_progress), m_gate(p_desc->m_gate),
	  m_radius(p_desc->m_radius), m_model(0), m_activeModel(0)
{
	int i;
	for (i = 3; i >= 0; i--) {
		m_next[i] = p_desc->m_next[i];
	}

	for (i = 3; i >= 0; i--) {
		m_weight[i] = p_desc->m_weight[i];
	}

	unsigned char group = p_desc->m_flags >> 5;
	cLayerMask mask;
	unsigned int fill = 0;
	if (group == 0xfc) {
		fill = 0xffffffff;
	}

	for (i = 0; i < 8; i++) {
		mask.m_bits[i] = fill;
	}

	if (group != 0xfc) {
		mask.FlipLayer(group);
	}

	m_supervisor = (cCheckPointSupervisor*) FUN_004a37f0(&p_desc->m_parentName, 1, &mask);
	m_supervisor->FUN_004bc580(this);
}

// FUNCTION: LEGORACERS2 0x4bbb00
int cCheckPoint::VTable0x50()
{
	return sizeof(*this);
}

// Flags word update through its address (a may-alias store: the loads after it stay below it).
static inline void FUN_inline_Flags(unsigned int* p_flags, unsigned int p_clear, unsigned int p_set)
{
	*p_flags = *p_flags & p_clear | p_set;
}

// FUNCTION: LEGORACERS2 0x4bbb10
void cCheckPoint::InitialiseObject()
{
	cGeneralStatic::InitialiseObject();
	FUN_inline_Flags(&m_flags, 0xffe0bfff, 0xa000);
	cModel* model = m_unk0x48->m_unk0x08;
	// match-only: the two model stores go through a pointer so the m_unk0x60 load stays after them (Q6).
	cModel** models = &m_model;
	models[0] = model;
	models[1] = model;
	FUN_004b9850(cUnk0x54::m_unk0x08);
}

// FUNCTION: LEGORACERS2 0x4bbb50
void cCheckPoint::ShutDownObject()
{
	m_unk0x48->m_unk0x08 = m_model;
	((cGeneralMobile*) this)->cGeneralMobile::ShutDownObject(); // the original shares 0x4bcef0 with cGeneralMobile
}

// The engine's by-value vector helpers as this function uses them: a - b through a copy of a, and the cross
// product stored z, x, y.
struct sGateVec : public Vector {
	// (x + y) + z, the grouping of the original's expansions (0x431ef0 is the same sum out of line)
	float FUN_inline_Dot3(const Vector& p_other) const
	{
		return (m_x * p_other.m_x + m_y * p_other.m_y) + m_z * p_other.m_z;
	}
};

static inline sGateVec FUN_inline_GateSub(const Vector& p_a, const Vector& p_b)
{
	sGateVec r;
	*(Vector*) &r = p_a;
	r -= p_b;
	return r;
}

static inline sGateVec FUN_inline_GateCross(const Vector& p_a, const Vector& p_b)
{
	sGateVec r;
	r.m_z = p_a.m_x * p_b.m_y - p_a.m_y * p_b.m_x;
	r.m_x = p_a.m_y * p_b.m_z - p_a.m_z * p_b.m_y;
	r.m_y = p_a.m_z * p_b.m_x - p_a.m_x * p_b.m_z;
	return r;
}

// Squared distance of two points. The original calls the subtraction (0x43d230) and the dot product (0x431ef0)
// here, at the first use, and expands them later in the function (nested inline share).
// match-only: a body defined under inline_depth(0) is itself inlined but its own call sites are not (I4), which
// reproduces the call of 0x43d230; no natural nesting found that makes VC6 cut it here.
#pragma inline_depth(0)
static inline float FUN_inline_GateDistSq(const Vector& p_a, const Vector& p_b)
{
	Vector d = p_a;
	d -= p_b;
	return d.FUN_00431ef0(d);
}
#pragma inline_depth()

// Tells whether the racer crossed the gate since its last position: the point where the segment from the
// last position to the current one meets the gate's plane must lie inside the gate's polygon.
// FUNCTION: LEGORACERS2 0x4bbb70
int cCheckPoint::FUN_004bbb70(cCheckPointObjectInfo* p_racer, float p_time, float* p_distSq)
{
	cGeneralMobile* racer = p_racer->m_racer;
	float distSq = FUN_inline_GateDistSq(*FUN_inline_GetPos(*racer->cObject::m_unk0x54), m_gate.m_centre);
	*p_distSq = distSq;

	if (distSq > m_radius * m_radius) {
		return 0;
	}

	Vector p = p_racer->m_lastPos;
	const Vector& pos = *FUN_inline_GetPos(*racer->cObject::m_unk0x54);
	Vector cur = pos;
	float da = FUN_inline_GateSub(m_gate.m_centre, p).FUN_inline_Dot3(m_gate.m_normal);
	float db = FUN_inline_GateSub(m_gate.m_centre, cur).FUN_inline_Dot3(m_gate.m_normal);

	Vector hit;
	if (da == 0.0f) {
		if (db == 0.0f) {
			hit = p;
			hit += cur;
			hit *= 0.5f;
		}
		else {
			hit = p;
		}
	}
	else if (db == 0.0f) {
		hit = pos;
	}
	else {
		if ((da < 0.0f && db > 0.0f) || (da > 0.0f && db < 0.0f)) {
			sGateVec dir = FUN_inline_GateSub(pos, p);
			hit = p;
			float t = da / dir.FUN_inline_Dot3(m_gate.m_normal);
			hit.m_x = dir.m_x * t + hit.m_x;
			hit.m_y = dir.m_y * t + hit.m_y;
			hit.m_z = dir.m_z * t + hit.m_z;
		}
		else {
			return 0;
		}
	}

	int count = m_gate.m_count;
	Vector* vert = m_gate.m_verts;
	Vector* prev = &vert[count - 1];
	for (int i = 0; i < count; i++, vert++) {
		Vector u = FUN_inline_GateSub(*prev, hit);
		Vector v = FUN_inline_GateSub(*vert, hit);
		if (FUN_inline_GateCross(u, v).FUN_inline_Dot3(m_gate.m_normal) < 0.0f) {
			return 0;
		}

		prev = vert;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4bbf60
cCheckPointSupervisor::cCheckPointSupervisor(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_lapTimer(0), m_reset(1), m_laps(1), m_loop(0),
	  m_count(*(int*) &p_desc->m_placement.m_pos.m_y), m_start(*(int*) &p_desc->m_placement.m_pos.m_x),
	  m_racerCount(0), m_humanCount(0), m_finished(0), m_unk0x364(0)
{
	for (int i = 0; i < 50; i++) {
		m_checkPoints[i] = 0;
	}
}

// SYNTHETIC: LEGORACERS2 0x4bc000
// cCheckPointSupervisor::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4bbff0
int cCheckPointSupervisor::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x4bc020
cCheckPointSupervisor::~cCheckPointSupervisor()
{
}

// FUNCTION: LEGORACERS2 0x4bc050
void cCheckPointSupervisor::InitialiseObject()
{
	if (!(m_flags & 0x800000) && !GetApp()->VTable0x14()) {
		sObjectDescHeader desc(0, String24("Lap Timer Manager"), String24(g_unk0x553888));
		m_lapTimer = new cLapTimerManager((sObjectDesc*) &desc);
		m_lapTimer->m_flags |= 0x400000;
	}

	cObject::InitialiseObject();

	if (!GetApp()->VTable0x14()) {
		m_lapTimer->InitialiseObject();
	}
}

// FUNCTION: LEGORACERS2 0x4bc110
void cCheckPointSupervisor::ShutDownObject()
{
	if (!GetApp()->VTable0x14()) {
		m_lapTimer->ShutDownObject();
	}

	cObject::ShutDownObject();

	if (!GetApp()->VTable0x14()) {
		delete m_lapTimer;
	}
}

// FUNCTION: LEGORACERS2 0x4bc160
void cCheckPointSupervisor::ResetCheckPointSystem()
{
	for (int i = 0; i < m_racerCount; i++) {
		m_racers[i].FUN_004bcb10();
	}

	m_finished = 0;
	m_reset = 1;
}

// Laps plus the fraction of the current lap (file-local).
static inline float FUN_inline_Total(cCheckPointObjectInfo* p_racer)
{
	return (float) p_racer->m_lap + p_racer->m_progress;
}

// FUNCTION: LEGORACERS2 0x4bc1c0
int cCheckPointSupervisor::VTable0x18(float p_time)
{
	if (!m_count) {
		return 0;
	}

	if (g_drawGateLinks) {
		VisualiseCPLinks();
	}

	if (!m_reset) {
		m_finished = 0;
		int last = 0;
		cCheckPointObjectInfo* racer = m_racers;
		int i;

		for (i = 0; i < m_racerCount; i++, racer++) {
			racer->m_flags = 0;

			if (racer->m_lap > racer->m_laps) {
				m_finished++;
				if (racer->m_place >= last) {
					last = racer->m_place;
				}
			}
			else {
				int place = racer->m_place;
				if (!place) {
					place = i + 1;
				}

				g_unk0x67a048[place - 1] = i;

				int from = racer->CurrentCPIndex;
				int* next;
				int nextCount;
				if (!from) {
					next = &m_start;
					nextCount = 1;
				}
				else {
					nextCount = 4;
					next = m_checkPoints[from - 1]->m_next;
				}

				int best = 0;
				int crossed = 0;
				float bestDist = 1e12f;

				for (int j = 0; j < nextCount; j++, next++) {
					if (*next) {
						float dist;
						if (m_checkPoints[*next - 1]->FUN_004bbb70(racer, p_time, &dist)) {
							racer->CurrentCPIndex = *next;
							crossed = 1;
							racer->m_flags |= 1;
							best = *next;
							bestDist = 0.0f;
							break;
						}

						if (dist >= 1e12f) {
							dist = 1e12f;
						}

						if (dist < bestDist) {
							best = *next;
							bestDist = dist;
						}
					}
				}

				racer->NearestCPIndex = best;
				racer->m_distance = (float) sqrt(bestDist);
				Vector& dir = racer->m_direction;
				dir = m_checkPoints[best - 1]->m_gate.m_centre;
				Vector* pos = racer->m_racer->GetPos();
				dir.m_x -= pos->m_x;
				dir.m_y -= pos->m_y;
				dir.m_z -= pos->m_z;
				cCheckPointObjectInfo* state = racer;
				state->NearestCPDirNormalised = 0;
				state->m_progress = FUN_004bc7a0(from, best, state->m_distance, crossed);

				if (crossed && best == m_start) {
					racer->IncrementLap(m_laps, m_loop);
				}
			}
		}

		if (m_humanCount > 0) {
			for (i = last; i <= m_humanCount - 1; i++) {
				if (i == m_humanCount - 1) {
					m_racers[g_unk0x67a048[i]].m_place = m_humanCount;
					break;
				}

				int b = g_unk0x67a048[i + 1];
				int a = g_unk0x67a048[i];
				if (FUN_inline_Total(&m_racers[b]) > FUN_inline_Total(&m_racers[a])) {
					g_unk0x67a048[i] = b;
					g_unk0x67a048[i + 1] = a;
				}

				m_racers[g_unk0x67a048[i]].m_place = i + 1;
			}
		}

		if (m_humanCount) {
			for (i = 1; i <= m_count; i++) {
				cCheckPoint* cp = m_checkPoints[i - 1];
				cp->m_unk0x48->m_unk0x08 = cp->m_model;
			}

			if (m_racers[0].m_lap <= m_laps) {
				int* next;
				int nextCount;
				if (!m_racers[0].CurrentCPIndex) {
					next = &m_start;
					nextCount = 1;
				}
				else {
					nextCount = 4;
					next = m_checkPoints[m_racers[0].CurrentCPIndex - 1]->m_next;
				}

				for (int j = nextCount; j > 0; j--, next++) {
					if (*next) {
						cCheckPoint* cp = m_checkPoints[*next - 1];
						cp->m_unk0x48->m_unk0x08 = cp->m_activeModel;
					}
				}
			}
		}
	}

	for (int k = 0; k < m_racerCount; k++) {
		if (m_racers[k].m_racer) {
			m_racers[k].m_lastPos = *m_racers[k].m_racer->GetPos();
		}
	}

	m_reset = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4bc580
void cCheckPointSupervisor::FUN_004bc580(cCheckPoint* p_checkPoint)
{
	m_checkPoints[p_checkPoint->m_index - 1] = p_checkPoint;
}

// FUNCTION: LEGORACERS2 0x4bc5a0
cCheckPointObjectInfo* cCheckPointSupervisor::RegisterObject(cGeneralMobile* p_racer, int p_human)
{
	int found = 1;
	cCheckPointObjectInfo* racer = FUN_inline_Find(p_racer);
	if (!racer) {
		racer = &m_racers[m_racerCount];
		found = 0;
	}

	racer->m_racer = p_racer;
	if (p_racer) {
		racer->FUN_inline_UpdatePos();
	}

	racer->CurrentCPIndex = 0;
	racer->m_lap = 0;
	racer->m_laps = m_laps;
	racer->m_progress = 0;

	if (!found) {
		racer->m_place = 0;

		int laps = m_laps;
		int a = laps / 2 + 1;
		if (a >= 5) {
			a = 5;
		}

		if (laps >= 9) {
			laps = 9;
		}

		racer->m_timer = m_lapTimer->GetLapTimer(laps, a);
		m_racerCount++;

		if (p_human) {
			m_humanCount++;
		}
	}

	return racer;
}

// FUNCTION: LEGORACERS2 0x4bc690
void cCheckPointSupervisor::FUN_004bc690(cGeneralMobile* p_old, cGeneralMobile* p_new)
{
	cCheckPointObjectInfo* racer = FUN_inline_Find(p_old);
	if (racer) {
		racer->m_racer = p_new;
		if (p_new) {
			racer->FUN_inline_UpdatePos();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4bc700
void cCheckPointSupervisor::FUN_004bc700()
{
	for (int i = 0; i < m_racerCount; i++) {
		cLapTimer* timer = m_racers[i].m_timer;
		if (timer) {
			timer->FUN_inline_Reset();
			if (!timer->m_paused) {
				timer->m_paused = 1;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4bc760
void cCheckPointSupervisor::FUN_004bc760()
{
	for (int i = 0; i < m_racerCount; i++) {
		cLapTimer* timer = m_racers[i].m_timer;
		if (timer && timer->m_paused) {
			timer->m_paused = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4bc7a0
float cCheckPointSupervisor::FUN_004bc7a0(int p_from, int p_to, float p_dist, int p_crossed)
{
	float progress;

	if (!p_from) {
		progress = 1.0f - p_dist * 0.0001f;
		if (progress < 0.0f) {
			return 0.0f;
		}
	}
	else {
		progress = m_checkPoints[p_to - 1]->m_progress;
		if (!p_crossed) {
			if (p_to == m_start) {
				progress = 1.0f;
			}

			cCheckPoint* from = m_checkPoints[p_from - 1];
			float base = from->m_progress;
			int i;
			for (i = 0; i < 4; i++) {
				if (from->m_next[i] == p_to) {
					break;
				}
			}

			float weight = from->m_weight[i];
			float t = 1.0f - p_dist * weight;
			if (t < 0.0f) {
				t = 0.0f;
			}

			progress = (progress - base) * t + base;
		}
	}

	return progress;
}

// FUNCTION: LEGORACERS2 0x4bc860
void cCheckPointSupervisor::VisualiseCPLinks()
{
	if (m_count && GetApp()->VTable0x14()) {
		{
			sColour colour;
			colour.m_b = 0;
			colour.m_r = 0xff;
			colour.m_g = 0xff;
			colour.m_a = 0xff;
			vizSetColour(&colour);
		}

		for (int i = 1; i <= m_count; i++) {
			cCheckPoint* cp = m_checkPoints[i - 1];
			Vector from = *((cUnk0x54Pos&) *cp->cObject::m_unk0x54).VTable0x14(); // match-only: call at the use, not FUN_inline_GetPos (block-copy chain, Q24)
			from += sVec3C(0.0f, 3.0f, 0.0f);

			int* next = cp->m_next;
			for (int j = 4; j != 0; j--, next++) {
				if (*next && *next <= m_count) {
					Vector to = *((cUnk0x54Pos&) *m_checkPoints[*next - 1]->cObject::m_unk0x54).VTable0x14(); // match-only: as above
					to += sVec3C(0.0f, 3.0f, 0.0f);

					Vector a = from;
					a -= to;
					float distSq = a.m_x * a.m_x + (a.m_y * a.m_y + a.m_z * a.m_z);

					if (distSq >= 0.01f) {
						to.m_x -= from.m_x;
						to.m_y -= from.m_y;
						to.m_z -= from.m_z;
						to.FUN_004a4c80();
						vizAddCylinder(&from, &to, 0.2f, (float) sqrt(distSq));
					}
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4bca20
cCheckPointObjectInfo::cCheckPointObjectInfo(cGeneralMobile* p_racer, int p_checkPoint)
	: m_racer(p_racer), CurrentCPIndex(p_checkPoint), NearestCPIndex(0), m_distance(0), m_direction(0, 0, 0), NearestCPDirNormalised(0), m_lap(0),
	  m_progress(0), m_flags(0), m_place(0), m_timer(0)
{
	if (p_racer && m_racer) {
		FUN_inline_UpdatePos();
	}
}

// FUNCTION: LEGORACERS2 0x4bca80
Vector* cCheckPointObjectInfo::FUN_004bca80()
{
	if (!NearestCPDirNormalised) {
		if (m_distance > 0.001f) {
			float inv = 1.0f / m_distance;
			m_direction *= inv;
			NearestCPDirNormalised = 1;
		}
		else {
			Vector up;
			up.m_x = 0;
			up.m_y = 0;
			up.m_z = 1.0f;
			NearestCPDirNormalised = 1;
			(Vector&) m_direction = up;
		}
	}

	return &m_direction;
}

// FUNCTION: LEGORACERS2 0x4bcb10
void cCheckPointObjectInfo::FUN_004bcb10()
{
	if (m_racer) {
		FUN_inline_UpdatePos();
	}

	Vector zero;
	zero.m_x = 0;
	zero.m_y = 0;
	zero.m_z = 0;
	CurrentCPIndex = 0;
	(Vector&) m_direction = zero;
	m_distance = 0;
	m_lap = 0;
	m_progress = 0;
	m_place = 0;

	if (m_timer) {
		m_timer->FUN_inline_Reset();
	}
}

// FUNCTION: LEGORACERS2 0x4bcba0
void cCheckPointObjectInfo::IncrementLap(int p_laps, int p_loop)
{
	if (m_lap > 0) {
		m_flags |= 4;
		if (m_timer->FUN_004c1930()) {
			m_flags |= 8;
		}
	}
	else {
		m_flags |= 2;
	}

	if (++m_lap > p_laps) {
		if (p_loop) {
			m_lap = 1;
			return;
		}

		if (!m_timer->m_paused) {
			m_timer->m_paused = 1;
		}
	}
}

// GLOBAL: LEGORACERS2 0x67a028
cRegisterCheckPointSupervisor g_checkPointSupervisorFactory = cRegisterCheckPointSupervisor("cCheckPointSupervisor");

// FUNCTION: LEGORACERS2 0x4bcc40
cObject* cRegisterCheckPointSupervisor::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cCheckPointSupervisor(p_desc);
}

// FUNCTION: LEGORACERS2 0x4bcc70
int cRegisterCheckPointSupervisor::VTable0x0c(void* p_buffer, int* p_size, int p_c, unsigned int p_bufferSize)
{
	if (p_c < 2) {
		sObjectDesc* desc = (sObjectDesc*) p_buffer;
		sprintf(desc->m_name.m_name, "CP Supervisor %i", (desc->m_flags >> 5) & 0xff);
		return 1;
	}

	return 0;
}

// GLOBAL: LEGORACERS2 0x67a008
cRegisterCheckPoint g_checkPointFactory = cRegisterCheckPoint("cCheckPoint");

// FUNCTION: LEGORACERS2 0x4bcce0
cObject* cRegisterCheckPoint::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cCheckPoint((sCheckPointDesc*) p_desc);
}

// FUNCTION: LEGORACERS2 0x4bcd10
int cRegisterCheckPoint::VTable0x0c(void* p_buffer, int* p_size, int p_c, unsigned int p_bufferSize)
{
	if (p_c || *p_size != 0x3c || p_bufferSize < 0xfc) {
		return 0;
	}

	String24* names = (String24*) ((char*) p_buffer + 0x3c);
	for (int i = 0; i < 8; i++) {
		names[i] = String24();
	}

	*p_size = 0xfc;
	return 1;
}
