#include "speedconv.h"
#include "shootingstars.h"

#include "camera.h"
#include "effectsmanager.h"
#include "memmanager.h"
#include "profile.h"
#include "maths.h"
#include "mathmacros.h"
#include "random.h"
#include "overlay.h"
#include "rgba.h"

#include <math.h>


// A colour value of the material description, built as a temporary and copied as one block.

// Static initialisers: 0x479050 (2 pi, from maths.h), 0x479b50 (the factory).

// Defined further down, where the original has its initialiser 0x479b50: its name string follows the
// strings of the functions before it (D14).

// GLOBAL: LEGORACERS2 0x5478f8
cObjectFactory* pRegisterShootingStars = &gRegisterShootingStars;

// FUNCTION: LEGORACERS2 0x479060
cShootingStars::cShootingStars(sInitShootingStars* p_desc) : cObject(tGeneral, p_desc, 0)
{
	m_Params = *p_desc;
	m_pMesh = 0;
	m_pStars = 0;
}

// FUNCTION: LEGORACERS2 0x479100
void cShootingStars::InitialiseObject()
{
	cMaterialProps material;
	int i;

	cObject::InitialiseObject();

	m_pStars = new sShootingStar[m_Params.m_Count];

	material.m_Diffuse = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_Ambient = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_Specular = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_Emissive = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_Power = 0.0f;
	material.m_TransparencyType = tAdditiveAlpha;
	m_Material = gpRenderer->LoadMaterial(material, 1);

	m_pMesh = new cRenderGroup;
	int count = m_Params.m_Count;
	int numIndices = count * 6;
	m_pMesh->FUN_inline_SetMaterial(m_Material);
	m_pMesh->FUN_inline_SetNumPrims(0);
	m_pMesh->FUN_inline_SetNumVertices(0);
	m_pMesh->FUN_inline_SetVertices(cRenderer::Instance()->CreateVertexBuffer(0xd, count * 4, 1, 1));
	m_pMesh->FUN_inline_SetIndices(cRenderer::Instance()->CreatePrimitiveBuffer(tTriangleListPrimitive, numIndices));

	// One layer: id 0, no texture.
	m_pMesh->FUN_inline_GetLayers()->FUN_inline_Reset(1);
	m_pMesh->FUN_inline_GetLayers()->FUN_inline_AddLayer(0, -1, 0, 0);
	m_pMesh->FUN_inline_SetFlag(0x20);
	m_pMesh->FUN_inline_SetFlag(0x40);

	cPrimitiveBuffer* ib = m_pMesh->FUN_inline_GetIndices();
	if (ib->Open(0, numIndices, 1) == 1) {
		unsigned short* indices = (unsigned short*) cMemorySystem::GetMemorySys()->GetMemoryHigh(numIndices * 2, "Temp indices");
		int base = 0;
		unsigned short* p = indices;
		for (i = 0; i < m_Params.m_Count; i++) {
			*p++ = base;
			*p++ = base + 1;
			*p++ = base + 2;
			*p++ = base + 1;
			*p++ = base + 3;
			*p++ = base + 2;
			base += 4;
		}
		ib->FUN_inline_AddIndices(indices, numIndices);
		cMemorySystem::GetMemorySys()->FreeMemory(indices);
		ib->Close(1, 1);
	}

	m_Color = cBGRA(*(unsigned int*) &cRGBA(0, 0xb0, 0xff, 0));
	m_Dir = Vector(1.0f, 0.0f, 0.0f);
	m_Threshold = 1.0f - m_Params.m_Rate / ((float) (int) cAtomPhysics::PhysicsFPS * 0.25f);
	cRenderer::Instance()->FinaliseRenderGroup(*m_pMesh);
}

// FUNCTION: LEGORACERS2 0x4794d0
void cShootingStars::ShutDownObject()
{
	if (m_pMesh) {
		delete m_pMesh;
		m_pMesh = 0;
	}
	gpRenderer->UnloadMaterial(m_Material);
	if (m_pStars) {
		delete m_pStars;
		m_pStars = 0;
	}
	cObject::ShutDownObject();
}

// The drop of the sky dome at a distance (k * d^2). The named result is a rounding point: without it c2 folds
// `a + d*d*-k` into `fsubp` with +k (esc1).
static inline float StarDrop(float p_d)
{
	float drop = p_d * p_d * -8.138021e-06f;
	return drop;
}

