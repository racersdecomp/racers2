#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <windows.h>
#include <mmsystem.h>
#include "inputdevice.h"

// Controller input recording / playback (0x4b7b60 - 0x4b93b0). One cController per input
// owner (a racer, the camera, ...) samples its bindings once per game frame into a 0x4000-frame
// history ("Controller Data"); the manager (gpControlInterface) owns up to 12 records and the game
// clock. The class names are guesses; the manager's vtable (0x535f84) and its virtual functions
// are in the next unit ("ATDControlInterfacePollMutex").

// One frame of controller state.
// SIZE 0x04
struct sControllerState {
	sControllerState() { Clear(); }
	~sControllerState() {}

	void Clear()
	{
		*(short*) m_axis = 0;
		m_buttonsHi = 0;
		m_buttonsLo = 0;
	}

	unsigned char m_buttonsHi; // 0x00 buttons 8 - 15
	unsigned char m_buttonsLo; // 0x01 buttons 0 - 7
	signed char m_axis[2];     // 0x02 -127 .. 127
};

// Maps one device input onto one controller axis or button.
// SIZE 0x18
struct sControllerBinding {
	sControllerBinding()
	{
		m_target = 3;
		m_targetIndex = 0;
		m_deviceType = tKeyboard;
		m_deviceId = 0;
		m_inputType = 6;
		m_inputIndex = 0;
	}

	int m_target;      // 0x00 0: axis, 1: axis (negative key), 2: axis (positive key), 3/4: button
	int m_targetIndex; // 0x04 axis or button number
	eDeviceType m_deviceType; // 0x08 keyboard: manager device 0x5c, mouse: 0x60, joystick: input manager device
	int m_deviceId;    // 0x0c
	int m_inputType;   // 0x10 0 - 5: analogue (device vtable +0x0c), 6 - 7: digital (vtable +0x08)
	int m_inputIndex;  // 0x14
};

// Input device returned by the input manager (gpInputSystem).
class cControllerInputDevice {
public:
	virtual void VTable0x00();
	virtual int VTable0x04(int p_index);   // button pressed
	virtual float VTable0x08(int p_index); // digital input
	virtual float VTable0x0c(int p_index); // analogue input
	virtual int VTable0x10();
	virtual int VTable0x14();              // number of axes
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual int VTable0x24();              // has force feedback
};

// The input manager gpInputSystem points at (0x653080), as this unit uses it.
class cControllerInputManager {
public:
	virtual void VTable0x00(int p_a);                                            // 1: input enabled (pause mode)
	virtual int VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();                                                   // poll
	virtual cControllerInputDevice* VTable0x10(int p_id, eDeviceType p_type);          // find device
};

class cController;
struct String24;

// The object gpNetworkManager points at, as this unit uses it (network / replay?).
class cControllerSync {
public:
	virtual void VTable0x00();
	virtual void VTable0x04(void (*p_callback)(int, int));                       // game session callback
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();                                                   // network: join
	virtual void VTable0x20();
	virtual void VTable0x24(void* p_sessions, int* p_count);                     // list sessions
	virtual int VTable0x28(String24* p_name);                                     // create session
	virtual void VTable0x2c(int p_index);                                        // join session
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c(int p_flag);
	virtual void VTable0x40();
	virtual int VTable0x44();                                                        // session state (gamenet.cpp)
	virtual int VTable0x48(void* p_msg, int p_size, int p_type, int p_player, void* p_out); // send a message (chat box, gamenet.cpp)
	virtual int VTable0x4c(int p_handle);
	virtual void VTable0x50(int p_handle);
	virtual void VTable0x54();
	virtual void VTable0x58(const char* p_name);                                 // set the local player name
	virtual void VTable0x5c();
	virtual int VTable0x60();                                                    // local player id
	virtual int VTable0x64();
	virtual void VTable0x68(int* p_ids, int* p_count);
	virtual void VTable0x6c(int p_a, cController* p_record);
	virtual void VTable0x70(cController* p_record, sControllerState* p_state, unsigned int p_frame);
	virtual void VTable0x74();
	virtual int VTable0x78(cController* p_record, unsigned int p_frame);
	virtual void VTable0x7c(cController* p_record, unsigned int p_frame);
	virtual int VTable0x80();
	virtual void VTable0x84(int p_a);                                            // 1: network race running (racemanager.cpp)
};

