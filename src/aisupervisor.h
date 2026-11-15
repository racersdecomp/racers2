#ifndef AISUPERVISOR_H
#define AISUPERVISOR_H

#include "aicommon.h"
#include "aiinput.h"
#include "objectlist.h"
#include "soundmanager.h"

class cGeneralMobile;
class cCheckPointSupervisor;

// Unit 0x4483b0 - 0x44b0d0: the abstract base of the AI driver objects (derived classes include
// the cBonusAIObject of 0x447190, vtables 0x5313c4 / 0x53175c / 0x53180c; its own vtable is
// 0x5318b0, shared slot 15 = 0x44a280). Together with the replay recorder cAIReplay. All names
// are guesses.

// The manager at +0x88 of the AI object.
class cAIManager {
public:
	cAIEntity* FUN_004b61f0(void* p_key);          // 0x4b61f0: the entity registered for a key
	void FUN_004b61b0(void* p_a, void* p_b);       // 0x4b61b0
	void FUN_00489970(void* p_a, int p_flag);      // 0x489970
};

// The 0x1e8 object (a driver): virtual 0x58, 0x5c and 0x60 take no arguments.
class cAIDriver {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c();
	virtual void VTable0x50();
	virtual void VTable0x54();
	virtual void VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
};

// The input device of a controller record (virtual 0x18 takes a flag).
class cAIDevice {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18(int p_flag);
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
};

// The object at 0x5544b4 (virtual 0x68 takes the data of a message, 0x6c nothing).
class cAIOverlay {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c();
	virtual void VTable0x50();
	virtual void VTable0x54();
	virtual void VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual void VTable0x64();
	virtual void VTable0x68(void* p_data);
	virtual void VTable0x6c();
};

// The sub-object at +0x1dfc of the object at 0x554484.
class cAIHudSub {
public:
	int FUN_00410e70(int p_a); // 0x410e70
};

// The object at 0x554484.
class cAIHud {
public:
	void FUN_00411260(void* p_data); // 0x411260
	void FUN_004113e0(void* p_data); // 0x4113e0

	char m_unk0x00[0x1dfc];
	cAIHudSub m_unk0x1dfc; // 0x1dfc
};

// Message record: the sender and the data.
struct sAIMessage {
	void* m_unk0x00; // 0x00
	void* m_unk0x04; // 0x04
};

extern cAIHud* g_unk0x554484;
extern cAIOverlay* g_unk0x5544b4;
// 0x56ec44 / 0x56ec48 / 0x56ec4c: the strongest sound being played, its volume and the object
extern float g_unk0x56ec44;
extern float g_unk0x56ec48;
extern class cAIObject* g_unk0x56ec4c;

// The object that is told when an AI object goes away (the global at 0x5543f8 viewed with this
// method).
class cAIRegistry {
public:
	void FUN_00409fe0(cObject* p_object); // 0x409fe0: remove from the list
	void FUN_0045e9b0(cUnk0x48* p_model, int p_fade); // 0x45e9b0: set the fade (a float as raw bits)
};

// The object whose +0x70 the replay sets.
struct sAIReplayTarget {
	char m_unk0x00[0x70];
	float m_unk0x70; // 0x70
};

// One recorded frame: a position and a packed rotation.
// SIZE 0x10
struct sAIReplayEntry {
	sVec3 m_pos;       // 0x00
	sPackedQuat m_rot; // 0x0c
};

// Replay recorder: records 18000 positions, 0x10 bytes each (a position and a packed rotation)
// and plays them back. Created by FUN_004487b0 (0x46538 bytes).
// SIZE 0x46538
class cAIReplay {
public:
	cAIReplay* FUN_0044a590(unsigned int p_flags); // constructor
	void FUN_0044a5c0(sAIReplayTarget* p_object);  // restart
	void FUN_0044a5f0(sAIReplayTarget* p_object);          // play back one frame
	void FUN_0044a710();                           // record one frame
	void FUN_0044a780(int p_save);                 // finish recording

	int m_unk0x00;                    // 0x00 state
	int m_unk0x04;                    // 0x04
	unsigned int m_unk0x08;           // 0x08 frame counter
	unsigned int m_unk0x0c;           // 0x0c entries used
	unsigned int m_unk0x10;           // 0x10
	sAIReplayEntry m_unk0x14[18000];  // 0x14
	sVec3 m_unk0x46514;               // 0x46514
	sQuat m_unk0x46520;               // 0x46520
	int m_unk0x46530;                 // 0x46530
	int m_unk0x46534;                 // 0x46534
};

struct sAIVoiceRecord;

class cAIObject;
cAIObject* FUN_004487b0(int p_player);
int __fastcall FUN_0044b0a0(cAIObject* p_object);

