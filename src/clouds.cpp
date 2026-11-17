#include "clouds.h"

#include "maths.h"

#include <math.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x46a920/0x46a930, g_twoPi at 0x57165c) and
// the factory object's initialiser (0x46b290/0x46b2a0).

// FUNCTION: LEGORACERS2 0x46a940
cClouds::cClouds(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_desc(sObjectFlags(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), sName24("NoName"), sName24(g_unk0x553888)),
	  m_clouds(0), m_tex0(-1), m_tex1(-1)
{
	float scale = 1.0f;
	m_desc = *(sCloudsDesc*) p_desc;
	int detail = ((sRendererDetail*) g_unk0x549dfc)->m_detail;
	if (detail < 8) {
		scale = 1.0f - (float) (8 - detail) * 0.1f;
	}

	m_total = 0;
	for (int i = 0; i < 3; i++) {
		int n = FUN_inline_FloatToInt((float) m_desc.m_counts[i] * scale);
		m_desc.m_counts[i] = n;
		m_total += n;
	}
}

// SYNTHETIC: LEGORACERS2 0x46aa80
// cClouds::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x46aaa0
cClouds::~cClouds()
{
}

// This unit's pi, in .rdata (maths.h g_pi as emitted here); match-only name so reccmp pairs it.
// GLOBAL: LEGORACERS2 0x5329a0
static const float c_pi = 3.1415927f;

// A random value in [p_lo, p_hi). The original calls the generator getter BEFORE it evaluates the
// bounds at every site of 0x46aab0; one helper signature does not reproduce that at every site
// (VC6 evaluates the last argument first at statement level and for the last argument of an
// outer call, the first argument first for the first argument of an outer call), so there are
// two parameter orders. match-only: the original's single form is unknown.
inline float FUN_inline_CloudRand(float p_lo, float p_hi, cRandom* p_rnd)
{
	return p_rnd->m_float1.FUN_inline_Next01() * (p_hi - p_lo) + p_lo;
}

// A value in [p_lo, p_hi) as a member of the generator. File-local view of cRandomFloat: a new
// member declared in random.h flips a file-context tie (G10) in minifig.cpp 0x450e70.
// match-only: the view type and the casts at its two call sites
struct sCloudRandomFloat : cRandomFloat {
	float FUN_inline_Range(float p_lo, float p_hi) { return FUN_inline_Next01() * (p_hi - p_lo) + p_lo; }
};

// match-only: see FUN_inline_CloudRand
inline float FUN_inline_CloudRand2(cRandom* p_rnd, float p_lo, float p_hi)
{
	return p_rnd->m_float1.FUN_inline_Next01() * (p_hi - p_lo) + p_lo;
}

// FUNCTION: LEGORACERS2 0x46aab0
void cClouds::FUN_004a2f10()
{
	cRandom* rnd = FUN_004b99b0();
	float twoPi = c_pi * 2.0f;
	float angle0 = rnd->m_float1.FUN_0043bcb0() * twoPi;
	float w = m_desc.m_unk0x58;
	float h = m_desc.m_unk0x5c;
	float minW = m_desc.m_unk0x58 - m_desc.m_unk0x58 * 0.125f;
	float minH = m_desc.m_unk0x5c - m_desc.m_unk0x5c * 0.125f;
	cObject::FUN_004a2f10();
	if (m_desc.m_tex[0].m_name[0]) {
		m_tex0 = g_renderer->FUN_004c0b70(m_desc.m_tex[0].m_name, 0, -1, 1, 1);
	}

	if (m_desc.m_tex[1].m_name[0]) {
		m_tex1 = g_renderer->FUN_004c0b70(m_desc.m_tex[1].m_name, 0, -1, 1, 1);
	}

	m_clouds = new sCloud[m_total];
	sCloud* cloud = m_clouds;
	for (int layer = 0; layer < 3; layer++) {
		cRandom* layerRnd = FUN_004b99b0();
		float spread = c_pi * 0.35f;
		float angle = layerRnd->m_float1.FUN_0043bcb0() * spread + angle0;
		float sine = (float) sin(angle);
		float cosine = (float) cos(angle);
		for (int i = 0; i < m_desc.m_counts[layer]; i++, cloud++) {
			float dist = FUN_inline_CloudRand(0.0f, m_desc.m_unk0x40[layer] * 0.25f, FUN_004b99b0()) - 0.125f + m_desc.m_unk0x40[layer];
			sVec3 vel = FUN_inline_Vec3(dist * sine, 0.0f, dist * cosine);
			cloud->m_halfWidth = ((sCloudRandomFloat*) &FUN_004b99b0()->m_float1)->FUN_inline_Range(minW, w);
			cloud->m_halfHeight = ((sCloudRandomFloat*) &FUN_004b99b0()->m_float1)->FUN_inline_Range(minH, h);
			cloud->m_pos = FUN_inline_Vec3(FUN_inline_CloudRand2(FUN_004b99b0(), -m_desc.m_extent, m_desc.m_extent),
				m_desc.m_heights[layer],
				FUN_inline_CloudRand(-m_desc.m_extent, m_desc.m_extent, FUN_004b99b0()));
			cloud->m_vel = vel;
			cloud->m_alpha = m_desc.m_alphas[layer];
			cloud->m_mesh.m_flags = m_desc.m_unk0x170 ? 6 : 2;
			// The loop pointer the original keeps is &verts[1].m_color: VC6 anchors it at the
			// second use of a pointer local.
			sCloudVertex* verts = cloud->m_mesh.m_verts;
			verts[0].m_color = 0xffffffff;
			verts[1].m_color = 0xffffffff;
			verts[2].m_color = 0xffffffff;
			verts[3].m_color = 0xffffffff;
			cloud->m_mesh.m_texture = (i & 1) ? m_tex0 : m_tex1;
			verts[0].m_uv[0].m_x = 0.0f;
			verts[1].m_uv[0].m_x = 1.0f;
			verts[2].m_uv[0].m_x = 0.0f;
			verts[3].m_uv[0].m_x = 1.0f;
			verts[0].m_uv[0].m_y = 0.0f;
			verts[1].m_uv[0].m_y = 0.0f;
			verts[2].m_uv[0].m_y = 1.0f;
			verts[3].m_uv[0].m_y = 1.0f;
		}
	}
}

// FUNCTION: LEGORACERS2 0x46ae60
sCloudMesh::sCloudMesh() : m_unk0x00(2), m_unk0x08(0)
{
}

// FUNCTION: LEGORACERS2 0x46aea0
void cClouds::FUN_004a2fe0()
{
	if (m_clouds) {
		delete m_clouds;
	}

	m_clouds = 0;
	g_renderer->FUN_004c0ee0(m_tex1, 1);
	g_renderer->FUN_004c0ee0(m_tex0, 1);
	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x46af00
int cClouds::VTable0x18(float p_time)
{
	float twice = m_desc.m_extent + m_desc.m_extent;
	sVec3* pos = &m_clouds->m_pos;
	int i = 0;
	if (m_total > 0) {
		do {
			sVec3* vel = pos + 1;
			pos->m_x = vel->m_x + pos->m_x;
			pos->m_y = vel->m_y + pos->m_y;
			pos->m_z = vel->m_z + pos->m_z;
			if (-m_desc.m_extent > pos->m_x) {
				pos->m_x = twice + pos->m_x;
			} else if (pos->m_x > m_desc.m_extent) {
				pos->m_x = pos->m_x - twice;
			}

			if (-m_desc.m_extent > pos->m_z) {
				pos->m_z = twice + pos->m_z;
			} else if (pos->m_z > m_desc.m_extent) {
				pos->m_z = pos->m_z - twice;
			}

			i++;
			pos = (sVec3*) ((char*) pos + sizeof(sCloud));
		} while (i < m_total);
	}

	return 0;
}

// A rotation built in place from a vector part and w (file-local: the original stores straight into the object).
struct sCloudQuat : public sQuat {
	sCloudQuat(const sVec3& p_v, float p_w)
	{
		m_z = p_v.m_z;
		m_y = p_v.m_y;
		m_x = p_v.m_x;
		m_w = p_w;
	}
};

// FUNCTION: LEGORACERS2 0x46afd0
void cClouds::FUN_004aa790()
{
	float larger = max(m_desc.m_unk0x58, m_desc.m_unk0x5c);
	float span = m_desc.m_extent - larger;
	float rangeSq = span * span;
	sVec3 pos;
	pos.m_z = 0.0f;
	pos.m_y = 0.0f;
	pos.m_x = 0.0f;
	sCloudQuat rot(pos, 1.0f);
	pos.m_x = 0.0f;
	pos.m_y = 0.0f;
	pos.m_z = 0.0f;
	float k = -(1.0f / (span * 15.0f));
	g_renderer->VTable0x2c(&rot, &pos);
	sCloud* cloud = m_clouds;
	for (int i = 0; i < m_total; i++, cloud++) {
		float dx = cloud->m_pos.m_x - FUN_inline_CameraPos()->m_x;
		float dz = cloud->m_pos.m_z - FUN_inline_CameraPos()->m_z;
		float distSq = dz * dz + dx * dx;
		if (distSq < rangeSq) {
			float alpha = (1.0f - (1.0f / rangeSq) * distSq) * 350.0f;
			float height = max(cloud->m_pos.m_y - FUN_inline_CameraPos()->m_y, 0.0f);
			if (height < 100.0f) {
				float cap = (height * 0.02f) * 175.0f;
				if (alpha > cap) {
					alpha = cap;
				}
			}

			if (alpha > 255.0f) {
				alpha = 255.0f;
			}

			alpha = alpha * cloud->m_alpha;
			if (alpha > 0.0f) {
				int a = FUN_inline_FloatToInt(alpha);
				unsigned int color = (a << 8 | a) << 8 | a;
				cloud->m_mesh.m_verts[0].m_color = color;
				cloud->m_mesh.m_verts[1].m_color = color;
				cloud->m_mesh.m_verts[2].m_color = color;
				cloud->m_mesh.m_verts[3].m_color = color;
				cloud->m_mesh.m_verts[0].m_pos.m_x = cloud->m_pos.m_x - cloud->m_halfWidth;
				cloud->m_mesh.m_verts[1].m_pos.m_x = cloud->m_halfWidth + cloud->m_pos.m_x;
				cloud->m_mesh.m_verts[2].m_pos.m_x = cloud->m_pos.m_x - cloud->m_halfWidth;
				cloud->m_mesh.m_verts[3].m_pos.m_x = cloud->m_halfWidth + cloud->m_pos.m_x;
				cloud->m_mesh.m_verts[0].m_pos.m_z = cloud->m_pos.m_z - cloud->m_halfHeight;
				cloud->m_mesh.m_verts[1].m_pos.m_z = cloud->m_pos.m_z - cloud->m_halfHeight;
				cloud->m_mesh.m_verts[2].m_pos.m_z = cloud->m_pos.m_z + cloud->m_halfHeight;
				cloud->m_mesh.m_verts[3].m_pos.m_z = cloud->m_pos.m_z + cloud->m_halfHeight;
				for (int v = 0; v < 4; v++) {
					float vx = cloud->m_mesh.m_verts[v].m_pos.m_x - FUN_inline_CameraPos()->m_x;
					float vz = cloud->m_mesh.m_verts[v].m_pos.m_z - FUN_inline_CameraPos()->m_z;
					cloud->m_mesh.m_verts[v].m_pos.m_y = vz * vz * k + vx * vx * k + cloud->m_pos.m_y;
				}

				int light = g_renderer->FUN_004bdf00(&cloud->m_pos);
				((cCloudRenderer*) g_renderer->m_unk0x7c)->VTable0x00(3, 0, &cloud->m_mesh, light);
			}
		}
	}
}

// GLOBAL: LEGORACERS2 0x571640
cCloudsFactory g_cloudsFactory = cCloudsFactory("cClouds");

// GLOBAL: LEGORACERS2 0x546fb8
cObjectFactory* g_unk0x546fb8 = &g_cloudsFactory;

// FUNCTION: LEGORACERS2 0x46b2c0
cObject* cCloudsFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cClouds(p_desc);
}

// SYNTHETIC: LEGORACERS2 0x46aa80
// cClouds::`scalar deleting destructor'
