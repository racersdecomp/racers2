#include "speedconv.h"
#include "maths.h"
#include "gamestatics.h"
#include "eventlist.h"
#include "posobject.h"

#include "app.h"
#include "file.h"
#include "memmanager.h"
#include "camerarig.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "cutscene.h"
#include "event.h"
#include "foyer.h"
#include "textparse.h"
#include "soundmanager.h"

// Unit 0x47cc30 - 0x47e130. Static initialisers: 0x47cc30/0x47cc40 (2 pi, from maths.h),
// 0x47cc50/0x47cc60 (NoName), 0x47cc70/0x47cc80, 0x47cca0/0x47ccb0.

// cEventList's statics (0x572f28 token, 0x572f84 - 0x572f90 buffer / cursor / end / time) are defined in
// cutscene.cpp: PS2 Scripted Event List.cpp, and the PC .bss block of that unit (gtu1).

// FUNCTION: LEGORACERS2 0x47ccd0
void cEventList::__NewEvent(cScriptedEvent* p_event)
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
		switch (ValueForKey(tEventTableKeyword)) {
		case tEventKeywordGlobal:
			KeywordGlobal();
			break;
		case tEventKeywordTime:
			KeywordTime();
			break;
		case tEventKeywordSound:
			KeywordSound();
			break;
		case tEventKeywordCinematic:
			KeywordCinematic();
			break;
		case tEventKeywordActor:
			KeywordActor();
			break;
		case tEventKeywordSubtitle:
			KeywordSubtitle();
			break;
		default:
			FUN_00479030();
			break;
		case tEventKeywordYesNo:
			KeywordYesNo();
			break;
		case tEventKeywordEffect:
			KeywordEffect();
			break;
		case tEventKeywordSpinner:
			KeywordSpinner();
			break;
		case tEventKeywordMobile:
			KeywordMobile();
			break;
		case tEventKeywordJibber:
			KeywordJibber();
			break;
		case tEventKeywordRenderSleep:
			KeywordRenderSleep();
			break;
		case tEventKeywordSparkyMenu:
			KeywordSparkyMenu();
			break;
		}

		cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
	}

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(cEventList::m_pBuffer);
}

