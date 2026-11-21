// This unit's pi (0x530630, the first thing in its .rdata); match-only naming so reccmp pairs it (rule D3).
// GLOBAL: LEGORACERS2 0x530630
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "hudmodelselect.h"
#include "carbrickdisplay.h"

// cHudView is a cCarBrickDisplay (carbrickdisplay.h).
inline void cHudView::FUN_0046a2e0() { ((cCarBrickDisplay*) this)->FUN_0046a2e0(); }
inline void cHudView::FUN_0046a4a0() { ((cCarBrickDisplay*) this)->FUN_0046a4a0(); }
inline void cHudView::FUN_0046a880() { ((cCarBrickDisplay*) this)->FUN_0046a880(); }
inline void cHudView::FUN_0046a8e0(sHudModel* p_model, sHudVec3* p_pos, sQuat* p_rot, int p_a)
{
	((cCarBrickDisplay*) this)->FUN_0046a8e0((sCarBrickData*) p_model, (sVec3*) p_pos, p_rot, p_a);
}

// 0x42b3a0 (jmp thunk) / 0x42b3b0: compiler-generated dynamic initialiser of this unit's copy of
// g_twoPi (0x56b9b8), from maths.h. Not annotated. The thunks at 0x42b3c0 - 0x42b660 and the
// initialisers behind them build the globals below, in this order.

// GLOBAL: LEGORACERS2 0x53063c
const float g_unk0x53063c = 25.0f;
// GLOBAL: LEGORACERS2 0x56b990
sHudVec2 g_unk0x56b990(0.4f, 0.5f);
// GLOBAL: LEGORACERS2 0x56b9d0
sHudVec3 g_unk0x56b9d0(100.0f, 0.0f, 0.0f);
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
sHudVec3 g_unk0x56b9e0(0.0f, -0.70710677f, -0.70710677f);
// GLOBAL: LEGORACERS2 0x56b958
sHudVec4 g_unk0x56b958(0.5f, 0.5f, 0.5f, 1.0f);
// GLOBAL: LEGORACERS2 0x56b9f0
sHudVec4 g_unk0x56b9f0(1.0f, 1.0f, 1.0f, 1.0f);
// GLOBAL: LEGORACERS2 0x56b9a8
sHudVec4 g_unk0x56b9a8(0.5f, 0.5f, 0.5f, 1.0f);
// GLOBAL: LEGORACERS2 0x56ba00
sHudVec3 g_unk0x56ba00 = sHudVec3(-0.70710677f, 0.0f, -0.70710677f);

// FUNCTION: LEGORACERS2 0x42b690
cHudModelSelect::cHudModelSelect()
	: cHudWidget(-1), m_cameraHandle(-1), m_unk0x48(0), m_count(0), m_current(0), m_camera(0),
	  m_view(0), m_scene(0), m_sceneHandle(-1), m_size(0.0f, 0.0f), m_pos(0.0f, 0.0f)
{
	for (int i = 0; i < 2; i++) {
		m_lights[i] = 0;
		m_lightHandles[i] = -1;
	}
}

// FUNCTION: LEGORACERS2 0x42b710
void cHudModelSelect::VTable0x04(sFont* p_font)
{
	m_font = p_font;
	cHudView* view = new cHudView;
	m_view = view;
	view->FUN_0046a2e0();
}

// FUNCTION: LEGORACERS2 0x42b770
void cHudModelSelect::VTable0x08()
{
	if (m_cameraHandle != -1) {
		g_unk0x554470->FUN_00429130((cObject**) &m_camera, m_cameraHandle);
		m_cameraHandle = -1;
	}

	FUN_0042bea0();
	m_view->FUN_0046a4a0();
	delete m_view;
}

// FUNCTION: LEGORACERS2 0x42b7c0
void cHudModelSelect::FUN_0042b7c0(int p_id, sHudVec2* p_pos, float p_scale, int p_flag, int p_build, int p_wrap)
{
	FUN_00419740();
	m_id = p_id;
	m_wrap = p_wrap;
	m_unk0x48 = p_flag;
	m_count = 0;
	m_current = 0;
	m_cameraHandle = g_unk0x554470->FUN_004290b0((cObject**) &m_camera);
	m_size = g_unk0x56b990;
	m_size *= p_scale;
	float h = m_size.m_y * 0.5f;
	m_pos = *p_pos;
	m_pos.m_y = h + m_pos.m_y;
	if (p_build) {
		FUN_0042bcb0();
	}

	m_view->m_unk0x04 = (int) g_unk0x554470->m_unk0x74;
	FUN_0042bf00(&m_pos, &m_size);
	if (!m_unk0x48) {
		VTable0x00();
		sHudVec2 v = HudMin();
		v += HudMax();
		v *= 0.5f;
		FUN_00419780((const sVec2*) &v, v.m_x - HudMin().m_x, -1, 1.0f);
	}

	VTable0x00();
}

// FUNCTION: LEGORACERS2 0x42b900
void cHudModelSelect::FUN_0042b900(sHudModel* p_model)
{
	m_models[m_count] = p_model;
	m_count = m_count + 1;
}

// FUNCTION: LEGORACERS2 0x42b920
void cHudModelSelect::FUN_0042b920(int p_index)
{
	m_current = p_index;
	sQuat rot;
	(sVec3&) rot = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	rot.m_w = 1.0f;
	m_view->FUN_0046a8e0(m_models[m_current], &g_unk0x56b9d0, &rot, 1);
}

