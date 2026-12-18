#include "controller.h"

#include <math.h>
#include "file.h"
#include "inputstate.h"
#include "maths.h"
#include "memmanager.h"
#include "network.h"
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
		m_history = (cControlData*) cMemorySystem::GetMemorySys()->GetMemory(0x10000, "Controller Data");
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
	m_physicsTick = 0;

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
void cControlInterface::Shutdown()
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
void cController::AddNewMapping(const cControllerMapper& p_binding)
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

	cControllerMapper* binding = GetMapping(0);
	if (m_pInputDevice) {
		return m_pInputDevice;
	}

	switch (binding->m_deviceType) {
	case tKeyboard:
		return gpControlInterface->m_keyboard;
	case tMouse:
		return gpControlInterface->m_mouse;
	case tJoystick:
		return gpInputSystem->GetNextDevice(binding->m_deviceId, tJoystick);
	}

	return NULL;
}

// FUNCTION: LEGORACERS2 0x4b7e30
cControllerMapper* cController::GetMapping(unsigned int p_index)
{
	return &ControlMappings[p_index];
}

// FUNCTION: LEGORACERS2 0x4b7e40
cControlData* cController::GetData(unsigned int p_frame)
{
	if (p_frame > m_lastFrame) {
		static cControlData NullData; // PS2 name (Control Generic.cpp NullData$555/$743)
		return &NullData;
	}

	return &m_history[p_frame & 0x3fff];
}

// 0x4b7ea0: compiler-generated destructor thunk for NullData, registered with atexit.

// FUNCTION: LEGORACERS2 0x4b7eb0
cControlData* cController::GetLastUsedData()
{
	if (m_history == NULL) {
		return &m_state;
	}

	static cControlData NullData; // PS2 name (Control Generic.cpp NullData$555/$743)
	if (m_lastFrame == -1) {
		return &NullData;
	}

	return GetData(m_lastFrame);
}

// 0x4b7f10: compiler-generated destructor thunk for NullData, registered with atexit.

// FUNCTION: LEGORACERS2 0x4b7f20
void cController::AddNewData(const cControlData* p_state, unsigned int p_from, unsigned int p_to)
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
		cControllerMapper buttons[12];
		cControllerMapper axes[2];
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
void cControlInterface::AddNewMapping(cObject* p_owner, int p_device, const cControllerMapper& p_binding)
{
	GetController(p_owner, p_device, 0, 1)->AddNewMapping(p_binding);
}

