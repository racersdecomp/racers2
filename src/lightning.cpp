// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x537238
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi
// This unit's copy of maths.h's 2 pi (named so its .bss slot follows UpdateBezier's ControlPoints, as in the
// original: rule D10).
// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x6f9a50
static const float c_twoPi = c_pi * 2.0f;
#define LR2_UNIT_TWOPI c_twoPi

#include "speedconv.h"
#include "maths.h"
#include "lightning.h"

#include "bezier.h"
#include "mathmacros.h"
#include "memmanager.h"
#include "random.h"
#include "camera.h"
#include "cullingplanes.h"
#include <math.h>

// UNIT-COUNT-PAD: 3 static members; the $S counter (rule D35) for UpdateBezier 0x4fcba0: moves the unit's guards
// $S47 -> $S50 (tools/header_pads.tsv, s10system).
struct sLightningCountPad { static int s_pad0, s_pad1, s_pad2; };


// One compilation unit (0x4fc750 - 0x4fdd10): cLightning. It opens with the maths.h initialiser
// (0x4fc750 jmp -> 0x4fc760, copy of DOUBLE_PI at 0x6f9a50, c_twoPi above). 0x4fce50 is the
// compiler-generated destructor of the static control-point array in UpdateBezier (an empty
// function), and 0x4fdcb0 (jmp) / 0x4fdcc0 is the static initialiser of g_lightningFactory.

// The eight control points of the random Bezier curve (static of UpdateBezier, 0x6f99f0, guard
// bit 0 at 0x6f99ec). The empty destructor is what makes the compiler register 0x4fce50 with atexit.
struct sLightningControlPoints {
	~sLightningControlPoints() {}

	Vector m_points[8];
};

struct sLightningTexture {
	int m_texture;
	float m_uv[4];
};

// A vector that is not (nearly) parallel to the direction, to build the side vector from.
inline void PickReferenceAxis(Vector& p_ref, const Vector& p_dir)
{
	p_ref = Vector(0.0f, 0.0f, 1.0f);
	float z = p_dir.m_z;
	if (AbsBits(z) > 0.9f) {
		p_ref = Vector(0.0f, 1.0f, 0.0f);
	}
}

