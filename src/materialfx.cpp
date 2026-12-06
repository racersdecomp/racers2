// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x53257c
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "racestart.h"
#include "materialfx.h"

#include "factoryrefs.h"
#include "maths.h"
#include "mobilebody.h"
#include "model.h"
#include "modelinstance.h"
#include "random.h"
#include "gamemanager.h" // cGameManager (0x5543f8)

#include <math.h>
#include "bgra.h"

// Unit 0x45e010 - 0x45f750. 0x45e010 / 0x45e020 are the maths.h 2 pi initialiser; 0x45e030 / 0x45e040
// and 0x45e060 / 0x45e070 initialise RS_PowerBias and RS_PowerRate below.

// GLOBAL: LEGORACERS2 0x532590
const float c_unk0x532590 = 0.45f;
// GLOBAL: LEGORACERS2 0x532594
const float c_unk0x532594 = 0.004f;
// GLOBAL: LEGORACERS2 0x53259c
const float c_unk0x53259c = 0.0013f;
// 0x5325a4 (65536.0) is shared with other units: it is not annotated.
// GLOBAL: LEGORACERS2 0x5325a8
const float c_unk0x5325a8 = -3.0f;

// The unused globals the two dynamic initialisers fill.

// Statics whose constructor and destructor are empty (they only register an atexit call).
struct sFxMatrix : public Matrix {
	sFxMatrix() {}
	~sFxMatrix() {}
};

struct sFxVec3 : public Vector {
	sFxVec3()
	{
		m_x = 0.0f;
		m_y = 0.0f;
		m_z = 0.0f;
	}
	~sFxVec3() {}
};

struct sFxVec3Raw : public Vector {
	~sFxVec3Raw() {}
};

struct sMatFxColour : public sMaterialColourValue {
	~sMatFxColour() {}
	sMatFxColour& operator=(const sMaterialColourValue& p_value)
	{
		*(sMaterialColourValue*) this = p_value;
		return *this;
	}
};

struct sFxColourC : public sMaterialColourValue {
	sFxColourC(float p_r, float p_g, float p_b, float p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
};

// A fade table entry: the model instance and the opacity SHIELD / MSHIELD give its material.
// SIZE 0x08
struct sFxFade {
	sFxFade() : m_key(0), m_value(0.0f) {}

	cRenderObject* m_key; // 0x00
	float m_value;   // 0x04

	float FUN_inline_Value() const { return m_value; }
};

// A scrolling texture: the model instance, the body whose speed drives it, the position and the texture.
// SIZE 0x10
struct sFxTrack {
	sFxTrack() : m_key(0), m_body(0), m_param(-1) {}