// FUNCTION: LEGORACERS2 0x4b8250
void cControlInterface::ReadController(cObject* p_owner, cControlData& p_state, int p_device, int p_live)
{
	static cControlData NullData;

	unsigned int frame = m_physicsTick / m_ticksPerFrame;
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
					cControlData state = *record->GetData(frame);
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

	if (m_mirrorSteering == 1) {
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

// FUNCTION: LEGORACERS2 0x4b8460
void cControlInterface::GetTime(cPhysicsTimeInfo& p_time)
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
	p_time.m_game.Subtract(m_pausedTime);
	p_time.m_gameTicks = p_time.m_ticks;
	p_time.m_gameTicks -= m_pausedTicks;
}

// FUNCTION: LEGORACERS2 0x4b8520
void cControlInterface::GetCompletelyRealTimePhysicsFrame(unsigned int* p_sec, unsigned int* p_usec, unsigned int* p_ticks)
{
	cPhysicsTimeInfo time;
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
		m_keyboard = gpInputSystem->GetNextDevice(0, tKeyboard);
		m_mouse = gpInputSystem->GetNextDevice(0, tMouse);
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

// Key ramp on an axis towards +1 / -1.
static inline void RampUp(float* p_axis, float p_step)
{
	float v = p_step + *p_axis;
	if (v >= 1.0f) {
		v = 1.0f;
	}
	*p_axis = v;
}

static inline void RampDown(float* p_axis, float p_step)
{
	float v = *p_axis - p_step;
	if (v <= -1.0f) {
		v = -1.0f;
	}
	*p_axis = v;
}

// FUNCTION: LEGORACERS2 0x4b86f0
int cControlInterface::PollInputDevice(cController* p_record, unsigned int p_frames)
{
	cControlInterface* mgr = this;
	cControlData latest = *p_record->GetLastUsedData();
	float frames = (float) (int) p_frames;
	float rampStep = frames * m_keyRampStep;
	float returnStep = frames * m_keyReturnStep;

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
		cControllerMapper* binding = p_record->GetMapping(n);
		cInputDevice* device = p_record->m_pInputDevice;
		if (!device) {
			switch (binding->m_deviceType) {
			case tKeyboard:
				device = mgr->m_keyboard;
				break;
			case tMouse:
				device = mgr->m_mouse;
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
					p_record->m_state.SetButton(binding->m_targetIndex, v * 0.5f + 1.0f);
				}
			}
			else {
				p_record->m_state.SetAxis(binding->m_targetIndex, v);
			}
			break;
		}
		case tSourceControlAnalogAxisNegative: {
			float v = device->GetAxisPosition(binding->m_inputIndex);
			if (v < 0.0f) {
				if (binding->m_destControlType != tDestControlAxis) {
					if (binding->m_destControlType > tDestControlAxisPositive && binding->m_destControlType <= tDestControlAnalogButton) {
						p_record->m_state.SetButton(binding->m_targetIndex, v * -1.0f);
					}
				}
				else {
					p_record->m_state.SetAxis(binding->m_targetIndex, v);
				}
			}
			break;
		}
		case tSourceControlAnalogAxisPositive: {
			float v = device->GetAxisPosition(binding->m_inputIndex);
			if (!(v < 0.0f)) {
				if (binding->m_destControlType != tDestControlAxis) {
					if (binding->m_destControlType > tDestControlAxisPositive && binding->m_destControlType <= tDestControlAnalogButton) {
						p_record->m_state.SetButton(binding->m_targetIndex, v);
					}
				}
				else {
					p_record->m_state.SetAxis(binding->m_targetIndex, v);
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
						RampUp(&value[binding->m_targetIndex], rampStep);
					}
				}
				else if (v <= -0.5f) {
					flags[binding->m_targetIndex] |= 2;
					if (snap) {
						value[binding->m_targetIndex] = -1.0f;
					}
					else {
						RampDown(&value[binding->m_targetIndex], rampStep);
					}
				}
				break;
			case tDestControlAnalogButton:
				v = AbsBits(v);
				p_record->m_state.SetButton(binding->m_targetIndex, v);
				break;
			case tDestControlDigitalButton:
				v = AbsBits(v);
				p_record->m_state.SetButton(binding->m_targetIndex, v >= 0.5f ? 1.0f : 0.0f);
				break;
			}
			break;
		}
		case tSourceControlDigitalAxisNegative: {
			float v = device->GetAxisPosition(binding->m_inputIndex);
			if (binding->m_destControlType != tDestControlAxis) {
				if (binding->m_destControlType > tDestControlAxisPositive && binding->m_destControlType <= tDestControlAnalogButton) {
					if (v <= -0.5f) {
						p_record->m_state.SetButton(binding->m_targetIndex, -v);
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
						RampDown(&value[binding->m_targetIndex], rampStep);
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
						p_record->m_state.SetButton(binding->m_targetIndex, 1.0f);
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
						RampUp(&value[binding->m_targetIndex], rampStep);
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
						RampDown(&value[binding->m_targetIndex], rampStep);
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
						RampUp(&value[binding->m_targetIndex], rampStep);
					}
				}
				break;
			case tDestControlDigitalButton:
			case tDestControlAnalogButton:
				p_record->m_state.SetButton(binding->m_targetIndex, v);
				break;
			}
			break;
		}
		case tSourceControlAnalogButton: {
			float v = device->GetButton(binding->m_inputIndex);
			switch (binding->m_destControlType) {
			case tDestControlAxisNegative:
				p_record->m_state.SetAxis(binding->m_targetIndex, v * -1.0f);
				break;
			case tDestControlAxisPositive:
				p_record->m_state.SetAxis(binding->m_targetIndex, v);
				break;
			case tDestControlDigitalButton:
			case tDestControlAnalogButton:
				p_record->m_state.SetButton(binding->m_targetIndex, v);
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
				switch (mgr->m_axisReturnMode) {
				case tAxisReturnStep:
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
				case tAxisReturnHalve:
					value[i] = value[i] * 0.5f;
					break;
				}
			}
		}

		if (flags[i] != 0) {
			p_record->m_state.SetAxis(i, value[i]);
		}
	}

	if (p_record->m_record != 0) {
		p_record->m_lastFrame = mgr->GetFrame();
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4b8f40
void cControlInterface::SetPaused(int p_paused)
{
	if (m_paused == p_paused) {
		return;
	}

	if (p_paused == 1) {
		GetTime(m_pauseTime);
	}
	else {
		cPhysicsTimeInfo now;
		now.m_real.m_sec = 0;
		now.m_real.m_usec = 0;
		now.m_game.m_sec = 0;
		now.m_game.m_usec = 0;
		now.m_ticks = 0;
		now.m_gameTicks = 0;
		GetTime(now);

		// time spent paused = now - the time the pause started
		now.m_real.Subtract(m_pauseTime.m_real);
		m_pausedTime.Add(now.m_real);
		now.m_ticks -= m_pauseTime.m_ticks;
		m_pausedTicks += now.m_ticks;
	}
	m_paused = p_paused;
}

// FUNCTION: LEGORACERS2 0x4b9030
void cControlInterface::StartRetry()
{
	GetTime(m_retryStart);
}

// FUNCTION: LEGORACERS2 0x4b9040
void cControlInterface::GetRetryTime(unsigned int* p_sec, unsigned int* p_usec)
{
	gpTimer()->GetTimeInMicroSeconds(&m_retryElapsed.m_sec, &m_retryElapsed.m_usec);
	unsigned int* usec = &m_retryElapsed.m_usec;
	sControllerTimeVal* t = &m_retryElapsed;
	t->m_usec -= m_retryStart.m_real.m_usec;
	while (t->m_usec & 0x80000000) {
		t->m_usec += 1000000;
		t->m_sec--;
	}

	t->m_sec -= m_retryStart.m_real.m_sec;
	*p_sec = m_retryElapsed.m_sec;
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
void sEdgeControlData::CalculateEdgeValues(cControlData& p_raw)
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

// Empty on PC (cControlInterface::Restart calls it on every record).
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cController::FUN_00479030()
{
}
