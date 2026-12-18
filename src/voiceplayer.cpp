#include "speedconv.h"
#include "voiceplayer.h"
#include "maths.h"
#include "gameflow.h"
#include "carbuilderscreen.h"
#include "terrain.h"
#include "textbox.h"
#include "localisation.h"
#include "unk463b60.h"
#include "hudgraphics.h"
#include "soundmanager.h"

#include <stdio.h>

// Static initialisers of this unit: 0x45f9c0/0x45f9d0 (2 pi, from maths.h).

// The voice file name formats: char arrays at the head of this unit's .data (ahead of the tables below).
// GLOBAL: LEGORACERS2 0x543694
char g_voiceFileFormat[] = "Game Data\\Sounds\\Voices\\%s%d.vag";

// GLOBAL: LEGORACERS2 0x5436b8
char g_voiceFileFormatPadded[] = "Game Data\\Sounds\\Voices\\%s0%d.vag";

// The voice sample indices per speaker (index 0 of each list is the "no sample" entry) and their counts.
// Owned by this unit by address (between materialfx.cpp and 0x543c14); textbox.cpp is the other reader.
// The voice sets come first: the original ends this table at the speaker table (0x543728).
// GLOBAL: LEGORACERS2 0x5436e0
sTextBoxVoiceSet g_textBoxVoices[6] = {
	{7, "JibberBerg", "Berg\\berg"},
	{10, "JibberGenFemale", "Generic Females\\Genf3"},
	{8, "JibberGenMale", "Generic Men\\Genmn1"},
	{10, "JibberMartian", "Martians\\Alien"},
	{10, "JibberWarrior", "Warrior\\War"},
	{6, "JibberAngry", "Generic Men\\Angry"},
};

// GLOBAL: LEGORACERS2 0x543728
sTextBoxSpeaker g_textBoxSpeakers[63] = {
	{333, 81, 2, "sparky", -2},
	{487, -1, 2, "mr cunningham", -2},
	{488, 52, 1, "pippin", -2},
	{489, -1, 2, "baron rosso", -2},
	{226, 56, 2, "johnny thunder", -2},
	{490, -1, 3, "cassiopeia", -2},
	{491, -1, 2, "mac", -2},
	{492, -1, 2, "frankie solido", -2},
	{210, 65, 2, "workman2", 6},
	{205, 63, 2, "postman", 5},
	{206, 62, 2, "fireman", 4},
	{207, 64, 2, "policeman", 0},
	{204, 67, 2, "workman1", 3},
	{211, 69, 2, "workman3", 3},
	{203, 66, 2, "professor", -1},
	{212, 68, 2, "foreman", -1},
	{208, 60, 2, "doctor", -1},
	{209, 61, 1, "nurse", -1},
	{213, 59, 2, "lighthouse keeper", -1},
	{214, 71, 1, "Jan", -1},
	{215, 72, 1, "Gillian", -1},
	{216, 73, 1, "Suzie", -1},
	{217, 70, 2, "Steve", 1},
	{218, 78, 2, "generic male1", -1},
	{219, 79, 2, "generic male2", -1},
	{220, 80, 2, "generic male3", -1},
	{221, 75, 1, "generic female1", -1},
	{222, 76, 1, "generic female2", -1},
	{223, 77, 1, "generic female3", -1},
	{224, 58, 2, "coastguard", 2},
	{493, 74, 2, "fisherman", -1},
	{494, 57, 2, "sam sanister", 15},
	{495, 53, 2, "slyboots", 16},
	{496, 51, 2, "achu", 18},
	{497, 54, 2, "tribesman1", 21},
	{498, 55, 2, "tribesman2", 19},
	{225, 50, 1, "alexis sanister", 20},
	{499, 99, 2, "mike", 17},
	{500, 89, 0, "", -1},
	{501, 86, 2, "eskimo1", 7},
	{502, 87, 2, "eskimo2", 8},
	{503, 85, 2, "ross", 11},
	{504, 84, 2, "crystal", 13},
	{505, 83, 2, "cosmo", 9},
	{506, 88, 2, "scooter", 12},
	{263, 82, 2, "arctic doc", 10},
	{265, 94, 3, "rigel", 23},
	{262, 93, 2, "bb", 24},
	{507, 92, 2, "doc", 25},
	{264, 90, 3, "vega", 30},
	{266, 91, 3, "altair", 27},
	{508, 97, 3, "scientist", 28},
	{509, 98, 3, "antares", 29},
	{510, 95, 2, "rocket racer", 37},
	{511, -1, 4, "lightor", 42},
	{512, 96, 4, "warrior", 44},
	{513, -1, 4, "halloween", 41},
	{514, -1, 4, "xmas2", 38},
	{515, -1, 4, "beige racer", 39},
	{516, -1, 4, "xmas1", 40},
	{517, -1, 4, "green racer", 43},
	{-1, -1, 2, g_emptyName, -1},
	{-1, -1, 2, g_emptyName, -1},
};

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x570c54
int SecondaryNPCs[1];