extern cControllerInputManager* gpInputSystem;
extern cControllerSync* gpNetworkManager;

// SIZE 0x17c
class cController {
public:
	cController(int p_record);
	~cController();

	void FUN_00479030(); // empty, shared with many classes (not in this unit)
	void AssignObject(void* p_owner, int p_device, int p_unused);    // set owner
	void FUN_004b7da0(const sControllerBinding* p_binding);           // add binding
	cControllerInputDevice* GetRealDevice();                           // device of the first binding
	sControllerBinding* FUN_004b7e30(int p_index);                     // binding
	sControllerState* GetData(unsigned int p_frame);              // recorded state
	sControllerState* FUN_004b7eb0();                                  // latest state
	void AddNewData(const sControllerState* p_state, unsigned int p_from, unsigned int p_to); // record

	volatile int m_valid;                        // 0x00 cleared when the history wraps; match-only: volatile keeps the load before == 1 in 0x4b90b0
	void* m_owner;                       // 0x04
	int m_device;                        // 0x08
	sControllerState* m_history;         // 0x0c 0x4000 frames, "Controller Data"
	sControllerState m_state;            // 0x10 state sampled this frame
	int NumMappings;                   // 0x14
	sControllerBinding ControlMappings[14];   // 0x18
	cControllerInputDevice* m_unk0x168;  // 0x168 overrides the bindings' devices
	unsigned int m_lastFrame;            // 0x16c last recorded frame, -1 for none
	int m_record;                        // 0x170
	int m_unk0x174;                      // 0x174 = !m_record
	int m_unk0x178;                      // 0x178
};

// SIZE 0x08
struct sControllerTimeVal {
	unsigned int m_sec;  // 0x00
	unsigned int m_usec; // 0x04
};

// Times in seconds + microseconds and in game ticks.
// SIZE 0x18
struct sControllerTime {
	sControllerTimeVal m_real; // 0x00 timer time
	sControllerTimeVal m_game; // 0x08 timer time minus time spent paused
	unsigned int m_ticks;     // 0x10 timer time in ticks (m_rate per second)
	unsigned int m_gameTicks; // 0x14
};

// The data of the controller manager: a base without virtuals, so the manager's vtable pointer comes first
// (offset 0) and these members follow at 0x04; the original's initialiser 0x4b93e0 stores the vtable pointer
// after this constructor's stores.
struct sUnk0x54a330Data {
	// Inline; run by the static initialiser 0x4b93e0 on g_unk0x679d48 before the vtable store.
	sUnk0x54a330Data()
	{
		m_frame = (unsigned int) -1;
		m_rate = 0;
		m_ticksPerFrame = 0;
		m_numRecords = 0;
		m_unk0x14 = 0;
		m_unk0x18 = 0;
		m_unk0x20 = 0.1f;
		m_unk0x24 = 0.1f;
		m_unk0x28 = 2;
		m_paused = 0;
		m_unk0x68 = 0;
		m_pauseTime.m_real.m_sec = 0;
		m_pauseTime.m_real.m_usec = 0;
		m_pauseTime.m_game.m_sec = 0;
		m_pauseTime.m_game.m_usec = 0;
		m_pauseTime.m_ticks = 0;
		m_pauseTime.m_gameTicks = 0;
		m_pausedTime.m_sec = 0;
		m_pausedTime.m_usec = 0;
		m_unk0x8c = 0;
		m_unk0x90 = 0;
		m_pausedTicks = 0;
		m_unk0x98 = 0;
		m_unk0x9c.m_real.m_sec = 0;
		m_unk0x9c.m_real.m_usec = 0;
		m_unk0x9c.m_game.m_sec = 0;
		m_unk0x9c.m_game.m_usec = 0;
		m_unk0x9c.m_ticks = 0;
		m_unk0x9c.m_gameTicks = 0;
		m_unk0xb4.m_sec = 0;
		m_unk0xb4.m_usec = 0;
		m_unk0xbc = 0;
		m_unk0xc0 = 0;
		m_unk0xc4 = 0;
		m_unk0xc8 = 0;
		for (int i = 0; i < 12; i++) {
			m_records[i] = 0;
		}
	}

