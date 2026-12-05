#ifndef CUTSCENE_H
#define CUTSCENE_H

#include "gmglobals.h"
#include "objectlist.h"
#include "memmanager.h"
#include "overlay.h"
#include "objflags.h"
#include "unk554470.h"
#include "unk5544a8.h"
#include "event.h"
#include "animmaster.h"
#include "foyerhotspot.h"
#include "unk5331f0.h"
#include "splinelinker.h"

// Unit 0x47ee30 - 0x480360: a game object (type category 7, 0xae0 bytes) that owns a time line of
// up to 256 events (sorted by time), a set of up to 8 named slots with sound handles, an array of
// 12 sub-objects and two overlay objects, and switches between four states (1 - 4). It looks like
// a cutscene / intro sequence player; the name and all member names are guesses. A global list
// (0x572e1c, count 0x572f80) holds the instances by name (0x47f820 finds or creates one).

class cCutsceneTarget;

// Four ints cleared from the last to the first (0xa2c - 0xa38 of cEventList).
struct sCutsceneZero4 {
	sCutsceneZero4() { FUN_inline_Clear(); }

	// The clear as a member: its stores then may alias the caller's own member stores for the scheduler, which is
	// the order the original has in 0x480060 (vc6_scheduling.md 7.5).
	void FUN_inline_Clear()
	{
		m_i[3] = 0;
		m_i[2] = 0;
		m_i[1] = 0;
		m_i[0] = 0;
	}

	int m_i[4];
};

// One named sound of the script, 0xa8 bytes (eventlist.cpp KeywordSetSound fills it in).
// SIZE 0xa8
struct sCutsceneSlot {
	sCutsceneSlot() : m_looped(0) {}

	String24 m_name;     // 0x00
	sFileName m_file;   // 0x18
	cObject* m_obj;     // 0x98 the object the sound is attached to (the event list itself if none)
	int m_hasObj;       // 0x9c
	int m_looped;       // 0xa0
	cSoundVoice* m_sound; // 0xa4 from the sound manager's slot 0x44
};

// The state object at 0x554470: cUnk0x554470 (unk554470.h).

// Something with a position (0x58) and a rotation (0x64).
struct sCutscenePlaced {
	char m_unk0x00[0x58];
	Vector m_pos; // 0x58
	Quaternion m_rot; // 0x64
};

// Sub-object at 0x58 of the camera-like object (not decompiled); slot 0x20 sets the position,
// slot 0x24 the rotation.
class cCutsceneNodeInner {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20(Vector* p_pos);
	virtual void VTable0x24(Quaternion* p_rot);
};

class cCutsceneNode : public cObject {
public:
	cCutsceneNodeInner m_inner; // 0x58
};

// g_unk0x554490: cUnk0x554490 (bonusgame.h). g_unk0x55447c: cFoyerManager (foyerhotspot.h).

// g_unk0x572b58: camerarig.h.
extern const float g_unk0x5332d8;
extern const float g_unk0x5332dc;
extern const float g_unk0x5332e0;
extern const float g_unk0x5332e4;
extern const float g_unk0x533338;


// g_unk0x5544a0: cSecondaryEffectsManager (sUnk0x5544a0, stubs_g6.h); its m_unk0x58 is the cEffectScreenFades.

// Overlay object (0xc0 bytes) held at 0xa1c / 0xa20; constructed from a static description.
class cUnk0x4d6b00 : public cObject {
public:
	cUnk0x4d6b00(sObjectDesc* p_desc);
	// = cSplineLinker (splinelinker.h, engine)
	void SetDistOffsetReal(float p_a) { ((cSplineLinker*) this)->SetDistOffsetReal(p_a); }
	void StartMotion(int p_a, int p_b, int p_c, float p_d)
	{
		((cSplineLinker*) this)->StartMotion((cSplineObject*) p_a, (cGeneralStatic*) p_b, p_c, p_d);
	}
	void StopMotion() { ((cSplineLinker*) this)->StopMotion(); }
};

// Instance: cCinematicDirector (cinematicmanager.h). FUN_0047e360: cTriggerManager (unk5331f0.h).

