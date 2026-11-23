#include "speedconv.h"
#include "maths.h"

// Derived constants of this unit (loaded from its .rdata, not folded), before the statics of gamestatics.h.
// GLOBAL: LEGORACERS2 0x52f6f4
static const float g_gmgrEight = 0.8f;
// GLOBAL: LEGORACERS2 0x55e130
static float g_gmgrBlend = g_gmgrEight * 3.0f - g_gmgrEight;
// GLOBAL: LEGORACERS2 0x52f6f8
static const float g_gmgrQuarter = 0.25f;
// GLOBAL: LEGORACERS2 0x55e128
static float g_gmgrInvQuarter = 1.0f / g_gmgrQuarter;

#include "gamemanager.h"

#include "gamestatics.h"
#include "gameview.h"

// The unit starts with maths.h's g_twoPi initialiser (0x40a870 jmp -> 0x40a880, not annotated),
// followed by compiler-generated initialisers of derived constants and of a static String24
// ("noname", 0x40a900), not reproduced.

// FUNCTION: LEGORACERS2 0x40a970
void cGameManager::InitialiseGameData()
{
	m_unk0x130.m_unk0x00 = GetApp()->VTable0x0c();
	m_unk0x80e4 = 0xf00cf00c;

	sPlayerName name;
	m_unk0x130.SetPlayerName(name.FUN_0040af10("1UP"), 0);
	m_unk0x130.SetPlayerName(name.FUN_0040af10("2UP"), 1);

	for (int i = 0; i < 25; i++) {
		m_unk0x15c[i] = g_unk0x53ee68[i];
	}

	m_unk0x1c0 = 1;
	m_unk0x1c4 = 1;
	m_unk0x1c8 = 0.8f;
	m_unk0x1cc = 0.8f;
	m_unk0x1d0 = 1;
	m_unk0x1d4 = 1;
	m_unk0x1d8 = 0;
	m_unk0x1dc = 0;
	m_unk0x1e0 = 2;
	if (GetApp()->VTable0x7c()) {
		m_unk0x1e0 = 3;
	}

	m_unk0x1d8 = 1;
	m_unk0x1dc = 1;
	int mode;
	if (FUN_0040a540(0, &mode)) {
		m_unk0x1e0 = mode;
	}

	m_unk0x340 = 8;
	m_unk0x344 = 3;

	int speed = gpTimer()->VTable0x1c();
	if (FUN_inline_HudRenderer()->VTable0x198() == 1) {
		speed += 10;
	}

	if (speed < 10) {
		speed = 10;
	}
	else if (speed > 0x2e) {
		speed = 0x2e;
	}

	m_unk0x348 = 0;
	m_unk0x34c = 0;
	m_unk0x33c = ((speed - 10) / 4) + 1;

	for (int j = 0; j < 2; j++) {
		m_unk0x80bc[j] = 0;
		m_unk0x80c4[j] = 0;
	}

	m_unk0x80cc = 0;
	for (int f = 0; f < c_flagCount0x80d0; f++) {
		m_unk0x80d0[f] = 1;
	}

	for (int k = 0; k < 2; k++) {
		SetDefaultControllerMappings(&m_unk0x1e4[k], tKeyboard, k);
	}

	m_unk0x350.UnlockWorld(0);
	m_unk0x350.FUN_0040b2c0(1, 0);

	for (int m = 0; m < 0x28; m++) {
		m_unk0xa7c[m].m_unk0x00 = 0;
	}

	for (int n = 0; n < 2; n++) {
		m_unk0x809c[n].m_unk0x0c = -1;
		m_unk0x809c[n].m_unk0x08 = -1;
		m_unk0x809c[n].m_unk0x04 = -1;
		m_unk0x809c[n].m_unk0x00 = -1;
	}

	PlayMusic(0, -1);
	m_unk0x78->SetSoundSettings();
	m_unk0x78->SetSoundQuality();
	FUN_004af2f0(1)->VTable0x28(0, 0);
}

