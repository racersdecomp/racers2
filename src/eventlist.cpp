// This unit's 0.25 constant and its inverse (g_unk0x5331e0 / g_unk0x572b94 below) are gamestatics.h's copies.
#define LR2_UNIT_QUARTER g_unk0x5331e0
#define LR2_UNIT_INVQUARTER g_unk0x572b94

#include "maths.h"
#include "gamestatics.h"
#include "eventlist.h"

#include "app.h"
#include "file.h"
#include "memmanager.h"
#include "camerarig.h"

inline void sActorEntry::SetSkeleton(cObject* p_obj)
{
	((cScriptActor*) this)->SetSkeleton((sCamOwner*) (void*) p_obj);
}

inline void sActorEntry::FUN_0047c270()
{
	((cScriptActor*) this)->FUN_0047c270();
}

#include <math.h>
#include <stdlib.h>
#include <string.h>

// Unit 0x47cc30 - 0x47e130. Static initialisers: 0x47cc30/0x47cc40 (2 pi, from maths.h),
// 0x47cc50/0x47cc60 (g_noName), 0x47cc70/0x47cc80, 0x47cca0/0x47ccb0.

// GLOBAL: LEGORACERS2 0x5331e0
const float g_unk0x5331e0 = 0.25f;

// GLOBAL: LEGORACERS2 0x572b94
float g_unk0x572b94 = 1.0f / g_unk0x5331e0;

// GLOBAL: LEGORACERS2 0x572f28
char g_unk0x572f28[0x40]; // 0x572f68 is the next unit's g_noName

// GLOBAL: LEGORACERS2 0x572f84
char* g_unk0x572f84;

// GLOBAL: LEGORACERS2 0x572f88
char* g_unk0x572f88;

// GLOBAL: LEGORACERS2 0x572f8c
char* g_unk0x572f8c;

// GLOBAL: LEGORACERS2 0x572f90
float g_unk0x572f90;

// FUNCTION: LEGORACERS2 0x47ccd0
void cEventList::FUN_0047ccd0(cEvent* p_event)
{
	m_events[m_eventCount] = p_event;
	m_eventCount++;
}

// FUNCTION: LEGORACERS2 0x47cd00
void cEventList::Build()
{
	cFile file(m_file.m_name, 0, 0);
	int size = file.FUN_004a22c0();
	g_unk0x572f84 = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size, "cEventList::Build - temp mem buffer");
	file.FUN_004a2290(g_unk0x572f84, size, 1);
	g_unk0x572f8c = g_unk0x572f84 + size - 1;
	g_unk0x572f88 = g_unk0x572f84;
	g_unk0x572f90 = 0.0f;
	FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 0, 1, 1);

	while (g_unk0x572f28[0]) {
		switch (ValueForKey(1)) {
		case 0:
			KeywordGlobal();
			break;
		case 1:
			FUN_0047dce0();
			break;
		case 2:
			KeywordJibber();
			break;
		case 5:
			FUN_0047d420();
			break;
		case 4:
			KeywordActor();
			break;
		case 3:
			KeywordRenderSleep();
			break;
		default:
			FUN_00479030();
			break;
		case 0x1b:
			FUN_0047dcf0();
			break;
		case 0x1d:
			FUN_0047dd40();
			break;
		case 0x22:
			FUN_0047de80();
			break;
		case 0x25:
			FUN_0047dee0();
			break;
		case 0x26:
			FUN_0047e020();
			break;
		case 0x28:
			FUN_0047e080();
			break;
		case 0x29:
			KeywordSparkyMenu();
			break;
		}

		FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 0, 1, 1);
	}

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->Free(g_unk0x572f84);
}

// FUNCTION: LEGORACERS2 0x47cee0
int cEventList::FUN_0047cee0()
{
	FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 0, 1, 1);
	return strcmp(g_unk0x572f28, "$end") != 0;
}