// FUNCTION: LEGORACERS2 0x47cee0
int cEventList::GetSecondaryKeyword()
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
	int id = ValueForKey(tEventTableActor);
	int i = 0;
	int count = m_actorCount;

	if (0 < count) {
		do {
			if (m_actors[i].m_mode != id) {
				i++;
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
	cScriptedEvent* event;

	if (0 < count) {
		cScriptedEvent* const* slot = m_events;
		for (; i < count; i++, slot++) {
			event = *slot;
			if (event->m_type == p_type && event->m_time > p_time) {
				goto found;
			}
		}
	}

	return m_endTime;

found:
	return event->m_time;
}

// FUNCTION: LEGORACERS2 0x47d100
void cEventList::KeywordActor()
{
	int actor = GetInt();

	while (GetSecondaryKeyword()) {
		switch (ValueForKey(tEventTableKeyword)) {
		case tEventKeywordAnimation: {
			sInitAnimationEvent desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
			if (strcmp(cEventList::m_Keyword, "CB_IDLE") != 0) {
				desc.m_name = String24(cEventList::m_Keyword);
			}
			else {
				desc.m_name = String24("IDLE_LOOP");
			}

			desc.m_duration = GetFloat();
			desc.m_speed = GetFloat();
			__NewEvent(new cAnimationEvent(desc));
			break;
		}
		default:
			FUN_00479030();
			break;
		case tEventKeywordExpression: {
			sInitExpressionEvent desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			desc.m_expression = GetValue(tEventTableExpression);
			desc.m_length = GetFloat();
			if (actor != 0) {
				desc.m_actor->SetFaceTexturesRequired();
			}

			__NewEvent(new cExpressionEvent(desc));
			break;
		}
		case tEventKeywordPosition: {
			sInitActorPositionEvent desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			desc.m_marker = (cFoyerStartPos*) GetObject(1);
			__NewEvent(new cActorPositionEvent(desc));
			break;
		}
		case tEventKeywordMotion: {
			sInitActorMotionEvent desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			desc.m_spline = (cSpline*) GetObject(1);
			__NewEvent(new cActorMotionEvent(desc));
			break;
		}
		case tEventKeywordLinkTo: {
			sInitActorLinkEvent desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			desc.m_mobile = (cGeneralMobile*) GetObject(1);
			GetVector(&desc.m_offset.m_x);
			__NewEvent(new cActorLinkEvent(desc));
			break;
		}
		}
	}
}

// FUNCTION: LEGORACERS2 0x47d420
void cEventList::KeywordCinematic()
{
	sInitCinematicEvent desc;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_list = this;

	while (GetSecondaryKeyword()) {
		switch (ValueForKey(tEventTableKeyword)) {
		case tEventKeywordShot: {
			desc.m_kind = GetValue(tEventTableShot);
			int firstActor = (int) GetObject(0);
			if (!firstActor) {
				firstActor = GetActor();
			}
			desc.m_firstObject = firstActor;

			if (desc.m_kind != tShotObjectStatic) {
				int secondActor = (int) GetObject(0);
				if (!secondActor) {
					secondActor = GetActor();
				}
				desc.m_secondObject = secondActor;
			}
			break;
		}
		case tEventKeywordZoom:
			desc.m_zoomMode = GetValue(tEventTableZoom);
			if (desc.m_zoomMode == tEventZoomValue || desc.m_zoomMode == tEventZoomCustomSize) {
				desc.m_zoomValue = GetFloat();
			}
			break;
		case tEventKeywordLength:
			desc.m_maxDuration = GetFloat();
			break;
		case tEventKeywordTracking:
			desc.m_trackingRate = GetFloat();
			break;
		case tEventKeywordStartRelative:
			desc.m_startMode = tShotStartRelative;
			GetVector(&desc.m_startOffset.m_x);
			break;
		case tEventKeywordEndRelative:
			GetVector(&desc.m_endOffset.m_x);
			break;
		case tEventKeywordTargetOffset:
			GetVector(&desc.m_offset.m_x);
			break;
		default:
			FUN_00479030();
			break;
		}
	}

	if (AbsBits(-desc.m_endOffset.m_x) <= 0.0001f && AbsBits(-desc.m_endOffset.m_y) <= 0.0001f
		&& AbsBits(-desc.m_endOffset.m_z) <= 0.0001f) {
		desc.m_endOffset = desc.m_startOffset;
	}

	__NewEvent(new cCinematicEvent(desc));
}

// FUNCTION: LEGORACERS2 0x47d650
void cEventList::KeywordGlobal()
{
	while (GetSecondaryKeyword()) {
		switch (ValueForKey(tEventTableKeyword)) {
		case tEventKeywordName:
			cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 1, 1, 1);
			m_unk0xac0 = String24(cEventList::m_Keyword);
			break;
		case tEventKeywordLength:
			m_endTime = GetFloat();
			break;
		case tEventKeywordCarPosition: {
			m_hasCarPosition = 1;
			m_carPosition = (cFoyerStartPos*) GetObject(1);
			Matrix matrix;
			matrix = m_carPosition->m_rot;
			float x = matrix.m_m[0][2];
			m_carDirection.m_x = x;
			float y = matrix.m_m[1][2];
			m_carDirection.m_y = y;
			float z = matrix.m_m[2][2];
			m_carDirection.m_z = z;
			break;
		}
		case tEventKeywordFigPosition:
			m_hasFigPosition = 1;
			m_figPosition = (cFoyerStartPos*) GetObject(1);
			break;
		case tEventKeywordSetActor: {
			cObject* obj = GetObject(0);
			m_actors[m_actorCount].SetSkeleton((cSkeleton*) (void*) obj);
			if (!obj) {
				m_actors[m_actorCount].m_mode = ValueForKey(tEventTableActor);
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
		case tEventKeywordSetSound:
			KeywordSetSound();
			break;
		case tEventKeywordSavePositions:
			m_unk0x9f0 = 1;
			break;
		case tEventKeywordStory:
			m_unk0xad8 = GetValue(tEventTableStory);
			break;
		case tEventKeywordNoCancel:
			m_unk0x9c8 = 0;
			break;
		case tEventKeywordTrigger:
			m_validTriggerObject = (int) GetObject(0);
			if (!m_validTriggerObject) {
				m_validTriggerObject = GetActor();
			}
			break;
		case tEventKeywordHotspot:
			m_unk0xadc = GetInt();
			break;
		case tEventKeywordDontFade:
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

	while (GetSecondaryKeyword()) {
		switch (ValueForKey(tEventTableKeyword)) {
		case tEventKeywordSample:
			cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 1, 1, 1);
			entry->m_file = sFileName(cEventList::m_Keyword);
			break;
		case tEventKeywordLooped:
			entry->m_looped = 1;
			break;
		case tEventKeywordBindTo: {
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
	sInitSoundEffect desc(entry->m_name, entry->m_file, String24(g_emptyName));
	desc.m_positional = entry->m_hasObj;
	desc.m_looped = entry->m_looped;
	sound->SfxAddSound(&desc, entry->m_obj, 0);
	entry->m_sound = sound->SfxGetSound(entry->m_obj, &entry->m_name);
}

// FUNCTION: LEGORACERS2 0x47db60
void cEventList::KeywordSound()
{
	sInitSoundEvent desc;
	cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
	String24 name(cEventList::m_Keyword);

	int i = 0;
	sCutsceneSlot* entry = m_sounds;

	if (0 < m_soundCount) {
		do {
			if (name == entry->m_name) {
				desc.m_time = cEventList::m_TimeStamp;
				desc.m_list = this;
				desc.m_soundIndex = i;
				__NewEvent(new cSoundEvent(desc));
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
	sInitTextBoxEvent desc;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_list = this;
	desc.m_speaker = GetValue(tEventTableSpeaker);
	cAsciiParser::GetNextString(cEventList::m_pCurrent, cEventList::m_pEnd, cEventList::m_Keyword, 0, 1, 1);
	desc.m_name = String24(cEventList::m_Keyword);
	desc.m_duration = GetFloat();
	__NewEvent(new cTextBoxEvent(desc));
}

// FUNCTION: LEGORACERS2 0x47dce0
void cEventList::KeywordTime()
{
	cEventList::m_TimeStamp = GetFloat();
}

// FUNCTION: LEGORACERS2 0x47dcf0
void cEventList::KeywordYesNo()
{
	sInitScriptedEvent desc;
	desc.m_list = this;
	desc.m_time = cEventList::m_TimeStamp;
	__NewEvent(new cYesNoEvent(desc));
}

// FUNCTION: LEGORACERS2 0x47dd40
void cEventList::KeywordEffect()
{
	switch (GetValue(tEventTableKeyword)) {
	case tEventKeywordFade:
		KeywordFade();
		break;
	case tEventKeywordShake:
		KeywordShake();
		break;
	case tEventKeywordSmoke:
		KeywordSmoke();
		break;
	}
}

// FUNCTION: LEGORACERS2 0x47dd70
void cEventList::KeywordFade()
{
	sInitScreenFadeEvent desc;
	desc.m_list = this;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_fadeDirection = GetValue(tEventTableFade);
	__NewEvent(new cScreenFadeEvent(desc));
}

// FUNCTION: LEGORACERS2 0x47ddd0
void cEventList::KeywordShake()
{
	sInitScriptedEvent desc;
	desc.m_list = this;
	desc.m_time = cEventList::m_TimeStamp;
	__NewEvent(new cCameraShakeEvent(desc));
}

// FUNCTION: LEGORACERS2 0x47de20
void cEventList::KeywordSmoke()
{
	sInitSmokeEvent desc;
	desc.m_list = this;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_marker = (cFoyerStartPos*) GetObject(1);
	__NewEvent(new cSmokeEvent(desc));
}

// FUNCTION: LEGORACERS2 0x47de80
void cEventList::KeywordSpinner()
{
	sInitSpinnerEvent desc;
	desc.m_list = this;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_spinner = (cSpinner*) GetObject(1);
	desc.m_speed = GetFloat();
	__NewEvent(new cSpinnerEvent(desc));
}

// FUNCTION: LEGORACERS2 0x47dee0
void cEventList::KeywordMobile()
{
	cObject* obj = GetObject(1);

	while (GetSecondaryKeyword()) {
		cScriptedEvent* ev;

		switch (ValueForKey(tEventTableKeyword)) {
		default:
			FUN_00479030();
			continue;
		case tEventKeywordFade: {
			sInitMobileFadeEvent desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_object = obj;
			desc.m_fading = GetInt();
			ev = new cMobileFadeEvent(desc);
			break;
		}
		case tEventKeywordMotion: {
			sInitMobileMotionEvent desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_linker = GetInt();
			desc.m_mobile = (cGeneralMobile*) obj;
			desc.m_spline = (cSpline*) GetObject(1);
			desc.m_flag = GetInt();
			desc.m_duration = GetFloat();
			ev = new cMobileMotionEvent(desc);
			break;
		}
		case tEventKeywordPosition: {
			sInitMobilePositionEvent desc;
			desc.m_time = cEventList::m_TimeStamp;
			desc.m_list = this;
			desc.m_mobile = (cGeneralMobile*) obj;
			desc.m_marker = (cFoyerStartPos*) GetObject(1);
			ev = new cMobilePositionEvent(desc);
			break;
		}
		}

		__NewEvent(ev);
	}
}

// FUNCTION: LEGORACERS2 0x47e020
void cEventList::KeywordJibber()
{
	sInitJibberEvent desc;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_list = this;
	desc.m_jibber = GetValue(tEventTableJibber);
	__NewEvent(new cJibberEvent(desc));
}

// FUNCTION: LEGORACERS2 0x47e080
void cEventList::KeywordRenderSleep()
{
	sInitRenderSleepEvent desc;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_list = this;
	desc.m_object = GetObject(1);
	desc.m_renderSleep = GetInt();
	__NewEvent(new cRenderSleepEvent(desc));
}

// FUNCTION: LEGORACERS2 0x47e0e0
void cEventList::KeywordSparkyMenu()
{
	sInitScriptedEvent desc;
	desc.m_time = cEventList::m_TimeStamp;
	desc.m_list = this;
	__NewEvent(new cSparkyMenuEvent(desc));
}

// Empty on PC (no PS2 call at these points: a debug hook compiled out); shared with the other empty functions.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cEventList::FUN_00479030()
{
}
