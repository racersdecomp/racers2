#include "speedconv.h"
#include "maths.h"
#include "gamestatics.h"
#include "eventlist.h"

#include "app.h"
#include "file.h"
#include "memmanager.h"
#include "camerarig.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "cutscene.h"
#include "textparse.h"
#include "soundmanager.h"

// Unit 0x47cc30 - 0x47e130. Static initialisers: 0x47cc30/0x47cc40 (2 pi, from maths.h),
// 0x47cc50/0x47cc60 (NoName), 0x47cc70/0x47cc80, 0x47cca0/0x47ccb0.

// cEventList's statics (0x572f28 token, 0x572f84 - 0x572f90 buffer / cursor / end / time) are defined in
// cutscene.cpp: PS2 Scripted Event List.cpp, and the PC .bss block of that unit (gtu1).

// FUNCTION: LEGORACERS2 0x47ccd0
void cEventList::__NewEvent(cEvent* p_event)
{
	m_events[m_numEvents] = p_event;
	m_numEvents++;
}

// FUNCTION: LEGORACERS2 0x47cd00
void cEventList::Build()
{
	cFile file(m_name.m_name, tFileRead, 0);
	int size = file.Size();
	cEventList::m_pBuffer = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size, "cEventList::Build - temp mem buffer");
	file.Read(cEventList::m_pBuffer, size, 1);
	cEventList::m_pEnd = cEventList::m_pBuffer + size - 1;
	cEventList::m_pCurrent = cEventList::m_pBuffer;
	cEventList::m_TimeStamp = 0.0f;
	cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);

	while (cEventList::m_Keyword[0]) {
		switch (ValueForKey(1)) {
		case 0:
			KeywordGlobal();
			break;
		case 1:
			KeywordTime();
			break;
		case 2:
			KeywordSound();
			break;
		case 5:
			KeywordCinematic();
			break;
		case 4:
			KeywordActor();
			break;
		case 3:
			KeywordSubtitle();
			break;
		default:
			FUN_00479030();
			break;
		case 0x1b:
			KeywordYesNo();
			break;
		case 0x1d:
			KeywordEffect();
			break;
		case 0x22:
			KeywordSpinner();
			break;
		case 0x25:
			KeywordMobile();
			break;
		case 0x26:
			KeywordJibber();
			break;
		case 0x28:
			KeywordRenderSleep();
			break;
		case 0x29:
			KeywordSparkyMenu();
			break;
		}

		cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
	}

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(cEventList::m_pBuffer);
}

// FUNCTION: LEGORACERS2 0x47cee0
int cEventList::FUN_0047cee0()
{
	cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
	return strcmp(cEventList::m_Keyword, "$end") != 0;
}

// FUNCTION: LEGORACERS2 0x47cf50
cObject* cEventList::GetObject(int p_flag)
{
	cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
	return cObject::GetcObject(String24(cEventList::m_Keyword), p_flag, 0);
}

// FUNCTION: LEGORACERS2 0x47cfa0
float cEventList::GetFloat()
{
	cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
	return atof(cEventList::m_Keyword);
}

// FUNCTION: LEGORACERS2 0x47cfd0
int cEventList::GetInt()
{
	cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
	return atoi(cEventList::m_Keyword);
}

// FUNCTION: LEGORACERS2 0x47d000
int cEventList::GetValue(int p_table)
{
	cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
	return ValueForKey(p_table);
}

// FUNCTION: LEGORACERS2 0x47d040
void cEventList::GetVector(float* p_out)
{
	p_out[0] = GetFloat();
	p_out[1] = GetFloat();
	p_out[2] = GetFloat();
}

// FUNCTION: LEGORACERS2 0x47d070
int cEventList::GetActor()
{
	int id = ValueForKey(5);
	int i = 0;
	int count = m_actorCount;

	if (0 < count) {
		int* mode = &m_actors->m_mode;
		do {
			if (*mode != id) {
				i++;
				mode += sizeof(cScriptActor) / 4;
			}
			else {
				return i;
			}
		} while (i < count);
	}

	return -1;
}

