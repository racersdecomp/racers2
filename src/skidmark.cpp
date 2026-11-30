#include "speedconv.h"
#include "skidmark.h"
#include <new.h>
#include <math.h>

// Static initialiser: 0x479bb0 (2 pi, from maths.h).

// FUNCTION: LEGORACERS2 0x479bc0
int sSkidQuad::FUN_00479bc0(sSkidMesh* p_mesh)
{
	Vector d = FUN_inline_Vec3(m_pos[3].m_x - m_pos[0].m_x, m_pos[3].m_y - m_pos[0].m_y, m_pos[3].m_z - m_pos[0].m_z);
	if (d.FUN_inline_LengthSq() < 0.0001f) {
		return 0;
	}

	cSkidVB* vb = p_mesh->m_vb;
	int bytes = m_id << 2;
	if (!vb->VTable0x04(bytes, 4, 1, 0)) {
		return 0;
	}
	vb->VTable0x4c(bytes);

	const Vector* pos = m_pos;
	const sSkidUV* uv = m_uv;
	const unsigned int* color = m_color;
	for (int i = 4; i != 0; i--) {
		vb->VTable0x78(pos);
		vb->VTable0x88(color);
		vb->VTable0x90(0, uv);
		vb->VTable0x50();
		color++;
		pos++;
		uv++;
	}
	vb->VTable0x08(1);
	return 1;
}

// FUNCTION: LEGORACERS2 0x479ca0
int cWheelTrack::CalculateDirections(const Vector* p_pos, const Vector* p_dir, Vector* p_side, Vector* p_delta)
{
	*p_delta = *p_pos;
	*p_delta -= m_last;
	float x = (p_dir->m_z * p_delta->m_y) - (p_delta->m_z * p_dir->m_y);
	float y = (p_delta->m_z * p_dir->m_x) - (p_dir->m_z * p_delta->m_x);
	p_side->m_z = (p_delta->m_x * p_dir->m_y) - (p_dir->m_x * p_delta->m_y);
	p_side->m_x = x;
	p_side->m_y = y;
	float len = (float) sqrt(x * x + y * y + p_side->m_z * p_side->m_z);
	if (len < 0.0001f) {
		return 0;
	}
	len = 1.0f / len;
	x = len * x;
	p_side->m_x = x;
	y = len * y;
	p_side->m_y = y;
	p_side->m_z = len * p_side->m_z;
	float half = m_width * 0.5f;
	float hx = x;
	float hy = y;
	p_side->m_x = hx * half;
	p_side->m_y = hy * half;
	p_side->m_z = p_side->m_z * half;
	if (Side.m_x * Side.m_x + Side.m_y * Side.m_y + Side.m_z * Side.m_z < 0.00001f) {
		m_a = m_last;
		m_b = m_last;
		m_a -= *p_side;
		m_b += *p_side;
	}
	m_last = *p_pos;
	Side = *p_side;
	Dir = *p_delta;
	return 1;
}

// FUNCTION: LEGORACERS2 0x479e80
cWheelTrack::cWheelTrack()
{
	m_width = 0.0f;
	m_a = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_b = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_color = sSkidColor(0, 0, 0, 0);
	m_last = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	Side = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	Dir = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_active = 0;
	m_index = 0;
	m_age = 0.0f;
}

// FUNCTION: LEGORACERS2 0x479f30
void cWheelTrack::Open(float p_width, const Vector* p_pos, int p_unused, const sSkidColor* p_color, cEffectSkidmarks* p_skid)
{
	m_width = p_width;
	m_a = *p_pos;
	m_b = *p_pos;
	m_color = *p_color;
	m_last = *p_pos;
	Side = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_active = 1;
	Dir = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_index = p_skid->FUN_0047a770();
}

// A texture coordinate pair built in place (the original builds each one in a stack temporary).
struct sSkidUVC : public sSkidUV {
	sSkidUVC(float p_u, float p_v)
	{
		m_u = p_u;
		m_v = p_v;
	}
};

