#include "voiceplayer.h"
#include "maths.h"

#include <stdio.h>

// Static initialisers of this unit: 0x45f9c0/0x45f9d0 (2 pi, from maths.h).

// The voice sample indices per speaker (index 0 of each list is the "no sample" entry) and their counts.
// GLOBAL: LEGORACERS2 0x543c14
int g_unk0x543c14[27] = { 0, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 38, 60, 46 };

// GLOBAL: LEGORACERS2 0x543c80
int g_unk0x543c80 = 27;

// GLOBAL: LEGORACERS2 0x543c84
int g_unk0x543c84[9] = { 0, 38, 39, 40, 41, 42, 43, 44, 45 };

// GLOBAL: LEGORACERS2 0x543ca8
int g_unk0x543ca8 = 9;

// GLOBAL: LEGORACERS2 0x543cac
int g_unk0x543cac[8] = { 0, 31, 32, 33, 34, 35, 36, 37 };

// GLOBAL: LEGORACERS2 0x543ccc
int g_unk0x543ccc = 8;

// GLOBAL: LEGORACERS2 0x543cd0
int g_unk0x543cd0[8] = { 0, 46, 47, 48, 49, 50, 51, 52 };

// GLOBAL: LEGORACERS2 0x543cf0
int g_unk0x543cf0 = 8;

// GLOBAL: LEGORACERS2 0x543cf4
int g_unk0x543cf4[16] = { 0, 54, 55, 56, 57, 58, 59, 60, 38, 46, 53, 8, 9, 10, 11, 31 };

// GLOBAL: LEGORACERS2 0x543d34
int g_unk0x543d34 = 16;

// GLOBAL: LEGORACERS2 0x543d38
int g_unk0x543d38 = 1;

// FUNCTION: LEGORACERS2 0x45f9e0
cVoicePlayer::cVoicePlayer(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	m_manager = 0;
	m_id = -1;
	m_unk0x6c = 0;
}

// FUNCTION: LEGORACERS2 0x45fa20
int cVoicePlayer::VTable0x50()
{
	return sizeof(*this);
}

// The deleting destructor is at 0x45fa30.
// FUNCTION: LEGORACERS2 0x45fa50
cVoicePlayer::~cVoicePlayer()
{
}

// FUNCTION: LEGORACERS2 0x45fa60
void cVoicePlayer::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	m_manager = g_unk0x55448c;
}