// FUNCTION: LEGORACERS2 0x47d0b0
float cEventList::GetNextEventTime(float p_time, int p_type) const
{
	int i = 0;
	int count = m_numEvents;
	int* event;

	if (0 < count) {
		cEvent* const* slot = m_events;
		for (; i < count; i++, slot++) {
			event = (int*) *slot;
			if (event[1] == p_type && *(float*) &event[2] > p_time) {
				goto found;
			}
		}
	}

	return m_endTime;

found:
	return *(float*) &event[2];
}

// FUNCTION: LEGORACERS2 0x47d100
void cEventList::KeywordActor()
{
	int actor = GetInt();

	while (FUN_0047cee0()) {
		switch (ValueForKey(1)) {
		case 0x12: {
			sDesc0x4809e0 desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
			if (strcmp(cEventList::m_Keyword, "CB_IDLE") != 0) {
				desc.m_anim = String24(cEventList::m_Keyword);
			}
			else {
				desc.m_anim = String24("IDLE_LOOP");
			}

			desc.m_unk0x24 = GetFloat();
			desc.m_unk0x28 = GetFloat();
			__NewEvent(new cEvent0x4809e0(*(sEventDesc*) &desc));
			break;
		}
		default:
			FUN_00479030();
			break;
		case 0x17: {
			sDesc0x480a70 desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			desc.m_unk0x0c = GetValue(4);
			desc.m_unk0x10 = GetFloat();
			if (actor != 0) {
				desc.m_actor->SetFaceTexturesRequired();
			}

			__NewEvent(new cEvent0x480a70(*(sEventDesc*) &desc));
			break;
		}
		case 0x19: {
			sDesc0x480ae0 desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			desc.m_obj = GetObject(1);
			__NewEvent(new cEvent0x480ae0((sEventDesc&) desc));
			break;
		}
		case 0x1a: {
			sDesc0x480ae0 desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			desc.m_obj = GetObject(1);
			__NewEvent(new cEvent0x480b50((sEventDesc&) desc));
			break;
		}
		case 0x24: {
			sDesc0x480ba0 desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			cObject* obj = GetObject(1);
			if (obj) {
				desc.m_pos = (Vector*) ((char*) obj + 0x58);
			}
			else {
				desc.m_pos = 0;
			}

			GetVector(&desc.m_unk0x10.m_x);
			__NewEvent(new cEvent0x480ba0((sEventDesc&) desc));
			break;
		}
		}
	}
}

// FUNCTION: LEGORACERS2 0x47d420
void cEventList::KeywordCinematic()
{
	sDesc0x480440 desc;
	((sEventDesc*) &desc)->FUN_00480440();
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_list = this;

	while (FUN_0047cee0()) {
		switch (ValueForKey(1)) {
		case 6: {
			desc.m_unk0x08 = GetValue(3);
			int firstActor = (int) GetObject(0);
			if (!firstActor) {
				firstActor = GetActor();
			}
			desc.m_unk0x14 = firstActor;

			if (desc.m_unk0x08 != 4) {
				int secondActor = (int) GetObject(0);
				if (!secondActor) {
					secondActor = GetActor();
				}
				desc.m_unk0x18 = secondActor;
			}
			break;
		}
		case 7:
			desc.m_unk0x0c = GetValue(2);
			if (desc.m_unk0x0c == 6 || desc.m_unk0x0c == 8) {
				desc.m_unk0x10 = GetFloat();
			}
			break;
		case 8:
			desc.m_unk0x1c = GetFloat();
			break;
		case 0x23:
			desc.m_unk0x48 = GetFloat();
			break;
		case 0xb:
			desc.m_unk0x20 = 9;
			GetVector(&desc.m_unk0x24.m_x);
			break;
		case 0xc:
			GetVector(&desc.m_unk0x30.m_x);
			break;
		case 0xd:
			GetVector(&desc.m_unk0x3c.m_x);
			break;
		default:
			FUN_00479030();
			break;
		}
	}

	if (FUN_inline_AbsBits(-desc.m_unk0x30.m_x) <= 0.0001f && FUN_inline_AbsBits(-desc.m_unk0x30.m_y) <= 0.0001f
		&& FUN_inline_AbsBits(-desc.m_unk0x30.m_z) <= 0.0001f) {
		desc.m_unk0x30 = desc.m_unk0x24;
	}

	__NewEvent(new cEvent0x480480((sEventDesc&) desc));
}