// FUNCTION: LEGORACERS2 0x42b990
int cHudModelSelect::VTable0x10(int* p_out, sInputDeviceRecord* p_a)
{
	*p_out = -1;
	if (!m_unk0x48) {
		int step = FUN_00419940(p_a, 1);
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
				sQuat rot;
				(sVec3&) rot = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
				rot.m_w = 1.0f;
				m_view->FUN_0046a8e0(m_models[m_current], &g_unk0x56b9d0, &rot, 1);
				*p_out = 3;
			}
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x42baa0
void cHudModelSelect::VTable0x0c()
{
	if (!m_unk0x48) {
		FUN_00419910();
	}

	cMenuItem::VTable0x0c();
	if (m_cameraHandle != -1) {
		g_unk0x554470->FUN_00429130((cObject**) &m_camera, m_cameraHandle);
		m_cameraHandle = -1;
	}

	FUN_0042bea0();
	m_view->FUN_0046a880();
}

// FUNCTION: LEGORACERS2 0x42bb00
void cHudModelSelect::VTable0x14(const sVec2* p_min, const sVec2* p_max)
{
	float* p_a = (float*) p_min;
	float* p_b = (float*) p_max;
	cMenuItem::VTable0x14(p_min, p_max);
	sHudVec2 size = *(sHudVec2*) p_b;
	size.m_x = size.m_x - p_a[0];
	size.m_y = size.m_y - p_a[1];
	if (size.m_x > m_size.m_x) {
		size.m_x = m_size.m_x;
	}

	if (size.m_y > m_size.m_y) {
		size.m_y = m_size.m_y;
	}

	FUN_0042bf00(&m_pos, &size);
}

// FUNCTION: LEGORACERS2 0x42bb90
void cHudModelSelect::VTable0x00()
{
	sHudVec2 min;
	sHudVec2 max;
	cMenuItem::VTable0x00();
	min.m_x = (float) g_unk0x65307c->m_width;
	max.m_x = (float) g_unk0x65307c->m_height;
	if (min.m_x >= 0.001f && max.m_x >= 0.001f) {
		float invW = 1.0f / min.m_x;
		max.m_x = 1.0f / max.m_x;
		min.m_x = m_camera->m_x * invW;
		min.m_y = m_camera->m_y * max.m_x;
		max.m_y = m_camera->m_h * max.m_x;
		float right = invW * m_camera->m_w;
		right += min.m_x;
		max.m_y += min.m_y;
		if (min.m_x < HudMin().m_x) {
			HudMin().m_x = min.m_x;
		}

		if (min.m_y < HudMin().m_y) {
			HudMin().m_y = min.m_y;
		}

		if (right > HudMax().m_x) {
			HudMax().m_x = right;
		}

		if (max.m_y > HudMax().m_y) {
			HudMax().m_y = max.m_y;
		}
	}
}

// FUNCTION: LEGORACERS2 0x42bc90
int cHudModelSelect::FUN_0042bc90(sHudModel** p_out)
{
	*p_out = m_models[m_current];
	return m_current;
}

// FUNCTION: LEGORACERS2 0x42bcb0
void cHudModelSelect::FUN_0042bcb0()
{
	if (m_sceneHandle == -1) {
		m_sceneHandle = g_unk0x554470->FUN_00429220((cObject**) &m_scene);
	}

	for (int i = 0; i < 2; i++) {
		if (m_lightHandles[i] == -1) {
			cHudResources* res = g_unk0x554470;
			m_lightHandles[i] = res->FUN_004292a0((cObject**) &m_lights[i]);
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
void cHudModelSelect::FUN_0042bea0()
{
	if (m_sceneHandle != -1) {
		g_unk0x554470->FUN_00429280((cObject**) &m_scene, m_sceneHandle);
		m_sceneHandle = -1;
	}

	for (int i = 0; i < 2; i++) {
		if (m_lightHandles[i] != -1) {
			g_unk0x554470->FUN_00429320((cObject**) &m_lights[i], m_lightHandles[i]);
			m_lightHandles[i] = -1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x42bf00
void cHudModelSelect::FUN_0042bf00(sHudVec2* p_pos, sHudVec2* p_size)
{
	sHudVec3 target;
	sHudVec3 eye;
	if (m_camera) {
		if (p_size->m_x >= 0.01f && p_size->m_y >= 0.01f) {
			{
				sHudVec2 v = *p_size;
				v *= -0.5f;
				v += *p_pos;
				float w = (float) g_unk0x65307c->m_width;
				float h = (float) g_unk0x65307c->m_height;
				m_camera->FUN_004ba810(sHudRect(FUN_inline_FloatToInt(v.m_x * w), FUN_inline_FloatToInt(v.m_y * h),
					FUN_inline_FloatToInt(w * p_size->m_x), FUN_inline_FloatToInt(h * p_size->m_y)));
			}
			float fov = g_unk0x53063c;
			m_camera->m_unk0x1a4 = fov;
			m_camera->FUN_004ba3b0();
			target = g_unk0x56b9c0;
			target += g_unk0x56ba10;
			eye = g_unk0x56b9c0;
			{
				sHudVec3 up;
				up.m_x = 0.0f;
				up.m_y = 1.0f;
				up.m_z = 0.0f;
				m_camera->FUN_004bb120(&eye, &target, &up);
			}
		}
		else {
			m_camera->m_unk0x1c0 = 0;
		}
	}
}
