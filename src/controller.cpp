#include "controller.h"

#include <math.h>
#include "file.h"
#include "inputstate.h"
#include "maths.h"
#include "memmanager.h"
#include "secondaryfxmanager.h"
#include "timer.h"

#include <stddef.h>

// LIBRARY: LEGORACERS2 0x51a038
// __ftol

// 0x4b7b60 / 0x4b7b70: dynamic initialiser of this unit's copy of DOUBLE_PI (0x679d38, maths.h).

// FUNCTION: LEGORACERS2 0x4b7b80
cController::cController(int p_record)
	: m_valid(1), m_owner(NULL), m_device(0), m_history(NULL), NumMappings(0)
{
	m_pInputDevice = NULL;
	m_lastFrame = -1;
	m_record = p_record;
	m_doesNotReplay = p_record == 0;
	m_isRemote = 0;

	if (p_record) {
		m_history = (sRawInput*) cMemorySystem::GetMemorySys()->GetMemory(0x10000, "Controller Data");
	}
}

// FUNCTION: LEGORACERS2 0x4b7c20
cController::~cController()
{
	if (m_history) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(m_history);
	}

	m_history = NULL;
}

// FUNCTION: LEGORACERS2 0x4b7c50
void cControlInterface::Initialise(unsigned int p_rate, unsigned int p_ticksPerFrame)
{
	m_ticksPerFrame = p_ticksPerFrame;
	m_rate = p_rate;
	m_frameOffset = 0;
	InitialiseThread();
}