// FUNCTION: LEGORACERS2 0x4fc770
void cLightningThread::Initialise(sInitLightning& p_desc, int p_material, int p_texture)
{
	m_desc = &p_desc;

	cRandom* random = cRandom::GetRandomWrapper();
	float twoPi = c_pi + c_pi;
	m_wavePhase = (random->m_float1.FUN_inline_Next() - 1.0f) * twoPi;
	m_wavePhaseStep = c_pi * 0.016666668f;

	random = cRandom::GetRandomWrapper();
	cRandqfloat& generator = random->m_float1; // UNSURE-REF: reference local reproduces original order; author intent unverified
	float random01 = generator.FUN_inline_Next01();
	m_wavePointStep = ((random01 + random01 + 1.0f) * c_pi) / (float) m_desc->m_numPoints;

	cRenderer* renderer;
	int i;
	cRenderGroup* mesh = new cRenderGroup;
	m_mesh = mesh;
	m_numVertices = m_desc->m_numPoints << 2;
	m_numPrims = m_desc->m_numPoints * 4 - 4;
	int indexCount = m_numPrims * 3;
	mesh->FUN_inline_SetMaterial(p_material);
	m_mesh->FUN_inline_SetNumPrims(m_numPrims);
	m_mesh->FUN_inline_SetNumVertices(m_numVertices);

	renderer = gpRenderer;
	m_mesh->FUN_inline_SetVertices(renderer->CreateVertexBuffer(9, m_numVertices, 1, 1));
	renderer = gpRenderer;
	m_mesh->FUN_inline_SetIndices(renderer->CreatePrimitiveBuffer(tTriangleListPrimitive, indexCount));
	m_mesh->FUN_inline_SetFlag(0x20);
	m_mesh->FUN_inline_GetLayers()->FUN_inline_Reset(1);
	m_mesh->FUN_inline_GetLayers()->FUN_inline_AddLayer(0, p_texture, 0, 3);

	i = 0;
	cPrimitiveBuffer* indexBuffer = m_mesh->FUN_inline_GetIndices();
	if (indexBuffer->Open(0, 0, 1) == 1) {
		unsigned short* indices = (unsigned short*) cMemorySystem::GetMemorySys()->GetMemoryHigh(indexCount * 2, "Temp indices");
		unsigned short* index = indices;
		for (i = 0; i < (m_numPrims >> 2); i++) {
			short base = (short) (i * 4);
			*index++ = base;
			*index++ = (short) (base + 1);
			*index++ = (short) (base + 5);
			*index++ = base;
			*index++ = (short) (base + 5);
			*index++ = (short) (base + 4);
			*index++ = (short) (base + 3);
			*index++ = (short) (base + 2);
			*index++ = (short) (base + 6);
			*index++ = (short) (base + 3);
			*index++ = (short) (base + 6);
			*index++ = (short) (base + 7);
		}

		indexBuffer->FUN_inline_AddIndices(indices, indexCount);
		cMemorySystem::GetMemorySys()->FreeMemory(indices);
		indexBuffer->Close(1, 1);
	}

	i = 0;
	cVertexBuffer* vertices = m_mesh->FUN_inline_GetVertices();
	if (vertices->Open(0, 0, 1, 0) == 1) {
		vertices->SetVertex(0);
		for (i = 0; i < (m_numVertices >> 2); i++) {
			cTextureUV uv0(0.0f, 0.0f);
			vertices->SetTextureCoord(0, uv0);
			vertices->SetNextVertex();
			cTextureUV uv1(1.0f, 0.0f);
			vertices->SetTextureCoord(0, uv1);
			vertices->SetNextVertex();
			cTextureUV uv2(0.0f, 1.0f);
			vertices->SetTextureCoord(0, uv2);
			vertices->SetNextVertex();
			cTextureUV uv3(1.0f, 1.0f);
			vertices->SetTextureCoord(0, uv3);
			vertices->SetNextVertex();
		}

		vertices->Close(1);
		i = 0;
	}

	renderer = gpRenderer;
	renderer->FinaliseRenderGroup(*m_mesh);
	m_verticesValid = i;
	m_framesPerCurve = FloatToInt((float) (int) cAtomPhysics::PhysicsFPS * m_desc->m_unk0x60);
	m_newerCurve = i;

	int n = 2;
	do {
		m_framesLeft = i;
		UpdateBezier(1);
		n--;
	} while (n);
}

// FUNCTION: LEGORACERS2 0x4fcba0
void cLightningThread::UpdateBezier(int p_init)
{
	if (m_framesLeft == 0) {
		float t = 0.0f;
		int last = m_desc->m_numPoints - 1;
		float span = (float) last;
		float step = 1.0f / span;
		float period = (float) m_framesPerCurve;
		float invPeriod = 1.0f / period;
		static sLightningControlPoints ControlPoints;
		float extent = m_desc->m_controlExtent;
		float half = extent * 0.5f;
		for (int point = 0; point < 8; point++) {
			ControlPoints.m_points[point].m_x = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01() * extent - half;
			ControlPoints.m_points[point].m_y = 0.0f;
			ControlPoints.m_points[point].m_z = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01() * extent - half;
		}

		m_newerCurve ^= 1;
		Vector* newer = (Vector*) ((char*) this + m_newerCurve * 0x180);
		Vector* older = (Vector*) ((char*) this + (m_newerCurve ^ 1) * 0x180);
		if (p_init == 1) {
			int i = 0;
			if (0 < m_desc->m_numPoints) {
				do {
					GetBezierPoint(ControlPoints.m_points, 8, t, *older);
					t += step;
					i++;
					older++;
				} while (i < m_desc->m_numPoints);
			}

			older = (Vector*) ((char*) this + (m_newerCurve ^ 1) * 0x180);
			t = 0.0f;
		}

		for (int i = 0; i < m_desc->m_numPoints; i++, newer++, older++) {
			GetBezierPoint(ControlPoints.m_points, 8, t, *newer);
			m_offsets[i] = *older;
			m_offsetSteps[i].m_x = (newer->m_x - older->m_x) * invPeriod;
			m_offsetSteps[i].m_y = 0.0f;
			m_offsetSteps[i].m_z = (newer->m_z - older->m_z) * invPeriod;
			t += step;
		}

		m_framesLeft = m_framesPerCurve;
	}
	else {
		for (int i = 0; i < m_desc->m_numPoints; i++) {
			m_offsets[i] += m_offsetSteps[i];
		}

		m_framesLeft--;
	}
}

