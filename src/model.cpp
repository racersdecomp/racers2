#define LR2_MODEL_UNIT
#include "speedconv.h"
#include "app.h"
#include "model.h"
#include "modelinstance.h"

#include "memmanager.h"
#include "carbuilderwheel.h"
#include "file.h"
#include <math.h>

#include <string.h>

// 0x4a7230 (jmp thunk) / 0x4a7240: compiler-generated dynamic initialiser of this unit's copy of
// maths.h's DOUBLE_PI (0x58a16c, pi at 0x53544c). Not annotated.

// Models beyond this distance from the camera are drawn with their second group.
// GLOBAL: LEGORACERS2 0x549bd8
float g_unk0x549bd8 = 0.2f;

// GLOBAL: LEGORACERS2 0x58a170
int g_unk0x58a170;

inline int FUN_inline_IsVisible(float p_radius, const Vector* p_pos)
{
	cCamera* camera = gpCurrentCamera;
	return camera->m_unk0x270[0].IsSphereClipped(p_pos, p_radius);
}

inline int FUN_inline_Light(float p_value)
{
	return FUN_inline_Renderer()->FUN_004bdf30(p_value);
}

inline Vector FUN_inline_Add(const Vector* p_a, const Vector* p_b)
{
	Vector result;
	result.m_x = p_a->m_x + p_b->m_x;
	result.m_y = p_b->m_y + p_a->m_y;
	result.m_z = p_b->m_z + p_a->m_z;
	return result;
}

static inline sUnk0x08* FUN_inline_FindLayer0(sModelMeshLayers* p_layers, int p_id)
{
	for (short i = 0; i < p_layers->m_count; i++) {
		if (p_layers->m_layers[i].m_unk0x00 == p_id) {
			return &p_layers->m_layers[i];
		}
	}

	return 0;
}

static inline sUnk0x08* FUN_inline_FindLayerM(cRenderGroup* p_mesh, int p_id)
{
	return FUN_inline_FindLayer0(&p_mesh->m_layers, p_id);
}

static inline void FUN_inline_Draw(cRenderer* p_renderer, cRenderObject* p_inst, cRenderGroup* p_mesh, int p_light)
{
	p_renderer->m_unk0x7c->VTable0x00(0, p_inst, p_mesh, p_light);
}

