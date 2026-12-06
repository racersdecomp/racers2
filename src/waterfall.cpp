// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x5368f0
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "maths.h"
#include "waterfall.h"

#include "camera.h"
#include "memmanager.h"
#include "texture.h"
#include "watersheet.h"

#include <math.h>


// Compilation unit 0x4ce3a0 - 0x4d0b40. 0x4ce3a0 (jmp thunk) / 0x4ce3b0: compiler-generated dynamic
// initialiser of this unit's copy of DOUBLE_PI, from maths.h (0x67b6f4). Not annotated.
// 0x4cfe00 (jmp thunk) / 0x4cfe10 is the static initialiser of g_waterFallFactory and 0x4d0ae0 /
// 0x4d0af0 that of g_steamPointFactory.

// The shared sine table the original builds on first use (g_sineTable 0x578cc0, guard 0x5790c0; maths.cpp).

inline float* FUN_inline_SineTable()
{
	if (!g_sineTableReady) {
		InitSineTable(g_sineTable, 0x100);
		g_sineTableReady = 1;
	}

	return g_sineTable;
}

static inline void FUN_inline_SetColor(sColorBGRA* p_color, const unsigned char* p_rgba)
{
	p_color->m_r = p_rgba[0];
	p_color->m_g = p_rgba[1];
	p_color->m_b = p_rgba[2];
	p_color->m_a = p_rgba[3];
}

// FUNCTION: LEGORACERS2 0x4ce3c0
cWaterFall::cWaterFall(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	m_desc = *(sWaterFallDesc*) p_desc;
	m_target = 0;
	m_target2 = 0;
	m_scrollU = 0.0f;
	m_scrollV = 0.0f;
	FUN_inline_SetColor(&m_color, m_desc.m_color);
	m_color.m_a = 0xff;
	m_centre = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_radius = 0.0f;
	m_numSplash = 0;
	m_numDrops = 0;
	m_numSpray = 0;
	m_numPoints = 0;
}

// FUNCTION: LEGORACERS2 0x4ce500
void cWaterFall::InitialiseObject()
{
	cObject::InitialiseObject();
	m_texSmoke = FUN_inline_EffectView()->LoadTexture("game data\\common\\effects\\common\\textures\\smoke1.tga", 0, -1, 1, 1);
	m_texDrop = FUN_inline_EffectView()->LoadTexture(
		"game data\\common\\effects\\common\\textures\\waterfall_effects\\water_droplet.tga", 0, -1, 1, 1
	);

	int i;
	for (i = 0; i < 0x20; i++) {
		m_spray[i] = 0;
	}

	for (i = 0; i < 0x20; i++) {
		m_drops[i] = 0;
	}

	for (i = 0; i < 0x40; i++) {
		m_splash[i] = 0;
	}

	if (m_desc.m_source.m_name[0] != '\0') {
		m_target = FUN_004a37f0(&m_desc.m_source, 1, 0);
	}
	else {
		m_target = 0;
	}

	if (m_desc.m_second.m_name[0] != '\0') {
		m_target2 = FUN_004a37f0(&m_desc.m_second, 1, 0);
	}
	else {
		m_target2 = 0;
	}

	FindWaterfallEdges(m_desc.m_mode);
	m_unk0x4d8 = GetApp()->VTable0x14();
}

// FUNCTION: LEGORACERS2 0x4ce5f0
void cWaterFall::ShutDownObject()
{
	FreeParticles();
	m_numSplash = 0;
	m_numDrops = 0;
	m_numSpray = 0;
	FUN_inline_EffectView()->UnloadTexture(m_texDrop, 1);
	FUN_inline_EffectView()->UnloadTexture(m_texSmoke, 1);
	cObject::ShutDownObject();
}

// Frees every particle.
// FUNCTION: LEGORACERS2 0x4ce640
void cWaterFall::FreeParticles()
{
	cParticle** particle = m_spray;
	int n = 0x20;
	do {
		g_unk0x67a318.FreeParticle(*particle);
		*particle = 0;
		particle++;
		n--;
	} while (n != 0);

	particle = m_drops;
	n = 0x20;
	do {
		g_unk0x67a318.FreeParticle(*particle);
		*particle = 0;
		particle++;
		n--;
	} while (n != 0);

	particle = m_splash;
	n = 0x40;
	do {
		g_unk0x67a318.FreeParticle(*particle);
		*particle = 0;
		particle++;
		n--;
	} while (n != 0);
}

// FUNCTION: LEGORACERS2 0x4ce6c0
int cWaterFall::UpdateObject(float p_time)
{
	cObject* oldTarget = m_target;
	if (!oldTarget || m_unk0x4d8 != 0) {
		if (m_desc.m_source.m_name[0] != '\0') {
			m_target = FUN_004a37f0(&m_desc.m_source, 1, 0);
		}
		else {
			m_target = 0;
		}
	}

	if (!m_target2 || m_unk0x4d8 != 0) {
		if (m_desc.m_second.m_name[0] != '\0') {
			m_target2 = FUN_004a37f0(&m_desc.m_second, 1, 0);
		}
		else {
			m_target2 = 0;
		}
	}

	if (oldTarget != m_target) {
		FreeParticles();
		FindWaterfallEdges(m_desc.m_mode);
	}

	if (m_target) {
		UpdateModel();
		UpdateWaterSplashes();
		CreateWaterSplashes();
		UpdateWaterDrops();
		CreateWaterDrops();
	}

	return 0;
}