	cRenderObject* m_key;     // 0x00
	cMobilePhysics* m_body; // 0x04
	int m_acc;           // 0x08 position, 16.16
	int m_param;         // 0x0c texture id
};

// GLOBAL: LEGORACERS2 0x570490
sFxFade g_unk0x570490[0xbe];

// GLOBAL: LEGORACERS2 0x570b18
sFxTrack g_unk0x570b18[0x10];

// GLOBAL: LEGORACERS2 0x570c18
float g_unk0x570c18;

// GLOBAL: LEGORACERS2 0x570c1c
float g_unk0x570c1c;

// GLOBAL: LEGORACERS2 0x570c20
int g_unk0x570c20;

// GLOBAL: LEGORACERS2 0x570c24
unsigned int g_unk0x570c24;

// GLOBAL: LEGORACERS2 0x570c28
float g_unk0x570c28;

// GLOBAL: LEGORACERS2 0x570c2c
int g_unk0x570c2c;

// GLOBAL: LEGORACERS2 0x570c30
int g_unk0x570c30;

// GLOBAL: LEGORACERS2 0x570c34
float g_unk0x570c34;

// GLOBAL: LEGORACERS2 0x570c38
float g_unk0x570c38;

// GLOBAL: LEGORACERS2 0x570c3c
float g_unk0x570c3c;

// GLOBAL: LEGORACERS2 0x570c40
float g_unk0x570c40;

// GLOBAL: LEGORACERS2 0x570c44
float g_unk0x570c44;

// GLOBAL: LEGORACERS2 0x54363c
float g_unk0x54363c = 0.25f;

// GLOBAL: LEGORACERS2 0x543640
float g_unk0x543640 = 1.0f;

// CRYSTL / CRYSTL1: the material pulses between dark and bright while its texture rotates.
// FUNCTION: LEGORACERS2 0x45e090
int CrystalMaterialAnimator(sUnk0x4c06d0* p_material, int p_mode)
{
	static sFxMatrix s_matrix;
	static sFxVec3 s_offset;
	static sFxVec3 s_angles;

	if (p_mode == 0) {
		g_renderer->VTable0x168(1, &s_matrix, &s_offset);
		g_renderer->VTable0x168(9, &s_matrix, &s_offset);
		return 1;
	}
	if (p_mode == 1) {
		s_angles.m_x += c_unk0x53259c;
		s_angles.m_y = s_angles.m_y + 0.0025f;
		s_angles.m_z += c_unk0x532594;
		s_matrix.RotAnglesToMatrix(s_angles);
		g_unk0x570c18 = (c_pi + c_pi) / (int) (g_unk0x579140 * 8) + g_unk0x570c18;
		float wave = (float) sin(g_unk0x570c18);
		float dark = wave * 0.15f + c_unk0x532590;
		sMaterialColourValue diffuse;
		diffuse.m_r = dark;
		diffuse.m_g = dark;
		diffuse.m_b = dark;
		diffuse.m_a = dark;
		p_material->m_diffuse = diffuse;
		float bright = (0.5f * wave) + 0.5f;
		sMaterialColourValue ambient;
		ambient.m_r = bright;
		ambient.m_g = bright;
		ambient.m_b = bright;
		ambient.m_a = bright;
		p_material->m_ambient = ambient;
	}
	return 1;
}

// CRYSTL1 is the same callback.
// FUNCTION: LEGORACERS2 0x45e2b0
int FUN_0045e2b0(sUnk0x4c06d0* p_material, int p_mode)
{
	return CrystalMaterialAnimator(p_material, p_mode);
}

// CRYSTL2: a slower, brighter variant.
// FUNCTION: LEGORACERS2 0x45e2d0
int CrystalMaterialAnimator2(sUnk0x4c06d0* p_material, int p_mode)
{
	static sFxMatrix s_matrix;
	static sFxVec3 s_offset;
	static sFxVec3 s_angles;

	if (p_mode == 0) {
		g_renderer->VTable0x168(1, &s_matrix, &s_offset);
		g_renderer->VTable0x168(9, &s_matrix, &s_offset);
		return 1;
	}
	if (p_mode == 1) {
		s_angles.m_x += c_unk0x53259c;
		s_angles.m_y = s_angles.m_y + 0.0025f;
		s_angles.m_z += c_unk0x532594;
		s_matrix.RotAnglesToMatrix(s_angles);
		g_unk0x570c1c = (c_pi + c_pi) / (int) (g_unk0x579140 << 4) + g_unk0x570c1c;
		float wave = (float) sin(g_unk0x570c1c);
		float dark = wave * 0.15f + c_unk0x532590;
		sMaterialColourValue diffuse;
		diffuse.m_r = dark;
		diffuse.m_g = dark;
		diffuse.m_b = dark;
		diffuse.m_a = dark;
		p_material->m_diffuse = diffuse;
		float bright = (0.3f * wave) + 0.7f;
		sMaterialColourValue ambient;
		ambient.m_r = bright;
		ambient.m_g = bright;
		ambient.m_b = bright;
		ambient.m_a = bright;
		p_material->m_ambient = ambient;
	}
	return 1;
}

// 0x45e4f0 / 0x45e500 and 0x45ec10 / 0x45ec20 are the constructors of the two tables above.

// SHIELD: rotating texture, emissive colour cycling through the hues, opacity from the fade table.
// A colour as four bytes (red, green, blue, alpha).
struct sFxRgba {
	unsigned char m_r;
	unsigned char m_g;
	unsigned char m_b;
	unsigned char m_a;
};

static inline void FxSetRgba(sFxRgba* p_out, const cBGRA& p_c)
{
	p_out->m_r = p_c.m_red;
	p_out->m_g = p_c.m_green;
	p_out->m_b = p_c.m_blue;
	p_out->m_a = p_c.m_alpha;
}

static inline float FxFadeValue(const sFxFade* p_e)
{
	return p_e->m_value;
}

// FUNCTION: LEGORACERS2 0x45e520
int ShieldMaterialAnimator(sUnk0x4c06d0* p_material, int p_mode)
{
	static sFxMatrix s_matrix;
	static sFxVec3 s_offset;
	static sFxVec3 s_angles;
	static int s_hueStep = 0x1680000 / (int) (g_unk0x579140 * 5);

	if (p_mode == 0) {
		cRenderer* renderer = g_renderer;
		cRenderObject* instance = renderer->m_unk0x4cc;
		renderer->VTable0x168(1, &s_matrix, &s_offset);
		int i;
		sFxFade* fade = g_unk0x570490;
		for (i = 0; i < g_unk0x570c20; i++, fade++) {
			if (fade->m_key == instance) {
				p_material->m_unk0x44 = FxFadeValue(fade);
				return 1;
			}
		}
	}
	else if (p_mode == 1) {
		s_angles.m_x = s_angles.m_x + 0.03f;
		s_angles.m_y = s_angles.m_y + 0.05f;
		s_angles.m_z = s_angles.m_z + 0.02f;
		s_matrix.RotAnglesToMatrix(s_angles);
		g_unk0x570c24 = g_unk0x570c24 + s_hueStep;
		sFxRgba colour;
		FxSetRgba(&colour, g_renderer->FUN_004be460((int) (g_unk0x570c24 >> 16) % 360, 0x3ff, 0x3ff));
		sMaterialColourValue* em = &p_material->m_emissive;
		em->m_r = (float) colour.m_r * 0.003921569f;
		em->m_g = (float) colour.m_g * 0.003921569f;
		em->m_b = (float) colour.m_b * 0.003921569f;
		em->m_a = (float) colour.m_a * 0.003921569f;
	}
	return 1;
}

// MSHIELD: the same fade table, no colour cycling.
// FUNCTION: LEGORACERS2 0x45e7a0
int MechShieldMaterialAnimator(sUnk0x4c06d0* p_material, int p_mode)
{
	static sFxMatrix RotationMatrix;
	static sFxVec3 Translation;
	static sFxVec3 Rotation;

	if (p_mode == 0) {
		cRenderer* renderer = g_renderer;
		cRenderObject* instance = renderer->m_unk0x4cc;
		renderer->VTable0x168(1, &RotationMatrix, &Translation);
		sFxFade* fade = g_unk0x570490;
		for (int i = 0; i < g_unk0x570c20; i++, fade++) {
			if (fade->m_key == instance) {
				p_material->m_unk0x44 = fade->FUN_inline_Value();
				return 1;
			}
		}
	}
	else if (p_mode == 1) {
		Rotation.m_x = Rotation.m_x + 0.03f;
		Rotation.m_y = Rotation.m_y + 0.05f;
		Rotation.m_z = Rotation.m_z + 0.02f;
		RotationMatrix.RotAnglesToMatrix(Rotation);
	}
	return 1;
}

// Adds a model to the fade table (value = the opacity as raw float bits).
// FUNCTION: LEGORACERS2 0x45e930
void cGameManager::AddToShieldAnimator(cRenderObject* p_model, int p_value)
{
	int count = g_unk0x570c20;
	if (count != 0xbe) {
		sFxFade* fade = &g_unk0x570490[count];
		g_unk0x570c20++;
		fade->m_key = p_model;
		*(int*) &fade->m_value = p_value;
	}
}

// Removes every entry of a model (the last entry moves into the hole).
// FUNCTION: LEGORACERS2 0x45e960
void cGameManager::RemoveFromShieldAnimator(cRenderObject* p_model)
{
	int i;
	for (i = 0; i < g_unk0x570c20; i++) {
		if (g_unk0x570490[i].m_key == p_model) {
			g_unk0x570c20--;
			g_unk0x570490[i] = g_unk0x570490[g_unk0x570c20];
			i--;
		}
	}
}

// Sets the opacity of a model's entries.
// FUNCTION: LEGORACERS2 0x45e9b0
void cGameManager::SetShieldAnimator(cRenderObject* p_model, float p_value)
{
	int i;
	for (i = 0; i < g_unk0x570c20; i++) {
		if (g_unk0x570490[i].m_key == p_model) {
			g_unk0x570490[i].m_value = p_value;
		}
	}
}

// SHAFTS: a flickering emissive colour (a new random amplitude each cycle).
// FUNCTION: LEGORACERS2 0x45e9e0
int ShaftsMaterialAnimator(sUnk0x4c06d0* p_material, int p_mode)
{
	static float s_step = (c_pi * 0.5f) / ((float) (int) g_unk0x579140 + (float) (int) g_unk0x579140);
	static sMatFxColour s_colour;

	if (p_mode == 0) {
		p_material->m_diffuse = sFxColourC(0.0f, 0.0f, 0.0f, 0.0f);
		p_material->m_ambient = sFxColourC(0.0f, 0.0f, 0.0f, 0.0f);
		p_material->m_emissive = s_colour;
		return 1;
	}
	if (p_mode == 1) {
		float phase = g_unk0x570c28;
		g_unk0x570c28 = phase + s_step;
		if (g_unk0x570c28 > c_pi + c_pi) {
			g_unk0x570c28 = g_unk0x570c28 - (c_pi + c_pi);
			cRandom* rnd = GetRandomWrapper();
			if (rnd->m_float1.FUN_inline_Next01() > 0.8f) {
				g_unk0x54363c = 0.4f;
			}
			else {
				rnd = GetRandomWrapper();
				g_unk0x54363c = rnd->m_float1.FUN_inline_Next01() * 0.25f;
			}
		}
		float level = (float) sin(g_unk0x570c28) * g_unk0x54363c + 0.5f;
		s_colour = sFxColourC(level, level, 0.0f, 0.0f);
	}
	return 1;
}

// TRACKS: scrolls a texture along a body's velocity (the table filled by 0x45edf0).
// FUNCTION: LEGORACERS2 0x45ec40
int TankTrackMaterialAnimator(sUnk0x4c06d0* p_material, int p_mode)
{
	if (p_mode == 0) {
		cRenderObject* instance = g_renderer->m_unk0x4cc;
		if (g_unk0x570c30 == 1) {
			int i;
			for (i = 0; i < g_unk0x570c2c; i++) {
				cMobilePhysics* body = g_unk0x570b18[i].m_body;
				Vector v = body->m_unk0xc0;
				float len2 = v.FUN_inline_LengthSq();
				float speed;
				if (len2 > 0.001f) {
					Matrix* matrix = body->GetMatrix();
					Vector axis;
					axis.FUN_inline_Set(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
					float len = (float) sqrt(len2);
					// match-only: FP-A1 (inv defined in its first use: fld st(0); fmul [v.x]); through a pointer so the
					// component writes do not renumber v for the dot product below (FX-N1)
					float inv;
					Vector* pv = &v;
					pv->m_x *= (inv = 1.0f / len);
					pv->m_y *= inv;
					pv->m_z *= inv;
					speed = (v.m_x * axis.m_x + (axis.m_y * v.m_y + axis.m_z * v.m_z)) * len * 0.02f;
					if (speed > 0.6f) {
						speed = 0.6f;
					}
					else if (speed < -0.6f) {
						speed = -0.6f;
					}
				}
				else {
					speed = 0.0f;
				}
				g_unk0x570b18[i].m_acc += FUN_inline_FloatToInt(speed * 65536.0f);
			}
			g_unk0x570c30 = 0;
		}
		int i;
		sFxTrack* track = g_unk0x570b18;
		for (i = 0; i < g_unk0x570c2c; i++, track++) {
			if (track->m_key == instance) {
				int param = track->m_param;
				sModelTextureEntry* entry = g_renderer->GetTextureBind(param, 1);
				if (entry != 0) {
					entry->m_object->VTable0x14(track->m_acc);
					return 1;
				}
				return 1;
			}
		}
	}
	else if (p_mode == 1) {
		g_unk0x570c30 = 1;
	}
	return 1;
}

// Adds a scrolling texture: model instance, body, texture id.
// FUNCTION: LEGORACERS2 0x45edf0
void cGameManager::AddToTankTrackAnimator(int p_model, cMobilePhysics* p_body, int p_param)
{
	int count = g_unk0x570c2c;
	if (count != 0x10) {
		sFxTrack* entry = &g_unk0x570b18[count];
		g_unk0x570c2c = count + 1;
		entry->m_key = (cRenderObject*) p_model;
		entry->m_body = p_body;
		entry->m_param = p_param;
		entry->m_acc = 0;
	}
}

// Removes the scrolling textures of a model instance.
// FUNCTION: LEGORACERS2 0x45ee30
void cGameManager::RemoveFromTankTrackAnimator(int p_model)
{
	int i;
	for (i = 0; i < g_unk0x570c2c; i++) {
		if (g_unk0x570b18[i].m_key == (cRenderObject*) p_model) {
			g_unk0x570c2c--;
			g_unk0x570b18[i] = g_unk0x570b18[g_unk0x570c2c];
			i--;
		}
	}
}

// PORTAL helpers: a vector built from three floats (copied out of a temporary) and a colour set from
// a temporary.
struct sFxVec3C : public Vector {
	sFxVec3C(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

inline void FUN_inline_FxSetColour(sMaterialColourValue* p_dst, float p_r, float p_g, float p_b, float p_a)
{
	*p_dst = sFxColourC(p_r, p_g, p_b, p_a);
}

// PORTAL: on use, re-maps the texture coordinates of every mesh that uses a material called
// "PORTAL" in the instance being drawn (fitted to the mesh's extent, rotated and zoomed over
// time); mode 1 animates the angles; mode 2 sets the material defaults.
// FUNCTION: LEGORACERS2 0x45ee90
int PortalMaterialAnimator(sUnk0x4c06d0* p_material, int p_mode)
{
	static sFxMatrix s_matrix0;
	static sFxMatrix s_matrix1;
	static sFxVec3 s_offset;
	static sFxVec3 s_angles;
	static sFxVec3Raw s_axis0;
	static sFxVec3Raw s_axis1;
	float uv[2];

	if (p_mode == 0) {
		cModel* model = g_renderer->m_unk0x4cc->m_unk0x08;
		int groups = model->m_numGroups;
		char name[] = "PORTAL";
		for (int i = 0; i < groups; i++) {
			cRenderGroup* mesh = model->m_groups[i].m_meshes;
			int count = model->m_groups[i].m_numMeshes;
			for (int j = 0; j < count; j++) {
						sUnk0x4c06d0* material = g_renderer->GetMaterial(mesh->m_unk0x04);
						if (material != 0 && strcmp(&material->m_unk0x4c, name) == 0) {
							cVertexBufferView* vb = mesh->m_unk0x0c;
							mesh->m_flags.m_word |= 0x20;
							if (vb->VTable0x04(0, 0, 0, 0) == 1) {
								vb->VTable0x4c(0);
								Vector min = sFxVec3C(2147483648.0f, 2147483648.0f, 2147483648.0f);
								Vector max = sFxVec3C(-2147483648.0f, -2147483648.0f, -2147483648.0f);
								int n = vb->VTable0x30();
								int k;
								for (k = 0; k < n; k++) {
										Vector* p = vb->VTable0x58();
										if (min.m_x > p->m_x) {
											min.m_x = p->m_x;
										}
										if (min.m_y > p->m_y) {
											min.m_y = p->m_y;
										}
										if (min.m_z > p->m_z) {
											min.m_z = p->m_z;
										}
										p = vb->VTable0x58();
										if (max.m_x < p->m_x) {
											max.m_x = p->m_x;
										}
										if (max.m_y < p->m_y) {
											max.m_y = p->m_y;
										}
										if (max.m_z < p->m_z) {
											max.m_z = p->m_z;
										}
										vb->VTable0x50();
								}
								max -= min;
								max.m_x = 1.0f / max.m_x;
								max.m_y = 1.0f / max.m_y;
								vb->VTable0x4c(0);
								n = vb->VTable0x30();
								for (k = 0; k < n; k++) {
										float t[2];
										t[0] = (((vb->VTable0x58()->m_x - min.m_x) * max.m_x - 0.5f) + g_unk0x570c40) * g_unk0x543640;
										t[1] = (((vb->VTable0x58()->m_y - min.m_y) * max.m_y - 0.5f) + g_unk0x570c44) * g_unk0x543640;
										uv[0] = s_axis0.m_x * t[0] + t[1] * s_axis0.m_y + 0.5f;
										uv[1] = s_axis1.m_x * t[0] + t[1] * s_axis1.m_y + 0.5f;
										vb->VTable0x90(0, uv);
										vb->VTable0x50();
								}
								vb->VTable0x08(1);
							}
						}
				mesh++;
			}
		}
		g_renderer->VTable0x168(1, &s_matrix0, &s_offset);
		g_renderer->VTable0x168(9, &s_matrix0, &s_offset);
		return 1;
	}
	if (p_mode == 1) {
		s_angles.m_z += c_unk0x532594;
		s_matrix0.RotAnglesToMatrix(s_angles);
		float spin = s_angles.m_z;
		s_matrix1.RotAnglesToMatrix(sFxVec3C(0.0f, 0.0f, spin * c_unk0x5325a8));
		s_axis0.FUN_inline_Set(s_matrix1.m_m[0][0], s_matrix1.m_m[1][0], s_matrix1.m_m[2][0]);
		s_axis1.FUN_inline_Set(s_matrix1.m_m[0][1], s_matrix1.m_m[1][1], s_matrix1.m_m[2][1]);
		float twoPi = c_pi + c_pi;
		g_unk0x570c34 = ((((twoPi / (float) (int) (g_unk0x579140 * 8))) + g_unk0x570c34));     // match-only DOUBLE-PAREN: likely FLOAT(FLOAT(a / n) + g) with FLOAT(x) ((float) (x))
		g_unk0x570c38 = twoPi / (float) (int) (g_unk0x579140 * 10) + g_unk0x570c38;
		g_unk0x570c3c = twoPi / (float) (int) (g_unk0x579140 * 14) + g_unk0x570c3c;
		g_unk0x543640 = (((0.5f * (float) sin(g_unk0x570c34 * 0.5f)) + 0.5f) * 0.8f) + 0.1f;
		g_unk0x570c40 = (0.5f * (float) sin(g_unk0x570c38)) * (1.0f - g_unk0x543640);
		g_unk0x570c44 = (0.5f * (float) sin(g_unk0x570c3c)) * (1.0f - g_unk0x543640);
		p_material->m_unk0x44 = (float) sin(g_unk0x570c34) * 0.2f + 0.4f;
		return 1;
	}
	if (p_mode == 2) {
		FUN_inline_FxSetColour(&p_material->m_diffuse, 0.0f, 0.0f, 0.0f, 0.0f);
		FUN_inline_FxSetColour(&p_material->m_ambient, 0.0f, 0.0f, 0.0f, 0.0f);
		FUN_inline_FxSetColour(&p_material->m_specular, 0.0f, 0.0f, 0.0f, 0.0f);
		FUN_inline_FxSetColour(&p_material->m_emissive, 0.7f, 0.7f, 0.7f, 0.7f);
		p_material->m_unk0x44 = 0.4f;
		p_material->m_unk0x48 = 1;
	}
	return 1;
}

// Registers the callbacks.
// FUNCTION: LEGORACERS2 0x45f610
void cGameManager::RegisterMaterialAnimators()
{
	g_renderer->RegisterMaterialAnimator("CRYSTL", (tMaterialCallback) CrystalMaterialAnimator);
	g_renderer->RegisterMaterialAnimator("CRYSTL1", (tMaterialCallback) FUN_0045e2b0);
	g_renderer->RegisterMaterialAnimator("CRYSTL2", (tMaterialCallback) CrystalMaterialAnimator2);
	g_renderer->RegisterMaterialAnimator("SHIELD", (tMaterialCallback) ShieldMaterialAnimator);
	g_renderer->RegisterMaterialAnimator("MSHIELD", (tMaterialCallback) MechShieldMaterialAnimator);
	g_renderer->RegisterMaterialAnimator("SHAFTS", (tMaterialCallback) ShaftsMaterialAnimator);
	g_renderer->RegisterMaterialAnimator("TRACKS", (tMaterialCallback) TankTrackMaterialAnimator);
	g_renderer->RegisterMaterialAnimator("PORTAL", (tMaterialCallback) PortalMaterialAnimator);
}

// Unregisters them.
// FUNCTION: LEGORACERS2 0x45f6c0
void cGameManager::UnregisterMaterialAnimators()
{
	g_renderer->FUN_004c1150((tMaterialCallback) PortalMaterialAnimator);
	g_renderer->FUN_004c1150((tMaterialCallback) TankTrackMaterialAnimator);
	g_renderer->FUN_004c1150((tMaterialCallback) ShaftsMaterialAnimator);
	g_renderer->FUN_004c1150((tMaterialCallback) MechShieldMaterialAnimator);
	g_renderer->FUN_004c1150((tMaterialCallback) ShieldMaterialAnimator);
	g_renderer->FUN_004c1150((tMaterialCallback) CrystalMaterialAnimator2);
	g_renderer->FUN_004c1150((tMaterialCallback) FUN_0045e2b0);
	g_renderer->FUN_004c1150((tMaterialCallback) CrystalMaterialAnimator);
}
