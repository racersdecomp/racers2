// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x535d0c
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#define LR2_MODEL_UNIT // match-only: the original calls the cRenderGroup constructor out of line from array new (see model.cpp)
#include "speedconv.h"
#include "aicontroller.h"
#include "aitrack.h"
#include "camera.h"
#include "engineconsts.h"

#include "d3dbuffer.h"
#include "display.h"
#include "memmanager.h"

#include <math.h>
#include <stdio.h>

// Compilation unit 0x4b4ef0 - 0x4b7530. 0x4b4ef0 (jmp thunk) / 0x4b4f00: compiler-generated
// maths.h 2 pi initialiser (not annotated); it is also this unit's g_twoPi at 0x679c04.

// The racers / other mobile objects live in these lists (objectlist.cpp).
extern int g_collidableCount;
extern cObject** g_collidableList;

// Rotation shared with the unit at 0x4d0c10 (stubs_u12.cpp for now).
struct sSplineIdentity;
extern sSplineIdentity g_splineIdentity; // 0x67b700, identity rotation (spline.cpp)

// Default offset, defined in globalvecs.cpp.
extern sVec3Init g_unk0x6e4e20;

// Corners of the unit cube, the template of cKillBox's debug mesh. Constructed by the static
// initialiser at 0x4b4f20 (thunk 0x4b4f10).
struct sKillBoxCorners {
	sKillBoxCorners()
	{
		m_v[0] = -1.0f;
		m_v[1] = -1.0f;
		m_v[2] = -1.0f;
		m_v[3] = 1.0f;
		m_v[4] = -1.0f;
		m_v[5] = -1.0f;
		m_v[6] = 1.0f;
		m_v[7] = -1.0f;
		m_v[8] = 1.0f;
		m_v[9] = -1.0f;
		m_v[10] = -1.0f;
		m_v[11] = 1.0f;
		m_v[12] = -1.0f;
		m_v[13] = 1.0f;
		m_v[14] = -1.0f;
		m_v[15] = 1.0f;
		m_v[16] = 1.0f;
		m_v[17] = -1.0f;
		m_v[18] = 1.0f;
		m_v[19] = 1.0f;
		m_v[20] = 1.0f;
		m_v[21] = -1.0f;
		m_v[22] = 1.0f;
		m_v[23] = 1.0f;
	}

	float m_v[24];
};

// GLOBAL: LEGORACERS2 0x679cc8
sKillBoxCorners g_killBoxCorners;

// Triangle indices of the box (12 triangles).
// GLOBAL: LEGORACERS2 0x54a14c
const unsigned short pIndices[36] = {0, 1, 2, 2, 3, 0, 6, 5, 4, 7, 6, 4, 2, 6, 7, 2, 7, 3,
											 4, 5, 1, 0, 4, 1, 5, 6, 2, 5, 2, 1, 4, 3, 7, 0, 3, 4};


// Turn angle of FindQuadrant, in degrees.
// GLOBAL: LEGORACERS2 0x535f70
const float g_aiTurnDegrees = 45.0f;

// Defined further down, where the original has its initialiser 0x4b6dd0: its name string follows the
// strings of the functions before it (D14).
extern cRegisterKillSphere g_killSphereFactory;

// Defined further down, where the original has its initialiser 0x4b6e80: its name string follows the
// strings of the functions before it (D14).
extern cRegisterKillBox g_killBoxFactory;

// Defined further down, where the original has its initialiser 0x4b6f50: its name string follows the
// strings of the functions before it (D14).
extern cRegisterKillSphereSupervisor g_killSphereSupervisorFactory;

// Defined further down, where the original has its initialiser 0x4b6d00: its name string follows the
// strings of the functions before it (D14).
extern cRegisterAISection g_aiSectionFactory;

// Defined further down, where the original has its initialiser 0x4b6c60: its name string follows the
// strings of the functions before it (D14).
extern cRegisterAISupervisor g_aiSupervisorFactory;

// The development-build sphere / box volumes register with this by name.
#define FIND_KILL_SUPERVISOR() ((cKillSphereSupervisor*) FUN_004a37f0(&String24("KillSphereSupervisor"), 0, 0))

// ---------------------------------------------------------------------------
// cKillSphere
// ---------------------------------------------------------------------------