// Reads the vertices of the model of the target: the lowest ones form the top edge of the fall,
// they are sorted into a path (greedy nearest neighbour) and the length, the bounding sphere and
// the particle counts are derived from it.
// Squared length of three by-value floats, (x*x + z*z) + y*y.
inline float FUN_inline_WfLenSq(float p_x, float p_y, float p_z)
{
	return (p_x * p_x + p_z * p_z) + p_y * p_y;
}

inline float FUN_inline_WfLenSqXyz(float p_x, float p_y, float p_z)
{
	return (p_x * p_x + p_y * p_y) + p_z * p_z;
}

inline float FUN_inline_WfLenSqZyx(float p_x, float p_y, float p_z)
{
	return (p_z * p_z + p_y * p_y) + p_x * p_x;
}

#define WF_MIN(a, b) ((a) < (b) ? (a) : (b))
#define WF_MAX(a, b) ((a) > (b) ? (a) : (b))

inline float FUN_inline_WfAbs(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x4ce7a0
void cWaterFall::FindWaterfallEdges(int p_unused)
{
	if (m_target) {
		cModel* model = m_target->m_unk0x48->m_unk0x08;
		if (!model) {
			m_target = 0;
			return;
		}

		Vector max;
		Vector dir;
		Vector min;
		int bestIndex = 0;
		cWaterFallVertices* vertices = (cWaterFallVertices*) model->m_groups->m_meshes->m_unk0x0c;
		Matrix matrix;
		matrix.FUN_004a4d30(&m_target->m_unk0x48->m_rot);
		float bestLength = 0.0f;
		cObject* target = m_target;
		Vector offset = target->m_unk0x48->m_pos;
		int count = vertices->VTable0x30();
		m_numPoints = 0;
		m_minY = 2147483648.0f;

		int g;
		int m;
		for (g = 0; g < model->m_numGroups; g++) {
			sModelGroup* group = &model->m_groups[g];
			for (m = 0; m < group->m_numMeshes; m++) {
				cRenderGroup* mesh = &group->m_meshes[m];
				*(unsigned char*) &mesh->m_flags.m_word |= 0x20;
			}
		}

		if (vertices->VTable0x04(0, 0, 1, 0) == 1) {
			sWaterFallPoint* points = m_points;
			int i;
			for (i = 0; i < count; i++) {
				float y = vertices->VTable0x54(i)[1];
				if (y < m_minY) {
					m_minY = y;
				}
			}

			for (i = 0; i < count; i++) {
				if (m_numPoints < 0x10) {
					if (FUN_inline_WfAbs(m_minY - vertices->VTable0x54(i)[1]) < 0.05f) {
						int j;
						for (j = 0; j < m_numPoints; j++) {
							float* w = vertices->VTable0x54(i);
							if (FUN_inline_WfAbs(w[0] - points[j].m_pos.m_x) <= 0.0001f &&
								FUN_inline_WfAbs(w[1] - points[j].m_pos.m_y) <= 0.0001f &&
								FUN_inline_WfAbs(w[2] - points[j].m_pos.m_z) <= 0.0001f) {
								break;
							}
						}

						if (j == m_numPoints) {
							points[m_numPoints].m_pos = *(Vector*) vertices->VTable0x54(i);
							dir = *(Vector*) vertices->VTable0x5c(i);
							dir.m_y = 0.0f;
							if (dir.m_z * dir.m_z + dir.m_x * dir.m_x > 0.01f) {
								dir.Normalise();
							}
							else {
								dir = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
							}

							points[m_numPoints].m_dir = dir;
							m_numPoints++;
						}
					}
				}
			}

			// The point farthest from the origin goes first.
			for (i = 0; i < m_numPoints; i++) {
				float d = FUN_inline_WfLenSq(points[i].m_pos.m_x, points[i].m_pos.m_y, points[i].m_pos.m_z);
				if (bestLength < d) {
					bestLength = d;
					bestIndex = i;
				}
			}

			sWaterFallPoint temp = points[0];
			points[0] = points[bestIndex];
			points[bestIndex] = temp;

			// Then every point is followed by the nearest of the remaining ones.
			for (i = 0; i < m_numPoints - 1; i++) {
				bestIndex = 0;
				bestLength = 2147483648.0f;
				for (int j = i + 1; j < m_numPoints; j++) {
					Vector prev = points[i].m_pos;
					prev -= points[j].m_pos;
					float d = FUN_inline_WfLenSqXyz(prev.m_x, prev.m_y, prev.m_z);
					if (bestLength > d) {
						bestLength = d;
						bestIndex = j;
					}
				}

				temp = points[i + 1];
				points[i + 1] = points[bestIndex];
				points[bestIndex] = temp;
			}

			m_length = 0.0f;
			min.m_x = 2147483648.0f;
			min.m_y = 2147483648.0f;
			min.m_z = 2147483648.0f;
			max.m_x = -2147483648.0f;
			max.m_y = -2147483648.0f;
			max.m_z = -2147483648.0f;
			for (i = 0; i < m_numPoints; i++) {
				sWaterFallPoint* point = &points[i];
				point->m_pos.FUN_004a4e00(matrix);
				point->m_dir.FUN_004a4e00(matrix);
				point->m_pos.m_x = offset.m_x + point->m_pos.m_x;
				point->m_pos.m_y = offset.m_y + point->m_pos.m_y;
				point->m_pos.m_z = offset.m_z + point->m_pos.m_z;
				point->m_dist = 0.0f;
				if (0 < i) {
					Vector p = point->m_pos;
					p -= point[-1].m_pos;
					float dx = p.m_x;
					float dy = p.m_y;
					float dz = p.m_z;
					float len = sqrt(FUN_inline_WfLenSqZyx(dx, dy, dz));
					point->m_dist = len;
					m_length = len + m_length;
				}

				if (min.m_x > point->m_pos.m_x) {
					min.m_x = point->m_pos.m_x;
				}
				if (min.m_y > point->m_pos.m_y) {
					min.m_y = point->m_pos.m_y;
				}
				if (min.m_z > point->m_pos.m_z) {
					min.m_z = point->m_pos.m_z;
				}
				if (max.m_x < point->m_pos.m_x) {
					max.m_x = point->m_pos.m_x;
				}
				if (max.m_y < point->m_pos.m_y) {
					max.m_y = point->m_pos.m_y;
				}
				if (max.m_z < point->m_pos.m_z) {
					max.m_z = point->m_pos.m_z;
				}
			}

			m_length = m_length * 0.999f;
			max -= min;
			max *= 0.5f;
			Vector ext = max;
			ext.m_x += 2.0f;
			ext.m_y += 4.0f;
			ext.m_z += 2.0f;
			m_centre = min;
			m_radius = sqrt((ext.m_x * ext.m_x) + ext.m_z * ext.m_z + (ext.m_y * ext.m_y)); // match-only DOUBLE-PAREN: uneven, likely <macro>
			m_centre += max;
			vertices->VTable0x08(0);
		}

		float length = WF_MAX(WF_MIN(m_length, 50.0f), 10.0f);
		float intensity = WF_MAX(WF_MIN(m_desc.m_intensity, 1.0f), 0.0f);
		length = (intensity * length) * 0.02f;
		m_numSpray = FUN_inline_FloatToInt(length * 32.0f) & 0xfffffffe;
		m_numDrops = FUN_inline_FloatToInt(length * 32.0f);
		m_numSplash = FUN_inline_FloatToInt(length * 64.0f);
	}
}

// Absolute value through an unsigned copy of the bits (the shape this unit's scroll wrap has;
// model.h's FUN_inline_Abs masks in place).
static inline float FUN_inline_WfAbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x;
	bits &= 0x7fffffff;
	return *(float*) &bits;
}