// FUNCTION: LEGORACERS2 0x4a7250
void cModel::Render(cRenderObject* p_inst)
{
	Vector pos;
	cUnk0x48View* inst = (cUnk0x48View*) p_inst;
	inst->m_unk0xb4.m_visible = FUN_inline_IsVisible(m_radius, &inst->m_pos);

	int unk;
	if (inst->m_unk0xd0) {
		unk = ((cRenderer*) gpRenderer)->FUN_004bdf00(p_inst->GetCentreOffset());
	}
	else {
		unk = FUN_inline_Light(inst->m_unk0xb8);
	}

	inst->m_unk0x04->VTable0x2c();

	int index = inst->m_unk0xbc < g_unk0x549bd8;
	if (g_unk0x58a170 == 1 && m_radius > 25.0f) {
		index = 0;
	}

	if (index >= m_numGroups) {
		index = m_numGroups - 1;
	}

	sModelGroup* group = &m_groups[index];

	if (inst->m_unk0xc0) {
		if (m_unk0x10) {
			group = m_unk0x10;
		}

		cRenderGroup* mesh = group->m_meshes;
		cRenderGroup* end = mesh + group->m_numMeshes;
		Vector* offset = group->m_unk0x0c;

		if (offset) {
			for (; mesh < end; mesh++, offset++) {
				pos = inst->FUN_inline_Offset(offset);
				int light = ((cRenderer*) gpRenderer)->FUN_004bdf30(gpCurrentCamera->GetZOrder(&pos));
				FUN_inline_Draw((cRenderer*) gpRenderer, p_inst, mesh, light);
			}
		}
		else {
			for (; mesh < end; mesh++) {
				FUN_inline_Draw((cRenderer*) gpRenderer, p_inst, mesh, unk);
			}
		}
	}
	else {
		cRenderGroup* mesh = group->m_meshes;
		cRenderGroup* end = mesh + group->m_numMeshes;

		for (; mesh < end; mesh++) {
			if (((cRenderer*) gpRenderer)->GetMaterial(mesh->m_unk0x04)->m_unk0x48) {
				FUN_inline_Draw((cRenderer*) gpRenderer, p_inst, mesh, unk);
			}
			else {
				sUnk0x08* layer = FUN_inline_FindLayerM(mesh, 0);
				int texture;
				if (!layer || (texture = layer->m_unk0x04.m_unk0x00) == -1) {
					texture = 0;
				}
				((cRenderer*) gpRenderer)->m_unk0x80->VTable0x00(0, p_inst, mesh, texture);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a74b0
int sCameraFrustum::IsSphereClipped(const Vector* p_pos, float p_radius)
{
	for (Vector* normal = m_normals; normal < m_normalsEnd; normal++) {
		Vector* point = normal + 6;
		float dist = (p_pos->m_x - point->m_x) * normal->m_x;
		dist += (p_pos->m_y - point->m_y) * normal->m_y;
		dist += (p_pos->m_z - point->m_z) * normal->m_z;
		if (dist < p_radius) {
			return 1;
		}
	}

	return 0;
}

// The radius goes through a by-value float parameter (X6): the original copies it through a stack slot.
inline void FUN_inline_Bounds(cRenderObject* p_inst, float p_radius, int p_unk, int* p_result)
{
	((cRenderer*) gpRenderer)->VTable0x3c(p_inst->GetCentreOffset(), p_radius, p_unk, p_result);
}

// Sets the hidden bit of a mesh's flags word through its own pointer, so the store stays ordered against the
// mesh's other fields (Q6).
static inline void FUN_inline_SetMeshHidden(cRenderGroup* p_mesh, int p_hidden)
{
	((sModelMeshFlagBits*) &p_mesh->m_flags)->m_hidden = p_hidden;
}

// FUNCTION: LEGORACERS2 0x4a7510
void cModel::RenderDirectly(cRenderObject* p_inst)
{
	cUnk0x48View* inst = (cUnk0x48View*) p_inst;
	int visible = FUN_inline_IsVisible(m_radius, &inst->m_pos);

	inst->m_unk0x04->VTable0x2c();

	int index = inst->m_unk0xbc < g_unk0x549bd8;
	if (g_unk0x58a170 == 1 && m_radius > 25.0f) {
		index = 0;
	}

	sModelGroup* group;
	if (index < m_numGroups) {
		group = &m_groups[index];
		((cRenderer*) gpRenderer)->m_unk0x4cc = p_inst;
	}
	else {
		group = &m_groups[m_numGroups - 1];
		((cRenderer*) gpRenderer)->m_unk0x4cc = p_inst;
	}

	((cRenderer*) gpRenderer)->VTable0x2c(&inst->m_rot, &inst->m_pos);

	if (inst->m_unk0xd0) {
		FUN_inline_Bounds(p_inst, m_bounds->m_radius, m_unk0x04, &inst->m_unk0xd4);
	}
	else {
		((cRenderer*) gpRenderer)->VTable0x3c(&inst->m_pos, inst->m_model->m_radius, m_unk0x04, &inst->m_unk0xd4);
	}

	cRenderGroup* mesh;
	cRenderGroup* end;
	if (inst->m_unk0xc0) {
		if (m_unk0x10) {
			group = m_unk0x10;
		}

		mesh = group->m_meshes;
		end = mesh + group->m_numMeshes;

		for (; mesh < end; mesh++) {
			FUN_inline_SetMeshHidden(mesh, !visible);

			sUnk0x4c06d0* material = ((cRenderer*) gpRenderer)->GetMaterial(mesh->m_unk0x04);
			int blended = material->m_unk0x48;
			float opacity = material->m_unk0x44;
			material->m_unk0x48 = 1;

			float alpha = *(float*) &inst->m_unk0xc0;
			if (blended == 1) {
				alpha = 1.0f - (1.0f - opacity) * (1.0f - alpha);
			}

			material->m_unk0x44 = alpha;
			((cRenderer*) gpRenderer)->VTable0x4c(mesh);
			material->m_unk0x44 = opacity;
			material->m_unk0x48 = blended;
		}
	}
	else {
		mesh = group->m_meshes;
		end = mesh + group->m_numMeshes;

		for (; mesh < end; mesh++) {
			FUN_inline_SetMeshHidden(mesh, !visible);

			if (!inst->m_unk0xb4.m_unk4) {
				((cRenderer*) gpRenderer)->VTable0x4c(mesh);
			}
			else {
				if ((*(unsigned int*) &inst->m_unk0xb4 & 0x20) == 0x20) {
					((cRenderer*) gpRenderer)->VTable0x4c(mesh);
				}

				sModelMeshLayers saved;
				int material = inst->m_unk0xa8;
				int oldMaterial;
				if (material != -1) {
					oldMaterial = mesh->m_unk0x04;
					mesh->m_unk0x04 = material;
				}

				if (inst->m_unk0xac.m_unk0x00 != -1) {
					saved = mesh->m_layers;
					mesh->m_layers.m_mask = 0;
					mesh->m_layers.m_count = 0;
					mesh->m_layers.m_unk0x07 = 1;
					mesh->m_layers.FUN_inline_Add(inst->m_unk0xac);
					((cRenderer*) gpRenderer)->VTable0x80(mesh);
				}

				((cRenderer*) gpRenderer)->VTable0x4c(mesh);

				if (inst->m_unk0xac.m_unk0x00 != -1) {
					mesh->m_layers = saved;
				}

				if (material != -1) {
					mesh->m_unk0x04 = oldMaterial;
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a7900
int sModelCacheEntry::IsModelSame(const char* p_name)
{
	if (!GetApp()->VTable0x14()) {
		return stricmp(p_name, m_name) == 0;
	}

	int len = strlen(p_name);
	int nameLen = strlen(m_name);

	if (strnicmp(p_name, m_name, len) == 0) {
		if (len == nameLen) {
			return 1;
		}

		if (m_name[nameLen - 1] == '~' && len == nameLen - 1) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4a79a0
void sModelCacheEntry::StoreNewRecord(cModel* p_model, const char* p_name)
{
	m_model = p_model;
	strcpy(m_name, p_name);
	m_refCount = 1;
}

// FUNCTION: LEGORACERS2 0x4a79e0
cModel* cModelCache::GetLoadedModelPointer(const char* p_name)
{
	for (unsigned int i = 0; i < m_count; i++) {
		if (!m_entries[i].m_model) {
			return 0;
		}

		if (m_entries[i].IsModelSame(p_name)) {
			return m_entries[i].m_model;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4a7a30
void cModelCache::StoreNewModel(cModel* p_model, const char* p_name)
{
	unsigned int i;
	for (i = 0; i < 0x200; i++) {
		if (!m_entries[i].m_model) {
			break;
		}
	}

	m_entries[i].StoreNewRecord(p_model, p_name);
	m_count++;
}

// FUNCTION: LEGORACERS2 0x4a7a70
int cModelCache::DeleteModel(cModel* p_model)
{
	unsigned int i;
	for (i = 0; i < m_count; i++) {
		if (m_entries[i].m_model == p_model) {
			break;
		}
	}

	if (m_entries[i].m_refCount > 1) {
		m_entries[i].m_refCount--;
		return 0;
	}

	m_count--;
	for (; i < m_count; i++) {
		m_entries[i] = m_entries[i + 1];
	}

	m_entries[i].FUN_inline_Clear();

	delete p_model;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4a7b20
void cModelCache::AddNewReference(cModel* p_model)
{
	unsigned int i;
	for (i = 0; i < m_count; i++) {
		if (m_entries[i].m_model == p_model) {
			break;
		}
	}

	m_entries[i].m_refCount++;
}

// Built by the compiler-generated static initialiser at 0x4a7b60 / 0x4a7b70.
// GLOBAL: LEGORACERS2 0x579168
cModelCache ModelTracker;

// FUNCTION: LEGORACERS2 0x4a7ba0
cModel::~cModel()
{
	m_resources.UnloadResources();

	if (m_unk0x40) {
		FUN_004b9890(&m_unk0x40);
		m_unk0x40 = 0;
	}

	SetShadowable(0, 0, 1);

	if (m_unk0x18) {
		delete m_unk0x18;
		m_unk0x18 = 0;
	}

	if (m_groups) {
		for (int i = m_numGroups - 1; i >= 0; i--) {
			m_groups[i].Delete();
		}

		delete m_groups;
	}

	FUN_inline_Renderer()->VTable0x160(this);
	m_resources.Shutdown();

	if (m_bounds) {
		delete m_bounds;
	}
}

// FUNCTION: LEGORACERS2 0x4a7c60
void sModelGroup::Delete()
{
	if (m_meshes) {
		delete[] m_meshes;
		m_meshes = 0;
	}

	if (m_unk0x0c) {
		delete m_unk0x0c;
		m_unk0x0c = 0;
	}

	m_numMeshes = 0;
}

// FUNCTION: LEGORACERS2 0x4a7cc0
cRenderGroup::~cRenderGroup()
{
	if (m_unk0x08) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->Free(m_unk0x08);
	}

	if (m_unk0x10) {
		m_unk0x10->VTable0x00();
	}

	if (m_unk0x0c) {
		m_unk0x0c->VTable0x00();
	}
}

// FUNCTION: LEGORACERS2 0x4a7d00
void cModel::ResetCollData(cUnk0x4fa8f0* p_data, unsigned int p_size)
{
	if (m_unk0x40) {
		FUN_004b9890(&m_unk0x40);
	}

	m_unk0x40 = p_data;
	m_unk0x44 = p_size;
}

inline int FUN_inline_ReadChunkHeader(cFile* p_file, int* p_tag, unsigned int* p_size)
{
	return p_file->FUN_004a2290(p_tag, 4, 1) && *p_tag && p_file->FUN_004a2290(p_size, 4, 1);
}

// FUNCTION: LEGORACERS2 0x4a7d40
cModel* cModel::FUN_004a7d40(const char* p_name, int p_collision, int p_unique, int p_unk)
{
	cModel* model;
	if (!p_unique && (model = ModelTracker.GetLoadedModelPointer(p_name)) != 0) {
		ModelTracker.AddNewReference(model);
		return model;
	}

	model = new cModel;

	int result;
	cFile file(p_name, 0, &result);
	if (!result) {
		return 0;
	}

	FUN_inline_Renderer()->SetDelayedTextureLoading(1);
	model->ReadModel(p_name, &file, p_unique, p_unk);

	int regenerate = 0;
	int tag;
	unsigned int size;
	while (FUN_inline_ReadChunkHeader(&file, &tag, &size)) {
		switch (tag) {
		case 0x30414853:
			model->ReadShadowInfo(&file, 0x30414853, size);
			break;
		case 0x304e4b53:
			model->m_unk0x18 = new cRenderSkin(model, &file);

			if (model->m_bounds) {
				Vector* corners = model->m_bounds->m_corners;
				Vector min;
				Vector max;
				min.m_x = 2147483648.0f;
				min.m_y = 2147483648.0f;
				min.m_z = 2147483648.0f;
				max.m_x = -2147483648.0f;
				max.m_y = -2147483648.0f;
				max.m_z = -2147483648.0f;

				int i;
				for (i = 0; i < 8; i++) {
					if (min.m_x > corners[i].m_x) {
						min.m_x = corners[i].m_x;
					}
					if (min.m_y > corners[i].m_y) {
						min.m_y = corners[i].m_y;
					}
					if (min.m_z > corners[i].m_z) {
						min.m_z = corners[i].m_z;
					}
					if (max.m_x < corners[i].m_x) {
						max.m_x = corners[i].m_x;
					}
					if (max.m_y < corners[i].m_y) {
						max.m_y = corners[i].m_y;
					}
					if (max.m_z < corners[i].m_z) {
						max.m_z = corners[i].m_z;
					}
				}

				Vector centre = max;
				centre.m_x -= min.m_x;
				centre.m_y -= min.m_y;
				centre.m_z -= min.m_z;
				centre.m_x *= 0.5f;
				centre.m_y *= 0.5f;
				centre.m_z *= 0.5f;
				centre.m_x += min.m_x;
				centre.m_y += min.m_y;
				centre.m_z += min.m_z;

				for (i = 0; i < 8; i++) {
					corners[i].m_x -= centre.m_x;
					corners[i].m_y -= centre.m_y;
					corners[i].m_z -= centre.m_z;
				}
			}
			break;
		case 0x444c4f43:
			if (p_collision == 1) {
				if (!model->ReadCollisionData(&file, 0x444c4f43, size)) {
					regenerate = 1;
				}
			}
			else {
				file.FUN_004a22e0(size);
			}
			break;
		default:
			file.FUN_004a22e0(size);
			break;
		}
	}

	file.Size();
	FUN_inline_Renderer()->SetDelayedTextureLoading(0);
	model->FinaliseRenderGroups();

	if (regenerate) {
		MyPrintf("Regenerate Collision for Model %s.", p_name);
		GetApp()->VTable0x8c((int) p_name, (int) model);
	}

	if (!p_unique) {
		ModelTracker.StoreNewModel(model, p_name);
	}

	return model;
}

// FUNCTION: LEGORACERS2 0x4a80c0
int cModel::ReadCollisionData(cFile* p_file, int p_tag, unsigned int p_size)
{
	ResetCollData(0, 0);
	if (p_tag != 0x444c4f43) {
		return 0;
	}

	m_unk0x44 = p_size;
	if (p_size == 0) {
		m_unk0x40 = 0;
		return 2;
	}

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_unk0x40 = (cUnk0x4fa8f0*) mm->GetMemory(m_unk0x44, "New Collision Data");
	p_file->FUN_004a2290(m_unk0x40, m_unk0x44, 1);
	return FUN_004b97f0(m_unk0x40) != 0;
}

// The vertex header read from the model file (0x28 bytes) and handed to the vertex buffer.
struct sModelVertexHeader {
	char m_unk0x00[8];
	int m_unk0x08;            // 0x08 as read from the file (the loader only keeps a running total of the counts)
	int m_unk0x0c;            // 0x0c
	int m_stride;             // 0x10 bytes per vertex
	char m_unk0x14[4];        // 0x14
	unsigned short m_flags;   // 0x18 vertex format bits
	unsigned short m_count;   // 0x1a number of vertices
	unsigned short m_unk0x1c; // 0x1c cleared after reading
	unsigned short m_unk0x1e; // 0x1e
	void* m_data;             // 0x20 the vertices (a temporary buffer)
	int m_unk0x24;            // 0x24
};

// Info read before the indices of a mesh (MDL1 and later).
struct sModelIndexInfo {
	int m_unk0x00;
	int m_type;  // 0: triangle list, 1 / 2: strips, 3: lines, 4: line strip, 5: points
	int m_count; // number of indices
};

// A bitmap entry of the model file.
// SIZE 0x108
struct sModelBitmap {
	char m_name[0x100]; // 0x000
	int m_type;         // 0x100
	int m_shared;       // 0x104 index of the bitmap this one shares with (itself: none)
};

// Vector with the (x, y, z) constructor inline (camera.h's sVec3C; 0x404100 is its out-of-line copy, which
// the bounds code below calls as sVec3InitCB).
struct sVec3Inl : public Vector {
	sVec3Inl() {}
	sVec3Inl(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// The loader clears the blend flag of the compact material record before reading it: the record type
// has an inline constructor in the original. Kept local: the same constructor in model.h's
// sMaterialParams (0x4c81e0 gains 2.5 with it) shifts the header's declaration count and flips the
// file-context tie of 0x450e70 (G10).
struct sMaterialParamsRead : public sMaterialParams {
	sMaterialParamsRead() { m_blend = 0; }
};

// The box of a model as stored in the file: two opposite corners and the translation applied after
// the rotation about y.
struct sModelBoundsRecord {
	float m_box[6];      // 0x00 x0, y0, z0, x1, y1, z1
	Vector m_translation; // 0x18
};

// Builds the eight corners, the centre and the radius from the file's record. The original has this
// code inside the loader with every vector helper after the first CALLED: an inline member (nested
// inline share, I2).
struct sModelBoundsLoad : public sModelBounds {
	void FUN_inline_Set(const Vector& p_first, const sModelBoundsRecord& p_box, const Matrix& p_matrix);
};

#pragma inline_depth(0) // match-only: the original calls every vector helper in this body (I4 device for I7)
inline void sModelBoundsLoad::FUN_inline_Set(const Vector& p_first, const sModelBoundsRecord& p_box, const Matrix& p_matrix)
{
	m_corners[0] = p_first;
	m_corners[1] = sVec3InitCB(p_box.m_box[0], p_box.m_box[1], p_box.m_box[2]);
	m_corners[2] = sVec3InitCB(p_box.m_box[3], p_box.m_box[4], p_box.m_box[2]);
	m_corners[3] = sVec3InitCB(p_box.m_box[3], p_box.m_box[1], p_box.m_box[2]);
	m_corners[4] = sVec3InitCB(p_box.m_box[0], p_box.m_box[4], p_box.m_box[5]);
	m_corners[5] = sVec3InitCB(p_box.m_box[0], p_box.m_box[1], p_box.m_box[5]);
	m_corners[6] = sVec3InitCB(p_box.m_box[3], p_box.m_box[4], p_box.m_box[5]);
	m_corners[7] = sVec3InitCB(p_box.m_box[3], p_box.m_box[1], p_box.m_box[5]);

	for (int i = 0; i < 8; i++) {
		m_corners[i].FUN_004a4e00(p_matrix);
		m_corners[i] += p_box.m_translation;
	}

	m_centre = m_corners[6];
	m_centre -= m_corners[1];
	m_centre *= 0.5f;
	m_radius = m_centre.FUN_00431ef0(m_centre) > 0.0f ? (float) sqrt(m_centre.FUN_00431ef0(m_centre)) : 0.0f;
	m_centre += m_corners[1];
	CalculateCircular();
}
#pragma inline_depth()

// The lowest channel (0..3) no layer uses; raises the channel count to cover it.
// The vertex buffer is passed by reference (crp1): the virtual call then goes through a copy of the call result in
// ecx while the member store reads eax (CRP-1, notes/workers/crp1.md).
static inline void FUN_inline_FillVertices(cVertexBufferView* const& p_buffer, sModelVertexHeader* p_header)
{
	p_buffer->VTable0x10(p_header, 0);
}

static inline int FUN_inline_FreeChannel(sModelMeshLayers* p_layers)
{
	int n = p_layers->m_count;
	int value = 0;
	do {
		int k;
		for (k = 0; k < n; k++) {
			if ((p_layers->m_layers[k].m_unk0x04.m_unk0x02 & 0xf) == value) {
				break;
			}
		}
		if (k == n) {
			break;
		}
		value++;
	} while (value < 4);

	if (value >= (signed char) p_layers->m_unk0x07) {
		p_layers->m_unk0x07 = (unsigned char) (value + 1);
	}
	return value;
}

// The group with the given type (0 if none). model.h's FUN_inline_FindGroup has a null test the loader's tail lacks.
static inline sModelGroup* FUN_inline_GroupOfType(cModel* p_model, int p_type)
{
	for (int i = 0; i < p_model->m_numGroups; i++) {
		if (p_model->m_groups[i].m_unk0x00 == p_type) {
			return &p_model->m_groups[i];
		}
	}
	return 0;
}

// Reads the model (MDL0 / MDL1 / MDL2) from the file: header, bounds, the bitmap and material
// tables, then the geometry groups with their meshes (vertex and index buffers).
// FUNCTION: LEGORACERS2 0x4a8140
void cModel::ReadModel(const char* p_name, cFile* p_file, int p_unique, int p_unk)
{
	cFile* file = p_file;
	int streamed = 0;
	int local84 = 0; // running vertex total (never read)
	int totalMeshes = 0;
	int numBitmaps;
	int numMaterials;
	int geoTag;
	int chunkSize;
	int i;
	int bitmapIndex;

	file->FUN_004a2290(&m_magic, 4, 1);
	// Constant first (fx44, measured: `m_magic >= k` 98.02, `m_magic > k - 1` 99.81, this spelling 100).
	if (0x314c444d <= m_magic) {
		file->FUN_004a2290(&chunkSize, 4, 1);
	}

	file->FUN_004a2290(&m_unk0x34, 0xc, 1);
	file->FUN_004a2290(&m_radius, 4, 1);

	if (m_magic >= 0x314c444d) {
		int boundsFlag;
		file->FUN_004a2290(&m_unk0x24, 4, 1);
		file->FUN_004a2290(&boundsFlag, 4, 1);
		if (boundsFlag != 0) {
			m_bounds = new sModelBounds;

			sModelBoundsRecord box;
			float angle;
			file->FUN_004a2290(&box, 0x24, 1);
			file->FUN_004a2290(&angle, 4, 1);

			Matrix matrix;
			matrix.RotAnglesToMatrix(sVec3Inl(0.0f, angle, 0.0f));
			((sModelBoundsLoad*) m_bounds)->FUN_inline_Set(sVec3Inl(box.m_box[0], box.m_box[4], box.m_box[2]), box, matrix);
		}

		char skip[0x40];
		file->FUN_004a2290(skip, 0x40, 1);
	}
	else {
		m_unk0x24 = 0;
	}

	// Bitmaps: names and flags, loaded through the renderer.
	file->FUN_004a2290(&numBitmaps, 4, 1);
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	sModelBitmap* bitmaps = (sModelBitmap*) mm->GetMemoryHigh(numBitmaps * 0x108, "Temporary model bitmaps");
	mm = cMemorySystem::GetMemorySys();
	int* indices = (int*) mm->GetMemoryHigh(numBitmaps * 4, "Temporary model bitmap indices");
	file->FUN_004a2290(bitmaps, numBitmaps * 0x108, 1);

	for (bitmapIndex = 0; bitmapIndex < numBitmaps; bitmapIndex++) {
		cRenderer* renderer = g_renderer;
		if (renderer->VTable0x78(bitmaps[bitmapIndex].m_type) == 1) {
			if (bitmaps[bitmapIndex].m_shared == bitmapIndex) {
				indices[bitmapIndex] = g_renderer->LoadTexture(bitmaps[bitmapIndex].m_name, bitmaps[bitmapIndex].m_type, -1, 1, 1);
			}
			else {
				indices[bitmapIndex] = g_renderer->LoadTexture(bitmaps[bitmapIndex].m_name, bitmaps[bitmapIndex].m_type, indices[bitmaps[bitmapIndex].m_shared], 1, 1);
			}
		}
		else {
			indices[bitmapIndex] = -1;
		}
	}

	file->FUN_004a2290(&numMaterials, 4, 1);
	m_resources.Initialise(numBitmaps, numMaterials);
	for (i = 0; i < numBitmaps; i++) {
		m_resources.SetTexture(i, indices[i]);
	}

	cMemorySystem::GetMemorySys()->Free(indices);
	cMemorySystem::GetMemorySys()->Free(bitmaps);

	// Materials
	for (i = 0; i < numMaterials; i++) {
		sMaterialParamsRead params;
		sMaterialInfo material;
		if (m_magic >= 0x324c444d) {
			file->FUN_004a2290(&material, 0x58, 1);
		}
		else {
			file->FUN_004a2290(&params, 0x1c, 1);
			material.Convert(params);
		}
		int id = g_renderer->LoadMaterial(&material, 1);
		m_resources.SetMaterial(i, id);
	}

	// Old-format files default the geometry tag. The tag test ends before the streamed-geometry test (two ifs, fx44): c2
	// then parks the default block in the hole after the streamed arm, as the original.
	if (m_magic >= 0x314c444d) {
		file->FUN_004a2290(&geoTag, 4, 1);
		file->FUN_004a2290(&chunkSize, 4, 1);
	}
	else {
		geoTag = 0x304f4547;
	}
	if (geoTag == 0x30473250) {
		if (g_renderer->VTable0x15c(file, this, 0x30473250, chunkSize, p_unique, p_unk) != 0) {
			streamed = 1;
			file->FUN_004a2290(&geoTag, 4, 1);
			file->FUN_004a2290(&chunkSize, 4, 1);
		}
		else {
			file->FUN_004a22e0(chunkSize);
			file->FUN_004a2290(&geoTag, 4, 1);
			file->FUN_004a2290(&chunkSize, 4, 1);
		}
	}

	if (geoTag == 0x304f4547 ||geoTag == 0x314f4547) {
		file->FUN_004a2290(&m_numGroups, 4, 1);
		// One load of the count: the numbering loop compares a register, no reload after its stores (score -0.7, kept).
		int numGroups = m_numGroups;
		m_groups = new sModelGroup[numGroups];
		for (i = 0; i < numGroups; i++) {
			m_groups[i].m_unk0x00 = i + 1;
		}

		int group;
		for (group = 0; group < m_numGroups; group++) {
			int numMeshes;
			if (geoTag == 0x314f4547) {
				file->FUN_004a2290(&m_groups[group], 0x14, 1);
				numMeshes = m_groups[group].m_numMeshes;
				if (m_groups[group].m_unk0x0c != 0) {
					m_groups[group].m_unk0x0c = new sVec3Inl[numMeshes];
					file->FUN_004a2290(m_groups[group].m_unk0x0c, numMeshes * 0xc, 1);
				}
			}
			else {
				file->FUN_004a2290(&numMeshes, 4, 1);
				m_groups[group].m_numMeshes = numMeshes;
			}

			cRenderGroup* meshes = new cRenderGroup[numMeshes];
			m_groups[group].m_meshes = meshes;
			cRenderGroup* mesh = m_groups[group].m_meshes;
			totalMeshes += numMeshes;

			int meshIndex;
			for (meshIndex = 0; meshIndex < numMeshes; meshIndex++, mesh++) {
				int unique = p_unique;
				int usesLayers = 0;
				int j;

				file->FUN_004a2290(mesh, 0x3c, 1);
				mesh->m_unk0x08 = 0;
				mesh->m_unk0x0c = 0;
				mesh->m_unk0x10 = 0;

				for (j = 0; j < mesh->m_layers.m_count; j++) {
					sUnk0x08* layer = &mesh->m_layers.m_layers[j];
					int id = layer->m_unk0x00;
					if (g_renderer->VTable0x74(id) == 1) {
						usesLayers = 1;
					}
					if (layer->m_unk0x04.m_unk0x00 != -1) {
						layer->m_unk0x04.m_unk0x00 = (short) m_resources.GetTexture(layer->m_unk0x04.m_unk0x00);
					}
				}
				if (usesLayers == 1) {
					unique = 1;
				}

				mesh->m_unk0x04 = (short) m_resources.GetMaterial(mesh->m_unk0x04);

				for (j = 0; j < mesh->m_layers.m_count; j++) {
					int id = mesh->m_layers.m_layers[j].m_unk0x00;
					if (g_renderer->VTable0x70(id) == 0) {
						mesh->m_layers.m_layers[j].m_unk0x04.m_unk0x02 = 0xf;
					}
				}

				short count = mesh->m_layers.m_count;
				int maxValue = 0;
				for (short k = 0; k < count; k++) {
					int value = mesh->m_layers.m_layers[k].m_unk0x04.m_unk0x02 & 0xf;
					if (value != 0xf && value > maxValue) {
						maxValue = value;
					}
				}
				mesh->m_layers.m_unk0x07 = (unsigned char) (maxValue + 1);

				for (j = 0; j < mesh->m_layers.m_count; j++) {
					sUnk0x08* layer = &mesh->m_layers.m_layers[j];
					int value = 0;
					if (g_renderer->VTable0x70(layer->m_unk0x00) == 1) {
						value = layer->m_unk0x04.m_unk0x02 & 0xf;
						if (value == 0xf) {
							value = FUN_inline_FreeChannel(&mesh->m_layers);
						}
					}
					layer->m_unk0x04.m_unk0x02 = (unsigned char) value;
				}

				// The vertices
				sModelVertexHeader header;
				header.m_count = 0;
				header.m_data = 0;
				file->FUN_004a2290(&header, 0x28, 1);
				if (streamed == 1) {
					file->FUN_004a22e0(header.m_count * header.m_stride);
					mesh->m_unk0x0c = 0;
					header.m_data = 0;
					header.m_unk0x1c = 0;
				}
				else {
					int stride = header.m_stride;
					cMemorySystem* mm = cMemorySystem::GetMemorySys();
					header.m_data = mm->GetMemoryHigh(header.m_count * stride, "Temporary vertex buffer");
					header.m_unk0x1c = 0;
					file->FUN_004a2290(header.m_data, header.m_count * header.m_stride, 1);
					unsigned int mask = mesh->m_layers.m_mask;
					unsigned int format = g_renderer->VTable0x110(mask);
					sModelVertexHeader* vh = &header;
					local84 += vh->m_count;
					mesh->m_unk0x0c = g_renderer->VTable0x44(header.m_flags | format, header.m_count, (signed char) mesh->m_layers.m_unk0x07, unique);
					FUN_inline_FillVertices(mesh->m_unk0x0c, &header);
					mm = cMemorySystem::GetMemorySys();
					mm->Free(header.m_data);
				}

				// The indices
				int type;
				int numIndices;
				if (m_magic >= 0x314c444d) {
					sModelIndexInfo info;
					file->FUN_004a2290(&info, 0xc, 1);
					type = info.m_type;
					numIndices = info.m_count;
					switch (type) {
					case 0:
						mesh->m_unk0x00 = (unsigned short) (numIndices / 3);
						break;
					case 1:
					case 2:
						mesh->m_unk0x00 = (unsigned short) (numIndices - 2);
						break;
					case 3:
						mesh->m_unk0x00 = (unsigned short) (numIndices / 2);
						break;
					case 4:
						mesh->m_unk0x00 = (unsigned short) (numIndices - 1);
						break;
					case 5:
						mesh->m_unk0x00 = (unsigned short) numIndices;
						break;
					}
				}
				else {
					int count;
					file->FUN_004a2290(&type, 4, 1);
					switch (type) {
					case 0:
						count = (unsigned short) mesh->m_unk0x00 * 3;
						break;
					case 1:
					case 2:
						count = (unsigned short) mesh->m_unk0x00 + 2;
						break;
					case 3:
						count = (unsigned short) mesh->m_unk0x00 << 1;
						break;
					case 4:
						count = (unsigned short) mesh->m_unk0x00 + 1;
						break;
					case 5:
						count = (unsigned short) mesh->m_unk0x00;
						break;
					}
					numIndices = count;
				}

				if (streamed == 1) {
					int handle = g_renderer->VTable0x164(m_unk0x1c, group, meshIndex);
					file->FUN_004a22e0(numIndices * 2);
					cIndexBufferView* indexBuffer = g_renderer->VTable0x100(6, 0);
					mesh->m_unk0x10 = indexBuffer;
					indexBuffer->m_unk0x10 = (short*) handle;
				}
				else {
					cIndexBufferView* indexBuffer = g_renderer->VTable0x100(type, numIndices);
					mesh->m_unk0x10 = indexBuffer;
					if (indexBuffer->VTable0x04(0, numIndices, 1) == 1) {
						indexBuffer->AddIndicesFromFile(file, numIndices);
						indexBuffer->VTable0x08(1, 1);
					}
				}

				g_renderer->VTable0x48(mesh);
				if (mesh->m_layers.m_mask & 8) {
					m_unk0x04 = 1;
				}

				if (header.m_unk0x1c != 0 && header.m_data != 0) {
					cMemorySystem* mm = cMemorySystem::GetMemorySys();
					mm->Free(header.m_data);
				}
			}
		}
	}

	m_unk0x10 = FUN_inline_GroupOfType(this, 3);
}

// FUNCTION: LEGORACERS2 0x4a8e70
cRenderGroup::cRenderGroup()
	: m_unk0x00(0), m_unk0x02(0), m_unk0x04(0), m_unk0x08(0), m_unk0x0c(0), m_unk0x10(0)
{
}

// FUNCTION: LEGORACERS2 0x4a8ec0
sModelGroup::sModelGroup() : m_numMeshes(0), m_unk0x0c(0), m_meshes(0)
{
}

// FUNCTION: LEGORACERS2 0x4a9020
void cModel::FinaliseRenderGroups()
{
	for (int i = 0; i < m_numGroups; i++) {
		cRenderGroup* mesh = m_groups[i].m_meshes;
		int count = m_groups[i].m_numMeshes;
		for (int j = 0; j < count; j++) {
			g_renderer->VTable0x48(mesh);
			mesh++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a9070
cModel& cModel::FUN_004a9070(const cModel& p_other)
{
	FUN_inline_Memcpy(this, &p_other, 0x48);

	if (m_bounds) {
		m_bounds = new sModelBounds;
		FUN_inline_Memcpy(m_bounds, p_other.m_bounds, 0x74);
	}

	m_resources.Reset();

	int i;
	int count = m_numGroups;
	m_groups = new sModelGroup[count];
	for (i = 0; i < count; i++) {
		m_groups[i].m_unk0x00 = i + 1;
	}

	for (i = 0; i < m_numGroups; i++) {
		m_groups[i].m_numMeshes = p_other.m_groups[i].m_numMeshes;
		m_groups[i].m_meshes = new cRenderGroup[m_groups[i].m_numMeshes];

		cRenderGroup* from = p_other.m_groups[i].m_meshes;
		cRenderGroup* to = m_groups[i].m_meshes;
		for (int j = 0; j < m_groups[i].m_numMeshes; j++) {
			*to++ = *from++;
		}
	}

	if (m_shadow) {
		m_shadow = new sShadowInfo;
		m_shadow->FUN_004c6d60(p_other.m_shadow);
	}

	if (m_unk0x40 && m_unk0x44 > 0) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		m_unk0x40 = (cUnk0x4fa8f0*) mm->GetMemory(m_unk0x44, "New Collision Data");
		FUN_inline_Memcpy((void*) m_unk0x40, (void*) p_other.m_unk0x40, m_unk0x44);
		FUN_004b97f0(m_unk0x40);
		return *this;
	}

	m_unk0x40 = 0;
	m_unk0x44 = 0;
	return *this;
}

// The sign bit masked through an unsigned copy (stored, masked in a register, reloaded).
static inline float FUN_inline_AbsCopy(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// A new vertex buffer with the format and size of the group's buffer. The member is read at each use
// through p_group inside the helper: the inlined parameter is a separate value-numbering base, so the caller's
// earlier read of m_unk0x0c is not reused and each call site loads it afresh (LOAD-REMAT, lrm1).
static inline cVertexBufferView* NewVertexBufferLike(cRenderGroup* p_group, int p_unique)
{
	return g_renderer->VTable0x44(p_group->m_unk0x0c->VTable0x28(), p_group->m_unk0x0c->VTable0x30(), p_group->m_unk0x0c->VTable0x34(), p_unique);
}

// The same, keeping the buffer's own m_unk0x04.
static inline cVertexBufferView* CloneVertexBuffer(cRenderGroup* p_group)
{
	return g_renderer->VTable0x44(
		p_group->m_unk0x0c->VTable0x28(), p_group->m_unk0x0c->VTable0x30(), p_group->m_unk0x0c->VTable0x34(),
		p_group->m_unk0x0c->m_unk0x04
	);
}

// FUNCTION: LEGORACERS2 0x4a9300
cRenderGroup& cRenderGroup::CopyWithOffset(const cRenderGroup& p_other, const Vector& p_offset)
{
	FUN_inline_Memcpy(this, &p_other, 0x3c);

	if (m_unk0x0c) {
		if (FUN_inline_AbsCopy(-p_offset.m_x) <= 0.0001f && FUN_inline_AbsCopy(-p_offset.m_y) <= 0.0001f &&
			FUN_inline_AbsCopy(-p_offset.m_z) <= 0.0001f) {
			m_unk0x0c = CloneVertexBuffer(this);
			m_unk0x0c->VTable0x0c(p_other.m_unk0x0c, 0);
		}
		else {
			m_unk0x0c = NewVertexBufferLike(this, 1);
			m_unk0x0c->VTable0x0c(p_other.m_unk0x0c, 0);

			if (m_unk0x0c->VTable0x04(0, m_unk0x0c->VTable0x30(), 0, 0) == 1) {
				m_unk0x0c->VTable0x4c(0);
				for (int i = 0; i < m_unk0x0c->VTable0x30(); i++) {
					Vector* v = m_unk0x0c->VTable0x58();
					v->m_x += p_offset.m_x;
					v->m_y += p_offset.m_y;
					v->m_z += p_offset.m_z;
					m_unk0x0c->VTable0x50();
				}
				m_unk0x0c->VTable0x08(1);
			}

			m_unk0x0c->VTable0x18(m_unk0x0c->m_unk0x04);
		}
	}

	if (m_unk0x10) {
		int count = p_other.m_unk0x10->m_unk0x04;
		int fmt = p_other.m_unk0x10->m_unk0x0c; // named before the call (ilsolve name, b367)
		m_unk0x10 = g_renderer->VTable0x100(fmt, count);
		if (m_unk0x10->VTable0x04(0, p_other.m_unk0x10->m_unk0x14 - p_other.m_unk0x10->m_unk0x10, 1) == 1) {
			m_unk0x10->FUN_inline_AddIndices(p_other.m_unk0x10->m_unk0x10, p_other.m_unk0x10->m_unk0x14 - p_other.m_unk0x10->m_unk0x10);
			m_unk0x10->VTable0x08(1, 1);
		}
	}

	if (m_unk0x08) {
		m_unk0x08 = 0;
	}

	g_renderer->VTable0x48(this);
	return *this;
}

// FUNCTION: LEGORACERS2 0x4a9580
cRenderGroup& cRenderGroup::operator=(const cRenderGroup& p_other)
{
	Vector offset;
	offset.m_x = 0.0f;
	offset.m_y = 0.0f;
	offset.m_z = 0.0f;
	return CopyWithOffset(p_other, offset);
}

// FUNCTION: LEGORACERS2 0x4a95b0
void cModel::ReplaceTexture(int p_old, int p_new)
{
	for (int i = 0; i < m_numGroups; i++) {
		int count = m_groups[i].m_numMeshes;
		cRenderGroup* mesh = m_groups[i].m_meshes;
		for (int j = 0; j < count; j++) {
			for (int k = mesh->m_layers.m_count - 1; k >= 0; k--) {
				if (p_old == -1 || mesh->m_layers.m_layers[k].m_unk0x04.m_unk0x00 == p_old) {
					mesh->m_layers.m_layers[k].m_unk0x04.m_unk0x00 = p_new;
				}
			}
			mesh++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a9630
void cModel::SetShadowable(int p_a, int p_b, int p_c)
{
	if (p_a) {
		if (!g_renderer->VTable0x190()) {
			p_c = 0;
		}
		ProduceShadowInfo(p_c, p_b);
		if (p_c == 1) {
			m_unk0x04 = 1;
		}
	}
	else {
		DeleteShadowInfo();
	}
}

// FUNCTION: LEGORACERS2 0x4a9680
void cModel::RenderShadowVolume(cRenderObject* p_instance)
{
	if (m_shadow) {
		if (gpCurrentCamera->m_unk0x270[0].FUN_inline_IsVisible(&p_instance->m_pos, m_radius + 50.0f)) {
			cRenderer* renderer = g_renderer;
			renderer->m_unk0x84->VTable0x00(1, p_instance, 0, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a9710
void cModelResources::Initialise(short p_count0, short p_count1)
{
	NumTextureIndices = p_count0;
	m_count1 = p_count1;
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_ids = (short*) mm->GetMemory((m_count1 + NumTextureIndices) * sizeof(short), "Model resources");
}

// FUNCTION: LEGORACERS2 0x4a9750
void cModelResources::Shutdown()
{
	if (m_ids) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->Free(m_ids);
	}

	Reset();
}

// FUNCTION: LEGORACERS2 0x4a9770
void cModelResources::UnloadResources()
{
	if (m_ids) {
		int i;
		for (i = m_count1 - 1; i >= 0; i--) {
			g_renderer->UnloadMaterial(GetMaterial(i));
		}

		for (i = NumTextureIndices - 1; i >= 0; i--) {
			g_renderer->UnloadTexture(GetTexture(i), 1);
		}

		m_count1 = 0;
		NumTextureIndices = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4a97d0
void cModelResources::Reset()
{
	m_ids = 0;
	m_count1 = 0;
	NumTextureIndices = 0;
}

// FUNCTION: LEGORACERS2 0x4a97e0
int cModelResources::GetTexture(int p_index)
{
	return m_ids[p_index];
}

// FUNCTION: LEGORACERS2 0x4a97f0
int cModelResources::GetMaterial(int p_index)
{
	return m_ids[NumTextureIndices + p_index];
}

// FUNCTION: LEGORACERS2 0x4a9810
void cModelResources::SetTexture(int p_index, int p_id)
{
	m_ids[p_index] = (short) p_id;
}

// FUNCTION: LEGORACERS2 0x4a9830
void cModelResources::SetMaterial(int p_index, int p_id)
{
	m_ids[NumTextureIndices + p_index] = (short) p_id;
}