// FUNCTION: LEGORACERS2 0x40abc0
void cGameManager::FUN_0040abc0()
{
	m_unk0x80ec = 0;
	m_unk0x80fc = 1;
	m_unk0x8100 = 1;
	m_unk0x8104 = 1;
	m_unk0x80f4 = 0;
	m_unk0x80f8 = 0;
	m_unk0x810c = 1.0f;
	m_unk0x8110 = 0;
	for (int i = 0; i < 8; i++) {
		m_unk0x8114[i] = 0;
	}

	m_unk0x8134 = 0;
	m_unk0x8108 = 0;
	m_unk0x9b58 = 0;
	m_unk0x9b5c = 0;
}

// FUNCTION: LEGORACERS2 0x40ac30
void cGameManager::InitialiseInitRaceData()
{
	for (int i = 0; i < 8; i++) {
		sGamePlayerSlot* slot = &gpRaceData->m_slots[i];
		slot->m_unk0x00 = i;
		slot->m_unk0x04 = -1;
		slot->m_unk0x08 = 1;
		slot->m_unk0x0c = 2;
		slot->m_unk0x10 = -1;
		slot->m_unk0x14 = i + 1;
		slot->m_unk0x18 = 0;
		slot->m_unk0x1c = 0;
		if (i == 0) {
			slot->m_unk0x18 = 9;
		}

		FUN_00403380(sFileName(g_unk0x53ed7c[i]).m_name, (void*) &slot->m_unk0x20);
		slot->m_unk0x320 = &g_unk0x570e08;
		slot->m_unk0x334 = 1;
		slot->m_unk0x314 = FUN_inline_Vec3(0.0f, 0.1f, -0.4f);
		slot->m_unk0x338 = 0;
		slot->m_unk0x33c = 0;
		slot->m_unk0x340 = 0;
		for (int j = 0; j < 4; j++) {
			slot->m_unk0x324.m_v[j] = 0;
		}
	}

	gpRaceData->m_slots[0].m_unk0x0c = 1;
	gpRaceData->m_slots[0].m_unk0x10 = 0;
}

// FUNCTION: LEGORACERS2 0x40ad30
void sControlSetup::SetPlayerName(const sPlayerName* p_name, int p_index)
{
	m_names[p_index] = *p_name;
	if (g_unk0x679b74 != 0) {
		((cUnk0x679b74Names*) g_unk0x679b74)->SetPlayerName(p_name, p_index);
	}
}

// FUNCTION: LEGORACERS2 0x40ad60
void sControllerConfig::MapController(cControlSink* p_sink)
{
	sInputEvent event;
	p_sink->m_unk0x14 = 0;
	event.FUN_inline_Init(m_mode, m_unk0x00);
	int i = 0;

	if (m_mode == tJoystick) {
		event.m_unk0x00 = 0;
		event.m_unk0x04 = 0;
		event.m_unk0x10 = m_unk0x08 ? 3 : 0;
		event.m_unk0x14 = 0;
		p_sink->FUN_004b7da0(&event);
	}
	else {
		int* pair = &m_unk0x0c[0][1];
		do {
			event.m_unk0x00 = (i & 1) ? 2 : 1;
			event.m_unk0x04 = ((unsigned int) i >> 1) & 1;
			switch (pair[-1]) {
			case 1:
				event.m_unk0x10 = (m_unk0x08 ? 3 : 0) + 2;
				break;
			case 2:
				event.m_unk0x10 = (m_unk0x08 ? 3 : 0) + 1;
				break;
			default:
				event.m_unk0x10 = 6;
				break;
			}

			event.m_unk0x14 = *pair;
			p_sink->FUN_004b7da0(&event);
			i++;
			pair += 2;
		} while (i < 2);
		i = 0;
	}

	int* pair = &m_unk0x1c[0][0];
	if (m_mode != tKeyboard) {
		pair = &m_unk0x64[0][0];
	}

	event.m_unk0x00 = 3;
	do {
		event.m_unk0x04 = i;
		event.m_unk0x14 = pair[1];
		switch (*pair) {
		case 1:
			event.m_unk0x10 = (m_unk0x08 ? 3 : 0) + 2;
			break;
		case 2:
			event.m_unk0x10 = (m_unk0x08 ? 3 : 0) + 1;
			break;
		default:
			event.m_unk0x10 = 6;
			break;
		}

		p_sink->FUN_004b7da0(&event);
		i++;
		pair += 2;
	} while (i < 9);

	unsigned char value;
	if (m_mode == tKeyboard) {
		value = 1;
	}
	else if (m_mode == tJoystick) {
		value = 8;
	}

	event.m_unk0x04 = 9;
	event.m_unk0x14 = value;
	event.m_unk0x00 = 3;
	event.m_unk0x10 = 6;
	p_sink->FUN_004b7da0(&event);
}