// Adds a scroll step to an accumulated offset and keeps the offset within +-8.
static inline void FUN_inline_WfWrap(float& p_total, float& p_step)
{
	float limit = 8.0f;
	float sum = p_step + p_total;
	p_total = sum;
	if (FUN_inline_WfAbsBits(sum) > 8.0f) {
		if (sum < 0.0f) {
			limit = -8.0f;
		}

		p_total = sum - limit;
		p_step = p_step - limit;
	}
}

// Scrolls the texture coordinates of the model of the target.
// FUNCTION: LEGORACERS2 0x4cef80
void cWaterFall::UpdateModel()
{
	sModelGroup* group = m_target->m_unk0x48->m_unk0x08->FUN_inline_FindGroup(1);
	cRenderGroup* meshes = group ? group->m_meshes : 0;
	cWaterFallVertices* vertices = (cWaterFallVertices*) meshes->m_unk0x0c;
	float deltaU;
	float deltaV;
	int offset;
	switch (m_desc.m_mode) {
	case 0:
		deltaU = m_desc.m_scroll[0];
		deltaV = m_desc.m_scroll[1];
		offset = vertices->VTable0x48();
		break;
	case 1:
		deltaU = m_desc.m_scroll[0];
		deltaV = m_desc.m_scroll[1];
		offset = vertices->VTable0x48() + 4;
		break;
	case 2:
		deltaU = -m_desc.m_scroll[0];
		deltaV = -m_desc.m_scroll[1];
		offset = vertices->VTable0x48();
		break;
	case 3:
		deltaU = -m_desc.m_scroll[0];
		deltaV = -m_desc.m_scroll[1];
		offset = vertices->VTable0x48() + 4;
		break;
	}

	FUN_inline_WfWrap(m_scrollU, deltaU);
	FUN_inline_WfWrap(m_scrollV, deltaV);

	if (vertices->VTable0x04(0, 0, 1, 0) == 1) {
		float* data = (float*) (vertices->VTable0x38(0) + offset);
		int stride = vertices->VTable0x2c();
		if (vertices->VTable0x34() > 1) {
			int n = vertices->VTable0x30();
			for (int i = 0; i < n; i++) {
				data[0] = data[0] + deltaU;
				data[2] = data[2] + deltaV;
				data = (float*) ((char*) data + stride);
			}
		}
		else {
			int n = vertices->VTable0x30();
			for (int i = 0; i < n; i++) {
				data[0] = data[0] + deltaU;
				data = (float*) ((char*) data + stride);
			}
		}

		vertices->VTable0x08(1);
	}
}

