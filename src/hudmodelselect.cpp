// This unit's pi (0x530630, the first thing in its .rdata); match-only naming so reccmp pairs it (rule D3).
// GLOBAL: LEGORACERS2 0x530630
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "hudmodelselect.h"
#include "carbrickdisplay.h"

// cHudView is a cCarDisplay (carbrickdisplay.h).
inline void cHudView::Initialise() { ((cCarDisplay*) this)->Initialise(); }
inline void cHudView::ShutDown() { ((cCarDisplay*) this)->ShutDown(); }
inline void cHudView::DestroyCar() { ((cCarDisplay*) this)->DestroyCar(); }
inline void cHudView::SetNewCar(sHudModel* p_model, sHudVec3* p_pos, Quaternion* p_rot, int p_a)
{
	((cCarDisplay*) this)->SetNewCar((sCarBrickData*) p_model, (Vector*) p_pos, p_rot, p_a);
}

// 0x42b3a0 (jmp thunk) / 0x42b3b0: compiler-generated dynamic initialiser of this unit's copy of
// DOUBLE_PI (0x56b9b8), from maths.h. Not annotated. The thunks at 0x42b3c0 - 0x42b660 and the
// initialisers behind them build the globals below, in this order.

// GLOBAL: LEGORACERS2 0x53063c
const float g_unk0x53063c = 25.0f;
// GLOBAL: LEGORACERS2 0x56b990
sHudVec2 CarSelectViewPortSize(0.4f, 0.5f);
// GLOBAL: LEGORACERS2 0x56b9d0
sHudVec3 CarSelectPos(100.0f, 0.0f, 0.0f);
// GLOBAL: LEGORACERS2 0x56b9c0
sHudVec3 g_unk0x56b9c0(116.0f, 8.4f, 10.0f);
// GLOBAL: LEGORACERS2 0x56ba10
sHudVec3 g_unk0x56ba10 = sHudVec3((-16.2f), -6.0f, -10.0f);
// GLOBAL: LEGORACERS2 0x56b968
sHudColour g_unk0x56b968(150, 150, 150, 255);
// GLOBAL: LEGORACERS2 0x56b998
sHudVec4 g_unk0x56b998(0.5f, 0.5f, 0.5f, 1.0f);
// GLOBAL: LEGORACERS2 0x56b980
sHudVec4 g_unk0x56b980(1.0f, 1.0f, 1.0f, 1.0f);
// GLOBAL: LEGORACERS2 0x56b970
sHudVec4 g_unk0x56b970(0.5f, 0.5f, 0.5f, 1.0f);
// GLOBAL: LEGORACERS2 0x56b9e0
sHudVec3 g_unk0x56b9e0(0.0f, -0.707f, -0.707f);
// GLOBAL: LEGORACERS2 0x56b958
sHudVec4 g_unk0x56b958(0.5f, 0.5f, 0.5f, 1.0f);
// GLOBAL: LEGORACERS2 0x56b9f0
sHudVec4 g_unk0x56b9f0(1.0f, 1.0f, 1.0f, 1.0f);
// GLOBAL: LEGORACERS2 0x56b9a8
sHudVec4 g_unk0x56b9a8(0.5f, 0.5f, 0.5f, 1.0f);
// GLOBAL: LEGORACERS2 0x56ba00
sHudVec3 g_unk0x56ba00 = sHudVec3(-0.707f, 0.0f, -0.707f);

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
	cHudView* view = new cHudView;
	m_view = view;
	view->Initialise();
}

// FUNCTION: LEGORACERS2 0x42b770
void cCarSelect::ShutDown()
{
	if (m_cameraHandle != -1) {
		g_unk0x554470->ReturnCamera3D((cObject**) &m_camera, m_cameraHandle);
		m_cameraHandle = -1;
	}

	RemoveLights();
	m_view->ShutDown();
	delete m_view;
}

