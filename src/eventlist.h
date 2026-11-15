#ifndef EVENTLIST_H
#define EVENTLIST_H

#include "objectlist.h"
#include "event.h"
#include "factoryrefs.h"
#include "soundmanager.h"
#include "model.h"

// Units 0x47ca60 - 0x47cc30 (the keyword lookup FUN_0047cb60) and 0x47cc30 - 0x47e130 (the rest):
// a reader for the cut-scene / cinematic script format ("$end", "$animation", "$actor", ...) that
// builds a list of events. The string "cEventList::Build" names the class. All other names are
// guesses.

class cEventList;

// Tokenizer (0x45de20, not in these units): reads the next token at *p_cursor into p_out.
void FUN_0045de20(char** p_cursor, char* p_end, char* p_out, int p_a, int p_b, int p_c);

// Reader state, shared by the functions of both units.
extern char g_unk0x572f28[0x5c]; // current token 
extern char* g_unk0x572f84; // script buffer
extern char* g_unk0x572f88; // read cursor
extern char* g_unk0x572f8c; // end of the buffer
extern float g_unk0x572f90; // current time

// FUN_inline_Abs (absolute value through the sign bit): model.h.

// cEvent and the full sEventDesc (0x4c) are the event unit's (event.h).

// Common head of the event descriptions that the event constructors take.
struct sEventDescHead {
	cEventList* m_list; // 0x00
	float m_time;       // 0x04
};

// One actor of the script, 0x94 bytes.
// SIZE 0x94
struct sActorEntry {
	// The actor entry is a cCameraRig (camerarig.h); these forward to it (inline in eventlist.cpp).
	inline void FUN_0047c260(cObject* p_obj);
	inline void FUN_0047c270();

	cObject* m_obj;        // 0x00
	int m_id;              // 0x04
	int m_unk0x08;         // 0x08
	sName24 m_anim;        // 0x0c
	int m_unk0x24;         // 0x24
	char m_unk0x28[0x6c];  // 0x28
};

// One sound of the script, 0xa8 bytes.
// SIZE 0xa8
struct sSoundEntry {
	sName24 m_name;     // 0x00
	sFileName m_file;   // 0x18
	void* m_obj;        // 0x98
	int m_hasObj;       // 0x9c
	int m_looped;       // 0xa0
	int m_handle;       // 0xa4
};

// The description handed to the sound manager (slot 0x34) by FUN_0047d8e0 is sSoundDesc (soundmanager.h).

// Event classes constructed by the parser (constructors at 0x480400 - 0x480fd0, not in these
// units). Placeholders with the right sizes.
struct sDesc0x480400 : sEventDescHead {
	int m_index; // 0x08
};
typedef cEvent0x53334c cEvent0x480400; // ctor 0x480400 (event.h)

struct sDesc0x480440 : sEventDescHead {
	// 0x480440 (sEventDesc::FUN_00480440) fills in the defaults.
	int m_unk0x08;        // 0x08
	int m_unk0x0c;        // 0x0c
	float m_unk0x10;      // 0x10
	int m_unk0x14;        // 0x14
	int m_unk0x18;        // 0x18
	float m_unk0x1c;      // 0x1c
	int m_unk0x20;        // 0x20
	sVec3 m_unk0x24;      // 0x24
	sVec3 m_unk0x30;      // 0x30
	sVec3 m_unk0x3c;      // 0x3c
	float m_unk0x48;      // 0x48
};
typedef cEvent0x53336c cEvent0x480480; // ctor 0x480480 (event.h)

struct sDesc0x480880 : sEventDescHead {
	int m_unk0x08;     // 0x08
	sName24 m_name;    // 0x0c
	float m_unk0x24;   // 0x24
};
typedef cEvent0x53337c cEvent0x480880; // ctor 0x480880 (event.h)

struct sDesc0x4809e0 : sEventDescHead {
	sActorEntry* m_actor; // 0x08
	sName24 m_anim;       // 0x0c
	float m_unk0x24;      // 0x24
	float m_unk0x28;      // 0x28
};
typedef cEvent0x53338c cEvent0x4809e0; // ctor 0x4809e0 (event.h)

struct sDesc0x480a70 : sEventDescHead {
	sActorEntry* m_actor; // 0x08
	int m_unk0x0c;        // 0x0c
	float m_unk0x10;      // 0x10
};
typedef cEvent0x53339c cEvent0x480a70; // ctor 0x480a70 (event.h)

struct sDesc0x480ae0 : sEventDescHead {
	sActorEntry* m_actor; // 0x08
	cObject* m_obj;       // 0x0c
};
typedef cEvent0x5333ac cEvent0x480ae0; // ctor 0x480ae0 (event.h)

typedef cEvent0x5333bc cEvent0x480b50; // ctor 0x480b50 (event.h)

struct sDesc0x480ba0 : sEventDescHead {
	sActorEntry* m_actor; // 0x08
	sVec3* m_pos;         // 0x0c
	sVec3 m_unk0x10;      // 0x10
};
typedef cEvent0x5333cc cEvent0x480ba0; // ctor 0x480ba0 (event.h)