// Finds the segment of the path at the given distance from its start and the fraction along it.
// FUNCTION: LEGORACERS2 0x4cf1f0
void cWaterFall::GetEdgePosition(float p_distance, int* p_segment, float* p_fraction)
{
	if (p_distance < 0.0f) {
		p_distance = 0.0f;
	}

	if (p_distance > m_length) {
		p_distance = m_length;
	}

	float acc = 0.0f;
	int i = 1;
	for (; i < m_numPoints; i++) {
		acc = acc + m_points[i].m_dist;
		if (acc >= p_distance) {
			*p_segment = i - 1;
			float start = acc - m_points[i].m_dist;
			*p_fraction = (p_distance - start) / (acc - start);
			return;
		}
	}

	*p_segment = 0;
	*p_fraction = 0.0f;
}

// Plain 4-byte colour POD (matches PS2 cParticle::SetColour(cBGRA) without a user copy ctor,
// so VC6 loads m_color into eax without advancing the local-pass round-robin cursor).
struct sWaterFallColorPOD {
	unsigned char m_b;
	unsigned char m_g;
	unsigned char m_r;
	unsigned char m_a;
};

static inline void FUN_inline_SetWaterFallNodeColor(cParticle* p_node, sWaterFallColorPOD p_color)
{
	*(sWaterFallColorPOD*) &p_node->m_unk0x1c = p_color;
}

// Creates the particles that are missing: spray and droplets along the top edge of the fall.
// FUNCTION: LEGORACERS2 0x4cf2b0
void cWaterFall::CreateWaterSplashes()
{
	int segment;
	float fraction;
	int i;
	cParticle** slot;
	float position;
	float step;
	cParticle* node;
	Vector pos;
	float rate;

	position = 0.0f;
	i = 0;
	slot = m_spray;
	step = m_length / (float) (m_numSpray >> 1);
	for (; i < m_numSpray; i++, slot++) {
		if (*slot == 0) {
			node = g_unk0x67a318.GetParticle();
			*slot = node;
			if (node) {
				GetEdgePosition(position, &segment, &fraction);
				pos = m_points[segment + 1].m_pos;
				pos -= m_points[segment].m_pos;
				pos *= fraction;
				pos += m_points[segment].m_pos;
				node->m_unk0x20 = sUnk0x67a318Tex(m_texSmoke, sVec2(0.0f, 0.0f), sVec2(1.0f, 1.0f));
				node->m_unk0x10 = pos;
				node->FUN_0048b0c0(sColorBGRA(0, 0, 0, 0));
				node->m_unk0x4c = 0;
				rate = (1000.0f / g_unk0x579114) * 0.001f;
				cRandom* rnd = GetRandomWrapper();
				float random = rnd->m_float1.rand();
				*(int*) &node->m_unk0x50 = FUN_inline_FloatToInt((((random * rate) * 0.5f) + rate) * 65536.0f);
				float rise;
				if (i & 1) {
					rnd = GetRandomWrapper();
					random = rnd->m_float1.rand();
					rise = ((random + random) + 1.0f) * 0.04f; // match-only: paren layer = +1 temp (RNG imul order in loop 2)
				}
				else {
					rise = 0.0f;
				}
				*(float*) &node->m_unk0x54 = rise;
				*(float*) &node->m_unk0x54 = rise * m_desc.m_scale;
			}
		}
		if (i & 1) {
			position = step + position;
		}
	}

	position = 0.0f;
	i = 0;
	slot = m_drops;
	step = m_length / (float) m_numDrops;
	for (; i < m_numDrops; i++, slot++, position = step + position) {
		if (*slot == 0) {
			cParticle* node = g_unk0x67a318.GetParticle();
			*slot = node;
			if (node) {
				GetEdgePosition(position, &segment, &fraction);
				pos = m_points[segment + 1].m_pos;
				pos -= m_points[segment].m_pos;
				pos *= fraction;
				pos += m_points[segment].m_pos;
				node->m_unk0x20 = sUnk0x67a318Tex(m_texSmoke, sVec2(0.0f, 0.0f), sVec2(1.0f, 1.0f));
				node->m_unk0x10 = pos;
				FUN_inline_SetWaterFallNodeColor(node, *(sWaterFallColorPOD*) &m_color);
				cRandom* rnd = GetRandomWrapper();
				cRandomFloat* gen = &rnd->m_float1;
				float value = (gen->FUN_inline_Next() - 1.0f) * 65536.0f;
				*(int*) &node->m_unk0x4c = FUN_inline_FloatToInt(value);
				rate = (1000.0f / g_unk0x579114) * 0.0025f;
				rnd = GetRandomWrapper();
				float spin = ((((rnd->m_float1.FUN_inline_Next() - 1.0f) * rate) + rate) * 65536.0f) * (256.0f / (c_pi + c_pi));
				*(int*) &node->m_unk0x50 = FUN_inline_FloatToInt(spin);
				rnd = GetRandomWrapper();
				float r2 = rnd->m_float1.FUN_inline_Next();
				float size = (r2 - 1.0f) + (r2 - 1.0f) + 3.5f;
				*(float*) &node->m_unk0x54 = size;
			}
		}
	}
}