// FUNCTION: LEGORACERS2 0x4b5020
void cKillSphere::InitialiseObject()
{
	if ((m_flags & 0x800000) == 0) {
		if (!GetApp()->VTable0x14()) {
			if ((m_flags & 4) != 4) {
				m_flags |= 4;
			}

			cKillSphereSupervisor* sup = FIND_KILL_SUPERVISOR();
			sup->FUN_004b5510(this);
			cObject::InitialiseObject();
			return;
		}

		if ((m_flags & 4) != 0) {
			m_flags &= ~4;
		}
	}

	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x4b50a0
void cKillSphere::ShutDownObject()
{
	cObject::ShutDownObject();
	if (!GetApp()->VTable0x14()) {
		cKillSphereSupervisor* supervisor = FIND_KILL_SUPERVISOR();
		if (supervisor) {
			supervisor->FUN_004b5570(this);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b50f0
int cKillSphere::VTable0x18(float p_time)
{
	if (GetApp()->VTable0x14()) {
		if (!((sObjectDesc*) &m_flags)->GetEditorSleepAll()) {
			vizSetOutline(0);
			sColour colour(0x80, 0xc8, 0xff, 0x80);
			vizSetColour(&colour);
			vizAddSphere(&m_pos, m_radius);
		}
	}

	return 0;
}

// ---------------------------------------------------------------------------
// cKillBox
// ---------------------------------------------------------------------------

// FUNCTION: LEGORACERS2 0x4b5150
void cKillBox::InitialiseObject()
{
	if ((m_flags & 0x800000) == 0) {
		if (GetApp()->VTable0x14()) {
			m_verts = (float*) cMemorySystem::GetMemorySys()->GetMemory(0x60, "KillBox Vis Mesh vertices");
			*(sKillBoxCorners*) m_verts = g_killBoxCorners;

			for (int i = 0; i < 8; i++) {
				float hx = m_size.m_x * 0.5f;
				m_verts[i * 3] *= hx;
				float hy = m_size.m_y * 0.5f;
				m_verts[i * 3 + 1] *= hy;
				float hz = m_size.m_z * 0.5f;
				m_verts[i * 3 + 2] *= hz;
				float* v = &m_verts[i * 3];
				v[0] = v[0] + m_pos.m_x;
				v[1] = v[1] + m_pos.m_y;
				v[2] = v[2] + m_pos.m_z;
			}

			if ((m_flags & 4) != 0) {
				m_flags &= ~4;
			}
		}

		if (!GetApp()->VTable0x14()) {
			if ((m_flags & 4) != 4) {
				m_flags |= 4;
			}

			FIND_KILL_SUPERVISOR()->FUN_004b5540(this);
		}
	}

	cObject::InitialiseObject();
	m_halfSize = m_size;
	m_halfSize *= 0.5f;
}

// FUNCTION: LEGORACERS2 0x4b52b0
void cKillBox::ShutDownObject()
{
	cObject::ShutDownObject();
	if (!GetApp()->VTable0x14()) {
		cKillSphereSupervisor* supervisor = FIND_KILL_SUPERVISOR();
		if (supervisor) {
			supervisor->FUN_004b5590(this);
		}
	}

	if (GetApp()->VTable0x14() && m_verts) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->Free(m_verts);
	}
}

// FUNCTION: LEGORACERS2 0x4b5330
int cKillBox::VTable0x18(float p_time)
{
	if (GetApp()->VTable0x14()) {
		if (!((sObjectDesc*) &m_flags)->GetEditorSleepAll()) {
			vizSetOutline(0);
			sColour colour(0x80, 0xc8, 0xff, 0x80);
			vizSetColour(&colour);
			FUN_004e8900((int) m_verts, (int) pIndices, 8, 12);
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4b53a0
int cKillBox::FUN_004b53a0(float* p_pos)
{
	Vector d = *(Vector*) p_pos;
	d.m_x -= m_pos.m_x;
	d.m_y -= m_pos.m_y;
	d.m_z -= m_pos.m_z;
	if (d.m_x < 0.0f) {
		d.m_x = -d.m_x;
	}

	if (d.m_y < 0.0f) {
		d.m_y = -d.m_y;
	}

	if (d.m_z < 0.0f) {
		d.m_z = -d.m_z;
	}

	if (d.m_x < m_halfSize.m_x && d.m_y < m_halfSize.m_y && d.m_z < m_halfSize.m_z) {
		return 1;
	}

	return 0;
}

// ---------------------------------------------------------------------------
// cKillSphereSupervisor
// ---------------------------------------------------------------------------

// FUNCTION: LEGORACERS2 0x4b5460
cKillSphereSupervisor::cKillSphereSupervisor(sObjectDesc* p_desc) : cObject(8, p_desc, 0)
{
}

// FUNCTION: LEGORACERS2 0x4b5490
void cKillSphereSupervisor::InitialiseObject()
{
	int i;
	for (i = 0; i < 0x40; i++) {
		m_spheres[i] = 0;
	}

	for (i = 0; i < 0x40; i++) {
		m_boxes[i] = 0;
	}

	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x4b54c0
void cKillSphereSupervisor::ShutDownObject()
{
	int i;
	for (i = 0; i < 0x40; i++) {
		if (m_spheres[i]) {
			m_spheres[i]->ShutDownObject();
		}
	}

	for (i = 0; i < 0x40; i++) {
		if (m_boxes[i]) {
			m_boxes[i]->ShutDownObject();
		}
	}

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x4b5510
void cKillSphereSupervisor::FUN_004b5510(cKillSphere* p_sphere)
{
	for (int i = 0; i < 0x40; i++) {
		if (!m_spheres[i]) {
			m_spheres[i] = p_sphere;
			i = 0x40;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b5540
void cKillSphereSupervisor::FUN_004b5540(cKillBox* p_box)
{
	for (int i = 0; i < 0x40; i++) {
		if (!m_boxes[i]) {
			m_boxes[i] = p_box;
			i = 0x40;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b5570
void cKillSphereSupervisor::FUN_004b5570(cKillSphere* p_sphere)
{
	for (int i = 0; i < 0x40; i++) {
		if (m_spheres[i] == p_sphere) {
			m_spheres[i] = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b5590
void cKillSphereSupervisor::FUN_004b5590(cKillBox* p_box)
{
	for (int i = 0; i < 0x40; i++) {
		if (m_boxes[i] == p_box) {
			m_boxes[i] = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b55c0
int cKillSphereSupervisor::TestPosition(float* p_pos)
{
	int found = 0;
	int i;
	for (i = 0; i < 0x40 && !found; i++) {
		cKillSphere* s = m_spheres[i];
		if (s) {
			Vector d = *(Vector*) p_pos;
			d.m_x = d.m_x - s->m_pos.m_x;
			d.m_y = d.m_y - s->m_pos.m_y;
			d.m_z = d.m_z - s->m_pos.m_z;
			if (d.FUN_inline_LengthSqZyx() < s->m_radiusSq) {
				found = 1;
			}
		}

	}

	for (i = 0; i < 0x40 && !found; i++) {
		if (m_boxes[i] && m_boxes[i]->FUN_004b53a0(p_pos)) {
			found = 1;
		}
	}

	return found;
}

// ---------------------------------------------------------------------------
// cAISection
// ---------------------------------------------------------------------------

// FUNCTION: LEGORACERS2 0x4b5680
cAISection::cAISection(sObjectDesc* p_desc) : cObject(9, p_desc, 0), m_index(((sAISectionDesc*) p_desc)->m_index), m_unk0xa0(((sAISectionDesc*) p_desc)->m_unk0x78), m_unk0xa2(((sAISectionDesc*) p_desc)->m_unk0x7a), m_unk0xa4(((sAISectionDesc*) p_desc)->m_unk0x7c)
{
}

// FUNCTION: LEGORACERS2 0x4b56e0
void cAISection::InitialiseObject()
{
	cObject::InitialiseObject();
	sAISectionDesc* desc = (sAISectionDesc*) m_desc;
	m_index = desc->m_index;
	m_unk0xa0 = desc->m_unk0x78;
	m_unk0xa2 = desc->m_unk0x7a;
	m_unk0xa4 = desc->m_unk0x7c;

	int i;
	for (i = 0; i < 8; i++) {
		m_next[i] = desc->m_next[i];
		m_prev[i] = desc->m_prev[i];
	}

	for (i = 0; i < 8; i++) {
		m_quads[i] = desc->m_quads[i];
	}

	if (!GetApp()->VTable0x14()) {
		unsigned char group = (unsigned char) (desc->m_flags >> 5);
		cLayerMask mask;
		unsigned int fill = 0;
		if (group == 0xfc) {
			fill = 0xffffffff;
		}

		for (i = 0; i < 8; i++) {
			mask.m_bits[i] = fill;
		}

		if (group != 0xfc) {
			mask.FlipLayer(group);
		}

		m_supervisor = (cAISupervisor*) FUN_004a37f0(&desc->m_parentName, 1, &mask);
		m_supervisor->FUN_004b60c0(this);
	}
}

// ---------------------------------------------------------------------------
// cAIQuad
// ---------------------------------------------------------------------------

// The model of the quad (a diamond that is replaced by the quad mesh). Constructed by the static
// initialiser at 0x4b57e0 (thunk 0x4b57d0).
// GLOBAL: LEGORACERS2 0x679c48
sFileName g_aiQuadModelName = sFileName("Game Data\\Editor Only\\Control Point\\Models\\1 meter white diamond.MD2");

// Material and texture ids of the quad (created by cAIQuad::MakeModel, freed by ShutDownObject).
// GLOBAL: LEGORACERS2 0x679bc4
short g_aiQuadMaterial;

// GLOBAL: LEGORACERS2 0x679c44
short g_aiQuadTexture;

// FUNCTION: LEGORACERS2 0x4b57f0
cAIQuad::cAIQuad(sObjectDesc* p_desc) : cObject(9, p_desc, 0), m_model(0)
{
}

// FUNCTION: LEGORACERS2 0x4b5880
void cAIQuad::InitialiseObject()
{
	if (GetApp()->VTable0x14()) {
		sAIQuadDesc* desc = (sAIQuadDesc*) m_desc;
		for (int i = 0; i < 4; i++) {
			(Vector&) m_corners[i] = desc->m_corners[i];
		}

		m_unk0x8c = desc->m_unk0x64;
		m_model = 0;
		CreateRenderObject(g_aiQuadModelName.m_name, (float*) &sVec3C(0.0f, 0.0f, 0.0f), (float*) &g_splineIdentity, 1);
		m_model = new cModel;
		MakeModel();
		m_unk0x48->m_unk0x08 = m_model;
	}

	cObject::InitialiseObject();

	sAIQuadDesc* desc = (sAIQuadDesc*) m_desc;
	for (int i = 0; i < 4; i++) {
		(Vector&) m_corners[i] = desc->m_corners[i];
	}

	m_unk0x8c = desc->m_unk0x64;
	if (desc->m_unk0x96 == 1) {
		desc->m_unk0x96 = 100;
	}
}

// FUNCTION: LEGORACERS2 0x4b59f0
void cAIQuad::ShutDownObject()
{
	if (GetApp()->VTable0x14() && m_unk0x48) {
		m_unk0x48->ShutDown();
		DeleteRenderObject();
		g_renderer->UnloadMaterial(g_aiQuadMaterial);
		g_renderer->UnloadTexture(g_aiQuadTexture, 1);
	}

	cObject::ShutDownObject();
}

// SYNTHETIC: LEGORACERS2 0x4b5860
// cAIQuad::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4b5a50
cAIQuad::~cAIQuad()
{
}

// 10000.0f, the radius of the generated models (also spline.cpp); defined after its users so that
// it is loaded, not folded, as in the original.
extern const float g_unk0x535458;

// The engine's inline copy with an unsigned byte count (the count stays in a stack temporary).
static inline void FUN_inline_CopyBytes(void* p_dst, const void* p_src, unsigned int p_size)
{
	__asm {
		mov edx, p_size
		mov edi, p_dst
		mov ecx, edx
		mov esi, p_src
		shr ecx, 2
		jecxz copy_tail
		rep movsd
copy_tail:
		mov ecx, edx
		and ecx, 3
		je copy_done
		rep movsb
copy_done:
	}
}

// Allocates the groups of a model.
static inline void FUN_inline_SetNumGroups(cModel* p_model, int p_count)
{
	p_model->m_numGroups = p_count;
	p_model->m_groups = new sModelGroup[p_count];
	p_model->m_groups[0].m_unk0x00 = 1;
}

// Vertex writers of the source buffer.
static inline void FUN_inline_SetPos(sVertexSource& p_vb, int p_i, const Vector& p_v)
{
	*(Vector*) (p_vb.m_data + p_vb.m_stride * p_i + p_vb.m_positionOffset) = p_v;
}

static inline void FUN_inline_SetNormal(sVertexSource& p_vb, int p_i, const Vector& p_v)
{
	*(Vector*) (p_vb.m_normalOffset + p_vb.m_stride * p_i + p_vb.m_data) = p_v;
}

static inline void FUN_inline_SetUV(sVertexSource& p_vb, int p_i, const sVec2& p_uv)
{
	*(sVec2*) (p_vb.m_texCoordOffset + p_vb.m_stride * p_i + p_vb.m_data) = p_uv;
}

// Lays out and allocates a source buffer / frees it.
static inline void FUN_inline_InitSource(sVertexSource& p_vb, unsigned int p_flags, short p_count, int p_texCount, int p_align)
{
	p_vb.Setup(p_flags, p_count, p_texCount, p_align);
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	p_vb.m_data = (char*) mm->GetMemory(p_vb.m_numVertices * p_vb.m_stride, "cSourceVertexBuffer");
	p_vb.m_owned = 1;
}

static inline void FUN_inline_FreeSource(sVertexSource& p_vb)
{
	if (p_vb.m_owned && p_vb.m_data) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->Free(p_vb.m_data);
	}
}

static inline void FUN_inline_WriteIndices(cIndexBufferView* p_ib, const void* p_src, unsigned int p_size)
{
	FUN_inline_CopyBytes(p_ib->m_unk0x14, p_src, p_size);
	p_ib->m_unk0x14 = (short*) ((char*) p_ib->m_unk0x14 + p_size);
}

// Vertex count of a mesh as stored (the original widens it with a mask at the call).
static inline short FUN_inline_GetNumVertices(cRenderGroup* p_mesh)
{
	return p_mesh->m_unk0x02;
}

// Locks the index buffer of a mesh (the flag is a parameter: the original keeps the 1 in a register across the call).
static inline int FUN_inline_LockIndices(cRenderGroup* p_mesh, int p_count, int p_flag)
{
	return p_mesh->FUN_inline_GetIndices()->VTable0x04(0, p_count, p_flag);
}

// FUNCTION: LEGORACERS2 0x4b5a60
void cAIQuad::MakeModel()
{
	sRendererMaterialDesc material;
	material.m_diffuse = sColour(255, 255, 255, 255);
	material.m_ambient = sColour(255, 255, 255, 255);
	material.m_specular = sColour(255, 255, 255, 255);
	material.m_emissive = 0.8f;
	material.m_power = 0.2f;
	material.m_opacity = 0.0f;
	material.m_blend = 0;
	g_aiQuadMaterial = g_renderer->FUN_004be050((sMaterialParams*) &material, 1);
	g_aiQuadTexture = g_renderer->LoadTexture("Game Data\\Editor Only\\Common\\Textures\\AI.tga", 0, -1, 1, 1);

	m_model->m_magic = 0x314c444d; // "MDL1"
	FUN_inline_SetNumGroups(m_model, 1);
	m_model->m_groups[0].m_numMeshes = 1;
	m_model->m_groups[0].m_meshes = new cRenderGroup[1];
	m_model->m_groups[0].m_meshes[0].FUN_inline_SetMaterial(g_aiQuadMaterial);
	m_model->m_groups[0].m_meshes[0].m_layers.FUN_inline_Reset(1);
	m_model->m_groups[0].m_meshes[0].m_layers.FUN_inline_AddLayer(0, g_aiQuadTexture, 0, 0);
	m_model->m_groups[0].m_meshes[0].FUN_inline_SetNumPrims(4);
	m_model->m_groups[0].m_meshes[0].FUN_inline_SetNumVertices(4);
	cRenderGroup* mesh = m_model->m_groups[0].m_meshes;
	mesh->FUN_inline_SetVertices((cVertexBufferView*) ((cDisplay*) gpRenderer)->FUN_004e94b0(0xb, (unsigned short) FUN_inline_GetNumVertices(mesh), 1, 0));

	sVertexSource source;
	FUN_inline_InitSource(source, 0xb, 4, 1, 4);

	Vector up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;

	FUN_inline_SetPos(source, 0, m_corners[0]);
	FUN_inline_SetNormal(source, 0, up);
	FUN_inline_SetUV(source, 0, sVec2(0.0f, 0.0f));

	FUN_inline_SetPos(source, 1, m_corners[1]);
	FUN_inline_SetNormal(source, 1, up);
	FUN_inline_SetUV(source, 1, sVec2(1.0f, 0.0f));

	FUN_inline_SetPos(source, 2, m_corners[2]);
	FUN_inline_SetNormal(source, 2, up);
	FUN_inline_SetUV(source, 2, sVec2(1.0f, 1.0f));

	FUN_inline_SetPos(source, 3, m_corners[3]);
	FUN_inline_SetNormal(source, 3, up);
	FUN_inline_SetUV(source, 3, sVec2(0.0f, 1.0f));

	((cVertexBuffer*) m_model->m_groups[0].m_meshes[0].FUN_inline_GetVertices())->FUN_004e9960(&source, 0);
	float radius = g_unk0x535458; // match-only: the original loads the constant as a float (fld/fstp)
	m_model->m_radius = radius;

	cRenderGroup* mesh2 = m_model->m_groups[0].m_meshes;
	mesh2->FUN_inline_SetIndices(g_renderer->VTable0x100(0, (unsigned short) mesh2->FUN_inline_GetNumPrims() * 3));
	if (FUN_inline_LockIndices(&m_model->m_groups[0].m_meshes[0], (unsigned short) m_model->m_groups[0].m_meshes[0].FUN_inline_GetNumPrims() * 3, 1) == 1) {
		// Four triangles: both windings of the two triangles of the quad.
		short indices[12] = {0, 1, 2, 0, 2, 1, 0, 2, 3, 0, 3, 2};
		FUN_inline_WriteIndices(m_model->m_groups[0].m_meshes[0].FUN_inline_GetIndices(), indices, 0x18);
		m_model->m_groups[0].m_meshes[0].FUN_inline_GetIndices()->VTable0x08(1, 1);
	}

	FUN_inline_FreeSource(source);
}

// FUNCTION: LEGORACERS2 0x4b5f10
void sVertexSource::Setup(unsigned int p_flags, short p_count, int p_texCount, int p_align)
{
	m_stride = 0;
	m_numVertices = p_count;
	m_texCount = p_texCount;
	m_format = p_flags;
	if (p_flags & 1) {
		m_positionOffset = 0;
		m_stride = 12;
	}

	unsigned int mask = ~(p_align - 1);
	m_stride = (p_align - 1 + m_stride) & mask;
	if (p_flags & 2) {
		m_normalOffset = m_stride;
		m_stride = m_stride + 12;
	}

	m_stride = (p_align - 1 + m_stride) & mask;
	if (p_align == 16) {
		if (p_flags & 0x14) {
			m_diffuseOffset = m_stride - 4;
		}
	}
	else {
		if (p_flags & 0x14) {
			m_diffuseOffset = m_stride;
			m_stride = m_stride + 4;
		}

		m_stride = (p_align - 1 + m_stride) & mask;
	}

	if ((p_flags & 8) && p_texCount > 0) {
		m_texCoordOffset = m_stride;
		m_stride = m_stride + p_texCount * 8;
	}

	m_stride = (p_align - 1 + m_stride) & mask;
}

// ---------------------------------------------------------------------------
// cAISupervisor
// ---------------------------------------------------------------------------

// FUNCTION: LEGORACERS2 0x4b5ff0
cAISupervisor::cAISupervisor(sObjectDesc* p_desc)
	: cObject(8, p_desc, 0), m_count(*(int*) ((char*) p_desc + 0x40)), m_unk0x45c(*(int*) ((char*) p_desc + 0x3c)), m_unk0x460(*(int*) ((char*) p_desc + 0x38)), m_unk0x864(*(int*) ((char*) p_desc + 0x34)), m_agentCount(0)
{
}

// FUNCTION: LEGORACERS2 0x4b6060
void cAISupervisor::InitialiseObject()
{
	cObject::InitialiseObject();
	char* desc = (char*) m_desc;
	m_count = *(int*) (desc + 0x40);
	m_unk0x45c = *(int*) (desc + 0x3c);
	m_unk0x460 = *(int*) (desc + 0x38);
	m_unk0x864 = *(int*) (desc + 0x34);
	m_agentCount = 0;

	int i;
	for (i = 0; i < 0x20; i++) {
		m_agents[i] = 0;
	}

	for (i = 0; i < 0x100; i++) {
		m_sections[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4b60c0
void cAISupervisor::FUN_004b60c0(cAISection* p_section)
{
	m_sections[p_section->m_index - 1] = p_section;
}

// FUNCTION: LEGORACERS2 0x4b60d0
cObject* cAISupervisor::RegisterObject(int p_car, String24 p_className, int p_extra)
{
	sObjectDescHeader desc(0, String24("NoName"), String24(g_unk0x553888));
	desc.m_name = p_className;
	cObject* object = g_objectFactoryList.ObjectFactory((const char*) &p_className, 0x34, (sObjectDesc*) &desc, 1);
	m_agents[m_agentCount] = (sAIAgent*) object;
	m_agents[m_agentCount]->m_supervisor = this;
	m_agents[m_agentCount]->m_car = (cGeneralMobile*) p_car;
	m_agents[m_agentCount]->m_unk0x64 = p_extra;
	m_agentCount++;
	return (cObject*) m_agents[m_agentCount - 1];
}

// FUNCTION: LEGORACERS2 0x4b61b0
void cAISupervisor::ChangeRegisteredObject(int p_car, int p_newCar)
{
	sAIAgent* agent = GetAIObject(p_car);
	if (agent) {
		agent->m_car = (cGeneralMobile*) p_newCar;
		sAINear* entry = agent->m_near;
		for (; entry != &agent->m_near[32]; entry++) {
			entry->m_dist = 0.0f;
			entry->m_dot = 0.0f;
			entry->m_body = 0;
		}

		agent->m_nearCount = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4b61f0
sAIAgent* cAISupervisor::GetAIObject(int p_car)
{
	sAIAgent* r = 0;
	int i = 0;
	sAIAgent** agent = m_agents;
	for (; i < 0x20; i++, agent++) {
		sAIAgent* a = *agent;
		if (a && (int) a->m_car == p_car) {
			r = m_agents[i];
			break;
		}
	}

	return r;
}

// Squared length with the original's grouping (z*z + y*y) + x*x.
inline float FUN_inline_AILenSq(const Vector& p_v)
{
	return (p_v.m_z * p_v.m_z + p_v.m_y * p_v.m_y) + p_v.m_x * p_v.m_x;
}

static inline Vector FUN_inline_AIDiff(const Vector& p_a, const Vector& p_b)
{
	Vector r = p_a;
	r -= p_b;
	return r;
}

// FUNCTION: LEGORACERS2 0x4b6230
void cAISupervisor::FindNextPoint(cAISection** p_section, int* p_quad, float* p_pos, float* p_dir, int p_forward, int p_a6, int p_a7)
{
	int quad = *p_quad;
	cAISection* section = *p_section;
	int steps = 0;
	cAISection* lastSection;
	int lastQuad;

	do {
		lastQuad = quad;
		lastSection = section;
		if (p_forward) {
			if (quad == 7) {
				AdvanceSection(&section, p_pos, p_dir, 1, p_a6, p_a7);
				quad = 0;
			}
			else {
				quad++;
			}
		}
		else if (quad == 0) {
			AdvanceSection(&section, p_pos, p_dir, 0, p_a6, p_a7);
			quad = 7;
		}
		else {
			quad--;
		}

		sAIQuadRec* rec = &lastSection->m_quads[lastQuad];
		float width = rec->m_width0;
		if (width > rec->m_width1) {
			width = rec->m_width1;
		}

		Vector d = FUN_inline_AIDiff(*(Vector*) p_pos, rec->m_pos);
		float distSq = FUN_inline_AILenSq(d);
		if (distSq > width * width + 40.0f) {
			// past the quad's reach: stop stepping once the next quad is no nearer
			Vector e = FUN_inline_AIDiff(*(Vector*) p_pos, section->m_quads[quad].m_pos);
			if (FUN_inline_AILenSq(e) < distSq) {
				continue;
			}
		}

		Vector t = rec->m_dir;
		if (!p_forward) {
			t *= -1.0f;
		}

		if (d.FUN_inline_Dot(t) < 0.0f) {
			break;
		}

		steps++;
	} while (steps < 100);

	*p_section = lastSection;
	*p_quad = lastQuad;
}

// FUNCTION: LEGORACERS2 0x4b6450
void cAISupervisor::AdvanceSection(cAISection** p_section, float* p_pos, float* p_dir, int p_forward, int p_flag, int p_agent)
{
	int agentSection = 0;
	int* list;
	int n;
	int i;

	if (p_forward != 0) {
		list = (*p_section)->m_next;
		for (n = 0; n < 8; n++) {
			if ((*p_section)->m_next[n] == 0) {
				break;
			}
		}

		if (n < 2) {
			*p_section = m_sections[list[0] - 1];
			return;
		}
	}
	else {
		list = (*p_section)->m_prev;
		for (n = 0; n < 8; n++) {
			if ((*p_section)->m_prev[n] == 0) {
				break;
			}
		}

		if (n < 2) {
			*p_section = m_sections[list[0] - 1];
			return;
		}
	}

	for (i = 0; i < 8; i++) {
		m_scratch[i] = -1.0f;
	}

	if (p_agent == 0) {
		for (i = 0; i < 8; i++) {
			if (list[i] != 0) {
				cAISection* candidate = m_sections[list[i] - 1];
				((Vector*) p_dir)->FUN_004a4c80();
				Vector dir;
				float x;
				float z;
				if (p_forward != 0) {
					dir = candidate->m_quads[0].m_dir;
					x = dir.m_x;
					z = dir.m_z;
				}
				else {
					dir = candidate->m_quads[7].m_dir;
					x = -dir.m_x;
					z = -dir.m_z;
				}

				float dot = x * p_dir[0] + (dir.m_y * p_dir[1] + z * p_dir[2]);
				if (dot < 0.0f) {
					dot = 0.0f;
				}

				dot = 1.0f - dot;
				if (dot < 0.0f) {
					dot = 0.0f;
				}
				else if (dot > 1.0f) {
					dot = 1.0f;
				}

				m_scratch[i] = dot;
				if (candidate->m_unk0xa0 != 0 && agentSection == 0) {
					agentSection = list[i];
					m_scratch[i] = 10000.0f;
				}
			}
		}

		if (agentSection != 0 && p_flag != 0) {
			*p_section = m_sections[agentSection - 1];
			return;
		}
	}
	else {
		sAIAgent* agent = GetAIObject(p_agent);
		if (agent) {
			cAISection* target = agent->m_section;
			for (i = 0; i < 8; i++) {
				if (list[i] != 0) {
					m_scratch[i] = (float) RecurseDistToSection(m_sections[list[i] - 1], target, 0, 0);
				}
			}
		}
	}

	float best = m_scratch[0];
	int bestIndex = list[0];
	for (i = 1; i < 8; i++) {
		if (m_scratch[i] >= 0.0f && best > m_scratch[i]) {
			bestIndex = list[i];
			best = m_scratch[i];
		}
	}

	*p_section = m_sections[bestIndex - 1];
}

// FUNCTION: LEGORACERS2 0x4b66f0
int cAISupervisor::RecurseDistToSection(cAISection* p_from, cAISection* p_to, int p_dist, int p_depth)
{
	if (p_from == p_to) {
		return p_dist;
	}

	int scores[8];
	cAISection* section = p_from;
	int dist = p_dist;
	while (1) {
		int n;
		for (n = 0; n < 8; n++) {
			if (section->m_next[n] == 0) {
				break;
			}
		}

		if (n < 2) {
			dist++;
			if (section == p_to) {
				return dist;
			}

			section = m_sections[section->m_next[0] - 1];
			if (section == p_from) {
				return 10000;
			}
		}
		else {
			if (dist > 10 || p_depth > 2) {
				return 10000;
			}

			int i;
			for (i = 0; i < 8; i++) {
				int index = section->m_next[i] - 1;
				if (index >= 0) {
					scores[i] = RecurseDistToSection(m_sections[index], p_to, dist, p_depth + 1);
				}
				else {
					scores[i] = 10000;
				}
			}

			int best = 10000;
			for (i = 0; i < 8; i++) {
				if (scores[i] < best) {
					best = scores[i];
				}
			}

			return best;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b67f0
void cAISupervisor::GetAverageCurve(cAISection** p_section, int* p_quad, float* p_pos, int p_forward, float* p_out, int p_a6, Vector p_dir)
{
	cAISection* section = *p_section;
	int quad = *p_quad;
	Vector sum = section->m_quads[quad].m_dir;
	for (int i = 4; i != 0; i--) {
		if (p_forward != 0) {
			if (quad == 7) {
				AdvanceSection(&section, p_pos, (float*) &p_dir, 1, p_a6, 0);
				quad = 0;
			}
			else {
				quad++;
			}
		}
		else {
			if (quad == 0) {
				AdvanceSection(&section, p_pos, (float*) &p_dir, 0, p_a6, 0);
				quad = 7;
			}
			else {
				quad--;
			}
		}

		Vector dir = section->m_quads[quad].m_dir;
		sum += dir;
	}

	sum *= 0.2f;
	if (p_forward == 0) {
		sum.m_x = -sum.m_x;
		sum.m_z = -sum.m_z;
	}

	*(Vector*) p_out = sum;
}

// Squared length with the three components kept on the FPU stack (double parameters).
inline float FUN_inline_AITrackLenSq(float p_z, float p_y, float p_x)
{
	return (p_z * p_z + p_y * p_y) + p_x * p_x;
}

inline float FUN_inline_AITrackDistSq(Vector p_a, const Vector& p_b)
{
	p_a -= p_b;
	return FUN_inline_AITrackLenSq(p_a.m_z, p_a.m_y, p_a.m_x);
}

// FUNCTION: LEGORACERS2 0x4b6930
void cAISupervisor::FindWhereIAm(cAISection** p_section, int* p_quad, float* p_pos)
{
	cAISection* section = *p_section;
	int quad = *p_quad;
	float bestDistSq = FUN_inline_AITrackDistSq(*(Vector*) p_pos, section->m_quads[quad].m_pos);
	for (int i = 0; i < m_count; i++) {
		cAISection* candidate = m_sections[i];
		for (int j = 0; j < 8; j++) {
			float distSq = FUN_inline_AITrackDistSq(*(Vector*) p_pos, candidate->m_quads[j].m_pos);
			if (distSq < bestDistSq) {
				bestDistSq = distSq;
				quad = j;
				section = candidate;
			}
		}
	}

	*p_section = section;
	*p_quad = quad;
}

// FUNCTION: LEGORACERS2 0x4b6a60
int cAISupervisor::IsPointInFront(cAISection* p_a, int p_quadA, cAISection* p_b, int p_quadB, int p_unused, int p_flag)
{
	if (m_count <= 2) {
		return 1;
	}

	if (p_a == p_b) {
		return p_quadB >= p_quadA;
	}

	int relation = -1;
	int* p = p_a->m_next;
	int i = 8;
	do {
		if (*p == p_b->m_index) {
			relation = 0;
		}

		p++;
		i--;
	} while (i != 0);

	p = p_a->m_prev;
	i = 8;
	do {
		if (*p == p_b->m_index) {
			relation = 1;
		}

		p++;
		i--;
	} while (i != 0);

	if (relation != -1) {
		return relation == 0;
	}

	int forward = RecurseIPIFForward(p_a, p_b, 0);
	int backward = RecurseIPIFBackward(p_a, p_b, 0);
	if (forward == 9 && backward == 9) {
		return p_flag == 0;
	}

	return forward <= backward;
}

// FUNCTION: LEGORACERS2 0x4b6b30
int cAISupervisor::RecurseIPIFForward(cAISection* p_from, cAISection* p_to, int p_depth)
{
	int result = -1;
	int* list = p_from->m_next;
	int i;
	for (i = 0; i < 8; i++) {
		if (list[i] == p_to->m_index) {
			result = 0;
		}
	}

	if (result == 0) {
		return p_depth;
	}

	if (p_depth == 5) {
		return 9;
	}

	for (i = 0; i < 8; i++) {
		if (list[i] != 0) {
			cAISection* section = m_sections[list[i] - 1];
			result = RecurseIPIFForward(section, p_to, p_depth + 1);
			if (result != 9) {
				break;
			}
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4b6bc0
int cAISupervisor::RecurseIPIFBackward(cAISection* p_from, cAISection* p_to, int p_depth)
{
	int result = -1;
	int* list = p_from->m_prev;
	int i;
	for (i = 0; i < 8; i++) {
		if (list[i] == p_to->m_index) {
			result = 1;
		}
	}

	if (result == 1) {
		return p_depth;
	}

	if (p_depth == 5) {
		return 9;
	}

	for (i = 0; i < 8; i++) {
		if (list[i] != 0) {
			cAISection* section = m_sections[list[i] - 1];
			result = RecurseIPIFBackward(section, p_to, p_depth + 1);
			if (result != 9) {
				break;
			}
		}
	}

	return result;
}

// ---------------------------------------------------------------------------
// Factories (static initialisers 0x4b6c50 / 0x4b6c60 ...: see the globals above)
// ---------------------------------------------------------------------------

// GLOBAL: LEGORACERS2 0x679c28
cRegisterAISupervisor g_aiSupervisorFactory = cRegisterAISupervisor("cAISupervisor");

// FUNCTION: LEGORACERS2 0x4b6c80
cObject* cRegisterAISupervisor::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cAISupervisor(p_desc);
}

// FUNCTION: LEGORACERS2 0x4b6cb0
int cRegisterAISupervisor::VTable0x0c(void* p_buffer, int* p_size, int p_c, unsigned int p_bufferSize)
{
	if (p_c < 2) {
		sObjectDesc* desc = (sObjectDesc*) p_buffer;
		sprintf(desc->m_name.m_name, "AI Supervisor Layer %i", (desc->m_flags >> 5) & 0xff);
		return 1;
	}

	return 0;
}

// GLOBAL: LEGORACERS2 0x679c08
cRegisterAISection g_aiSectionFactory = cRegisterAISection("cAISection");

// FUNCTION: LEGORACERS2 0x4b6d20
cObject* cRegisterAISection::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cAISection(p_desc);
}

// GLOBAL: LEGORACERS2 0x679ba8
cRegisterAIQuad g_aiQuadFactory = cRegisterAIQuad("cAIQuad");

// FUNCTION: LEGORACERS2 0x4b6d90
cObject* cRegisterAIQuad::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cAIQuad(p_desc);
}

// GLOBAL: LEGORACERS2 0x679bc8
cRegisterKillSphere g_killSphereFactory = cRegisterKillSphere("cKillSphere");

// FUNCTION: LEGORACERS2 0x4b6df0
cObject* cRegisterKillSphere::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cKillSphere((sKillSphereDesc*) p_desc);
}

// GLOBAL: LEGORACERS2 0x679b88
cRegisterKillBox g_killBoxFactory = cRegisterKillBox("cKillBox");

// FUNCTION: LEGORACERS2 0x4b6ea0
cObject* cRegisterKillBox::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cKillBox((sKillBoxDesc*) p_desc);
}

// GLOBAL: LEGORACERS2 0x679be8
cRegisterKillSphereSupervisor g_killSphereSupervisorFactory = cRegisterKillSphereSupervisor("cKillSphereSupervisor");

// FUNCTION: LEGORACERS2 0x4b6f70
cObject* cRegisterKillSphereSupervisor::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cKillSphereSupervisor(p_desc);
}

// ---------------------------------------------------------------------------
// AI agent helpers (methods of the controller object, compiled in this unit)
// ---------------------------------------------------------------------------

// FUNCTION: LEGORACERS2 0x4b6fa0
void cAIObject::PerceiveEnvironment()
{
	Vector carPos = *m_car->GetPos();
	cUnk0x54* carBody = m_car->cObject::m_unk0x54;

	sAINear* end = &m_near[32];
	sAINear* entry = m_near;
	for (; entry != end; entry++) {
		entry->m_dist = 0.0f;
		entry->m_dot = 0.0f;
		entry->m_body = 0;
	}

	m_nearCount = 0;
	cObjectList::GetpObjList();
	entry = m_near;
	cObject** list = g_collidableList;
	for (int n = g_collidableCount; n > 0; n--, list++) {
		cObject* object = *list;
		cUnk0x54* body = object->m_unk0x54;
		if (body && (unsigned char) (object->m_flags >> 13) != 1 && object->m_unk0x48 && body != carBody &&
			(cUnk0x54*) body->VTable0x28() != carBody) {
			Vector d = *body->GetPos();
			d -= carPos;
			float distSq = d.FUN_inline_LengthSqZyx();
			if (distSq <= m_radiusSq) {
				entry->m_body = body;
				entry->m_dist = (float) sqrt(distSq);
				m_nearCount++;
				entry++;
				if (m_nearCount >= 0x20) {
					break;
				}
			}
		}
	}

	Matrix* matrix = m_car->GetMatrix();
	Vector forward;
	forward.m_x = matrix->FUN_inline_Get(2);
	forward.m_y = matrix->FUN_inline_Get(5);
	forward.m_z = matrix->FUN_inline_Get(8);
	if (forward.m_x == 0.0f && forward.m_z == 0.0f) {
		forward = sVec3C(0.0f, 0.0f, 1.0f);
	}
	else {
		forward.FUN_004a4c80();
	}

	int count = m_nearCount;
	if (count > 0) {
		sAINear* e = m_near;
		do {
			cUnk0x54* body = e->m_body;
			Vector d = *body->GetPos();
			d -= carPos;
			if (d.m_x == 0.0f && d.m_z == 0.0f) {
				e->m_dot = 0.0f;
			}
			else {
				float dot = (d.m_y * forward.m_y + d.m_z * forward.m_z) + d.m_x * forward.m_x;
				float length = (float) sqrt(d.FUN_inline_LengthSqZyx());
				dot = dot / length;
				if (dot > 1.0f) {
					dot = 1.0f;
				}
				else if (dot < -1.0f) {
					dot = -1.0f;
				}

				e->m_dot = dot;
			}

			e++;
			count--;
		} while (count != 0);
	}
}

// FUNCTION: LEGORACERS2 0x4b7250
float cAIObject::ApproxCollisionPredict(Vector* p_target, float p_radius)
{
	float rhalf = p_radius * 0.5f;
	float chalf = m_car->cObject::m_unk0x50 * 0.5f;
	float radius = rhalf + chalf;
	Vector d = *p_target;
	Vector* pos = m_car->GetPos();
	d.m_x = d.m_x - pos->m_x;
	d.m_y = d.m_y - pos->m_y;
	d.m_z = d.m_z - pos->m_z;
	if (d.m_x == 0.0f && d.m_z == 0.0f) {
		return 255.0f;
	}

	Vector velocity = m_car->m_unk0xc0;
	if ((velocity.m_x == 0.0f && velocity.m_z == 0.0f) || velocity.FUN_004a4c80() < 1.0f) {
		return 255.0f;
	}

	float dot = velocity.m_y * d.m_y + velocity.m_z * d.m_z + velocity.m_x * d.m_x;
	float length = d.FUN_004a4c80();
	if (dot < 0.0f) {
		return 255.0f;
	}

	float lateralSq = length * length - dot * dot;
	if (lateralSq < 0.01f) {
		return 0.0f / radius;
	}

	return (float) sqrt(lateralSq) / radius;
}

// FUNCTION: LEGORACERS2 0x4b73d0
int cAIObject::FindQuadrant(Vector* p_pos, Vector* p_dir, Vector* p_axis)
{
	float angle = c_pi * g_unk0x530c58;
	angle *= g_aiTurnDegrees;
	Vector v = *p_pos;
	v.FUN_004a4c80();
	Vector left;
	Vector right;
	right = v;
	left = v;
	RotVectorAroundAnAxis(&left, p_axis, angle, 0);
	RotVectorAroundAnAxis(&right, p_axis, -angle, 0);
	float dotLeft = left.m_z * p_dir->m_z + left.m_y * p_dir->m_y + left.m_x * p_dir->m_x;
	float dotRight = right.m_z * p_dir->m_z + right.m_y * p_dir->m_y + right.m_x * p_dir->m_x;
	if (dotLeft > 0.0f) {
		if (dotRight > 0.0f) {
			return 0;
		}

		if (dotRight < 0.0f) {
			return 1;
		}
	}

	if (dotLeft < 0.0f) {
		if (dotRight < 0.0f) {
			return 2;
		}

		if (dotRight > 0.0f) {
			return 3;
		}
	}

	return 4;
}

// GLOBAL: LEGORACERS2 0x535458
const float g_unk0x535458 = 10000.0f;
