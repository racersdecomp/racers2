#include "gameprogress.h"

#include "maths.h"
#include "hudwidget.h"
#include "startlights.h"
#include "foyerhotspot.h"
#include "hud.h"
#include "voiceplayer.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "goldenbrick.h"
inline void cSaveTracked::FUN_0043c190() { ((cGoldenBrick*) this)->FUN_0043c190(); }

// 0x4108b0 (jmp thunk) / 0x4108c0: dynamic initialiser of this unit's copy of g_twoPi, from
// maths.h. Not annotated. The other jmp thunk + initialiser pairs below (0x4108d0/0x4108e0,
// 0x410900/0x410910, 0x410930/0x410940, 0x410950/0x410960, 0x410980/0x410990 and the one at
// 0x4109c0) are the compiler generated initialisers of the globals of this unit, in order.

// GLOBAL: LEGORACERS2 0x52f9c4
const float c_progressA = 0.8f;
// GLOBAL: LEGORACERS2 0x52f9c8
const float c_progressB = 0.25f;
// GLOBAL: LEGORACERS2 0x52f9cc
const float c_progressC = 0.25f;
// GLOBAL: LEGORACERS2 0x53eb04
const float c_progressHalf = 0.5f;

// GLOBAL: LEGORACERS2 0x55e540
const float g_progressUnk0x55e540 = c_progressA * 3.0f - c_progressA;
// GLOBAL: LEGORACERS2 0x55e538
const float g_progressUnk0x55e538 = 1.0f / c_progressB;
// GLOBAL: LEGORACERS2 0x55e550
sName24 g_progressNoName = sName24("noname");
// GLOBAL: LEGORACERS2 0x55e53c
const float g_progressUnk0x55e53c = 1.0f / c_progressHalf;
// GLOBAL: LEGORACERS2 0x55e544
const float g_progressUnk0x55e544 = 1.0f / c_progressC;

// Names of the career scripts / cutscenes, indexed by the mode id.
// GLOBAL: LEGORACERS2 0x55e568
sName24 g_progressScriptNames[7] = {
	"intro", "intro2", "intro3", "workmanchallenge", "postmanchallenge", "firemanchallenge", "policemanchallenge"
};

// Medal / unlock requirements per career stage: unlock set A count, total count, medal count.
// GLOBAL: LEGORACERS2 0x52f9d0
const int g_progressRequirements[5][3] = {
	{ 0, 0, 0 }, { 4, 9, 0 }, { 4, 4, 0 }, { 4, 8, 0 }, { 4, 16, 3 }
};

// FUNCTION: LEGORACERS2 0x410a30
void cSaveGame::FUN_00410a30()
{
	m_valid = 1;
	m_magic = 0xb00bface;
	m_numPlayers = g_unk0x53e3c0->m_unk0x00 == 1 ? 2 : 1;
	int i;
	for (i = 0; i < m_numPlayers; i++) {
		FUN_00410b60(&g_unk0x53e3bc->m_controls.m_names[i], i);
	}
	for (i = 0; i < m_numPlayers; i++) {
		sSaveVec4 c; // by-value temporary per iteration: gives the original's three zero registers (V1)
		c.m_x = 0;
		c.m_y = 0;
		c.m_z = 0;
		c.m_w = 0;
		m_colours[i] = c;
	}
	for (i = 0; i < m_numPlayers; i++) {
		m_values[i] = 1;
	}
	for (i = 0; i < m_numPlayers * 5; i++) {
		m_records[i].m_unk0x00 = 0;
	}
	m_unk0x1de0 = 0;
	m_unk0x1de4 = -1;
	m_unk0x1de8 = 1;
	m_unk0x1dec = 10;
	m_unk0x1df0 = 8;
	m_unlocks.FUN_00410c30();
	m_medals.FUN_0040b340();
	m_unk0x1e00 = 0;
	m_raceBits.FUN_0040b000();
	m_unk0x1e24.FUN_0040b340();
	m_unk0x1e28 = 0;
}