// FUNCTION: LEGORACERS2 0x47a000
int cWheelTrack::GenerateStrip(sSkidQuad* p_quad, const Vector* p_pos, const Vector* p_dir, const unsigned int* p_color, cEffectSkidmarks* p_skid)
{
	Vector delta;
	Vector side;
	p_quad->m_id = m_index;
	if (!CalculateDirections(p_pos, p_dir, &side, &delta)) {
		return 0;
	}
	float len = delta.FUN_inline_LengthSqZyx();
	float scale = p_skid->FUN_0047a990();
	len = (float) sqrt(len);
	float width = m_width;
	float age = m_age;
	float t = len / width * scale + age;
	p_quad->m_pos[0] = m_a;
	p_quad->m_pos[1] = m_b;
	p_quad->m_pos[2] = *p_pos;
	p_quad->m_pos[3] = *p_pos;
	p_quad->m_pos[2] -= side;
	p_quad->m_pos[3] += side;
	p_quad->m_color[0] = *(unsigned int*) &m_color;
	p_quad->m_color[1] = *(unsigned int*) &m_color;
	p_quad->m_color[2] = *p_color;
	p_quad->m_color[3] = *p_color;
	p_quad->m_uv[0] = sSkidUVC(0.0f, m_age);
	p_quad->m_uv[1] = sSkidUVC(1.0f, m_age);
	p_quad->m_uv[2] = sSkidUVC(0.0f, t);
	p_quad->m_uv[3] = sSkidUVC(1.0f, t);
	if ((p_skid->m_flags & 3) == 0) {
		m_b = p_quad->m_pos[3];
		m_a = p_quad->m_pos[2];
		*(unsigned int*) &m_color = p_quad->m_color[2];
		m_age = t;
		m_index = p_skid->FUN_0047a770();
		return 1;
	}
	p_quad->m_id = m_index;
	return 1;
}

// FUNCTION: LEGORACERS2 0x47a200
void cWheelTrack::Close()
{
	m_width = 0.0f;
	m_a = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_b = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_last = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	Side = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	Dir = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_color = sSkidColor(0, 0, 0, 0);
	m_active = 0;
	m_index = 0;
}

// FUNCTION: LEGORACERS2 0x47a2b0
int FUN_0047a2b0(int p_n)
{
	if (p_n == 0) {
		return 1;
	}
	while ((p_n & 1) == 0) {
		p_n >>= 1;
	}
	return (p_n & ~1) == 0;
}

// FUNCTION: LEGORACERS2 0x47a2d0
cEffectSkidmarks::cEffectSkidmarks(eTrailType p_type, int p_maxQuads, int p_capacity)
	: m_type(p_type)
{
	m_flags = 0;
	m_capacity = p_capacity;
	m_used = 0;
	m_counter = 0;
	m_maxQuads = p_maxQuads;
	m_mask = p_maxQuads - 1;
	WheelTracks = 0;
	m_mesh = 0;
	if (!FUN_0047a2b0(p_maxQuads)) {
		Fatal("MaxQuads in Skidmark should be power of 2.");
	}
}

// Clear the counters and fill the vertex buffer with zeroed vertices.
// FUNCTION: LEGORACERS2 0x47a330
void cEffectSkidmarks::Reset()
{
	m_used = 0;
	m_counter = 0;
	cSkidVB* vb = m_mesh->m_vb;
	int count = m_maxQuads * 4;
	if (vb->VTable0x04(0, count, 1, 0) == 1) {
		vb->VTable0x4c(0);
		for (int i = count; i > 0; i--) {
			Vector pos;
			pos.m_x = 0;
			pos.m_y = 0;
			pos.m_z = 0;
			vb->VTable0x78(&pos);
			sSkidColor color;
			color.m_b = 0;
			color.m_g = 0;
			color.m_r = 0;
			color.m_a = 0;
			vb->VTable0x88((const unsigned int*) &color);
			sSkidUV uv;
			uv.m_u = 0;
			uv.m_v = 0;
			vb->VTable0x90(0, &uv);
			vb->VTable0x50();
		}
		vb->VTable0x08(1);
	}
}