// SIZE 0x1f4
// VTABLE: LEGORACERS2 0x5318b0
class cAIObject : public cObject {
public:
	virtual void FUN_004a2f10();                   // 0x448980 (not done)
	virtual int VTable0x18(float p_time);          // 0x448fc0 (not done)
	virtual void FUN_004a2fe0();                   // 0x448f40
	virtual void VTable0x3c(int p_name, int p_data); // 0x44a280 (cObject slot 15): handle a message
	virtual int VTable0x50();                      // 0x4487a0: size
	virtual void VTable0x54() {}                   // 0x445f10
	virtual void VTable0x58() {}                   // 0x445f20
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74(int p_flag) = 0;
	virtual void VTable0x78() = 0;
	virtual void VTable0x7c(int p_flag) = 0;
	virtual void VTable0x80(int p_a, float p_b, int p_c) = 0;

	cAIObject(sObjectDesc* p_desc);

	int FUN_00449750(int p_a, int p_b, int p_c, int p_d);
	void FUN_0044a920();
	void FUN_00449640(int p_mode);
	void FUN_004496a0(int p_flag);
	void FUN_004496d0(cGeneralMobile* p_a, cGeneralMobile* p_b);
	void FUN_00449730();
	void FUN_0044a160(float p_time);
	void FUN_0044a1b0(float p_time);
	void FUN_0044a4c0();
	void FUN_0044a4e0();
	sAIInput* FUN_0044a4f0(int p_flag);
	sAIInput* FUN_0044a520(int p_flag);
	void FUN_0044a550(int p_flag);
	int FUN_0044a870();
	void FUN_0044ab90();
	void FUN_0044abd0(int p_index);
	void FUN_0044ace0(sAIVoiceRecord* p_record);
	void FUN_0044ad00(int p_value);
	void FUN_0044ad10();
	void FUN_0044ad30();
	void FUN_0044ad40();
	void FUN_0044ae80();
	void FUN_0044aec0();
	void FUN_0044afb0(int p_unused);
	int FUN_0044b060();

	char m_unk0x58[0x64 - 0x58];       // 0x58
	int m_unk0x64;                     // 0x64
	int m_unk0x68;                     // 0x68 mode
	char m_unk0x6c[0x78 - 0x6c];       // 0x6c
	float m_unk0x78;                   // 0x78
	char m_unk0x7c[0x88 - 0x7c];       // 0x7c
	cAIManager* m_unk0x88;             // 0x88
	cObject* m_unk0x8c;                // 0x8c
	char m_unk0x90[0xb0 - 0x90];       // 0x90
	int m_unk0xb0;                     // 0xb0
	int m_unk0xb4;                     // 0xb4
	char m_unk0xb8[0xc4 - 0xb8];       // 0xb8
	int m_unk0xc4;                     // 0xc4
	int m_unk0xc8;                     // 0xc8
	char m_unk0xcc[0xd8 - 0xcc];       // 0xcc
	unsigned int m_unk0xd8;            // 0xd8
	int m_unk0xdc;                     // 0xdc
	int m_unk0xe0;                     // 0xe0
	char m_unk0xe4[0x11c - 0xe4];      // 0xe4
	cAIReplay* m_unk0x11c;             // 0x11c
	struct sAIState* m_unk0x120;       // 0x120
	char m_unk0x124[0x190 - 0x124];    // 0x124
	float m_unk0x190;                  // 0x190
	float m_unk0x194;                  // 0x194
	float m_unk0x198;                  // 0x198
	float m_unk0x19c;                  // 0x19c
	float m_unk0x1a0;                  // 0x1a0
	float m_unk0x1a4;                  // 0x1a4
	float m_unk0x1a8;                  // 0x1a8
	float m_unk0x1ac;                  // 0x1ac
	float m_unk0x1b0;                  // 0x1b0
	int m_unk0x1b4;                    // 0x1b4
	int m_unk0x1b8;                    // 0x1b8
	char m_unk0x1bc[0x1c4 - 0x1bc];    // 0x1bc
	int m_unk0x1c4;                    // 0x1c4
	int m_unk0x1c8;                    // 0x1c8
	int m_unk0x1cc;                    // 0x1cc
	cSoundVoice* m_unk0x1d0[6];        // 0x1d0
	cObject* m_unk0x1e8;               // 0x1e8
	char m_unk0x1ec[0x1f4 - 0x1ec];    // 0x1ec
};

struct sAIVoiceRecord {
	int m_unk0x00;
	short m_unk0x04;
	char m_unk0x06;
	char m_unk0x07;
};

struct sAIState {
	char m_unk0x00[0x3c];
	int m_unk0x3c; // 0x3c
};

#endif // AISUPERVISOR_H