// p_out = p_a x p_b. UNSURE-NAME
static inline void BoltCross(Vector& p_out, const Vector& p_a, const Vector& p_b) // HELPER-FIT
{
	p_out.m_z = (p_a.m_x * p_b.m_y) - (p_a.m_y * p_b.m_x);
	p_out.m_x = (p_a.m_y * p_b.m_z) - (p_a.m_z * p_b.m_y);
	p_out.m_y = (p_a.m_z * p_b.m_x) - (p_a.m_x * p_b.m_z);
}

// FUNCTION: LEGORACERS2 0x4fce60
int cLightningThread::Update()
{
	float half = m_desc->m_scatter * 0.5f;
	UpdateBezier(0);

	sInitLightning* desc = m_desc;
	Vector step = desc->m_end;
	step -= desc->m_start;
	Vector dir = step;
	step *= 1.0f / (float) desc->m_numPoints;
	dir.Normalise();

	desc = m_desc;
	Vector pos = desc->m_start;
	m_points[0] = desc->m_start;
	m_points[desc->m_numPoints - 1] = desc->m_end;

	int i = 1;
	if (1 < m_desc->m_numPoints - 1) {
		do {
			pos += step;
			// One r / w pair of locals is reused for the three components.
			cRandom* r;
			float w;
			{
				r = cRandom::GetRandomWrapper();
				w = m_desc->m_scatter;
				m_points[i].m_x = ((r->m_float1.FUN_inline_Next() - 1.0f) * w + pos.m_x) - half;
			}
			{
				r = cRandom::GetRandomWrapper();
				w = m_desc->m_scatter;
				m_points[i].m_y = ((r->m_float1.FUN_inline_Next() - 1.0f) * w + pos.m_y) - half;
			}
			{
				r = cRandom::GetRandomWrapper();
				w = m_desc->m_scatter;
				m_points[i].m_z = ((r->m_float1.FUN_inline_Next() - 1.0f) * w + pos.m_z) - half;
			}
			i++;
		} while (i < m_desc->m_numPoints - 1);
	}

	Vector ref;
	PickReferenceAxis(ref, dir);

	BoltCross(m_side, ref, dir);
	m_side.Normalise();
	m_up.Cross(m_side, dir);
	m_up.Normalise();

	m_basis.SetColumn(0, m_side);
	m_basis.SetColumn(1, dir);
	m_basis.SetColumn(2, m_up);

	Vector offset;
	int phaseIndex = 0;
	int n = m_desc->m_numPoints;
	int phaseStep = 0x800000 / (n - 1);
	half = m_wavePhase;		// `half` is reused for the wave phase
	Vector base;
	base.m_x = m_desc->m_waveAmplitude;
	base.m_y = 0.0f;
	base.m_z = 0.0f;
	i = 0;
	if (0 < n) {
		do {
			float wave = sinf(half) * SineLookup(phaseIndex >> 16);
			phaseIndex += phaseStep;
			half += m_wavePointStep;
			// The wave's offset of the point; keep the multiply and the add written per component.
			offset.m_x = (base.m_x + m_offsets[i].m_x) * wave;
			offset.m_y = (base.m_y + m_offsets[i].m_y) * wave;
			offset.m_z = (base.m_z + m_offsets[i].m_z) * wave;
			offset *= m_basis;
			Vector& pt = m_points[i]; // UNSURE-REF: reference local reproduces original order; author intent unverified
			pt.m_x += offset.m_x;
			pt.m_y += offset.m_y;
			pt.m_z += offset.m_z;
			i++;
		} while (i < m_desc->m_numPoints);
	}

	desc = m_desc;
	m_wavePhase = m_wavePhaseStep + m_wavePhase;
	m_center = desc->m_end;
	m_center -= desc->m_start;
	m_center *= 0.5f;
	desc = m_desc;
	// Keep FMAX: the length is evaluated twice.
	float radius = FMAX(m_center.GetLength(), desc->m_scatter * 0.5f + desc->m_controlExtent + desc->m_waveAmplitude);

	m_radius = desc->m_flareSize + desc->m_flareSize + radius;
	m_center += desc->m_start;
	m_verticesValid = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4fd400
void cLightningThread::UpdateVertexBuffer()
{
	if (m_verticesValid == 0) {
		cVertexBuffer* vertices = m_mesh->m_pVertexBuffer;
		m_side *= m_desc->m_unk0x54;
		m_up *= m_desc->m_unk0x54;
		if (vertices->Open(0, 0, 1, 0) == 1) {
			char* out = vertices->GetVertexOffset(0) + vertices->GetVectorOffset();
			int stride = vertices->GetVertexSize();
			int n = m_desc->m_numPoints;
			Vector* point = m_points;
			if (0 < n) {
				do {
					*(float*) out = point->m_x + m_side.m_x;
					*(float*) (out + 4) = m_side.m_y + point->m_y;
					*(float*) (out + 8) = point->m_z + m_side.m_z;
					out += stride;
					*(float*) out = point->m_x - m_side.m_x;
					*(float*) (out + 4) = point->m_y - m_side.m_y;
					*(float*) (out + 8) = point->m_z - m_side.m_z;
					out += stride;
					*(float*) out = point->m_x + m_up.m_x;
					*(float*) (out + 4) = m_up.m_y + point->m_y;
					*(float*) (out + 8) = point->m_z + m_up.m_z;
					out += stride;
					*(float*) out = point->m_x - m_up.m_x;
					*(float*) (out + 4) = point->m_y - m_up.m_y;
					*(float*) (out + 8) = point->m_z - m_up.m_z;
					out += stride;
					point++;
					n--;
				} while (n != 0);
			}

			vertices->Close(1);
		}

		m_verticesValid = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4fd580
void cLightningThread::Render()
{
	if (gpCurrentCamera->m_transCullingPlanes.IsSphereInside(&m_center, m_radius)) {
		UpdateVertexBuffer();
		cRenderer* renderer = gpRenderer;
		renderer->ProcessAndRenderGeometry(*m_mesh);
	}
}

// FUNCTION: LEGORACERS2 0x4fd600
void cLightningThread::Shutdown()
{
	cRenderGroup* mesh = m_mesh;
	if (mesh) {
		delete mesh;
		m_mesh = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4fd630
cLightning::cLightning(sInitLightning* p_desc) : cObject(tGeneral, p_desc, 0)
{
	m_desc = *p_desc;
}

// FUNCTION: LEGORACERS2 0x4fd730
void cLightning::InitialiseObject()
{
	int i;
	cMaterialProps material;

	cObject::InitialiseObject();

	material.m_diffuse = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_ambient = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_specular = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_emissive = sMaterialColourValue(1.0f, 1.0f, 1.0f, 1.0f);
	material.m_power = 0.0f;
	material.m_transparency = 0.0f;
	material.m_transparencyType = tSaturativeColour;
	m_visible = 1;
	m_material = gpRenderer->LoadMaterial(material, 0);
	m_boltTexture = gpRenderer
					  ->LoadTexture("game data\\common\\textures\\lightning.tga", tMapTypeBase, -1, 1, 1);
	m_flareTexture = gpRenderer
					  ->LoadTexture("game data\\common\\effects\\common\\textures\\flares\\big_flare.tga", tMapTypeBase, -1, 1, 1);

	Vector delta = m_desc.m_end;
	delta -= m_desc.m_start;
	if (delta.GetLengthSquared() < 0.001f) {
		m_desc.m_end = m_desc.m_start;
		m_desc.m_end += Vector(1.0f, 0.0f, 0.0f); // start and end coincide: give the bolt length 1
	}

	for (i = 0; i < 2; i++) {
		m_flares[i] = gParticleManager.GetParticle();
		if (m_flares[i]) {
			if (i == 0) {
				m_flares[i]->GetPosition() = m_desc.m_start;
			}
			else {
				m_flares[i]->GetPosition() = m_desc.m_end;
			}
			m_flares[i]->m_texture = cTextureRect(m_flareTexture, cTextureUV(0.0f, 1.0f), cTextureUV(1.0f, 0.0f));
			m_flares[i]->FUN_inline_SetSize(m_desc.m_flareSize, m_desc.m_flareSize);
			m_flares[i]->m_transparency = tSaturativeColour;
			m_flares[i]->m_zBias = -0.01f;
		}
	}

	for (i = 0; i < m_desc.m_numBolts; i++) {
		m_threads[i].Initialise(m_desc, m_material, m_boltTexture);
	}

	UpdateObject(0.0f);
}

// FUNCTION: LEGORACERS2 0x4fda30
int cLightning::UpdateObject(float p_time)
{
	float scale = (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01() * m_desc.m_flareSize) + m_desc.m_flareSize;
	int i;
	for (i = 0; i < m_desc.m_numBolts; i++) {
		m_threads[i].Update();
	}

	for (i = 0; i < 2; i++) {
		if (m_flares[i]) {
			m_flares[i]->FUN_inline_SetSize(scale, scale);
		}
	}

	if (m_desc.m_unk0x68 != 1.0f && cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01() < m_desc.m_unk0x68) {
		m_visible ^= 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4fdb20
void cLightning::Render()
{
	if (m_visible) {
		if (m_flares[0]) {
			cRenderer* renderer = gpRenderer;
			int dist = gpRenderer->GetZOrder(&m_desc.m_start);
			renderer = gpRenderer;
			renderer->m_caches[0]->Add(tGenericObject, 0, this, dist);
		}

		// A second, separate test of the same flare: keep it un-nested.
		if (m_flares[0]) {
			cRenderer* renderer = gpRenderer;
			int dist = gpRenderer->GetZOrder(&m_desc.m_start);
			renderer = gpRenderer;
			renderer->m_caches[0]->Add(tParticle, 0, m_flares[0], dist);
		}

		if (m_flares[1]) {
			cRenderer* renderer = gpRenderer;
			int dist = gpRenderer->GetZOrder(&m_desc.m_end);
			renderer = gpRenderer;
			renderer->m_caches[0]->Add(tParticle, 0, m_flares[1], dist);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4fdbd0
void cLightning::RenderDirectly(void* p_a)
{
	cRenderer* renderer = gpRenderer;
	renderer->SetNoWorldMatrix();
	int i = 0;
	if (0 < m_desc.m_numBolts) {
		do {
			m_threads[i].Render();
			i++;
		} while (i < m_desc.m_numBolts);
	}
}

// FUNCTION: LEGORACERS2 0x4fdc10
void cLightning::ShutDownObject()
{
	for (int i = m_desc.m_numBolts - 1; i >= 0; i--) {
		m_threads[i].Shutdown();
	}

	if (m_flares[1]) {
		gParticleManager.FreeParticle(m_flares[1]);
	}

	if (m_flares[0]) {
		gParticleManager.FreeParticle(m_flares[0]);
	}

	cRenderer* renderer = gpRenderer;
	renderer->UnloadTexture(m_flareTexture, 1);
	renderer = gpRenderer;
	renderer->UnloadTexture(m_boltTexture, 1);
	renderer = gpRenderer;
	renderer->UnloadMaterial(m_material);
	cObject::ShutDownObject();
}

// GLOBAL: LEGORACERS2 0x6f99d0
cRegisterLightning g_lightningFactory = cRegisterLightning("cLightning");

// GLOBAL: LEGORACERS2 0x54b974
cObjectFactory* pRegisterLightning = &g_lightningFactory;