// Ages the spray and droplets: fades and grows them, lifts the spray.
// FUNCTION: LEGORACERS2 0x4cf740
void cWaterFall::UpdateWaterSplashes()
{
	sColorBGRA color;
	int i;
	cParticle** slot;
	for (i = 0, slot = m_spray; i < m_numSpray; i++, slot++) {
		cParticle* node = *slot;
		if (node) {
			node->m_unk0x4c += *(int*) &node->m_unk0x50;
			int age = node->m_unk0x4c;
			color = m_color;
			// match-only (reconstruction): flag form: the original jumps from the age test straight to the removal after the
			// update block (VC6 threads the constant flag away, LS13)
			int alive = 1;
			if (age < 0x8000) {
				color.FUN_inline_Scale((age * 0x1fe) >> 16);
			}
			else if (age >= 0x18000) {
				if (age >= 0x28000) {
					alive = 0;
				}
				else {
					color.FUN_inline_Scale(((0x28000 - age) * 0xff) >> 16);
				}
			}

			if (alive) {
				node->m_unk0x1c = *(unsigned int*) &color;
				float size = ((float) (((age >> 1) + 0x10000) * 3) * 1.52587890625e-05f) * m_desc.m_scale;
				node->m_unk0x38 = size;
				node->m_unk0x3c = size;
				node->m_unk0x10.m_y = *(float*) &node->m_unk0x54 + node->m_unk0x10.m_y;
			}
			else {
				g_unk0x67a318.FreeParticle(node);
				*slot = 0;
			}
		}
	}

	for (i = 0, slot = m_drops; i < m_numDrops; i++, slot++) {
		cParticle* node = *slot;
		if (node) {
			node->m_unk0x4c += *(int*) &node->m_unk0x50;
			// the phase shares the colour's slot in the original (one function-scope variable)
			*(int*) &color = node->m_unk0x4c;
			int index = (*(int*) &color >> 16) & 0xff;
			float size = (FUN_inline_SineTable()[index] + *(float*) &node->m_unk0x54) * m_desc.m_scale;
			node->m_unk0x38 = size;
			node->m_unk0x3c = size;
		}
	}
}


// match-only: duplicates cRandomFloat::FUN_inline_Next only to get the original's seed * mul operand order at this site.
// The next random value in [1, 2) of the shared generator (seed times multiplier, as camerarig.cpp's
// FUN_inline_RandomA).
static inline float FUN_inline_DropRand(cRandom* p_rnd)
{
	cRandomFloat* r = &p_rnd->m_float1;
	r->m_seed = r->m_seed * r->m_mul + r->m_add;
	unsigned int bits = (r->m_seed & r->m_mask) | *(unsigned int*) &r->m_scale;
	return *(float*) &bits;
}

