#include "speedconv.h"
#include "clouds.h"
#include "renderer.h"
#include "random.h"

#include "maths.h"
#include "mathmacros.h"

#include <math.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x46a920/0x46a930, DOUBLE_PI at 0x57165c) and
// the factory object's initialiser (0x46b290/0x46b2a0).

// match-only INLINE-PAD: stands in for missing real inline sites (R3, plan_1213b; census sco14).
static inline void FUN_inline_PadSites() {}

// FUNCTION: LEGORACERS2 0x46a940
cClouds::cClouds(sObjectDesc* p_desc)
	: cObject(tGeneral, p_desc, 0), m_clouds(0), m_tex0(-1), m_tex1(-1)
{
	float scale = 1.0f;
	m_desc = *(sCloudsDesc*) p_desc;
	int detail = cRenderer::Instance()->m_qualityLevel;
	if (detail < 8) {
		scale = 1.0f - (float) (8 - detail) * 0.1f;
	}

	m_total = 0;
	for (int i = 0; i < 3; i++) {
		int n = FloatToInt((float) m_desc.m_counts[i] * scale);
		m_desc.m_counts[i] = n;
		m_total += n;
	}
	// The renderer read goes through the header accessor cRenderer::Instance() (one real top-level site, op123).
	// The original still has >= 2 more top-level inline sites after the description (c2 inltrace: the
	// sCloudsDesc share must fall below cObjectControl's 204 IL; k=1 -> 60.57). PS2 0x2f5290 shows no
	// statement for them (layout = ours: only m_tex[2] has a construct loop), so they stay pads.
	FUN_inline_PadSites(); FUN_inline_PadSites(); // match-only INLINE-PAD x2 (k >= 2 measured, op123)
}

// SYNTHETIC: LEGORACERS2 0x46aa80
// cClouds::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x46aaa0
cClouds::~cClouds()
{
}


// FUNCTION: LEGORACERS2 0x46aab0
void cClouds::InitialiseObject()
{
	cRandom* rnd = cRandom::GetRandomWrapper();
	float twoPi = g_pi * 2.0f;
	float angle0 = rnd->m_float1.rand() * twoPi;
	float w = m_desc.m_unk0x58;
	float h = m_desc.m_unk0x5c;
	float minW = m_desc.m_unk0x58 - m_desc.m_unk0x58 * 0.125f;
	float minH = m_desc.m_unk0x5c - m_desc.m_unk0x5c * 0.125f;
	cObject::InitialiseObject();
	if (m_desc.m_tex[0].m_name[0]) {
		m_tex0 = cRenderer::Instance()->LoadTexture(m_desc.m_tex[0].m_name, 0, -1, 1, 1);
	}

	if (m_desc.m_tex[1].m_name[0]) {
		m_tex1 = cRenderer::Instance()->LoadTexture(m_desc.m_tex[1].m_name, 0, -1, 1, 1);
	}

	m_clouds = new sCloud[m_total];
	sCloud* cloud = m_clouds;
	for (int layer = 0; layer < 3; layer++) {
		cRandom* layerRnd = cRandom::GetRandomWrapper();
		float spread = g_pi * 0.35f;
		float r = layerRnd->m_float1.rand();
		float sine = (float) sin((r * spread + angle0));
		float cosine = (float) cos((r * spread + angle0));
		for (int i = 0; i < m_desc.m_counts[layer]; i++, cloud++) {
			float dist = FUN_inline_NonCriticalScaled((((m_desc.m_unk0x40[layer] * 0.25f))), cRandom::GetRandomWrapper()) - 0.125f + m_desc.m_unk0x40[layer]; // match-only DOUBLE-PAREN: likely RANDMAX / RANGE argument macro (cln1: through the header random helper). op59: PS2 = same ops (0.25*m40 before the wrapper call, (scaled - 0.125) + m40); the 3 layers are window entries; named scale/jitter forms 74-96, so not identified
			Vector vel(dist * sine, 0.0f, dist * cosine);
			float halfWidth = RAND_RANGE(minW, w);
			cloud->m_halfWidth = halfWidth;
			cloud->m_halfHeight = FUN_inline_NonCriticalRange(minH, h);
			cloud->m_pos = Vector(FUN_inline_NonCriticalRange(-m_desc.m_extent, m_desc.m_extent),
				m_desc.m_heights[layer],
				FUN_inline_NonCriticalRange(-m_desc.m_extent, m_desc.m_extent));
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
			float u0 = 0.0f, u1 = 1.0f, v0 = 0.0f, v1 = 1.0f; // UNSURE: named UV rect; also sets the RNG operand order
			verts[0].m_uv[0].m_x = u0;
			verts[1].m_uv[0].m_x = u1;
			verts[2].m_uv[0].m_x = u0;
			verts[3].m_uv[0].m_x = u1;
			verts[0].m_uv[0].m_y = v0;
			verts[1].m_uv[0].m_y = v0;
			verts[2].m_uv[0].m_y = v1;
			verts[3].m_uv[0].m_y = v1;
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
	cRenderer::Instance()->UnloadTexture(m_tex1, 1);
	cRenderer::Instance()->UnloadTexture(m_tex0, 1);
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

// FUNCTION: LEGORACERS2 0x46afd0
void cClouds::Render()
{
	float larger = max(m_desc.m_unk0x58, m_desc.m_unk0x5c);
	float span = m_desc.m_extent - larger;
	float rangeSq = span * span;
	Quaternion rot(Vector(0.0f, 0.0f, 0.0f), 1.0f);
	Vector pos;
	pos.m_x = 0.0f;
	pos.m_y = 0.0f;
	pos.m_z = 0.0f;
	float k = -(1.0f / (span * 15.0f));
	cRenderer::Instance()->SetWorldMatrix(&rot, &pos);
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
				int a = FloatToInt(alpha);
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
					float vz = cloud->m_mesh.m_verts[v].m_pos.m_z - FUN_inline_CameraPos()->m_z;
					cloud->m_mesh.m_verts[v].m_pos.m_y = vz * vz * k + vx * vx * k + cloud->m_pos.m_y;
				}

				int light = cRenderer::Instance()->GetZOrder(&cloud->m_pos);
				cRenderGroupCache* cloudRenderer = cRenderer::Instance()->m_caches[0];
				cloudRenderer->Add(tPolygon, 0, &cloud->m_mesh, light);
			}
		}
	}
}

// GLOBAL: LEGORACERS2 0x571640
cRegisterClouds g_cloudsFactory = cRegisterClouds("cClouds");

// GLOBAL: LEGORACERS2 0x546fb8
cObjectFactory* g_unk0x546fb8 = &g_cloudsFactory;

