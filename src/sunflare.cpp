// This unit's pi (0x532b54): maths.h's copy is this one, so the 2 pi initialiser loads it (rule D3).
// GLOBAL: LEGORACERS2 0x532b54
const float c_sunFlarePi = 3.1415927f;
#define LR2_UNIT_PI c_sunFlarePi

#include "speedconv.h"
#include "sunflare.h"

#include "camera.h"
#include "collision.h"
#include "collisionworld.h"
#include "maths.h"
#include "occlusion.h"
#include "model.h"
#include "particlepool.h"
#include "v4renderer.h"

extern float g_unk0x579114; // frame time

// The camera position object at gpCurrentCamera + 0x58 (slot 5 returns the position).
class cSunFlareCameraPos {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual Vector* VTable0x14() = 0;
};

// Static initialisers: 0x46ebb0 (2 pi, from maths.h), 0x46f6d0 (the factory).


// Time scale of the fade.

// Size of each flare (screen fraction) and the texture it uses.
// GLOBAL: LEGORACERS2 0x5471a0
const float c_sunFlareSize[21] = {
	0.33333334f, 0.06666667f, 0.055555556f, 0.0f, 0.013333334f, 0.05f, 0.06666667f,
	0.06666667f, 0.05f, 0.013333334f, 0.0f, 0.055555556f, 0.06666667f, 0.04f,
	0.0f, 0.05f, 0.013333334f, 0.04f, 0.025f, 0.0f, 0.013333334f,
};

// GLOBAL: LEGORACERS2 0x5471f4
const int c_sunFlareTexture[21] = {0, 1, 2, 1, 3, 2, 1, 1, 2, 3, 1, 2, 1, 1, 1, 1, 3, 1, 1, 1, 1};

// Defined further down, where the original has its initialiser 0x46f6d0: its name string follows the
// strings of the functions before it (D14).
extern cRegisterSunFlare g_sunFlareFactory;

// GLOBAL: LEGORACERS2 0x547248
cObjectFactory* g_unk0x547248 = &g_sunFlareFactory;

// FUNCTION: LEGORACERS2 0x46ebc0
cSunFlare::cSunFlare(sObjectDesc* p_desc) : cObject(0xd, p_desc, 0)
{
	const Quaternion* q = (const Quaternion*) &p_desc->m_placement;
	m_rot = *q;
}

// FUNCTION: LEGORACERS2 0x46ec10
void cSunFlare::InitialiseObject()
{
	sOverlaySpriteDesc desc;
	int i;

	cObjectList* list = cObjectList::GetpObjList();

	static sSunFlareInitColor colors[21] = {
		sSunFlareInitColor(0xffffff80), sSunFlareInitColor(0xffd08040), sSunFlareInitColor(0xffa08040),
		sSunFlareInitColor(0, 0, 0, 0), sSunFlareInitColor(0xffffffb0), sSunFlareInitColor(0xffc08040),
		sSunFlareInitColor(0xff808020), sSunFlareInitColor(0xff808020), sSunFlareInitColor(0xffc08040),
		sSunFlareInitColor(0xffffffb0), sSunFlareInitColor(0, 0, 0, 0), sSunFlareInitColor(0xffa08040),
		sSunFlareInitColor(0xffd08040), sSunFlareInitColor(0xff808040), sSunFlareInitColor(0, 0, 0, 0),
		sSunFlareInitColor(0xff808040), sSunFlareInitColor(0xffffffb0), sSunFlareInitColor(0xff808040),
		sSunFlareInitColor(0xff808020), sSunFlareInitColor(0, 0, 0, 0), sSunFlareInitColor(0xff808040),
	};

	cObject::InitialiseObject();

	m_texture[0] = g_renderer->LoadTexture("game data\\common\\effects\\common\\textures\\flares\\big_flare.tga", 0, -1, 1, 1);
	m_texture[1] = g_renderer->LoadTexture("game data\\common\\effects\\common\\textures\\flares\\sml_flare.tga", 0, -1, 1, 1);
	m_texture[2] = g_renderer->LoadTexture("game data\\common\\effects\\common\\textures\\flares\\sml_flare2.tga", 0, -1, 1, 1);
	m_texture[3] = g_renderer->LoadTexture("game data\\common\\effects\\common\\textures\\flares\\sml_flare3.tga", 0, -1, 1, 1);

	for (i = 0; i < 21; i++) {
		*(sVec2*) m_size[i] = sVec2(c_sunFlareSize[i], c_sunFlareSize[i]);
		m_color[i] = *(unsigned int*) &colors[i];

		desc.m_unk0x40 = 0.0f;
		desc.m_rect[0] = sVec2(0.0f, 0.0f);
		desc.m_rect[1] = sVec2(0.0f, 0.0f);
		desc.m_mat.m_color = *(unsigned int*) &sSunFlareInitColor(0, 0, 0, 0);
		desc.m_mode = 1;
		desc.m_unk0x44 = 4;
		desc.m_mat.m_texture = m_texture[c_sunFlareTexture[i]];
		desc.m_uv[0] = sVec2(0.0f, 0.0f);
		desc.m_uv[1] = sVec2(1.0f, 1.0f);
		m_sprite[i] = g_overlayManager.GetOverlay(&desc);
		m_sprite[i]->SetVisibility(0);
	}

	desc.m_rect[0] = sVec2(0.0f, 0.0f);
	desc.m_rect[1] = sVec2(1.0f, 1.0f);
	desc.m_mat.m_color = *(unsigned int*) &sSunFlareInitColor(0, 0, 0, 0);
	desc.m_unk0x40 = 0.0f;
	desc.m_mode = 0;
	desc.m_unk0x44 = 2;
	desc.m_mat.m_texture = -1;
	desc.m_uv[0] = sVec2(0.0f, 0.0f);
	desc.m_uv[1] = sVec2(1.0f, 1.0f);
	m_sprite[i] = g_overlayManager.GetOverlay(&desc);
	m_sprite[i]->SetVisibility(0);

	m_maxFade = 1.0f;
	m_fade = 0.0f;
	m_visible = 0;
	m_time = list->GetNumWorldCameras();
}