struct sDesc0x480c10 : sEventDescHead {};
typedef cEvent0x5333dc cEvent0x480c10; // ctor 0x480c10 (event.h)

struct sDesc0x480c50 : sEventDescHead {
	int m_unk0x08; // 0x08
};
typedef cEvent0x5333ec cEvent0x480c50; // ctor 0x480c50 (event.h)

typedef cEvent0x5333fc cEvent0x480ca0; // ctor 0x480ca0 (event.h)

struct sDesc0x480cf0 : sEventDescHead {
	cObject* m_obj;  // 0x08
	float m_unk0x0c; // 0x0c
};
typedef cEvent0x53340c cEvent0x480cf0; // ctor 0x480cf0 (event.h)

struct sDesc0x480d40 : sEventDescHead {
	int m_unk0x08;     // 0x08
	cObject* m_obj;    // 0x0c
	cObject* m_obj2;   // 0x10
	int m_unk0x14;     // 0x14
	float m_unk0x18;   // 0x18
};
typedef cEvent0x53341c cEvent0x480d40; // ctor 0x480d40 (event.h)

struct sDesc0x480dc0 : sEventDescHead {
	cObject* m_obj;  // 0x08
	cObject* m_obj2; // 0x0c
};
typedef cEvent0x53342c cEvent0x480dc0; // ctor 0x480dc0 (event.h)

struct sDesc0x480e50 : sEventDescHead {
	int m_unk0x08; // 0x08
};
typedef cEvent0x53343c cEvent0x480e50; // ctor 0x480e50 (event.h)

struct sDesc0x480e90 : sEventDescHead {
	cObject* m_obj;  // 0x08
	int m_unk0x0c;   // 0x0c
};
typedef cEvent0x53344c cEvent0x480e90; // ctor 0x480e90 (event.h)

typedef cEvent0x53345c cEvent0x480f40; // ctor 0x480f40 (event.h)

typedef cEvent0x53346c cEvent0x480f90; // ctor 0x480f90 (event.h)

struct sDesc0x480fd0 : sEventDescHead {
	cObject* m_obj;  // 0x08
	int m_unk0x0c;   // 0x0c
};
typedef cEvent0x53347c cEvent0x480fd0; // ctor 0x480fd0 (event.h)

// The sound manager interface used by FUN_0047d8e0 (see cUnk0x4af2f0 in stubs.h).

// The reader. Methods are in address order; unit 0x47ca60 only has FUN_0047cb60.
// SIZE 0xae0
class cEventList {
public:
	int FUN_0047cb60(int p_table); // keyword lookup in a table (unit 0x47ca60)

	// 0x479030 is an empty function shared with cUnk0x5543f8 (see factoryrefs.h); it is called on
	// this object here.
	void FUN_00479030() { ((cUnk0x5543f8*) this)->FUN_00479030(); }

	void FUN_0047ccd0(cEvent* p_event); // add an event
	void FUN_0047cd00();                // Build
	int FUN_0047cee0();                 // read a token, true unless it is "$end"
	cObject* FUN_0047cf50(int p_flag);  // read a token, find the object of that name
	float FUN_0047cfa0();               // read a float
	int FUN_0047cfd0();                 // read an int
	int FUN_0047d000(int p_table);      // read a token, look it up
	void FUN_0047d040(float* p_out);    // read three floats
	int FUN_0047d070();                 // actor index by the actor keyword table
	float FUN_0047d0b0(float p_time, int p_a);
	void FUN_0047d100();
	void FUN_0047d420();
	void FUN_0047d650();
	void FUN_0047d8e0();
	void FUN_0047db60();
	void FUN_0047dc30();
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
	void FUN_0047e0e0();

	char m_unk0x00[0x68];      // 0x00
	cObject* m_unk0x68;        // 0x68
	sActorEntry* m_actors;     // 0x6c
	int m_actorCount;          // 0x70
	sSoundEntry m_sounds[8];   // 0x74
	int m_soundCount;          // 0x5b4
	cEvent* m_events[0x100];   // 0x5b8
	int m_eventCount;          // 0x9b8
	int m_unk0x9bc;            // 0x9bc
	float m_unk0x9c0;          // 0x9c0
	int m_unk0x9c4;            // 0x9c4
	int m_unk0x9c8;            // 0x9c8
	int m_unk0x9cc;            // 0x9cc
	int m_unk0x9d0;            // 0x9d0
	cObject* m_unk0x9d4;       // 0x9d4
	sVec3 m_unk0x9d8;          // 0x9d8
	cObject* m_unk0x9e4;       // 0x9e4
	int m_unk0x9e8;            // 0x9e8
	int m_unk0x9ec;            // 0x9ec
	int m_unk0x9f0;            // 0x9f0
	char m_unk0x9f4[0xa40 - 0x9f4]; // 0x9f4
	sFileName m_file;          // 0xa40
	sName24 m_unk0xac0;        // 0xac0
	int m_unk0xad8;            // 0xad8
	int m_unk0xadc;            // 0xadc
};

#endif // EVENTLIST_H
