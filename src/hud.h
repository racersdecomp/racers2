#ifndef HUD_H
#define HUD_H

#include "generalmobile.h"
#include "objectlist.h"
#include "modelinstance.h"
#include "model.h"

// In-race heads-up display (0x42dd50 - 0x4334a0): the HUD object (strings "HUD %d", "%d/%d"), the
// HUD manager that creates one HUD per player ("HUD 0", "HUD 1") and the 3D arrow object. All class
// names are guesses.

class cHudArrow;
class cHudManager;

// The sprite / texture table global at 0x554488. Not decompiled yet.
class cUnk0x554488 {
public:
	void FUN_00434b20(void* p_owner);
};
extern cUnk0x554488* g_unk0x554488;
void FUN_004c1050(int p_handle);

// 2D text object of the front-end / HUD text system (arrays of 17 of them are in cHud). Not
// decompiled yet; the functions below are declared in the order of their addresses.
class cHudText {
public:
	void FUN_004b3b10(int p_a, int p_b, int p_c);
	void FUN_004b3b70(const char* p_text, int p_len, int p_flag);
	void FUN_004b3920();
	void FUN_004b3d40(const float* p_pos, int p_color);
	void FUN_004b3e10(int p_a);
	void FUN_004b3e40(int p_font);
	void FUN_004b3e50(float p_scale);
	void FUN_004b3980(void* p_a, int p_b, int p_c);

	char m_unk0x00[0x238]; // 0x00
	int m_unk0x238;        // 0x238
};

// 2D sprite object (arrays of 59 of them are in cHud). Not decompiled yet.
class cHudSprite {
public:
	void FUN_004b2e00();
	void FUN_004b2e20(int p_visible);

	char m_unk0x00[0x50]; // 0x00
	int m_unk0x50;        // 0x50
};

int FUN_00432e00(int p_a);

// 3D arrow object ("%s CPArrow"), a cUnk0x5308d0 (generalmobile.h) with a particle / effect handle.
// SIZE 0x194
// VTABLE: LEGORACERS2 0x530830 cObject
// VTABLE: LEGORACERS2 0x5307e0 cMobileBody
class cHudArrow : public cUnk0x5308d0 {
public:
	cHudArrow(cTypeId p_type, sGeneralMobileDesc* p_desc); // 0x42f140

	void FUN_004a2f10();  // 0x433160
	void FUN_004a2fe0();  // 0x4332b0
	void FUN_004aa790();   // 0x4332d0
	void FUN_00433400(int p_a);

	int m_unk0x18c; // 0x18c
	int m_unk0x190; // 0x190
};

// The HUD object, one per player. SIZE 0x208.
// VTABLE: LEGORACERS2 0x530788
class cHud : public cObject {
public:
	cHud(sObjectDesc* p_desc); // 0x42dfa0
	~cHud();                   // 0x42e060, deleting destructor 0x42e040

	void FUN_004a2f10();          // 0x42e070: build the HUD (4289 bytes)
	int VTable0x18(float p_time); // 0x430300: update (1145 bytes)
	void FUN_004a2fe0();          // 0x42f3f0: shut down
	virtual int VTable0x50() { return sizeof(*this); } // 0x4472f0 (shared with another class of size 0x208)

	void FUN_0042f490(cObject* p_car); // 0x42f490: attach to a car
	void FUN_0042f600();               // 0x42f600
	void FUN_004302c0(int p_value);    // 0x4302c0
	void FUN_00430090();               // 0x430090: show the lap / position text of all three players
	void FUN_004307a0();               // 0x4307a0
	int FUN_004309c0();                // 0x4309c0
	void FUN_00430ad0();               // 0x430ad0
	void FUN_00430b80();               // 0x430b80
	void FUN_00430bf0(float p_time);   // 0x430bf0
	void FUN_00430d20();               // 0x430d20
	void FUN_00430ee0();               // 0x430ee0
	void FUN_00430f60();               // 0x430f60
	void FUN_004310a0();               // 0x4310a0
	void FUN_00431f10();               // 0x431f10
	void FUN_004321f0();               // 0x4321f0
	void FUN_00432d90();               // 0x432d90

	int m_unk0x58;              // 0x58 HUD type: 7 = hidden?
	int m_unk0x5c;              // 0x5c
	class cHudManager* m_manager; // 0x60
	cObject* m_unk0x64;         // 0x64 the car this HUD follows
	int m_unk0x68;              // 0x68
	cObject* m_unk0x6c;         // 0x6c
	cHudText* m_texts[0x11];    // 0x70
	cHudSprite* m_sprites[0x3b]; // 0xb4
	cHudArrow* m_arrow;         // 0x1a0
	int m_unk0x1a4;             // 0x1a4
	int m_unk0x1a8;             // 0x1a8
	int m_unk0x1ac[3];          // 0x1ac
	int m_unk0x1b8;             // 0x1b8
	float m_unk0x1bc;           // 0x1bc
	float m_unk0x1c0;           // 0x1c0
	float m_unk0x1c4;           // 0x1c4
	int m_unk0x1c8;             // 0x1c8
	int m_unk0x1cc;             // 0x1cc
	int m_unk0x1d0;            // 0x1d0
	int m_unk0x1d4[4];          // 0x1d4
	int m_unk0x1e4;             // 0x1e4
	int m_unk0x1e8[3];          // 0x1e8
	float m_unk0x1f4;           // 0x1f4
	float m_unk0x1f8;           // 0x1f8
	cSoundVoice* m_unk0x1fc;    // 0x1fc sound playing for this HUD
	float m_unk0x200;           // 0x200
	float m_unk0x204;           // 0x204
};

// The HUD manager, creates one cHud per player ("HUD %d"). SIZE 0x3f4.
// VTABLE: LEGORACERS2 0x530940
class cHudManager : public cObject {
public:
	cHudManager(sObjectDesc* p_desc); // 0x432e40
	~cHudManager();                   // 0x432eb0, deleting destructor 0x432e90

	void FUN_004a2f10(); // 0x432ec0: create the HUDs
	void FUN_004a2fe0(); // 0x433000
	// FUNCTION: LEGORACERS2 0x432e80
	virtual int VTable0x50() { return sizeof(*this); }

	void FUN_00433050(cObject* p_car); // 0x433050: attach the first HUD of type 7 to a car
	void FUN_00433090();               // 0x433090
	void FUN_004330c0(cObject* p_car, int p_flag); // 0x4330c0
	void FUN_00433130();               // 0x433130

	cHud* m_huds[2];         // 0x58
	int m_count;             // 0x60
	char m_unk0x64[0x36c];   // 0x64 layout table of the HUD (FUN_0042dd40 gives the entry)
	void* m_unk0x3d0;        // 0x3d0
	char m_unk0x3d4[0x20];   // 0x3d4
};

#endif // HUD_H
