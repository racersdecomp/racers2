#include "maths.h"
#include "memmanager.h"
#include "sounddevice.h"
#include "soundmanager.h"
#include "wavstream.h"
#include "debug.h"

#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "winmm.lib")

// Sound manager: CD audio through MCI, CD volume through the mixer, and music streamed from files
// in place of the CD (0x4eec10 - 0x4ef910). The unit starts with the maths.h initialiser
// (0x4eec10 thunk, 0x4eec20).

// FUNCTION: LEGORACERS2 0x4eec30
void cPS2SoundInterface::ShutdownCdAudio()
{
	CdStopTrack();
	DestroyMusicStream();
}

// FUNCTION: LEGORACERS2 0x4eec50
void cPS2SoundInterface::CdPlayTrack(int p_track)
{
	if (m_disabled || m_suspended) {
		return;
	}

	if (m_useMusicFiles) {
		PlayMusicFile(p_track);
		return;
	}

	m_mciOpen.lpstrDeviceType = "cdaudio";
	if (!m_cdOpen) {
		if (mciSendCommand(0, MCI_OPEN, MCI_OPEN_TYPE, (DWORD) &m_mciOpen)) {
			return;
		}

		MCI_SET_PARMS set;
		set.dwTimeFormat = MCI_FORMAT_TMSF;
		if (mciSendCommand(m_mciOpen.wDeviceID, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD) &set)) {
			mciSendCommand(m_mciOpen.wDeviceID, MCI_CLOSE, 0, 0);
			return;
		}
	}

	MCI_PLAY_PARMS play;
	play.dwCallback = (DWORD) g_soundHwnd & 0xffff;
	if (p_track == -1) {
		play.dwFrom = MCI_MAKE_TMSF(m_cdTrack, 0, 0, 0);
		play.dwTo = MCI_MAKE_TMSF(m_cdTrack + 1, 0, 0, 0);
	}
	else {
		play.dwFrom = MCI_MAKE_TMSF(p_track, 0, 0, 0);
		play.dwTo = MCI_MAKE_TMSF(p_track + 1, 0, 0, 0);
	}

	if (!mciSendCommand(m_mciOpen.wDeviceID, MCI_PLAY, MCI_NOTIFY | MCI_FROM | MCI_TO, (DWORD) &play)) {
		m_cdOpen = 1;
		if (p_track != -1) {
			m_cdTrack = p_track;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4eed90
void cPS2SoundInterface::CdStopTrack()
{
	if (m_disabled || m_suspended) {
		return;
	}

	if (m_useMusicFiles) {
		StopMusicFile();
		return;
	}

	mciSendCommand(m_mciOpen.wDeviceID, MCI_STOP, 0, 0);
	mciSendCommand(m_mciOpen.wDeviceID, MCI_CLOSE, 0, 0);
	m_cdOpen = 0;
}

// FUNCTION: LEGORACERS2 0x4eedf0
void cPS2SoundInterface::CdSetVol(float p_left, float p_right)
{
	if (m_disabled || m_suspended) {
		return;
	}

	if (p_left > 1.0f || p_left < 0.0f) {
		Fatal("FPU precision prob %f", p_left);
	}

	if (m_useMusicFiles) {
		SetMusicVolume(p_left, p_right);
		return;
	}

	HMIXER mixer = NULL;
	UINT numDevs = mixerGetNumDevs();
	if (!numDevs || numDevs > 1) {
		return;
	}

	MIXERCAPS caps;
	for (UINT i = 0; i < numDevs; i++) {
		if (mixerGetDevCaps(i, &caps, sizeof(caps))) {
			Fatal("Unable to open mixer device (CAPS)");
			return;
		}
	}

	if (mixerOpen(&mixer, 0, 0, 0, 0x10000)) {
		Fatal("Unable to open mixer device (OPEN)");
	}

	MIXERLINE line;
	line.dwComponentType = MIXERLINE_COMPONENTTYPE_SRC_COMPACTDISC;
	line.cbStruct = sizeof(line);
	if (mixerGetLineInfo((HMIXEROBJ) mixer, &line, MIXER_GETLINEINFOF_COMPONENTTYPE)) {
		Fatal("Unable to get line info - CDSETVOL");
	}

	MIXERCONTROL control;
	MIXERLINECONTROLS controls;
	controls.dwLineID = line.dwLineID;
	controls.cbStruct = sizeof(controls);
	controls.dwControlType = MIXERCONTROL_CONTROLTYPE_VOLUME;
	controls.cbmxctrl = sizeof(control);
	controls.pamxctrl = &control;
	if (mixerGetLineControls((HMIXEROBJ) mixer, &controls, MIXER_GETLINECONTROLSF_ONEBYTYPE)) {
		Fatal("Unable to open mixer device (OPEN)");
	}

	MIXERCONTROLDETAILS_UNSIGNED value;
	MIXERCONTROLDETAILS details;
	details.dwControlID = control.dwControlID;
	details.cbStruct = sizeof(details);
	details.cChannels = 1;
	details.hwndOwner = 0;
	details.cbDetails = sizeof(value);
	details.paDetails = &value;
	if (mixerGetControlDetails((HMIXEROBJ) mixer, &details, MIXER_GETCONTROLDETAILSF_VALUE)) {
		Fatal("Unable to get volume from mixer device");
	}

	value.dwValue = (DWORD) (p_left * 65535.0f);
	if (value.dwValue > 0xffff) {
		Fatal("Range check failed %u", value.dwValue);
	}

	if (mixerSetControlDetails((HMIXEROBJ) mixer, &details, MIXER_SETCONTROLDETAILSF_VALUE)) {
		Fatal("Unable to set volume from mixer device");
	}

	if (mixerClose(mixer)) {
		Fatal("Unable to close mixer device");
	}
}

// FUNCTION: LEGORACERS2 0x4ef060
void cPS2SoundInterface::CdGetVol(float* p_left, float* p_right)
{
	if (m_disabled || m_suspended) {
		return;
	}

	if (m_useMusicFiles) {
		GetMusicVolume(p_left, p_right);
		return;
	}

	HMIXER mixer = NULL;
	UINT numDevs = mixerGetNumDevs();
	if (!numDevs || numDevs > 1) {
		return;
	}

	MIXERCAPS caps;
	for (UINT i = 0; i < numDevs; i++) {
		if (mixerGetDevCaps(i, &caps, sizeof(caps))) {
			Fatal("Unable to open mixer device (CAPS)");
			return;
		}
	}

	if (mixerOpen(&mixer, 0, 0, 0, 0x10000)) {
		Fatal("Unable to open mixer device (OPEN)");
	}

	MIXERLINE line;
	line.dwComponentType = MIXERLINE_COMPONENTTYPE_SRC_COMPACTDISC;
	line.cbStruct = sizeof(line);
	if (mixerGetLineInfo((HMIXEROBJ) mixer, &line, MIXER_GETLINEINFOF_COMPONENTTYPE)) {
		Fatal("Unable to get line info - CDSETVOL");
	}

	MIXERCONTROL control;
	MIXERLINECONTROLS controls;
	controls.dwLineID = line.dwLineID;
	controls.cbStruct = sizeof(controls);
	controls.dwControlType = MIXERCONTROL_CONTROLTYPE_VOLUME;
	controls.cbmxctrl = sizeof(control);
	controls.pamxctrl = &control;
	if (mixerGetLineControls((HMIXEROBJ) mixer, &controls, MIXER_GETLINECONTROLSF_ONEBYTYPE)) {
		Fatal("Unable to open mixer device (OPEN)");
	}

	MIXERCONTROLDETAILS_UNSIGNED value;
	MIXERCONTROLDETAILS details;
	details.dwControlID = control.dwControlID;
	details.cChannels = line.cChannels;
	details.cMultipleItems = control.cMultipleItems;
	details.cbStruct = sizeof(details);
	details.cbDetails = sizeof(value);
	details.paDetails = &value;
	if (mixerGetControlDetails((HMIXEROBJ) mixer, &details, MIXER_GETCONTROLDETAILSF_VALUE)) {
		Fatal("Unable to get volume from mixer device");
	}

	*p_right = *p_left = value.dwValue * (1.0f / 65535.0f);
	if (*p_left > 1.0f || *p_left < 0.0f) {
		Fatal("FPU precision prob %f", *p_left);
	}

	if (mixerClose(mixer)) {
		Fatal("Unable to close mixer device");
	}
}

// FUNCTION: LEGORACERS2 0x4ef2a0
void cPS2SoundInterface::CdPauseTrack(int p_pause)
{
	if (m_disabled || m_suspended) {
		return;
	}

	if (m_useMusicFiles) {
		PauseMusicFile(p_pause);
		return;
	}

	m_mciOpen.lpstrDeviceType = (LPCSTR) MCI_DEVTYPE_CD_AUDIO;
	if (mciSendCommand(0, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_TYPE_ID, (DWORD) &m_mciOpen)) {
		MessageBox(NULL, "Couldn't open CD player", "Error", MB_ICONHAND);
		return;
	}

	if (p_pause) {
		mciSendCommand(m_mciOpen.wDeviceID, MCI_PAUSE, 0, 0);
	}
	else {
		mciSendCommand(m_mciOpen.wDeviceID, MCI_RESUME, 0, 0);
	}

	mciSendCommand(m_mciOpen.wDeviceID, MCI_CLOSE, 0, 0);
}

// FUNCTION: LEGORACERS2 0x4ef360
void cPS2SoundInterface::CdSetStreamingMusic(const char* p_path, int p_unused)
{
	if (m_disabled || m_suspended) {
		return;
	}

	m_useMusicFiles = 1;
	strcpy(m_musicPath, p_path);
}

// FUNCTION: LEGORACERS2 0x4ef3b0
void cPS2SoundInterface::PlayMusicFile(int p_track)
{
	char file[0x80];
	char number[0x20];

	m_cdTrack = p_track;
	strcpy(file, m_musicPath);
	strcat(file, ".");
	strcat(file, itoa(p_track, number, 10));
	MultiByteToWideChar(CP_ACP, 0, file, -1, m_musicFile, 0xff);

	if (!m_musicStream) {
		cMemorySystem::GetMemorySys()->m_useCrt = 1;
		m_musicStream = new cWavStream(file, 1, g_soundDriver->m_ds);
		cMemorySystem::GetMemorySys()->m_useCrt = 0;
		m_musicStreamCreated = 1;
		SetMusicVolume(m_musicVolume, m_musicVolume);
	}
	else {
		m_musicStream->Reopen(file);
	}

	m_musicStream->Play(0, -1);
	m_musicPlaying = 1;
}

// FUNCTION: LEGORACERS2 0x4ef520
void cPS2SoundInterface::StopMusicFile()
{
	if (m_musicStreamCreated && m_musicPlaying) {
		m_musicStream->StopAndRewind();
		m_musicPlaying = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4ef550 FOLDED
void cPS2SoundInterface::PauseMusicFile(int)
{
}

// FUNCTION: LEGORACERS2 0x4ef560
void cPS2SoundInterface::SetMusicVolume(float p_left, float p_right)
{
	m_musicVolume = LinearToLogVolume(p_left);
	if (m_musicStreamCreated && m_musicStream) {
		m_musicStream->SetVolume(p_left);
	}
}

// FUNCTION: LEGORACERS2 0x4ef5a0
void cPS2SoundInterface::GetMusicVolume(float* p_left, float* p_right)
{
	*p_left = *p_right = m_musicVolume;
}

// FUNCTION: LEGORACERS2 0x4ef5c0
void cPS2SoundInterface::DestroyMusicStream()
{
	if (m_useMusicFiles && m_musicStreamCreated) {
		StopMusicFile();
		cMemorySystem::GetMemorySys()->m_useCrt = 1;
		delete m_musicStream;
		cMemorySystem::GetMemorySys()->m_useCrt = 0;
		m_musicStream = 0;
		m_musicStreamCreated = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4ef630
int cPS2SoundInterface::CheckResult(HRESULT p_result)
{
	switch (p_result) {
	case 0x80004002:
		break;
	case 0x80004003:
		Fatal("Pointer Null - DSHOW");
		return 1;
	case 0x80004004:
		Fatal("Connect Pins Aborted - DSHOW");
		return 1;
	case 0x80004005:
		Fatal("Failed: Unknown error - DSHOW");
		return 1;
	case 0x80040154:
		break;
	case 0x80040216:
		Fatal("Object has no name - DSHOW");
		return 1;
	case 0x80040217:
		Fatal("Cannot connect pins - DSHOW");
		return 1;
	case 0x80040218:
		Fatal("Unable to find combination of Filter to suit file - DSHOW");
		return 1;
	case 0x8004022f:
		Fatal("Invalid file format -DSHOW");
		return 1;
	case 0x80040240:
		Fatal("Unknown file type - DSHOW");
		return 1;
	case 0x80040241:
		Fatal("Cannot load source filter - DSHOW");
		return 1;
	case 0x8004025f:
		Fatal("NIG - DSHOW");
		return 1;
	case 0x80040265:
		Fatal("Unsupported stream - DSHOW");
		return 1;
	case 0x8007000e:
		Fatal("Out of Memory");
		return 1;
	case 0x80070057:
		MyPrintf("Invalid Argument - DSHOW");
		return 1;
	case 0x88780046:
		break;
	case 0x88780096:
		break;
	case 0x887800aa:
		break;
	case 0x88781151:
		Fatal("A required object is not initialized or failed to initialize");
		return 1;
	case 0x88781162:
		break;
	case 0x88781180:
		Fatal("A required object is not initialized or failed to initialize");
		return 1;
	case 0x88781183:
		Fatal("A required object is not initialized or failed to initialize");
		return 1;
	case 0x88781182:
		Fatal("Unable to open file");
		return 1;
	case 0x88781184:
		break;
	case 0x88781226:
		Fatal("Performance cannot support audiopaths");
		return 1;
	case 0:
		return 0;
	case 0x4022d:
		Fatal("Duplicate Name - DSHOW");
		return 1;
	case 0x40242:
		Fatal("Unable to find suitable renderer - DSHOW");
		return 1;
	case 0x40257:
		Fatal("Unable to find suitable video renderer - DSHOW");
		return 1;
	case 0x40258:
		Fatal("Unable to find suitable audio renderer - DSHOW");
		return 1;
	default:
		Fatal("Uncaught error - DSHOW");
		return 1;
	}

	Fatal("A required object is not initialized or failed to initialize");
	return 1;
}