// FUNCTION: LEGORACERS2 0x4b7c70
int cControlInterface::Restart(int p_keep)
{
	HANDLE token = LockControlInterface();
	while (!token) {
		token = LockControlInterface();
	}

	m_paused = 0;
	m_pausedTicks = 0;
	m_pausedTime.m_sec = 0;
	m_pausedTime.m_usec = 0;
	m_unk0x18 = 0;

	int i;
	for (i = 0; i < m_numRecords; i++) {
		if (p_keep == 1 || m_records[i]->m_doesNotReplay == 1) {
			m_records[i]->m_record = 0;
		}
		else {
			m_records[i]->m_record = 1;
		}

		m_records[i]->FUN_00479030();
		m_records[i]->m_valid = 1;
	}

	if (p_keep == 0) {
		m_frame = -1;
		for (i = 0; i < m_numRecords; i++) {
			m_records[i]->m_lastFrame = -1;
		}
	}

	UnlockControlInterface(token);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4b7d40
void cControlInterface::FUN_004b7d40()
{
	ShutdownThread();

	for (int i = m_numRecords - 1; i >= 0; i--) {
		cController* record = m_records[i];
		if (record) {
			delete record;
		}

		m_records[i] = NULL;
	}
}

// FUNCTION: LEGORACERS2 0x4b7d80
void cController::AssignObject(void* p_owner, int p_device, int p_unused)
{
	m_owner = p_owner;
	m_device = p_device;
}

// FUNCTION: LEGORACERS2 0x4b7da0
void cController::AddNewMapping(const sControllerBinding& p_binding)
{
	ControlMappings[NumMappings] = p_binding;
	NumMappings++;
}

// FUNCTION: LEGORACERS2 0x4b7dd0
cInputDevice* cController::GetRealDevice()
{
	if (NumMappings == 0) {
		return NULL;
	}

	sControllerBinding* binding = GetMapping(0);
	if (m_pInputDevice) {
		return m_pInputDevice;
	}

	switch (binding->m_deviceType) {
	case tKeyboard:
		return gpControlInterface->m_unk0x5c;
	case tMouse:
		return gpControlInterface->m_unk0x60;
	case tJoystick:
		return gpInputSystem->GetNextDevice(binding->m_deviceId, tJoystick);
	}

	return NULL;
}

// FUNCTION: LEGORACERS2 0x4b7e30
sControllerBinding* cController::GetMapping(unsigned int p_index)
{
	return &ControlMappings[p_index];
}

// FUNCTION: LEGORACERS2 0x4b7e40
sRawInput* cController::GetData(unsigned int p_frame)
{
	if (p_frame > m_lastFrame) {
		static sRawInput NullData; // PS2 name (Control Generic.cpp NullData$555/$743)
		return &NullData;
	}

	return &m_history[p_frame & 0x3fff];
}

// 0x4b7ea0: compiler-generated destructor thunk for NullData, registered with atexit.

// FUNCTION: LEGORACERS2 0x4b7eb0
sRawInput* cController::GetLastUsedData()
{
	if (m_history == NULL) {
		return &m_state;
	}

	static sRawInput NullData; // PS2 name (Control Generic.cpp NullData$555/$743)
	if (m_lastFrame == -1) {
		return &NullData;
	}

	return GetData(m_lastFrame);
}

// 0x4b7f10: compiler-generated destructor thunk for NullData, registered with atexit.

// FUNCTION: LEGORACERS2 0x4b7f20
void cController::AddNewData(const sRawInput* p_state, unsigned int p_from, unsigned int p_to)
{
	for (; p_from <= p_to; p_from++) {
		m_history[p_from & 0x3fff] = *p_state;
	}

	if (p_to >= 0x4000) {
		m_valid = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4b7f60
cController* cControlInterface::GetController(cObject* p_owner, int p_device, int p_create, int p_record)
{
	int i;
	for (i = 0; i < m_numRecords; i++) {
		if (m_records[i]->m_owner == p_owner && m_records[i]->m_device == p_device) {
			return m_records[i];
		}
	}

	if (!p_create) {
		return NULL;
	}

	if (i >= 12) {
		return m_records[0];
	}

	m_records[m_numRecords] = new cController(p_record);
	m_records[m_numRecords]->AssignObject(p_owner, p_device, 0);
	return m_records[m_numRecords++];
}

// FUNCTION: LEGORACERS2 0x4b8010
void cControlInterface::ReassignController(cObject* p_owner, cObject* p_newOwner, int p_device, int p_newDevice)
{
	GetController(p_owner, p_device, 0, 1)->AssignObject(p_newOwner, p_newDevice, 1);
}

// FUNCTION: LEGORACERS2 0x4b8040
void cControlInterface::AssignControls(cObject* p_owner, int p_device, int p_record, int p_defaults)
{
	GetController(p_owner, p_device, 1, p_record)->m_pInputDevice = NULL;

	if (p_defaults) {
		sControllerBinding buttons[12];
		sControllerBinding axes[2];
		int i;

		if (gpInputSystem->GetNextDevice(p_device, tJoystick)) {
			for (i = 0; i < 2; i++) {
				axes[i].m_destControlType = tDestControlAxis;
				axes[i].m_targetIndex = i & 1;
				axes[i].m_deviceType = tJoystick;
				axes[i].m_deviceId = p_device;
				axes[i].m_sourceControlType = tSourceControlDigitalAxis;
				axes[i].m_inputIndex = i & 1;
			}

			for (i = 0; i < 12; i++) {
				buttons[i].m_destControlType = tDestControlDigitalButton;
				buttons[i].m_targetIndex = i;
				buttons[i].m_deviceType = tJoystick;
				buttons[i].m_deviceId = p_device;
				buttons[i].m_sourceControlType = tSourceControlDigitalButton;
				buttons[i].m_inputIndex = i;
			}
		}
		else {
			unsigned char axisKeys[2] = {0x2c, 0x2d};
			unsigned char buttonKeys[12] = {0x27, 0x28, 0x34, 2, 3, 4};

			for (i = 0; i < 2; i++) {
				axes[i].m_destControlType = (i & 1) ? tDestControlAxisPositive : tDestControlAxisNegative;
				axes[i].m_targetIndex = 0;
				axes[i].m_deviceType = tKeyboard;
				axes[i].m_deviceId = 0;
				axes[i].m_sourceControlType = tSourceControlDigitalButton;
				axes[i].m_inputIndex = axisKeys[i];
			}

			for (i = 0; i < 12; i++) {
				buttons[i].m_destControlType = tDestControlDigitalButton;
				buttons[i].m_targetIndex = i;
				buttons[i].m_deviceType = tKeyboard;
				buttons[i].m_deviceId = 0;
				buttons[i].m_sourceControlType = tSourceControlDigitalButton;
				buttons[i].m_inputIndex = buttonKeys[i];
			}
		}

		for (i = 0; i < 2; i++) {
			AddNewMapping(p_owner, p_device, axes[i]);
		}

		for (i = 0; i < 12; i++) {
			AddNewMapping(p_owner, p_device, buttons[i]);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b8220
void cControlInterface::AddNewMapping(cObject* p_owner, int p_device, const sControllerBinding& p_binding)
{
	GetController(p_owner, p_device, 0, 1)->AddNewMapping(p_binding);
}

// FUNCTION: LEGORACERS2 0x4b8250
void cControlInterface::ReadController(cObject* p_owner, sRawInput& p_state, int p_device, int p_live)
{
	static sRawInput NullData;

	unsigned int frame = m_unk0x18 / m_ticksPerFrame;
	cController* record = GetController(p_owner, p_device, 0, 1);
	p_state = NullData;

	if (record) {
		if (record->m_isRemote && frame > m_frameOffset && gpNetworkManager->AreWeBroadcastingControlData() &&
			!gpNetworkManager->IsFrameAvailable(record, frame - m_frameOffset)) {
			gpNetworkManager->StopForData(record, frame - m_frameOffset);
		}

		if (m_paused == 1 || record->m_doesNotReplay == 1 || p_live == 1) {
			PollInputDevices(1);
			p_state = record->m_state;
		}
		else {
			if (record->m_isRemote == 0) {
				while (frame > m_frame || m_frame == -1) {
					if (record->m_record != 1) {
						return;
					}

					PollInputDevices(0);
				}
			}

			if (record->m_record == 1) {
				if (gpNetworkManager->AreWeBroadcastingControlData() && record->m_isRemote == 0) {
					sRawInput state = *record->GetData(frame);
					gpNetworkManager->BroadcastControlData(record, &state, frame);
				}

				if (frame < m_frameOffset) {
					p_state = NullData;
				}
				else {
					p_state = *record->GetData(frame - m_frameOffset);
				}
			}
			else {
				p_state = *record->GetData(frame);
			}
		}
	}

	if (m_unk0x68 == 1) {
		float axis = p_state.m_d[0] * (-1.0f / 127.0f);
		if (axis < -1.0f) {
			axis = -1.0f;
		}
		else if (axis > 1.0f) {
			axis = 1.0f;
		}

		p_state.m_d[0] = axis * 127.0f;
	}
}

// 0x4b8450: compiler-generated destructor thunk for NullData, registered with atexit.

static inline void FUN_inline_TimeSub(sControllerTimeVal* p_a, const sControllerTimeVal* p_b)
{
	p_a->m_usec -= p_b->m_usec;
	while (p_a->m_usec & 0x80000000) {
		p_a->m_usec += 1000000;
		p_a->m_sec--;
	}

	p_a->m_sec -= p_b->m_sec;
}

static inline void FUN_inline_TimeAdd(sControllerTimeVal* p_a, const sControllerTimeVal* p_b)
{
	p_a->m_usec += p_b->m_usec;
	while (p_a->m_usec >= 1000000) {
		p_a->m_usec -= 1000000;
		p_a->m_sec++;
	}

	p_a->m_sec += p_b->m_sec;
}

// FUNCTION: LEGORACERS2 0x4b8460
void cControlInterface::GetTime(sControllerTime& p_time)
{
	cMDTimer* timer = gpTimer();
	timer->GetTimeInMicroSeconds(&p_time.m_real.m_sec, &p_time.m_real.m_usec);
	p_time.m_ticks = p_time.m_real.m_usec * m_rate / 1000000 + p_time.m_real.m_sec * m_rate;

	if (m_paused == 1) {
		p_time.m_game.m_sec = m_pauseTime.m_game.m_sec;
		p_time.m_game.m_usec = m_pauseTime.m_game.m_usec;
		p_time.m_gameTicks = m_pauseTime.m_gameTicks;
		return;
	}

	p_time.m_game = p_time.m_real;
	FUN_inline_TimeSub(&p_time.m_game, &m_pausedTime);
	p_time.m_gameTicks = p_time.m_ticks;
	p_time.m_gameTicks -= m_pausedTicks;
}

// FUNCTION: LEGORACERS2 0x4b8520
void cControlInterface::GetCompletelyRealTimePhysicsFrame(unsigned int* p_sec, unsigned int* p_usec, unsigned int* p_ticks)
{
	sControllerTime time;
	time.m_real.m_sec = 0;
	time.m_real.m_usec = 0;
	time.m_game.m_sec = 0;
	time.m_game.m_usec = 0;
	time.m_ticks = 0;
	time.m_gameTicks = 0;
	GetTime(time);
	*p_sec = time.m_game.m_sec;
	*p_usec = time.m_game.m_usec;
	*p_ticks = time.m_gameTicks;
}

// FUNCTION: LEGORACERS2 0x4b8570
unsigned int cControlInterface::GetRealTimeInputFrame()
{
	unsigned int ticks;
	unsigned int usec;
	unsigned int sec;
	GetCompletelyRealTimePhysicsFrame(&sec, &usec, &ticks);
	return ticks / m_ticksPerFrame + 1;
}

// FUNCTION: LEGORACERS2 0x4b85a0
int cControlInterface::PollInputDevices(int p_force)
{
	HANDLE token = LockControlInterface();
	if (!token) {
		return 0;
	}

	unsigned int frame = GetRealTimeInputFrame();
	int newFrames;
	int count;
	unsigned int first;
	unsigned int last;

	if (frame > m_frame || m_frame == -1) {
		newFrames = 1;
		last = frame;
		if (m_frame == -1) {
			first = 0;
		}
		else {
			first = m_frame + 1;
		}

		count = frame - first + 1;
	}
	else {
		newFrames = 0;
		count = 0;
	}

	m_frame = frame;

	int i;
	if (newFrames | p_force) {
		m_unk0x5c = gpInputSystem->GetNextDevice(0, tKeyboard);
		m_unk0x60 = gpInputSystem->GetNextDevice(0, tMouse);
		gpInputSystem->Update();

		for (i = 0; i < m_numRecords; i++) {
			cController* record = m_records[i];
			if (record->m_isRemote == 0) {
				for (int k = 0; k < 2; k++) {
					record->m_state.m_d[k] = 0;
				}
				record->m_state.m_buttons[0] = 0;
				record->m_state.m_buttons[1] = 0;
				PollInputDevice(record, count);
			}
		}
	}

	if (newFrames == 1) {
		for (i = 0; i < m_numRecords; i++) {
			cController* record = m_records[i];
			if (record->m_record == 1 && record->m_doesNotReplay == 0 && record->m_isRemote == 0) {
				record->AddNewData(&record->m_state, first, last);
			}
		}
	}

	UnlockControlInterface(token);
	return newFrames;
}

// Samples p_record's bindings into p_record->m_state (2061 bytes; rewritten from the original's block map, L4b).
// Returns 0 if m_unk0x178 is set; otherwise starts from the latest recorded axes
// (GetLastUsedData, * 1/127), uses m_unk0x20 * p_frames as the key ramp step and m_unk0x24 * p_frames
// as the return step, snaps instead of ramping when the record is live (m_unk0x174) or
// gpControlInterface->m_paused is set. For each binding it finds the device (m_unk0x168, else by
// m_deviceType) and switches on m_sourceControlType: 0 - 5 read the analogue value (device vtable +0x0c;
// 1 / 2 are the negative / positive halves, 3 - 5 variants with abs / sign checks), 6 - 7 the
// digital value (vtable +0x08). Target 0 writes the axis directly (clamped to -1..1), targets 1 / 2
// ramp the axis towards -1 / +1, targets 3 / 4 set or clear button bit m_targetIndex (bits 0 - 7 in
// m_buttons[1], 8 - 15 in m_buttons[0]) against a 0.5 threshold. Axes without input return to centre
// (m_unk0x28 == 1: by the return step, == 2: halved), then are stored as (char) (value * 127).
// Recording records copy the manager's m_frame into m_lastFrame. Returns 1.
// Helpers of PollInputDevice (compiler-inlined in the original). The jump-table cases are in the original's
// layout order 3, 4, 5, 0, 1, 2, 6, 7; the dec-chain switches are in value order (VC6 lays them out reversed).
// Button p_index on when p_value >= 0.5 (the original compares a float at every site).
static inline void FUN_inline_SetButton(cController* p_record, int p_index, float p_value)
{
	if (p_index <= 7) {
		if (p_value < 0.5f) {
			p_record->m_state.m_buttons[1] &= ~(unsigned char) (1 << p_index);
		}
		else {
			p_record->m_state.m_buttons[1] |= (unsigned char) (1 << p_index);
		}
	}
	else {
		if (p_value < 0.5f) {
			p_record->m_state.m_buttons[0] &= ~(unsigned char) (1 << (p_index - 8));
		}
		else {
			p_record->m_state.m_buttons[0] |= (unsigned char) (1 << (p_index - 8));
		}
	}
}

static inline void FUN_inline_SetAxis(cController* p_record, int p_index, float p_value)
{
	if (p_value < -1.0f) {
		p_value = -1.0f;
	}
	else if (p_value > 1.0f) {
		p_value = 1.0f;
	}
	p_record->m_state.m_d[p_index] = (signed char) (int) (p_value * 127.0f);
}

// Key ramp on an axis towards +1 / -1.
static inline void FUN_inline_RampUp(float* p_axis, float p_step)
{
	float v = p_step + *p_axis;
	if (v >= 1.0f) {
		v = 1.0f;
	}
	*p_axis = v;
}

static inline void FUN_inline_RampDown(float* p_axis, float p_step)
{
	float v = *p_axis - p_step;
	if (v <= -1.0f) {
		v = -1.0f;
	}
	*p_axis = v;
}

// The manager's last sampled frame (the original loads it through the return register).
static inline unsigned int FUN_inline_GetFrame(cControlInterface* p_mgr)
{
	return p_mgr->m_frame;
}

// FUNCTION: LEGORACERS2 0x4b86f0
int cControlInterface::PollInputDevice(cController* p_record, unsigned int p_frames)
{
	cControlInterface* mgr = this;
	sRawInput latest = *p_record->GetLastUsedData();
	float frames = (float) (int) p_frames;
	float rampStep = frames * m_unk0x20;
	float returnStep = frames * m_unk0x24;

	if (p_record->m_isRemote != 0) {
		return 0;
	}

	// flags: bit 0 = the axis has a bound input, bit 1 = a key drove it this frame
	unsigned int flags[2];
	float value[2];
	unsigned int i;
	for (i = 0; i < 2; i++) {
		flags[i] = 0;
		value[i] = latest.GetAxis(i);
	}

	int snap;
	if (p_record->m_doesNotReplay == 0 && gpControlInterface->m_paused == 0) {
		snap = 0;
	}
	else {
		snap = 1;
	}

	for (unsigned int n = 0; n < (unsigned int) p_record->NumMappings; n++) {
		sControllerBinding* binding = p_record->GetMapping(n);
		cInputDevice* device = p_record->m_pInputDevice;
		if (!device) {
			switch (binding->m_deviceType) {
			case tKeyboard:
				device = mgr->m_unk0x5c;
				break;
			case tMouse:
				device = mgr->m_unk0x60;
				break;
			case tJoystick:
				device = gpInputSystem->GetNextDevice(binding->m_deviceId, tJoystick);
				break;
			default:
				continue;
			}
			if (!device) {
				continue;
			}
		}

		switch (binding->m_sourceControlType) {
		case tSourceControlAnalogAxis: {
			float v = device->GetAxisPosition(binding->m_inputIndex);
			if (binding->m_destControlType != tDestControlAxis) {
				if (binding->m_destControlType > tDestControlAxisPositive && binding->m_destControlType <= tDestControlAnalogButton) {
					FUN_inline_SetButton(p_record, binding->m_targetIndex, v * 0.5f + 1.0f);
				}
			}
			else {
				FUN_inline_SetAxis(p_record, binding->m_targetIndex, v);
			}
			break;
		}
		case tSourceControlAnalogAxisNegative: {
			float v = device->GetAxisPosition(binding->m_inputIndex);
			if (v < 0.0f) {
				if (binding->m_destControlType != tDestControlAxis) {
					if (binding->m_destControlType > tDestControlAxisPositive && binding->m_destControlType <= tDestControlAnalogButton) {
						FUN_inline_SetButton(p_record, binding->m_targetIndex, v * -1.0f);
					}
				}
				else {
					FUN_inline_SetAxis(p_record, binding->m_targetIndex, v);
				}
			}
			break;
		}
		case tSourceControlAnalogAxisPositive: {
			float v = device->GetAxisPosition(binding->m_inputIndex);
			if (!(v < 0.0f)) {
				if (binding->m_destControlType != tDestControlAxis) {
					if (binding->m_destControlType > tDestControlAxisPositive && binding->m_destControlType <= tDestControlAnalogButton) {
						FUN_inline_SetButton(p_record, binding->m_targetIndex, v);
					}
				}
				else {
					FUN_inline_SetAxis(p_record, binding->m_targetIndex, v);
				}
			}
			break;
		}
		case tSourceControlDigitalAxis: {
			float v = device->GetAxisPosition(binding->m_inputIndex);
			switch (binding->m_destControlType) {
			case tDestControlAxis:
				flags[binding->m_targetIndex] |= 1;
				if (v >= 0.5f) {
					flags[binding->m_targetIndex] |= 2;
					if (snap) {
						value[binding->m_targetIndex] = 1.0f;
					}
					else {
						FUN_inline_RampUp(&value[binding->m_targetIndex], rampStep);
					}
				}
				else if (v <= -0.5f) {
					flags[binding->m_targetIndex] |= 2;
					if (snap) {
						value[binding->m_targetIndex] = -1.0f;
					}
					else {
						FUN_inline_RampDown(&value[binding->m_targetIndex], rampStep);
					}
				}
				break;
			case tDestControlAnalogButton:
				v = FUN_inline_AbsBits(v);
				FUN_inline_SetButton(p_record, binding->m_targetIndex, v);
				break;
			case tDestControlDigitalButton:
				v = FUN_inline_AbsBits(v);
				FUN_inline_SetButton(p_record, binding->m_targetIndex, v >= 0.5f ? 1.0f : 0.0f);
				break;
			}
			break;
		}
		case tSourceControlDigitalAxisNegative: {
			float v = device->GetAxisPosition(binding->m_inputIndex);
			if (binding->m_destControlType != tDestControlAxis) {
				if (binding->m_destControlType > tDestControlAxisPositive && binding->m_destControlType <= tDestControlAnalogButton) {
					if (v <= -0.5f) {
						FUN_inline_SetButton(p_record, binding->m_targetIndex, -v);
					}
				}
			}
			else {
				flags[binding->m_targetIndex] |= 1;
				if (v <= -0.5f) {
					flags[binding->m_targetIndex] |= 2;
					if (snap) {
						value[binding->m_targetIndex] = -1.0f;
					}
					else {
						FUN_inline_RampDown(&value[binding->m_targetIndex], rampStep);
					}
				}
			}
			break;
		}
		case tSourceControlDigitalAxisPositive: {
			float v = device->GetAxisPosition(binding->m_inputIndex);
			if (binding->m_destControlType != tDestControlAxis) {
				if (binding->m_destControlType > tDestControlAxisPositive && binding->m_destControlType <= tDestControlAnalogButton) {
					if (v >= 0.5f) {
						FUN_inline_SetButton(p_record, binding->m_targetIndex, 1.0f);
					}
				}
			}
			else {
				flags[binding->m_targetIndex] |= 1;
				if (v >= 0.5f) {
					flags[binding->m_targetIndex] |= 2;
					if (snap) {
						value[binding->m_targetIndex] = 1.0f;
					}
					else {
						FUN_inline_RampUp(&value[binding->m_targetIndex], rampStep);
					}
				}
			}
			break;
		}
		case tSourceControlDigitalButton: {
			float v = device->GetButton(binding->m_inputIndex);
			switch (binding->m_destControlType) {
			case tDestControlAxisNegative:
				flags[binding->m_targetIndex] |= 1;
				if (v >= 0.5f) {
					flags[binding->m_targetIndex] |= 2;
					if (snap) {
						value[binding->m_targetIndex] = -1.0f;
					}
					else {
						FUN_inline_RampDown(&value[binding->m_targetIndex], rampStep);
					}
				}
				break;
			case tDestControlAxisPositive:
				flags[binding->m_targetIndex] |= 1;
				if (v >= 0.5f) {
					flags[binding->m_targetIndex] |= 2;
					if (snap) {
						value[binding->m_targetIndex] = 1.0f;
					}
					else {
						FUN_inline_RampUp(&value[binding->m_targetIndex], rampStep);
					}
				}
				break;
			case tDestControlDigitalButton:
			case tDestControlAnalogButton:
				FUN_inline_SetButton(p_record, binding->m_targetIndex, v);
				break;
			}
			break;
		}
		case tSourceControlAnalogButton: {
			float v = device->GetButton(binding->m_inputIndex);
			switch (binding->m_destControlType) {
			case tDestControlAxisNegative:
				FUN_inline_SetAxis(p_record, binding->m_targetIndex, v * -1.0f);
				break;
			case tDestControlAxisPositive:
				FUN_inline_SetAxis(p_record, binding->m_targetIndex, v);
				break;
			case tDestControlDigitalButton:
			case tDestControlAnalogButton:
				FUN_inline_SetButton(p_record, binding->m_targetIndex, v);
				break;
			}
			break;
		}
		}
	}

	for (i = 0; i < 2; i++) {
		if (flags[i] == 1) {
			if (snap) {
				value[i] = 0.0f;
			}
			else {
				switch (mgr->m_unk0x28) {
				case 1:
					if (value[i] < 0.0f) {
						float v = returnStep + value[i];
						if (!(v < 0.0f)) {
							v = 0.0f;
						}
						value[i] = v;
					}
					else if (value[i] > 0.0f) {
						float v = value[i] - returnStep;
						if (v <= 0.0f) {
							v = 0.0f;
						}
						value[i] = v;
					}
					break;
				case 2:
					value[i] = value[i] * 0.5f;
					break;
				}
			}
		}

		if (flags[i] != 0) {
			FUN_inline_SetAxis(p_record, i, value[i]);
		}
	}

	if (p_record->m_record != 0) {
		p_record->m_lastFrame = FUN_inline_GetFrame(mgr);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4b8f40
void cControlInterface::FUN_004b8f40(int p_paused)
{
	if (m_paused == p_paused) {
		return;
	}

	if (p_paused == 1) {
		GetTime(m_pauseTime);
	}
	else {
		sControllerTime now;
		now.m_real.m_sec = 0;
		now.m_real.m_usec = 0;
		now.m_game.m_sec = 0;
		now.m_game.m_usec = 0;
		now.m_ticks = 0;
		now.m_gameTicks = 0;
		GetTime(now);

		// time spent paused = now - the time the pause started
		FUN_inline_TimeSub(&now.m_real, &m_pauseTime.m_real);
		FUN_inline_TimeAdd(&m_pausedTime, &now.m_real);
		now.m_ticks -= m_pauseTime.m_ticks;
		m_pausedTicks += now.m_ticks;
	}
	m_paused = p_paused;
}

// FUNCTION: LEGORACERS2 0x4b9030
void cControlInterface::StartRetry()
{
	GetTime(m_unk0x9c);
}

// FUNCTION: LEGORACERS2 0x4b9040
void cControlInterface::GetRetryTime(unsigned int* p_sec, unsigned int* p_usec)
{
	gpTimer()->GetTimeInMicroSeconds(&m_unk0xb4.m_sec, &m_unk0xb4.m_usec);
	unsigned int* usec = &m_unk0xb4.m_usec;
	sControllerTimeVal* t = &m_unk0xb4;
	t->m_usec -= m_unk0x9c.m_real.m_usec;
	while (t->m_usec & 0x80000000) {
		t->m_usec += 1000000;
		t->m_sec--;
	}

	t->m_sec -= m_unk0x9c.m_real.m_sec;
	*p_sec = m_unk0xb4.m_sec;
	*p_usec = *usec;
}

// FUNCTION: LEGORACERS2 0x4b90b0
void cControlInterface::SaveController(int p_a, const char* p_name)
{
	int result;
	cFile file(p_name, tFileWrite, &result);
	if (result != 0) {
		int header[4];
		header[0] = 0x12344321;
		header[1] = 1;
		if (m_frame == -1) {
			header[2] = 0;
			header[3] = 0;
		}
		else {
			header[2] = m_numRecords;
			header[3] = m_frame + 1;
		}
		file.Write(header, 0x10);

		for (int i = 0; i < m_numRecords; i++) {
			int flag;
			if (m_records[i]->m_valid == 1 && m_records[i]->m_history != 0) {
				flag = 1;
				file.Write(&flag, 4);
				file.Write(m_records[i]->m_history, 0x10000);
			}
			else {
				flag = 0;
				file.Write(&flag, 4);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b9190
void cControlInterface::LoadController(int p_a, const char* p_name)
{
	int result;
	cFile file(p_name, tFileRead, &result);
	if (result != 0) {
		int header[4];
		file.Read(header, 0x10, 1);
		if (header[0] == 0x12344321 && header[1] == 1 && header[2] == m_numRecords) {
			Restart(0);
			for (int i = 0; i < m_numRecords; i++) {
				int flag;
				file.Read(&flag, 4, 1);
				if (flag == 1) {
					m_records[i]->m_record = 0;
					file.Read(m_records[i]->m_history, 0x10000, 1);
				}
			}
		}

		if (header[3] == 0) {
			m_frame = -1;
		}
		else {
			m_frame = header[3] - 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b9280
int cControlInterface::ReplayAllowed()
{
	int ok = 1;
	for (int i = 0; i < m_numRecords; i++) {
		if (m_records[i]->m_valid == 0) {
			ok = 0;
		}
	}
	return ok;
}

// FUNCTION: LEGORACERS2 0x4b92b0
void sEdgeControlData::CalculateEdgeValues(sRawInput& p_raw)
{
	unsigned int oldButtons = m_buttons;
	unsigned int oldStick = AxesBits;
	m_buttons = (p_raw.m_buttons[0] << 8) | p_raw.m_buttons[1];
	float x = p_raw.GetAxis(0);
	float y = p_raw.GetAxis(1);
	AxesBits = 0;
	if (x < -0.5f) {
		AxesBits = 1;
	}
	else if (x > 0.5f) {
		AxesBits = 2;
	}

	if (y < -0.5f) {
		AxesBits |= 4;
	}
	else if (y > 0.5f) {
		AxesBits |= 8;
	}

	m_pressed = ~oldButtons & m_buttons;
	EdgeAxesBits = ~oldStick & AxesBits;
}

// FUNCTION: LEGORACERS2 0x4b9370
void sEdgeControlData::MergeControlData(const sEdgeControlData& p_other)
{
	m_buttons |= p_other.m_buttons;
	m_pressed |= p_other.m_pressed;
	AxesBits |= p_other.AxesBits;
	EdgeAxesBits |= p_other.EdgeAxesBits;
}

// Empty on PC (cControlInterface::Restart calls it on every record; no PS2 call there: compiled out).
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cController::FUN_00479030()
{
}