// FUNCTION: LEGORACERS2 0x47cf50
cObject* cEventList::FUN_0047cf50(int p_flag)
{
	FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 0, 1, 1);
	return FUN_004a37f0(&String24(g_unk0x572f28), p_flag, 0);
}

// FUNCTION: LEGORACERS2 0x47cfa0
float cEventList::FUN_0047cfa0()
{
	FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 0, 1, 1);
	return atof(g_unk0x572f28);
}

// FUNCTION: LEGORACERS2 0x47cfd0
int cEventList::FUN_0047cfd0()
{
	FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 0, 1, 1);
	return atoi(g_unk0x572f28);
}

// FUNCTION: LEGORACERS2 0x47d000
int cEventList::FUN_0047d000(int p_table)
{
	FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 0, 1, 1);
	return ValueForKey(p_table);
}

// FUNCTION: LEGORACERS2 0x47d040
void cEventList::FUN_0047d040(float* p_out)
{
	p_out[0] = FUN_0047cfa0();
	p_out[1] = FUN_0047cfa0();
	p_out[2] = FUN_0047cfa0();
}

// FUNCTION: LEGORACERS2 0x47d070
int cEventList::FUN_0047d070()
{
	int id = ValueForKey(5);
	int i = 0;
	int count = m_actorCount;

	if (0 < count) {
		int* p = &m_actors->m_id;
		do {
			if (*p != id) {
				i++;
				p += sizeof(sActorEntry) / 4;
			}
			else {
				return i;
			}
		} while (i < count);
	}

	return -1;
}

// FUNCTION: LEGORACERS2 0x47d0b0
float cEventList::GetNextEventTime(float p_time, int p_a)
{
	int i = 0;
	int count = m_eventCount;
	int* ev;

	if (0 < count) {
		cEvent** p = m_events;
		for (; i < count; i++, p++) {
			ev = (int*) *p;
			if (ev[1] == p_a && *(float*) &ev[2] > p_time) {
				goto found;
			}
		}
	}

	return m_unk0x9c0;

found:
	return *(float*) &ev[2];
}

// FUNCTION: LEGORACERS2 0x47d100
void cEventList::KeywordActor()
{
	int actor = FUN_0047cfd0();

	while (FUN_0047cee0()) {
		switch (ValueForKey(1)) {
		case 0x12: {
			sDesc0x4809e0 desc;
			desc.m_time = g_unk0x572f90;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 0, 1, 1);
			if (strcmp(g_unk0x572f28, "CB_IDLE") != 0) {
				desc.m_anim = String24(g_unk0x572f28);
			}
			else {
				desc.m_anim = String24("IDLE_LOOP");
			}

			desc.m_unk0x24 = FUN_0047cfa0();
			desc.m_unk0x28 = FUN_0047cfa0();
			FUN_0047ccd0(new cEvent0x4809e0((sEventDesc*) &desc));
			break;
		}
		default:
			FUN_00479030();
			break;
		case 0x17: {
			sDesc0x480a70 desc;
			desc.m_time = g_unk0x572f90;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			desc.m_unk0x0c = FUN_0047d000(4);
			desc.m_unk0x10 = FUN_0047cfa0();
			if (actor != 0) {
				desc.m_actor->FUN_0047c270();
			}

			FUN_0047ccd0(new cEvent0x480a70((sEventDesc*) &desc));
			break;
		}
		case 0x19: {
			sDesc0x480ae0 desc;
			desc.m_time = g_unk0x572f90;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			desc.m_obj = FUN_0047cf50(1);
			FUN_0047ccd0(new cEvent0x480ae0((sEventDesc*) &desc));
			break;
		}
		case 0x1a: {
			sDesc0x480ae0 desc;
			desc.m_time = g_unk0x572f90;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			desc.m_obj = FUN_0047cf50(1);
			FUN_0047ccd0(new cEvent0x480b50((sEventDesc*) &desc));
			break;
		}
		case 0x24: {
			sDesc0x480ba0 desc;
			desc.m_time = g_unk0x572f90;
			desc.m_list = this;
			desc.m_actor = &m_actors[actor];
			cObject* obj = FUN_0047cf50(1);
			if (obj) {
				desc.m_pos = (Vector*) ((char*) obj + 0x58);
			}
			else {
				desc.m_pos = 0;
			}

			FUN_0047d040(&desc.m_unk0x10.m_x);
			FUN_0047ccd0(new cEvent0x480ba0((sEventDesc*) &desc));
			break;
		}
		}
	}
}