	volatile unsigned int m_frame;       // 0x04 last sampled frame, -1 for none
	unsigned int m_rate;                 // 0x08 ticks per second
	unsigned int m_ticksPerFrame;        // 0x0c
	int m_numRecords;                    // 0x10
	int m_unk0x14;                       // 0x14
	volatile unsigned int m_unk0x18;     // 0x18 frame counter, set by cObjectList::FUN_004e7ae0
	unsigned int m_frameOffset;          // 0x1c
	float m_unk0x20;                     // 0x20 0.1, analogue key ramp per frame
	float m_unk0x24;                     // 0x24 0.1, analogue key return per frame
	int m_unk0x28;                       // 0x28 2, key axis return mode
	cController* m_records[12];    // 0x2c
	cControllerInputDevice* m_unk0x5c;   // 0x5c device (0, 1)
	cControllerInputDevice* m_unk0x60;   // 0x60 device (0, 2)
	volatile int m_paused;               // 0x64
	int m_unk0x68;                       // 0x68 invert steering
	sControllerTime m_pauseTime;         // 0x6c
	sControllerTimeVal m_pausedTime;     // 0x84 time spent paused
	int m_unk0x8c;                       // 0x8c
	int m_unk0x90;                       // 0x90
	unsigned int m_pausedTicks;          // 0x94
	int m_unk0x98;                       // 0x98
	sControllerTime m_unk0x9c;           // 0x9c
	sControllerTimeVal m_unk0xb4;        // 0xb4
	int m_unk0xbc;                       // 0xbc
	int m_unk0xc0;                       // 0xc0
	int m_unk0xc4;                       // 0xc4
	int m_unk0xc8;                       // 0xc8
	MMRESULT m_timer;                    // 0xcc polling timer event (controlpoll.cpp)
	int m_unk0xd0;                       // 0xd0
	int m_unk0xd4;                       // 0xd4
	HANDLE m_mutex;                      // 0xd8 "ATDControlInterfacePollMutex"
	int m_unk0xdc;                       // 0xdc
};

// The controller manager gpControlInterface points at (0x679d48).
// VTABLE: LEGORACERS2 0x535f84
class cControlInterface : public sUnk0x54a330Data {
public:
	int FUN_004b9280(); // (w/g36 frontend.cpp)
	virtual int VTable0x00();              // 0x4b9500 start
	virtual void VTable0x04();             // 0x4b9560 stop
	virtual HANDLE VTable0x08();           // 0x4b94c0 lock, returns the poll mutex or 0
	virtual void VTable0x0c(HANDLE p_mutex); // 0x4b94e0 unlock

	void FUN_004b7c50(unsigned int p_rate, unsigned int p_ticksPerFrame);
	int FUN_004b7c70(int p_keep);
	void FUN_004b7d40();
	cController* GetController(void* p_owner, int p_device, int p_create, int p_record);
	void ReassignController(void* p_owner, void* p_newOwner, int p_device, int p_newDevice);
	void AssignControls(void* p_owner, int p_device, int p_record, int p_defaults);
	void AddNewMapping(void* p_owner, int p_device, const sControllerBinding* p_binding);
	void ReadController(void* p_owner, sControllerState* p_state, int p_device, int p_live);
	void FUN_004b8460(sControllerTime* p_time);
	void GetCompletelyRealTimePhysicsFrame(unsigned int* p_sec, unsigned int* p_usec, unsigned int* p_ticks);
	unsigned int FUN_004b8570();
	int PollInputDevices(int p_force);
	void FUN_004b8f40(int p_paused); // pause / resume the game clock (not in this unit)
	void StartRetry();                                  // restart the interval timer (not in this unit)
	void GetRetryTime(unsigned int* p_sec, unsigned int* p_usec); // interval timer elapsed (not in this unit)
	int PollInputDevice(cController* p_record, int p_frames);
	void LoadController(int p_a, const char* p_name); // load the control data file (racemanager.cpp)
	void SaveController(int p_a, const char* p_name); // save it
};

extern cControlInterface* gpControlInterface;

#endif // CONTROLLER_H
