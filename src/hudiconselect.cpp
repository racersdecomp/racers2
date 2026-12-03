#include "speedconv.h"
#include "gamestatics.h"
#include "hudiconselect.h"
#include "minifig.h"

// cHudSprite is a cLegoMiniFig (minifig.h).
inline void cHudSprite::PickHead(int p_a) { ((cLegoMiniFig*) this)->PickHead(p_a); }
inline void cHudSprite::PickTorso(int p_a, int p_b) { ((cLegoMiniFig*) this)->PickTorso(p_a, p_b); }
inline void cHudSprite::PickLegs(int p_a) { ((cLegoMiniFig*) this)->PickLegs(p_a); }
inline void cHudSprite::PickExpression(int p_a) { ((cLegoMiniFig*) this)->PickExpression(p_a); }
inline void cHudSprite::PickFace(int p_a) { ((cLegoMiniFig*) this)->PickFace(p_a); }
inline void cHudSprite::ChangeMiniFigMode(int p_a) { ((cLegoMiniFig*) this)->ChangeMiniFigMode(p_a); }

// 0x42c0a0 (jmp thunk) / 0x42c0b0: compiler-generated dynamic initialiser of this unit's copy of
// DOUBLE_PI (0x56ba80), from maths.h. Not annotated. The thunks at 0x42c0c0 - 0x42c3e0 and the
// initialisers behind them build the globals below, in this order.

// GLOBAL: LEGORACERS2 0x53066c
const float g_unk0x53066c = 50.0f;
// GLOBAL: LEGORACERS2 0x56ba58
sHudVec2 g_unk0x56ba58(0.3f, 0.5f);
// GLOBAL: LEGORACERS2 0x56ba60
sHudVec3 g_unk0x56ba60 = sHudVec3(-100.0f, 0.0f, 0.0f);
// GLOBAL: LEGORACERS2 0x56ba48
sHudVec3 g_unk0x56ba48 = sHudVec3(-99.6f, 1.5f, 3.0f);
// GLOBAL: LEGORACERS2 0x56ba70
sHudVec3 g_unk0x56ba70 = sHudVec3(-0.4f, -0.9f, -3.0f);
// GLOBAL: LEGORACERS2 0x56ba7c
sHudColour g_unk0x56ba7c(150, 150, 150, 255);
// GLOBAL: LEGORACERS2 0x56bab0
sHudVec4 g_unk0x56bab0(0.5f, 0.5f, 0.5f, 1.0f);
// GLOBAL: LEGORACERS2 0x56bac0
sHudVec4 g_unk0x56bac0(1.0f, 1.0f, 1.0f, 1.0f);
// GLOBAL: LEGORACERS2 0x56bae0
sHudVec4 g_unk0x56bae0(0.5f, 0.5f, 0.5f, 1.0f);
// GLOBAL: LEGORACERS2 0x56baf0
sHudVec3 g_unk0x56baf0(0.0f, -0.70710677f, -0.70710677f);
// GLOBAL: LEGORACERS2 0x56baa0
sHudVec4 g_unk0x56baa0(0.5f, 0.5f, 0.5f, 1.0f);
// GLOBAL: LEGORACERS2 0x56ba38
sHudVec4 g_unk0x56ba38(1.0f, 1.0f, 1.0f, 1.0f);
// GLOBAL: LEGORACERS2 0x56ba28
sHudVec4 g_unk0x56ba28(0.5f, 0.5f, 0.5f, 1.0f);
// GLOBAL: LEGORACERS2 0x56bad0
sHudVec3 g_unk0x56bad0 = sHudVec3(-0.70710677f, 0.0f, -0.70710677f);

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
		g_unk0x554470->ReturnCamera3D((cObject**) &m_camera, m_cameraHandle);
		m_cameraHandle = -1;
	}

	if (m_spriteHandle != -1) {
		g_unk0x554470->ReturnMiniFig((cObject**) &m_sprite, m_spriteHandle);
		m_spriteHandle = -1;
	}

	RemoveLights();
}

