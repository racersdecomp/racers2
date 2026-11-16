#define LR2_MODEL_UNIT // match-only: the original calls the sModelMesh constructor out of line from array new (see model.cpp)
#include "aicontroller.h"
#include "aitrack.h"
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
const unsigned short g_killBoxIndices[36] = {0, 1, 2, 2, 3, 0, 6, 5, 4, 7, 6, 4, 2, 6, 7, 2, 7, 3,
											 4, 5, 1, 0, 4, 1, 5, 6, 2, 5, 2, 1, 4, 3, 7, 0, 3, 4};

// This unit's pi, in .rdata (maths.h g_pi as emitted here); match-only name so reccmp pairs it.
// GLOBAL: LEGORACERS2 0x535d0c
static const float c_pi = 3.1415927f;

// Turn angle of FUN_004b73d0, in degrees.
// GLOBAL: LEGORACERS2 0x535f70
const float g_aiTurnDegrees = 45.0f;

// GLOBAL: LEGORACERS2 0x679bc8
cKillSphereFactory g_killSphereFactory = cKillSphereFactory("cKillSphere");

// GLOBAL: LEGORACERS2 0x679b88
cKillBoxFactory g_killBoxFactory = cKillBoxFactory("cKillBox");

// GLOBAL: LEGORACERS2 0x679be8
cKillSphereSupervisorFactory g_killSphereSupervisorFactory = cKillSphereSupervisorFactory("cKillSphereSupervisor");

// GLOBAL: LEGORACERS2 0x679c08
cAISectionFactory g_aiSectionFactory = cAISectionFactory("cAISection");

// GLOBAL: LEGORACERS2 0x679ba8
cAIQuadFactory g_aiQuadFactory = cAIQuadFactory("cAIQuad");

// GLOBAL: LEGORACERS2 0x679c28
cAISupervisorFactory g_aiSupervisorFactory = cAISupervisorFactory("cAISupervisor");

// The development-build sphere / box volumes register with this by name.
#define FIND_KILL_SUPERVISOR() ((cKillSphereSupervisor*) FUN_004a37f0(&sName24("KillSphereSupervisor"), 0, 0))

// ---------------------------------------------------------------------------
// cKillSphere
// ---------------------------------------------------------------------------

// FUNCTION: LEGORACERS2 0x4b5020
void cKillSphere::FUN_004a2f10()
{
	if ((m_flags & 0x800000) == 0) {
		if (!FUN_0049a760()->VTable0x14()) {
			if ((m_flags & 4) != 4) {
				m_flags |= 4;
			}

			cKillSphereSupervisor* sup = FIND_KILL_SUPERVISOR();
			sup->FUN_004b5510(this);
			cObject::FUN_004a2f10();
			return;
		}

		if ((m_flags & 4) != 0) {
			m_flags &= ~4;
		}
	}

	cObject::FUN_004a2f10();
}

