#include "speedconv.h"
#include "gamestatics.h"
#include "hudiconselect.h"
#include "minifig.h"
#include "display.h"
#include "light.h"
#include "gameflow.h"
#include "camera.h"
#include "vec2.h"


// 0x42c0a0 (jmp thunk) / 0x42c0b0: compiler-generated dynamic initialiser of this unit's copy of
// DOUBLE_PI (0x56ba80), from maths.h. Not annotated. The thunks at 0x42c0c0 - 0x42c3e0 and the
// initialisers behind them build the globals below, in this order.

// GLOBAL: LEGORACERS2 0x53066c
const float g_unk0x53066c = 50.0f;
// GLOBAL: LEGORACERS2 0x56ba58
const sVec2 MiniFigViewPortSize = sVec2(0.3f, 0.5f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56ba60
const Vector g_racerSelectSpritePos = Vector(-100.0f, 0.0f, 0.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56ba48
const Vector g_racerSelectTarget = Vector(-99.6f, 1.5f, 3.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56ba70
const Vector g_racerSelectTargetOffset = Vector(-0.4f, -0.9f, -3.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56ba7c
cRGBA g_racerSelectSceneColour(150, 150, 150, 255);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56bab0
const sColour g_racerSelectAmbient0(0.5f, 0.5f, 0.5f, 1.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56bac0
const sColour g_racerSelectDiffuse0(1.0f, 1.0f, 1.0f, 1.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56bae0
const sColour g_racerSelectSpecular0(0.5f, 0.5f, 0.5f, 1.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56baf0
const Vector g_racerSelectDirection0(0.0f, -0.70710677f, -0.70710677f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56baa0
const sColour g_racerSelectAmbient1(0.5f, 0.5f, 0.5f, 1.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56ba38
const sColour g_racerSelectDiffuse1(1.0f, 1.0f, 1.0f, 1.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56ba28
const sColour g_racerSelectSpecular1(0.5f, 0.5f, 0.5f, 1.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56bad0
const Vector g_racerSelectDirection1 = Vector(-0.70710677f, 0.0f, -0.70710677f);

// FUNCTION: LEGORACERS2 0x42c410
cMiniFigSelect::cMiniFigSelect()
	: cHudWidget(-1), m_unk0x48(0), m_count(0), m_current(0), m_camera(0), m_cameraHandle(-1),
	  m_sprite(0), m_spriteHandle(-1), m_scene(0), m_sceneHandle(-1), m_size(0.0f, 0.0f),
	  m_pos(0.0f, 0.0f)
{
	for (int i = 0; i < 2; i++) {
		m_lights[i] = 0;
		m_lightHandles[i] = -1;
	}
}

// FUNCTION: LEGORACERS2 0x42c4b0
void cMiniFigSelect::ShutDown()
{
	if (m_cameraHandle != -1) {
		gTheGameManager.m_pSecondaryManager->ReturnCamera3D(*((cObject**) &m_camera), m_cameraHandle);
		m_cameraHandle = -1;
	}

	if (m_spriteHandle != -1) {
		gTheGameManager.m_pSecondaryManager->ReturnMiniFig(m_sprite, m_spriteHandle);
		m_spriteHandle = -1;
	}

	RemoveLights();
}

// FUNCTION: LEGORACERS2 0x42c510
void cMiniFigSelect::Begin(int p_id, const sVec2& p_pos, float p_scale, int p_flag, int p_build, int p_wrap)
{
	cMenuItem::Begin();
	m_id = p_id;
	m_wrap = p_wrap;
	m_unk0x48 = p_flag;
	m_count = 0;
	m_current = 0;
	cHudResources* figs = gTheGameManager.m_pSecondaryManager;
	m_spriteHandle = figs->GetMiniFig(m_sprite);
	cHudResources* cams = gTheGameManager.m_pSecondaryManager;
	m_cameraHandle = cams->GetCamera3D(*((cObject**) &m_camera));
	m_size = MiniFigViewPortSize;
	m_size *= p_scale;
	float halfHeight = m_size.m_y * 0.5f;
	m_pos = p_pos;
	m_pos.m_y = halfHeight + m_pos.m_y;
	if (p_build) {
		SetUpLights();
	}

	SetUpViewPort(m_pos, m_size);
	m_sprite->ChangeMiniFigMode(6);
	m_sprite->m_unk0x64->SetPos(*((const Vector*) &g_racerSelectSpritePos));
	if (!m_unk0x48) {
		FindMenuItemBounds();
		sVec2 centre = HudMin();
		centre += HudMax();
		centre *= 0.5f;
		SetUpArrowOverlays(*(const sVec2*) &centre, centre.m_x - HudMin().m_x, -1, 1.0f);
	}

	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x42c670
void cMiniFigSelect::AddMiniFig(const sCharacterInfo& p_entry)
{
	m_entries[m_count] = p_entry;
	m_count = m_count + 1;
}

// FUNCTION: LEGORACERS2 0x42c6b0
void cMiniFigSelect::SetCurrMiniFig(int p_index)
{
	m_current = p_index;
	FUN_0042c810(p_index);
}

// FUNCTION: LEGORACERS2 0x42c6d0
int cMiniFigSelect::Update(int& p_out, const sEdgeControlData& p_input)
{
	p_out = -1;
	if (!m_unk0x48) {
		int step = UpdateArrows(p_input, 1);
		if (step) {
			int cur = m_current;
			int start = cur;
			sCharacterInfo* entry;
			do {
				m_current = cur + step;
				cur = m_current;
				if (cur < 0) {
					if (m_wrap) {
						cur = m_count - 1;
						m_current = cur;
					}
					else {
						m_current = 0;
					}
				}
				else {
					int last = m_count - 1;
					if (cur > last) {
						cur = m_wrap ? 0 : last;
						m_current = cur;
					}
				}
				cur = m_current;
				entry = &m_entries[cur];
			} while ((entry->m_headID < 0 || entry->m_faceID < 0 || entry->m_torsoID < 0 || entry->m_legsID < 0) && cur != start);

			if (m_current != start) {
				FUN_0042c810(m_current);
				p_out = 3;
			}
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x42c7a0
void cMiniFigSelect::End()
{
	if (!m_unk0x48) {
		RemoveArrowOverlays();
	}

	cMenuItem::End();
	if (m_cameraHandle != -1) {
		gTheGameManager.m_pSecondaryManager->ReturnCamera3D(*((cObject**) &m_camera), m_cameraHandle);
		m_cameraHandle = -1;
	}

	if (m_spriteHandle != -1) {
		gTheGameManager.m_pSecondaryManager->ReturnMiniFig(m_sprite, m_spriteHandle);
		m_spriteHandle = -1;
	}

	RemoveLights();
}

// FUNCTION: LEGORACERS2 0x42c810
void cMiniFigSelect::FUN_0042c810(int p_index)
{
	m_sprite->PickHead(m_entries[p_index].m_headID);
	m_sprite->PickFace(m_entries[p_index].m_faceID);
	m_sprite->PickExpression(0);
	m_sprite->PickTorso(m_entries[p_index].m_torsoID, 0);
	m_sprite->PickLegs(m_entries[p_index].m_legsID);
}

// FUNCTION: LEGORACERS2 0x42c880
void cMiniFigSelect::SetClipWindow(const sVec2& p_min, const sVec2& p_max)
{
	float* min = (float*) &p_min;
	float* max = (float*) &p_max;
	cMenuItem::SetClipWindow(p_min, p_max);
	sVec2 size = *(sVec2*) max;
	size.m_x = size.m_x - min[0];
	size.m_y = size.m_y - min[1];
	if (size.m_x > m_size.m_x) {
		size.m_x = m_size.m_x;
	}

	if (size.m_y > m_size.m_y) {
		size.m_y = m_size.m_y;
	}

	SetUpViewPort(m_pos, size);
}

// FUNCTION: LEGORACERS2 0x42c910
void cMiniFigSelect::FindMenuItemBounds()
{
	sVec2 min;
	sVec2 max;
	cMenuItem::FindMenuItemBounds();
	min.m_x = (float) gpDisplayChars->m_width;
	max.m_x = (float) gpDisplayChars->m_height;
	if (min.m_x >= 0.001f && max.m_x >= 0.001f) {
		float invW = 1.0f / min.m_x;
		max.m_x = 1.0f / max.m_x;
		min.m_x = m_camera->m_windowCoords.m_x * invW;
		min.m_y = m_camera->m_windowCoords.m_y * max.m_x;
		sVec2 size(invW * m_camera->m_windowCoords.m_width, m_camera->m_windowCoords.m_height * max.m_x);
		size += min;
		if (min.m_x < HudMin().m_x) {
			HudMin().m_x = min.m_x;
		}

		if (min.m_y < HudMin().m_y) {
			HudMin().m_y = min.m_y;
		}

		if (size.m_x > HudMax().m_x) {
			HudMax().m_x = size.m_x;
		}

		if (size.m_y > HudMax().m_y) {
			HudMax().m_y = size.m_y;
		}
	}
}

// FUNCTION: LEGORACERS2 0x42ca10
int cMiniFigSelect::GetMiniFigInfo(sCharacterInfo& p_out)
{
	p_out = m_entries[m_current];
	return m_current;
}

// FUNCTION: LEGORACERS2 0x42ca50
void cMiniFigSelect::SetUpLights()
{
	if (m_sceneHandle == -1) {
		m_sceneHandle = gTheGameManager.m_pSecondaryManager->GetAmbientLight(m_scene);
	}

	for (int i = 0; i < 2; i++) {
		if (m_lightHandles[i] == -1) {
			cHudResources* res = gTheGameManager.m_pSecondaryManager;
			m_lightHandles[i] = res->GetDirectionalLight(m_lights[i]);
		}
	}

	m_scene->m_desc.m_colour = g_racerSelectSceneColour;
	m_scene->SetLightInfo();
	m_lights[0]->m_ambient = g_racerSelectAmbient0;
	m_lights[0]->m_diffuse = g_racerSelectDiffuse0;
	m_lights[0]->m_specular = g_racerSelectSpecular0;
	m_lights[0]->m_direction = g_racerSelectDirection0;
	m_lights[0]->SwitchLight(1);
	m_lights[0]->SetLightInfo();
	m_lights[1]->m_ambient = g_racerSelectAmbient1;
	m_lights[1]->m_diffuse = g_racerSelectDiffuse1;
	m_lights[1]->m_specular = g_racerSelectSpecular1;
	m_lights[1]->m_direction = g_racerSelectDirection1;
	m_lights[1]->SwitchLight(1);
	m_lights[1]->SetLightInfo();
}

// FUNCTION: LEGORACERS2 0x42cc40
void cMiniFigSelect::RemoveLights()
{
	if (m_sceneHandle != -1) {
		gTheGameManager.m_pSecondaryManager->ReturnAmbientLight(m_scene, m_sceneHandle);
		m_sceneHandle = -1;
	}

	for (int i = 0; i < 2; i++) {
		if (m_lightHandles[i] != -1) {
			gTheGameManager.m_pSecondaryManager->ReturnDirectionalLight(m_lights[i], m_lightHandles[i]);
			m_lightHandles[i] = -1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x42cca0
void cMiniFigSelect::SetUpViewPort(const sVec2& p_pos, const sVec2& p_size)
{
	Vector target;
	Vector eye;
	if (m_camera) {
		if (p_size.m_x >= 0.01f && p_size.m_y >= 0.01f) {
			{
				sVec2 corner = p_size;
				corner *= -0.5f;
				corner += p_pos;
				float screenWidth = (float) gpDisplayChars->m_width;
				float screenHeight = (float) gpDisplayChars->m_height;
				m_camera->SetDimensions(cRect(FloatToInt(corner.m_x * screenWidth), FloatToInt(corner.m_y * screenHeight),
					FloatToInt(screenWidth * p_size.m_x), FloatToInt(screenHeight * p_size.m_y)));
			}
			float fov = g_unk0x53066c;
			m_camera->m_fov = fov;
			m_camera->SetCameraActive();
			target = g_racerSelectTarget;
			target += g_racerSelectTargetOffset;
			eye = g_racerSelectTarget;
			{
				Vector up;
				up.m_x = 0.0f;
				up.m_y = 1.0f;
				up.m_z = 0.0f;
				m_camera->PointAtThereFromHere(eye, target, up);
			}
		}
		else {
			m_camera->m_cameraIsActive = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x416b80 FOLDED
void cMiniFigSelect::Initialise(cFont* p_font)
{
	m_font = p_font;
}