// Per-player data in the array at gpRaceData (0x344 bytes each; sEventPlayerRec, stubs_g6.h).
typedef sEventPlayerRec sUnk0x53e3c0Player;
inline sUnk0x53e3c0Player* FUN_inline_Players() { return (sUnk0x53e3c0Player*) gpRaceData; }

// Flag helpers FUN_inline_SetFlag / FUN_inline_ClearFlag: objflags.h.

// cUnk0x554480 (g_unk0x554480, the game manager): bonusgame.h.

// cUnk0x5544a8: unk5544a8.h.

extern const float g_unk0x52f2f0;
extern int g_unk0x572f94;

// An object with an animation state holder at 0x1e4 (the model of the target; not decompiled).
class cCutsceneModel : public cObject {
public:
	char m_unk0x58[0x1e4 - 0x58];
	cAnimMaster* m_unk0x1e4; // 0x1e4
};

class cCutsceneTargetPart {
public:
	char m_unk0x00[0x64];
	cCutsceneModel* m_unk0x64; // 0x64
};

// The object the cutscene is attached to (not decompiled; a vehicle-like object, with the
// player index at 0x58). Only the parts used here are declared.
class cCutsceneTarget : public cObject {
public:
	virtual int VTable0x50();
	virtual Vector* VTable0x54();                  // position
	virtual Quaternion* VTable0x58();                  // rotation
	virtual void VTable0x5c(Vector* p_pos, int p_flag);
	virtual void VTable0x60(Quaternion* p_rot, int p_flag);
	virtual void VTable0x64();
	virtual void VTable0x68();
	virtual void VTable0x6c();
	virtual void VTable0x70();
	virtual void VTable0x74(int p_a);

	// The AI object's methods (cLegoRacer 0x4483b0 - 0x44b0d0, cBonusAIObject 0x447190; not merged yet).
	void FreezePlayer(int p_a) { ((cUnk0xe0*) this)->FreezePlayer(p_a); }
	void SetModeDriving(); // cBonusAIObject's (unk447190.h; inline in cutscene.cpp)
	void SetModeStanding(); // likewise
	void BeginCutScene(); // cLegoRacer's (aisupervisor.h; inline in cutscene.cpp)
	void EndCutScene(); // likewise
	void SetIgnoreControllerInputs(int p_a) { ((cUnk0xe0*) this)->SetIgnoreControllerInputs(p_a); }

	int m_unk0x58;        // 0x58 player index
	char m_unk0x5c[8];
	int m_unk0x64;        // 0x64
	char m_unk0x68[0x40];
	int m_unk0xa8;        // 0xa8
	int m_unk0xac;        // 0xac
	char m_unk0xb0[0x2c];
	int m_unk0xdc;        // 0xdc
	char m_unk0xe0[0x108];
	cCutsceneNode* m_unk0x1e8;  // 0x1e8
	char m_unk0x1ec[8];
	cCutsceneTargetPart* m_unk0x1f4; // 0x1f4
};

// SIZE 0xae0
// VTABLE: LEGORACERS2 0x5332e8
class cEventList : public cObject {
public:
	cEventList(sFileName* p_name); // 0x47efa0
	~cEventList();                 // 0x47f0a0

	void InitialiseObject();          // 0x47f0b0 slot 4: initialise
	int UpdateObject(float p_time); // VTable0x18: 0x47f420 slot 6: update by state
	void ShutDownObject();          // 0x47f330 slot 7: shut down

	int ProcessStateActive(float p_time);
	int ProcessStateYesNo(float p_time);
	int ProcessStateSparkyMenu(float p_time);
	void FlushPositionEvents();
	void ExecutePendingEvents();
	void Activate(cCutsceneTarget* p_target, int p_a);
	void DeActivate();
	void Start();
	void End();
	void UpdateActors(float p_time);
	void StartSound(int p_slot);
	void ProcessFastForward(float* p_time);
	void SetSpeed(float p_speed);
	void EnterYesNoState();
	void EnterSparkyMenuState();
	void StartSplineLinker(int p_i, int p_a, int p_b, int p_c, float p_f);
	cObject* GetActorSkeleton(int p_i);
	int IsRunning();
	unsigned int FUN_004801e0();
	int HasValidTriggerObject();
	void PushEvents(float p_after, float p_delta);
	void StretchEvents(float p_from, float p_to, float p_new);
	int FindEventWithTime(float p_time);