// GLOBAL: LEGORACERS2 0x543c14
int SandyNPCs[27] = { 0, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 38, 60, 46 };

// GLOBAL: LEGORACERS2 0x543c80
int NumSandyNPCs = 27;

// GLOBAL: LEGORACERS2 0x543c84
int ArcticNPCs[9] = { 0, 38, 39, 40, 41, 42, 43, 44, 45 };

// GLOBAL: LEGORACERS2 0x543ca8
int NumArcticNPCs = 9;

// GLOBAL: LEGORACERS2 0x543cac
int DinoNPCs[8] = { 0, 31, 32, 33, 34, 35, 36, 37 };

// GLOBAL: LEGORACERS2 0x543ccc
int NumDinoNPCs = 8;

// GLOBAL: LEGORACERS2 0x543cd0
int MarsNPCs[8] = { 0, 46, 47, 48, 49, 50, 51, 52 };

// GLOBAL: LEGORACERS2 0x543cf0
int NumMarsNPCs = 8;

// GLOBAL: LEGORACERS2 0x543cf4
int XalaxNPCs[16] = { 0, 54, 55, 56, 57, 58, 59, 60, 38, 46, 53, 8, 9, 10, 11, 31 };

// GLOBAL: LEGORACERS2 0x543d34
int NumXalaxNPCs = 16;

// GLOBAL: LEGORACERS2 0x543d38
int NumSecondaryNPCs = 1;

// FUNCTION: LEGORACERS2 0x45f9e0
cNPCTextManager::cNPCTextManager(sInitNPCTextManager* p_desc)
	: cObject(tGeneral, p_desc, 0), m_manager(0), m_id(-1), m_unk0x6c(tTextBoxJibberFlagNormal)
{
}

// The deleting destructor is at 0x45fa30.
// SYNTHETIC: LEGORACERS2 0x45fa30
// cNPCTextManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x45fa50
cNPCTextManager::~cNPCTextManager()
{
}

// FUNCTION: LEGORACERS2 0x45fa60
void cNPCTextManager::InitialiseObject()
{
	cObject::InitialiseObject();
	m_manager = gTheGameManager.m_pTextBoxManager;
}

