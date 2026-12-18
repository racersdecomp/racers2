#include "speedconv.h"
#include "startlights.h"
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
// Local-static wrapper types (son329, device audit B12; each measured alone against the base build).
// sFxMatrix KEPT: `static Matrix m;` drops CrystalMaterialAnimator / 2 to 93.46, Shield 88.34, MechShield 91.03,
// Portal 94.35 (the original registers an atexit stub per Matrix static; Matrix itself has no constructor). Real type unidentified (UNVERIFIED).
// sFxVec3 KEPT: `static Vector v;` drops Crystal / Crystal2 95.41, Shield 96.50, MechShield 93.75, Portal 97.16;
// `static Vector v(0,0,0)` keeps every row at 100 but moves the .bss of ShieldMaterialAnimator (datacheck: orig +0x18, ours +0x68).
// Removed with no effect (rows and datacheck unchanged): sFxVec3Raw, sMatFxColour.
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
sFxFade ShieldLinks[0xbe];

// GLOBAL: LEGORACERS2 0x570b18
sFxTrack TankTrackLinks[0x10];

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x570c18
float g_crystalPhase;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x570c1c
float g_crystalPhase2;

// GLOBAL: LEGORACERS2 0x570c20
int NumShieldLinks;

// GLOBAL: LEGORACERS2 0x570c24
unsigned int g_shieldHue;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x570c28
float g_shaftsPhase;

// GLOBAL: LEGORACERS2 0x570c2c
int NumTankTrackLinks;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x570c30
int g_tankTrackPass;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x570c34
float g_portalScalePhase;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x570c38
float g_portalScrollPhaseX;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x570c3c
float g_portalScrollPhaseY;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x570c40
float g_portalOffsetU;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x570c44
float g_portalOffsetV;

// GLOBAL: LEGORACERS2 0x54363c
float g_shaftsScale = 0.25f; // flicker amplitude, new each cycle. UNSURE-NAME

// GLOBAL: LEGORACERS2 0x543640
float g_portalScale = 1.0f; // portal texture coordinate scale. UNSURE-NAME

// CRYSTL / CRYSTL1: the material pulses between dark and bright while its texture rotates.
// FUNCTION: LEGORACERS2 0x45e090
int CrystalMaterialAnimator(cMaterial* p_material, int p_mode)
{
	static sFxMatrix RotationMatrix;
	static sFxVec3 Translation;
	static sFxVec3 Rotation;

	if (p_mode == tMaterialCallbackDraw) {
		gpRenderer->SetMapTypeTransform(1, &RotationMatrix, &Translation);
		gpRenderer->SetMapTypeTransform(9, &RotationMatrix, &Translation);
		return 1;
	}
	if (p_mode == tMaterialCallbackUpdate) {
		Rotation.m_x += c_unk0x53259c;
		Rotation.m_y = Rotation.m_y + 0.0025f;
		Rotation.m_z += c_unk0x532594;
		RotationMatrix.RotAnglesToMatrix(Rotation);
		g_crystalPhase = (g_pi + g_pi) / (int) (cAtomPhysics::PhysicsFPS * 8) + g_crystalPhase;
		float wave = sinf(g_crystalPhase);
		float dark = wave * 0.15f + c_unk0x532590;
		sMaterialColourValue diffuse;
		diffuse.m_R = dark;
		diffuse.m_G = dark;
		diffuse.m_B = dark;
		diffuse.m_A = dark;
		p_material->m_Diffuse = diffuse;
		float bright = (0.5f * wave) + 0.5f;
		sMaterialColourValue ambient;
		ambient.m_R = bright;
		ambient.m_G = bright;
		ambient.m_B = bright;
		ambient.m_A = bright;
		p_material->m_Ambient = ambient;
	}
	return 1;
}

// CRYSTL1 is the same callback.
// FUNCTION: LEGORACERS2 0x45e2b0
int FUN_0045e2b0(cMaterial* p_material, int p_mode)
{
	return CrystalMaterialAnimator(p_material, p_mode);
}

