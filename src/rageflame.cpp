#include "speedconv.h"
#include "rageflame.h"
#include "engineconsts.h"

#include "flare.h"
#include "maths.h"

#include <math.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x475bb0/0x475bc0, DOUBLE_PI at 0x572690) and
// the initialisers of the four globals below (0x475bd0.., 0x475c00.., 0x475c30.., 0x475c60..).

// GLOBAL: LEGORACERS2 0x532f14
const float g_unk0x532f14 = 3.0f;

// GLOBAL: LEGORACERS2 0x532f18
const float g_unk0x532f18 = 3.0f;

// GLOBAL: LEGORACERS2 0x572688
float g_unk0x572688 = g_unk0x532f14 - g_unk0x532f14 * 0.05f;

// GLOBAL: LEGORACERS2 0x57268c
float g_unk0x57268c = g_unk0x532f14 * 0.3f;

// GLOBAL: LEGORACERS2 0x572698
float g_unk0x572698 = 1.0f / g_unk0x532f18;

// GLOBAL: LEGORACERS2 0x572694
float g_unk0x572694 = g_unk0x532f18 * g_unk0x532f18;

// FUNCTION: LEGORACERS2 0x475c90
cEffectFlameTrails::cEffectFlameTrails() : m_count(0), m_mesh(0)
{
}

// The unit's own constants (0x532f1c - 0x532f3c, between the two 3.0 values and the vtable).
// GLOBAL: LEGORACERS2 0x532f1c
const float g_flameMergeDistSq = 25.0f;

// GLOBAL: LEGORACERS2 0x532f24
const float g_flameWidthScale = 0.75f;

// GLOBAL: LEGORACERS2 0x532f30
const float g_flameSideScale = 0.4f;

// GLOBAL: LEGORACERS2 0x532f34
const float g_flameUScale = 0.25f;

// GLOBAL: LEGORACERS2 0x532f38
const float g_flameWidthGrow = 0.05f;

// GLOBAL: LEGORACERS2 0x532f3c
const float g_flameFadeStep = 0.2f;

#define FLAME_MIN(x, y) ((x) < (y) ? (x) : (y))
#define FLAME_MAX(x, y) ((x) > (y) ? (x) : (y))