	// The script parser (eventkeywords.cpp: unit 0x47ca60; eventlist.cpp: unit 0x47cc30).
	int ValueForKey(int p_table); // keyword lookup in a table (unit 0x47ca60)

	void FUN_00479030(); // the empty cGameManager function (eventlist.h)

	void __NewEvent(cEvent* p_event); // add an event
	void Build();                       // Build
	int FUN_0047cee0();                 // read a token, true unless it is "$end"
	cObject* GetObject(int p_flag);  // read a token, find the object of that name
	float GetFloat();               // read a float
	int GetInt();                 // read an int
	int GetValue(int p_table);      // read a token, look it up
	void GetVector(float* p_out);    // read three floats
	int GetActor();                 // actor index by the actor keyword table
	float GetNextEventTime(float p_time, int p_a);
	void KeywordActor();
	void FUN_0047d420();
	void KeywordGlobal();
	void KeywordSetSound();
	void KeywordJibber();
	void KeywordRenderSleep();
	void FUN_0047dce0();
	void FUN_0047dcf0();
	void FUN_0047dd40();
	void FUN_0047dd70();
	void FUN_0047ddd0();
	void FUN_0047de20();
	void FUN_0047de80();
	void FUN_0047dee0();
	void FUN_0047e020();
	void FUN_0047e080();
	void KeywordSparkyMenu();

	int m_state;                      // 0x58
	int m_unk0x5c;                    // 0x5c
	cCutsceneTarget* m_unk0x60;       // 0x60
	int m_unk0x64;                    // 0x64
	int m_unk0x68;                    // 0x68 an object (by name), else an actor index
	cScriptActor* m_actors;           // 0x6c array of 12
	int m_actorCount;                 // 0x70
	sCutsceneSlot m_sounds[8];        // 0x74
	int m_soundCount;                 // 0x5b4
	cEvent* m_events[0x100];  // 0x5b8
	int m_numEvents;                  // 0x9b8
	int m_nextEvent;                  // 0x9bc
	float m_endTime;                  // 0x9c0
	float m_time;                     // 0x9c4
	int m_unk0x9c8;                   // 0x9c8
	int m_unk0x9cc;                   // 0x9cc
	int m_unk0x9d0;                   // 0x9d0
	sCutscenePlaced* m_unk0x9d4;      // 0x9d4
	Vector m_unk0x9d8;                // 0x9d8
	sCutscenePlaced* m_unk0x9e4;      // 0x9e4
	int m_unk0x9e8;                   // 0x9e8
	int m_unk0x9ec;                   // 0x9ec
	int m_unk0x9f0;                   // 0x9f0
	Vector m_unk0x9f4;                 // 0x9f4
	Quaternion m_unk0xa00;                 // 0xa00
	int m_unk0xa10;                   // 0xa10
	float m_unk0xa14;                 // 0xa14
	float m_unk0xa18;                 // 0xa18
	cUnk0x4d6b00* m_overlays[2];      // 0xa1c
	float m_unk0xa24[2];              // 0xa24
	sCutsceneZero4 m_unk0xa2c;        // 0xa2c
	int m_unk0xa3c;                   // 0xa3c
	sFileName m_name;                 // 0xa40
	String24 m_unk0xac0;               // 0xac0
	int m_unk0xad8;                   // 0xad8
	int m_unk0xadc;                   // 0xadc
};

extern cEventList* g_cutTable[]; // 0x572e1c
extern int g_unk0x572f80;          // count

cEventList* FUN_0047f820(const char* p_name);
void FUN_0047f910(const char* p_name);
void OnFootHack(cCutsceneTarget* p_target);
cEventList* FUN_0047f990(const char* p_name);

#endif // CUTSCENE_H