// FUNCTION: LEGORACERS2 0x410b60
void cSaveGame::FUN_00410b60(const sSaveName* p_name, int p_i)
{
	m_names[p_i] = *p_name;
}

// FUNCTION: LEGORACERS2 0x410b80
void cSaveGame::FUN_00410b80(const sSaveVec4* p_colour, int p_value, int p_i)
{
	m_colours[p_i] = *p_colour;
	m_values[p_i] = p_value;
}

// FUNCTION: LEGORACERS2 0x410bc0
void cSaveGame::FUN_00410bc0(const sSaveRecord* p_record, int p_a, int p_b)
{
	m_records[p_a * 5 + p_b] = *p_record;
}

// FUNCTION: LEGORACERS2 0x410bf0
sSaveRecord* cSaveGame::FUN_00410bf0(int p_a, int p_b)
{
	return &m_records[p_a * 5 + p_b];
}

// FUNCTION: LEGORACERS2 0x410c10
sSaveVec4* cSaveGame::FUN_00410c10(int p_i, int* p_value)
{
	*p_value = m_values[p_i];
	return &m_colours[p_i];
}

// FUNCTION: LEGORACERS2 0x410c30
void sUnlocks::FUN_00410c30()
{
	for (int i = 0; i < 2; i++) {
		m_sets[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x410c40
void sUnlocks::FUN_00410c40()
{
	for (int i = 0; i < 5; i++) {
		for (int k = 0; k < 4; k++) {
			if (!FUN_00410d70(i, k + 1)) {
				FUN_00410d40(i, k + 1);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x410c80
void sUnlocks::FUN_00410c80()
{
	for (int i = 0; i < 5; i++) {
		for (int j = 0; j < 3; j++) {
			if (!FUN_00410dc0(i, j)) {
				FUN_00410d90(i, j);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x410cb0
int sUnlocks::FUN_00410cb0()
{
	int b = FUN_00410d10();
	return FUN_00410cd0() + b;
}

// FUNCTION: LEGORACERS2 0x410cd0
int sUnlocks::FUN_00410cd0()
{
	int n = 0;
	for (int i = 0; i < 5; i++) {
		for (int k = 0; k < 4; k++) {
			if (FUN_00410d70(i, k + 1)) {
				n++;
			}
		}
	}
	return n;
}

// FUNCTION: LEGORACERS2 0x410d10
int sUnlocks::FUN_00410d10()
{
	int n = 0;
	for (int i = 0; i < 5; i++) {
		for (int j = 0; j < 3; j++) {
			if (FUN_00410dc0(i, j)) {
				n++;
			}
		}
	}
	return n;
}

// FUNCTION: LEGORACERS2 0x410d40
void sUnlocks::FUN_00410d40(int p_a, int p_b)
{
	m_sets[0] |= 1 << (p_a * 4 + p_b - 1);
	g_unk0x554484->FUN_00411520();
}

// FUNCTION: LEGORACERS2 0x410d70
int sUnlocks::FUN_00410d70(int p_a, int p_b)
{
	char c = m_sets[0] >> (p_a * 4 + p_b - 1);
	if (c & 1) {
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x410d90
void sUnlocks::FUN_00410d90(int p_a, int p_b)
{
	m_sets[1] |= 1 << (p_a * 3 + p_b);
	g_unk0x554484->FUN_00411520();
}

// FUNCTION: LEGORACERS2 0x410dc0
int sUnlocks::FUN_00410dc0(int p_a, int p_b)
{
	char c = m_sets[1] >> (p_a * 3 + p_b);
	if (c & 1) {
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x410de0
int sMedals::FUN_00410de0(int p_id)
{
	int r = -1;
	switch (p_id) {
	case 1:
		r = 0;
		break;
	case 2:
		r = 2;
		break;
	case 3:
		r = 1;
		break;
	}
	return r;
}

// FUNCTION: LEGORACERS2 0x410e10
void sMedals::FUN_00410e10()
{
	for (int i = 0; i < 3; i++) {
		FUN_00410e40(i);
		for (int j = 0; j < 10; j++) {
			FUN_00410f10(i);
		}
	}
}

// FUNCTION: LEGORACERS2 0x410e40
void sMedals::FUN_00410e40(int p_i)
{
	m_bits |= 1 << (p_i * 5 + 4);
	g_unk0x554484->FUN_00411520();
}

// FUNCTION: LEGORACERS2 0x410e70
int sMedals::FUN_00410e70(int p_i)
{
	char c = m_bits >> (p_i * 5 + 4);
	if (c & 1) {
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x410e90
void sMedals::FUN_00410e90(int p_id)
{
	FUN_00410e40(FUN_00410de0(p_id));
}

// FUNCTION: LEGORACERS2 0x410eb0
int sMedals::FUN_00410eb0(int p_id)
{
	int i = FUN_00410de0(p_id);
	if (i == -1) {
		return 0;
	}
	return FUN_00410e70(i);
}

// FUNCTION: LEGORACERS2 0x410ee0
int sMedals::FUN_00410ee0()
{
	int n = 0;
	for (int i = 0; i < 3; i++) {
		if (FUN_00410e70(i)) {
			n++;
		}
	}
	return n;
}

// FUNCTION: LEGORACERS2 0x410f10
void sMedals::FUN_00410f10(int p_i)
{
	int c = FUN_00410f50(p_i);
	if (c < 10) {
		int shift = p_i * 5;
		m_bits = (m_bits & ~(0xf << shift)) | (((c + 1) & 0xf) << shift);
	}
}

// FUNCTION: LEGORACERS2 0x410f50
int sMedals::FUN_00410f50(int p_i)
{
	return (m_bits >> (p_i * 5)) & 0xf;
}

// GLOBAL: LEGORACERS2 0x52fa0c
const float c_medalCountScale = 0.08f;
// FUNCTION: LEGORACERS2 0x410f70
float sMedals::FUN_00410f70(int p_i)
{
	float bonus = 0.0f;
	if (FUN_00410e70(p_i)) {
		bonus = 0.2f;
	}
	int c = FUN_00410f50(p_i);
	return c * c_medalCountScale + bonus;
}

// The empty constructors of the 0x2f4 byte records (the shared 0x409190) and the constructors of
// the bit sets (inline, 0x40b000 / 0x40b340) are omitted or implicit: they have no effect here.
// FUNCTION: LEGORACERS2 0x410fc0
cSaveGame::cSaveGame()
{
	int i;
	for (i = 0; i < 2; i++) {
		m_names[i].FUN_0040aef0();
	}
	for (i = 0; i < 2; i++) {
		m_colours[i].m_x = 0;
		m_colours[i].m_y = 0;
		m_colours[i].m_z = 0;
		m_colours[i].m_w = 0;
	}
	m_unlocks.FUN_00410c30();
	m_medals.FUN_0040b340();
	for (i = 0; i < 2; i++) {
		m_backup.m_names[i].FUN_0040aef0();
	}
	for (i = 0; i < 2; i++) {
		m_backup.m_colours[i].m_x = 0;
		m_backup.m_colours[i].m_y = 0;
		m_backup.m_colours[i].m_z = 0;
		m_backup.m_colours[i].m_w = 0;
	}
	m_backup.m_unlocks.FUN_00410c30();
	m_backup.m_medals.FUN_0040b340();
	m_tracked[0] = 0;
	m_tracked[1] = 0;
	m_tracked[2] = 0;
	m_valid = 0;
	m_backup.m_valid = 0;
}

// FUNCTION: LEGORACERS2 0x4110e0
void cSaveGame::FUN_004110e0()
{
	FUN_00410a30();
	m_raceBits.FUN_0040b0a0(0);
	m_raceBits.FUN_0040b0d0(0, 1);
}

// FUNCTION: LEGORACERS2 0x411110
void cSaveGame::FUN_00411110()
{
	int n = m_raceBits.FUN_0040b070(g_unk0x53e3c0->m_unk0x0c);
	float f = n * 0.14f + 0.3f;
	if (n == 0 && g_unk0x53e3c0->m_unk0x10 == 1) {
		f = 0.15f;
	}
	f += m_unk0x1e28;
	if (g_unk0x53e3c0->m_unk0x0c == 2 && g_unk0x53e3c0->m_unk0x10 == 5) {
		f -= 0.2f;
	}
	if (f > 1.0f) {
		g_unk0x53e3c0->m_unk0x20 = 1.0f;
	} else if (f < 0.03f) {
		g_unk0x53e3c0->m_unk0x20 = 0.03f;
	} else {
		g_unk0x53e3c0->m_unk0x20 = f;
	}
}

// FUNCTION: LEGORACERS2 0x4111b0
int cSaveGame::FUN_004111b0(cSaveTracked* p_obj)
{
	if (!g_unk0x53e3c0->m_unk0x04) {
		return 0;
	}
	const char* e = p_obj->m_name;
	if (*e) {
		do {
			e++;
		} while (*e);
	}
	char c = e[-1];
	int i = -1;
	if (c >= '1' && c < '4') {
		i = c - '1';
	}
	if (i < 0) {
		return 0;
	}
	int r = m_unlocks.FUN_00410dc0(g_unk0x53e3c0->m_unk0x0c, i);
	if (!r) {
		m_tracked[i] = p_obj;
	}
	return r == 0;
}

// FUNCTION: LEGORACERS2 0x411230
void cSaveGame::FUN_00411230(cSaveTracked* p_obj)
{
	for (int i = 0; i < 3; i++) {
		if (m_tracked[i] == p_obj) {
			m_tracked[i] = 0;
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x411260
void cSaveGame::FUN_00411260(cSaveTracked* p_obj)
{
	int i;
	for (i = 0; i < 3; i++) {
		if (m_tracked[i] == p_obj) {
			break;
		}
	}
	if (i < 3) {
		m_unlocks.FUN_00410d90(g_unk0x53e3c0->m_unk0x0c, i);
		p_obj->FUN_0043c190();
	}
}

// FUNCTION: LEGORACERS2 0x4112b0
int cSaveGame::FUN_004112b0(cSaveTracked* p_obj)
{
	if (!g_unk0x53e3c0->m_unk0x04) {
		return -2;
	}
	int obj = p_obj->m_unk0xb4;
	sRaceBits bits = m_raceBits;
	int r = -1;
	int a = bits.FUN_0040b1b0(g_unk0x53e3c0->m_unk0x0c, 0);
	int b = bits.FUN_0040b1b0(g_unk0x53e3c0->m_unk0x0c, 1);
	if (a || b) {
		r = bits.FUN_0040b1e0(g_unk0x53e3c0->m_unk0x0c);
	}
	int found = 0;
	p_obj = 0;
	if (g_unk0x53e3c0->m_unk0x08 == 6) {
		found = 1;
	} else if (g_unk0x53e3c0->m_unk0x08 == 7) {
		int c = g_unk0x53e3c0->m_unk0x0c;
		if (!c) {
			found = 1;
		}
		int v;
		if (g_unk0x55447c->m_state == 9) {
			v = g_unk0x55447c->m_unk0xe8;
		} else {
			v = g_unk0x55447c->m_unk0xe4;
		}
		if (v) {
			found = 1;
		} else if (!found) {
			if (m_raceBits.FUN_0040b1b0(c, obj)) {
				found = 1;
				p_obj = (cSaveTracked*) 1;
			}
		}
	}
	int result = -2;
	if (found) {
		if (r == -1) {
			return r;
		}
		if (p_obj) {
			return obj;
		}
		result = r != obj;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x4113e0
void cSaveGame::FUN_004113e0(cSaveTracked* p_obj)
{
	int flag = p_obj->m_unk0xb8 == 1;
	if (!m_raceBits.FUN_0040b1b0(g_unk0x53e3c0->m_unk0x0c, flag)) {
		m_raceBits.FUN_0040b160(g_unk0x53e3c0->m_unk0x0c, flag, p_obj->m_unk0xb4);
		g_unk0x53e3bc->m_unlocks.FUN_0040b250(&m_raceBits);
		g_unk0x53e3bc->m_unlocks.FUN_0040b2c0(1, 0);
	}
	int mode = g_unk0x53e3c0->m_unk0x08;
	if (mode == 7) {
		if (g_unk0x55447c->m_state == 1) {
			g_unk0x55447c->FUN_0043ab40(flag, p_obj->m_unk0xb4);
		}
	} else if (mode == 6) {
		g_unk0x554474->FUN_0040e970(flag);
	}
}

// FUNCTION: LEGORACERS2 0x4114a0
int cSaveGame::FUN_004114a0()
{
	sGameState* g = g_unk0x53e3c0;
	if (!g->m_unk0x04) {
		return 0;
	}
	int bit = g->m_unk0x10 - 1;
	if (m_raceBits.FUN_0040b220(g->m_unk0x0c, bit)) {
		return 0;
	}
	m_raceBits.FUN_0040b200(g_unk0x53e3c0->m_unk0x0c, bit);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4114f0
void cSaveGame::FUN_004114f0(int p_i)
{
	sMedals* medals = &m_medals;
	if (medals->FUN_00410f50(p_i) < 10) {
		medals->FUN_00410f10(p_i);
	}
}

// FUNCTION: LEGORACERS2 0x411520
void cSaveGame::FUN_00411520()
{
	if (!g_unk0x53e3c0->m_unk0x04) {
		return;
	}
	sUnlocks* u = &m_unlocks;
	int a = u->FUN_00410cd0();
	int b = u->FUN_00410cb0();
	int c = m_medals.FUN_00410ee0();
	for (int i = 0; i < 5; i++) {
		if (!m_raceBits.FUN_0042b200(i) && a >= g_progressRequirements[i][0] && b >= g_progressRequirements[i][1]
			&& c >= g_progressRequirements[i][2]) {
			m_raceBits.FUN_0040b0a0(i);
		}
		for (int j = 1; j <= 5; j++) {
			if (i == 0 && j == 5) {
				continue;
			}
			if (m_raceBits.FUN_0040b0f0(i, j)) {
				continue;
			}
			if (!m_raceBits.FUN_0042b200(i)) {
				continue;
			}
			if (i == 0) {
				if (j != 1 && !u->FUN_00410d70(i, j - 1)) {
					continue;
				}
			} else if (j >= 5) {
				int ok = 1;
				for (int k = 1; k < 5; k++) {
					if (!u->FUN_00410d70(i, k)) {
						ok = 0;
					}
				}
				if (!ok) {
					continue;
				}
			}
			m_raceBits.FUN_0040b0d0(i, j);
		}
	}
	g_unk0x53e3bc->m_unlocks.FUN_0040b250(&m_raceBits);
	g_unk0x53e3bc->m_unlocks.FUN_0040b2c0(1, 0);
}

// FUNCTION: LEGORACERS2 0x411670
void cSaveGame::FUN_00411670()
{
	FUN_004110e0();
	g_unk0x53e3c0->m_unk0x0c = 0;
}

// FUNCTION: LEGORACERS2 0x411690
void cSaveGame::FUN_00411690()
{
	*(sSaveData*) this = m_backup;
	for (int i = 0; i < m_numPlayers; i++) {
		g_unk0x53e3bc->m_controls.FUN_0040ad30(&m_names[i], i);
	}
	g_unk0x53e3c0->m_unk0x0c = m_unk0x1de0;
	g_unk0x53e3c0->m_unk0x08 = 7;
	m_unk0x1de8 = 0;
}

// FUNCTION: LEGORACERS2 0x411700
int cSaveGame::FUN_00411700(const sSaveData* p_data)
{
	if (p_data->m_valid == 0) {
		return 1;
	}
	if (p_data->m_magic != 0xb00bface) {
		return 0;
	}
	m_backup = *p_data;
	return 1;
}

// FUNCTION: LEGORACERS2 0x411740
void cSaveGame::FUN_00411740()
{
	m_backup = *(sSaveData*) this;
}

// FUNCTION: LEGORACERS2 0x411760
int cSaveGame::FUN_00411760()
{
	if (!g_unk0x53e3c0->m_unk0x04) {
		return 0;
	}
	if (g_unk0x53e3c0->m_unk0x0c) {
		return 0;
	}
	if (!m_unk0x1e00) {
		return 0;
	}
	return m_unlocks.FUN_00410cb0() >= 0x23;
}

// FUNCTION: LEGORACERS2 0x4117a0
int cSaveGame::FUN_004117a0()
{
	if (!g_unk0x53e3c0->m_unk0x04) {
		return 0;
	}
	if (g_unk0x53e3c0->m_unk0x0c != 4) {
		return 0;
	}
	if (g_unk0x53e3c0->m_unk0x10 != 5) {
		return 0;
	}
	if (g_unk0x554450 != 4) {
		return 0;
	}
	sProgressUnk70* o = g_unk0x554474->m_unk0x70;
	if (!o) {
		return 0;
	}
	return o->m_unk0x6c == 1;
}

// FUNCTION: LEGORACERS2 0x4117f0
void cSaveGame::FUN_004117f0()
{
	switch (m_unk0x1de8) {
	case 0:
		m_unk0x1de8 = -1;
		g_unk0x53e3c0->m_unk0x08 = 7;
		g_unk0x554450 = 1;
		g_unk0x554454 = 0;
		break;
	case 1: {
		for (int i = 0; i < m_numPlayers; i++) {
			if (g_unk0x53e3c0->m_unk0x0c == 0) {
				FUN_00410b60(&g_unk0x53e3bc->m_controls.m_names[i], i);
				FUN_00410b80((const sSaveVec4*) &g_unk0x53e3c0->m_slots[i].m_unk0x324, g_unk0x53e3c0->m_slots[i].m_unk0x334, i);
			}
			FUN_00410bc0((const sSaveRecord*) &g_unk0x53e3c0->m_slots[i].m_unk0x20, i, g_unk0x53e3c0->m_unk0x0c);
		}
		m_unk0x1de8 = -1;
		g_unk0x53e3c0->m_unk0x08 = 7;
		g_unk0x554450 = 1;
		g_unk0x554454 = 0;
		break;
	}
	case 2:
		m_unk0x1de8 = -1;
		g_unk0x53e3c0->m_unk0x08 = 7;
		g_unk0x554450 = 1;
		g_unk0x554454 = 0;
		break;
	case 3:
		if (m_unk0x1de4 > 6 && g_unk0x53e3c0->m_unk0x0c == 0) {
			m_unk0x1de8 = 4;
			g_unk0x554470->FUN_00427d90(0x2f);
			g_unk0x554490->FUN_0045ffb0(0, 0x14f, -1.0f, 0);
			return;
		}
		g_unk0x554490->FUN_00460050(0);
		g_unk0x55447c->FUN_0043aba0(0);
		m_unk0x1de8 = -1;
		break;
	case 4:
		g_unk0x554490->FUN_0045ffb0(0, 0x150, 8.0f, 0);
		g_unk0x55447c->FUN_0043aba0(0);
		m_unk0x1de8 = -1;
		break;
	}
}

// FUNCTION: LEGORACERS2 0x4119b0
int cSaveGame::FUN_004119b0(int p_i)
{
	if (!g_unk0x53e3c0->m_unk0x04) {
		return 0;
	}
	int r = 0;
	switch (p_i) {
	case 1:
	case 2:
		if (p_i != m_unk0x1de4) {
			break;
		}
		m_unk0x1de4 = p_i + 1;
		r = 1;
		g_unk0x55447c->FUN_0043afb0(p_i);
		break;
	case 3:
	case 4:
	case 5:
	case 6:
		if (p_i > m_unk0x1de4) {
			break;
		}
		r = 1;
		g_unk0x55447c->FUN_0043afb0(p_i);
		break;
	}
	return r;
}

// FUNCTION: LEGORACERS2 0x411a30
int cSaveGame::FUN_00411a30(int p_i)
{
	if (!g_unk0x53e3c0->m_unk0x04) {
		return -1;
	}
	if (g_unk0x55447c->m_unk0xe4) {
		return -1;
	}
	int r = -1;
	if (FUN_00411c80(p_i)) {
		if (p_i != 4) {
			if (!m_unk0x1e00) {
				r = 0xd;
			}
		} else if (m_unlocks.FUN_00410cb0() < 0x23) {
			r = 0xd;
		}
	} else if (!m_raceBits.FUN_0040b140(p_i)) {
		if (p_i == 0) {
			r = 0;
			m_unk0x1de4 = 1;
		} else {
			r = 0xc;
		}
	}
	m_raceBits.FUN_0040b120(p_i);
	return r;
}

// FUNCTION: LEGORACERS2 0x411b10
void cSaveGame::FUN_00411b10(sProgressUnk70* p_obj)
{
	if (p_obj->m_unk0x6c == 1) {
		if (g_unk0x53e3c0->m_unk0x10 == 5) {
			if (g_unk0x53e3c0->m_unk0x0c == 4) {
				m_unk0x1e00 = 1;
			} else {
				if (!m_medals.FUN_00410eb0(g_unk0x53e3c0->m_unk0x0c)) {
					m_medals.FUN_00410e90(g_unk0x53e3c0->m_unk0x0c);
					int best = 999999;
					int bestIdx = -1;
					for (int j = 1; j < 5; j++) {
						if (!FUN_00411c80(j) && g_progressRequirements[j][1] < best) {
							best = g_progressRequirements[j][1];
							bestIdx = j;
						}
					}
					if (bestIdx != -1) {
						m_unk0x1dec = bestIdx + 8;
					}
				}
				int v;
				if (g_unk0x53e3c0->m_unk0x0c == 2) {
					v = 0xf;
				} else if (g_unk0x53e3c0->m_unk0x0c == 4) {
					v = 0x25;
				} else {
					goto done;
				}
				m_unk0x1e24.FUN_0040b360(v);
				g_unk0x53e3bc->m_trackFlags.FUN_0040b3d0(&m_unk0x1e24.m_flags);
			}
		} else {
			if (!m_unlocks.FUN_00410d70(g_unk0x53e3c0->m_unk0x0c, g_unk0x53e3c0->m_unk0x10)) {
				m_unlocks.FUN_00410d40(g_unk0x53e3c0->m_unk0x0c, g_unk0x53e3c0->m_unk0x10);
			}
		}
	done:
		if (g_unk0x53e3c0->m_unk0x0c == 0) {
			int s = m_unk0x1de4;
			if (s >= 3 && s <= 6 && g_unk0x53e3c0->m_unk0x10 == s - 2) {
				m_unk0x1de4 = s + 1;
				if (g_unk0x53e3c0->m_unk0x10 == 4) {
					m_unk0x1dec = 10;
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x411c80
int cSaveGame::FUN_00411c80(int p_i)
{
	if (p_i == 0) {
		return p_i;
	}
	if (p_i == 4) {
		return m_unk0x1e00;
	}
	return m_medals.FUN_00410eb0(p_i);
}

// FUNCTION: LEGORACERS2 0x411cb0
int cSaveGame::FUN_00411cb0(int p_i)
{
	sUnlocks* unlocks = &m_unlocks;
	if (unlocks->FUN_00410cd0() < g_progressRequirements[p_i][0]) {
		return 9;
	}
	if (unlocks->FUN_00410cb0() < g_progressRequirements[p_i][1]) {
		return 10;
	}
	if (m_medals.FUN_00410ee0() < g_progressRequirements[p_i][2]) {
		return 11;
	}
	return m_raceBits.FUN_0040b140(p_i) ? 7 : 8;
}

// FUNCTION: LEGORACERS2 0x411d40
void cSaveGame::FUN_00411d40(int* p_a, int* p_b)
{
	if (g_unk0x53e3c0->m_unk0x0c == 0) {
		int v = m_unk0x1de4;
		if (v >= 1 && v <= 6) {
			*p_a = v;
		} else {
			*p_a = -1;
		}
		*p_b = m_unk0x1dec;
	} else {
		*p_a = -1;
		*p_b = -1;
	}
}

// FUNCTION: LEGORACERS2 0x411db0
void cSaveGame::FUN_00411db0(int p_i)
{
	g_unk0x53e3c0->m_unk0x0c = p_i;
	m_unk0x1de0 = p_i;
	if (p_i != 0) {
		const char* movie = g_progressMovies[p_i];
		g_unk0x554450 = 2;
		g_unk0x554454 = 0;
		g_unk0x554470->FUN_00429790(movie);
		if (m_raceBits.FUN_0040b140(p_i)) {
			m_unk0x1de8 = 2;
		} else {
			m_unk0x1de8 = 1;
		}
	} else {
		m_unk0x1de8 = -1;
		g_unk0x53e3c0->m_unk0x08 = 7;
		g_unk0x554450 = 2;
		g_unk0x554454 = 0;
		g_unk0x554458 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x411e50
void cSaveGame::FUN_00411e50()
{
	g_unk0x55447c->FUN_0043aba0(1);
	m_unk0x1de8 = 3;
	g_unk0x554470->FUN_00427d90(0x2e);
	g_unk0x554490->FUN_0045ffb0(0, 0x35, -1.0f, 0);
}

// FUNCTION: LEGORACERS2 0x411e90
void cSaveGame::FUN_00411e90(int p_i)
{
	if (p_i >= 9 && p_i <= 12) {
		m_unk0x1dec = p_i;
	}
}

// Cheat / unlock command: 0 everything, 1 the basics, 2 race bits, 3 medals, 4 set B, 5-8 stage 1-4.
// FUNCTION: LEGORACERS2 0x411eb0
int cSaveGame::FUN_00411eb0(int p_i)
{
	int i;
	int bRace = 0;
	int bSetA = 0;
	int bFlags = 0;
	int bSetB = 0;
	int bMedals = 0;
	int bOne = 0;
	int bTwo = 0;
	int stage = -1;
	int bBasics = 0;

	switch (p_i) {
	case 0:
		bSetA = 1;
		bRace = 1;
		bFlags = 1;
		bSetB = 1;
		bMedals = 1;
		bOne = 1;
		bTwo = 1;
		bBasics = 1;
		break;
	case 1:
		bSetA = 1;
		bMedals = 1;
		bTwo = 1;
		bBasics = 1;
		break;
	case 2:
		bRace = 1;
		break;
	case 3:
		bMedals = 1;
		break;
	case 4:
		bSetB = 1;
		break;
	case 5:
	case 6:
	case 7:
	case 8:
		stage = p_i - 4;
		if (p_i == 8) {
			bMedals = 1;
		}
		bTwo = 1;
		break;
	default:
		return 0;
	}

	if (bBasics) {
		for (i = 0; i < 5; i++) {
			if (m_raceBits.FUN_0042b200(i) == 0) {
				m_raceBits.FUN_0040b0a0(i);
			}
		}
	}
	if (bRace) {
		m_raceBits.FUN_0040b040();
		g_unk0x53e3bc->m_unlocks.FUN_0040b250(&m_raceBits);
	}
	if (bFlags) {
		m_unk0x1e24.FUN_0040b350();
	}
	if (bSetA) {
		m_unlocks.FUN_00410c40();
	}
	if (bSetB) {
		m_unlocks.FUN_00410c80();
		for (i = 0; i < 3; i++) {
			if (m_tracked[i] && m_tracked[i]->m_unk0xb4) {
				m_tracked[i]->FUN_0043c190();
			}
		}
	}
	if (bMedals) {
		m_medals.FUN_00410e10();
		if (g_unk0x554480) {
			g_unk0x554480->FUN_00433130();
		}
	}
	if (bOne) {
		m_unk0x1e00 = 1;
	}
	if (bTwo) {
		for (i = 1; i < 5; i++) {
			m_unlocks.FUN_00410d40(0, i);
		}
		m_unk0x1de4 = 7;
	}
	if (stage != -1) {
		for (int a = 1; a < 4; a++) {
			for (int b = 1; b < 5; b++) {
				if (m_unlocks.FUN_00410cb0() < g_progressRequirements[stage][1]) {
					m_unlocks.FUN_00410d40(a, b);
				}
			}
		}
	}
	return 1;
}