// FUNCTION: LEGORACERS2 0x42b7c0
void cCarSelect::Begin(int p_id, sHudVec2* p_pos, float p_scale, int p_flag, int p_build, int p_wrap)
{
	FUN_00419740();
	m_id = p_id;
	m_wrap = p_wrap;
	m_unk0x48 = p_flag;
	m_count = 0;
	m_current = 0;
	m_cameraHandle = g_unk0x554470->GetCamera3D((cObject**) &m_camera);
	m_size = CarSelectViewPortSize;
	m_size *= p_scale;
	float halfHeight = m_size.m_y * 0.5f;
	m_pos = *p_pos;
	m_pos.m_y = halfHeight + m_pos.m_y;
	if (p_build) {
		SetUpLights();
	}

	m_view->m_unk0x04 = (int) g_unk0x554470->m_unk0x74;
	SetUpViewPort(&m_pos, &m_size);
	if (!m_unk0x48) {
		FindMenuItemBounds();
		sHudVec2 centre = HudMin();
		centre += HudMax();
		centre *= 0.5f;
		SetUpArrowOverlays((const sVec2*) &centre, centre.m_x - HudMin().m_x, -1, 1.0f);
	}

	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x42b900
void cCarSelect::FUN_0042b900(sHudModel* p_model)
{
	m_models[m_count] = p_model;
	m_count = m_count + 1;
}

// FUNCTION: LEGORACERS2 0x42b920
void cCarSelect::SetCurrCar(int p_index)
{
	m_current = p_index;
	Quaternion rot;
	(Vector&) rot = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	rot.m_w = 1.0f;
	m_view->SetNewCar(m_models[m_current], &CarSelectPos, &rot, 1);
}

// FUNCTION: LEGORACERS2 0x42b990
int cCarSelect::Update(int* p_out, sEdgeControlData* p_input)
{
	*p_out = -1;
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
			} while (m_models[cur]->m_unk0x00 == 0 && cur != start);

			if (m_current != start) {
				Quaternion rot;
				(Vector&) rot = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
				rot.m_w = 1.0f;
				m_view->SetNewCar(m_models[m_current], &CarSelectPos, &rot, 1);
				*p_out = 3;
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
		g_unk0x554470->ReturnCamera3D((cObject**) &m_camera, m_cameraHandle);
		m_cameraHandle = -1;
	}

	RemoveLights();
	m_view->DestroyCar();
}

// FUNCTION: LEGORACERS2 0x42bb00
void cCarSelect::SetClipWindow(const sVec2* p_min, const sVec2* p_max)
{
	float* min = (float*) p_min;
	float* max = (float*) p_max;
	cMenuItem::SetClipWindow(p_min, p_max);
	sHudVec2 size = *(sHudVec2*) max;
	size.m_x = size.m_x - min[0];
	size.m_y = size.m_y - min[1];
	if (size.m_x > m_size.m_x) {
		size.m_x = m_size.m_x;
	}

	if (size.m_y > m_size.m_y) {
		size.m_y = m_size.m_y;
	}

	SetUpViewPort(&m_pos, &size);
}