// FUNCTION: LEGORACERS2 0x4b50a0
void cKillSphere::FUN_004a2fe0()
{
	cObject::FUN_004a2fe0();
	if (!FUN_0049a760()->VTable0x14()) {
		cKillSphereSupervisor* supervisor = FIND_KILL_SUPERVISOR();
		if (supervisor) {
			supervisor->FUN_004b5570(this);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4b50f0
int cKillSphere::VTable0x18(float p_time)
{
	if (FUN_0049a760()->VTable0x14()) {
		if (!((sObjectDesc*) &m_flags)->FUN_004a3140()) {
			FUN_004e8b60(0);
			sColour colour(0x80, 0xc8, 0xff, 0x80);
			FUN_004e8b40(&colour);
			FUN_004e8a80(&m_pos, m_radius);
		}
	}

	return 0;
}

// ---------------------------------------------------------------------------
// cKillBox
// ---------------------------------------------------------------------------

// FUNCTION: LEGORACERS2 0x4b5150
void cKillBox::FUN_004a2f10()
{
	if ((m_flags & 0x800000) == 0) {
		if (FUN_0049a760()->VTable0x14()) {
			m_verts = (float*) cMemManager::GetInstance()->Alloc(0x60, "KillBox Vis Mesh vertices");
			*(sKillBoxCorners*) m_verts = g_killBoxCorners;

			for (int i = 0; i < 8; i++) {
				float* v = &m_verts[i * 3];
				v[0] = m_size.m_x * 0.5f * v[0];
				v[1] = m_size.m_y * 0.5f * v[1];
				v[2] = m_size.m_z * 0.5f * v[2];
				v[0] = v[0] + m_pos.m_x;
				v[1] = v[1] + m_pos.m_y;
				v[2] = v[2] + m_pos.m_z;
			}

			if ((m_flags & 4) != 0) {
				m_flags &= ~4;
			}
		}

		if (!FUN_0049a760()->VTable0x14()) {
			if ((m_flags & 4) != 4) {
				m_flags |= 4;
			}

			FIND_KILL_SUPERVISOR()->FUN_004b5540(this);
		}
	}

	cObject::FUN_004a2f10();
	m_halfSize.m_x = m_size.m_x;
	m_halfSize.m_y = m_size.m_y;
	m_halfSize.m_z = m_size.m_z;
	m_halfSize.m_x = m_halfSize.m_x * 0.5f;
	m_halfSize.m_y = m_halfSize.m_y * 0.5f;
	m_halfSize.m_z = m_halfSize.m_z * 0.5f;
}

// FUNCTION: LEGORACERS2 0x4b52b0
void cKillBox::FUN_004a2fe0()
{
	cObject::FUN_004a2fe0();
	if (!FUN_0049a760()->VTable0x14()) {
		cKillSphereSupervisor* supervisor = FIND_KILL_SUPERVISOR();
		if (supervisor) {
			supervisor->FUN_004b5590(this);
		}
	}

	if (FUN_0049a760()->VTable0x14() && m_verts) {
		cMemManager* mm = cMemManager::GetInstance();
		mm->Free(m_verts);
	}
}

// FUNCTION: LEGORACERS2 0x4b5330
int cKillBox::VTable0x18(float p_time)
{
	if (FUN_0049a760()->VTable0x14()) {
		if (!((sObjectDesc*) &m_flags)->FUN_004a3140()) {
			FUN_004e8b60(0);
			sColour colour(0x80, 0xc8, 0xff, 0x80);
			FUN_004e8b40(&colour);
			FUN_004e8900((int) m_verts, (int) g_killBoxIndices, 8, 12);
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4b53a0
int cKillBox::FUN_004b53a0(float* p_pos)
{
	sVec3 d = *(sVec3*) p_pos;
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
void cKillSphereSupervisor::FUN_004a2f10()
{
	int i;
	for (i = 0; i < 0x40; i++) {
		m_spheres[i] = 0;
	}

	for (i = 0; i < 0x40; i++) {
		m_boxes[i] = 0;
	}

	cObject::FUN_004a2f10();
}

// FUNCTION: LEGORACERS2 0x4b54c0
void cKillSphereSupervisor::FUN_004a2fe0()
{
	int i;
	for (i = 0; i < 0x40; i++) {
		if (m_spheres[i]) {
			m_spheres[i]->FUN_004a2fe0();
		}
	}

	for (i = 0; i < 0x40; i++) {
		if (m_boxes[i]) {
			m_boxes[i]->FUN_004a2fe0();
		}
	}

	cObject::FUN_004a2fe0();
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
int cKillSphereSupervisor::FUN_004b55c0(float* p_pos)
{
	int found = 0;
	int i = 0;
	cKillSphere** sphere = m_spheres;
	while (!found) {
		cKillSphere* s = *sphere;
		if (s) {
			sVec3 d = *(sVec3*) p_pos;
			d.m_x = d.m_x - s->m_pos.m_x;
			d.m_y = d.m_y - s->m_pos.m_y;
			d.m_z = d.m_z - s->m_pos.m_z;
			if (d.FUN_inline_LengthSqZyx() < s->m_radiusSq) {
				found = 1;
			}
		}

		i++;
		sphere++;
		if (i >= 0x40) {
			break;
		}
	}

	i = 0;
	cKillBox** box = m_boxes;
	while (!found) {
		if (*box && (*box)->FUN_004b53a0(p_pos)) {
			found = 1;
		}

		i++;
		box++;
		if (i >= 0x40) {
			break;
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
void cAISection::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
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

	if (!FUN_0049a760()->VTable0x14()) {
		unsigned char group = (unsigned char) (desc->m_flags >> 5);
		cBitSet mask;
		unsigned int fill = 0;
		if (group == 0xfc) {
			fill = 0xffffffff;
		}

		for (i = 0; i < 8; i++) {
			mask.m_bits[i] = fill;
		}

		if (group != 0xfc) {
			mask.FUN_004a3a60(group);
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

// Material and texture ids of the quad (created by cAIQuad::FUN_004b5a60, freed by FUN_004a2fe0).
// GLOBAL: LEGORACERS2 0x679bc4
short g_aiQuadMaterial;

// GLOBAL: LEGORACERS2 0x679c44
short g_aiQuadTexture;

// FUNCTION: LEGORACERS2 0x4b57f0
cAIQuad::cAIQuad(sObjectDesc* p_desc) : cObject(9, p_desc, 0), m_model(0)
{
	sVec3* p = m_corners;
	for (int i = 4; i > 0; i--) {
		*p++ = g_unk0x6e4e20;
	}
}

// FUNCTION: LEGORACERS2 0x4b5a50
cAIQuad::~cAIQuad()
{
}

// FUNCTION: LEGORACERS2 0x4b5880
void cAIQuad::FUN_004a2f10()
{
	if (FUN_0049a760()->VTable0x14()) {
		sAIQuadDesc* desc = (sAIQuadDesc*) m_desc;
		for (int i = 0; i < 4; i++) {
			m_corners[i] = desc->m_corners[i];
		}

		m_unk0x8c = desc->m_unk0x64;
		float zero[3];
		m_model = 0;
		zero[0] = 0.0f;
		zero[1] = 0.0f;
		zero[2] = 0.0f;
		FUN_004aa410(g_aiQuadModelName.m_name, zero, (float*) &g_splineIdentity, 1);
		m_model = new cModel;
		FUN_004b5a60();
		m_unk0x48->m_unk0x08 = m_model;
	}

	cObject::FUN_004a2f10();

	sAIQuadDesc* desc = (sAIQuadDesc*) m_desc;
	for (int i = 0; i < 4; i++) {
		m_corners[i] = desc->m_corners[i];
	}

	m_unk0x8c = desc->m_unk0x64;
	if (desc->m_unk0x96 == 1) {
		desc->m_unk0x96 = 100;
	}
}

// FUNCTION: LEGORACERS2 0x4b59f0
void cAIQuad::FUN_004a2fe0()
{
	if (FUN_0049a760()->VTable0x14() && m_unk0x48) {
		m_unk0x48->FUN_004a9b40();
		FUN_004aa530();
		g_renderer->FUN_004c1050(g_aiQuadMaterial);
		g_renderer->FUN_004c0ee0(g_aiQuadTexture, 1);
	}

	cObject::FUN_004a2fe0();
}

// 10000.0f, the radius of the generated models (also spline.cpp); defined after its users so that
// it is loaded, not folded, as in the original.
extern const float g_unk0x535458;

// The layer header reset (mask, count, flag 7), through the layers' address as in the original.
static inline void FUN_inline_ResetLayers(sModelMeshLayers* p_layers)
{
	p_layers->m_mask = 0;
	p_layers->m_count = 0;
	p_layers->m_unk0x07 = 1;
}

// Appends one layer through the out-of-line setter 0x4b5fd0 (the mask bit is the layer id).
static inline void FUN_inline_AddLayer(sModelMeshLayers* p_layers, int p_id, int p_texture, unsigned char p_a, unsigned char p_b)
{
	if (p_layers->m_count < 4) {
		p_layers->m_layers[p_layers->m_count++].FUN_004b5fd0(p_id, p_texture, p_a, p_b);
		p_layers->m_mask |= 1 << p_id;
	}
}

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

// FUNCTION: LEGORACERS2 0x4b5a60
void cAIQuad::FUN_004b5a60()
{
	sRendererMaterialDesc material;
	material.m_diffuse = sColour(255, 255, 255, 255);
	material.m_ambient = sColour(255, 255, 255, 255);
	material.m_specular = sColour(255, 255, 255, 255);
	material.m_emissive = 0.8f;
	material.m_power = 0.2f;
	material.m_opacity = 0;
	material.m_blend = 0;
	g_aiQuadMaterial = g_renderer->FUN_004be050((sMaterialParams*) &material, 1);
	g_aiQuadTexture = g_renderer->FUN_004c0b70("Game Data\\Editor Only\\Common\\Textures\\AI.tga", 0, -1, 1, 1);

	m_model->m_magic = 0x314c444d; // "MDL1"
	cModel* model = m_model; // match-only: the original holds the model across the group allocation
	model->m_numGroups = 1;
	model->m_groups = new sModelGroup[1];
	model->m_groups[0].m_unk0x00 = 1;
	m_model->m_groups[0].m_numMeshes = 1;
	m_model->m_groups[0].m_meshes = new sModelMesh[1];
	m_model->m_groups[0].m_meshes[0].m_unk0x04 = g_aiQuadMaterial;
	FUN_inline_ResetLayers(&m_model->m_groups[0].m_meshes[0].m_layers);
	FUN_inline_AddLayer(&m_model->m_groups[0].m_meshes[0].m_layers, 0, g_aiQuadTexture, 0, 0);
	m_model->m_groups[0].m_meshes[0].m_unk0x00 = 4;
	m_model->m_groups[0].m_meshes[0].m_unk0x02 = 4;
	sModelMesh* mesh = m_model->m_groups[0].m_meshes;
	mesh->m_unk0x0c = (cVertexBufferView*) ((cDisplay*) g_unk0x549dfc)->FUN_004e94b0(0xb, (unsigned short) mesh->m_unk0x02, 1, 0);

	sVertexSource source;
	source.FUN_004b5f10(0xb, 4, 1, 4);
	cMemManager* mm = cMemManager::GetInstance();
	source.m_data = (char*) mm->Alloc(source.m_count * source.m_stride, "cSourceVertexBuffer");
	*(unsigned short*) source.m_unk0x1c = 1;

	sVec3 up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;

	*(sVec3*) (source.m_data + source.m_positionOffset) = m_corners[0];
	*(sVec3*) (source.m_data + source.m_normalOffset) = up;
	*(sVec2*) (source.m_texCoordOffset + source.m_data) = sVec2(0.0f, 0.0f);

	*(sVec3*) (source.m_data + source.m_stride + source.m_positionOffset) = m_corners[1];
	*(sVec3*) (source.m_normalOffset + source.m_data + source.m_stride) = up;
	*(sVec2*) (source.m_texCoordOffset + source.m_data + source.m_stride) = sVec2(1.0f, 0.0f);

	*(sVec3*) (source.m_data + source.m_stride * 2 + source.m_positionOffset) = m_corners[2];
	*(sVec3*) (source.m_normalOffset + source.m_stride * 2 + source.m_data) = up;
	*(sVec2*) (source.m_texCoordOffset + source.m_stride * 2 + source.m_data) = sVec2(1.0f, 1.0f);

	*(sVec3*) (source.m_data + source.m_stride * 3 + source.m_positionOffset) = m_corners[3];
	*(sVec3*) (source.m_normalOffset + source.m_stride * 3 + source.m_data) = up;
	*(sVec2*) (source.m_texCoordOffset + source.m_stride * 3 + source.m_data) = sVec2(0.0f, 1.0f);

	((cVertexBuffer*) m_model->m_groups[0].m_meshes[0].m_unk0x0c)->FUN_004e9960(&source, 0);
	float radius = g_unk0x535458; // match-only: the original loads the constant as a float (fld/fstp)
	m_model->m_radius = radius;

	mesh = m_model->m_groups[0].m_meshes;
	mesh->m_unk0x10 = g_renderer->VTable0x100(0, (unsigned short) mesh->m_unk0x00 * 3);
	if (m_model->m_groups[0].m_meshes[0].m_unk0x10->VTable0x04(0, (unsigned short) m_model->m_groups[0].m_meshes[0].m_unk0x00 * 3, 1) == 1) {
		// Four triangles: both windings of the two triangles of the quad.
		short indices[12] = {0, 1, 2, 0, 2, 1, 0, 2, 3, 0, 3, 2};
		cIndexBufferView* ib = m_model->m_groups[0].m_meshes[0].m_unk0x10;
		FUN_inline_CopyBytes(ib->m_unk0x14, indices, 0x18);
		ib->m_unk0x14 = (short*) ((char*) ib->m_unk0x14 + 0x18);
		m_model->m_groups[0].m_meshes[0].m_unk0x10->VTable0x08(1, 1);
	}

	if (*(unsigned short*) source.m_unk0x1c && source.m_data) {
		mm = cMemManager::GetInstance(); mm->Free(source.m_data);
	}
}

// FUNCTION: LEGORACERS2 0x4b5f10
void sVertexSource::FUN_004b5f10(unsigned short p_flags, short p_count, int p_texCount, int p_align)
{
	m_stride = 0;
	m_count = p_count;
	m_texCount = p_texCount;
	m_flags = p_flags;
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

// FUNCTION: LEGORACERS2 0x4b5fd0
void sUnk0x08::FUN_004b5fd0(int p_id, short p_texture, unsigned char p_a, unsigned char p_b)
{
	m_unk0x00 = p_id;
	m_unk0x04.m_unk0x00 = p_texture;
	m_unk0x04.m_unk0x02 = p_a;
	m_unk0x04.m_unk0x03 = p_b;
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
void cAISupervisor::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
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
cObject* cAISupervisor::FUN_004b60d0(int p_car, sName24 p_className, int p_extra)
{
	sObjectDescHeader desc(0, sName24("NoName"), sName24(g_unk0x553888));
	desc.m_name = p_className;
	cObject* object = g_objectFactoryList.FUN_004bd1b0((const char*) &p_className, 0x34, (sObjectDesc*) &desc, 1);
	m_agents[m_agentCount] = (sAIAgent*) object;
	m_agents[m_agentCount]->m_supervisor = this;
	m_agents[m_agentCount]->m_car = (cGeneralMobile*) p_car;
	m_agents[m_agentCount]->m_unk0x64 = p_extra;
	m_agentCount++;
	return (cObject*) m_agents[m_agentCount - 1];
}

// FUNCTION: LEGORACERS2 0x4b61b0
void cAISupervisor::FUN_004b61b0(int p_car, int p_newCar)
{
	sAIAgent* agent = FUN_004b61f0(p_car);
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
sAIAgent* cAISupervisor::FUN_004b61f0(int p_car)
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

// FUNCTION: LEGORACERS2 0x4b6230
void cAISupervisor::FUN_004b6230(cAISection** p_section, int* p_quad, float* p_pos, float* p_dir, int p_forward, int p_a6, int p_a7)
{
	cAISection* section = *p_section;
	int steps = 0;
	int quad = *p_quad;
	cAISection* lastSection;
	int lastQuad;

	do {
		lastQuad = quad;
		lastSection = section;
		if (!p_forward) {
			if (quad == 0) {
				FUN_004b6450(&section, p_pos, p_dir, 0, p_a6, p_a7);
				quad = 7;
			}
			else {
				quad = quad - 1;
			}
		}
		else if (quad == 7) {
			FUN_004b6450(&section, p_pos, p_dir, 1, p_a6, p_a7);
			quad = 0;
		}
		else {
			quad = quad + 1;
		}

		sAIQuadRec* rec = &lastSection->m_quads[lastQuad];
		float width = rec->m_width0;
		if (rec->m_width1 < width) {
			width = rec->m_width1;
		}

		float dx = p_pos[0] - rec->m_pos.m_x;
		float dy = p_pos[1] - rec->m_pos.m_y;
		float dz = p_pos[2] - rec->m_pos.m_z;
		float distSq = dx * dx + dy * dy + dz * dz;
		if (!(distSq <= width * width + 40.0f)) {
			sAIQuadRec* next = &section->m_quads[quad];
			float cx = p_pos[0];
			float cy = p_pos[1];
			float cz = p_pos[2] - next->m_pos.m_z;
			if (!(distSq <= (cx - next->m_pos.m_x) * (cx - next->m_pos.m_x) + ((cy - next->m_pos.m_y) * (cy - next->m_pos.m_y) + cz * cz))) {
				continue;
			}
		}

		float tx = rec->m_dir.m_x;
		float ty = rec->m_dir.m_y;
		float tz = rec->m_dir.m_z;
		if (p_forward == 0) {
			tx = tx * -1.0f;
			ty = ty * -1.0f;
			tz = tz * -1.0f;
		}

		if (tx * dx + dy * ty + dz * tz < 0.0f) {
			break;
		}

		steps++;
	} while (steps < 100);

	*p_section = lastSection;
	*p_quad = lastQuad;
}

// FUNCTION: LEGORACERS2 0x4b6450
void cAISupervisor::FUN_004b6450(cAISection** p_section, float* p_pos, float* p_dir, int p_forward, int p_flag, int p_agent)
{
	int agentSection = 0;
	int* list;
	int n;
	int* p;

	if (p_forward == 0) {
		list = (*p_section)->m_prev;
	}
	else {
		list = (*p_section)->m_next;
	}

	n = 0;
	p = list;
	do {
		if (*p == 0) {
			break;
		}

		n++;
		p++;
	} while (n < 8);

	if (n < 2) {
		*p_section = m_sections[*list - 1];
		return;
	}

	float* score = m_scratch;
	int i;
	for (i = 0; i < 8; i++) {
		score[i] = -1.0f;
	}

	if (p_agent == 0) {
		p = list;
		i = 8;
		do {
			if (*p != 0) {
				cAISection* candidate = m_sections[*p - 1];
				((sVec3*) p_dir)->FUN_004a4c80();
				float tx;
				float ty;
				float tz;
				if (p_forward == 0) {
					tx = -candidate->m_quads[7].m_dir.m_x;
					ty = candidate->m_quads[7].m_dir.m_y;
					tz = -candidate->m_quads[7].m_dir.m_z;
				}
				else {
					tx = candidate->m_quads[0].m_dir.m_x;
					ty = candidate->m_quads[0].m_dir.m_y;
					tz = candidate->m_quads[0].m_dir.m_z;
				}

				float dot = tx * p_dir[0] + tz * p_dir[2] + ty * p_dir[1];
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

				*score = dot;
				if (candidate->m_unk0xa0 != 0 && agentSection == 0) {
					agentSection = *p;
					*score = 10000.0f;
				}
			}

			p++;
			score++;
			i--;
		} while (i != 0);

		if (agentSection != 0 && p_flag != 0) {
			*p_section = m_sections[agentSection - 1];
			return;
		}
	}
	else {
		sAIAgent* agent = FUN_004b61f0(p_agent);
		if (agent) {
			cAISection* target = agent->m_section;
			p = list;
			i = 8;
			do {
				if (*p != 0) {
					*score = (float) FUN_004b66f0(m_sections[*p - 1], target, 0, 0);
				}

				p++;
				score++;
				i--;
			} while (i != 0);
		}
	}

	float best = m_scratch[0];
	int bestIndex = *list;
	i = 7;
	score = &m_scratch[1];
	do {
		list++;
		if (0.0f <= *score && *score < best) {
			bestIndex = *list;
			best = *score;
		}

		score++;
		i--;
	} while (i != 0);

	*p_section = m_sections[bestIndex - 1];
}

// FUNCTION: LEGORACERS2 0x4b66f0
int cAISupervisor::FUN_004b66f0(cAISection* p_from, cAISection* p_to, int p_dist, int p_depth)
{
	if (p_from == p_to) {
		return p_dist;
	}

	int scores[8];
	cAISection* section = p_from;
	do {
		int n = 0;
		int* p = section->m_next;
		do {
			if (*p == 0) {
				break;
			}

			n++;
			p++;
		} while (n < 8);

		if (n > 1) {
			if (p_dist > 10) {
				return 10000;
			}

			if (p_depth > 2) {
				return 10000;
			}

			int* out = scores;
			p = section->m_next;
			int i = 8;
			do {
				if (*p - 1 < 0) {
					*out = 10000;
				}
				else {
					*out = FUN_004b66f0(m_sections[*p - 1], p_to, p_dist, p_depth + 1);
				}

				p++;
				out++;
				i--;
			} while (i != 0);

			int best = 10000;
			out = scores;
			i = 8;
			do {
				if (*out < best) {
					best = *out;
				}

				out++;
				i--;
			} while (i != 0);

			return best;
		}

		p_dist++;
		if (section == p_to) {
			return p_dist;
		}

		section = m_sections[section->m_next[0] - 1];
		if (section == p_from) {
			return 10000;
		}
	} while (true);
}

// FUNCTION: LEGORACERS2 0x4b67f0
void cAISupervisor::FUN_004b67f0(cAISection** p_section, int* p_quad, float* p_pos, int p_forward, float* p_out, int p_a6, sVec3 p_dir)
{
	cAISection* section = *p_section;
	int quad = *p_quad;
	int i = 4;
	sVec3 sum = section->m_quads[quad].m_dir;
	do {
		if (p_forward == 0) {
			if (quad == 0) {
				FUN_004b6450(&section, p_pos, (float*) &p_dir, 0, p_a6, 0);
				quad = 7;
			}
			else {
				quad = quad - 1;
			}
		}
		else if (quad == 7) {
			FUN_004b6450(&section, p_pos, (float*) &p_dir, 1, p_a6, 0);
			quad = 0;
		}
		else {
			quad = quad + 1;
		}

		i--;
		sAIQuadRec* rec = &section->m_quads[quad];
		sum.m_x = rec->m_dir.m_x + sum.m_x;
		sum.m_y = sum.m_y + rec->m_dir.m_y;
		sum.m_z = rec->m_dir.m_z + sum.m_z;
	} while (i != 0);

	sum.m_x = sum.m_x * 0.2f;
	sum.m_y = sum.m_y * 0.2f;
	sum.m_z = sum.m_z * 0.2f;
	if (p_forward == 0) {
		sum.m_x = -sum.m_x;
		sum.m_z = -sum.m_z;
	}

	p_out[0] = sum.m_x;
	p_out[1] = sum.m_y;
	p_out[2] = sum.m_z;
}

// FUNCTION: LEGORACERS2 0x4b6930
void cAISupervisor::FUN_004b6930(cAISection** p_section, int* p_quad, float* p_pos)
{
	cAISection* section = *p_section;
	int quad = *p_quad;
	sAIQuadRec* rec = &section->m_quads[quad];
	int count = m_count;
	float bx = p_pos[0] - rec->m_pos.m_x;
	float by = p_pos[1] - rec->m_pos.m_y;
	float bz = p_pos[2] - rec->m_pos.m_z;
	float bestDistSq = bx * bx + (by * by + bz * bz);
	if (count < 1) {
		*p_section = section;
		*p_quad = quad;
		return;
	}

	cAISection** list = m_sections;
	do {
		int j = 0;
		sAIQuadRec* r = &(*list)->m_quads[0];
		do {
			float dx = p_pos[0] - r->m_pos.m_x;
			float dy = p_pos[1] - r->m_pos.m_y;
			float dz = p_pos[2] - r->m_pos.m_z;
			float distSq = dx * dx + (dy * dy + dz * dz);
			if (distSq < bestDistSq) {
				section = *list;
				quad = j;
				bestDistSq = distSq;
			}

			j++;
			r++;
		} while (j < 8);

		list++;
		count--;
	} while (count != 0);

	*p_section = section;
	*p_quad = quad;
}

// FUNCTION: LEGORACERS2 0x4b6a60
int cAISupervisor::FUN_004b6a60(cAISection* p_a, int p_quadA, cAISection* p_b, int p_quadB, int p_unused, int p_flag)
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

	int forward = FUN_004b6b30(p_a, p_b, 0);
	int backward = FUN_004b6bc0(p_a, p_b, 0);
	if (forward == 9 && backward == 9) {
		return p_flag == 0;
	}

	return forward <= backward;
}

// FUNCTION: LEGORACERS2 0x4b6b30
int cAISupervisor::FUN_004b6b30(cAISection* p_from, cAISection* p_to, int p_depth)
{
	int result = -1;
	int i = 8;
	int* list = p_from->m_next;
	int* p = list;
	do {
		if (*p == p_to->m_index) {
			result = 0;
		}

		p++;
		i--;
	} while (i != 0);

	if (result == 0) {
		return p_depth;
	}

	if (p_depth == 5) {
		return 9;
	}

	i = 0;
	while (*list == 0 || (result = FUN_004b6b30(m_sections[*list - 1], p_to, p_depth + 1), result == 9)) {
		i++;
		list++;
		if (i > 7) {
			return result;
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4b6bc0
int cAISupervisor::FUN_004b6bc0(cAISection* p_from, cAISection* p_to, int p_depth)
{
	int result = -1;
	int i = 8;
	int* list = p_from->m_prev;
	int* p = list;
	do {
		if (*p == p_to->m_index) {
			result = 1;
		}

		p++;
		i--;
	} while (i != 0);

	if (result == 1) {
		return p_depth;
	}

	if (p_depth == 5) {
		return 9;
	}

	i = 0;
	while (*list == 0 || (result = FUN_004b6bc0(m_sections[*list - 1], p_to, p_depth + 1), result == 9)) {
		i++;
		list++;
		if (i > 7) {
			return result;
		}
	}

	return result;
}

// ---------------------------------------------------------------------------
// Factories (static initialisers 0x4b6c50 / 0x4b6c60 ...: see the globals above)
// ---------------------------------------------------------------------------

// FUNCTION: LEGORACERS2 0x4b6c80
cObject* cAISupervisorFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cAISupervisor(p_desc);
}

// FUNCTION: LEGORACERS2 0x4b6cb0
int cAISupervisorFactory::VTable0x0c(void* p_buffer, int* p_size, int p_c, unsigned int p_bufferSize)
{
	if (p_c < 2) {
		sObjectDesc* desc = (sObjectDesc*) p_buffer;
		sprintf(desc->m_name.m_name, "AI Supervisor Layer %i", (desc->m_flags >> 5) & 0xff);
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4b6d20
cObject* cAISectionFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cAISection(p_desc);
}

// FUNCTION: LEGORACERS2 0x4b6d90
cObject* cAIQuadFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cAIQuad(p_desc);
}

// FUNCTION: LEGORACERS2 0x4b6df0
cObject* cKillSphereFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cKillSphere((sKillSphereDesc*) p_desc);
}

// FUNCTION: LEGORACERS2 0x4b6ea0
cObject* cKillBoxFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cKillBox((sKillBoxDesc*) p_desc);
}

// FUNCTION: LEGORACERS2 0x4b6f70
cObject* cKillSphereSupervisorFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cKillSphereSupervisor(p_desc);
}

// ---------------------------------------------------------------------------
// AI agent helpers (methods of the controller object, compiled in this unit)
// ---------------------------------------------------------------------------

// FUNCTION: LEGORACERS2 0x4b6fa0
void cAIAgent::FUN_004b6fa0()
{
	cGeneralMobile& car = *m_car;
	sVec3* carPos = car.GetPos();
	float px = carPos->m_x;
	float py = carPos->m_y;
	cUnk0x54* carBody = car.cObject::m_unk0x54;
	float pz = carPos->m_z;

	sAINear* entry = m_near;
	for (; entry != &m_near[32]; entry++) {
		entry->m_dist = 0.0f;
		entry->m_dot = 0.0f;
		entry->m_body = 0;
	}

	m_nearCount = 0;
	cObjectList::FUN_004a2dd0();
	entry = m_near;
	cObject** list = g_collidableList;
	for (int n = g_collidableCount; n > 0; n--) {
		cObject* object = *list;
		cUnk0x54* body = object->m_unk0x54;
		sAINear* next = entry;
		if (body && (unsigned char) (object->m_flags >> 13) != 1 && object->m_unk0x48 && body != carBody &&
			(cUnk0x54*) body->VTable0x28() != carBody) {
			sVec3* pos = body->VTable0x14();
			float dx = pos->m_x - px;
			float dy = pos->m_y - py;
			float dz = pos->m_z - pz;
			float distSq = dx * dx + dy * dy + dz * dz;
			if (distSq <= m_radiusSq) {
				entry->m_body = body;
				next = entry + 1;
				entry->m_dist = (float) sqrt(distSq);
				int count = m_nearCount;
				m_nearCount = count + 1;
				if (count + 1 > 0x1f) {
					break;
				}
			}
		}

		list++;
		entry = next;
	}

	sMatrix33* matrix = car.GetMatrix();
	sVec3 forward;
	forward.m_x = matrix->m_m[0][2];
	forward.m_y = matrix->m_m[1][2];
	forward.m_z = matrix->m_m[2][2];
	if (forward.m_x == 0.0f && forward.m_z == 0.0f) {
		forward.m_x = 0.0f;
		forward.m_y = 0.0f;
		forward.m_z = 1.0f;
	}
	else {
		forward.FUN_004a4c80();
	}

	int count = m_nearCount;
	if (count > 0) {
		sAINear* e = m_near;
		do {
			sVec3* pos = e->m_body->VTable0x14();
			float dx = pos->m_x - px;
			float dy = pos->m_y - py;
			float dz = pos->m_z - pz;
			if (dx == 0.0f && dz == 0.0f) {
				e->m_dot = 0.0f;
			}
			else {
				float dot = (dx * forward.m_x + dz * forward.m_z + dy * forward.m_y) / (float) sqrt(dx * dx + dy * dy + dz * dz);
				if (dot <= 1.0f) {
					if (dot < -1.0f) {
						dot = -1.0f;
					}
				}
				else {
					dot = 1.0f;
				}

				e->m_dot = dot;
			}

			e++;
			count--;
		} while (count != 0);
	}
}

// FUNCTION: LEGORACERS2 0x4b7250
float cAIAgent::FUN_004b7250(sVec3* p_target, float p_radius)
{
	float rhalf = p_radius * 0.5f;
	float chalf = m_car->cObject::m_unk0x50 * 0.5f;
	float radius = rhalf + chalf;
	sVec3 d = *p_target;
	sVec3* pos = m_car->GetPos();
	d.m_x = d.m_x - pos->m_x;
	d.m_y = d.m_y - pos->m_y;
	d.m_z = d.m_z - pos->m_z;
	if (d.m_x == 0.0f && d.m_z == 0.0f) {
		return 255.0f;
	}

	sVec3 velocity = m_car->m_unk0xc0;
	if (velocity.m_x == 0.0f && velocity.m_z == 0.0f) {
		return 255.0f;
	}

	float velocityLength = velocity.FUN_004a4c80();
	if (velocityLength < 1.0f) {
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
int cAIAgent::FUN_004b73d0(sVec3* p_pos, sVec3* p_dir, sVec3* p_axis)
{
	float angle = c_pi * g_unk0x530c58;
	angle *= g_aiTurnDegrees;
	sVec3 v = *p_pos;
	v.FUN_004a4c80();
	sVec3 left;
	sVec3 right;
	right = v;
	left = v;
	FUN_004a5d20(&left, p_axis, angle, 0);
	FUN_004a5d20(&right, p_axis, -angle, 0);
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