// FUNCTION: LEGORACERS2 0x479540
int cShootingStars::UpdateObject(float p_time)
{
	cVertexBuffer* vb = m_pMesh->m_pVertexBuffer;
	int vertices = 0;
	sShootingStar* freeStar = 0;
	Vector out;
	Vector p;
	Vector side;

	// uv after the first call, i before star: the original stores them through the zero register (esc1).
	cTextureUV uv(0.0f, 0.0f);
	vb->SetDirectAccess(1);
	if (vb->Open(0, 0, 1, 0) == 1) {
		vb->SetVertex(0);
		int i = 0;
		sShootingStar* star = m_pStars;
		for (; i < m_Params.m_Count; i++, star++) {
			// original: PC listing 0x4795a2..0x4795ac tests the sign bit via mov/not/test 0x80000000 (codebase float sign-bit idiom)
			if (~*(unsigned int*) &star->m_Time & 0x80000000) {
				Vector dir = m_Dir;
				star->m_Time = cAtomPhysics::PhysicsDeltaMS + star->m_Time;
				if (star->m_Time < 250.0f) {
					star->m_End.m_x = dir.m_x * star->m_Speed + star->m_End.m_x;
					star->m_End.m_y = dir.m_y * star->m_Speed + star->m_End.m_y;
					star->m_End.m_z = dir.m_z * star->m_Speed + star->m_End.m_z;
				}
				if (star->m_Time >= 1250.0f) {
					star->m_Time = -1.0f;
				}
				else {
					m_Color.Alpha = (unsigned char) FloatToInt((star->m_Time < 250.0f ? 0.5f : (1250.0f - star->m_Time) * 0.0005f) * 255.0f);

					out = star->m_Pos;
					out *= -1.0f;
					p = star->m_End;
					p -= star->m_Pos;
					side.Cross(p, out);
					side.Normalise();
					side *= 5.0f;

					p = star->m_Pos;
					p.m_y = FSUM(StarDrop(p.m_x), StarDrop(p.m_z)) + p.m_y;
					p.m_x = p.m_x - side.m_x;
					p.m_y = p.m_y - side.m_y;
					p.m_z = p.m_z - side.m_z;
					vb->SetVector(p);
					vb->SetColour(m_Color);
					vb->SetTextureCoord(0, uv);
					vb->SetNextVertex();

					p = star->m_Pos;
					p.m_y = FSUM(StarDrop(p.m_x), StarDrop(p.m_z)) + p.m_y;
					p.m_x = side.m_x + p.m_x;
					p.m_y = side.m_y + p.m_y;
					p.m_z = side.m_z + p.m_z;
					vb->SetVector(p);
					vb->SetColour(m_Color);
					vb->SetTextureCoord(0, uv);
					vb->SetNextVertex();

					p = star->m_End;
					p.m_y = FSUM(StarDrop(p.m_x), StarDrop(p.m_z)) + p.m_y;
					p.m_x = p.m_x - side.m_x;
					p.m_y = p.m_y - side.m_y;
					p.m_z = p.m_z - side.m_z;
					vb->SetVector(p);
					vb->SetColour(m_Color);
					vb->SetTextureCoord(0, uv);
					vb->SetNextVertex();

					p = star->m_End;
					p.m_y = FSUM(StarDrop(p.m_x), StarDrop(p.m_z)) + p.m_y;
					p.m_x = side.m_x + p.m_x;
					p.m_y = side.m_y + p.m_y;
					p.m_z = side.m_z + p.m_z;
					vb->SetVector(p);
					vb->SetColour(m_Color);
					vb->SetTextureCoord(0, uv);
					vb->SetNextVertex();

					vertices += 4;
				}
			}
			else {
				freeStar = star;
			}
		}
		vb->Close(1);
	}
	vb->SetDirectAccess(0);

	if (cRandom::GetRandomWrapper()->m_Float1.FUN_inline_Next01() > m_Threshold && freeStar) {
		float base = ((1.0f / (float) (int) cAtomPhysics::PhysicsFPS) * 1536.0f) * 4.0f;
		freeStar->m_Time = 0.0f;
		freeStar->m_Speed = cRandom::GetRandomWrapper()->FUN_inline_Range(base * 0.75f, base);
		cRandom* rnd = cRandom::GetRandomWrapper();
		float twoPi = g_pi + g_pi;
		float angle = rnd->m_Float1.rand() * twoPi;
		float dist = cRandom::GetRandomWrapper()->m_Float1.FUN_inline_Next01() * 1536.0f + 3072.0f;
		freeStar->m_Pos.m_y = 1536.0f;
		freeStar->m_Pos.m_x = sinf(angle) * dist;
		freeStar->m_Pos.m_z = cosf(angle) * dist;
		freeStar->m_End = freeStar->m_Pos;
	}

	m_pMesh->NumVertices = (short) vertices;
	m_pMesh->NumFaces = (short) (vertices >> 1);
	return 0;
}

// FUNCTION: LEGORACERS2 0x479a90
void cShootingStars::Render()
{
	// The key comes from the queue read once; the submit goes through a second read of the renderer's
	// cache pointer through a local copy of gpRenderer (0x479a90: that keeps the original's two cache registers).
	cRenderCache* queue = cRenderer::Instance()->Caches[0];
	cRenderer* view = cRenderer::Instance();
	view->Caches[0]->Add(tGenericObject, 0, this, (queue->m_TableSize - 1) << queue->m_Shift);
}

// FUNCTION: LEGORACERS2 0x479ac0
void cShootingStars::RenderDirectly(void* p_unused)
{
	if ((unsigned short) m_pMesh->NumFaces > 0) {
		Vector pos;
		pos.m_z = 0.0f;
		pos.m_y = 0.0f;
		pos.m_x = 0.0f;
		Quaternion rot;
		rot.V = pos;
		rot.R = 1.0f;
		gpRenderer->SetWorldMatrix(&rot, &gpCurrentCamera->RenderPos);
		gpRenderer->ProcessAndRenderGeometry(*m_pMesh);
	}
}

// GLOBAL: LEGORACERS2 0x572710
cRegisterShootingStars gRegisterShootingStars = cRegisterShootingStars("cShootingStars");