// Creates the splash particles that are missing.
// FUNCTION: LEGORACERS2 0x4cf900
void cWaterFall::CreateWaterDrops()
{
	int i = 0;
	float segments = (float) (m_numPoints - 2);
	float scale = (m_desc.m_scale * 0.5f) + 0.5f;
	cParticle** slot = m_splash;
	if (0 < m_numSplash) {
		do {
			if (*slot == 0) {
				cParticle* node = g_unk0x67a318.GetParticle();
				*slot = node;
				if (node) {
					cRandom* rnd = GetRandomWrapper();
					float f = rnd->m_float1.rand() * segments;
					int segment = FUN_inline_FloatToInt(f);
					rnd = GetRandomWrapper();
					float r = rnd->m_float1.rand();
					Vector pos = m_points[segment + 1].m_pos;
					pos -= m_points[segment].m_pos;
					pos *= r;
					pos += m_points[segment].m_pos;
					Vector vel;
					rnd = GetRandomWrapper();
					r = rnd->m_float1.rand();
					float jx = r * 0.05f;
					vel.m_x = (jx - 0.025f) + m_points[segment].m_dir.m_x * 0.15f;
					rnd = GetRandomWrapper();
					r = rnd->m_float1.rand();
					vel.m_y = r * 0.25f + 0.2f;
					rnd = GetRandomWrapper();
					r = FUN_inline_DropRand(rnd);
					float jz = (r - 1.0f) * 0.05f;
					vel.m_z = (jz - 0.025f) + m_points[segment].m_dir.m_z * 0.15f;
					vel *= scale;
					node->m_unk0x20 = sUnk0x67a318Tex(m_texDrop, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
					node->m_unk0x10 = pos;
					node->m_unk0x00 = vel;
					FUN_inline_SetWaterFallNodeColor(node, *(sWaterFallColorPOD*) &m_color);
					node->m_unk0x34 = 0.005f;
					node->m_unk0x38 = 0.1f;
					node->m_unk0x3c = 0.1f;
					*(float*) &node->m_unk0x58[0] = pos.m_y;
				}
			}

			i++;
			slot++;
		} while (i < m_numSplash);
	}
}

// Moves the splash particles and frees the ones that have fallen back to where they started.
// FUNCTION: LEGORACERS2 0x4cfb80
void cWaterFall::UpdateWaterDrops()
{
	int i = 0;
	cParticle** slot = m_splash;
	if (0 < m_numSplash) {
		do {
			cParticle* node = *slot;
			if (node) {
				if (node->m_unk0x10.m_y < *(float*) &node->m_unk0x58[0]) {
					g_unk0x67a318.FreeParticle(node);
					*slot = 0;
				}
				else {
					node->m_unk0x10.m_x = node->m_unk0x10.m_x + node->m_unk0x00.m_x;
					node->m_unk0x10.m_y = node->m_unk0x00.m_y + node->m_unk0x10.m_y;
					node->m_unk0x10.m_z = node->m_unk0x00.m_z + node->m_unk0x10.m_z;
					node->m_unk0x00.m_y = node->m_unk0x00.m_y - 0.02f;
				}
			}

			i++;
			slot++;
		} while (i < m_numSplash);
	}
}

// FUNCTION: LEGORACERS2 0x4cfc00
void cWaterFall::Render()
{
	if (m_target) {
		float distance = gpCurrentCamera->GetZOrder(&m_centre);
		if (distance + m_radius > 0.1f) {
			if (!gpCurrentCamera->m_unk0x270[0].FUN_inline_IsVisibleXYZ(&m_centre, m_radius)) {
				return;
			}

			cObject* second = m_target2;
			int detail = 1;
			cRenderObject* instance = m_target->m_unk0x48;
			if (instance) {
				detail = ((cRenderer*) gpRenderer)->FUN_004bdf00(&instance->m_pos) - 2;
			}

			if (second) {
				int limit = ((cWaterSheet*) second)->GetZOrder();
				if (detail > limit - 1) {
					detail = limit - 1;
				}
			}

			if (detail < 0) {
				detail = 0;
			}

			cUnk0x549dfc* renderer = gpRenderer;
			((cRenderer*) renderer)->m_unk0x7c->VTable0x00(5, 0, (cRenderGroup*) this, detail);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4cfcf0
void cWaterFall::RenderDirectly(int p_a)
{
	g_renderer->VTable0x124(5);
	g_renderer->VTable0x144(m_texSmoke, 2, 1.0f, 1.0f);

	int i;
	cParticle** particle = m_drops;
	for (i = 0; i < m_numDrops; i++, particle++) {
		if (*particle) {
			g_renderer->VTable0x148(*particle);
		}
	}

	particle = m_spray;
	for (i = 0; i < m_numSpray; i++, particle++) {
		if (*particle) {
			g_renderer->VTable0x148(*particle);
		}
	}

	g_renderer->VTable0x144(m_texDrop, 2, 1.0f, 1.0f);
	particle = m_splash;
	for (i = 0; i < m_numSplash; i++, particle++) {
		if (*particle) {
			g_renderer->VTable0x148(*particle);
		}
	}

	g_renderer->VTable0x124(6);
}

// VTABLE: LEGORACERS2 0x536958
class cRegisterWaterFall : public cObjectFactory {
public:
	cRegisterWaterFall(const char* p_name) : cObjectFactory(p_name) {}
	// FUNCTION: LEGORACERS2 0x4cfe30
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cWaterFall(p_desc); }
};

// GLOBAL: LEGORACERS2 0x67b6d8
cRegisterWaterFall g_waterFallFactory = cRegisterWaterFall("cWaterFall");

// GLOBAL: LEGORACERS2 0x54aaa0
cObjectFactory* g_unk0x54aaa0 = &g_waterFallFactory;

// FUNCTION: LEGORACERS2 0x4cfe60
cSteamPoint::cSteamPoint(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	m_desc = *(sSteamPointDesc*) p_desc;
	FUN_inline_SetColor(&m_color, m_desc.m_color);
	m_color.m_a = 0xff;

	float scaled = m_desc.m_unk0x74;
	scaled *= 255.0f;
	m_color2 = m_color;
	unsigned int alpha = FUN_inline_ClampByte(FUN_inline_FloatToInt(scaled));
	m_color2.FUN_inline_Scale(alpha);

	m_numParticles = FUN_inline_FloatToInt(m_desc.m_unk0x68 * 16.0f);
	m_rate = m_desc.m_unk0x64 / ((float) (int) g_unk0x579140 * m_desc.m_unk0x54);

	m_unk0x138 = FUN_inline_FloatToInt((m_desc.m_unk0x54 * 0.2f) * 256.0f);
	m_unk0x13c = m_unk0x138 + FUN_inline_FloatToInt((m_desc.m_unk0x54 * 0.4f) * 256.0f);
	m_unk0x140 = m_unk0x13c + FUN_inline_FloatToInt((m_desc.m_unk0x54 * 0.4f) * 256.0f);
	m_unk0x144 = FUN_inline_FloatToInt((((1.0f / (m_desc.m_unk0x54 * 0.2f)) * 255.0f) * m_desc.m_unk0x74) * 256.0f);
	m_unk0x148 = FUN_inline_FloatToInt((((1.0f / (m_desc.m_unk0x54 * 0.4f)) * 255.0f) * m_desc.m_unk0x74) * 256.0f);

	m_velocity = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_velocity2 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	float half = m_desc.m_unk0x64 * 0.5f;
	m_centre = m_desc.m_pos;
	Vector edge = m_desc.m_pos;
	m_centre.m_y = half + m_centre.m_y;
	edge.m_x = (m_desc.m_unk0x58 * m_rate + ((edge.m_x + m_desc.m_unk0x60) + m_desc.m_unk0x5c)) * 1.25f;
	edge -= m_centre;
	float len = sqrt(edge.FUN_inline_LengthSqZyx());
	m_radius = len;

	if (m_desc.m_unk0x6c != 0.0f) {
		Quaternion* rot = &m_desc.m_rot;
		float rotW = rot->m_w;
		if (rotW == 1.0f && FUN_inline_WfAbs(-rot->m_x) <= 0.0001f && FUN_inline_WfAbs(-rot->m_y) <= 0.0001f &&
			FUN_inline_WfAbs(-rot->m_z) <= 0.0001f) {
			goto done;
		}

		Matrix matrix;
		matrix.FUN_004a4d30(rot);
		// The emission direction is the rotation's z axis (column 2).
		m_velocity.FUN_inline_Set(matrix.m_m[0][2], matrix.m_m[1][2], matrix.m_m[2][2]);
		m_velocity *= m_desc.m_unk0x6c;
		m_velocity2 = m_velocity;
	}

done:
	m_attached = 0;
}

// Bit fields of cObject::m_flags (0x4d02e0).
struct sSteamPointFlags {
	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
	unsigned int m_bit2 : 1;
	unsigned int m_bit3 : 1;
	unsigned int m_unk4 : 21;
	unsigned int m_changed : 1; // 0x2000000
};

// FUNCTION: LEGORACERS2 0x4d02e0
void cSteamPoint::InitialiseObject()
{
	cObject::InitialiseObject();
	m_texture = FUN_inline_EffectView()->LoadTexture("game data\\common\\effects\\common\\textures\\smoke1.tga", 0, -1, 1, 1);
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_particles = (cParticle**) mm->GetMemory(m_numParticles << 2, "Steam point particles");
	int i = 0;
	cParticle** particle = m_particles;
	for (; i < m_numParticles; i++, particle++) {
		*particle = 0;
	}

	String24 empty(g_unk0x553888);
	if (!m_desc.m_target.FUN_inline_Equals(&empty)) {
		cObject* object = FUN_004a37f0(&m_desc.m_target, 1, 0);
		m_attached = object->m_unk0x54;
	}

	unsigned int visible = m_desc.m_unk0x9c != 0;
	sSteamPointFlags& flags = (sSteamPointFlags&) m_flags;
	if (flags.m_bit3 != visible) {
		flags.m_bit3 = visible;
		if (flags.m_bit3 == 0) {
			flags.m_changed = 1;
		}
	}

	visible = m_desc.m_unk0x9c != 0;
	if (flags.m_bit2 != visible) {
		flags.m_bit2 = visible;
	}
}

// FUNCTION: LEGORACERS2 0x4d0400
void cSteamPoint::ShutDownObject()
{
	int i = 0;
	cParticle** particle = m_particles;
	if (0 < m_numParticles) {
		do {
			g_unk0x67a318.FreeParticle(*particle);
			*particle = 0;
			i++;
			particle++;
		} while (i < m_numParticles);
	}

	m_numParticles = 0;
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->Free(m_particles);
	m_particles = 0;
	FUN_inline_EffectView()->UnloadTexture(m_texture, 1);
	cObject::ShutDownObject();
}

// Float sine / cosine: the original multiplies the fresh fsin / fcos result in place (matching_rules X19).
static inline float TrigSin(float p_x)
{
	return (float) sin(p_x);
}

static inline float TrigCos(float p_x)
{
	return (float) cos(p_x);
}

// FUNCTION: LEGORACERS2 0x4d0480
int cSteamPoint::UpdateObject(float p_time)
{
	unsigned int moving;
	if (m_desc.m_unk0x6c == 0.0f) {
		moving = 0;
	}
	else {
		moving = 1;
	}
	if (m_attached) {
		UpdatePosAndOri();
	}

	int i = 0;
	cParticle** slot = m_particles;
	if (0 < m_numParticles) {
		do {
			cParticle** current = slot;
			if (*slot == 0) {
				cParticle* node = g_unk0x67a318.GetParticle();
				*current = node;
				if (node) {
					Vector pos = m_desc.m_pos;
					cRandom* random = GetRandomWrapper();
					float twoPi = c_pi + c_pi;
					float angle = random->m_float1.rand() * twoPi;
					cRandom* random2 = GetRandomWrapper();
					float radius = m_desc.m_unk0x60;
					float distance = random2->m_float1.rand() * radius;
					node->m_unk0x20 = sUnk0x67a318Tex(m_texture, sVec2(0.0f, 0.0f), sVec2(1.0f, 1.0f));
					pos.m_x = TrigSin(angle) * distance + pos.m_x;
					pos.m_z = TrigCos(angle) * distance + pos.m_z;
					node->m_unk0x10 = pos;
					node->m_unk0x00 = m_velocity;
					node->FUN_0048b0c0(sColorBGRA(0, 0, 0, 0));
					float rate = (1000.0f / g_unk0x579114) * 0.001f;
					cRandomFloat* rng2 = &GetRandomWrapper()->m_float1;
					*(float*) &node->m_unk0x50 = (((rng2->FUN_inline_Next() - 1.0f) * rate) * 0.25f) + rate;
					node->m_unk0x4c = 0;
					cRandom* random3 = GetRandomWrapper();
					float half = m_rate * 0.5f;
					float r2 = random3->m_float1.FUN_inline_Next() - 1.0f;
					float base = m_rate;
					*(float*) &node->m_unk0x54 = base * 0.75f + r2 * half;
					*(float*) &node->m_unk0x50 = ((((distance / m_desc.m_unk0x60) * 0.5f) + 0.5f) * *(float*) &node->m_unk0x50);
					current = slot;
				}
			}

			cParticle* node = *slot;
			if (node) {
				float age = *(float*) &node->m_unk0x50 + *(float*) &node->m_unk0x4c;
				*(float*) &node->m_unk0x4c = age;
				float size = age * m_desc.m_unk0x58 + m_desc.m_unk0x5c;
				int index = FUN_inline_FloatToInt(age * 256.0f);
				sColorBGRA color;
				if (index < m_unk0x138) {
					color = m_color;
					color.FUN_inline_Scale((m_unk0x144 * index) >> 16);
				}
				else if (index < m_unk0x13c) {
					color = m_color2;
				}
				else if (index < m_unk0x140) {
					color = m_color;
					color.FUN_inline_Scale(((m_unk0x140 - index) * m_unk0x148) >> 16);
				}

				if (!(*(unsigned int*) &size & 0x80000000) && index < m_unk0x140) {
					if (moving == 1) {
						node->m_unk0x10.m_x = node->m_unk0x10.m_x + node->m_unk0x00.m_x;
						node->m_unk0x10.m_y = node->m_unk0x00.m_y + node->m_unk0x10.m_y;
						node->m_unk0x10.m_z = node->m_unk0x00.m_z + node->m_unk0x10.m_z;
					}

					node->m_unk0x1c = *(unsigned int*) &color;
					node->m_unk0x38 = size;
					node->m_unk0x3c = size;
					int spin = FUN_inline_FloatToInt((m_desc.m_unk0x70 * *(float*) &node->m_unk0x4c) * (256.0f / (c_pi + c_pi)));
					node->m_unk0x40 = spin & 0xff;
					node->m_unk0x10.m_y = *(float*) &node->m_unk0x54 + node->m_unk0x10.m_y;
				}
				else {
					g_unk0x67a318.FreeParticle(node);
					*slot = 0;
				}
			}

			i++;
			slot = slot + 1;
		} while (i < m_numParticles);
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4d0890
void cSteamPoint::Render()
{
	if (gpCurrentCamera->GetZOrder(&m_centre) + m_radius > 0.1f) {
		if (!gpCurrentCamera->m_unk0x270[0].FUN_inline_IsVisible(&m_centre, m_radius)) {
			return;
		}

		int detail = ((cRenderer*) gpRenderer)->FUN_004bdf00(&m_desc.m_pos);
		cRenderer* renderer = g_renderer;
		renderer->m_unk0x7c->VTable0x00(5, 0, (cRenderGroup*) this, detail);
	}
}

// FUNCTION: LEGORACERS2 0x4d0940
void cSteamPoint::RenderDirectly(int p_a)
{
	g_renderer->VTable0x124(5);
	g_renderer->VTable0x144(m_texture, 2, 1.0f, 1.0f);
	cParticle** particle = m_particles;
	int i = 0;
	if (0 < m_numParticles) {
		do {
			if (*particle) {
				g_renderer->VTable0x148(*particle);
			}

			i++;
			particle++;
		} while (i < m_numParticles);
	}

	g_renderer->VTable0x124(6);
}

// Attaches the point to the physics part of another object, at an offset.
// FUNCTION: LEGORACERS2 0x4d09d0
void cSteamPoint::AttachToObject(cUnk0x54* p_object, const Vector* p_offset)
{
	m_attached = p_object;
	m_desc.m_offset = *p_offset;
}

// Moves the point and its velocity with the attached object.
// FUNCTION: LEGORACERS2 0x4d0a00
void cSteamPoint::UpdatePosAndOri()
{
	Vector* pos = &m_desc.m_pos;
	Quaternion* rot = m_attached->GetRot();
	*pos = m_desc.m_offset;
	Matrix matrix;
	matrix.FUN_004a4d30(rot);
	pos->FUN_004a4e00(matrix);
	Vector* attachedPos = m_attached->GetPos();
	pos->m_x = attachedPos->m_x + pos->m_x;
	pos->m_y = attachedPos->m_y + pos->m_y;
	pos->m_z = attachedPos->m_z + pos->m_z;
	m_centre = *pos;
	Vector* velocity = &m_velocity;
	*velocity = m_velocity2;
	matrix.FUN_004a4d30(rot);
	velocity->FUN_004a4e00(matrix);
	*velocity *= m_desc.m_unk0x6c;
}

// VTABLE: LEGORACERS2 0x5369bc
class cRegisterSteamPoint : public cObjectFactory {
public:
	cRegisterSteamPoint(const char* p_name) : cObjectFactory(p_name) {}
	// FUNCTION: LEGORACERS2 0x4d0b10
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cSteamPoint(p_desc); }
};

// GLOBAL: LEGORACERS2 0x67b6b8
cRegisterSteamPoint g_steamPointFactory = cRegisterSteamPoint("cSteamPoint");