// FUNCTION: LEGORACERS2 0x45fa80
int cNPCTextManager::UpdateObject(float p_time)
{
	if (m_id != -1 && m_time >= 0.0f) {
		m_time = m_time - p_time * m_speed;
		if (m_time <= 0.0f) {
			RemoveNPCText((eNPCType) m_id);
		}
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x45fad0
void cNPCTextManager::SetTimerSpeed(float p_speed)
{
	m_speed = p_speed;
	m_manager->SetTextSpeed(p_speed);
}

// Bubble position / size for the car builder prompts.
// GLOBAL: LEGORACERS2 0x532618
const float g_unk0x532618 = 0.15f;
// GLOBAL: LEGORACERS2 0x53261c
const float g_unk0x53261c = 0.8275f;
// GLOBAL: LEGORACERS2 0x532620
const float g_unk0x532620 = 0.7f;
// GLOBAL: LEGORACERS2 0x532624
const float g_unk0x532624 = 0.0f;

// Show the bubble for a prompt: p_kind selects the text and where the bubble goes.
// FUNCTION: LEGORACERS2 0x45faf0
void cNPCTextManager::StartNPCText(eNPCType p_type, eNPCTextType p_kind, float p_time, int p_arg)
{
	int textId;
	sPoint bubblePos;
	sPoint bubbleSize;
	bubblePos.m_x = 0.0f;
	bubblePos.m_y = 0.0f;
	bubbleSize.m_x = 0.0f;
	bubbleSize.m_y = 0.0f;
	eTextBoxJibberFlags flag = tTextBoxJibberFlagNormal;

	if (p_type != tNPCTypeSparky) {
		return;
	}

	switch (p_kind) {
	case tNPCTextSave:
		textId = 0x35;
		bubblePos = sPoint(0.2f, 0.2f);
		bubbleSize = sPoint(0.6f, 0.0f);
		break;
	case tNPCTextTrack1:
		textId = 0x34;
		goto position;
	case tNPCTextBonus:
		textId = 0x8a;
	position:
		{
			cHUDManager* mgr = gTheGameManager.m_pHUDManager;
			bubblePos = *mgr->m_positions.GetHUDPosition(10);
			bubbleSize = *mgr->m_positions.GetHUDPosition(11);
		}
		break;
	case tNPCTextCharacterBuilder:
		switch (gTheGameManager.m_pSecondaryManager->m_pCharacterBuilder->m_step) {
		case cCharacterBuilderManager::eBuilderHead:
			textId = 0x36;
			break;
		case cCharacterBuilderManager::eBuilderHat:
			textId = 0x37;
			break;
		case cCharacterBuilderManager::eBuilderTorso:
			textId = 0x38;
			break;
		case cCharacterBuilderManager::eBuilderLegs:
			textId = 0x39;
			break;
		case cCharacterBuilderManager::eBuilderConfirm:
			textId = 0x3a;
			break;
		case cCharacterBuilderManager::eBuilderFinished:
			textId = 0x3b;
			break;
		default:
			return;
		}
		bubblePos = sPoint(0.45f, 0.8f);
		bubbleSize = sPoint(0.5f, 0.0f);
		flag = tTextBoxJibberFlagNoJibber;
		break;
	case tNPCTextCarBuilder: {
		cCarBuilderManager* screen = gTheGameManager.m_pSecondaryManager->m_pCarBuilder;
		int flags; // the screen's flag bits
		switch (screen->GetState(flags))  {
		case CBP_Intro:
			if (gpRaceData->m_adventureMode != 0) {
				switch (gpRaceData->m_worldID) {
				case tWorldArctic:
					textId = 0x214;
					break;
				case tWorldDino:
					textId = 0x212;
					break;
				case tWorldMars:
					textId = 0x213;
					break;
				case tWorldXalax:
					textId = 0x215;
					break;
				default:
					textId = 0x3c;
					break;
				}
			}
			else {
				textId = 0x3c;
			}
			break;
		case CBP_TopBar:
			textId = (flags & 0x10) ? 0x3e : 0x3d;
			break;
		case CBP_PreBuiltCar:
			textId = (flags & 0x20) ? 0x40 : 0x3f;
			break;
		case CBP_BuildStart:
			textId = (flags & 0x80) ? 0x44 : 0x43;
			break;
		case CBP_Chassis:
			textId = (flags & 0x400) ? 0x46 : 0x45;
			break;
		case CBP_Bricks:
			textId = (flags & 0x800) ? 0x48 : 0x47;
			break;
		case CBP_PlaceBrick:
			textId = (flags & 0x800) ? 0x4a : 0x49;
			break;
		case CBP_UseCar:
			textId = (flags & 4) ? 0x4b : 0x41;
			break;
		case CBP_Finished:
			textId = (flags & 4) ? 0x4c : 0x42;
			break;
		case CBP_SaveCar:
			textId = 0x219;
			break;
		case CBP_GarageFull:
			textId = 0x21a;
			break;
		default:
			return;
		}
		bubblePos = sPoint(g_unk0x532618, g_unk0x53261c);
		bubbleSize = sPoint(g_unk0x532620, g_unk0x532624);
		flag = tTextBoxJibberFlagNoJibber;
		break;
	}
	default:
		return;
	}

	RemoveNPCText();
	wchar_t* text = 0;
	gTheGameManager.m_pLocalisationStringsManager->GetString(textId, text);
	m_time = p_time;
	m_id = 0;
	m_bubble = m_manager->StartTextBox(text, bubblePos, bubbleSize, tNPCTypeSparky, flag, 2, p_arg);
}

// FUNCTION: LEGORACERS2 0x45fe80
int mywcslen(wchar_t* p_text)
{
	int n = 0;
	while (*p_text++ != 0) {
		n++;
	}
	return n + 5;
}

// FUNCTION: LEGORACERS2 0x45feb0
void cNPCTextManager::StartNPCText(eNPCType p_id, const String24& p_key, float p_time, int p_arg)
{
	cHUDPositions* list = &gTheGameManager.m_pHUDManager->m_positions;
	sPoint bubblePos = *list->GetHUDPosition(10);
	sPoint bubbleSize = *list->GetHUDPosition(11);
	RemoveNPCText();
	wchar_t* text = 0;
	gTheGameManager.m_pLocalisationStringsManager->GetString(p_key, text);
	m_time = p_time;
	m_id = p_id;
	m_bubble = m_manager->StartTextBox(text, bubblePos, bubbleSize, p_id, m_unk0x6c, 2, p_arg);
	float speed = m_manager->ResetTextBoxCharTime();
	int length = mywcslen(text);
	if ((float) length * speed > p_time - 0.5f) {
		m_manager->OverrideTextBoxCharTime((p_time - 0.5f) / (float) length);
	}
}

// FUNCTION: LEGORACERS2 0x45ffb0
void cNPCTextManager::StartNPCText(eNPCType p_id, int p_textId, float p_time, int p_arg)
{
	cHUDPositions* list = &gTheGameManager.m_pHUDManager->m_positions;
	sPoint bubblePos = *list->GetHUDPosition(10);
	sPoint bubbleSize = *list->GetHUDPosition(11);
	RemoveNPCText();
	wchar_t* text = 0;
	gTheGameManager.m_pLocalisationStringsManager->GetString(p_textId, text);
	m_time = p_time;
	m_id = p_id;
	m_bubble = m_manager->StartTextBox(text, bubblePos, bubbleSize, p_id, m_unk0x6c, 2, p_arg);
}

// FUNCTION: LEGORACERS2 0x460050
void cNPCTextManager::RemoveNPCText(eNPCType p_id)
{
	if (m_id == p_id) {
		RemoveNPCText();
	}
}

// FUNCTION: LEGORACERS2 0x460070
void cNPCTextManager::RemoveNPCText()
{
	if (m_id != -1) {
		if (m_bubble && m_bubble->m_active) {
			m_bubble->End();
			m_bubble = 0;
		}
		m_id = -1;
	}
}

// FUNCTION: LEGORACERS2 0x4600a0
int* cNPCTextManager::GetNPCList(int p_world, int& p_count)
{
	int* list;
	p_count = 0;
	switch (p_world) {
	case tWorldSandyBay:
		list = SandyNPCs;
		p_count = NumSandyNPCs;
		break;
	case tWorldArctic:
		list = ArcticNPCs;
		p_count = NumArcticNPCs;
		break;
	case tWorldDino:
		list = DinoNPCs;
		p_count = NumDinoNPCs;
		break;
	case tWorldMars:
		list = MarsNPCs;
		p_count = NumMarsNPCs;
		break;
	case tWorldXalax:
		list = XalaxNPCs;
		p_count = NumXalaxNPCs;
		break;
	default:
		list = SecondaryNPCs;
		p_count = NumSecondaryNPCs;
		break;
	}
	return list;
}

// FUNCTION: LEGORACERS2 0x460130
unsigned int cNPCTextManager::GetJibberMask(int p_speaker)
{
	int count;
	int* list = GetNPCList(p_speaker, count);
	unsigned int mask = 0;
	for (int i = 0; i < count; i++, list++) {
		int bit = g_textBoxSpeakers[*list].m_voiceSet;
		if (bit != -1) {
			mask |= 1 << bit;
		}
	}
	return p_speaker == -1 ? 0 : (mask | 0x26);
}

// FUNCTION: LEGORACERS2 0x460190
void cNPCTextManager::LoadNPCs(int p_speaker)
{
	gTheGameManager.m_pOverlayTextureManager->LoadCharacterFaceTextures(p_speaker);
	unsigned int mask = GetJibberMask(p_speaker);
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	String24 sample;
	sFileName file;
	for (int bit = 0; bit < 6; bit++) {
		int count;
		if ((mask & (1 << bit)) && (count = g_textBoxVoices[bit].m_count) > 0) {
			int i = 1;
			do {
				sprintf(sample.m_name, "%s%d", g_textBoxVoices[bit].m_key, i);
				if (i < 10) {
					sprintf(file.m_name, g_voiceFileFormatPadded, g_textBoxVoices[bit].m_stem, i);
				} else {
					sprintf(file.m_name, g_voiceFileFormat, g_textBoxVoices[bit].m_stem, i);
				}
				sInitSoundEffect desc(sample, file, m_name, 0);
				sound->SfxAddSound(&desc, this, 0);
				i++;
			} while (i - 1 < count);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4603e0
void cNPCTextManager::DestroyNPCs(int p_speaker)
{
	unsigned int mask = GetJibberMask(p_speaker);
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	String24 name;
	for (int i = 5; i >= 0; i--) {
		if ((mask & (1 << i))) {
			for (int j = g_textBoxVoices[i].m_count - 1; j >= 0; j--) {
				sprintf(name.m_name, "%s%d", g_textBoxVoices[i].m_key, j + 1);
				cSoundVoice* voice = sound->SfxGetSound(this, &name);
				if (voice) {
					sound->SfxRemoveSound(voice);
				}
			}
		}
	}
	gTheGameManager.m_pOverlayTextureManager->RemoveCharacterFaceTextures(p_speaker);
}
