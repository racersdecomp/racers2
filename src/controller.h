#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <windows.h>
#include <mmsystem.h>
#include "inputstate.h"

// Controller input recording / playback (0x4b7b60 - 0x4b93b0). One cController per input
// owner (a racer, the camera, ...) samples its bindings once per game frame into a 0x4000-frame
// history ("Controller Data"); the manager (gpControlInterface) owns up to 12 records and the game
// clock. The class names are guesses; the manager's vtable (0x535f84) and its virtual functions
// are in the next unit ("ATDControlInterfacePollMutex").

// PS2 enums of a mapping (cControllerMapper::DestControlType / SourceControlType).
enum eDestControlType {
	tDestControlAxis = 0,
	tDestControlAxisNegative = 1,
	tDestControlAxisPositive = 2,
	tDestControlDigitalButton = 3,
	tDestControlAnalogButton = 4
};

enum eSourceControlType {
	tSourceControlDigitalAxis = 0,
	tSourceControlDigitalAxisNegative = 1,
	tSourceControlDigitalAxisPositive = 2,
	tSourceControlAnalogAxis = 3,
	tSourceControlAnalogAxisNegative = 4,
	tSourceControlAnalogAxisPositive = 5,
	tSourceControlDigitalButton = 6,
	tSourceControlAnalogButton = 7
};

// Maps one device input onto one controller axis or button.
// SIZE 0x18
struct sControllerBinding {
	sControllerBinding()
	{
		m_destControlType = tDestControlDigitalButton;
		m_targetIndex = 0;
		m_deviceType = tKeyboard;
		m_deviceId = 0;
		m_sourceControlType = tSourceControlDigitalButton;
		m_inputIndex = 0;
	}

	// UNSURE-NAME: the device a binding reads; only a joystick has an index.
	void SetDevice(eDeviceType p_deviceType, int p_deviceId)
	{
		m_deviceId = 0;
		m_deviceType = p_deviceType;
		if (p_deviceType == tKeyboard) {
			m_deviceId = 0;
		}
		else if (p_deviceType == tJoystick) {
			m_deviceId = p_deviceId;
		}
	}

	eDestControlType m_destControlType;     // 0x00 PS2 DestControlType
	int m_targetIndex; // 0x04 axis or button number
	eDeviceType m_deviceType; // 0x08 keyboard: manager device 0x5c, mouse: 0x60, joystick: input manager device
	int m_deviceId;    // 0x0c
	eSourceControlType m_sourceControlType; // 0x10 analogue: device vtable +0x0c; digital: vtable +0x08
	int m_inputIndex;  // 0x14
};

class cController;
class cControllerMapper; // PS2 type (hdr28)
class cObject;           // objectlist.h (hdr28)
struct String24;

// The object gpNetworkManager points at, as this unit uses it (network / replay?).
// UNSURE-NAME: the session state at +0x20 of the network class (GetConnectionStatus).
enum eNetSessionState { tSessionNone = 0, tSessionJoining = 1, tSessionHosting = 2 };

class cControllerSync {
public:
	virtual void Initialise();
	virtual void SetDeadPlayerCallback(void (*p_callback)(int, unsigned int));                       // game session callback
	virtual void Shutdown();
	virtual void EnumerateDevices();
	virtual void GetDevices();
	virtual void GetServiceProviders();
	virtual void SelectServiceProvider();
	virtual void EnumerateSessions();                                                   // network: join
	virtual void CancelSessionEnumeration();
	virtual void GetSessions(void* p_sessions, int* p_count);                     // list sessions
	virtual int CreateSession(String24* p_name);                                     // create session
	virtual void ConnectToSession(int p_index);                                        // join session
	virtual void CloseSession();
	virtual void CloseClient();
	virtual void CloseServer();
	virtual void ServerIsReady(int p_flag);
	virtual int IsServerReady();
	virtual int GetConnectionStatus();                                                        // session state (gamenet.cpp)
	virtual int TransmitMessage(void* p_msg, int p_size, int p_type, int p_player, void* p_out); // send a message (chat box, gamenet.cpp)
	virtual int GetMessageStatus(int p_handle);
	virtual void FreeMessage(int p_handle);
	virtual void Update();
	virtual void SetPlayerInfo(const char* p_name);                                 // set the local player name
	virtual void GetStatistics();
	virtual int GetLocalPlayerGameID();                                                    // local player id
	virtual int GetHostPlayerGameID();
	virtual void GetActiveGameIDs(int* p_ids, int* p_count);
	virtual void RegisterController(int p_a, cController* p_record);
	virtual void BroadcastControlData(cController* p_record, sRawInput* p_state, unsigned int p_frame);
	virtual void RequestControlData();
	virtual int IsFrameAvailable(cController* p_record, unsigned int p_frame);
	virtual void StopForData(cController* p_record, unsigned int p_frame);
	virtual int AreWeBroadcastingControlData();
	virtual void SetBroadcastingControlData(int p_a);                                            // 1: network race running (racemanager.cpp)
};

extern cControllerSync* gpNetworkManager;

// SIZE 0x17c
class cController {
public:
	cController(int p_record);
	~cController();

	void FUN_00479030(); // empty, shared with many classes (not in this unit)
	void AssignObject(void* p_owner, int p_device, int p_unused);    // set owner
	void AddNewMapping(const sControllerBinding& p_binding);           // add binding
	cInputDevice* GetRealDevice();                           // device of the first binding
	sControllerBinding* GetMapping(unsigned int p_index);                     // binding
	sRawInput* GetData(unsigned int p_frame);              // recorded state
	sRawInput* GetLastUsedData();                                  // latest state
	void AddNewData(const sRawInput* p_state, unsigned int p_from, unsigned int p_to); // record

