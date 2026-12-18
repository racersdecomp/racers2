#include "speedconv.h"
#include "clouds.h"
#include "renderer.h"
#include "random.h"

#include "maths.h"
#include "mathmacros.h"

#include <math.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x46a920/0x46a930, DOUBLE_PI at 0x57165c) and
// the factory object's initialiser (0x46b290/0x46b2a0).

// match-only INLINE-PAD: stands in for missing real inline sites.
static inline void FUN_inline_PadSites() {}

// FUNCTION: LEGORACERS2 0x46a940
cClouds::cClouds(sInitClouds* p_desc)
	: cObject(tGeneral, p_desc, 0), m_pClouds(0), m_Tex0(-1), m_Tex1(-1)
{
	float scale = 1.0f;
	m_Desc = *p_desc;
	int detail = cRenderer::Instance()->QualityLevel;
	if (detail < 8) {
		scale = 1.0f - (float) (8 - detail) * 0.1f;
	}

	m_Total = 0;
	for (int i = 0; i < 3; i++) {
		int n = FloatToInt((float) m_Desc.m_Counts[i] * scale);
		m_Desc.m_Counts[i] = n;
		m_Total += n;
	}
	// At least two more inline sites than the known statements give are needed after the description.
	FUN_inline_PadSites(); FUN_inline_PadSites(); // match-only INLINE-PAD x2 (k >= 2)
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
	float angle0 = rnd->m_Float1.rand() * twoPi;
	float w = m_Desc.m_HalfWidth;
	float h = m_Desc.m_HalfHeight;
	float minW = m_Desc.m_HalfWidth - m_Desc.m_HalfWidth * 0.125f;
	float minH = m_Desc.m_HalfHeight - m_Desc.m_HalfHeight * 0.125f;
	cObject::InitialiseObject();
	if (m_Desc.m_Tex[0].Name[0]) {
		m_Tex0 = cRenderer::Instance()->LoadTexture(m_Desc.m_Tex[0].Name, tMapTypeBase, -1, 1, 1);
	}

	if (m_Desc.m_Tex[1].Name[0]) {
		m_Tex1 = cRenderer::Instance()->LoadTexture(m_Desc.m_Tex[1].Name, tMapTypeBase, -1, 1, 1);
	}

	m_pClouds = new sCloud[m_Total];
	sCloud* cloud = m_pClouds;
	for (int layer = 0; layer < 3; layer++) {
		cRandom* layerRnd = cRandom::GetRandomWrapper();
		float spread = g_pi * 0.35f;
		float r = layerRnd->m_Float1.rand();
		float sine = (float) sin((r * spread + angle0));
		float cosine = (float) cos((r * spread + angle0));
		for (int i = 0; i < m_Desc.m_Counts[layer]; i++, cloud++) {
			float dist = FUN_inline_NonCriticalScaled((((m_Desc.m_unk0x40[layer] * 0.25f))), cRandom::GetRandomWrapper()) - 0.125f + m_Desc.m_unk0x40[layer]; // match-only DOUBLE-PAREN: probably a RANDMAX / RANGE argument macro, not identified
			Vector vel(dist * sine, 0.0f, dist * cosine);
			float halfWidth = RAND_RANGE(minW, w);
			cloud->m_HalfWidth = halfWidth;
			cloud->m_HalfHeight = FUN_inline_NonCriticalRange(minH, h);
			cloud->m_Pos = Vector(FUN_inline_NonCriticalRange(-m_Desc.m_Extent, m_Desc.m_Extent),
				m_Desc.m_Heights[layer],
				FUN_inline_NonCriticalRange(-m_Desc.m_Extent, m_Desc.m_Extent));
			cloud->m_Vel = vel;
			cloud->m_Alpha = m_Desc.m_Alphas[layer];
			cPolygon* mesh = &cloud->m_Mesh;
			int flags = m_Desc.m_unk0x170 ? 6 : 2;
			mesh->m_Blend = flags;
			// A pointer local for the vertices: the loop pointer is anchored at its second use (&verts[1].m_color).
			cPolygonVertex* verts = mesh->m_Verts;
			cBGRA white(0xffffffff);
			verts[0].m_Color = white;
			verts[1].m_Color = white;
			verts[2].m_Color = white;
			verts[3].m_Color = white;
			int tex = (i & 1) ? m_Tex0 : m_Tex1;
			mesh->m_Texture = tex;
			float u0 = 0.0f, u1 = 1.0f, v0 = 0.0f, v1 = 1.0f; // UNSURE: named UV rect; also sets the RNG operand order
			verts[0].m_Uv[0].m_X = u0;
			verts[1].m_Uv[0].m_X = u1;
			verts[2].m_Uv[0].m_X = u0;
			verts[3].m_Uv[0].m_X = u1;
			verts[0].m_Uv[0].m_Y = v0;
			verts[1].m_Uv[0].m_Y = v0;
			verts[2].m_Uv[0].m_Y = v1;
			verts[3].m_Uv[0].m_Y = v1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x46ae60
cPolygon::cPolygon() : m_Type(2), m_Flags(0)
{
}

// FUNCTION: LEGORACERS2 0x46aea0
void cClouds::ShutDownObject()
{
	if (m_pClouds) {
		delete m_pClouds;
	}

	m_pClouds = 0;
	cRenderer::Instance()->UnloadTexture(m_Tex1, 1);
	cRenderer::Instance()->UnloadTexture(m_Tex0, 1);
	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x46af00
int cClouds::UpdateObject(float p_time)
{
	float twice = m_Desc.m_Extent + m_Desc.m_Extent;
	sCloud* cloud = m_pClouds;
	for (int i = 0; i < m_Total; i++) {
		cloud[i].m_Pos += cloud[i].m_Vel;
		if (-m_Desc.m_Extent > cloud[i].m_Pos.m_x) {
			cloud[i].m_Pos.m_x = twice + cloud[i].m_Pos.m_x;
		} else if (cloud[i].m_Pos.m_x > m_Desc.m_Extent) {
			cloud[i].m_Pos.m_x = cloud[i].m_Pos.m_x - twice;
		}

		if (-m_Desc.m_Extent > cloud[i].m_Pos.m_z) {
			cloud[i].m_Pos.m_z = twice + cloud[i].m_Pos.m_z;
		} else if (cloud[i].m_Pos.m_z > m_Desc.m_Extent) {
			cloud[i].m_Pos.m_z = cloud[i].m_Pos.m_z - twice;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x46afd0
void cClouds::Render()
{
	float larger = max(m_Desc.m_HalfWidth, m_Desc.m_HalfHeight);
	float span = m_Desc.m_Extent - larger;
	float rangeSq = span * span;
	Quaternion rot(Vector(0.0f, 0.0f, 0.0f), 1.0f);
	Vector pos;
	pos.m_x = 0.0f;
	pos.m_y = 0.0f;
	pos.m_z = 0.0f;
	float k = -(1.0f / (span * 15.0f));
	cRenderer::Instance()->SetWorldMatrix(&rot, &pos);
	int i = 0;
	sCloud* cloud = m_pClouds;
	for (; i < m_Total; i++, cloud++) {
		Vector d;
		d.m_x = cloud->m_Pos.m_x - FUN_inline_CameraPos()->m_x;
		d.m_z = cloud->m_Pos.m_z - FUN_inline_CameraPos()->m_z;
		float distSq = d.m_z * d.m_z + d.m_x * d.m_x;
		if (distSq < rangeSq) {
			float alpha = (1.0f - (1.0f / rangeSq) * distSq) * 350.0f;
			float height = max(cloud->m_Pos.m_y - FUN_inline_CameraPos()->m_y, 0.0f);
			if (height < 100.0f) {
				float cap = (height * 0.02f) * 175.0f;
				if (alpha > cap) {
					alpha = cap;
				}
			}

			if (alpha > 255.0f) {
				alpha = 255.0f;
			}

			alpha = alpha * cloud->m_Alpha;
			if (alpha > 0.0f) {
				int a = FloatToInt(alpha);
				unsigned int color = (a << 8 | a) << 8 | a;
				cPolygonVertex* verts = cloud->m_Mesh.m_Verts;
				verts[0].m_Color = color;
				verts[1].m_Color = color;
				verts[2].m_Color = color;
				verts[3].m_Color = color;
				cloud->m_Mesh.m_Verts[0].m_Pos.m_x = cloud->m_Pos.m_x - cloud->m_HalfWidth;
				cloud->m_Mesh.m_Verts[1].m_Pos.m_x = cloud->m_HalfWidth + cloud->m_Pos.m_x;
				cloud->m_Mesh.m_Verts[2].m_Pos.m_x = cloud->m_Pos.m_x - cloud->m_HalfWidth;
				cloud->m_Mesh.m_Verts[3].m_Pos.m_x = cloud->m_HalfWidth + cloud->m_Pos.m_x;
				cloud->m_Mesh.m_Verts[0].m_Pos.m_z = cloud->m_Pos.m_z - cloud->m_HalfHeight;
				cloud->m_Mesh.m_Verts[1].m_Pos.m_z = cloud->m_Pos.m_z - cloud->m_HalfHeight;
				cloud->m_Mesh.m_Verts[2].m_Pos.m_z = cloud->m_Pos.m_z + cloud->m_HalfHeight;
				cloud->m_Mesh.m_Verts[3].m_Pos.m_z = cloud->m_Pos.m_z + cloud->m_HalfHeight;
				for (int v = 0; v < 4; v++) {
					float vx = cloud->m_Mesh.m_Verts[v].m_Pos.m_x - FUN_inline_CameraPos()->m_x;
					float vz = cloud->m_Mesh.m_Verts[v].m_Pos.m_z - FUN_inline_CameraPos()->m_z;
					cloud->m_Mesh.m_Verts[v].m_Pos.m_y = vz * vz * k + vx * vx * k + cloud->m_Pos.m_y;
				}

				int light = cRenderer::Instance()->GetZOrder(&cloud->m_Pos);
				cRenderCache* cloudRenderer = cRenderer::Instance()->Caches[0];
				cloudRenderer->Add(tPolygon, 0, &cloud->m_Mesh, light);
			}
		}
	}
}

// GLOBAL: LEGORACERS2 0x571640
cRegisterClouds gRegisterClouds = cRegisterClouds("cClouds");

// GLOBAL: LEGORACERS2 0x546fb8
cObjectFactory* pRegisterClouds = &gRegisterClouds;

