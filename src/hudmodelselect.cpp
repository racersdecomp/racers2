#include "speedconv.h"
#include "hudmodelselect.h"
#include "carbrickdisplay.h"
#include "display.h"
#include "rgba.h"
#include "light.h"
#include "camera.h"
#include "gamemanager.h"
#include "gameflow.h"
#include "vec2.h"


// 0x42b3a0 (jmp thunk) / 0x42b3b0: compiler-generated dynamic initialiser of this unit's copy of
// DOUBLE_PI (0x56b9b8), from maths.h. Not annotated. The thunks at 0x42b3c0 - 0x42b660 and the
// initialisers behind them build the globals below, in this order.

// GLOBAL: LEGORACERS2 0x53063c
const float g_unk0x53063c = 25.0f;
// GLOBAL: LEGORACERS2 0x56b990
const sVec2 CarSelectViewPortSize(0.4f, 0.5f);
// GLOBAL: LEGORACERS2 0x56b9d0
const Vector CarSelectPos(100.0f, 0.0f, 0.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56b9c0
const Vector g_carSelectTarget = Vector(116.0f, 8.4f, 10.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56ba10
const Vector g_carSelectTargetOffset = Vector((-16.2f), -6.0f, -10.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56b968
cRGBA g_carSelectSceneColour(150, 150, 150, 255);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56b998
const sColour g_carSelectAmbient0(0.5f, 0.5f, 0.5f, 1.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56b980
const sColour g_carSelectDiffuse0(1.0f, 1.0f, 1.0f, 1.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56b970
const sColour g_carSelectSpecular0(0.5f, 0.5f, 0.5f, 1.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56b9e0
const Vector g_carSelectDirection0(0.0f, -0.707f, -0.707f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56b958
const sColour g_carSelectAmbient1(0.5f, 0.5f, 0.5f, 1.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56b9f0
const sColour g_carSelectDiffuse1(1.0f, 1.0f, 1.0f, 1.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56b9a8
const sColour g_carSelectSpecular1(0.5f, 0.5f, 0.5f, 1.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56ba00
const Vector g_carSelectDirection1 = Vector(-0.707f, 0.0f, -0.707f);

// FUNCTION: LEGORACERS2 0x42b690
cCarSelect::cCarSelect()
	: cHudWidget(-1), m_cameraHandle(-1), m_unk0x48(0), m_count(0), m_current(0), m_camera(0),
	  m_view(0), m_scene(0), m_sceneHandle(-1), m_size(0.0f, 0.0f), m_pos(0.0f, 0.0f)
{
	for (int i = 0; i < 2; i++) {
		m_lights[i] = 0;
		m_lightHandles[i] = -1;
	}
}

// FUNCTION: LEGORACERS2 0x42b710
void cCarSelect::Initialise(cFont* p_font)
{
	m_font = p_font;
	cCarDisplay* view = new cCarDisplay;
	m_view = view;
	view->Initialise();
}

// FUNCTION: LEGORACERS2 0x42b770
void cCarSelect::ShutDown()
{
	if (m_cameraHandle != -1) {
		gTheGameManager.m_pSecondaryManager->ReturnCamera3D(*((cObject**) &m_camera), m_cameraHandle);
		m_cameraHandle = -1;
	}

	RemoveLights();
	m_view->ShutDown();
	delete m_view;
}

// FUNCTION: LEGORACERS2 0x42b7c0
void cCarSelect::Begin(int p_id, const sVec2& p_pos, float p_scale, int p_flag, int p_build, int p_wrap)
{
	cMenuItem::Begin();
	m_id = p_id;
	m_wrap = p_wrap;
	m_unk0x48 = p_flag;
	m_count = 0;
	m_current = 0;
	m_cameraHandle = gTheGameManager.m_pSecondaryManager->GetCamera3D(*((cObject**) &m_camera));
	m_size = CarSelectViewPortSize;
	m_size *= p_scale;
	float halfHeight = m_size.m_y * 0.5f;
	m_pos = p_pos;
	m_pos.m_y = halfHeight + m_pos.m_y;
	if (p_build) {
		SetUpLights();
	}

	m_view->m_unk0x04 = (char*) gTheGameManager.m_pSecondaryManager->m_pUniqueBlocksManager;
	SetUpViewPort(m_pos, m_size);
	if (!m_unk0x48) {
		FindMenuItemBounds();
		sVec2 centre = HudMin();
		centre += HudMax();
		centre *= 0.5f;
		SetUpArrowOverlays(*(const sVec2*) &centre, centre.m_x - HudMin().m_x, -1, 1.0f);
	}

	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x42b900
void cCarSelect::AddCar(sCarBrickData* p_model)
{
	m_models[m_count] = p_model;
	m_count = m_count + 1;
}

// FUNCTION: LEGORACERS2 0x42b920
void cCarSelect::SetCurrCar(int p_index)
{
	m_current = p_index;
	Quaternion rot;
	(Vector&) rot = MakeVector(0.0f, 0.0f, 0.0f);
	rot.m_w = 1.0f;
	m_view->SetNewCar(m_models[m_current], *(Vector*) &CarSelectPos, rot, 1);
}

// FUNCTION: LEGORACERS2 0x42b990
int cCarSelect::Update(int& p_out, const sEdgeControlData& p_input)
{
	p_out = -1;
	if (!m_unk0x48) {
		int step = UpdateArrows(p_input, 1);
		if (step) {
			int cur = m_current;
			int start = cur;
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
			} while (m_models[cur]->m_count == 0 && cur != start);

			if (m_current != start) {
				Quaternion rot;
				(Vector&) rot = MakeVector(0.0f, 0.0f, 0.0f);
				rot.m_w = 1.0f;
				m_view->SetNewCar(m_models[m_current], *(Vector*) &CarSelectPos, rot, 1);
				p_out = 3;
			}
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x42baa0
void cCarSelect::End()
{
	if (!m_unk0x48) {
		RemoveArrowOverlays();
	}

	cMenuItem::End();
	if (m_cameraHandle != -1) {
		gTheGameManager.m_pSecondaryManager->ReturnCamera3D(*((cObject**) &m_camera), m_cameraHandle);
		m_cameraHandle = -1;
	}

	RemoveLights();
	m_view->DestroyCar();
}

// FUNCTION: LEGORACERS2 0x42bb00
void cCarSelect::SetClipWindow(const sVec2& p_min, const sVec2& p_max)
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

// FUNCTION: LEGORACERS2 0x42bb90
void cCarSelect::FindMenuItemBounds()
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

// FUNCTION: LEGORACERS2 0x42bc90
int cCarSelect::GetCCData(sCarBrickData*& p_out)
{
	p_out = m_models[m_current];
	return m_current;
}

// FUNCTION: LEGORACERS2 0x42bcb0
void cCarSelect::SetUpLights()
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

	m_scene->m_desc.m_colour = g_carSelectSceneColour;
	m_scene->SetLightInfo();
	m_lights[0]->m_ambient = g_carSelectAmbient0;
	m_lights[0]->m_diffuse = g_carSelectDiffuse0;
	m_lights[0]->m_specular = g_carSelectSpecular0;
	m_lights[0]->m_direction = g_carSelectDirection0;
	m_lights[0]->SwitchLight(1);
	m_lights[0]->SetLightInfo();
	m_lights[1]->m_ambient = g_carSelectAmbient1;
	m_lights[1]->m_diffuse = g_carSelectDiffuse1;
	m_lights[1]->m_specular = g_carSelectSpecular1;
	m_lights[1]->m_direction = g_carSelectDirection1;
	m_lights[1]->SwitchLight(1);
	m_lights[1]->SetLightInfo();
}

// FUNCTION: LEGORACERS2 0x42bea0
void cCarSelect::RemoveLights()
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

// FUNCTION: LEGORACERS2 0x42bf00
void cCarSelect::SetUpViewPort(const sVec2& p_pos, const sVec2& p_size)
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
			float fov = g_unk0x53063c;
			m_camera->m_fov = fov;
			m_camera->SetCameraActive();
			target = g_carSelectTarget;
			target += g_carSelectTargetOffset;
			eye = g_carSelectTarget;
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