inline void FUN_inline_Fill4(unsigned int* p_dst, unsigned int p_value)
{
	for (int i = 0; i < 4; i++)
		p_dst[i] = p_value;
}

// FUNCTION: LEGORACERS2 0x40aef0
sPlayerName* sPlayerName::FUN_0040aef0()
{
	FUN_inline_Fill4((unsigned int*) this, 0x2d002d);
	m_chars[8] = 0;
	return this;
}

// FUNCTION: LEGORACERS2 0x40af10
sPlayerName* sPlayerName::FUN_0040af10(const char* p_name)
{
	wchar_t* dst = m_chars;
	do {
		*dst = *p_name;
		dst++;
	} while (*p_name++ != 0);
	return this;
}

// FUNCTION: LEGORACERS2 0x40af30
sPlayerName* sPlayerName::FUN_0040af30(const wchar_t* p_name)
{
	int diff = (char*) this - (char*) p_name;
	do {
		*(wchar_t*) ((char*) p_name + diff) = *p_name;
	} while (*p_name++ != 0);
	return this;
}

// FUNCTION: LEGORACERS2 0x40af60
void cBestTimes::FUN_0040af60(int p_a, int p_b, const sTableEntry* p_entry)
{
	((sTableEntry*) this)[p_b + p_a * 5 - 1] = *p_entry;
}

// FUNCTION: LEGORACERS2 0x40af90
void cBestTimes::FUN_0040af90(int p_a, int p_b, const sTableEntry* p_entry)
{
	((sTableEntry*) this)[p_b + 0x32 + p_a * 2] = *p_entry;
}

// FUNCTION: LEGORACERS2 0x40afc0
sTableEntry* cBestTimes::GetBestLapTime(int p_a, int p_b)
{
	return &((sTableEntry*) this)[p_b + p_a * 5 - 1];
}

// FUNCTION: LEGORACERS2 0x40afe0
sTableEntry* cBestTimes::FUN_0040afe0(int p_a, int p_b)
{
	return &((sTableEntry*) this)[p_b + 0x32 + p_a * 2];
}

// FUNCTION: LEGORACERS2 0x40b000
void cTrackLockData::FUN_0040b000()
{
	m_unk0x00 = 0;
	m_unk0x04 = 0;
	for (int i = 0; i < 5; i++) {
		m_ids[i] = -1;
	}
	m_unk0x1c = 0;
}

// FUNCTION: LEGORACERS2 0x40b020
void sSlotOrder::FUN_0040b020()
{
	m_unk0x00 = -1;
	m_unk0x04 = -1;
	for (int i = 0; i < 5; i++) {
		m_order[i] = i;
	}
}