#include "profile.h"

// The mesh is a render group: its destructor is cRenderGroup::~cRenderGroup (0x4a7cc0, model.cpp).
inline sSkidMesh::~sSkidMesh() { ((cRenderGroup*) this)->~cRenderGroup(); }

// The material parameters as this unit fills them (layout of sMaterialParams: the three colours as
// byte quads built as temporaries).
// SIZE 0x1c
struct sSkidMaterialParams {
	int m_blend;          // 0x00
	sColor m_diffuse;  // 0x04
	sColor m_ambient;  // 0x08
	sColor m_specular; // 0x0c
	float m_emissive;     // 0x10
	float m_power;        // 0x14
	float m_opacity;      // 0x18
};

// Stores a mesh count or id (16 bits) from an integer.
inline void FUN_inline_SkidSetShort(short* p_dst, int p_value)
{
	*p_dst = (short) p_value;
}

// The renderer.
// match-only: the original calls the vector constructor iterator for the new mesh's stage array,
// which needs four more inline call sites after the `new` than the natural helpers give (nested
// inline share, measured with empty inline calls: +1..+3 = a loop of direct constructor calls, +4 =
// the iterator). The three renderer uses and the index pointer go through accessors; which
// accessors the original really had is unknown.
inline cRenderer* FUN_inline_SkidRenderer()
{
	return g_renderer;
}

// match-only: low byte of a mesh flag word (model.h sModelMeshFlags) as a bit field: the original ORs the flag in
// through one.
struct sSkidMeshFlagByte {
	unsigned short m_unk0 : 8;
};

// Sets a flag bit of a mesh.
inline void FUN_inline_SkidSetFlag(sSkidMesh* p_mesh, int p_flag)
{
	((sSkidMeshFlagByte*) &p_mesh->m_unk0x06)->m_unk0 |= p_flag;
}

// The locked index data of an index buffer.
// match-only: one of the extra inline call sites (see FUN_inline_SkidRenderer).
inline short* FUN_inline_SkidIndices(cIndexBufferView* p_ib)
{
	return p_ib->m_unk0x10;
}

// Empties the stage list of a mesh.
inline void FUN_inline_SkidResetStages(sModelMeshLayers* p_layers)
{
	p_layers->m_mask = 0;
	p_layers->m_count = 0;
	p_layers->m_unk0x07 = 1;
}

// Appends a stage, written field by field into its slot.
inline void FUN_inline_SkidAddStage(sModelMeshLayers* p_layers, int p_id, int p_texture, int p_a, int p_b)
{
	if (p_layers->m_count < 4) {
		sUnk0x08* stage = &p_layers->m_layers[p_layers->m_count++];
		stage->m_unk0x00 = p_id;
		stage->m_unk0x04.m_unk0x00 = (short) p_texture;
		stage->m_unk0x04.m_unk0x02 = (unsigned char) p_a;
		stage->m_unk0x04.m_unk0x03 = (unsigned char) p_b;
		p_layers->m_mask |= 1 << p_id;
	}
}