// FUNCTION: LEGORACERS2 0x45fa80
int cVoicePlayer::VTable0x18(float p_time)
{
	if (m_id != -1 && m_time >= 0.0f) {
		m_time = m_time - p_time * m_speed;
		if (m_time <= 0.0f) {
			FUN_00460050(m_id);
		}
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x45fad0
void cVoicePlayer::FUN_0045fad0(float p_speed)
{
	m_speed = p_speed;
	m_manager->FUN_00439040(p_speed);
}

// FUNCTION: LEGORACERS2 0x45fe80
int FUN_0045fe80(const short* p_text)
{
	int n = 0;
	while (*p_text++ != 0) {
		n++;
	}
	return n + 5;
}

// FUNCTION: LEGORACERS2 0x45feb0
void cVoicePlayer::FUN_0045feb0(int p_id, const char* p_key, float p_time, int p_arg)
{
	cHudPositions* list = &g_unk0x554480->m_positions;
	sVec2 a = *(sVec2*) list->FUN_0042dd40(10);
	sVec2 b = *(sVec2*) list->FUN_0042dd40(11);
	FUN_00460070();
	wchar_t* text = 0;
	g_unk0x55446c->FUN_004b7910(p_key, &text);
	m_time = p_time;
	m_id = p_id;
	m_bubble = m_manager->FUN_00438fd0(text, &a, &b, p_id, m_unk0x6c, 2, p_arg);
	float speed = m_manager->FUN_00439060();
	int n = FUN_0045fe80((short*) text);
	if ((float) n * speed > p_time - 0.5f) {
		m_manager->FUN_00439050((p_time - 0.5f) / (float) n);
	}
}

// FUNCTION: LEGORACERS2 0x45ffb0
void cVoicePlayer::FUN_0045ffb0(int p_id, int p_textId, float p_time, int p_arg)
{
	cHudPositions* list = &g_unk0x554480->m_positions;
	sVec2 a = *(sVec2*) list->FUN_0042dd40(10);
	sVec2 b = *(sVec2*) list->FUN_0042dd40(11);
	FUN_00460070();
	wchar_t* text = 0;
	g_unk0x55446c->FUN_004b78c0(p_textId, &text);
	m_time = p_time;
	m_id = p_id;
	m_bubble = m_manager->FUN_00438fd0(text, &a, &b, p_id, m_unk0x6c, 2, p_arg);
}

// FUNCTION: LEGORACERS2 0x460050
void cVoicePlayer::FUN_00460050(int p_id)
{
	if (m_id == p_id) {
		FUN_00460070();
	}
}

// FUNCTION: LEGORACERS2 0x460070
void cVoicePlayer::FUN_00460070()
{
	if (m_id != -1) {
		if (m_bubble && m_bubble->m_unk0x58) {
			m_bubble->FUN_00438540();
			m_bubble = 0;
		}
		m_id = -1;
	}
}

// FUNCTION: LEGORACERS2 0x4600a0
int* cVoicePlayer::FUN_004600a0(int p_speaker, int* p_count)
{
	int* list;
	*p_count = 0;
	switch (p_speaker) {
	case 0:
		list = g_unk0x543c14;
		*p_count = g_unk0x543c80;
		break;
	case 1:
		list = g_unk0x543c84;
		*p_count = g_unk0x543ca8;
		break;
	case 2:
		list = g_unk0x543cac;
		*p_count = g_unk0x543ccc;
		break;
	case 3:
		list = g_unk0x543cd0;
		*p_count = g_unk0x543cf0;
		break;
	case 4:
		list = g_unk0x543cf4;
		*p_count = g_unk0x543d34;
		break;
	default:
		list = g_unk0x570c54;
		*p_count = g_unk0x543d38;
		break;
	}
	return list;
}

// FUNCTION: LEGORACERS2 0x460130
unsigned int cVoicePlayer::FUN_00460130(int p_speaker)
{
	int count;
	int* list = FUN_004600a0(p_speaker, &count);
	unsigned int mask = 0;
	for (int i = 0; i < count; i++, list++) {
		int bit = g_unk0x543730[*list * 5];
		if (bit != -1) {
			mask |= 1 << bit;
		}
	}
	return p_speaker == -1 ? 0 : (mask | 0x26);
}

// FUNCTION: LEGORACERS2 0x460190
void cVoicePlayer::FUN_00460190(int p_speaker)
{
	g_unk0x554488->FUN_00434ed0(p_speaker);
	unsigned int mask = FUN_00460130(p_speaker);
	cSoundManager* sound = FUN_004af2f0(1);
	sName24 sample;
	sFileName file;
	for (int bit = 0; bit < 6; bit++) {
		int count;
		if ((mask & (1 << bit)) && (count = g_unk0x5436e0[bit].m_count) > 0) {
			int i = 1;
			do {
				sprintf(sample.m_name, "%s%d", g_unk0x5436e0[bit].m_key, i);
				if (i < 10) {
					sprintf(file.m_name, "Game Data\\Sounds\\Voices\\%s0%d.vag", g_unk0x5436e0[bit].m_stem, i);
				} else {
					sprintf(file.m_name, "Game Data\\Sounds\\Voices\\%s%d.vag", g_unk0x5436e0[bit].m_stem, i);
				}
				sVoiceSoundDesc desc(m_name, sample, file);
				sound->VTable0x34((sSoundDesc*) &desc, this, 0);
				i++;
			} while (i - 1 < count);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4603e0
void cVoicePlayer::FUN_004603e0(int p_speaker)
{
	unsigned int mask = FUN_00460130(p_speaker);
	cSoundManager* sound = FUN_004af2f0(1);
	sName24 name;
	for (int i = 5; i >= 0; i--) {
		if ((mask & (1 << i))) {
			for (int j = g_unk0x5436e0[i].m_count - 1; j >= 0; j--) {
				sprintf(name.m_name, "%s%d", g_unk0x5436e0[i].m_key, j + 1);
				cSoundVoice* voice = sound->VTable0x44(this, &name);
				if (voice) {
					sound->VTable0x3c(voice);
				}
			}
		}
	}
	g_unk0x554488->FUN_00435870(p_speaker);
}
