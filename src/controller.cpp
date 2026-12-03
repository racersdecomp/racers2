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
	m_unk0x168 = NULL;
	m_lastFrame = -1;
	m_record = p_record;
	m_unk0x174 = p_record == 0;
	m_unk0x178 = 0;

	if (p_record) {
		m_history = (sControllerState*) cMemorySystem::GetMemorySys()->GetMemory(0x10000, "Controller Data");
	}
}

// FUNCTION: LEGORACERS2 0x4b7c20
cController::~cController()
{
	if (m_history) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->Free(m_history);
	}

	m_history = NULL;
}

// FUNCTION: LEGORACERS2 0x4b7c50
void cControlInterface::FUN_004b7c50(unsigned int p_rate, unsigned int p_ticksPerFrame)
{
	m_ticksPerFrame = p_ticksPerFrame;
	m_rate = p_rate;
	m_frameOffset = 0;
	VTable0x00();
}

// FUNCTION: LEGORACERS2 0x4b7c70
int cControlInterface::FUN_004b7c70(int p_keep)
{
	HANDLE token = VTable0x08();
	while (!token) {
		token = VTable0x08();
	}

	m_paused = 0;
	m_pausedTicks = 0;
	m_pausedTime.m_sec = 0;
	m_pausedTime.m_usec = 0;
	m_unk0x18 = 0;

	int i;
	for (i = 0; i < m_numRecords; i++) {
		if (p_keep == 1 || m_records[i]->m_unk0x174 == 1) {
			m_records[i]->m_record = 0;
		}
		else {
			m_records[i]->m_record = 1;
		}

		((cSecondaryEffectsManager*) m_records[i])->cSecondaryEffectsManager::Render();
		m_records[i]->m_valid = 1;
	}

	if (p_keep == 0) {
		m_frame = -1;
		for (i = 0; i < m_numRecords; i++) {
			m_records[i]->m_lastFrame = -1;
		}
	}

	VTable0x0c(token);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4b7d40
void cControlInterface::FUN_004b7d40()
{
	VTable0x04();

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
void cController::FUN_004b7da0(const sControllerBinding* p_binding)
{
	ControlMappings[NumMappings] = *p_binding;
	NumMappings++;
}

// FUNCTION: LEGORACERS2 0x4b7dd0
cControllerInputDevice* cController::GetRealDevice()
{
	if (NumMappings == 0) {
		return NULL;
	}

	sControllerBinding* binding = FUN_004b7e30(0);
	if (m_unk0x168) {
		return m_unk0x168;
	}

	switch (binding->m_deviceType) {
	case tKeyboard:
		return gpControlInterface->m_unk0x5c;
	case tMouse:
		return gpControlInterface->m_unk0x60;
	case tJoystick:
		return gpInputSystem->VTable0x10(binding->m_deviceId, tJoystick);
	}

	return NULL;
}

// FUNCTION: LEGORACERS2 0x4b7e30
sControllerBinding* cController::FUN_004b7e30(int p_index)
{
	return &ControlMappings[p_index];
}

// FUNCTION: LEGORACERS2 0x4b7e40
sControllerState* cController::GetData(unsigned int p_frame)
{
	if (p_frame > m_lastFrame) {
		static sControllerState NullData; // PS2 name (Control Generic.cpp NullData$555/$743)
		return &NullData;
	}

	return &m_history[p_frame & 0x3fff];
}

// 0x4b7ea0: compiler-generated destructor thunk for NullData, registered with atexit.

// FUNCTION: LEGORACERS2 0x4b7eb0
sControllerState* cController::FUN_004b7eb0()
{
	if (m_history == NULL) {
		return &m_state;
	}

	static sControllerState NullData; // PS2 name (Control Generic.cpp NullData$555/$743)
	if (m_lastFrame == -1) {
		return &NullData;
	}

	return GetData(m_lastFrame);
}

// 0x4b7f10: compiler-generated destructor thunk for NullData, registered with atexit.

// FUNCTION: LEGORACERS2 0x4b7f20
void cController::AddNewData(const sControllerState* p_state, unsigned int p_from, unsigned int p_to)
{
	for (; p_from <= p_to; p_from++) {
		m_history[p_from & 0x3fff] = *p_state;
	}

	if (p_to >= 0x4000) {
		m_valid = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4b7f60
cController* cControlInterface::GetController(void* p_owner, int p_device, int p_create, int p_record)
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
void cControlInterface::ReassignController(void* p_owner, void* p_newOwner, int p_device, int p_newDevice)
{
	GetController(p_owner, p_device, 0, 1)->AssignObject(p_newOwner, p_newDevice, 1);
}

// FUNCTION: LEGORACERS2 0x4b8040
void cControlInterface::AssignControls(void* p_owner, int p_device, int p_record, int p_defaults)
{
	GetController(p_owner, p_device, 1, p_record)->m_unk0x168 = NULL;

	if (p_defaults) {
		sControllerBinding buttons[12];
		sControllerBinding axes[2];
		int i;

		if (gpInputSystem->VTable0x10(p_device, tJoystick)) {
			for (i = 0; i < 2; i++) {
				axes[i].m_target = 0;
				axes[i].m_targetIndex = i & 1;
				axes[i].m_deviceType = tJoystick;
				axes[i].m_deviceId = p_device;
				axes[i].m_inputType = 0;
				axes[i].m_inputIndex = i & 1;
			}

			for (i = 0; i < 12; i++) {
				buttons[i].m_target = 3;
				buttons[i].m_targetIndex = i;
				buttons[i].m_deviceType = tJoystick;
				buttons[i].m_deviceId = p_device;
				buttons[i].m_inputType = 6;
				buttons[i].m_inputIndex = i;
			}
		}
		else {
			unsigned char axisKeys[2] = {0x2c, 0x2d};
			unsigned char buttonKeys[12] = {0x27, 0x28, 0x34, 2, 3, 4};

			for (i = 0; i < 2; i++) {
				axes[i].m_target = (i & 1) ? 2 : 1;
				axes[i].m_targetIndex = 0;
				axes[i].m_deviceType = tKeyboard;
				axes[i].m_deviceId = 0;
				axes[i].m_inputType = 6;
				axes[i].m_inputIndex = axisKeys[i];
			}

			for (i = 0; i < 12; i++) {
				buttons[i].m_target = 3;
				buttons[i].m_targetIndex = i;
				buttons[i].m_deviceType = tKeyboard;
				buttons[i].m_deviceId = 0;
				buttons[i].m_inputType = 6;
				buttons[i].m_inputIndex = buttonKeys[i];
			}
		}

		for (i = 0; i < 2; i++) {
			AddNewMapping(p_owner, p_device, &axes[i]);
		}

		for (i = 0; i < 12; i++) {
			AddNewMapping(p_owner, p_device, &buttons[i]);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b8220
void cControlInterface::AddNewMapping(void* p_owner, int p_device, const sControllerBinding* p_binding)
{
	GetController(p_owner, p_device, 0, 1)->FUN_004b7da0(p_binding);
}

// FUNCTION: LEGORACERS2 0x4b8250
void cControlInterface::ReadController(void* p_owner, sControllerState* p_state, int p_device, int p_live)
{
	static sControllerState NullData;

	unsigned int frame = m_unk0x18 / m_ticksPerFrame;
	cController* record = GetController(p_owner, p_device, 0, 1);
	*p_state = NullData;

	if (record) {
		if (record->m_unk0x178 && frame > m_frameOffset && gpNetworkManager->VTable0x80() &&
			!gpNetworkManager->VTable0x78(record, frame - m_frameOffset)) {
			gpNetworkManager->VTable0x7c(record, frame - m_frameOffset);
		}

		if (m_paused == 1 || record->m_unk0x174 == 1 || p_live == 1) {
			PollInputDevices(1);
			*p_state = record->m_state;
		}
		else {
			if (record->m_unk0x178 == 0) {
				while (frame > m_frame || m_frame == -1) {
					if (record->m_record != 1) {
						return;
					}

					PollInputDevices(0);
				}
			}

			if (record->m_record == 1) {
				if (gpNetworkManager->VTable0x80() && record->m_unk0x178 == 0) {
					sControllerState state = *record->GetData(frame);
					gpNetworkManager->VTable0x70(record, &state, frame);
				}

				if (frame < m_frameOffset) {
					*p_state = NullData;
				}
				else {
					*p_state = *record->GetData(frame - m_frameOffset);
				}
			}
			else {
				*p_state = *record->GetData(frame);
			}
		}
	}

	if (m_unk0x68 == 1) {
		float axis = p_state->m_axis[0] * (-1.0f / 127.0f);
		if (axis < -1.0f) {
			axis = -1.0f;
		}
		else if (axis > 1.0f) {
			axis = 1.0f;
		}

		p_state->m_axis[0] = axis * 127.0f;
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

// FUNCTION: LEGORACERS2 0x4b8460
void cControlInterface::FUN_004b8460(sControllerTime* p_time)
{
	cMDTimer* timer = gpTimer();
	timer->VTable0x0c(&p_time->m_real.m_sec, &p_time->m_real.m_usec);
	p_time->m_ticks = p_time->m_real.m_usec * m_rate / 1000000 + p_time->m_real.m_sec * m_rate;

	if (m_paused == 1) {
		p_time->m_game.m_sec = m_pauseTime.m_game.m_sec;
		p_time->m_game.m_usec = m_pauseTime.m_game.m_usec;
		p_time->m_gameTicks = m_pauseTime.m_gameTicks;
		return;
	}

	p_time->m_game = p_time->m_real;
	FUN_inline_TimeSub(&p_time->m_game, &m_pausedTime);
	p_time->m_gameTicks = p_time->m_ticks;
	p_time->m_gameTicks -= m_pausedTicks;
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
	FUN_004b8460(&time);
	*p_sec = time.m_game.m_sec;
	*p_usec = time.m_game.m_usec;
	*p_ticks = time.m_gameTicks;
}

// FUNCTION: LEGORACERS2 0x4b8570
unsigned int cControlInterface::FUN_004b8570()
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
	HANDLE token = VTable0x08();
	if (!token) {
		return 0;
	}

	unsigned int frame = FUN_004b8570();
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
		m_unk0x5c = gpInputSystem->VTable0x10(0, tKeyboard);
		m_unk0x60 = gpInputSystem->VTable0x10(0, tMouse);
		gpInputSystem->VTable0x0c();

		for (i = 0; i < m_numRecords; i++) {
			cController* record = m_records[i];
			if (record->m_unk0x178 == 0) {
				for (int k = 0; k < 2; k++) {
					record->m_state.m_axis[k] = 0;
				}
				record->m_state.m_buttonsHi = 0;
				record->m_state.m_buttonsLo = 0;
				PollInputDevice(record, count);
			}
		}
	}

	if (newFrames == 1) {
		for (i = 0; i < m_numRecords; i++) {
			cController* record = m_records[i];
			if (record->m_record == 1 && record->m_unk0x174 == 0 && record->m_unk0x178 == 0) {
				record->AddNewData(&record->m_state, first, last);
			}
		}
	}

	VTable0x0c(token);
	return newFrames;
}

// Samples p_record's bindings into p_record->m_state (2061 bytes; rewritten from the original's block map, L4b).
// Returns 0 if m_unk0x178 is set; otherwise starts from the latest recorded axes
// (FUN_004b7eb0, * 1/127), uses m_unk0x20 * p_frames as the key ramp step and m_unk0x24 * p_frames
// as the return step, snaps instead of ramping when the record is live (m_unk0x174) or
// gpControlInterface->m_paused is set. For each binding it finds the device (m_unk0x168, else by
// m_deviceType) and switches on m_inputType: 0 - 5 read the analogue value (device vtable +0x0c;
// 1 / 2 are the negative / positive halves, 3 - 5 variants with abs / sign checks), 6 - 7 the
// digital value (vtable +0x08). Target 0 writes the axis directly (clamped to -1..1), targets 1 / 2
// ramp the axis towards -1 / +1, targets 3 / 4 set or clear button bit m_targetIndex (bits 0 - 7 in
// m_buttonsLo, 8 - 15 in m_buttonsHi) against a 0.5 threshold. Axes without input return to centre
// (m_unk0x28 == 1: by the return step, == 2: halved), then are stored as (char) (value * 127).
// Recording records copy the manager's m_frame into m_lastFrame. Returns 1.
// Helpers of PollInputDevice (compiler-inlined in the original). The jump-table cases are in the original's
// layout order 3, 4, 5, 0, 1, 2, 6, 7; the dec-chain switches are in value order (VC6 lays them out reversed).
// Button p_index on when p_value >= 0.5 (the original compares a float at every site).
static inline void FUN_inline_SetButton(cController* p_record, int p_index, float p_value)
{
	if (p_index <= 7) {
		if (p_value < 0.5f) {
			p_record->m_state.m_buttonsLo &= ~(unsigned char) (1 << p_index);
		}
		else {
			p_record->m_state.m_buttonsLo |= (unsigned char) (1 << p_index);
		}
	}
	else {
		if (p_value < 0.5f) {
			p_record->m_state.m_buttonsHi &= ~(unsigned char) (1 << (p_index - 8));
		}
		else {
			p_record->m_state.m_buttonsHi |= (unsigned char) (1 << (p_index - 8));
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
	p_record->m_state.m_axis[p_index] = (signed char) (int) (p_value * 127.0f);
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

// Absolute value through the float's bits (the original masks a copy; no fabs).
static inline float FUN_inline_ControllerAbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x4b86f0
int cControlInterface::PollInputDevice(cController* p_record, int p_frames)
{
	cControlInterface* mgr = this;
	sControllerState latest = *p_record->FUN_004b7eb0();
	float frames = (float) p_frames;
	float rampStep = frames * m_unk0x20;
	float returnStep = frames * m_unk0x24;

	if (p_record->m_unk0x178 != 0) {
		return 0;
	}

	// flags: bit 0 = the axis has a bound input, bit 1 = a key drove it this frame
	unsigned int flags[2];
	float value[2];
	unsigned int i;
	for (i = 0; i < 2; i++) {
		flags[i] = 0;
		value[i] = (float) latest.m_axis[i] * 0.007874016f;
	}

	int snap;
	if (p_record->m_unk0x174 == 0 && gpControlInterface->m_paused == 0) {
		snap = 0;
	}
	else {
		snap = 1;
	}

	for (unsigned int n = 0; n < (unsigned int) p_record->NumMappings; n++) {
		sControllerBinding* binding = p_record->FUN_004b7e30(n);
		cControllerInputDevice* device = p_record->m_unk0x168;
		if (!device) {
			switch (binding->m_deviceType) {
			case tKeyboard:
				device = mgr->m_unk0x5c;
				break;
			case tMouse:
				device = mgr->m_unk0x60;
				break;
			case tJoystick:
				device = gpInputSystem->VTable0x10(binding->m_deviceId, tJoystick);
				break;
			default:
				continue;
			}
			if (!device) {
				continue;
			}
		}

		switch (binding->m_inputType) {
		case 3: {
			float v = device->VTable0x0c(binding->m_inputIndex);
			if (binding->m_target != 0) {
				if (binding->m_target > 2 && binding->m_target <= 4) {
					FUN_inline_SetButton(p_record, binding->m_targetIndex, v * 0.5f + 1.0f);
				}
			}
			else {
				FUN_inline_SetAxis(p_record, binding->m_targetIndex, v);
			}
			break;
		}
		case 4: {
			float v = device->VTable0x0c(binding->m_inputIndex);
			if (v < 0.0f) {
				if (binding->m_target != 0) {
					if (binding->m_target > 2 && binding->m_target <= 4) {
						FUN_inline_SetButton(p_record, binding->m_targetIndex, v * -1.0f);
					}
				}
				else {
					FUN_inline_SetAxis(p_record, binding->m_targetIndex, v);
				}
			}
			break;
		}
		case 5: {
			float v = device->VTable0x0c(binding->m_inputIndex);
			if (!(v < 0.0f)) {
				if (binding->m_target != 0) {
					if (binding->m_target > 2 && binding->m_target <= 4) {
						FUN_inline_SetButton(p_record, binding->m_targetIndex, v);
					}
				}
				else {
					FUN_inline_SetAxis(p_record, binding->m_targetIndex, v);
				}
			}
			break;
		}
		case 0: {
			float v = device->VTable0x0c(binding->m_inputIndex);
			switch (binding->m_target) {
			case 0:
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
			case 4:
				v = FUN_inline_ControllerAbsBits(v);
				FUN_inline_SetButton(p_record, binding->m_targetIndex, v);
				break;
			case 3:
				v = FUN_inline_ControllerAbsBits(v);
				FUN_inline_SetButton(p_record, binding->m_targetIndex, v >= 0.5f ? 1.0f : 0.0f);
				break;
			}
			break;
		}
		case 1: {
			float v = device->VTable0x0c(binding->m_inputIndex);
			if (binding->m_target != 0) {
				if (binding->m_target > 2 && binding->m_target <= 4) {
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
		case 2: {
			float v = device->VTable0x0c(binding->m_inputIndex);
			if (binding->m_target != 0) {
				if (binding->m_target > 2 && binding->m_target <= 4) {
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
		case 6: {
			float v = device->VTable0x08(binding->m_inputIndex);
			switch (binding->m_target) {
			case 1:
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
			case 2:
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
			case 3:
			case 4:
				FUN_inline_SetButton(p_record, binding->m_targetIndex, v);
				break;
			}
			break;
		}
		case 7: {
			float v = device->VTable0x08(binding->m_inputIndex);
			switch (binding->m_target) {
			case 1:
				FUN_inline_SetAxis(p_record, binding->m_targetIndex, v * -1.0f);
				break;
			case 2:
				FUN_inline_SetAxis(p_record, binding->m_targetIndex, v);
				break;
			case 3:
			case 4:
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

static inline void AddPausedTime(sControllerTimeVal& t, unsigned int& ticks, int dsec, unsigned int d)
{
	t.m_sec += dsec;
	ticks += d;
}

// FUNCTION: LEGORACERS2 0x4b8f40
void cControlInterface::FUN_004b8f40(int p_paused)
{
	if (m_paused == p_paused) {
		return;
	}

	if (p_paused == 1) {
		FUN_004b8460(&m_pauseTime);
	}
	else {
		sControllerTime now;
		now.m_real.m_sec = 0;
		now.m_real.m_usec = 0;
		now.m_game.m_sec = 0;
		now.m_game.m_usec = 0;
		now.m_ticks = 0;
		now.m_gameTicks = 0;
		FUN_004b8460(&now);

		// time spent paused = now - the time the pause started
		unsigned int usec = now.m_real.m_usec - m_pauseTime.m_real.m_usec;
		while (usec & 0x80000000) {
			usec += 1000000;
			now.m_real.m_sec--;
		}

		int dsec = now.m_real.m_sec - m_pauseTime.m_real.m_sec;
		m_pausedTime.m_usec += usec;
		while (m_pausedTime.m_usec >= 1000000) {
			m_pausedTime.m_usec -= 1000000;
			m_pausedTime.m_sec++;
		}

		AddPausedTime(m_pausedTime, m_pausedTicks, dsec, now.m_ticks - m_pauseTime.m_ticks);
	}
	m_paused = p_paused;
}

// FUNCTION: LEGORACERS2 0x4b9030
void cControlInterface::StartRetry()
{
	FUN_004b8460(&m_unk0x9c);
}

// FUNCTION: LEGORACERS2 0x4b9040
void cControlInterface::GetRetryTime(unsigned int* p_sec, unsigned int* p_usec)
{
	gpTimer()->VTable0x0c(&m_unk0xb4.m_sec, &m_unk0xb4.m_usec);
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
	cFile file(p_name, 1, &result);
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
	cFile file(p_name, 0, &result);
	if (result != 0) {
		int header[4];
		file.FUN_004a2290(header, 0x10, 1);
		if (header[0] == 0x12344321 && header[1] == 1 && header[2] == m_numRecords) {
			FUN_004b7c70(0);
			for (int i = 0; i < m_numRecords; i++) {
				int flag;
				file.FUN_004a2290(&flag, 4, 1);
				if (flag == 1) {
					m_records[i]->m_record = 0;
					file.FUN_004a2290(m_records[i]->m_history, 0x10000, 1);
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
int cControlInterface::FUN_004b9280()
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
void sEdgeControlData::CalculateEdgeValues(const sRawInput* p_raw)
{
	unsigned int oldButtons = m_buttons;
	unsigned int oldStick = AxesBits;
	m_buttons = (p_raw->m_buttons[0] << 8) | p_raw->m_buttons[1];
	float x = (float) p_raw->m_d[0] * 0.007874016f;
	float y = (float) p_raw->m_d[1] * 0.007874016f;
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
void sEdgeControlData::MergeControlData(const sEdgeControlData* p_other)
{
	m_buttons |= p_other->m_buttons;
	m_pressed |= p_other->m_pressed;
	AxesBits |= p_other->AxesBits;
	EdgeAxesBits |= p_other->EdgeAxesBits;
}