// FUNCTION: LEGORACERS2 0x42bb90
void cCarSelect::FindMenuItemBounds()
{
	sHudVec2 min;
	sHudVec2 max;
	cMenuItem::FindMenuItemBounds();
	min.m_x = (float) gpDisplayChars->m_width;
	max.m_x = (float) gpDisplayChars->m_height;
	if (min.m_x >= 0.001f && max.m_x >= 0.001f) {
		float invW = 1.0f / min.m_x;
		max.m_x = 1.0f / max.m_x;
		min.m_x = m_camera->m_x * invW;
		min.m_y = m_camera->m_y * max.m_x;
		sHudVec2 size(invW * m_camera->m_w, m_camera->m_h * max.m_x);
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
int cCarSelect::FUN_0042bc90(sHudModel** p_out)
{
	*p_out = m_models[m_current];
	return m_current;
}

// FUNCTION: LEGORACERS2 0x42bcb0
void cCarSelect::SetUpLights()
{
	if (m_sceneHandle == -1) {
		m_sceneHandle = g_unk0x554470->GetAmbientLight((cObject**) &m_scene);
	}

	for (int i = 0; i < 2; i++) {
		if (m_lightHandles[i] == -1) {
			cHudResources* res = g_unk0x554470;
			m_lightHandles[i] = res->GetDirectionalLight((cObject**) &m_lights[i]);
		}
	}

	m_scene->m_ambient = g_unk0x56b968;
	m_scene->FUN_004bedb0();
	m_lights[0]->m_params.m_ambient = g_unk0x56b998;
	m_lights[0]->m_params.m_diffuse = g_unk0x56b980;
	m_lights[0]->m_params.m_specular = g_unk0x56b970;
	m_lights[0]->m_params.m_direction = g_unk0x56b9e0;
	m_lights[0]->m_params.FUN_004bed30(1);
	m_lights[0]->FUN_004bef60();
	m_lights[1]->m_params.m_ambient = g_unk0x56b958;
	m_lights[1]->m_params.m_diffuse = g_unk0x56b9f0;
	m_lights[1]->m_params.m_specular = g_unk0x56b9a8;
	m_lights[1]->m_params.m_direction = g_unk0x56ba00;
	m_lights[1]->m_params.FUN_004bed30(1);
	m_lights[1]->FUN_004bef60();
}

// FUNCTION: LEGORACERS2 0x42bea0
void cCarSelect::RemoveLights()
{
	if (m_sceneHandle != -1) {
		g_unk0x554470->ReturnAmbientLight((cObject**) &m_scene, m_sceneHandle);
		m_sceneHandle = -1;
	}

	for (int i = 0; i < 2; i++) {
		if (m_lightHandles[i] != -1) {
			g_unk0x554470->ReturnDirectionalLight((cObject**) &m_lights[i], m_lightHandles[i]);
			m_lightHandles[i] = -1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x42bf00
void cCarSelect::SetUpViewPort(sHudVec2* p_pos, sHudVec2* p_size)
{
	sHudVec3 target;
	sHudVec3 eye;
	if (m_camera) {
		if (p_size->m_x >= 0.01f && p_size->m_y >= 0.01f) {
			{
				sHudVec2 corner = *p_size;
				corner *= -0.5f;
				corner += *p_pos;
				float screenWidth = (float) gpDisplayChars->m_width;
				float screenHeight = (float) gpDisplayChars->m_height;
				m_camera->SetDimensions(sHudRect(FUN_inline_FloatToInt(corner.m_x * screenWidth), FUN_inline_FloatToInt(corner.m_y * screenHeight),
					FUN_inline_FloatToInt(screenWidth * p_size->m_x), FUN_inline_FloatToInt(screenHeight * p_size->m_y)));
			}
			float fov = g_unk0x53063c;
			m_camera->m_unk0x1a4 = fov;
			m_camera->SetCameraActive();
			target = g_unk0x56b9c0;
			// match-only: x is summed from the globals (not from target) and y/z go through a pointer;
			// the plain `target += offset` reloads x from target and orders y/z the other way (fpu1).
			sHudVec3* targetPtr = &target;
			targetPtr->m_x = g_unk0x56ba10.m_x + g_unk0x56b9c0.m_x;
			targetPtr->m_y += g_unk0x56ba10.m_y;
			targetPtr->m_z += g_unk0x56ba10.m_z;
			eye = g_unk0x56b9c0;
			{
				sHudVec3 up;
				up.m_x = 0.0f;
				up.m_y = 1.0f;
				up.m_z = 0.0f;
				m_camera->PointAtThereFromHere(eye, target, up);
			}
		}
		else {
			m_camera->m_unk0x1c0 = 0;
		}
	}
}