// Initialise the effect: the segment pool, the material, the texture(s), and the mesh with its
// vertex buffer (4 vertices per quad) and index buffer (6 indices per quad).
// FUNCTION: LEGORACERS2 0x47a3f0
void cEffectSkidmarks::Initialise()
{
	if (IsInitialised() != 0) {
		Fatal("Skidmark Effects already initialised.");
	}

	WheelTracks = new cWheelTrack[m_capacity];
	m_counter = 0;
	m_used = 0;

	sSkidMaterialParams desc;
	desc.m_diffuse = sColor(0, 0, 0, 0);
	desc.m_ambient = sColor(0, 0, 0, 0);
	desc.m_specular = sColor(0, 0, 0, 0);
	desc.m_emissive = 0.0f;
	desc.m_opacity = 1.0f;
	desc.m_blend = 6;
	desc.m_power = 0.0f;
	m_tex = g_renderer->FUN_004be050((sMaterialParams*) &desc, 0);

	switch (m_type) {
	case tIceCracks:
		m_tex1 = g_renderer->LoadTexture("Game Data\\Common\\Textures\\Ice_Cracks\\IceCracks.tga", 0, -1, 1, 1);
		break;
	case tCorkScrewTrail:
		m_tex1 = g_renderer->LoadTexture("Game Data\\Common\\Textures\\CorkScrew_Furrow_01.tga", 0, -1, 1, 1);
		m_tex2 = g_renderer->LoadTexture("Game Data\\Common\\Textures\\CorkScrew_Furrow_02.tga", 0, -1, 1, 1);
		break;
	case tTyreSkidmarks:
		m_tex1 = g_renderer->LoadTexture("Game Data\\Common\\Effects\\Common\\Textures\\Roadmarks\\Skidmark1.tga", 0, -1, 1, 1);
		break;
	}

	m_mesh = new sSkidMesh;
	int numVerts = m_maxQuads * 4;
	int numIndices = m_maxQuads * 6;
	m_mesh->m_vb = (cSkidVB*) FUN_inline_SkidRenderer()->VTable0x44(0xd, numVerts, 1, 1);
	m_mesh->m_unk0x10 = FUN_inline_SkidRenderer()->VTable0x100(0, numIndices);
	FUN_inline_SkidSetShort(&m_mesh->m_unk0x04, m_tex);
	FUN_inline_SkidSetFlag(m_mesh, 0x40);
	FUN_inline_SkidSetFlag(m_mesh, 1);
	FUN_inline_SkidResetStages(&m_mesh->m_layers);
	FUN_inline_SkidAddStage(&m_mesh->m_layers, 0, m_tex1, 0, 3);

	short pattern[6] = {0, 1, 2, 2, 1, 3};
	cIndexBufferView* indices = (cIndexBufferView*) m_mesh->m_unk0x10;
	if (indices->VTable0x04(0, 0, 1) == 1) {
		short* index = FUN_inline_SkidIndices(indices);
		for (int i = 0; i < m_maxQuads; i++) {
			int base = i * 4;
			for (int k = 0; k < 6; k++) {
				*index++ = base + pattern[k];
			}
		}
		indices->VTable0x08(1, 1);
	}

	Reset();
	FUN_inline_SkidRenderer()->VTable0x48((cRenderGroup*) m_mesh);
}

// FUNCTION: LEGORACERS2 0x47a6d0
void cEffectSkidmarks::VTable0x10()
{
	if (!IsInitialised()) {
		Fatal("Skidmark Effect already shut down.");
	}
	cRenderGroup* mesh = (cRenderGroup*) m_mesh; // the skid mesh is a model mesh (0x4a7cc0 destructor)
	delete mesh;
	m_mesh = 0;
	switch (m_type) {
	case tTyreSkidmarks:
		((cRendererView*) gpRenderer)->UnloadTexture(m_tex1, 1);
		break;
	case tCorkScrewTrail:
		((cRendererView*) gpRenderer)->UnloadTexture(m_tex2, 1);
		((cRendererView*) gpRenderer)->UnloadTexture(m_tex1, 1);
		break;
	case tIceCracks:
		((cRendererView*) gpRenderer)->UnloadTexture(m_tex1, 1);
		break;
	}
	((cRendererView*) gpRenderer)->UnloadMaterial(m_tex);
	delete WheelTracks;
	WheelTracks = 0;
}

// FUNCTION: LEGORACERS2 0x47a770
int cEffectSkidmarks::FUN_0047a770()
{
	return m_mask & m_counter++;
}

