#ifndef SCRIPTTRIGGER_H
#define SCRIPTTRIGGER_H

#include "unk5331f0.h"
#include "startlights.h"

// Unit 0x47e7d0 - 0x47ee30: cScriptTrigger, a game object (type 11, size 0x188) that watches the
// player: when the player car (the object the FFSND singleton cUnk0x5331f0 points at) is inside
// the sphere (m_pos, radius) and presses a button, it starts the cutscene named by m_name1 (or
// m_name2) and shows the singleton's marker light above the cutscene's actor. Names of the members
// are guesses.

// Provisional declarations of what the unit calls in the cutscene unit (cutscene.h of the worker
// that owns 0x47ee30 - 0x480360).
class cCutscene {
public:
	int FUN_004801c0();
	cObject* FUN_004801e0();
	int FUN_00480200();
	void FUN_0047fa00(void* p_target, int p_a);

	char m_unk0x00[0xad8];
	int m_unk0xad8; // 0xad8
};
cCutscene* FUN_0047f820(const char* p_name);
void FUN_0047f910(const char* p_name);

// Something with a vtable whose slot 5 returns a position (the body at +0x58 of the player's
// +0x1e8 object, and the cUnk0x54 of an object).
class cPosSource {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual sVec3* VTable0x14();
};

// The object the singleton's +0x5c points at.
class cTriggerPlayerObj {
public:
	char m_unk0x00[0x58];
	cPosSource m_unk0x58;
};

class cTriggerPlayer {
public:
	char m_unk0x00[0x64];
	int m_unk0x64;                   // 0x64
	int m_unk0x68;                   // 0x68
	char m_unk0x6c[0x1e8 - 0x6c];
	cTriggerPlayerObj* m_unk0x1e8;   // 0x1e8
};

// The game state object at 0x554470 (only +0x58 is read here).
struct sUnk0x554470 {
	char m_unk0x00[0x58];
	int m_unk0x58; // 0x58 game mode, 9 = racing
};
extern sUnk0x554470* g_unk0x554470;
extern int g_unk0x572f94;

// The object at 0x554484 (FUN_004119b0): startlights.h.

// The renderer object at g_unk0x549dfc + 0x80; slot 0 draws a light.
class cLightRenderer {
public:
	virtual void VTable0x00(int p_a, int p_b, sUnk0x67a318Node* p_node, int p_c);
};

// g_unk0x549dfc seen as the class that owns the light renderer.
class cUnk0x549dfcExt {
public:
	int FUN_004bdf00(sVec3* p_pos) { return ((cUnk0x549dfcView*) this)->FUN_004bdf00(p_pos); } // (model.h)

	char m_unk0x00[0x80];
	cLightRenderer* m_unk0x80; // 0x80
};

// g_unk0x54a330 seen with the method that reads the buttons.
class cUnk0x54a330Ext {
public:
	void FUN_004b8250(cTriggerPlayer* p_player, void* p_out, int p_a, int p_b) // (controller.h)
	{
		((cUnk0x54a330*) this)->FUN_004b8250(p_player, (sControllerState*) p_out, p_a, p_b);
	}
};

// Description of a script trigger: the object description head, then the class-specific fields.
// SIZE 0x148
struct sScriptTriggerDesc {
	char m_head[0x34];
	sVec3 m_pos;         // 0x34
	float m_radius;      // 0x40
	sFileName m_name1;   // 0x44
	sFileName m_name2;   // 0xc4
	int m_unk0x144;      // 0x144
};

// SIZE 0x188
// VTABLE: LEGORACERS2 0x533260
class cScriptTrigger : public cObject {
public:
	cScriptTrigger(sScriptTriggerDesc* p_desc);

	void FUN_004a2f10();      // slot 4: look the cutscenes up
	int VTable0x18(float p_dt); // slot 6: update
	void FUN_004a2fe0();      // slot 7: release the cutscenes
	void FUN_004aa790();      // slot 12 (0x30): draw the marker light

	void FUN_0047ec70();

	sVec3 m_pos;              // 0x58
	float m_radiusSq;         // 0x64
	sFileName m_name1;        // 0x68
	cCutscene* m_cutscene1;   // 0xe8
	sFileName m_name2;        // 0xec
	cCutscene* m_cutscene2;   // 0x16c
	cCutscene* m_active;      // 0x170
	int m_state;              // 0x174 0 = waiting, 1 = running, 2 = cooling down
	int m_unk0x178;           // 0x178
	int m_unk0x17c;           // 0x17c
	float m_timer;            // 0x180
	int m_unk0x184;           // 0x184
};

// VTABLE: LEGORACERS2 0x5332b0
class cScriptTriggerFactory : public cObjectFactory {
public:
	cScriptTriggerFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // SCRIPTTRIGGER_H
