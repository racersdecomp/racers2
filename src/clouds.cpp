// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x5329a0
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "clouds.h"

#include "maths.h"

#include <math.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x46a920/0x46a930, DOUBLE_PI at 0x57165c) and
// the factory object's initialiser (0x46b290/0x46b2a0).

// FUNCTION: LEGORACERS2 0x46a940
cClouds::cClouds(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_desc(sObjectFlags(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), String24("NoName"), String24(g_unk0x553888)),
	  m_clouds(0), m_tex0(-1), m_tex1(-1)
{
	float scale = 1.0f;
	m_desc = *(sCloudsDesc*) p_desc;
	int detail = ((sRendererDetail*) gpRenderer)->m_detail;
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

// A random value in [0, p_max). The dist draw has no `(hi - lo)` subtraction in the original: with the
// two-bound helper the product's operands sort the other way (extra fxch).
inline float FUN_inline_CloudRandMax(float p_max, cRandom* p_rnd)
{
	return p_rnd->m_float1.FUN_inline_Next01() * p_max;
}

// FUNCTION: LEGORACERS2 0x46aab0
void cClouds::InitialiseObject()
{
	cRandom* rnd = GetRandomWrapper();
	float twoPi = c_pi * 2.0f;
	float angle0 = rnd->m_float1.rand() * twoPi;
	float a0 = angle0; // match-only
	float w = m_desc.m_unk0x58;
	float h = m_desc.m_unk0x5c;
	float minW = m_desc.m_unk0x58 - m_desc.m_unk0x58 * 0.125f;
	float minH = m_desc.m_unk0x5c - m_desc.m_unk0x5c * 0.125f;
	cObject::InitialiseObject();
	if (m_desc.m_tex[0].m_name[0]) {
		m_tex0 = g_renderer->LoadTexture(m_desc.m_tex[0].m_name, 0, -1, 1, 1);
	}

	if (m_desc.m_tex[1].m_name[0]) {
		m_tex1 = g_renderer->LoadTexture(m_desc.m_tex[1].m_name, 0, -1, 1, 1);
	}

	m_clouds = new sCloud[m_total];
	sCloud* cloud = m_clouds;
	for (int layer = 0; layer < 3; layer++) {
		cRandom* layerRnd = GetRandomWrapper();
		float spread = c_pi * 0.35f;
		float r = layerRnd->m_float1.rand();
		float angle = r * spread + a0;
		float sine = (float) sin(angle);
		float cosine = (float) cos(angle);
		for (int i = 0; i < m_desc.m_counts[layer]; i++, cloud++) {
			// match-only DOUBLE-PAREN (likely a macro around the scale): the layers are 4 fp-pseudo entries that
			// put the 81-entry scheduler window cut where the original has it (SCHED-WINDOW-81, pos-z draw);
			// 4 more temps keep every generator imul key (temp ids count mod 4).
			float dist = FUN_inline_CloudRandMax(((((m_desc.m_unk0x40[layer] * 0.25f)))), GetRandomWrapper()) - 0.125f + m_desc.m_unk0x40[layer];
			Vector vel(dist * sine, 0.0f, dist * cosine);
			// IMUL-OPERAND-ORDER (generator imul operand order of the five draws): the paren layers on halfWidth
			// (match-only DOUBLE-PAREN, 2 layers since maths.h Vector ctors (hdm1): temps before the halfHeight draw) and the named locals halfWidth, mesh,
			// flags, white, tex (user ids, which move the inline-symbol ids) give the original's order.
			float halfWidth = ((((sCloudRandomFloat*) &GetRandomWrapper()->m_float1)->FUN_inline_Range(minW, w)));
			cloud->m_halfWidth = halfWidth;
			cloud->m_halfHeight = ((sCloudRandomFloat*) &GetRandomWrapper()->m_float1)->FUN_inline_Range(minH, h);
			cloud->m_pos = FUN_inline_Vec3(FUN_inline_CloudRand2(GetRandomWrapper(), -m_desc.m_extent, m_desc.m_extent),
				m_desc.m_heights[layer],
				FUN_inline_CloudRand(-m_desc.m_extent, m_desc.m_extent, GetRandomWrapper()));
			cloud->m_vel = vel;
			cloud->m_alpha = m_desc.m_alphas[layer];
			sCloudMesh* mesh = &cloud->m_mesh;
			int flags = m_desc.m_unk0x170 ? 6 : 2;
			mesh->m_flags = flags;
			// The loop pointer the original keeps is &verts[1].m_color: VC6 anchors it at the
			// second use of a pointer local.
			sCloudVertex* verts = mesh->m_verts;
			unsigned int white = 0xffffffff;
			verts[0].m_color = white;
			verts[1].m_color = white;
			verts[2].m_color = white;
			verts[3].m_color = white;
			int tex = (i & 1) ? m_tex0 : m_tex1;
			mesh->m_texture = tex;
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
void cClouds::ShutDownObject()
{
	if (m_clouds) {
		delete m_clouds;
	}

	m_clouds = 0;
	g_renderer->UnloadTexture(m_tex1, 1);
	g_renderer->UnloadTexture(m_tex0, 1);
	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x46af00
int cClouds::UpdateObject(float p_time)
{
	float twice = m_desc.m_extent + m_desc.m_extent;
	sCloud* cloud = m_clouds;
	for (int i = 0; i < m_total; i++) {
		cloud[i].m_pos += cloud[i].m_vel;
		if (-m_desc.m_extent > cloud[i].m_pos.m_x) {
			cloud[i].m_pos.m_x = twice + cloud[i].m_pos.m_x;
		} else if (cloud[i].m_pos.m_x > m_desc.m_extent) {
			cloud[i].m_pos.m_x = cloud[i].m_pos.m_x - twice;
		}

		if (-m_desc.m_extent > cloud[i].m_pos.m_z) {
			cloud[i].m_pos.m_z = twice + cloud[i].m_pos.m_z;
		} else if (cloud[i].m_pos.m_z > m_desc.m_extent) {
			cloud[i].m_pos.m_z = cloud[i].m_pos.m_z - twice;
		}
	}

	return 0;
}

// A rotation built in place from a vector part and w (file-local: the original stores straight into the object).
struct sCloudQuat : public Quaternion {
	sCloudQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

// FUNCTION: LEGORACERS2 0x46afd0
void cClouds::Render()
{
	float larger = max(m_desc.m_unk0x58, m_desc.m_unk0x5c);
	float span = m_desc.m_extent - larger;
	float rangeSq = span * span;
	Vector pos;
	pos.m_z = 0.0f;
	pos.m_y = 0.0f;
	pos.m_x = 0.0f;
	sCloudQuat rot(pos, 1.0f);
	pos.m_x = 0.0f;
	pos.m_y = 0.0f;
	pos.m_z = 0.0f;
	float k = -(1.0f / (span * 15.0f));
	g_renderer->VTable0x2c(&rot, &pos);
	int i = 0;
	sCloud* cloud = m_clouds;
	for (; i < m_total; i++, cloud++) {
		Vector d;
		d.m_x = cloud->m_pos.m_x - FUN_inline_CameraPos()->m_x;
		d.m_z = cloud->m_pos.m_z - FUN_inline_CameraPos()->m_z;
		float distSq = d.m_z * d.m_z + d.m_x * d.m_x;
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
				sCloudVertex* verts = cloud->m_mesh.m_verts;
				verts[0].m_color = color;
				verts[1].m_color = color;
				verts[2].m_color = color;
				verts[3].m_color = color;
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
					float dx = vx; // match-only (deep11, ilsolve E13 copy): one more x87 value pseudo
					float vz = cloud->m_mesh.m_verts[v].m_pos.m_z - FUN_inline_CameraPos()->m_z;
					cloud->m_mesh.m_verts[v].m_pos.m_y = vz * vz * k + dx * dx * k + cloud->m_pos.m_y;
				}

				int light = g_renderer->FUN_004bdf00(&cloud->m_pos);
				((cCloudRenderer*) g_renderer->m_unk0x7c)->VTable0x00(3, 0, &cloud->m_mesh, light);
			}
		}
	}
}

// GLOBAL: LEGORACERS2 0x571640
cRegisterClouds g_cloudsFactory = cRegisterClouds("cClouds");

// GLOBAL: LEGORACERS2 0x546fb8
cObjectFactory* g_unk0x546fb8 = &g_cloudsFactory;