// FUNCTION: LEGORACERS2 0x47a780
int cEffectSkidmarks::FUN_0047a780(int p_a, int p_b, int p_c, int p_d)
{
	int used = m_used;
	int i;
	for (i = 0; i < used; i++) {
		if (WheelTracks[i].m_active == 0) {
			WheelTracks[i].Open(*(float*) &p_a, (const Vector*) p_b, p_c, (const sSkidColor*) p_d, this);
			return i;
		}
	}
	if (used >= m_capacity) {
		return -1;
	}
	WheelTracks[used].Open(*(float*) &p_a, (const Vector*) p_b, p_c, (const sSkidColor*) p_d, this);
	m_used++;
	return used;
}

// FUNCTION: LEGORACERS2 0x47a810
int cEffectSkidmarks::FUN_0047a810()
{
	int n = m_counter;
	if (n > m_maxQuads) {
		n = m_maxQuads;
	}
	return n;
}

// FUNCTION: LEGORACERS2 0x47a820
void cEffectSkidmarks::AddSkidmark(int p_index, const Vector* p_pos, const Vector* p_dir, const unsigned int* p_color)
{
	sSkidQuad quad;
	if (((cRendererView*) gpRenderer)->m_unk0x4d0 > 5 && p_index >= 0) {
		if (WheelTracks[p_index].GenerateStrip(&quad, p_pos, p_dir, p_color, this)) {
			if (quad.FUN_00479bc0(m_mesh)) {
				int n = FUN_0047a810();
				m_mesh->m_count = (unsigned short) (n * 2);
				m_mesh->m_unk0x02 = (unsigned short) (n << 2);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x47a8a0
void cEffectSkidmarks::CloseSkidmark(int* p_index)
{
	if (*p_index >= 0) {
		WheelTracks[*p_index].Close();
		*p_index = -1;
	}
}

// FUNCTION: LEGORACERS2 0x47a8d0
int cEffectSkidmarks::VTable0x04()
{
	m_flags++;
	return 1;
}

// FUNCTION: LEGORACERS2 0x47a8e0
void cEffectSkidmarks::VTable0x08()
{
	if (m_mesh->m_count > 0) {
		cRendererDrawer* d = ((cRendererView*) gpRenderer)->m_drawer;
		cRendererDrawer* e = d;
		int n = e->m_unk0x1c - 1;
		int sh = d->m_unk0x14;
		cUnk0x549dfc* renderer = gpRenderer;
		((cRendererView*) renderer)->m_drawer->VTable0x00(4, 0, this, n << sh);
	}
}

// FUNCTION: LEGORACERS2 0x47a920
void cEffectSkidmarks::VTable0x0c(int)
{
	((cRendererView*) gpRenderer)->VTable0x34();
	((cRendererView*) gpRenderer)->VTable0x4c(m_mesh);
	if (m_type == tCorkScrewTrail) {
		int* r = (int*) ((cRenderer*) gpRenderer)->GetMaterial(m_mesh->m_unk0x04);
		r[0x12] = 2;
		FUN_inline_SetStageTex(&m_mesh->m_layers.m_layers[0], m_tex2);
		((cRendererView*) gpRenderer)->VTable0x4c(m_mesh);
		r[0x12] = 6;
		FUN_inline_SetStageTex(&m_mesh->m_layers.m_layers[0], m_tex1);
	}
}

// FUNCTION: LEGORACERS2 0x47a990
float cEffectSkidmarks::FUN_0047a990()
{
	switch (m_type) {
	case tTyreSkidmarks:
		return 4.0f;
	case tCorkScrewTrail:
		return 4.0f;
	case tIceCracks:
		return 1.0f;
	}
	return 1.0f;
}

// FUNCTION: LEGORACERS2 0x47a9b0
int cEffectSkidmarks::IsInitialised()
{
	return WheelTracks != 0;
}