// FUNCTION: LEGORACERS2 0x46f090
// (the empty destructor of the static colour table)

// FUNCTION: LEGORACERS2 0x46f0a0
int cSunFlare::VTable0x18(float p_time)
{
	float step = (1.0f / (150.0f / g_unk0x579114)) * m_maxFade;

	if (m_visible == 0) {
		if (m_fade > 0.0f) {
			m_fade = m_fade - step;
		}
		if (m_fade < 0.0f) {
			m_fade = 0.0f;
			return 0;
		}
	}
	else {
		if (m_fade < m_maxFade) {
			m_fade = step + m_fade;
		}
		if (m_fade > m_maxFade) {
			m_fade = m_maxFade;
		}
	}
	return 0;
}

// A float's absolute value through an unsigned copy of its bits (menulist.h's FUN_inline_AbsBits shape;
// fabs compiles to the fabs instruction, the original masks the bits).
inline float FUN_inline_SunFlareAbs(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// The flare's 4-byte colour (sColorBGRA's layout): a grey of one byte (the constructor stores alpha first),
// modulated by another colour, or set to another colour scaled by a byte. The products are unsigned (shr).
struct sSunFlareColor {
	sSunFlareColor() {}
	sSunFlareColor(unsigned char p_v) { m_a = p_v; m_b = p_v; m_g = p_v; m_r = p_v; }

	void FUN_inline_Modulate(sSunFlareColor p_c)
	{
		m_r = (m_r * (unsigned int) p_c.m_r) >> 8;
		m_g = (m_g * (unsigned int) p_c.m_g) >> 8;
		m_b = (m_b * (unsigned int) p_c.m_b) >> 8;
		m_a = (m_a * (unsigned int) p_c.m_a) >> 8;
	}
	void FUN_inline_SetScaled(sSunFlareColor p_c, unsigned int p_s)
	{
		m_r = (p_c.m_r * p_s) >> 8;
		m_g = (p_c.m_g * p_s) >> 8;
		m_b = (p_c.m_b * p_s) >> 8;
		m_a = (p_c.m_a * p_s) >> 8;
	}

	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
};
// The ray test's result record: 0x4c bytes (the layout of collisiongrid.h's sContact; the frame size
// and the slot order of the original need the full record).
struct sSunFlareHit : public sUnk0x4f53e0 {
	char m_unk0x28[0x4c - 0x28];
};

inline void FUN_inline_SunFlareMul(Vector& p_a, const Vector& p_b)
{
	p_a.m_x *= p_b.m_x;
	p_a.m_y *= p_b.m_y;
	p_a.m_z *= p_b.m_z;
}
// FUNCTION: LEGORACERS2 0x46f130
void cSunFlare::Render()
{
	if (((cV4Renderer*) gpRenderer)->m_detail >= 5 && ((cV4Renderer*) gpRenderer)->m_detail2 >= 4 && m_time == 1) {
		float aspect = (float) gpCurrentCamera->m_viewport.m_height / (float) gpCurrentCamera->m_viewport.m_width;
		Vector dir;
		dir.m_x = 0.0f;
		dir.m_y = 0.0f;
		dir.m_z = 8192.0f;
		cOcclusionDeterminer* occlusion = g_unk0x67bafc;
		// x, y and a third float: the original's frame has it, and the original copies it onto itself after
		// the * 0.5f / * -0.5f below (not reproduced; the two instructions are the rest of the diff).
		float screen[3];
		int i;
		sSunFlareHit hit;
		sVec2 pos[21];

		for (i = 0; i < 22; i++) {
			m_sprite[i]->SetVisibility(0);
		}

		((cV4Renderer*) gpRenderer)->VTable0x34();
		((cV4Renderer*) gpRenderer)->VTable0x68();
		{
			// The matrix lives in its own block: the original's frame has it below every other local.
			Matrix matrix;
			matrix.FUN_004a4d30(&m_rot);
			dir.FUN_004a4e00(matrix);
		}
		m_visible = 0;

		if (((cV4Renderer*) gpRenderer)->VTable0x60(&dir, screen) > 0.0f) {
			// windows.h max(): the original evaluates each abs twice (compare, then the chosen side).
			float edge = 1.0f - max(FUN_inline_SunFlareAbs(screen[0]), FUN_inline_SunFlareAbs(screen[1])) * 0.5f;
			if (edge > 0.0f) {
				if (((cV4Renderer*) gpRenderer)->VTable0xac(screen[0], screen[1], &m_visible) == 0) {
					Vector* camPos = gpCurrentCamera->GetPos();
					m_visible = pCollisionSystem->VTable0x0c(camPos, &dir, &hit) != 1;
				}
				if (occlusion && occlusion->m_hidden == 1) {
					m_visible = 0;
				}

				if (m_fade > 0.0f) {
					edge = edge * m_fade;
					float v = max((1.0f - max(FUN_inline_SunFlareAbs(screen[0]), FUN_inline_SunFlareAbs(screen[1]))) * m_fade, 0.0f);

					sSunFlareColor scale;
					scale = sSunFlareColor((unsigned char) FUN_inline_FloatToInt(edge * 255.0f));
					sSunFlareColor scale2((unsigned char) FUN_inline_FloatToInt(v * 255.0f));

					FUN_inline_SunFlareMul(*(Vector*) screen, sVec3C(0.5f, -0.5f, 1.0f));
					sVec2 d((screen[0] * 0.0625f) + (screen[0] * 0.0625f), (screen[1] * 0.0625f) + (screen[1] * 0.0625f));
					screen[0] = screen[0] + 0.5f;
					screen[1] = screen[1] + 0.5f;
					pos[0] = sVec2(screen[0], screen[1]);
					for (i = 1; i < 21; i++) {
						pos[i] = pos[i - 1];
						pos[i] -= d;
					}

					for (i = 0; i < 21; i++) {
						sVec2 size((m_size[i][0] + m_size[i][0]) * aspect, m_size[i][1] + m_size[i][1]);
						sSunFlareColor c = scale;
						c.FUN_inline_Modulate(*(sSunFlareColor*) &m_color[i]);
						m_sprite[i]->SetPosition(&pos[i]);
						m_sprite[i]->SetSize(&size);
						m_sprite[i]->SetColour((const unsigned int*) &c);
						m_sprite[i]->SetVisibility(1);
						scale = scale2;
					}

					if (edge > 0.75f) {
						unsigned int a = FUN_inline_FloatToInt(((edge - 0.75f) * 4.0f) * 255.0f) & 0xff;
						sSunFlareColor c;
						c.FUN_inline_SetScaled(*(sSunFlareColor*) &m_color[0], a);
						m_sprite[21]->SetColour((const unsigned int*) &c);
						m_sprite[21]->SetVisibility(1);
					}
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x46f670
void cSunFlare::ShutDownObject()
{
	int i;

	for (i = 0; i < 22; i++) {
		m_sprite[i]->Free();
	}
	for (i = 3; i >= 0; i--) {
		g_renderer->UnloadTexture(m_texture[i], 1);
	}
	cObject::ShutDownObject();
}

// GLOBAL: LEGORACERS2 0x571c20
cRegisterSunFlare g_sunFlareFactory = cRegisterSunFlare("cSunFlare");

// FUNCTION: LEGORACERS2 0x46f6f0
cObject* cRegisterSunFlare::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cSunFlare(p_desc);
}