// A colour value of the material description, built as a temporary and copied as one block.
struct sFlameColour : public sMaterialColourValue {
	sFlameColour(float p_r, float p_g, float p_b, float p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
};

// Stores a count or an id into a 16-bit field of a mesh (the value is read as a dword).
inline void FUN_inline_FlameSetShort(short* p_dst, int p_value)
{
	*p_dst = (short) p_value;
}

// Empties the layer list of a mesh.
inline void FUN_inline_FlameResetLayers(sModelMeshLayers* p_layers)
{
	p_layers->m_mask = 0;
	p_layers->m_count = 0;
	p_layers->m_unk0x07 = 1;
}

// Appends a layer, written field by field into its slot.
inline void FUN_inline_FlameAddLayer(sModelMeshLayers* p_layers, int p_id, int p_texture, int p_a, int p_b)
{
	if (p_layers->m_count < 4) {
		sUnk0x08* layer = &p_layers->m_layers[p_layers->m_count++];
		layer->m_unk0x00 = p_id;
		layer->m_unk0x04.m_unk0x00 = (short) p_texture;
		layer->m_unk0x04.m_unk0x02 = (unsigned char) p_a;
		layer->m_unk0x04.m_unk0x03 = (unsigned char) p_b;
		p_layers->m_mask |= 1 << p_id;
	}
}

// match-only: low byte of a mesh flag word (model.h sModelMeshFlags) as a bit field: the original ORs the flag in
// through one.
struct sFlameMeshFlagByte {
	unsigned short m_unk0 : 8;
};

// Sets a flag bit of a mesh.
// match-only: the original calls the vector constructor iterator for the new mesh's layer array, which
// needs five more inline call sites after the `new` than plain member stores give (nested inline
// share, measured: 4 more helper sites = a loop of direct constructor calls, 5 = the
// iterator). The three count / id stores, the two flag stores and the index pointer go through
// accessor-style helpers; which accessors the original really had is unknown.
inline void FUN_inline_FlameSetFlag(cRenderGroup* p_mesh, int p_flag)
{
	((sFlameMeshFlagByte*) &p_mesh->m_flags)->m_unk0 |= p_flag;
}

// The locked index data of an index buffer.
// match-only: one of the extra inline call sites (see FUN_inline_FlameSetFlag).
inline short* FUN_inline_FlameIndices(cIndexBufferView* p_ib)
{
	return p_ib->m_unk0x10;
}

// Builds the mesh (15 triangle pairs of index data, 48 vertices), the material and the textures.
// FUNCTION: LEGORACERS2 0x475ce0
void cEffectFlameTrails::Initialise()
{
	int i = 0;
	sMaterialInfo material;
	char name[] = "game data\\common\\textures\\rageflame_01.tga";
	material.m_diffuse = sFlameColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_ambient = sFlameColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_specular = sFlameColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_emissive = sFlameColour(1.0f, 1.0f, 1.0f, 1.0f);
	material.m_power = 0.0f;
	material.m_unk0x44 = 0.0f;
	material.m_unk0x48 = 4;
	m_material = g_renderer->FUN_004c0770(&material, 0);
	for (; i < 8; i++) {
		name[37] = (char) ('1' + i);
		m_textures[i] = g_renderer->LoadTexture(name, 0, -1, 1, 1);
	}

	m_mesh = new cRenderGroup;
	FUN_inline_FlameSetShort(&m_mesh->m_unk0x02, 0x30);
	FUN_inline_FlameSetShort(&m_mesh->m_unk0x00, 0x3c);
	FUN_inline_FlameSetShort(&m_mesh->m_unk0x04, m_material);
	FUN_inline_FlameSetFlag(m_mesh, 0x20);
	FUN_inline_FlameSetFlag(m_mesh, 0x40);
	FUN_inline_FlameResetLayers(&m_mesh->m_layers);
	FUN_inline_FlameAddLayer(&m_mesh->m_layers, 0, m_textures[0], 0, 3);

	m_mesh->m_unk0x0c = (cVertexBufferView*) ((cRageRendererView*) gpRenderer)->VTable0x44(0xd, 0x30, 1, 1);
	m_mesh->m_unk0x10 = ((cRageRendererView*) gpRenderer)->VTable0x100(0, 0xb4);
	if (m_mesh->m_unk0x10->VTable0x04(0, 0, 1) == 1) {
		int base = 0;
		short* index = FUN_inline_FlameIndices(m_mesh->m_unk0x10);
		for (i = 0; i < 15; i++, base += 3) {
			*index++ = base;
			*index++ = base + 2;
			*index++ = base + 5;
			*index++ = base;
			*index++ = base + 5;
			*index++ = base + 3;
			*index++ = base;
			*index++ = base + 1;
			*index++ = base + 4;
			*index++ = base;
			*index++ = base + 4;
			*index++ = base + 3;
		}

		m_mesh->m_unk0x10->VTable0x08(1, 1);
	}

	((cRageRendererView*) gpRenderer)->VTable0x48(m_mesh);
	Reset();
}

// FUNCTION: LEGORACERS2 0x475fe0
void cEffectFlameTrails::VTable0x10()
{
	cRenderGroup* mesh = m_mesh;
	if (mesh) {
		delete mesh;
		m_mesh = 0;
	}

	for (int i = 7; i >= 0; i--) {
		g_renderer->UnloadTexture(m_textures[i], 1);
	}

	g_renderer->UnloadMaterial(m_material);
}

// FUNCTION: LEGORACERS2 0x476040
void cEffectFlameTrails::Reset()
{
	m_count = 0;
	m_frame = 0;
	int step = FUN_inline_FloatToInt((g_unk0x579114 * 0.0125f) * 65536.0f);
	TextureFrameMax = 0x80000;
	TextureFrameDelta = step;
	UpdateIntensities = 0;
}

// FUNCTION: LEGORACERS2 0x476090
int cEffectFlameTrails::VTable0x04()
{
	float dt = g_unk0x5790d0;
	m_frame += TextureFrameDelta;
	if (m_frame >= TextureFrameMax) {
		m_frame -= TextureFrameMax;
	}

	int tex = m_textures[m_frame >> 16];
	m_mesh->m_layers.m_layers[0].m_unk0x04.m_unk0x00 = (short) tex;
	int i = 0;
	sRageFlameTrail* trail = m_Trails;
	if (m_count > 0) {
		do {
			unsigned int alive = 0;
			int n = 0;
			for (; n < trail->m_count; n++) {
				float* life = &trail->m_points[n].m_life;
				*life = *life - dt;
				if (*(unsigned int*) life & 0x80000000) {
					*(unsigned int*) life = 0;
				}

				alive |= *(unsigned int*) life;
			}

			if (alive == 0) {
				if (m_count > 1) {
					int j = 0;
					sRageFlameTrail* last = &m_Trails[m_count - 1];
					if (m_count > 0) {
						int* nq = (int*) this + 0x88;
						do {
							int* q = nq - 0x88;
							if ((sRageFlameTrail*) (q + 2) != trail) {
								if ((sRageFlameTrail*) nq[0] == trail) {
									nq[0] = 0;
								} else if ((sRageFlameTrail*) nq[0] == last) {
									nq[0] = (int) trail;
								}

								if ((sRageFlameTrail*) nq[1] == trail) {
									nq[1] = 0;
								} else if ((sRageFlameTrail*) nq[1] == last) {
									nq[1] = (int) trail;
								}
							}

							j++;
							nq += 0x88;
						} while (j < m_count);
					}

					*trail = *last;
				}

				i--;
				m_count--;
				trail--;
			}

			i++;
			trail++;
		} while (i < m_count);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4761e0
void cEffectFlameTrails::VTable0x08()
{
	if (m_count > 0) {
		cRageRenderer* sub = (cRageRenderer*) g_renderer->m_unk0x7c;
		int mask = ((sub->m_unk0x1c - 1) << sub->m_unk0x14) - 1;
		cUnk0x549dfc* renderer = gpRenderer;
		((cRageRenderer*) ((cRenderer*) renderer)->m_unk0x7c)->VTable0x00(4, 0, this, mask);
	}
}

// Fills the mesh from the trails: each trail point becomes three vertices (the point and the two
// sides of the flame) with an alpha that fades with the point's life.
// The renderer's light selection for a position: a mask and three more words (the constructor
// marks the mask unset; the original builds it at the top of the function).
struct sRageLights {
	sRageLights() : m_mask(-1), m_unk0x04(0.0f), m_unk0x08(0.0f), m_unk0x0c(0.0f) {}
	int m_mask;
	float m_unk0x04;
	float m_unk0x08;
	float m_unk0x0c;
};

// FUNCTION: LEGORACERS2 0x476220
void cEffectFlameTrails::VTable0x0c(int p_a)
{
	cRageVertexBuffer* vb = (cRageVertexBuffer*) m_mesh->m_unk0x0c;
	sRageLights lights;
	float uvA[2];
	float uvB[2];
	uvA[0] = 0.0f;
	uvA[1] = 0.0f;
	uvB[0] = 0.0f;
	uvB[1] = 0.9f;
	int i;
	if (UpdateIntensities == 1) {
		sRageFlameTrail* trail;
		UpdateIntensities = 0;
		for (i = 0, trail = m_Trails; i < m_count; i++, trail++) {
			if (trail->m_next == 0) {
				float total = 0.0f;
				for (sRageFlameTrail* t = trail; t; t = t->m_prev) {
					for (int k = t->m_count - 1; k > 0; k--) {
						total = g_flameFadeStep * t->m_points[k].m_dist + total;
					}

					t->m_unk0x210 = total;
				}
			}
		}
	}

	cRageRendererView* renderer = (cRageRendererView*) gpRenderer;
	{
		Vector origin;
		origin.m_x = 0.0f;
		origin.m_y = 0.0f;
		origin.m_z = 0.0f;
		lights.m_mask = 0;
		renderer->VTable0x3c(&origin, 0, 0, &lights.m_mask);
	}
	renderer = (cRageRendererView*) gpRenderer;
	renderer->VTable0x34();
	sRageFlameTrail* trail = m_Trails;
	for (i = 0; i < m_count; i++, trail++) {
		if (trail->m_count < 2) {
			continue;
		}

		if (vb->VTable0x04(0, trail->m_count * 3, 1, 1) != 1) {
			continue;
		}

		float a = trail->m_unk0x20c;
		float b = trail->m_unk0x210;
		float u = trail->m_unk0x208;
		uvB[0] = u;
		uvA[0] = u;
		float size = (float) trail->m_unk0x206 * g_flameWidthScale;
		vb->VTable0x4c(0);
		sRageFlamePoint* point = trail->m_points;
		for (int k = trail->m_count - 1; k >= 0; k--) {
			// Both arms start with 1.0f: the original loads it once before the branch.
			float fade = (point->m_life < g_unk0x57268c) ? (1.0f / g_unk0x57268c) * point->m_life : 1.0f;

			float alphaF = fade * FLAME_MIN(FLAME_MIN(a, b), 1.0f);
			float height = FLAME_MIN(FLAME_MIN(a, FLAME_MAX(b, 0.5f)), 1.0f) * size;
			sColorBGRA colour;
			*(unsigned int*) &colour = 0xffffffff;
			unsigned int alpha = FUN_inline_ClampByte(FUN_inline_FloatToInt(alphaF * 255.0f));
			colour.FUN_inline_Scale(alpha);

			Vector dir = point->m_dir;
			vb->VTable0x78(&point->m_pos);
			vb->VTable0x88(&colour);
			vb->VTable0x90(0, uvA);
			vb->VTable0x50();

			Vector side;
			float ilm = dir.m_x;
			side.m_x = ilm + point->m_pos.m_x;
			side.m_y = height + point->m_pos.m_y;
			side.m_z = dir.m_z + point->m_pos.m_z;
			vb->VTable0x78(&side);
			vb->VTable0x88(&colour);
			vb->VTable0x90(0, uvB);
			vb->VTable0x50();

			side.m_x = point->m_pos.m_x - dir.m_x;
			side.m_z = point->m_pos.m_z - dir.m_z;
			vb->VTable0x78(&side);
			vb->VTable0x88(&colour);
			vb->VTable0x90(0, uvB);
			vb->VTable0x50();

			uvA[0] = g_flameUScale * point[1].m_dist + uvA[0];
			uvB[0] = uvA[0];
			point++;
			if (k > 0) {
				a = g_flameWidthGrow * point->m_dist + a;
				b = b - g_flameFadeStep * point->m_dist;
			}
		}

		vb->VTable0x08(1);
		m_mesh->m_unk0x02 = (short) (trail->m_count * 3);
		m_mesh->m_unk0x00 = (short) ((trail->m_count + 0x3fff) << 2);
		renderer = (cRageRendererView*) gpRenderer;
		renderer->VTable0x4c(m_mesh);
	}
}

// Adds a point to the trail of an owner (or starts one): the owner passes its pointer as an id.
// FUNCTION: LEGORACERS2 0x4766c0
void cEffectFlameTrails::DropTrail(Vector* p_pos, Vector* p_dir, cUnk0x54* p_owner, int p_flag)
{
	int i = 0;
	UpdateIntensities = 1;
	sRageFlameTrail* trail = m_Trails;
	for (; i < m_count; i++, trail++) {
		if (trail->m_state == 1 && trail->m_id == (int) p_owner) {
			Vector delta = *p_pos;
			short count = trail->m_count;
			delta -= trail->m_points[count - 1].m_pos;
			if (delta.FUN_inline_LengthSqZyx() > g_flameMergeDistSq) {
				trail->m_state = 2;
				break;
			}

			if (count == 0x10) {
				trail->m_state = 2;
				StartANewTrail(p_pos, p_dir, p_owner, p_flag, trail);
				return;
			}

			ExtendTrail(p_pos, p_dir, p_flag, trail);
			return;
		}
	}

	StartANewTrail(p_pos, p_dir, p_owner, p_flag, 0);
}

// Halves a value in place (by reference: the original reloads the member it has just stored).
inline void FUN_inline_FlameHalve(float& p_f)
{
	p_f = p_f * 0.5f;
}

// Length from three by-value components.
// match-only: the double parameters keep y and z on the FPU as copies, popped after the root (X18).
inline float FUN_inline_FlameLen3(float p_x, double p_y, double p_z)
{
	return (float) sqrt((p_y * p_y + p_z * p_z) + p_x * p_x);
}

// A vector's length; the named result is where the original stores it after dropping the copies.
inline float FUN_inline_FlameLen(const Vector& p_v)
{
	float r = FUN_inline_FlameLen3(p_v.m_x, p_v.m_z, p_v.m_y);
	return r;
}

// Length with all three components as FPU copies.
// match-only: see FUN_inline_FlameLen3 (X18).
inline float FUN_inline_FlameLen3b(double p_x, double p_y, double p_z)
{
	return (float) sqrt((p_x * p_x + p_y * p_y) + p_z * p_z);
}

// A float's absolute value through an unsigned copy of its bits.
inline float FUN_inline_AbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// Starts a new trail, continuing prev if there is one.
// FUNCTION: LEGORACERS2 0x4767c0
void cEffectFlameTrails::StartANewTrail(Vector* p_pos, Vector* p_dir, cUnk0x54* p_owner, int p_flag, sRageFlameTrail* p_prev)
{
	if (m_count == 0x20) {
		return;
	}

	sRageFlameTrail* trail = &m_Trails[m_count];
	m_count++;
	sRageFlamePoint* point = trail->m_points;
	trail->m_state = 1;
	trail->m_unk0x206 = (p_flag != 1) + 1;
	trail->m_id = (int) p_owner;
	trail->m_unk0x208 = 0.0f;
	trail->m_unk0x20c = 0.0f;
	trail->m_unk0x210 = 0.0f;
	trail->m_prev = p_prev;
	trail->m_next = 0;
	if (p_prev) {
		point = &trail->m_points[1];
		trail->m_unk0x208 = p_prev->m_unk0x208;
		trail->m_unk0x20c = p_prev->m_unk0x20c;
		p_prev->m_next = trail;
		for (int k = 1; k < p_prev->m_count; k++) {
			trail->m_unk0x208 = g_flameUScale * p_prev->m_points[k].m_dist + trail->m_unk0x208;
			trail->m_unk0x20c = g_flameWidthGrow * p_prev->m_points[k].m_dist + trail->m_unk0x20c;
		}

		trail->m_unk0x208 = (float) fmod(trail->m_unk0x208, 1.0);
	}

	point->m_pos = *p_pos;
	point->m_life = g_unk0x532f14;
	if (p_flag != 0) {
		FUN_inline_FlameHalve(point->m_life);
	}

	if (p_prev) {
		trail->m_count = 2;
		sRageFlamePoint* last = &p_prev->m_points[p_prev->m_count - 1];
		trail->m_points[0] = *last;
		Vector delta = *p_pos;
		delta -= last->m_pos;
		if (IsFlameVertical(delta) == 1) {
			m_count--;
			return;
		}

		float len = FUN_inline_FlameLen(delta);
		if (len > g_unk0x532f18) {
			// The scale is assigned inside its first use (res1, rule FP-A1): the inline operator*= at the same spot
			// gives `fld st(0); fmul [y]` for the second component, the original reads the register local.
			float scale;
			delta.m_x *= (scale = g_unk0x532f18 / len);
			delta.m_y *= scale;
			delta.m_z *= scale;
			delta += last->m_pos;
			point->m_pos = delta;
			point->m_dist = g_unk0x532f18;
			UpdateFlamePoint(p_dir, trail);
			DropTrail(p_pos, p_dir, p_owner, p_flag);
			return;
		}

		point->m_dist = len;
		UpdateFlamePoint(p_dir, trail);
		return;
	}

	trail->m_count = 1;
	point->m_dist = 0.0f;
}

// Appends a point to an existing trail, or replaces its last one when it is close.
// FUNCTION: LEGORACERS2 0x476a90
void cEffectFlameTrails::ExtendTrail(Vector* p_pos, Vector* p_dir, int p_flag, sRageFlameTrail* p_trail)
{
	short count = p_trail->m_count;
	sRageFlamePoint* second = &p_trail->m_points[count - 2];
	Vector delta;
	if (count > 1) {
		delta = *p_pos;
		delta -= second->m_pos;
		float len = FUN_inline_FlameLen(delta);
		if (len > 0.01f && len < g_unk0x532f18) {
			second++;
			if (IsFlameVertical(delta) != 0) {
				return;
			}

			second->m_pos = *p_pos;
			second->m_dist = len;
			second->m_life = g_unk0x532f14;
			if (p_flag != 0) {
				FUN_inline_FlameHalve(second->m_life);
			}

			UpdateFlamePoint(p_dir, p_trail);
			return;
		}
	}

	sRageFlamePoint* next = &p_trail->m_points[count];
	delta = *p_pos;
	delta -= next[-1].m_pos;
	if (IsFlameVertical(delta) == 1) {
		return;
	}

	next->m_pos = *p_pos;
	next->m_life = g_unk0x532f14;
	if (p_flag != 0) {
		FUN_inline_FlameHalve(next->m_life);
	}

	float len = FUN_inline_FlameLen(delta);
	if (len >= 0.01f) {
		p_trail->m_count++;
		if (len > g_unk0x532f18) {
			delta *= g_unk0x532f18 / len;
			delta += next[-1].m_pos;
			next->m_pos = delta;
			next->m_dist = g_unk0x532f18;
			UpdateFlamePoint(p_dir, p_trail);
			DropTrail(p_pos, p_dir, (cUnk0x54*) p_trail->m_id, p_flag);
			return;
		}

		next->m_dist = len;
		UpdateFlamePoint(p_dir, p_trail);
	}
}

// A vector's length squared; the original evaluates y * y first, then z * z, then x * x.
inline float FUN_inline_FlameLenSq(const Vector& p_v)
{
	return (p_v.m_z * p_v.m_z + p_v.m_y * p_v.m_y) + p_v.m_x * p_v.m_x;
}

// Whether a direction is steep: its normalised vertical part (the dot product with the up axis) is
// above 0.75. The original keeps all three scaled components stored, as a dot product reads them.
// FUNCTION: LEGORACERS2 0x476d40
int cEffectFlameTrails::IsFlameVertical(Vector p_dir)
{
	float lenSq = FUN_inline_FlameLenSq(p_dir);
	if (lenSq > 0.0001f) {
		float inv = 1.0f / (float) sqrt(lenSq);
		p_dir *= inv;
		if (FUN_inline_AbsBits(p_dir.FUN_inline_Dot(sVec3C(0.0f, 1.0f, 0.0f))) > 0.75f) {
			return 1;
		}
	}

	return 0;
}

// Sets the sideways vector of a trail's last point: the direction from the previous point turned
// a quarter turn in the ground plane and scaled by its own length times 0.4.
// match-only: a cross product storing y, z, x with only x held in a local (the order of the stores in
// 0x476dd0; carai.cpp has the same helper for 0x458340). With the constant up axis as second operand the
// products fold away, but the original still stores the unused y of the first operand: the sign that
// it read whole vectors here.
static inline void FUN_inline_FlameCross(Vector& p_t, const Vector& p_a, const Vector& p_b)
{
	float x = (p_a.m_y * p_b.m_z) - (p_a.m_z * p_b.m_y);
	p_t.m_y = (p_a.m_z * p_b.m_x) - (p_a.m_x * p_b.m_z);
	p_t.m_z = (p_a.m_x * p_b.m_y) - (p_a.m_y * p_b.m_x);
	p_t.m_x = x;
}
// FUNCTION: LEGORACERS2 0x476dd0
void cEffectFlameTrails::UpdateFlamePoint(Vector* p_dir, sRageFlameTrail* p_trail)
{
	sRageFlamePoint* point = &p_trail->m_points[p_trail->m_count - 1];
	Vector delta = point->m_pos;
	delta -= point[-1].m_pos;
	if (point->m_dist > 0.01f) {
		float inv = 1.0f / point->m_dist;
		delta *= inv;
		Vector* dir = &point->m_dir;
		FUN_inline_FlameCross(*dir, delta, sVec3C(0.0f, 1.0f, 0.0f));
		point->m_dir.m_y = 0.0f;
		*dir *= FUN_inline_FlameLen3b(dir->m_x, dir->m_y, dir->m_z) * g_flameSideScale;
		if (p_trail->m_count == 2) {
			point[-1].m_dir = *dir;
		}
	}
	else {
		delta.m_x = 0.0f;
		delta.m_y = 0.0f;
		delta.m_z = 0.0f;
		point->m_dir = delta;
	}
}