// FUNCTION: LEGORACERS2 0x40b040
void cTrackLockData::UnlockAllBonuses()
{
	for (int i = 0; i < 5; i++) {
		for (int j = 0; j < 2; j++) {
			if (IsBonusUnlocked(i, j) == 0) {
				UnlockBonus(i, j, 0);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x40b070
int cTrackLockData::FUN_0040b070(int p_id)
{
	int i;
	for (i = 0; i < 5; i++) {
		if (m_ids[i] == p_id) {
			break;
		}
	}

	if (i >= 5) {
		i = -1;
	}

	return i;
}

// FUNCTION: LEGORACERS2 0x40b0a0
void cTrackLockData::UnlockWorld(unsigned int p_id)
{
	m_unk0x00 |= 1 << p_id;
	int i = 0;
	for (; i < 5; i++) {
		if (m_ids[i] == -1) {
			break;
		}
	}
	m_ids[i] = p_id;
}

// FUNCTION: LEGORACERS2 0x40b0d0
void cTrackLockData::UnlockTrack(int p_a, int p_b)
{
	m_unk0x00 |= 1 << (p_a * 5 + 4 + p_b);
}

// FUNCTION: LEGORACERS2 0x40b0f0
int cTrackLockData::IsTrackUnlocked(int p_a, int p_b)
{
	return (m_unk0x00 & (1 << (p_a * 5 + 4 + p_b))) != 0;
}

// FUNCTION: LEGORACERS2 0x40b120
void cTrackLockData::FUN_0040b120(unsigned int p_bit)
{
	m_unk0x1c |= 1 << p_bit;
}

// FUNCTION: LEGORACERS2 0x40b140
int cTrackLockData::HasWorldBeenVisited(unsigned int p_bit)
{
	return (m_unk0x1c & (1 << p_bit)) != 0;
}

// FUNCTION: LEGORACERS2 0x40b160
void cTrackLockData::UnlockBonus(int p_a, int p_b, int p_c)
{
	m_unk0x04 |= 1 << (p_a * 3 + p_b);
	if (p_b == 0 && p_c == 1) {
		m_unk0x04 |= 1 << (p_a * 3 + 2);
	}
}

// FUNCTION: LEGORACERS2 0x40b1b0
int cTrackLockData::IsBonusUnlocked(int p_a, int p_b)
{
	return (m_unk0x04 & (1 << (p_b + p_a * 3))) != 0;
}

// FUNCTION: LEGORACERS2 0x40b1e0
int cTrackLockData::FUN_0040b1e0(int p_a)
{
	return ((int) m_unk0x04 >> (p_a * 3 + 2)) & 1;
}

// FUNCTION: LEGORACERS2 0x40b200
void cTrackLockData::FUN_0040b200(int p_a, int p_b)
{
	m_unk0x04 |= 1 << (p_b + 0xf + p_a * 2);
}

// FUNCTION: LEGORACERS2 0x40b220
int cTrackLockData::FUN_0040b220(int p_a, int p_b)
{
	return (m_unk0x04 & (1 << (p_b + 0xf + p_a * 2))) != 0;
}

// FUNCTION: LEGORACERS2 0x40b250
void cTrackLockData::Merge(const cTrackLockData* p_other)
{
	m_unk0x00 |= p_other->m_unk0x00;
	m_unk0x04 |= p_other->m_unk0x04;

	int count = 0;
	for (; count < 5; count++) {
		if (m_ids[count] == -1) {
			break;
		}
	}

	int* dst = &m_ids[count];
	int i = 0;
	const int* src = &p_other->m_ids[0];
	for (; i < 5; i++, src++) {
		int id = *src;
		if (id == -1) {
			return;
		}

		int j = 0;
		for (; j < 5; j++) {
			if (m_ids[j] == id) {
				break;
			}
		}

		if (j >= 5) {
			*dst = id;
			dst++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x40b2c0
void cTrackLockData::FUN_0040b2c0(int p_a, int p_b)
{
	for (int i = 0; i < 5; i++) {
		if (IsControllerActive(i) != 0) {
			for (int j = 1; j <= 5; j++) {
				if (j != 5 || (p_a != 0 && i != 0)) {
					if (IsTrackUnlocked(i, j) == 0) {
						UnlockTrack(i, j);
					}
				}
			}

			if (p_b != 0) {
				for (int k = 0; k < 2; k++) {
					if (IsBonusUnlocked(i, k) == 0) {
						UnlockBonus(i, k, 0);
					}
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x40b340
void cCarLockData::LockAll()
{
	m_flags = 0;
}

// FUNCTION: LEGORACERS2 0x40b350
void cCarLockData::UnlockAll()
{
	m_flags = 0xffffffff;
}

// FUNCTION: LEGORACERS2 0x40b360
void cCarLockData::FUN_0040b360(int p_id)
{
	int bit;
	if (p_id != 0xf) {
		if (p_id != 0x25) {
			return;
		}
		bit = 0;
	}
	else {
		bit = 1;
	}

	m_flags |= 1 << bit;
}

// FUNCTION: LEGORACERS2 0x40b390
int cCarLockData::FUN_0040b390(int p_id)
{
	int bit;
	if (p_id == 0xf) {
		bit = 1;
	}
	else if (p_id == 0x25) {
		bit = 0;
	}
	else {
		return 1;
	}

	return (m_flags & (1 << bit)) != 0;
}

// FUNCTION: LEGORACERS2 0x40b3d0
void cCarLockData::FUN_0040b3d0(const unsigned int* p_other)
{
	m_flags |= *p_other;
}
