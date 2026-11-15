#ifndef CINEMATICMANAGER_H
#define CINEMATICMANAGER_H

#include "cinematiccamera.h"

// Interface the manager uses to ask the game about the cinematic slots (unit 0x45c230, see
// cinecontroller.cpp). The name is unknown; slots 1 and 2 are empty (shared 0x479030).
// VTABLE: LEGORACERS2 0x532488
class cCineController {
public:
	cCineController(); // 0x45c330
	virtual ~cCineController() {}
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual int VTable0x0c();
	virtual int VTable0x10(int p_slot);
	virtual int VTable0x14(int p_slot, int p_count, void* p_entries);

	int m_unk0x04; // 0x04
};

// Object a slot controls; only the float at +0x1a4 is used.
class cCineSlotObject : public cObject {
public:
	char m_unk0x58[0x1a4 - 0x58];
	float m_unk0x1a4; // 0x1a4
};

// Passing the value through a float parameter makes the copy use the FPU.
inline void FUN_inline_SetUnk0x1a4(cCineSlotObject* p_object, float p_value)
{
	p_object->m_unk0x1a4 = p_value;
}

// A candidate cinematic (0x5c bytes). Its constructor is in a later unit; g_unk0x56fa28 is the
// default value.
struct sCineEntry {
	sCineEntry(); // 0x45c660

	int m_unk0x00;                // 0x00 mode
	int m_unk0x04;                // 0x04 priority
	int m_unk0x08;                // 0x08
	char m_unk0x0c[0x14 - 0x0c];  // 0x0c
	int m_unk0x14;                // 0x14
	char m_unk0x18[0x34 - 0x18];  // 0x18
	int m_unk0x34;                // 0x34
	char m_unk0x38[0x48 - 0x38];  // 0x38
	cUnk0x45dc40* m_unk0x48;      // 0x48
	char m_unk0x4c[0x50 - 0x4c];  // 0x4c
	cCinematicCamera* m_unk0x50;  // 0x50
	float m_unk0x54;              // 0x54
	float m_unk0x58;              // 0x58
};

extern sCineEntry g_unk0x56fa28;

// One of the four cinematic slots, 0x100 bytes. Its methods are in a later unit.
struct sCineSlot {
	sCineSlot();  // 0x45c6b0
	~sCineSlot(); // 0x479030
	void FUN_0045ca30();
	int FUN_0045cab0(int p_arg);

	int m_unk0x00;                // 0x00 mode
	cCineSlotObject* m_unk0x04;   // 0x04
	int m_unk0x08;                // 0x08
	float m_unk0x0c;              // 0x0c
	char m_unk0x10[0x1c - 0x10];  // 0x10
	sCineEntry m_entry;           // 0x1c
	char m_unk0x78[0x8c - 0x78];  // 0x78
	float m_unk0x8c;              // 0x8c
	int m_unk0x90;                // 0x90
	char m_unk0x94[0x100 - 0x94]; // 0x94
};

// State of the manager (0xc20 bytes).
struct sCineState {
	void FUN_0045bb90();
	void FUN_0045bfb0();
	void FUN_0045c010(int p_slot);
	int FUN_0045bda0(int p_slot, sCineEntry* p_entry);
	int FUN_0045bdd0(sCineEntry* p_entry);
	void FUN_0045c100(int p_slot);
	void FUN_0045c160(sCineEntry* p_entry);
	int FUN_0045c1d0(float p_value);

	cCineController* m_unk0x000;       // 0x000
	sCineSlot m_slots[4];              // 0x004
	int m_slotCount;                   // 0x404
	cCinematicCamera* m_cameras[0x40]; // 0x408
	int m_cameraCount;                 // 0x508
	char m_unk0x50c[0x610 - 0x50c];    // 0x50c
	sCineEntry m_entries[16];          // 0x610
	sCineEntry* m_sorted[16];          // 0xbd0
	int m_sortedCount;                 // 0xc10
	int m_unk0xc14;                    // 0xc14
	int m_unk0xc18;                    // 0xc18
	int m_unk0xc1c;                    // 0xc1c
};

// Manager of the race cinematics, 0x5c bytes.
// VTABLE: LEGORACERS2 0x53241c
class cCinematicManager : public cObject {
public:
	cCinematicManager();
	~cCinematicManager();
	virtual void FUN_004a2f10();
	virtual void FUN_004a2fe0();

	static cCinematicManager* FUN_0045ba20();
	static void FUN_0045ba70();
	void FUN_0045bb60(cCinematicCamera* p_camera);
	void FUN_0045bc10(int p_slot, int p_mode);
	void FUN_0045bca0(int p_slot, float p_value);
	void FUN_0045bcc0(int p_slot, sCineEntry* p_entry);
	int FUN_0045bcf0(int p_arg);
	int FUN_0045c210(int p_slot);

	sCineState* m_unk0x58; // 0x58
};

extern const float g_unk0x5322e8;
extern cCineController* g_unk0x56fb34;
#include "gmglobals.h" // g_unk0x5544dc

#endif // CINEMATICMANAGER_H