// FUNCTION: LEGORACERS2 0x42c510
void cMiniFigSelect::Begin(int p_id, sHudVec2* p_pos, float p_scale, int p_flag, int p_build, int p_wrap)
{
	FUN_00419740();
	m_id = p_id;
	m_wrap = p_wrap;
	m_unk0x48 = p_flag;
	m_count = 0;
	m_current = 0;
	cHudResources* figs = g_unk0x554470;
	m_spriteHandle = figs->GetMiniFig((cObject**) &m_sprite);
	cHudResources* cams = g_unk0x554470;
	m_cameraHandle = cams->GetCamera3D((cObject**) &m_camera);
	m_size = g_unk0x56ba58;
	m_size *= p_scale;
	float halfHeight = m_size.m_y * 0.5f;
	m_pos = *p_pos;
	m_pos.m_y = halfHeight + m_pos.m_y;
	if (p_build) {
		SetUpLights();
	}

	SetUpViewPort(&m_pos, &m_size);
	m_sprite->ChangeMiniFigMode(6);
	m_sprite->m_unk0x64->m_unk0x58.VTable0x20(&g_unk0x56ba60);
	if (!m_unk0x48) {
		FindMenuItemBounds();
		sHudVec2 centre = HudMin();
		centre += HudMax();
		centre *= 0.5f;
		SetUpArrowOverlays((const sVec2*) &centre, centre.m_x - HudMin().m_x, -1, 1.0f);
	}

	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x42c670
void cMiniFigSelect::FUN_0042c670(sHudIconEntry* p_entry)
{
	m_entries[m_count] = *p_entry;
	m_count = m_count + 1;
}

// FUNCTION: LEGORACERS2 0x42c6b0
void cMiniFigSelect::FUN_0042c6b0(int p_index)
{
	m_current = p_index;
	FUN_0042c810(p_index);
}

// FUNCTION: LEGORACERS2 0x42c6d0
int cMiniFigSelect::Update(int* p_out, sEdgeControlData* p_input)
{
	*p_out = -1;
	if (!m_unk0x48) {
		int step = UpdateArrows(p_input, 1);
		if (step) {
			int cur = m_current;
			int start = cur;
			sHudIconEntry* entry;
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
			} while ((entry->m_unk0x00 < 0 || entry->m_unk0x04 < 0 || entry->m_unk0x08 < 0 || entry->m_unk0x0c < 0) && cur != start);

			if (m_current != start) {
				FUN_0042c810(m_current);
				*p_out = 3;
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
		g_unk0x554470->ReturnCamera3D((cObject**) &m_camera, m_cameraHandle);
		m_cameraHandle = -1;
	}

	if (m_spriteHandle != -1) {
		g_unk0x554470->ReturnMiniFig((cObject**) &m_sprite, m_spriteHandle);
		m_spriteHandle = -1;
	}

	RemoveLights();
}

// FUNCTION: LEGORACERS2 0x42c810
void cMiniFigSelect::FUN_0042c810(int p_index)
{
	m_sprite->PickHead(m_entries[p_index].m_unk0x00);
	m_sprite->PickFace(m_entries[p_index].m_unk0x04);
	m_sprite->PickExpression(0);
	m_sprite->PickTorso(m_entries[p_index].m_unk0x08, 0);
	m_sprite->PickLegs(m_entries[p_index].m_unk0x0c);
}

// FUNCTION: LEGORACERS2 0x42c880
void cMiniFigSelect::SetClipWindow(const sVec2* p_min, const sVec2* p_max)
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

// FUNCTION: LEGORACERS2 0x42c910
void cMiniFigSelect::FindMenuItemBounds()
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

// FUNCTION: LEGORACERS2 0x42ca10
int cMiniFigSelect::FUN_0042ca10(sHudIconEntry* p_out)
{
	*p_out = m_entries[m_current];
	return m_current;
}

// FUNCTION: LEGORACERS2 0x42ca50
void cMiniFigSelect::SetUpLights()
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

	m_scene->m_ambient = g_unk0x56ba7c;
	m_scene->FUN_004bedb0();
	m_lights[0]->m_params.m_ambient = g_unk0x56bab0;
	m_lights[0]->m_params.m_diffuse = g_unk0x56bac0;
	m_lights[0]->m_params.m_specular = g_unk0x56bae0;
	m_lights[0]->m_params.m_direction = g_unk0x56baf0;
	m_lights[0]->m_params.FUN_004bed30(1);
	m_lights[0]->FUN_004bef60();
	m_lights[1]->m_params.m_ambient = g_unk0x56baa0;
	m_lights[1]->m_params.m_diffuse = g_unk0x56ba38;
	m_lights[1]->m_params.m_specular = g_unk0x56ba28;
	m_lights[1]->m_params.m_direction = g_unk0x56bad0;
	m_lights[1]->m_params.FUN_004bed30(1);
	m_lights[1]->FUN_004bef60();
}

// FUNCTION: LEGORACERS2 0x42cc40
void cMiniFigSelect::RemoveLights()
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

// FUNCTION: LEGORACERS2 0x42cca0
void cMiniFigSelect::SetUpViewPort(sHudVec2* p_pos, sHudVec2* p_size)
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
			float fov = g_unk0x53066c;
			m_camera->m_unk0x1a4 = fov;
			m_camera->SetCameraActive();
			target = g_unk0x56ba48;
			// match-only: x is summed from the globals (not from target) and y/z go through a pointer;
			// the plain `target += offset` reloads x from target and orders y/z the other way (fpu1).
			sHudVec3* targetPtr = &target;
			targetPtr->m_x = g_unk0x56ba70.m_x + g_unk0x56ba48.m_x;
			targetPtr->m_y += g_unk0x56ba70.m_y;
			targetPtr->m_z += g_unk0x56ba70.m_z;
			eye = g_unk0x56ba48;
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