// CRYSTL2: a slower, brighter variant.
// FUNCTION: LEGORACERS2 0x45e2d0
int CrystalMaterialAnimator2(cMaterial* p_material, int p_mode)
{
	static sFxMatrix RotationMatrix;
	static sFxVec3 Translation;
	static sFxVec3 Rotation;

	if (p_mode == tMaterialCallbackDraw) {
		gpRenderer->SetMapTypeTransform(1, &RotationMatrix, &Translation);
		gpRenderer->SetMapTypeTransform(9, &RotationMatrix, &Translation);
		return 1;
	}
	if (p_mode == tMaterialCallbackUpdate) {
		Rotation.m_x += c_unk0x53259c;
		Rotation.m_y = Rotation.m_y + 0.0025f;
		Rotation.m_z += c_unk0x532594;
		RotationMatrix.RotAnglesToMatrix(Rotation);
		g_crystalPhase2 = (g_pi + g_pi) / (int) (cAtomPhysics::PhysicsFPS << 4) + g_crystalPhase2;
		float wave = sinf(g_crystalPhase2);
		float dark = wave * 0.15f + c_unk0x532590;
		sMaterialColourValue diffuse;
		diffuse.m_R = dark;
		diffuse.m_G = dark;
		diffuse.m_B = dark;
		diffuse.m_A = dark;
		p_material->m_Diffuse = diffuse;
		float bright = (0.3f * wave) + 0.7f;
		sMaterialColourValue ambient;
		ambient.m_R = bright;
		ambient.m_G = bright;
		ambient.m_B = bright;
		ambient.m_A = bright;
		p_material->m_Ambient = ambient;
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
	p_out->m_r = p_c.Red;
	p_out->m_g = p_c.Green;
	p_out->m_b = p_c.Blue;
	p_out->m_a = p_c.Alpha;
}

static inline float FxFadeValue(const sFxFade* p_e)
{
	return p_e->m_value;
}

// FUNCTION: LEGORACERS2 0x45e520
int ShieldMaterialAnimator(cMaterial* p_material, int p_mode)
{
	static sFxMatrix RotationMatrix;
	static sFxVec3 Translation;
	static sFxVec3 Rotation;
	static int ShieldColourDelta = 0x1680000 / (int) (cAtomPhysics::PhysicsFPS * 5);

	if (p_mode == tMaterialCallbackDraw) {
		cRenderer* renderer = gpRenderer;
		cRenderObject* instance = renderer->pLastRenderObject;
		renderer->SetMapTypeTransform(1, &RotationMatrix, &Translation);
		int i;
		sFxFade* fade = ShieldLinks;
		for (i = 0; i < NumShieldLinks; i++, fade++) {
			if (fade->m_key == instance) {
				p_material->m_Transparency = FxFadeValue(fade);
				return 1;
			}
		}
	}
	else if (p_mode == tMaterialCallbackUpdate) {
		Rotation.m_x = Rotation.m_x + 0.03f;
		Rotation.m_y = Rotation.m_y + 0.05f;
		Rotation.m_z = Rotation.m_z + 0.02f;
		RotationMatrix.RotAnglesToMatrix(Rotation);
		g_shieldHue = g_shieldHue + ShieldColourDelta;
		sFxRgba colour;
		FxSetRgba(&colour, gpRenderer->ConvertHSVToBGR((int) (g_shieldHue >> 16) % 360, 0x3ff, 0x3ff));
		sMaterialColourValue* em = &p_material->m_Emissive;
		em->m_R = (float) colour.m_r * 0.003921569f;
		em->m_G = (float) colour.m_g * 0.003921569f;
		em->m_B = (float) colour.m_b * 0.003921569f;
		em->m_A = (float) colour.m_a * 0.003921569f;
	}
	return 1;
}

// MSHIELD: the same fade table, no colour cycling.
// FUNCTION: LEGORACERS2 0x45e7a0
int MechShieldMaterialAnimator(cMaterial* p_material, int p_mode)
{
	static sFxMatrix RotationMatrix;
	static sFxVec3 Translation;
	static sFxVec3 Rotation;

	if (p_mode == tMaterialCallbackDraw) {
		cRenderer* renderer = gpRenderer;
		cRenderObject* instance = renderer->pLastRenderObject;
		renderer->SetMapTypeTransform(1, &RotationMatrix, &Translation);
		sFxFade* fade = ShieldLinks;
		for (int i = 0; i < NumShieldLinks; i++, fade++) {
			if (fade->m_key == instance) {
				p_material->m_Transparency = fade->FUN_inline_Value();
				return 1;
			}
		}
	}
	else if (p_mode == tMaterialCallbackUpdate) {
		Rotation.m_x = Rotation.m_x + 0.03f;
		Rotation.m_y = Rotation.m_y + 0.05f;
		Rotation.m_z = Rotation.m_z + 0.02f;
		RotationMatrix.RotAnglesToMatrix(Rotation);
	}
	return 1;
}

// Adds a model to the fade table (value = the opacity as raw float bits).
// FUNCTION: LEGORACERS2 0x45e930
void cGameManager::AddToShieldAnimator(cRenderObject* p_model, float p_value)
{
	int count = NumShieldLinks;
	if (count != 0xbe) {
		sFxFade* fade = &ShieldLinks[count];
		NumShieldLinks++;
		fade->m_key = p_model;
		fade->m_value = p_value;
	}
}

// Removes every entry of a model (the last entry moves into the hole).
// FUNCTION: LEGORACERS2 0x45e960
void cGameManager::RemoveFromShieldAnimator(cRenderObject* p_model)
{
	int i;
	for (i = 0; i < NumShieldLinks; i++) {
		if (ShieldLinks[i].m_key == p_model) {
			NumShieldLinks--;
			ShieldLinks[i] = ShieldLinks[NumShieldLinks];
			i--;
		}
	}
}

// Sets the opacity of a model's entries.
// FUNCTION: LEGORACERS2 0x45e9b0
void cGameManager::SetShieldAnimator(cRenderObject* p_model, float p_value)
{
	int i;
	for (i = 0; i < NumShieldLinks; i++) {
		if (ShieldLinks[i].m_key == p_model) {
			ShieldLinks[i].m_value = p_value;
		}
	}
}

// SHAFTS: a flickering emissive colour (a new random amplitude each cycle).
// FUNCTION: LEGORACERS2 0x45e9e0
int ShaftsMaterialAnimator(cMaterial* p_material, int p_mode)
{
	static float AngleDelta = (g_pi * 0.5f) / ((float) (int) cAtomPhysics::PhysicsFPS + (float) (int) cAtomPhysics::PhysicsFPS);
	static sMaterialColourValue Emissive;

	if (p_mode == tMaterialCallbackDraw) {
		p_material->m_Diffuse = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		p_material->m_Ambient = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		p_material->m_Emissive = Emissive;
		return 1;
	}
	if (p_mode == tMaterialCallbackUpdate) {
		float phase = g_shaftsPhase;
		g_shaftsPhase = phase + AngleDelta;
		if (g_shaftsPhase > g_pi + g_pi) {
			g_shaftsPhase = g_shaftsPhase - (g_pi + g_pi);
			cRandom* rnd = cRandom::GetRandomWrapper();
			if (rnd->m_Float1.FUN_inline_Next01() > 0.8f) {
				g_shaftsScale = 0.4f;
			}
			else {
				rnd = cRandom::GetRandomWrapper();
				g_shaftsScale = rnd->m_Float1.FUN_inline_Next01() * 0.25f;
			}
		}
		float level = sinf(g_shaftsPhase) * g_shaftsScale + 0.5f;
		Emissive = sMaterialColourValue(level, level, 0.0f, 0.0f);
	}
	return 1;
}

// Dot product of a direction with a frame axis. As a helper, the pieces of p_a and p_b are first
// referenced inside the expansion (after the caller's own symbols), in the order written here: that
// numbering decides the x87 operand order at both the dot and the caller's scale (X17/X16, x87t2).
static inline float TrackDot(const Vector& p_a, const Vector& p_b)
{
	return p_a.m_x * p_b.m_x + (p_b.m_y * p_a.m_y + p_b.m_z * p_a.m_z);
}

// TRACKS: scrolls a texture along a body's velocity (the table filled by 0x45edf0).
// FUNCTION: LEGORACERS2 0x45ec40
int TankTrackMaterialAnimator(cMaterial* p_material, int p_mode)
{
	if (p_mode == tMaterialCallbackDraw) {
		cRenderObject* instance = gpRenderer->pLastRenderObject;
		if (g_tankTrackPass == 1) {
			int i;
			for (i = 0; i < NumTankTrackLinks; i++) {
				cMobilePhysics* body = TankTrackLinks[i].m_body;
				Vector v = body->GetVel();
				float len2 = v.GetLengthSquared();
				float speed;
				if (len2 > 0.001f) {
					Matrix* matrix = body->GetMatrix();
					Vector axis;
					axis.Set(matrix->m[0][2], matrix->m[1][2], matrix->m[2][2]);
					float len = sqrtf(len2);
					v *= 1.0f / len;
					speed = TrackDot(v, axis) * len * 0.02f;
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
				TankTrackLinks[i].m_acc += FloatToInt(speed * 65536.0f);
			}
			g_tankTrackPass = 0;
		}
		int i;
		sFxTrack* track = TankTrackLinks;
		for (i = 0; i < NumTankTrackLinks; i++, track++) {
			if (track->m_key == instance) {
				int param = track->m_param;
				sModelTextureEntry* entry = gpRenderer->GetTextureBind(param, 1);
				if (entry != 0) {
					entry->m_pObject->SetAnimationFrame(track->m_acc);
					return 1;
				}
				return 1;
			}
		}
	}
	else if (p_mode == tMaterialCallbackUpdate) {
		g_tankTrackPass = 1;
	}
	return 1;
}

// Adds a scrolling texture: model instance, body, texture id.
// FUNCTION: LEGORACERS2 0x45edf0
void cGameManager::AddToTankTrackAnimator(cRenderObject* p_model, cMobilePhysics* p_body, int p_param)
{
	int count = NumTankTrackLinks;
	if (count != 0x10) {
		sFxTrack* entry = &TankTrackLinks[count];
		NumTankTrackLinks = count + 1;
		entry->m_key = p_model;
		entry->m_body = p_body;
		entry->m_param = p_param;
		entry->m_acc = 0;
	}
}

// Removes the scrolling textures of a model instance.
// FUNCTION: LEGORACERS2 0x45ee30
void cGameManager::RemoveFromTankTrackAnimator(cRenderObject* p_model)
{
	int i;
	for (i = 0; i < NumTankTrackLinks; i++) {
		if (TankTrackLinks[i].m_key == p_model) {
			NumTankTrackLinks--;
			TankTrackLinks[i] = TankTrackLinks[NumTankTrackLinks];
			i--;
		}
	}
}

// PORTAL helper: a colour set from a temporary.

// PORTAL: on use, re-maps the texture coordinates of every mesh that uses a material called
// "PORTAL" in the instance being drawn (fitted to the mesh's extent, rotated and zoomed over
// time); mode 1 animates the angles; mode 2 sets the material defaults.
// FUNCTION: LEGORACERS2 0x45ee90
int PortalMaterialAnimator(cMaterial* p_material, int p_mode)
{
	static sFxMatrix RotationMatrix;
	static sFxMatrix RotationMatrix2;
	static sFxVec3 Translation;
	static sFxVec3 Rotation;
	static Vector Up;
	static Vector Right;
	cTextureUV uv;

	if (p_mode == tMaterialCallbackDraw) {
		cModel* model = gpRenderer->pLastRenderObject->pModel;
		int groups = model->NumDetailLevels;
		char name[] = "PORTAL";
		for (int i = 0; i < groups; i++) {
			cRenderGroup* mesh = model->pDetailLevels[i].pRenderGroups;
			int count = model->pDetailLevels[i].NumRenderGroups;
			for (int j = 0; j < count; j++) {
						cMaterial* material = gpRenderer->GetMaterial(mesh->Material);
						if (material != 0 && strcmp(material->m_AnimName, name) == 0) {
							cVertexBuffer* vb = mesh->m_pVertexBuffer;
							mesh->Effects.m_Word |= 0x20;
							if (vb->Open(0, 0, 0, 0) == 1) {
								vb->SetVertex(0);
								Vector min;
								Vector max;
								min = Vector(2147483648.0f, 2147483648.0f, 2147483648.0f);
								max = Vector(-2147483648.0f, -2147483648.0f, -2147483648.0f);
								int n = vb->GetNumVertices();
								int k;
								for (k = 0; k < n; k++) {
										Vector* p = vb->GetVector();
										if (min.m_x > p->m_x) {
											min.m_x = p->m_x;
										}
										if (min.m_y > p->m_y) {
											min.m_y = p->m_y;
										}
										if (min.m_z > p->m_z) {
											min.m_z = p->m_z;
										}
										p = vb->GetVector();
										if (max.m_x < p->m_x) {
											max.m_x = p->m_x;
										}
										if (max.m_y < p->m_y) {
											max.m_y = p->m_y;
										}
										if (max.m_z < p->m_z) {
											max.m_z = p->m_z;
										}
										vb->SetNextVertex();
								}
								max -= min;
								max.m_x = 1.0f / max.m_x;
								max.m_y = 1.0f / max.m_y;
								vb->SetVertex(0);
								n = vb->GetNumVertices();
								for (k = 0; k < n; k++) {
										float t[2];
										t[0] = (((vb->GetVector()->m_x - min.m_x) * max.m_x - 0.5f) + g_portalOffsetU) * g_portalScale;
										t[1] = (((vb->GetVector()->m_y - min.m_y) * max.m_y - 0.5f) + g_portalOffsetV) * g_portalScale;
										uv.U = Up.m_x * t[0] + t[1] * Up.m_y + 0.5f;
										uv.V = Right.m_x * t[0] + t[1] * Right.m_y + 0.5f;
										vb->SetTextureCoord(0, uv);
										vb->SetNextVertex();
								}
								vb->Close(1);
							}
						}
				mesh++;
			}
		}
		gpRenderer->SetMapTypeTransform(1, &RotationMatrix, &Translation);
		gpRenderer->SetMapTypeTransform(9, &RotationMatrix, &Translation);
		return 1;
	}
	if (p_mode == tMaterialCallbackUpdate) {
		Rotation.m_z += c_unk0x532594;
		RotationMatrix.RotAnglesToMatrix(Rotation);
		float spin = Rotation.m_z;
		RotationMatrix2.RotAnglesToMatrix(Vector(0.0f, 0.0f, spin * c_unk0x5325a8));
		Up.Set(RotationMatrix2.m[0][0], RotationMatrix2.m[1][0], RotationMatrix2.m[2][0]);
		Right.Set(RotationMatrix2.m[0][1], RotationMatrix2.m[1][1], RotationMatrix2.m[2][1]);
		float twoPi = g_pi + g_pi;
		g_portalScalePhase = twoPi / (float) (int) (cAtomPhysics::PhysicsFPS * 8) + g_portalScalePhase;
		g_portalScrollPhaseX = twoPi / (float) (int) (cAtomPhysics::PhysicsFPS * 10) + g_portalScrollPhaseX;
		g_portalScrollPhaseY = twoPi / (float) (int) (cAtomPhysics::PhysicsFPS * 14) + g_portalScrollPhaseY;
		g_portalScale = (((0.5f * sinf(g_portalScalePhase * 0.5f)) + 0.5f) * 0.8f) + 0.1f;
		g_portalOffsetU = (0.5f * sinf(g_portalScrollPhaseX)) * (1.0f - g_portalScale);
		g_portalOffsetV = (0.5f * sinf(g_portalScrollPhaseY)) * (1.0f - g_portalScale);
		p_material->m_Transparency = (sinf(g_portalScalePhase) * 0.2f) + 0.4f;
		return 1;
	}
	if (p_mode == tMaterialCallbackCreate) {
		p_material->m_Diffuse = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		p_material->m_Ambient = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		p_material->m_Specular = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		p_material->m_Emissive = sMaterialColourValue(0.7f, 0.7f, 0.7f, 0.7f);
		p_material->m_Transparency = 0.4f;
		p_material->m_TransparencyType = tAdditiveAlpha;
	}
	return 1;
}

// Registers the callbacks.
// FUNCTION: LEGORACERS2 0x45f610
void cGameManager::RegisterMaterialAnimators()
{
	gpRenderer->RegisterMaterialAnimator((unsigned char*) "CRYSTL", CrystalMaterialAnimator);
	gpRenderer->RegisterMaterialAnimator((unsigned char*) "CRYSTL1", FUN_0045e2b0);
	gpRenderer->RegisterMaterialAnimator((unsigned char*) "CRYSTL2", CrystalMaterialAnimator2);
	gpRenderer->RegisterMaterialAnimator((unsigned char*) "SHIELD", ShieldMaterialAnimator);
	gpRenderer->RegisterMaterialAnimator((unsigned char*) "MSHIELD", MechShieldMaterialAnimator);
	gpRenderer->RegisterMaterialAnimator((unsigned char*) "SHAFTS", ShaftsMaterialAnimator);
	gpRenderer->RegisterMaterialAnimator((unsigned char*) "TRACKS", TankTrackMaterialAnimator);
	gpRenderer->RegisterMaterialAnimator((unsigned char*) "PORTAL", PortalMaterialAnimator);
}

// Unregisters them.
// FUNCTION: LEGORACERS2 0x45f6c0
void cGameManager::UnregisterMaterialAnimators()
{
	gpRenderer->UnregisterMaterialAnimator(PortalMaterialAnimator);
	gpRenderer->UnregisterMaterialAnimator(TankTrackMaterialAnimator);
	gpRenderer->UnregisterMaterialAnimator(ShaftsMaterialAnimator);
	gpRenderer->UnregisterMaterialAnimator(MechShieldMaterialAnimator);
	gpRenderer->UnregisterMaterialAnimator(ShieldMaterialAnimator);
	gpRenderer->UnregisterMaterialAnimator(CrystalMaterialAnimator2);
	gpRenderer->UnregisterMaterialAnimator(FUN_0045e2b0);
	gpRenderer->UnregisterMaterialAnimator(CrystalMaterialAnimator);
}