// FUNCTION: LEGORACERS2 0x47d650
void cEventList::KeywordGlobal()
{
	while (FUN_0047cee0()) {
		switch (ValueForKey(1)) {
		case 0x18:
			cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 1, 1, 1);
			m_unk0xac0 = String24(cEventList::m_Keyword);
			break;
		case 8:
			m_endTime = GetFloat();
			break;
		case 9: {
			m_unk0x9e8 = 1;
			m_unk0x9d4 = (sCutscenePlaced*) GetObject(1);
			Matrix matrix;
			matrix = m_unk0x9d4->m_rot;
			float x = matrix.m_m[0][2];
			m_unk0x9d8.m_x = x;
			float y = matrix.m_m[1][2];
			m_unk0x9d8.m_y = y;
			float z = matrix.m_m[2][2];
			m_unk0x9d8.m_z = z;
			break;
		}
		case 10:
			m_unk0x9ec = 1;
			m_unk0x9e4 = (sCutscenePlaced*) GetObject(1);
			break;
		case 0x11: {
			cObject* obj = GetObject(0);
			m_actors[m_actorCount].SetSkeleton((cSkeleton*) (void*) obj);
			if (!obj) {
				m_actors[m_actorCount].m_mode = ValueForKey(5);
			}

			cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
			if (strcmp(cEventList::m_Keyword, "CB_IDLE") != 0) {
				m_actors[m_actorCount].m_nameA = String24(cEventList::m_Keyword);
			}
			else {
				m_actors[m_actorCount].m_nameA = String24("IDLE_LOOP");
			}

			m_actorCount++;
			break;
		}
		case 0x13:
			KeywordSetSound();
			break;
		case 0x1c:
			m_unk0x9f0 = 1;
			break;
		case 0x21:
			m_unk0xad8 = GetValue(6);
			break;
		case 0x27:
			m_unk0x9c8 = 0;
			break;
		case 0xe:
			m_validTriggerObject = (int) GetObject(0);
			if (!m_validTriggerObject) {
				m_validTriggerObject = GetActor();
			}
			break;
		case 0x2a:
			m_unk0xadc = GetInt();
			break;
		case 0x2b:
			m_unk0x9cc = 0;
			break;
		default:
			FUN_00479030();
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x47d8e0
void cEventList::KeywordSetSound()
{
	sCutsceneSlot* entry = &m_sounds[m_soundCount++];
	cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
	entry->m_name = String24(cEventList::m_Keyword);

	while (FUN_0047cee0()) {
		switch (ValueForKey(1)) {
		case 0x14:
			cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 1, 1, 1);
			entry->m_file = sFileName(cEventList::m_Keyword);
			break;
		case 0x15:
			entry->m_looped = 1;
			break;
		case 0x16: {
			cObject* obj = GetObject(0);
			entry->m_obj = obj ? obj : (cObject*) this;
			entry->m_hasObj = obj != 0;
			break;
		}
		default:
			FUN_00479030();
			break;
		}
	}

	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	sInitSoundEffect desc(entry->m_name, entry->m_file, String24(g_unk0x553888));
	desc.m_unk0xd8 = entry->m_hasObj;
	desc.m_unk0xf0 = entry->m_looped;
	sound->SfxAddSound(&desc, entry->m_obj, 0);
	entry->m_sound = sound->SfxGetSound(entry->m_obj, &entry->m_name);
}

// FUNCTION: LEGORACERS2 0x47db60
void cEventList::KeywordSound()
{
	sDesc0x480400 desc;
	cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
	String24 name(cEventList::m_Keyword);

	int i = 0;
	sCutsceneSlot* entry = m_sounds;

	if (0 < m_soundCount) {
		do {
			if (name.FUN_inline_Equals(&entry->m_name)) {
				desc.m_time = cEventList::m_TimeStamp;
				desc.m_list = this;
				desc.m_index = i;
				__NewEvent(new cEvent0x480400((sEventDesc*) &desc));
				return;
			}

			i++;
			entry++;
		} while (i < m_soundCount);
	}
}

// FUNCTION: LEGORACERS2 0x47dc30
void cEventList::KeywordSubtitle()
{
	sDesc0x480880 desc;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_list = this;
	desc.m_unk0x08 = GetValue(0);
	cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
	desc.m_name = String24(cEventList::m_Keyword);
	desc.m_unk0x24 = GetFloat();
	__NewEvent(new cEvent0x480880((sEventDesc&) desc));
}

// FUNCTION: LEGORACERS2 0x47dce0
void cEventList::KeywordTime()
{
	cEventList::m_TimeStamp = GetFloat();
}

// FUNCTION: LEGORACERS2 0x47dcf0
void cEventList::KeywordYesNo()
{
	sDesc0x480c10 desc;
	desc.m_list = this;
	desc.m_time = cEventList::m_TimeStamp;
	__NewEvent(new cEvent0x480c10((sEventDesc&) desc));
}

// FUNCTION: LEGORACERS2 0x47dd40
void cEventList::KeywordEffect()
{
	switch (GetValue(1)) {
	case 0x1e:
		KeywordFade();
		break;
	case 0x1f:
		KeywordShake();
		break;
	case 0x20:
		KeywordSmoke();
		break;
	}
}

// FUNCTION: LEGORACERS2 0x47dd70
void cEventList::KeywordFade()
{
	sDesc0x480c50 desc;
	desc.m_list = this;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_unk0x08 = GetValue(7);
	__NewEvent(new cEvent0x480c50((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47ddd0
void cEventList::KeywordShake()
{
	sDesc0x480c10 desc;
	desc.m_list = this;
	desc.m_time = cEventList::m_TimeStamp;
	__NewEvent(new cEvent0x480ca0((sEventDesc&) desc));
}

// FUNCTION: LEGORACERS2 0x47de20
void cEventList::KeywordSmoke()
{
	sDesc0x480e50 desc;
	desc.m_list = this;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_unk0x08 = (int) GetObject(1);
	__NewEvent(new cEvent0x480f40((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47de80
void cEventList::KeywordSpinner()
{
	sDesc0x480cf0 desc;
	desc.m_list = this;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_obj = GetObject(1);
	desc.m_unk0x0c = GetFloat();
	__NewEvent(new cEvent0x480cf0((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47dee0
void cEventList::KeywordMobile()
{
	cObject* obj = GetObject(1);

	while (FUN_0047cee0()) {
		cEvent* ev;

		switch (ValueForKey(1)) {
		default:
			FUN_00479030();
			continue;
		case 0x1e: {
			sDesc0x480fd0 desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_obj = obj;
			desc.m_unk0x0c = GetInt();
			ev = new cEvent0x480fd0((sEventDesc*) &desc);
			break;
		}
		case 0x1a: {
			sDesc0x480d40 desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_unk0x08 = GetInt();
			desc.m_obj = obj;
			desc.m_obj2 = GetObject(1);
			desc.m_unk0x14 = GetInt();
			desc.m_unk0x18 = GetFloat();
			ev = new cEvent0x480d40((sEventDesc*) &desc);
			break;
		}
		case 0x19: {
			sDesc0x480dc0 desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_obj = obj;
			desc.m_obj2 = GetObject(1);
			ev = new cEvent0x480dc0((sEventDesc*) &desc);
			break;
		}
		}

		__NewEvent(ev);
	}
}

// FUNCTION: LEGORACERS2 0x47e020
void cEventList::KeywordJibber()
{
	sDesc0x480e50 desc;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_list = this;
	desc.m_unk0x08 = GetValue(8);
	__NewEvent(new cEvent0x480e50((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47e080
void cEventList::KeywordRenderSleep()
{
	sDesc0x480e90 desc;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_list = this;
	desc.m_obj = GetObject(1);
	desc.m_unk0x0c = GetInt();
	__NewEvent(new cEvent0x480e90((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47e0e0
void cEventList::KeywordSparkyMenu()
{
	sDesc0x480c10 desc;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_list = this;
	__NewEvent(new cEvent0x480f90((sEventDesc&) desc));
}

// Empty on PC (no PS2 call at these points: a debug hook compiled out); shared with the other empty functions.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cEventList::FUN_00479030()
{
}