	volatile int m_valid;                        // 0x00 cleared when the history wraps; match-only: volatile keeps the load before == 1 in 0x4b90b0
	void* m_owner;                       // 0x04
	int m_device;                        // 0x08
	sRawInput* m_history;         // 0x0c 0x4000 frames, "Controller Data"
	sRawInput m_state;            // 0x10 state sampled this frame
	int NumMappings;                   // 0x14
	sControllerBinding ControlMappings[14];   // 0x18
	cInputDevice* m_pInputDevice;  // 0x168 overrides the bindings' devices
	unsigned int m_lastFrame;            // 0x16c last recorded frame, -1 for none
	int m_record;                        // 0x170
	int m_doesNotReplay;                      // 0x174 = !m_record
	int m_isRemote;                      // 0x178
	void ChangeMapping(int p_index, const cControllerMapper& p_mapper); // PS2, unreferenced (no PC code) (hdr28)
	void WrapBuffer(); // PS2, unreferenced (no PC code) (hdr28)
	void ResetBuffer(); // PS2 cController::ResetBuffer() (Control Generic.cpp, unreferenced); declaration only, no PC body (op126)
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
};

// SIZE 0x08
struct sControllerTimeVal {
	// Microsecond-normalised subtract / add (op63: were file-local in controller.cpp; no PS2 symbol). UNSURE-NAME
	void Subtract(const sControllerTimeVal& p_other)
	{
		m_usec -= p_other.m_usec;
		while (m_usec & 0x80000000) {
			m_usec += 1000000;
			m_sec--;
		}

		m_sec -= p_other.m_sec;
	}
	void Add(const sControllerTimeVal& p_other)
	{
		m_usec += p_other.m_usec;
		while (m_usec >= 1000000) {
			m_usec -= 1000000;
			m_sec++;
		}

		m_sec += p_other.m_sec;
	}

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
	// Inline; run by the static initialiser 0x4b93e0 on g_controlInterface before the vtable store.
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
	unsigned int GetFrame() { return m_frame; } // op63 (controller.cpp's file-local copy). UNSURE-NAME
	unsigned int m_rate;                 // 0x08 ticks per second
	unsigned int m_ticksPerFrame;        // 0x0c
	int m_numRecords;                    // 0x10
	int m_unk0x14;                       // 0x14
	volatile unsigned int m_unk0x18;     // 0x18 frame counter, set by cObjectList::DoNetworkStoreRecall
	unsigned int m_frameOffset;          // 0x1c
	float m_unk0x20;                     // 0x20 0.1, analogue key ramp per frame
	float m_unk0x24;                     // 0x24 0.1, analogue key return per frame
	int m_unk0x28;                       // 0x28 2, key axis return mode
	cController* m_records[12];    // 0x2c
	cInputDevice* m_unk0x5c;   // 0x5c device (0, 1)
	cInputDevice* m_unk0x60;   // 0x60 device (0, 2)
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
	int ReplayAllowed(); // (w/g36 frontend.cpp)
	virtual int InitialiseThread();              // 0x4b9500 start
	virtual void ShutdownThread();             // 0x4b9560 stop
	virtual HANDLE LockControlInterface();           // 0x4b94c0 lock, returns the poll mutex or 0
	virtual void UnlockControlInterface(HANDLE p_mutex); // 0x4b94e0 unlock

	void Initialise(unsigned int p_rate, unsigned int p_ticksPerFrame);
	int Restart(int p_keep);
	void FUN_004b7d40();
	cController* GetController(cObject* p_owner, int p_device, int p_create, int p_record);
	void ReassignController(cObject* p_owner, cObject* p_newOwner, int p_device, int p_newDevice);
	void AssignControls(cObject* p_owner, int p_device, int p_record, int p_defaults);
	void AddNewMapping(cObject* p_owner, int p_device, const sControllerBinding& p_binding);
	void ReadController(cObject* p_owner, sRawInput& p_state, int p_device, int p_live);
	void GetTime(sControllerTime& p_time);
	void GetCompletelyRealTimePhysicsFrame(unsigned int* p_sec, unsigned int* p_usec, unsigned int* p_ticks);
	unsigned int GetRealTimeInputFrame();
	int PollInputDevices(int p_force);
	void FUN_004b8f40(int p_paused); // pause / resume the game clock (not in this unit)
	void StartRetry();                                  // restart the interval timer (not in this unit)
	void GetRetryTime(unsigned int* p_sec, unsigned int* p_usec); // interval timer elapsed (not in this unit)
	int PollInputDevice(cController* p_record, unsigned int p_frames);
	void LoadController(int p_a, const char* p_name); // load the control data file (racemanager.cpp)
	void SaveController(int p_a, const char* p_name); // save it
	void ChangeMapping(cObject* p_object, int p_a, int p_b, const cControllerMapper& p_mapper); // PS2, unreferenced (no PC code) (hdr28)
	void GetRealTimePhysicsFrame(unsigned int& p_a, unsigned int& p_b, unsigned int& p_c); // PS2 (no PC pair: dropped or inlined on PC) (hdr28)
	void SetPaused(int); // PS2 (no PC body; return type assumed)
	void Shutdown(); // PS2 (no PC body; return type assumed)
};

extern cControlInterface* gpControlInterface;

#endif // CONTROLLER_H