// The absolute value through an unsigned copy of the bits (menulist.h's shape; model.h's
// FUN_inline_Abs masks in place and keeps the mask in a register across the three tests).
static inline float FUN_inline_AbsBitsEv(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x47d420
void cEventList::FUN_0047d420()
{
	sDesc0x480440 desc;
	((sEventDesc*) &desc)->FUN_00480440();
	desc.m_time = g_unk0x572f90;
	desc.m_list = this;

	while (FUN_0047cee0()) {
		switch (ValueForKey(1)) {
		case 6: {
			desc.m_unk0x08 = FUN_0047d000(3);
			int a = (int) FUN_0047cf50(0);
			if (!a) {
				a = FUN_0047d070();
			}
			desc.m_unk0x14 = a;

			if (desc.m_unk0x08 != 4) {
				int b = (int) FUN_0047cf50(0);
				if (!b) {
					b = FUN_0047d070();
				}
				desc.m_unk0x18 = b;
			}
			break;
		}
		case 7:
			desc.m_unk0x0c = FUN_0047d000(2);
			if (desc.m_unk0x0c == 6 || desc.m_unk0x0c == 8) {
				desc.m_unk0x10 = FUN_0047cfa0();
			}
			break;
		case 8:
			desc.m_unk0x1c = FUN_0047cfa0();
			break;
		case 0x23:
			desc.m_unk0x48 = FUN_0047cfa0();
			break;
		case 0xb:
			desc.m_unk0x20 = 9;
			FUN_0047d040(&desc.m_unk0x24.m_x);
			break;
		case 0xc:
			FUN_0047d040(&desc.m_unk0x30.m_x);
			break;
		case 0xd:
			FUN_0047d040(&desc.m_unk0x3c.m_x);
			break;
		default:
			FUN_00479030();
			break;
		}
	}

	if (FUN_inline_AbsBitsEv(-desc.m_unk0x30.m_x) <= 0.0001f && FUN_inline_AbsBitsEv(-desc.m_unk0x30.m_y) <= 0.0001f
		&& FUN_inline_AbsBitsEv(-desc.m_unk0x30.m_z) <= 0.0001f) {
		desc.m_unk0x30 = desc.m_unk0x24;
	}

	FUN_0047ccd0(new cEvent0x480480((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47d650
void cEventList::KeywordGlobal()
{
	while (FUN_0047cee0()) {
		switch (ValueForKey(1)) {
		case 0x18:
			FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 1, 1, 1);
			m_unk0xac0 = String24(g_unk0x572f28);
			break;
		case 8:
			m_unk0x9c0 = FUN_0047cfa0();
			break;
		case 9: {
			m_unk0x9e8 = 1;
			m_unk0x9d4 = FUN_0047cf50(1);
			sMatrix33 m;
			m.FUN_004a4d30((sQuat*) ((char*) m_unk0x9d4 + 0x64));
			float x = m.m_m[0][2];
			m_unk0x9d8.m_x = x;
			float y = m.m_m[1][2];
			m_unk0x9d8.m_y = y;
			float z = m.m_m[2][2];
			m_unk0x9d8.m_z = z;
			break;
		}
		case 10:
			m_unk0x9ec = 1;
			m_unk0x9e4 = FUN_0047cf50(1);
			break;
		case 0x11: {
			cObject* obj = FUN_0047cf50(0);
			m_actors[m_actorCount].SetSkeleton(obj);
			if (!obj) {
				m_actors[m_actorCount].m_id = ValueForKey(5);
			}

			FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 0, 1, 1);
			if (strcmp(g_unk0x572f28, "CB_IDLE") != 0) {
				m_actors[m_actorCount].m_anim = String24(g_unk0x572f28);
			}
			else {
				m_actors[m_actorCount].m_anim = String24("IDLE_LOOP");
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
			m_unk0xad8 = FUN_0047d000(6);
			break;
		case 0x27:
			m_unk0x9c8 = 0;
			break;
		case 0xe:
			m_unk0x68 = FUN_0047cf50(0);
			if (!m_unk0x68) {
				m_unk0x68 = (cObject*) FUN_0047d070();
			}
			break;
		case 0x2a:
			m_unk0xadc = FUN_0047cfd0();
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
	sSoundEntry* entry = &m_sounds[m_soundCount++];
	FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 0, 1, 1);
	entry->m_name = String24(g_unk0x572f28);

	while (FUN_0047cee0()) {
		switch (ValueForKey(1)) {
		case 0x14:
			FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 1, 1, 1);
			entry->m_file = sFileName(g_unk0x572f28);
			break;
		case 0x15:
			entry->m_looped = 1;
			break;
		case 0x16: {
			cObject* obj = FUN_0047cf50(0);
			entry->m_obj = obj ? obj : (cObject*) this;
			entry->m_hasObj = obj != 0;
			break;
		}
		default:
			FUN_00479030();
			break;
		}
	}

	cUnk0x4af2f0* sound = FUN_004af2f0(1);
	sSoundDesc desc(entry->m_name, entry->m_file, String24(g_unk0x553888));
	desc.m_unk0xd8 = entry->m_hasObj;
	desc.m_unk0xf0 = entry->m_looped;
	sound->VTable0x34(&desc, (cObject*) entry->m_obj, 0);
	entry->m_handle = (int) sound->VTable0x44((cObject*) entry->m_obj, &entry->m_name);
}

// FUNCTION: LEGORACERS2 0x47db60
void cEventList::KeywordJibber()
{
	sDesc0x480400 desc;
	FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 0, 1, 1);
	String24 name(g_unk0x572f28);

	int i = 0;
	sSoundEntry* entry = m_sounds;

	if (0 < m_soundCount) {
		do {
			if (name.FUN_inline_Equals(&entry->m_name)) {
				desc.m_time = g_unk0x572f90;
				desc.m_list = this;
				desc.m_index = i;
				FUN_0047ccd0(new cEvent0x480400((sEventDesc*) &desc));
				return;
			}

			i++;
			entry++;
		} while (i < m_soundCount);
	}
}

// FUNCTION: LEGORACERS2 0x47dc30
void cEventList::KeywordRenderSleep()
{
	sDesc0x480880 desc;
	desc.m_time = g_unk0x572f90;
	desc.m_list = this;
	desc.m_unk0x08 = FUN_0047d000(0);
	FUN_0045de20(&g_unk0x572f88, g_unk0x572f8c, g_unk0x572f28, 0, 1, 1);
	desc.m_name = String24(g_unk0x572f28);
	desc.m_unk0x24 = FUN_0047cfa0();
	FUN_0047ccd0(new cEvent0x480880((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47dce0
void cEventList::FUN_0047dce0()
{
	g_unk0x572f90 = FUN_0047cfa0();
}

// FUNCTION: LEGORACERS2 0x47dcf0
void cEventList::FUN_0047dcf0()
{
	sDesc0x480c10 desc;
	desc.m_list = this;
	desc.m_time = g_unk0x572f90;
	FUN_0047ccd0(new cEvent0x480c10((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47dd40
void cEventList::FUN_0047dd40()
{
	switch (FUN_0047d000(1)) {
	case 0x1e:
		FUN_0047dd70();
		break;
	case 0x1f:
		FUN_0047ddd0();
		break;
	case 0x20:
		FUN_0047de20();
		break;
	}
}

// FUNCTION: LEGORACERS2 0x47dd70
void cEventList::FUN_0047dd70()
{
	sDesc0x480c50 desc;
	desc.m_list = this;
	desc.m_time = g_unk0x572f90;
	desc.m_unk0x08 = FUN_0047d000(7);
	FUN_0047ccd0(new cEvent0x480c50((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47ddd0
void cEventList::FUN_0047ddd0()
{
	sDesc0x480c10 desc;
	desc.m_list = this;
	desc.m_time = g_unk0x572f90;
	FUN_0047ccd0(new cEvent0x480ca0((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47de20
void cEventList::FUN_0047de20()
{
	sDesc0x480e50 desc;
	desc.m_list = this;
	desc.m_time = g_unk0x572f90;
	desc.m_unk0x08 = (int) FUN_0047cf50(1);
	FUN_0047ccd0(new cEvent0x480f40((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47de80
void cEventList::FUN_0047de80()
{
	sDesc0x480cf0 desc;
	desc.m_list = this;
	desc.m_time = g_unk0x572f90;
	desc.m_obj = FUN_0047cf50(1);
	desc.m_unk0x0c = FUN_0047cfa0();
	FUN_0047ccd0(new cEvent0x480cf0((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47dee0
void cEventList::FUN_0047dee0()
{
	cObject* obj = FUN_0047cf50(1);

	while (FUN_0047cee0()) {
		cEvent* ev;

		switch (ValueForKey(1)) {
		default:
			FUN_00479030();
			continue;
		case 0x1e: {
			sDesc0x480fd0 desc;
			desc.m_time = g_unk0x572f90;
			desc.m_list = this;
			desc.m_obj = obj;
			desc.m_unk0x0c = FUN_0047cfd0();
			ev = new cEvent0x480fd0((sEventDesc*) &desc);
			break;
		}
		case 0x1a: {
			sDesc0x480d40 desc;
			desc.m_time = g_unk0x572f90;
			desc.m_list = this;
			desc.m_unk0x08 = FUN_0047cfd0();
			desc.m_obj = obj;
			desc.m_obj2 = FUN_0047cf50(1);
			desc.m_unk0x14 = FUN_0047cfd0();
			desc.m_unk0x18 = FUN_0047cfa0();
			ev = new cEvent0x480d40((sEventDesc*) &desc);
			break;
		}
		case 0x19: {
			sDesc0x480dc0 desc;
			desc.m_time = g_unk0x572f90;
			desc.m_list = this;
			desc.m_obj = obj;
			desc.m_obj2 = FUN_0047cf50(1);
			ev = new cEvent0x480dc0((sEventDesc*) &desc);
			break;
		}
		}

		FUN_0047ccd0(ev);
	}
}

// FUNCTION: LEGORACERS2 0x47e020
void cEventList::FUN_0047e020()
{
	sDesc0x480e50 desc;
	desc.m_time = g_unk0x572f90;
	desc.m_list = this;
	desc.m_unk0x08 = FUN_0047d000(8);
	FUN_0047ccd0(new cEvent0x480e50((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47e080
void cEventList::FUN_0047e080()
{
	sDesc0x480e90 desc;
	desc.m_time = g_unk0x572f90;
	desc.m_list = this;
	desc.m_obj = FUN_0047cf50(1);
	desc.m_unk0x0c = FUN_0047cfd0();
	FUN_0047ccd0(new cEvent0x480e90((sEventDesc*) &desc));
}

// FUNCTION: LEGORACERS2 0x47e0e0
void cEventList::KeywordSparkyMenu()
{
	sDesc0x480c10 desc;
	desc.m_time = g_unk0x572f90;
	desc.m_list = this;
	FUN_0047ccd0(new cEvent0x480f90((sEventDesc*) &desc));
}
